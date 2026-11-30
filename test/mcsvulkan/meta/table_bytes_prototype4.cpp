// table_bytes_prototype4.cpp
// C++26 + reflection；编译需要 -std=c++26 -freflection。
//
// 第四版边界：tbl 只提供稳定接口和概念约束。
//
//   tbl::model      : 拥有 datas + schema，按 (row, col) 给出 cell
//   tbl::views      : 非拥有 rows/cols 映射 + adaptor 管线
//   tbl::concepts   : 约束 model / view / handle / effect 如何接入
//
// handle 和 effect 由用户定义，和 main 平级：
//   - 渲染、鼠标、键盘、剪贴板等属于用户侧；
//   - handle 的接口由 tbl::concepts::handle 约束；
//   - effect 的接口由 tbl::concepts::effect 约束；
//   - tbl 本身不实现任何具体 handle/effect。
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

            constexpr T &operator[](std::size_t i) const noexcept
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

            static constexpr auto members = mcs::vulkan::meta::static_nsdms_of(^^Row);
            static constexpr std::size_t column_count = members.size();
            static constexpr std::size_t row_stride = sizeof(Row);

            static constexpr auto columns = [] {
                std::array<column_meta, column_count> out{};
                template for (constexpr auto I : std::views::indices(column_count))
                {
                    constexpr auto m = members[I];
                    static_assert(std::meta::offset_of(m).bits == 0,
                                  "bit-fields are not supported");
                    using T = [:std::meta::type_of(m):];
                    out[I] = {static_string{std::meta::identifier_of(m)},
                              static_cast<std::size_t>(std::meta::offset_of(m).bytes),
                              sizeof(T)};
                }
                return out;
            }();

            std::vector<std::byte> datas;

            constexpr explicit table(std::size_t rows)
            {
                datas.resize(row_stride * rows);
            }

            // 唯一真实 extent：从 datas 派生，不重复保存。
            constexpr std::size_t row_count() const noexcept
            {
                return datas.size() / row_stride;
            }

            constexpr cell at(std::size_t row, std::size_t col) noexcept
            {
                assert(row < row_count());
                assert(col < column_count);
                const column_meta &m = columns[col];
                return {datas.data() + m.offset + row * row_stride, row, col};
            }

            constexpr std::string_view name(std::size_t col) const
            {
                assert(col < column_count);
                return columns[col].name.view();
            }

            template <std::size_t Col>
            using column_type = [:std::meta::type_of(members[Col]):];

            template <std::size_t Col>
            constexpr const column_type<Col> &get_ref(std::size_t row) const noexcept
            {
                static_assert(Col < column_count, "column index out of range");
                assert(row < row_count());
                using T = column_type<Col>;
                return *reinterpret_cast<const T *>(datas.data() + columns[Col].offset +
                                                    row * row_stride);
            }
            template <std::size_t Col>
            constexpr column_type<Col> get(std::size_t row) const noexcept
            {
                return get_ref<Col>(row);
            }

            template <std::size_t Col>
            constexpr void set(std::size_t row, const column_type<Col> &value) noexcept
            {
                static_assert(Col < column_count, "column index out of range");
                assert(row < row_count());
                std::memcpy(datas.data() + columns[Col].offset + row * row_stride, &value,
                            sizeof(value));
            }

            template <std::size_t Col>
            constexpr column_view<column_type<Col>> column() noexcept
            {
                static_assert(Col < column_count, "column index out of range");
                return {datas.data() + columns[Col].offset, row_stride, row_count()};
            }

            constexpr void set_row(std::size_t row, const Row &value) noexcept
            {
                assert(row < row_count());
                std::memcpy(datas.data() + row * row_stride, &value, sizeof(Row));
            }

            template <static_string Name>
            static consteval std::size_t column_id()
            {
                template for (constexpr auto I : std::views::indices(column_count))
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

                static constexpr std::size_t size() noexcept
                {
                    return table::column_count;
                }

                constexpr cell at(std::size_t col) const noexcept
                {
                    return owner->at(row, col);
                }
            };

            constexpr row_view row(std::size_t r) noexcept
            {
                return {this, r};
            }

            template <class F>
            constexpr bool visit(cell c, F &&f)
            {
                template for (constexpr auto I : std::views::indices(column_count))
                {
                    if (c.column_id == I)
                    {
                        using T = [:std::meta::type_of(members[I]):];
                        f(static_cast<T *>(c.data), c);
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
        concept model = requires(M &m, const M &cm, std::size_t r, std::size_t c,
                                 typename M::cell cell) {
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

            constexpr model::cell at(std::size_t r, std::size_t c) const noexcept
            {
                assert(r < rows.size());
                assert(c < cols.size());
                return owner->at(rows[r], cols[c]);
            }

            constexpr std::size_t key(std::size_t r) const noexcept
            {
                assert(r < rows.size());
                return rows[r];
            }

            constexpr std::size_t column_key(std::size_t c) const noexcept
            {
                assert(c < cols.size());
                return cols[c];
            }

            constexpr std::size_t size() const noexcept
            {
                return rows.size();
            }

            constexpr std::size_t width() const noexcept
            {
                return cols.size();
            }

            constexpr Model *model() const noexcept
            {
                return owner;
            }

            constexpr view to_view() const &
            {
                return *this;
            }

            constexpr view to_view() &&
            {
                return std::move(*this);
            }
        };

        template <concepts::model Model>
        constexpr view<Model> make(Model &m)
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
        concept view = requires(const std::remove_cvref_t<V> &v, std::size_t r,
                                std::size_t c) {
            typename std::remove_cvref_t<V>::model_type;
            { v.at(r, c) } -> std::same_as<model::cell>;
            { v.key(r) } -> std::same_as<std::size_t>;
            { v.column_key(c) } -> std::same_as<std::size_t>;
            { v.size() } -> std::same_as<std::size_t>;
            { v.width() } -> std::same_as<std::size_t>;
            {
                v.model()
            } -> std::convertible_to<typename std::remove_cvref_t<V>::model_type *>;
            {
                v.to_view()
            } -> std::same_as<views::view<typename std::remove_cvref_t<V>::model_type>>;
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

            constexpr explicit view_expr(view<model_type> v) noexcept
                : resolved(std::move(v))
            {
            }

            constexpr model::cell at(std::size_t r, std::size_t c) const noexcept
            {
                return resolved.at(r, c);
            }

            constexpr std::size_t key(std::size_t r) const noexcept
            {
                return resolved.key(r);
            }

            constexpr std::size_t column_key(std::size_t c) const noexcept
            {
                return resolved.column_key(c);
            }

            constexpr std::size_t size() const noexcept
            {
                return resolved.size();
            }

            constexpr std::size_t width() const noexcept
            {
                return resolved.width();
            }

            constexpr model_type *model() const noexcept
            {
                return resolved.owner;
            }

            constexpr view<model_type> to_view() const &
            {
                return resolved;
            }

            constexpr view<model_type> to_view() && noexcept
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
            requires(std::derived_from<std::decay_t<Closure>,
                                       view_adaptor_closure<std::decay_t<Closure>>> &&
                     requires(View &&v, Closure &&c) {
                         {
                             std::forward<Closure>(c)(std::forward<View>(v))
                         } -> concepts::view;
                     })
        constexpr auto operator|(View &&v, Closure &&c)
        {
            return std::forward<Closure>(c)(std::forward<View>(v));
        }

        // ── sort ──────────────────────────────────────────────────────
        // 直接：sort<"price">(v)
        // 管线：v | sort<"price">
        namespace detail
        {
            template <static_string Name, concepts::model Model>
            constexpr void sort_inplace(Model &m, view<Model> &v, bool asc)
            {
                constexpr auto Col = Model::template column_id<Name>();
                static_assert(Col < Model::column_count, "unknown column name");
                using T = typename Model::template column_type<Col>;

                std::ranges::stable_sort(v.rows, [&](std::size_t a, std::size_t b) {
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

            constexpr explicit sort_closure(bool a = true) noexcept : asc(a) {}

            template <concepts::view View>
            constexpr auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using model_type = typename base_type::model_type;

                view<model_type> out = std::forward<View>(v).to_view();
                detail::sort_inplace<Name>(*out.owner, out, asc);
                return view_expr<base_type, sort_stage<Name>>{std::move(out)};
            }

            template <concepts::view View>
            constexpr auto operator()(View &&v, bool a) const noexcept
            {
                return sort_closure<Name>{a}(std::forward<View>(v));
            }

            constexpr sort_closure operator()(bool a) const noexcept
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
            template <static_string Name, concepts::model Model, class Pred>
            constexpr void filter_inplace(Model &m, view<Model> &v, const Pred &pred)
            {
                constexpr auto Col = Model::template column_id<Name>();
                static_assert(Col < Model::column_count, "unknown column name");

                v.rows.erase(std::remove_if(v.rows.begin(), v.rows.end(),
                                            [&](std::size_t r) {
                                                return !pred(m.template get_ref<Col>(r));
                                            }),
                             v.rows.end());
            }
        } // namespace detail

        template <static_string Name, class Pred>
        struct filter_stage
        {
        };

        template <static_string Name, class Pred>
        struct filter_closure : view_adaptor_closure<filter_closure<Name, Pred>>
        {
            Pred pred;

            constexpr explicit filter_closure(Pred p) noexcept : pred(std::move(p)) {}

            template <concepts::view View>
            constexpr auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using model_type = typename base_type::model_type;

                view<model_type> out = std::forward<View>(v).to_view();
                detail::filter_inplace<Name>(*out.owner, out, pred);
                return view_expr<base_type, filter_stage<Name, Pred>>{std::move(out)};
            }
        };

        template <static_string Name>
        struct filter_fn
        {
            template <concepts::view View, class Pred>
            constexpr auto operator()(View &&v, Pred &&pred) const noexcept
            {
                return filter_closure<Name, std::decay_t<Pred>>{std::forward<Pred>(pred)}(
                    std::forward<View>(v));
            }

            template <class Pred>
            constexpr auto operator()(Pred &&pred) const noexcept
            {
                return filter_closure<Name, std::decay_t<Pred>>{std::forward<Pred>(pred)};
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
            constexpr void project_inplace(view<Model> &v)
            {
                static_assert(sizeof...(Names) > 0, "project needs at least one column");
                static_assert(
                    (... && (Model::template column_id<Names>() < Model::column_count)),
                    "unknown column name");

                v.cols = {
                    static_cast<std::size_t>(Model::template column_id<Names>())...};
            }
        } // namespace detail

        template <static_string... Names>
        struct project_stage
        {
        };

        template <static_string... Names>
        struct project_closure : view_adaptor_closure<project_closure<Names...>>
        {
            template <concepts::view View>
            constexpr auto operator()(View &&v) const
            {
                using base_type = std::decay_t<View>;
                using model_type = typename base_type::model_type;

                view<model_type> out = std::forward<View>(v).to_view();
                detail::project_inplace<Names...>(out);
                return view_expr<base_type, project_stage<Names...>>{std::move(out)};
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

            constexpr limit_view(Base b, std::size_t o, std::size_t c) noexcept
                : base(std::move(b)), offset(o), count(c)
            {
            }

            constexpr std::size_t size() const noexcept
            {
                const std::size_t n = base.size();
                return offset >= n ? 0 : std::min(count, n - offset);
            }

            constexpr model::cell at(std::size_t r, std::size_t c) const noexcept
            {
                assert(r < size());
                return base.at(offset + r, c);
            }

            constexpr std::size_t key(std::size_t r) const noexcept
            {
                assert(r < size());
                return base.key(offset + r);
            }

            constexpr std::size_t column_key(std::size_t c) const noexcept
            {
                return base.column_key(c);
            }

            constexpr std::size_t width() const noexcept
            {
                return base.width();
            }

            constexpr model_type *model() const noexcept
            {
                return base.model();
            }

            // 只有后面还要接 stage 时才物化。
            constexpr view<model_type> to_view() const & noexcept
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

            constexpr limit_closure(std::size_t o, std::size_t c) noexcept
                : offset(o), count(c)
            {
            }

            template <concepts::view View>
            constexpr auto operator()(View &&v) const noexcept
            {
                using base_type = std::decay_t<View>;
                return limit_view<base_type>{std::forward<View>(v), offset, count};
            }
        };

        struct limit_fn
        {
            template <concepts::view View>
            constexpr auto operator()(View &&v, std::size_t offset,
                                      std::size_t count) const noexcept
            {
                return limit_closure{offset, count}(std::forward<View>(v));
            }

            constexpr limit_closure operator()(std::size_t offset,
                                               std::size_t count) const noexcept
            {
                return {offset, count};
            }
        };

        inline constexpr limit_fn limit{};

    } // namespace views

    namespace concepts
    {

        // handle 是用户提供的 (T*, cell) 消费者。
        // tbl 只要求：把 handle 交给 model.visit，它能为每个列类型调用。
        template <class H, class M>
        concept handle = requires(M &m, typename M::cell c, H &h) {
            { m.visit(c, h) } -> std::same_as<bool>;
        };

        // effect 是用户提供的终端：
        //   effect(view) -> output/side effect
        // tbl 不知道 output 的具体类型，也不拥有 effect。
        template <class E, class V>
        concept effect =
            concepts::view<V> && requires(E &e, const std::remove_cvref_t<V> &v) {
                { e(v) };
            };

    } // namespace concepts

} // namespace tbl

// ── demo：Row 的字段就是 schema ────────────────────────────────────────
struct row
{
    std::int64_t id;
    double price;
    std::int64_t qty;
};

// ── user：渲染/输入/effect 属于用户侧，和 main 平级 ──────────────────
namespace user
{

    template <tbl::concepts::view View, class H>
    constexpr void print_view(std::string_view title, const View &v, H &render)
    {
        auto *m = v.model();
        std::cout << "\n--- " << title << " ---\n";
        for (std::size_t r = 0; r < v.size(); ++r)
        {
            std::cout << "  key=" << v.key(r);
            for (std::size_t c = 0; c < v.width(); ++c)
            {
                tbl::model::cell cv = v.at(r, c);
                std::cout << " " << m->name(cv.column_id) << "=";
                m->visit(cv, render);
            }
            std::cout << "\n";
        }
    }

    template <tbl::concepts::view View, class... Hs>
    constexpr void run_effect(const View &v, std::tuple<Hs...> &hs)
    {
        auto &m = *v.model();
        for (std::size_t r = 0; r < v.size(); ++r)
        {
            for (std::size_t c = 0; c < v.width(); ++c)
            {
                tbl::model::cell cv = v.at(r, c);
                m.visit(cv, [&](auto *p, tbl::model::cell) {
                    std::apply([&](auto &...h) { (h(p, cv), ...); }, hs);
                });
            }
        }
    }

} // namespace user

#ifndef TBL_PROTOTYPE4_NO_MAIN
int main()
{
    using namespace tbl;
    using table_type = model::table<row>;

    static_assert(concepts::model<table_type>);

    table_type m(5);
    const double prices[] = {12.5, 7.0, 30.0, 7.0, 19.5};
    const std::int64_t qtys[] = {3, 8, 1, 8, 5};
    for (std::size_t i = 0; i < 5; ++i)
        m.set_row(i, row{static_cast<std::int64_t>(i) + 1, prices[i], qtys[i]});

    std::cout << "[schema]\n";
    template for (constexpr auto I : std::views::indices(table_type::column_count))
    {
        std::cout << "  " << table_type::columns[I].name
                  << " offset=" << table_type::columns[I].offset
                  << " size=" << table_type::columns[I].size << "\n";
    }

    auto render = [](auto *p, model::cell) {
        std::cout << *p;
    };

    static_assert(concepts::handle<decltype(render), table_type>);

    auto qty5 = [](std::int64_t q) {
        return q >= 5;
    };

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

    user::print_view("all", all, render);
    user::print_view("sort<price>", v1, render);
    user::print_view("filter<qty>=5", v2, render);
    user::print_view("project<id,qty>", v3, render);
    user::print_view("limit(1,3)", v4, render);

    // 管线：通用 operator| + closure。
    auto piped = views::make(m) | views::sort<"price"> | views::filter<"qty">(qty5) |
                 views::project<"id", "qty"> | views::limit(1, 2);

    static_assert(concepts::view<decltype(piped)>);

    user::print_view("pipe: sort<price> | filter<qty> | project<id,qty> | "
                     "limit(1,2)",
                     piped, render);

    using pipe_type = decltype(piped);
    static_assert(
        std::is_same_v<pipe_type,
                       views::limit_view<views::view_expr<
                           views::view_expr<views::view_expr<views::view<table_type>,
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
    std::cout << "  row_id=" << c.row_id << " column_id=" << c.column_id << "\n  value=";
    m.visit(c, render);
    std::cout << "\n";

    auto set_double = [](auto *p, model::cell) {
        using T = std::remove_pointer_t<decltype(p)>;
        if constexpr (std::is_same_v<T, double>)
            *p = 99.5;
    };
    static_assert(concepts::handle<decltype(set_double), table_type>);
    m.visit(c, set_double);
    std::cout << "  after set=";
    m.visit(c, render);
    std::cout << "\n";

    std::istringstream in("42.5");
    auto input_double = [&](auto *p, model::cell) {
        using T = std::remove_pointer_t<decltype(p)>;
        if constexpr (std::is_same_v<T, double>)
            in >> *p;
    };
    static_assert(concepts::handle<decltype(input_double), table_type>);
    m.visit(c, input_double);
    std::cout << "  after input=";
    m.visit(c, render);
    std::cout << "\n";

    auto r0 = m.row(0);
    std::cout << "\n[row_view]\n";
    for (std::size_t cc = 0; cc < r0.size(); ++cc)
    {
        model::cell cv = r0.at(cc);
        std::cout << "  " << m.name(cc) << "=";
        m.visit(cv, render);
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
    auto count = [&](auto *, model::cell) {
        ++visited;
    };
    auto add = [&](auto *p, model::cell) {
        using T = std::remove_pointer_t<decltype(p)>;
        if constexpr (std::is_arithmetic_v<T>)
            sum += static_cast<double>(*p);
    };
    static_assert(concepts::handle<decltype(count), table_type>);
    static_assert(concepts::handle<decltype(add), table_type>);

    auto handles = std::make_tuple(count, add);
    auto eff = [&](auto const &v) {
        user::run_effect(v, handles);
    };
    static_assert(concepts::effect<decltype(eff), decltype(piped)>);
    eff(piped);

    std::cout << "\n[effect]\n";
    std::cout << "  visited=" << visited << " sum=" << sum << "\n";

    return 0;
}
#endif // TBL_PROTOTYPE4_NO_MAIN
