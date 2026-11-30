// table_bytes_prototype.cpp
// C++26 + reflection；编译需要 -std=c++26 -freflection。
//
// 角色用命名空间隔开：
//   tbl::model  : datas + 反射 schema + (row, col) -> cell
//   tbl::views  : cell 数组的惰性索引变换
//   tbl::handle : 只消费 (T*, cell) 的终端操作
//
// Row 自己就是 schema：
//   - 列名 = identifier_of(member)
//   - 偏移 = offset_of(member).bytes
//   - 类型 = type_of(member)
//   - 列号 = model::table<Row>::column_id<"price">()
//
// 这一版采用 AoS：
//   datas = [ row0: id, price, qty ][ row1: id, price, qty ]...
//   offset = 字段在 Row 内的偏移
//   stride = sizeof(Row)
//   cell.data.data = datas.data() + offset + row * stride

#include "head.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <meta>
#include <numeric>
#include <ranges>
#include <sstream>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace tbl
{

    using mcs::vulkan::meta::static_string;

    // ── model：数据 + schema + 类型解释 ────────────────────────────────
    namespace model
    {

        struct cell
        {
            void *data{};
            std::uint16_t row_id{};
            std::uint16_t column_id{};
        };

        struct column_meta
        {
            static_string name;
            std::size_t offset{};
            std::size_t size{};
        };

        template <class T>
        struct column_view
        {
            std::byte *base{};
            std::size_t stride{};
            std::size_t count{};

            T &operator[](std::size_t i) const
            {
                return *reinterpret_cast<T *>(base + i * stride);
            }
        };

        template <class Row>
        struct table
        {
            static_assert(std::is_standard_layout_v<Row>,
                          "reflection offset_of requires standard-layout Row");
            static_assert(std::is_trivially_copyable_v<Row>,
                          "byte datas requires trivially copyable Row");

            static constexpr auto members =
                mcs::vulkan::meta::static_nsdms_of(^^Row);
            static constexpr std::size_t column_count = members.size();
            static constexpr std::size_t row_stride = sizeof(Row);

            // 编译期 schema：列名、字段偏移、字段大小。
            static constexpr auto columns = [] {
                std::array<column_meta, column_count> out{};
                template for (constexpr auto I :
                              std::views::indices(column_count))
                {
                    constexpr auto m = members[I];
                    static_assert(std::meta::offset_of(m).bits == 0,
                                  "bit-fields are not supported");
                    using T = [:std::meta::type_of(m):];
                    out[I] = {
                        static_string{std::meta::identifier_of(m)},
                        static_cast<std::size_t>(
                            std::meta::offset_of(m).bytes),
                        sizeof(T)};
                }
                return out;
            }();

            std::vector<std::byte> datas;
            std::uint16_t row_count{};

            explicit table(std::uint16_t rows) : row_count(rows)
            {
                datas.resize(row_stride * row_count);
            }

            cell at(std::uint16_t row, std::uint16_t col)
            {
                assert(row < row_count);
                assert(col < column_count);
                const column_meta &m = columns[col];
                return {
                    datas.data() + m.offset +
                        static_cast<std::size_t>(row) * row_stride,
                    row,
                    col};
            }

            std::string_view name(std::uint16_t col) const
            {
                assert(col < column_count);
                return columns[col].name.view();
            }

            template <std::size_t Col>
            using column_type = [:std::meta::type_of(members[Col]):];

            template <std::size_t Col>
            column_type<Col> get(std::uint16_t row) const
            {
                static_assert(Col < column_count,
                              "column index out of range");
                assert(row < row_count);
                using T = column_type<Col>;
                T value{};
                std::memcpy(&value,
                            datas.data() + columns[Col].offset +
                                static_cast<std::size_t>(row) * row_stride,
                            sizeof(T));
                return value;
            }

            template <std::size_t Col>
            void set(std::uint16_t row, const column_type<Col> &value)
            {
                static_assert(Col < column_count,
                              "column index out of range");
                assert(row < row_count);
                std::memcpy(datas.data() + columns[Col].offset +
                                static_cast<std::size_t>(row) * row_stride,
                            &value, sizeof(value));
            }

            template <std::size_t Col>
            column_view<column_type<Col>> column()
            {
                static_assert(Col < column_count,
                              "column index out of range");
                return {datas.data() + columns[Col].offset, row_stride,
                        row_count};
            }

            void set_row(std::uint16_t row, const Row &value)
            {
                assert(row < row_count);
                std::memcpy(datas.data() +
                                static_cast<std::size_t>(row) * row_stride,
                            &value, sizeof(Row));
            }

            // 编译期名字 -> 列号。
            template <static_string Name>
            static consteval std::size_t column_id()
            {
                template for (constexpr auto I :
                              std::views::indices(column_count))
                {
                    if (columns[I].name == Name)
                        return I;
                }
                return column_count;
            }

            // model 提供的原生行视图。
            struct row_view
            {
                table *owner{};
                std::uint16_t row{};

                static constexpr std::size_t size()
                {
                    return table::column_count;
                }

                cell at(std::uint16_t col) const
                {
                    return owner->at(row, col);
                }
            };

            row_view row(std::uint16_t r)
            {
                return {this, r};
            }

            // 运行时 column_id -> 编译期 T*。
            template <class F>
            bool visit(cell c, F &&f)
            {
                template for (constexpr auto I :
                              std::views::indices(column_count))
                {
                    if (c.column_id == I)
                    {
                        using T = [:std::meta::type_of(members[I]):];
                        f(static_cast<T *>(c.data));
                        return true;
                    }
                }
                return false;
            }
        };

    } // namespace model

    // ── views：只拥有 rows/cols 映射 ───────────────────────────────────
    namespace views
    {

        template <class Table>
        struct view
        {
            Table *owner{};
            std::vector<std::uint16_t> rows;
            std::vector<std::uint16_t> cols;

            model::cell at(std::uint16_t r, std::uint16_t c) const
            {
                return owner->at(rows.at(r), cols.at(c));
            }

            std::uint16_t size() const
            {
                return static_cast<std::uint16_t>(rows.size());
            }

            std::uint16_t width() const
            {
                return static_cast<std::uint16_t>(cols.size());
            }
        };

        template <class Table>
        view<Table> make(Table &m)
        {
            view<Table> v;
            v.owner = &m;
            v.rows.resize(m.row_count);
            std::iota(v.rows.begin(), v.rows.end(), std::uint16_t{0});
            v.cols.resize(Table::column_count);
            std::iota(v.cols.begin(), v.cols.end(), std::uint16_t{0});
            return v;
        }

        // 按列名排序：views::sort<"price">(v)
        template <static_string Name, class Table>
        view<Table> sort(view<Table> v, bool asc = true)
        {
            constexpr auto Col = Table::template column_id<Name>();
            static_assert(Col < Table::column_count, "unknown column name");
            using T = typename Table::template column_type<Col>;

            std::stable_sort(v.rows.begin(), v.rows.end(),
                             [&](std::uint16_t a, std::uint16_t b) {
                                 const T x =
                                     v.owner->template get<Col>(a);
                                 const T y =
                                     v.owner->template get<Col>(b);
                                 return asc ? x < y : y < x;
                             });
            return v;
        }

        // 按列名过滤：views::filter<"qty">(v, pred)
        template <static_string Name, class Table, class Pred>
        view<Table> filter(view<Table> v, Pred pred)
        {
            constexpr auto Col = Table::template column_id<Name>();
            static_assert(Col < Table::column_count, "unknown column name");

            v.rows.erase(
                std::remove_if(v.rows.begin(), v.rows.end(),
                               [&](std::uint16_t r) {
                                   return !pred(
                                       v.owner->template get<Col>(r));
                               }),
                v.rows.end());
            return v;
        }

        // 按列名投影：views::project<"id", "qty">(v)
        template <static_string... Names, class Table>
        view<Table> project(view<Table> v)
        {
            static_assert(sizeof...(Names) > 0,
                          "project needs at least one column");
            static_assert(
                (... && (Table::template column_id<Names>() <
                         Table::column_count)),
                "unknown column name");

            v.cols = {static_cast<std::uint16_t>(
                Table::template column_id<Names>())...};
            return v;
        }

        // 行窗口：views::limit(v, offset, count)
        template <class Table>
        view<Table> limit(view<Table> v, std::size_t offset,
                          std::size_t count)
        {
            const std::size_t n = v.rows.size();
            if (offset >= n)
            {
                v.rows.clear();
                return v;
            }

            const std::size_t take = std::min(count, n - offset);
            v.rows.resize(offset + take);
            v.rows.erase(
                v.rows.begin(),
                v.rows.begin() + static_cast<std::ptrdiff_t>(offset));
            return v;
        }

    } // namespace views

    // ── handle：只消费 (T*, cell) ──────────────────────────────────────
    namespace handle
    {

        template <class F>
        struct handle
        {
            F fn;
        };

        template <class F>
        handle<std::decay_t<F>> make(F &&f)
        {
            return {std::forward<F>(f)};
        }

        template <class Table, class F>
        void apply(Table &m, model::cell c, handle<F> &h)
        {
            m.visit(c, [&](auto *p) { h.fn(p, c); });
        }

        // 多个 handle：每个 cell 只做一次类型分派。
        template <class Table, class... Hs>
        void apply_all(Table &m, const views::view<Table> &v,
                       std::tuple<Hs...> &hs)
        {
            for (std::uint16_t r = 0; r < v.size(); ++r)
            {
                for (std::uint16_t c = 0; c < v.width(); ++c)
                {
                    model::cell cv = v.at(r, c);
                    m.visit(cv, [&](auto *p) {
                        std::apply(
                            [&](auto &...h) { (h.fn(p, cv), ...); }, hs);
                    });
                }
            }
        }

    } // namespace handle

    // demo helper：打印一个 view，render 本身是 handle。
    template <class Table, class F>
    void print_view(std::string_view title, const views::view<Table> &v,
                    handle::handle<F> &render)
    {
        std::cout << "\n--- " << title << " ---\n";
        for (std::uint16_t r = 0; r < v.size(); ++r)
        {
            std::cout << "  key=" << v.rows[r];
            for (std::uint16_t c = 0; c < v.width(); ++c)
            {
                model::cell cv = v.at(r, c);
                std::cout << " " << v.owner->name(cv.column_id) << "=";
                handle::apply(*v.owner, cv, render);
            }
            std::cout << "\n";
        }
    }

} // namespace tbl

// ── demo：Row 的字段就是 schema ────────────────────────────────────────
struct row
{
    std::int64_t id;
    double price;
    std::int64_t qty;
};

int main()
{
    using namespace tbl;
    using table_type = model::table<row>;
    using view_type = views::view<table_type>;

    table_type m(5);

    const double prices[] = {12.5, 7.0, 30.0, 7.0, 19.5};
    const std::int64_t qtys[] = {3, 8, 1, 8, 5};
    for (std::uint16_t i = 0; i < 5; ++i)
        m.set_row(i,
                  row{static_cast<std::int64_t>(i) + 1, prices[i], qtys[i]});

    std::cout << "[schema]\n";
    template for (constexpr auto I :
                  std::views::indices(table_type::column_count))
    {
        std::cout << "  " << table_type::columns[I].name
                  << " offset=" << table_type::columns[I].offset
                  << " size=" << table_type::columns[I].size << "\n";
    }

    // 多个 view：每个都是独立值，列名直接做模板参数。
    view_type v0 = views::make(m);
    view_type v1 = views::sort<"price">(v0);
    view_type v2 =
        views::filter<"qty">(v1, [](std::int64_t q) { return q >= 5; });
    view_type v3 = views::project<"id", "qty">(v2);
    view_type v4 = views::limit(v0, 1, 3);

    std::vector<view_type> views{v0, v1, v2, v3, v4};

    auto render = handle::make([](auto *p, model::cell) {
        std::cout << *p;
    });

    print_view("view 0: all", views[0], render);
    print_view("view 1: sort<price>", views[1], render);
    print_view("view 2: filter<qty>=5", views[2], render);
    print_view("view 3: project<id,qty>", views[3], render);
    print_view("view 4: limit(1,3)", views[4], render);

    // cell 直达访问 + 单个 handle。
    model::cell c = v0.at(0, 1);
    std::cout << "\n[cell]\n";
    std::cout << "  row_id=" << c.row_id << " column_id=" << c.column_id
              << "\n  value=";
    handle::apply(m, c, render);
    std::cout << "\n";

    auto set_double = handle::make([](auto *p, model::cell) {
        using T = std::remove_pointer_t<decltype(p)>;
        if constexpr (std::is_same_v<T, double>)
            *p = 99.5;
    });
    handle::apply(m, c, set_double);
    std::cout << "  after set=";
    handle::apply(m, c, render);
    std::cout << "\n";

    std::istringstream in("42.5");
    auto input_double = handle::make([&](auto *p, model::cell) {
        using T = std::remove_pointer_t<decltype(p)>;
        if constexpr (std::is_same_v<T, double>)
            in >> *p;
    });
    handle::apply(m, c, input_double);
    std::cout << "  after input=";
    handle::apply(m, c, render);
    std::cout << "\n";

    // model 提供的原生 row_view / column_view。
    auto r0 = m.row(0);
    std::cout << "\n[row_view]\n";
    for (std::uint16_t cc = 0; cc < r0.size(); ++cc)
    {
        model::cell cv = r0.at(cc);
        std::cout << "  " << m.name(cc) << "=";
        handle::apply(m, cv, render);
        std::cout << "\n";
    }

    constexpr auto price_col = table_type::column_id<"price">();
    auto price_column = m.column<price_col>();
    std::cout << "\n[column_view]\n  price:";
    for (std::size_t i = 0; i < price_column.count; ++i)
        std::cout << " " << price_column[i];
    std::cout << "\n";

    // 多个 handle：count + sum 同时作用在同一批 cell。
    int visited = 0;
    double sum = 0.0;
    auto count = handle::make([&](auto *, model::cell) { ++visited; });
    auto add = handle::make([&](auto *p, model::cell) {
        using T = std::remove_pointer_t<decltype(p)>;
        if constexpr (std::is_arithmetic_v<T>)
            sum += static_cast<double>(*p);
    });

    auto handles = std::make_tuple(count, add);
    handle::apply_all(m, v3, handles);

    std::cout << "\n[handles]\n";
    std::cout << "  visited=" << visited << " sum=" << sum << "\n";

    return 0;
}
