// table_bytes_prototype2.cpp
// C++26 + reflection；编译需要 -std=c++26 -freflection。
//
// 第二版：按 std::execution 的 sender adaptor 结构迁移管线。
//
//   view_adaptor_closure<Derived>  // CRTP 标签，声明“可管线”
//   operator|(view, closure)       // 只做 closure(view)
//   closure(view) -> view_expr<Base, Stage>
//
// 每个 adaptor 同时支持：
//   views::sort<"price">(view, asc)   // 直接作用
//   view | views::sort<"price">       // 管线
//   views::filter<"qty">(pred)        // 先绑定参数，得到 closure
//   view | views::filter<"qty">(pred)
//
// 最终类型是嵌套的 view_expr，没有 pipeline 元组、没有 std::function。
// 这一版是 AoS：
//   datas = [ row0: id, price, qty ][ row1: id, price, qty ]...
//   offset = 字段在 Row 内的偏移
//   stride = sizeof(Row)

#include "head.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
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

    // ── views：view / closure / view_expr ─────────────────────────────
    namespace views
    {

        template <class Table>
        struct view
        {
            using table_type = Table;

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

            view to_view() const
            {
                return *this;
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

        template <class V>
        concept view_like = requires(
            const std::remove_cvref_t<V> &v, std::uint16_t r, std::uint16_t c) {
            typename std::remove_cvref_t<V>::table_type;
            { v.at(r, c) } -> std::same_as<model::cell>;
            { v.size() } -> std::convertible_to<std::uint16_t>;
            { v.width() } -> std::convertible_to<std::uint16_t>;
            { v.owner } -> std::convertible_to<
                typename std::remove_cvref_t<V>::table_type *>;
            { v.to_view() } -> std::same_as<
                view<typename std::remove_cvref_t<V>::table_type>>;
        };

        // 类型唯一的“视图表达式”：Base/Stage 只用于类型，resolved 是实际数据。
        template <class Base, class Stage>
        struct view_expr
        {
            using table_type = typename Base::table_type;
            using base_type = Base;
            using stage_type = Stage;

            view<table_type> resolved;
            table_type *owner{};

            explicit view_expr(view<table_type> v)
                : resolved(std::move(v)), owner(resolved.owner)
            {
            }

            model::cell at(std::uint16_t r, std::uint16_t c) const
            {
                return resolved.at(r, c);
            }

            std::uint16_t size() const
            {
                return resolved.size();
            }

            std::uint16_t width() const
            {
                return resolved.width();
            }

            view<table_type> to_view() const
            {
                return resolved;
            }
        };

        // CRTP 标签：只有继承它的 closure 才能参与 |。
        template <class Derived>
        struct view_adaptor_closure
        {
        };

        namespace detail
        {

            template <static_string Name, class Table>
            void sort_inplace(Table &m, view<Table> &v, bool asc)
            {
                constexpr auto Col = Table::template column_id<Name>();
                static_assert(Col < Table::column_count,
                              "unknown column name");
                using T = typename Table::template column_type<Col>;

                std::ranges::stable_sort(
                    v.rows, [&](std::uint16_t a, std::uint16_t b) {
                        const T x = m.template get<Col>(a);
                        const T y = m.template get<Col>(b);
                        return asc ? x < y : y < x;
                    });
            }

            template <static_string Name, class Table, class Pred>
            void filter_inplace(Table &m, view<Table> &v, const Pred &pred)
            {
                constexpr auto Col = Table::template column_id<Name>();
                static_assert(Col < Table::column_count,
                              "unknown column name");

                v.rows.erase(
                    std::remove_if(v.rows.begin(), v.rows.end(),
                                   [&](std::uint16_t r) {
                                       return !pred(
                                           m.template get<Col>(r));
                                   }),
                    v.rows.end());
            }

            template <static_string... Names, class Table>
            void project_inplace(view<Table> &v)
            {
                static_assert(sizeof...(Names) > 0,
                              "project needs at least one column");
                static_assert(
                    (... && (Table::template column_id<Names>() <
                             Table::column_count)),
                    "unknown column name");

                v.cols = {static_cast<std::uint16_t>(
                    Table::template column_id<Names>())...};
            }

            template <class Table>
            void limit_inplace(view<Table> &v, std::size_t offset,
                               std::size_t count)
            {
                const std::size_t n = v.rows.size();
                if (offset >= n)
                {
                    v.rows.clear();
                    return;
                }

                const std::size_t take = std::min(count, n - offset);
                v.rows.resize(offset + take);
                v.rows.erase(
                    v.rows.begin(),
                    v.rows.begin() + static_cast<std::ptrdiff_t>(offset));
            }

        } // namespace detail

        // 通用管线入口：左边 view，右边 closure。
        template <view_like View, class Closure>
            requires(std::derived_from<
                         std::decay_t<Closure>,
                         view_adaptor_closure<std::decay_t<Closure>>> &&
                     requires(View &&v, Closure &&c) {
                         {
                             std::forward<Closure>(c)(
                                 std::forward<View>(v))
                         } -> view_like;
                     })
        auto operator|(View &&v, Closure &&c)
        {
            return std::forward<Closure>(c)(std::forward<View>(v));
        }

        // stage 只存在于类型里；实际结果在 view_expr::resolved。
        template <static_string Name>
        struct sort_stage
        {
        };

        template <static_string Name, class Pred>
        struct filter_stage
        {
        };

        template <static_string... Names>
        struct project_stage
        {
        };

        struct limit_stage
        {
        };

        // ── sort ──────────────────────────────────────────────────────
        template <static_string Name>
        struct sort_closure : view_adaptor_closure<sort_closure<Name>>
        {
            bool asc = true;

            constexpr explicit sort_closure(bool a = true) : asc(a) {}

            template <view_like View>
            auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using table_type = typename base_type::table_type;

                view<table_type> out = v.to_view();
                detail::sort_inplace<Name>(*out.owner, out, asc);
                return view_expr<base_type, sort_stage<Name>>{
                    std::move(out)};
            }

            template <view_like View>
            auto operator()(View &&v, bool a) const
            {
                return sort_closure<Name>{a}(std::forward<View>(v));
            }

            sort_closure operator()(bool a) const
            {
                return sort_closure{a};
            }
        };

        template <static_string Name>
        inline constexpr sort_closure<Name> sort{};

        // ── filter ────────────────────────────────────────────────────
        template <static_string Name, class Pred>
        struct filter_closure
            : view_adaptor_closure<filter_closure<Name, Pred>>
        {
            Pred pred;

            explicit filter_closure(Pred p) : pred(std::move(p)) {}

            template <view_like View>
            auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using table_type = typename base_type::table_type;

                view<table_type> out = v.to_view();
                detail::filter_inplace<Name>(*out.owner, out, pred);
                return view_expr<base_type, filter_stage<Name, Pred>>{
                    std::move(out)};
            }
        };

        template <static_string Name>
        struct filter_fn
        {
            template <view_like View, class Pred>
            auto operator()(View &&v, Pred &&pred) const
            {
                return filter_closure<Name, std::decay_t<Pred>>{
                    std::forward<Pred>(pred)}(std::forward<View>(v));
            }

            template <class Pred>
            auto operator()(Pred &&pred) const
            {
                return filter_closure<Name, std::decay_t<Pred>>{
                    std::forward<Pred>(pred)};
            }
        };

        template <static_string Name>
        inline constexpr filter_fn<Name> filter{};

        // ── project ───────────────────────────────────────────────────
        template <static_string... Names>
        struct project_closure
            : view_adaptor_closure<project_closure<Names...>>
        {
            template <view_like View>
            auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using table_type = typename base_type::table_type;

                view<table_type> out = v.to_view();
                detail::project_inplace<Names...>(out);
                return view_expr<base_type, project_stage<Names...>>{
                    std::move(out)};
            }
        };

        template <static_string... Names>
        inline constexpr project_closure<Names...> project{};

        // ── limit ─────────────────────────────────────────────────────
        struct limit_closure : view_adaptor_closure<limit_closure>
        {
            std::size_t offset{};
            std::size_t count{};

            constexpr limit_closure(std::size_t o, std::size_t c)
                : offset(o), count(c)
            {
            }

            template <view_like View>
            auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using table_type = typename base_type::table_type;

                view<table_type> out = v.to_view();
                detail::limit_inplace(out, offset, count);
                return view_expr<base_type, limit_stage>{std::move(out)};
            }
        };

        struct limit_fn
        {
            template <view_like View>
            auto operator()(View &&v, std::size_t offset,
                            std::size_t count) const
            {
                return limit_closure{offset, count}(
                    std::forward<View>(v));
            }

            limit_closure operator()(std::size_t offset,
                                     std::size_t count) const
            {
                return {offset, count};
            }
        };

        inline constexpr limit_fn limit{};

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

        template <class Table, views::view_like View, class... Hs>
        void apply_all(Table &m, const View &v, std::tuple<Hs...> &hs)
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

    template <views::view_like View, class F>
    void print_view(std::string_view title, const View &v,
                    handle::handle<F> &render)
    {
        auto *m = v.owner;
        std::cout << "\n--- " << title << " ---\n";
        for (std::uint16_t r = 0; r < v.size(); ++r)
        {
            std::cout << "  key=" << v.at(r, 0).row_id;
            for (std::uint16_t c = 0; c < v.width(); ++c)
            {
                model::cell cv = v.at(r, c);
                std::cout << " " << m->name(cv.column_id) << "=";
                handle::apply(*m, cv, render);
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

    auto render = handle::make([](auto *p, model::cell) {
        std::cout << *p;
    });

    auto qty5 = [](std::int64_t q) { return q >= 5; };

    // 直接作用：每个 adaptor 都返回新的 view_expr 类型。
    auto all = views::make(m);
    auto v1 = views::sort<"price">(all);
    auto v2 = views::filter<"qty">(v1, qty5);
    auto v3 = views::project<"id", "qty">(v2);
    auto v4 = views::limit(all, 1, 3);

    print_view("all", all, render);
    print_view("sort<price>", v1, render);
    print_view("filter<qty>=5", v2, render);
    print_view("project<id,qty>", v3, render);
    print_view("limit(1,3)", v4, render);

    // 管线：通用 operator| + closure。
    auto piped = views::make(m) | views::sort<"price"> |
                 views::filter<"qty">(qty5) |
                 views::project<"id", "qty"> | views::limit(1, 2);

    print_view("pipe: sort<price> | filter<qty> | project<id,qty> | "
               "limit(1,2)",
               piped, render);

    // 最终类型就是嵌套的 view_expr，没有 pipeline 元组。
    using pipe_type = decltype(piped);
    static_assert(std::is_same_v<
                  pipe_type,
                  views::view_expr<
                      views::view_expr<
                          views::view_expr<
                              views::view_expr<
                                  views::view<table_type>,
                                  views::sort_stage<"price">>,
                              views::filter_stage<"qty", decltype(qty5)>>,
                          views::project_stage<"id", "qty">>,
                      views::limit_stage>>);

    // cell 直达访问。
    model::cell c = all.at(0, 1);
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

    int visited = 0;
    double sum = 0.0;
    auto count = handle::make([&](auto *, model::cell) { ++visited; });
    auto add = handle::make([&](auto *p, model::cell) {
        using T = std::remove_pointer_t<decltype(p)>;
        if constexpr (std::is_arithmetic_v<T>)
            sum += static_cast<double>(*p);
    });

    auto handles = std::make_tuple(count, add);
    handle::apply_all(m, piped, handles);

    std::cout << "\n[handles]\n";
    std::cout << "  visited=" << visited << " sum=" << sum << "\n";

    return 0;
}
