// table_bytes_prototype3.cpp
// C++26 + reflection；编译需要 -std=c++26 -freflection。
//
// 第三版目标：用概念固定四个角色的语义和约束。
//
//   concepts::model   : 拥有 datas + schema，按 (row, col) 给出 cell
//   concepts::view    : 非拥有 rows/cols 映射，按 (r, c) 给出 cell
//   concepts::handle  : 消费 (T*, cell)
//   concepts::effect  : 终端 run()，把 view + handles 变成输出
//
// 管线：
//   view_adaptor_closure<Derived>  // CRTP 标签
//   operator|(view, closure)       // 只做 closure(view)
//   closure(view) -> view_expr<Base, Stage>
//
// 与 std::execution 的对应：
//   sender_adaptor_closure  <-> view_adaptor_closure
//   sender_adaptor          <-> view_adaptor（这里由具体 closure 实现）
//   operator|(sndr, adaptor) <-> operator|(view, closure)
//   basic_sender 嵌套        <-> view_expr 嵌套
//   receiver                <-> handle
//   operation/run           <-> effect
//
// 这一版是 AoS：
//   datas = [ row0: id, price, qty ][ row1: id, price, qty ]...
//   offset = 字段在 Row 内的偏移
//   stride = sizeof(Row)
//   row_count 不单独存，直接由 datas.size() / sizeof(Row) 派生。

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
            std::size_t row_id{};
            std::size_t column_id{};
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

            using row_type = Row;
            using cell = model::cell;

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

            explicit table(std::size_t rows)
            {
                datas.resize(row_stride * rows);
            }

            // 唯一真实 extent：从 datas 派生，不重复保存。
            std::size_t row_count() const noexcept
            {
                return datas.size() / row_stride;
            }

            cell at(std::size_t row, std::size_t col)
            {
                assert(row < row_count());
                assert(col < column_count);
                const column_meta &m = columns[col];
                return {
                    datas.data() + m.offset + row * row_stride,
                    row,
                    col};
            }

            std::string_view name(std::size_t col) const
            {
                assert(col < column_count);
                return columns[col].name.view();
            }

            template <std::size_t Col>
            using column_type = [:std::meta::type_of(members[Col]):];

            template <std::size_t Col>
            const column_type<Col> &get_ref(std::size_t row) const
            {
                static_assert(Col < column_count,
                              "column index out of range");
                assert(row < row_count());
                using T = column_type<Col>;
                return *reinterpret_cast<const T *>(
                    datas.data() + columns[Col].offset + row * row_stride);
            }

            template <std::size_t Col>
            column_type<Col> get(std::size_t row) const
            {
                return get_ref<Col>(row);
            }

            template <std::size_t Col>
            void set(std::size_t row, const column_type<Col> &value)
            {
                static_assert(Col < column_count,
                              "column index out of range");
                assert(row < row_count());
                std::memcpy(datas.data() + columns[Col].offset +
                                row * row_stride,
                            &value, sizeof(value));
            }

            template <std::size_t Col>
            column_view<column_type<Col>> column()
            {
                static_assert(Col < column_count,
                              "column index out of range");
                return {datas.data() + columns[Col].offset, row_stride,
                        row_count()};
            }

            void set_row(std::size_t row, const Row &value)
            {
                assert(row < row_count());
                std::memcpy(datas.data() + row * row_stride, &value,
                            sizeof(Row));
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
                std::size_t row{};

                static constexpr std::size_t size()
                {
                    return table::column_count;
                }

                cell at(std::size_t col) const
                {
                    return owner->at(row, col);
                }
            };

            row_view row(std::size_t r)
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

    // ── concepts：四个角色的稳定接口 ──────────────────────────────────
    namespace concepts
    {

        struct model_noop
        {
            template <class T>
            void operator()(T *) const noexcept
            {
            }
        };

        template <class M>
        concept model = requires(M &m, const M &cm, std::size_t r,
                                 std::size_t c, typename M::cell cell) {
            typename M::row_type;
            typename M::cell;
            { M::column_count } -> std::convertible_to<std::size_t>;
            { cm.row_count() } -> std::same_as<std::size_t>;
            { m.at(r, c) } -> std::same_as<typename M::cell>;
            { cm.name(c) } -> std::convertible_to<std::string_view>;
            { m.template get_ref<0>(r) };
            { m.visit(cell, model_noop{}) } -> std::same_as<bool>;
        };

    } // namespace concepts

    // ── views：view / view_expr / closure ──────────────────────────────
    namespace views
    {

        // 公共部分：
        //   view                 基础 rows/cols 映射
        //   make                 model -> identity view
        //   view_expr            类型唯一的 stage 包装
        //   view_adaptor_closure 可管线 adaptor 的 CRTP 标签
        //   operator|            view | closure
        //
        // adaptor 部分（每个 adaptor 的 kernel / stage / closure / CPO
        // 放在同一节）：
        //   sort<"col">
        //   filter<"col">(pred)
        //   project<"col"...>
        //   limit(offset, count)

        template <concepts::model Model>
        struct view
        {
            using model_type = Model;

            Model *owner{};
            std::vector<std::size_t> rows;
            std::vector<std::size_t> cols;

            model::cell at(std::size_t r, std::size_t c) const
            {
                assert(r < rows.size());
                assert(c < cols.size());
                return owner->at(rows[r], cols[c]);
            }

            std::size_t key(std::size_t r) const
            {
                assert(r < rows.size());
                return rows[r];
            }

            std::size_t column_key(std::size_t c) const
            {
                assert(c < cols.size());
                return cols[c];
            }

            std::size_t size() const
            {
                return rows.size();
            }

            std::size_t width() const
            {
                return cols.size();
            }

            Model *model() const noexcept
            {
                return owner;
            }

            view to_view() const &
            {
                return *this;
            }

            view to_view() &&
            {
                return std::move(*this);
            }
        };

        template <concepts::model Model>
        view<Model> make(Model &m)
        {
            view<Model> v;
            v.owner = &m;
            v.rows.resize(m.row_count());
            std::iota(v.rows.begin(), v.rows.end(), std::size_t{0});
            v.cols.resize(Model::column_count);
            std::iota(v.cols.begin(), v.cols.end(), std::size_t{0});
            return v;
        }

    } // namespace views

    namespace concepts
    {

        template <class V>
        concept view = requires(
            const std::remove_cvref_t<V> &v, std::size_t r, std::size_t c) {
            typename std::remove_cvref_t<V>::model_type;
            { v.at(r, c) } -> std::same_as<model::cell>;
            { v.key(r) } -> std::same_as<std::size_t>;
            { v.column_key(c) } -> std::same_as<std::size_t>;
            { v.size() } -> std::same_as<std::size_t>;
            { v.width() } -> std::same_as<std::size_t>;
            { v.model() } -> std::convertible_to<
                typename std::remove_cvref_t<V>::model_type *>;
            { v.to_view() } -> std::same_as<
                views::view<typename std::remove_cvref_t<V>::model_type>>;
        };

    } // namespace concepts

    namespace views
    {

        // 类型唯一的视图表达式：Base/Stage 只用于类型，resolved 是实际数据。
        template <concepts::view Base, class Stage>
        struct view_expr
        {
            using model_type = typename Base::model_type;
            using base_type = Base;
            using stage_type = Stage;

            view<model_type> resolved;

            explicit view_expr(view<model_type> v) : resolved(std::move(v)) {}

            model::cell at(std::size_t r, std::size_t c) const
            {
                return resolved.at(r, c);
            }

            std::size_t key(std::size_t r) const
            {
                return resolved.key(r);
            }

            std::size_t column_key(std::size_t c) const
            {
                return resolved.column_key(c);
            }

            std::size_t size() const
            {
                return resolved.size();
            }

            std::size_t width() const
            {
                return resolved.width();
            }

            model_type *model() const noexcept
            {
                return resolved.owner;
            }

            view<model_type> to_view() const &
            {
                return resolved;
            }

            view<model_type> to_view() &&
            {
                return std::move(resolved);
            }
        };

        // CRTP 标签：只有继承它的 closure 才能参与 |。
        template <class Derived>
        struct view_adaptor_closure
        {
        };

        // 通用管线入口：左边 view，右边 closure。
        template <concepts::view View, class Closure>
            requires(std::derived_from<
                         std::decay_t<Closure>,
                         view_adaptor_closure<std::decay_t<Closure>>> &&
                     requires(View &&v, Closure &&c) {
                         {
                             std::forward<Closure>(c)(
                                 std::forward<View>(v))
                         } -> concepts::view;
                     })
        auto operator|(View &&v, Closure &&c)
        {
            return std::forward<Closure>(c)(std::forward<View>(v));
        }

        // ── sort ──────────────────────────────────────────────────────
        // 直接：sort<"price">(v)
        // 管线：v | sort<"price">
        namespace detail
        {
            template <static_string Name, concepts::model Model>
            void sort_inplace(Model &m, view<Model> &v, bool asc)
            {
                constexpr auto Col = Model::template column_id<Name>();
                static_assert(Col < Model::column_count,
                              "unknown column name");
                using T = typename Model::template column_type<Col>;

                std::ranges::stable_sort(
                    v.rows, [&](std::size_t a, std::size_t b) {
                        const T &x = m.template get_ref<Col>(a);
                        const T &y = m.template get_ref<Col>(b);
                        return asc ? x < y : y < x;
                    });
            }
        } // namespace detail

        template <static_string Name>
        struct sort_stage
        {
        };

        template <static_string Name>
        struct sort_closure : view_adaptor_closure<sort_closure<Name>>
        {
            bool asc = true;

            constexpr explicit sort_closure(bool a = true) : asc(a) {}

            template <concepts::view View>
            auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using model_type = typename base_type::model_type;

                view<model_type> out =
                    std::forward<View>(v).to_view();
                detail::sort_inplace<Name>(*out.owner, out, asc);
                return view_expr<base_type, sort_stage<Name>>{
                    std::move(out)};
            }

            template <concepts::view View>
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
        // 直接：filter<"qty">(v, pred)
        // 管线：v | filter<"qty">(pred)
        namespace detail
        {
            template <static_string Name, concepts::model Model,
                      class Pred>
            void filter_inplace(Model &m, view<Model> &v,
                                const Pred &pred)
            {
                constexpr auto Col = Model::template column_id<Name>();
                static_assert(Col < Model::column_count,
                              "unknown column name");

                v.rows.erase(
                    std::remove_if(v.rows.begin(), v.rows.end(),
                                   [&](std::size_t r) {
                                       return !pred(
                                           m.template get_ref<Col>(r));
                                   }),
                    v.rows.end());
            }
        } // namespace detail

        template <static_string Name, class Pred>
        struct filter_stage
        {
        };

        template <static_string Name, class Pred>
        struct filter_closure
            : view_adaptor_closure<filter_closure<Name, Pred>>
        {
            Pred pred;

            explicit filter_closure(Pred p) : pred(std::move(p)) {}

            template <concepts::view View>
            auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using model_type = typename base_type::model_type;

                view<model_type> out =
                    std::forward<View>(v).to_view();
                detail::filter_inplace<Name>(*out.owner, out, pred);
                return view_expr<base_type, filter_stage<Name, Pred>>{
                    std::move(out)};
            }
        };

        template <static_string Name>
        struct filter_fn
        {
            template <concepts::view View, class Pred>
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
        // 直接：project<"id", "qty">(v)
        // 管线：v | project<"id", "qty">
        namespace detail
        {
            template <static_string... Names, concepts::model Model>
            void project_inplace(view<Model> &v)
            {
                static_assert(sizeof...(Names) > 0,
                              "project needs at least one column");
                static_assert(
                    (... && (Model::template column_id<Names>() <
                             Model::column_count)),
                    "unknown column name");

                v.cols = {static_cast<std::size_t>(
                    Model::template column_id<Names>())...};
            }
        } // namespace detail

        template <static_string... Names>
        struct project_stage
        {
        };

        template <static_string... Names>
        struct project_closure
            : view_adaptor_closure<project_closure<Names...>>
        {
            template <concepts::view View>
            auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using model_type = typename base_type::model_type;

                view<model_type> out =
                    std::forward<View>(v).to_view();
                detail::project_inplace<Names...>(out);
                return view_expr<base_type, project_stage<Names...>>{
                    std::move(out)};
            }
        };

        template <static_string... Names>
        inline constexpr project_closure<Names...> project{};

        // ── limit ─────────────────────────────────────────────────────
        // 直接：limit(v, offset, count)
        // 管线：v | limit(offset, count)
        //
        // 窗口视图：只保存 offset/count，at() 映射到 base，不复制 rows。
        template <concepts::view Base>
        struct limit_view
        {
            using model_type = typename Base::model_type;

            Base base;
            std::size_t offset{};
            std::size_t count{};

            limit_view(Base b, std::size_t o, std::size_t c)
                : base(std::move(b)), offset(o), count(c)
            {
            }

            std::size_t size() const
            {
                const std::size_t n = base.size();
                return offset >= n ? 0 : std::min(count, n - offset);
            }

            model::cell at(std::size_t r, std::size_t c) const
            {
                assert(r < size());
                return base.at(offset + r, c);
            }

            std::size_t key(std::size_t r) const
            {
                assert(r < size());
                return base.key(offset + r);
            }

            std::size_t column_key(std::size_t c) const
            {
                return base.column_key(c);
            }

            std::size_t width() const
            {
                return base.width();
            }

            model_type *model() const noexcept
            {
                return base.model();
            }

            // 只有后面还要接 stage 时才物化。
            view<model_type> to_view() const &
            {
                view<model_type> out;
                out.owner = base.model();
                out.cols.resize(base.width());
                for (std::size_t c = 0; c < base.width(); ++c)
                    out.cols[c] = base.column_key(c);

                const std::size_t n = size();
                out.rows.resize(n);
                for (std::size_t r = 0; r < n; ++r)
                    out.rows[r] = base.key(offset + r);
                return out;
            }
        };

        struct limit_closure : view_adaptor_closure<limit_closure>
        {
            std::size_t offset{};
            std::size_t count{};

            constexpr limit_closure(std::size_t o, std::size_t c)
                : offset(o), count(c)
            {
            }

            template <concepts::view View>
            auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                return limit_view<base_type>{std::forward<View>(v),
                                             offset, count};
            }
        };

        struct limit_fn
        {
            template <concepts::view View>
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

        template <concepts::model Model, class F>
        void apply(Model &m, model::cell c, handle<F> &h)
        {
            m.visit(c, [&](auto *p) { h.fn(p, c); });
        }

    } // namespace handle

    namespace concepts
    {

        template <class H, class M>
        concept handle = requires(H &h, M &m, typename M::cell c) {
            tbl::handle::apply(m, c, h);
        };

    } // namespace concepts

    // ── effect：终端 run()，把 view + handles 变成输出 ────────────────
    namespace effect
    {

        template <concepts::view View, class... Hs>
            requires(concepts::handle<Hs, typename View::model_type> && ...)
        struct effect
        {
            View view;
            std::tuple<Hs...> handles;

            void run() const
            {
                auto &m = *view.model();
                for (std::size_t r = 0; r < view.size(); ++r)
                {
                    for (std::size_t c = 0; c < view.width(); ++c)
                    {
                        model::cell cv = view.at(r, c);
                        m.visit(cv, [&](auto *p) {
                            std::apply(
                                [&](auto &...h) {
                                    (h.fn(p, cv), ...);
                                },
                                handles);
                        });
                    }
                }
            }
        };

        template <concepts::view View, class... Hs>
        auto make(View v, Hs... hs)
        {
            return effect<View, Hs...>{std::move(v),
                                      std::make_tuple(std::move(hs)...)};
        }

    } // namespace effect

    namespace concepts
    {

        template <class E>
        concept effect = requires(E &e) {
            { e.run() } -> std::same_as<void>;
        };

    } // namespace concepts

    // demo helper：打印一个 view，render 本身是 handle。
    template <concepts::view View, class F>
    void print_view(std::string_view title, const View &v,
                    handle::handle<F> &render)
    {
        auto *m = v.model();
        std::cout << "\n--- " << title << " ---\n";
        for (std::size_t r = 0; r < v.size(); ++r)
        {
            std::cout << "  key=" << v.key(r);
            for (std::size_t c = 0; c < v.width(); ++c)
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

    static_assert(concepts::model<table_type>);

    table_type m(5);
    const double prices[] = {12.5, 7.0, 30.0, 7.0, 19.5};
    const std::int64_t qtys[] = {3, 8, 1, 8, 5};
    for (std::size_t i = 0; i < 5; ++i)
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

    static_assert(concepts::view<decltype(all)>);
    static_assert(concepts::view<decltype(v1)>);
    static_assert(concepts::view<decltype(v2)>);
    static_assert(concepts::view<decltype(v3)>);
    static_assert(concepts::view<decltype(v4)>);

    print_view("all", all, render);
    print_view("sort<price>", v1, render);
    print_view("filter<qty>=5", v2, render);
    print_view("project<id,qty>", v3, render);
    print_view("limit(1,3)", v4, render);

    // 管线：通用 operator| + closure。
    auto piped = views::make(m) | views::sort<"price"> |
                 views::filter<"qty">(qty5) |
                 views::project<"id", "qty"> | views::limit(1, 2);

    static_assert(concepts::view<decltype(piped)>);

    print_view("pipe: sort<price> | filter<qty> | project<id,qty> | "
               "limit(1,2)",
               piped, render);

    using pipe_type = decltype(piped);
    static_assert(std::is_same_v<
                  pipe_type,
                  views::limit_view<
                      views::view_expr<
                          views::view_expr<
                              views::view_expr<
                                  views::view<table_type>,
                                  views::sort_stage<"price">>,
                              views::filter_stage<"qty", decltype(qty5)>>,
                          views::project_stage<"id", "qty">>>>);

    // view_expr 只携带类型链，对象和普通 view 一样大。
    using one_expr =
        views::view_expr<views::view<table_type>, views::sort_stage<"price">>;
    static_assert(sizeof(one_expr) == sizeof(views::view<table_type>));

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
    for (std::size_t cc = 0; cc < r0.size(); ++cc)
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

    // effect：view + 多个 handle 的终端。
    int visited = 0;
    double sum = 0.0;
    auto count = handle::make([&](auto *, model::cell) { ++visited; });
    auto add = handle::make([&](auto *p, model::cell) {
        using T = std::remove_pointer_t<decltype(p)>;
        if constexpr (std::is_arithmetic_v<T>)
            sum += static_cast<double>(*p);
    });

    auto eff = effect::make(piped, count, add);
    static_assert(concepts::effect<decltype(eff)>);
    eff.run();

    std::cout << "\n[effect]\n";
    std::cout << "  visited=" << visited << " sum=" << sum << "\n";

    return 0;
}
