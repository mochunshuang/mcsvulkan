#pragma once

// 第一步：Row -> SoA 列存。
// 每个字段生成一个 std::vector<字段类型>，成员名和顺序与 Row 完全一致。
//
//   struct row_type { std::int64_t id; std::string name; ... };
//   using columns = mcs::vulkan::table::columns_of<row_type>;
//   // columns == struct {
//   //     std::vector<std::int64_t> id;
//   //     std::vector<std::string>  name;
//   //     ...
//   // };
//
// 生成方式：static_nsdms_of 枚举成员 -> substitute 把字段类型 T 换成
// column_of_t<T> -> define_aggregate 落地。列类型映射只有一个出口。

#include <meta>
#include <cassert>
#include <cstddef>
#include <ranges>
#include <utility>
#include <vector>

#include "head.hpp"
#include "../../../include/detail/meta/nsdms_spec_transformed.hpp"

namespace mcs::vulkan::table
{
    // 存储类型的唯一映射点。
    // 以后换 pmr、enum 存 underlying、string 换 pool ref，都只改这里。
    template <class T>
    using column_of_t = std::vector<T>;

    namespace detail
    {
        template <class Row>
        struct columns_of_impl
        {
            struct type;
            consteval
            {
                std::meta::define_aggregate(
                    ^^type,
                    meta::nsdms_spec_transformed(
                        ^^Row, [](std::meta::info field_type) -> std::meta::info {
                            return std::meta::substitute(^^column_of_t, {field_type});
                        }));
            }
        };
    } // namespace detail

    // Row 的列存类型：与 Row 同序同名，成员类型 = std::vector<字段类型>
    template <class Row>
    using columns_of = typename detail::columns_of_impl<Row>::type;

    template <class Row>
    inline constexpr auto column_members = meta::static_nsdms_of(^^Row);

    template <class Row>
    inline constexpr std::size_t column_count = column_members<Row>.size();

    template <class Row, meta::static_string Name>
    consteval std::size_t column_id()
    {
        template for (constexpr auto I : std::views::indices(column_count<Row>))
        {
            constexpr auto m = column_members<Row>[I];
            if (std::meta::identifier_of(m) == Name.view())
                return I;
        }
        return column_count<Row>;
    }

    // 最小的表壳：列 + 行数/容量不变量。
    // 这一版只做 append，不做 view；view 的索引层下一步再加。
    template <class Row>
    class soa_table
    {
      public:
        using row_type = Row;
        using columns_type = columns_of<Row>;

        static constexpr std::size_t column_count =
            mcs::vulkan::table::column_count<Row>;

        // Row 的成员和生成列的成员是同名同序的两组 info；
        // 拼接必须用各自类型的成员，不能混用。
        static constexpr auto row_members = meta::static_nsdms_of(^^Row);
        static constexpr auto stored_members = meta::static_nsdms_of(^^columns_type);

        soa_table() = default;
        soa_table(const soa_table &) = default;
        soa_table &operator=(const soa_table &) = default;
        soa_table(soa_table &&other) noexcept
            : columns_(std::move(other.columns_)),
              size_(std::exchange(other.size_, 0)),
              capacity_(std::exchange(other.capacity_, 0))
        {
        }
        soa_table &operator=(soa_table &&other) noexcept
        {
            if (this != &other)
            {
                columns_ = std::move(other.columns_);
                size_ = std::exchange(other.size_, 0);
                capacity_ = std::exchange(other.capacity_, 0);
            }
            return *this;
        }
        ~soa_table() = default;

        std::size_t size() const noexcept
        {
            return size_;
        }
        bool empty() const noexcept
        {
            return size_ == 0;
        }
        std::size_t capacity() const noexcept
        {
            return capacity_;
        }

        columns_type &columns() noexcept
        {
            return columns_;
        }
        const columns_type &columns() const noexcept
        {
            return columns_;
        }

        void reserve(std::size_t n)
        {
            if (n <= capacity_)
                return;
            template for (constexpr auto I : std::views::indices(column_count))
            {
                constexpr auto m = stored_members[I];
                columns_.[:m:].reserve(n);
            }
            capacity_ = n;
        }

        template <std::size_t I>
        auto &column() noexcept
        {
            static_assert(I < column_count, "column index out of range");
            constexpr auto m = stored_members[I];
            return columns_.[:m:];
        }

        template <std::size_t I>
        const auto &column() const noexcept
        {
            static_assert(I < column_count, "column index out of range");
            constexpr auto m = stored_members[I];
            return columns_.[:m:];
        }

        template <meta::static_string Name>
        auto &column() noexcept
        {
            constexpr auto I = column_id<Row, Name>();
            static_assert(I < column_count, "unknown column name");
            return column<I>();
        }

        template <meta::static_string Name>
        const auto &column() const noexcept
        {
            constexpr auto I = column_id<Row, Name>();
            static_assert(I < column_count, "unknown column name");
            return column<I>();
        }

        void push_back(const Row &row)
        {
            Row copy = row; // 先完整复制，失败时表不变
            push_back(std::move(copy));
        }

        void push_back(Row &&row)
        {
            grow(size_ + 1);
            template for (constexpr auto I : std::views::indices(column_count))
            {
                constexpr auto stored = stored_members[I];
                constexpr auto field = row_members[I];
                columns_.[:stored:].push_back(std::move(row.[:field:]));
            }
            ++size_;
        }

        void set_row(std::size_t i, const Row &row)
        {
            assert(i < size_);
            template for (constexpr auto I : std::views::indices(column_count))
            {
                constexpr auto stored = stored_members[I];
                constexpr auto field = row_members[I];
                columns_.[:stored:][i] = row.[:field:];
            }
        }

        Row to_row(std::size_t i) const
        {
            assert(i < size_);
            Row row{};
            template for (constexpr auto I : std::views::indices(column_count))
            {
                constexpr auto stored = stored_members[I];
                constexpr auto field = row_members[I];
                row.[:field:] = columns_.[:stored:][i];
            }
            return row;
        }

        void clear() noexcept
        {
            template for (constexpr auto I : std::views::indices(column_count))
            {
                constexpr auto m = stored_members[I];
                columns_.[:m:].clear();
            }
            size_ = 0;
        }

      private:
        void grow(std::size_t n)
        {
            if (n <= capacity_)
                return;
            std::size_t cap = capacity_ == 0 ? 4 : capacity_ * 2;
            while (cap < n)
                cap *= 2;
            reserve(cap);
        }

        columns_type columns_{};
        std::size_t size_{};
        std::size_t capacity_{};
    };

} // namespace mcs::vulkan::table
