#pragma once

// 三个角色，单一责任：
//
//   table_views<Row>   只拥有 table* + std::vector<std::uint32_t> index；读写原数据
//   ops_views::*       独立操作结构体，自己存状态，只改 index
//   run_views          只做组合：view 从参数进来，Ops 从参数进来
//
// run_views 两个重载：
//   run_views(view, ops...)
//       编译期顺序，按参数顺序执行全部 Op
//   run_views(view, program, ops...)
//       运行时选择/排序，program 是 op 在参数包里的位置
//
// 不持有 base，不拷贝 view。调用者想保留原顺序就自己拷一份 table_views。

#include <meta>
#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <numeric>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "soa_columns.hpp"

namespace mcs::vulkan::table
{
    template <class Row, std::size_t I>
    using field_type = [:std::meta::type_of(column_members<Row>[I]):];

    // ── 列访问器：物理列 base + 共享 index 的游标 ─────────────────
    template <class T>
    class column_accessor
    {
      public:
        using value_type = std::remove_const_t<T>;

        column_accessor() = default;
        column_accessor(T *base, const std::uint32_t *index,
                        std::size_t size) noexcept
            : base_(base), index_(index), size_(size)
        {
        }

        T &operator[](std::size_t i) const noexcept
        {
            return base_[index_[i]];
        }
        T &raw(std::size_t physical) const noexcept
        {
            return base_[physical];
        }

        std::size_t size() const noexcept
        {
            return size_;
        }
        bool empty() const noexcept
        {
            return size_ == 0;
        }

        struct iterator
        {
            using value_type = std::remove_const_t<T>;
            using reference = const value_type &;
            using difference_type = std::ptrdiff_t;
            using iterator_concept = std::forward_iterator_tag;
            using iterator_category = std::forward_iterator_tag;

            const value_type *base{};
            const std::uint32_t *index{};
            std::ptrdiff_t i{};

            reference operator*() const noexcept
            {
                return base[index[i]];
            }
            iterator &operator++() noexcept
            {
                ++i;
                return *this;
            }
            iterator operator++(int) noexcept
            {
                auto tmp = *this;
                ++i;
                return tmp;
            }
            friend bool operator==(const iterator &a, const iterator &b) noexcept
            {
                return a.i == b.i;
            }
            friend bool operator!=(const iterator &a, const iterator &b) noexcept
            {
                return a.i != b.i;
            }
        };

        iterator begin() const noexcept
        {
            return {base_, index_, 0};
        }
        iterator end() const noexcept
        {
            return {base_, index_, static_cast<std::ptrdiff_t>(size_)};
        }

      private:
        T *base_{};
        const std::uint32_t *index_{};
        std::size_t size_{};
    };

    // ── row_ref：反射生成的全引用结构体 ─────────────────────────────
    namespace detail
    {
        template <class T>
        using lref_t = T &;

        template <class Row>
        struct row_ref_impl
        {
            struct type;
            consteval
            {
                std::vector<std::meta::info> specs;
                template for (constexpr auto I :
                              std::views::indices(column_count<Row>))
                {
                    constexpr auto m = column_members<Row>[I];
                    constexpr auto ref_type = std::meta::substitute(
                        ^^lref_t, {std::meta::type_of(m)});
                    specs.push_back(std::meta::data_member_spec(
                        ref_type, {.name = std::meta::identifier_of(m)}));
                }
                std::meta::define_aggregate(^^type, specs);
            }
        };
    } // namespace detail

    template <class Row>
    using row_ref = typename detail::row_ref_impl<Row>::type;

    template <class Row>
    row_ref<Row> make_row_ref(soa_table<Row> &table, std::uint32_t physical)
    {
        auto &&[...cols] = table.columns();
        return row_ref<Row>{cols[physical]...};
    }

    // ── 角色 1：table_views ─────────────────────────────────────────
    template <class Row>
    class table_views
    {
      public:
        using row_type = Row;
        using table_type = soa_table<Row>;
        using index_type = std::uint32_t;

        static constexpr std::size_t column_count = table_type::column_count;

        explicit table_views(table_type &table) : table_(&table)
        {
            index_.resize(table.size());
            std::iota(index_.begin(), index_.end(), index_type{0});
        }

        table_views(table_type &table, std::vector<index_type> index)
            : table_(&table), index_(std::move(index))
        {
        }

        std::size_t size() const noexcept
        {
            return index_.size();
        }
        bool empty() const noexcept
        {
            return index_.empty();
        }

        index_type key(std::size_t i) const noexcept
        {
            return index_[i];
        }

        const std::vector<index_type> &index() const noexcept
        {
            return index_;
        }
        std::vector<index_type> &index() noexcept
        {
            return index_;
        }

        table_type &table() noexcept
        {
            return *table_;
        }
        const table_type &table() const noexcept
        {
            return *table_;
        }

        row_ref<Row> operator[](std::size_t i)
        {
            return make_row_ref(*table_, index_[i]);
        }

        template <std::size_t I>
        column_accessor<field_type<Row, I>> column() noexcept
        {
            auto &col = table_->template column<I>();
            return {col.data(), index_.data(), index_.size()};
        }

        template <std::size_t I>
        column_accessor<std::add_const_t<field_type<Row, I>>> column() const noexcept
        {
            const auto &col = std::as_const(*table_).template column<I>();
            return {col.data(), index_.data(), index_.size()};
        }

        template <meta::static_string Name>
        auto column() noexcept
        {
            constexpr auto I = column_id<Row, Name>();
            static_assert(I < table_type::column_count, "unknown column name");
            return column<I>();
        }

        template <meta::static_string Name>
        auto column() const noexcept
        {
            constexpr auto I = column_id<Row, Name>();
            static_assert(I < table_type::column_count, "unknown column name");
            return column<I>();
        }

        // 运行时列号：一次分派，f(column_accessor<T>)；列内仍是 typed 循环
        template <class F>
        bool with_column(std::size_t column, F &&f)
        {
            template for (constexpr auto I : std::views::indices(column_count))
            {
                if (column == I)
                {
                    f(this->template column<I>());
                    return true;
                }
            }
            return false;
        }

        template <class F>
        bool with_column(std::size_t column, F &&f) const
        {
            template for (constexpr auto I : std::views::indices(column_count))
            {
                if (column == I)
                {
                    f(this->template column<I>());
                    return true;
                }
            }
            return false;
        }

        inline static constexpr auto column_names = [] {
            std::array<std::string_view, column_count> names{};
            template for (constexpr auto I : std::views::indices(column_count))
                names[I] = std::meta::identifier_of(column_members<Row>[I]);
            return names;
        }();

        static std::string_view column_name(std::size_t column) noexcept
        {
            return column < column_count ? column_names[column]
                                         : std::string_view{};
        }

        static std::size_t column_index(std::string_view name) noexcept
        {
            for (std::size_t i = 0; i < column_count; ++i)
                if (column_names[i] == name)
                    return i;
            return column_count;
        }

        // 输出/复制：显式物化一行、或当前 view 的所有行
        row_type to_row(std::size_t i) const
        {
            row_type row{};
            template for (constexpr auto I : std::views::indices(column_count))
            {
                constexpr auto m = column_members<Row>[I];
                row.[:m:] =
                    std::as_const(*table_).template column<I>()[index_[i]];
            }
            return row;
        }

        std::vector<row_type> to_rows() const
        {
            std::vector<row_type> out;
            out.reserve(index_.size());
            for (std::size_t i = 0; i < index_.size(); ++i)
                out.push_back(to_row(i));
            return out;
        }

      private:
        table_type *table_{};
        std::vector<index_type> index_;
    };

    // ── 概念：三个角色之间只靠接口约束 ─────────────────────────────
    template <class V>
    concept table_views_like = requires(V &v, const V &cv, std::size_t i) {
        typename V::row_type;
        typename V::index_type;
        { v.index() } -> std::same_as<std::vector<typename V::index_type> &>;
        { cv.index() } -> std::same_as<const std::vector<typename V::index_type> &>;
        { v.table() };
        { v.size() } -> std::convertible_to<std::size_t>;
        { v.key(i) } -> std::convertible_to<typename V::index_type>;
        { v[i] };
        { cv.template column<0>() };
    };

    template <class Op, class Views>
    concept ops_view_like = std::invocable<Op &, Views &>;

    // ── 角色 2：Ops_views ──────────────────────────────────────────
    namespace ops_views
    {
        namespace detail
        {
            struct eq_fn
            {
                template <class A, class B>
                bool operator()(const A &a, const B &b) const
                {
                    return a == b;
                }
            };
            struct ne_fn
            {
                template <class A, class B>
                bool operator()(const A &a, const B &b) const
                {
                    return a != b;
                }
            };
            struct lt_fn
            {
                template <class A, class B>
                bool operator()(const A &a, const B &b) const
                {
                    return a < b;
                }
            };
            struct le_fn
            {
                template <class A, class B>
                bool operator()(const A &a, const B &b) const
                {
                    return a <= b;
                }
            };
            struct gt_fn
            {
                template <class A, class B>
                bool operator()(const A &a, const B &b) const
                {
                    return a > b;
                }
            };
            struct ge_fn
            {
                template <class A, class B>
                bool operator()(const A &a, const B &b) const
                {
                    return a >= b;
                }
            };

            inline char ascii_lower(char c) noexcept
            {
                return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a')
                                            : c;
            }

            inline bool icontains(std::string_view hay,
                                  std::string_view needle) noexcept
            {
                if (needle.empty())
                    return true;
                if (needle.size() > hay.size())
                    return false;
                for (std::size_t i = 0; i + needle.size() <= hay.size(); ++i)
                {
                    bool ok = true;
                    for (std::size_t j = 0; j < needle.size(); ++j)
                        if (ascii_lower(hay[i + j]) != ascii_lower(needle[j]))
                        {
                            ok = false;
                            break;
                        }
                    if (ok)
                        return true;
                }
                return false;
            }
        } // namespace detail

        template <meta::static_string Column>
        struct sort_by
        {
            bool asc = true;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::ranges::stable_sort(
                    view.index(), [&col, asc = asc](std::uint32_t a,
                                                    std::uint32_t b) {
                        return asc ? col[a] < col[b] : col[b] < col[a];
                    });
            }
        };

        template <meta::static_string Column, class Cmp>
        struct sort_with
        {
            Cmp cmp{};
            bool asc = true;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::ranges::stable_sort(
                    view.index(), [&col, &cmp = cmp, asc = asc](std::uint32_t a,
                                                                std::uint32_t b) {
                        return asc ? cmp(col[a], col[b]) : cmp(col[b], col[a]);
                    });
            }
        };

        // 比较类 filter：eq / ne / lt / le / gt / ge
        template <meta::static_string Column, class Cmp,
                  class Value = std::int64_t>
        struct filter_cmp
        {
            Value value{};
            [[no_unique_address]] Cmp cmp{};

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return !cmp(col[p], value);
                });
            }
        };

        template <meta::static_string Column, class Value = std::int64_t>
        using filter_eq = filter_cmp<Column, detail::eq_fn, Value>;
        template <meta::static_string Column, class Value = std::int64_t>
        using filter_ne = filter_cmp<Column, detail::ne_fn, Value>;
        template <meta::static_string Column, class Value = std::int64_t>
        using filter_lt = filter_cmp<Column, detail::lt_fn, Value>;
        template <meta::static_string Column, class Value = std::int64_t>
        using filter_le = filter_cmp<Column, detail::le_fn, Value>;
        template <meta::static_string Column, class Value = std::int64_t>
        using filter_gt = filter_cmp<Column, detail::gt_fn, Value>;
        template <meta::static_string Column, class Value = std::int64_t>
        using filter_ge = filter_cmp<Column, detail::ge_fn, Value>;

        template <meta::static_string Column, class Value = std::int64_t>
        struct filter_between
        {
            Value low{};
            Value high{};

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return !(col[p] >= low && col[p] <= high);
                });
            }
        };

        template <meta::static_string Column, auto... Values>
        struct filter_in
        {
            static_assert(sizeof...(Values) > 0);

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return !((col[p] == Values) || ...);
                });
            }
        };

        template <meta::static_string Column, auto... Values>
        struct filter_not_in
        {
            static_assert(sizeof...(Values) > 0);

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return ((col[p] == Values) || ...);
                });
            }
        };

        template <meta::static_string Column>
        struct filter_text_eq
        {
            std::string value;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return !(col[p] == value);
                });
            }
        };

        template <meta::static_string Column>
        struct filter_text_ne
        {
            std::string value;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return col[p] == value;
                });
            }
        };

        template <meta::static_string Column>
        struct filter_text_contains
        {
            std::string value;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return std::string_view{col[p]}.find(value) ==
                           std::string_view::npos;
                });
            }
        };

        template <meta::static_string Column>
        struct filter_text_starts_with
        {
            std::string value;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return !std::string_view{col[p]}.starts_with(value);
                });
            }
        };

        template <meta::static_string Column>
        struct filter_text_ends_with
        {
            std::string value;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return !std::string_view{col[p]}.ends_with(value);
                });
            }
        };

        template <meta::static_string Column>
        struct filter_text_icontains
        {
            std::string value;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                constexpr auto I = column_id<typename Views::row_type, Column>();
                const auto &col = std::as_const(view.table()).template column<I>();
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return !detail::icontains(col[p], value);
                });
            }
        };

        // 全局搜索：任意一个列包含 value 就保留
        template <meta::static_string... Columns>
        struct filter_text_any_contains
        {
            static_assert(sizeof...(Columns) > 0);
            std::string value;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    const bool any = ((
                        std::string_view{
                            std::as_const(view.table())
                                .template column<Columns>()[p]}
                            .find(value) != std::string_view::npos) ||
                        ...);
                    return !any;
                });
            }
        };

        // 任意谓词：可以跨列，也可以读整行
        template <class Pred>
        struct filter_where
        {
            Pred pred;

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                std::erase_if(view.index(), [&](std::uint32_t p) {
                    return !pred(make_row_ref(view.table(), p));
                });
            }
        };

        // 分页：保留 index 的 [offset, offset + count)
        struct limit
        {
            std::size_t offset{};
            std::size_t count{static_cast<std::size_t>(-1)};

            template <class Views>
                requires table_views_like<Views>
            void operator()(Views &view) const
            {
                auto &index = view.index();
                if (offset >= index.size())
                {
                    index.clear();
                    return;
                }
                if (offset != 0)
                    index.erase(index.begin(),
                                index.begin() +
                                    static_cast<std::ptrdiff_t>(offset));
                if (count < index.size())
                    index.resize(count);
            }
        };
    } // namespace ops_views

    // 编译期 id：Op 在参数包里的位置
    template <class Op, class... Ops>
    consteval std::uint32_t op_id()
    {
        constexpr std::array<bool, sizeof...(Ops)> match{
            std::is_same_v<std::remove_cvref_t<Op>,
                           std::remove_cvref_t<Ops>>...};
        for (std::uint32_t i = 0; i < match.size(); ++i)
            if (match[i])
                return i;
        return static_cast<std::uint32_t>(sizeof...(Ops));
    }

    // 静态 Op 集合：类型先定好，id 就能编译期拿到
    template <class... Ops>
    struct op_set
    {
        static constexpr std::size_t count = sizeof...(Ops);

        template <class Op>
        static consteval std::uint32_t id()
        {
            return op_id<Op, Ops...>();
        }
    };

    // ── 角色 3：run_views，只做组合，view 和 Ops 全从参数来 ────────
    namespace detail
    {
        template <class Views, class... Ops, std::size_t... Is>
        void apply_one(Views &view, std::size_t id, std::index_sequence<Is...>,
                       Ops &...ops)
        {
            const bool matched =
                ((id == Is ? (ops(view), true) : false) || ...);
            if (!matched)
                throw std::out_of_range("run_views: op id out of range");
        }
    } // namespace detail

    // 编译期固定顺序：按参数顺序执行全部 Op
    template <table_views_like Views, class... Ops>
        requires(ops_view_like<Ops, Views> && ...)
    void run_views(Views &view, Ops &&...ops)
    {
        (ops(view), ...);
    }

    // 运行时选择/排序：program 是 op 在参数包里的位置
    template <table_views_like Views, class... Ops>
        requires(ops_view_like<Ops, Views> && ...)
    void run_views(Views &view, std::span<const typename Views::index_type> program,
                   Ops &&...ops)
    {
        for (const auto id : program)
            detail::apply_one(view, static_cast<std::size_t>(id),
                              std::index_sequence_for<Ops...>{}, ops...);
    }

    template <table_views_like Views, class... Ops>
        requires(ops_view_like<Ops, Views> && ...)
    void run_views(Views &view,
                   std::initializer_list<typename Views::index_type> program,
                   Ops &&...ops)
    {
        run_views(view,
                  std::span<const typename Views::index_type>{program.begin(),
                                                               program.size()},
                  std::forward<Ops>(ops)...);
    }

} // namespace mcs::vulkan::table
