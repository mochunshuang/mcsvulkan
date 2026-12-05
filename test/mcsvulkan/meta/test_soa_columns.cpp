// SoA 列存测试：row_type 的每个字段 -> 一个 std::vector<字段类型>
//
// 编译（GCC 16.1）：
//   g++ -std=c++26 -freflection test_soa_columns.cpp -o output\test_soa_columns.exe
//
// 覆盖：
//   1. 生成类型的成员类型/成员数/列名索引（static_assert）
//   2. push_back / reserve / set_row / to_row / clear
//   3. 预分配容量内追加不重分配（列 data 指针不变）
//   4. 每列长度始终等于表行数

#include <cstdint>
#include <iostream>
#include <ranges>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "soa_columns.hpp"

namespace
{
    enum class Status
    {
        ready,
        busy,
        error
    };

    enum class Kind
    {
        gltf,
        png,
        bin,
        json
    };

    struct row_type
    {
        std::int64_t id;
        std::string name;
        Status status;
        std::int64_t size_bytes;
        std::string modified_at; // ISO 8601 UTC
        Kind kind;
        std::string path;
    };

} // namespace

using mcs::vulkan::table::column_count;
using mcs::vulkan::table::column_id;
using mcs::vulkan::table::column_members;
using mcs::vulkan::table::columns_of;
using mcs::vulkan::table::soa_table;

using columns_type = columns_of<row_type>;
using table_type = soa_table<row_type>;

// ── 1. 生成结果：每个字段一个 std::vector<字段类型> ──────────────────
static_assert(std::is_aggregate_v<columns_type>);
static_assert(column_count<row_type> == 7);

static_assert(std::is_same_v<decltype(columns_type{}.id), std::vector<std::int64_t>>);
static_assert(std::is_same_v<decltype(columns_type{}.name), std::vector<std::string>>);
static_assert(std::is_same_v<decltype(columns_type{}.status), std::vector<Status>>);
static_assert(
    std::is_same_v<decltype(columns_type{}.size_bytes), std::vector<std::int64_t>>);
static_assert(
    std::is_same_v<decltype(columns_type{}.modified_at), std::vector<std::string>>);
static_assert(std::is_same_v<decltype(columns_type{}.kind), std::vector<Kind>>);
static_assert(std::is_same_v<decltype(columns_type{}.path), std::vector<std::string>>);

// 成员名与 row_type 完全一致
static_assert(std::meta::identifier_of(column_members<row_type>[0]) == "id");
static_assert(std::meta::identifier_of(column_members<row_type>[1]) == "name");
static_assert(std::meta::identifier_of(column_members<row_type>[2]) == "status");
static_assert(std::meta::identifier_of(column_members<row_type>[3]) == "size_bytes");
static_assert(std::meta::identifier_of(column_members<row_type>[4]) == "modified_at");
static_assert(std::meta::identifier_of(column_members<row_type>[5]) == "kind");
static_assert(std::meta::identifier_of(column_members<row_type>[6]) == "path");

// 列名 -> 列号
static_assert(column_id<row_type, "id">() == 0);
static_assert(column_id<row_type, "name">() == 1);
static_assert(column_id<row_type, "status">() == 2);
static_assert(column_id<row_type, "size_bytes">() == 3);
static_assert(column_id<row_type, "modified_at">() == 4);
static_assert(column_id<row_type, "kind">() == 5);
static_assert(column_id<row_type, "path">() == 6);

// 列访问的返回类型
static_assert(
    std::is_same_v<decltype(std::declval<table_type &>().column<0>()),
                   std::vector<std::int64_t> &>);
static_assert(
    std::is_same_v<decltype(std::declval<const table_type &>().column<0>()),
                   const std::vector<std::int64_t> &>);
static_assert(
    std::is_same_v<decltype(std::declval<table_type &>().column<"path">()),
                   std::vector<std::string> &>);

// ── 测试工具 ─────────────────────────────────────────────────────────
namespace
{
    int failures = 0;

    void check(bool ok, const char *what)
    {
        if (!ok)
        {
            std::cerr << "FAIL: " << what << '\n';
            ++failures;
        }
    }

    template <class Table>
    bool all_columns_match_size(const Table &t)
    {
        bool ok = true;
        template for (constexpr auto I : std::views::indices(Table::column_count))
        {
            ok = ok && (t.template column<I>().size() == t.size());
        }
        return ok;
    }
} // namespace

int main()
{
    table_type table;
    std::cout << "columns_of<row_type>: " << table_type::column_count
              << " vectors, sizeof = " << sizeof(columns_type) << '\n';

    // reserve：所有列一起预留
    table.reserve(8);
    check(table.capacity() >= 8, "reserve(8)");
    check(table.size() == 0 && table.empty(), "empty table");
    check(all_columns_match_size(table), "empty columns size");

    // 前 3 行在容量内追加
    const row_type alpha{1,
                         "alpha",
                         Status::ready,
                         1024,
                         "2026-10-10T09:30:00Z",
                         Kind::gltf,
                         "/assets/a.gltf"};
    table.push_back(alpha); // const&
    table.push_back(row_type{2,
                             "beta",
                             Status::busy,
                             2048,
                             "2026-10-11T10:00:00Z",
                             Kind::png,
                             "/assets/b.png"}); // &&
    table.push_back(row_type{3,
                             "gamma",
                             Status::error,
                             4096,
                             "2026-10-12T11:30:00Z",
                             Kind::json,
                             "/assets/c.json"});

    check(table.size() == 3, "size == 3");
    check(all_columns_match_size(table), "columns size == 3");
    check(table.column<"id">().size() == 3, "id size");
    check(table.column<"name">().size() == 3, "name size");
    check(table.column<"status">().size() == 3, "status size");
    check(table.column<"size_bytes">().size() == 3, "size_bytes size");
    check(table.column<"modified_at">().size() == 3, "modified_at size");
    check(table.column<"kind">().size() == 3, "kind size");
    check(table.column<"path">().size() == 3, "path size");

    // 逐列取值
    check(table.column<"id">()[0] == 1, "id[0]");
    check(table.column<"id">()[2] == 3, "id[2]");
    check(table.column<"name">()[0] == "alpha", "name[0]");
    check(table.column<"name">()[1] == "beta", "name[1]");
    check(table.column<"status">()[1] == Status::busy, "status[1]");
    check(table.column<"size_bytes">()[2] == 4096, "size_bytes[2]");
    check(table.column<"modified_at">()[1] == "2026-10-11T10:00:00Z", "modified_at[1]");
    check(table.column<"kind">()[2] == Kind::json, "kind[2]");
    check(table.column<"path">()[0] == "/assets/a.gltf", "path[0]");

    // 容量内追加不应重分配：列的 data 指针不变
    const auto *id_data = table.column<"id">().data();
    const auto *name_data = table.column<"name">().data();
    table.push_back(row_type{4,
                             "delta",
                             Status::ready,
                             8192,
                             "2026-10-13T12:00:00Z",
                             Kind::bin,
                             "/assets/d.bin"});
    check(table.size() == 4, "size == 4");
    check(table.column<"id">().data() == id_data, "id column does not reallocate");
    check(table.column<"name">().data() == name_data, "name column does not reallocate");
    check(all_columns_match_size(table), "columns size == 4");

    // columns() 直接访问生成的聚合体
    table.columns().id[0] = 100;
    check(table.column<"id">()[0] == 100, "columns() aliases column<\"id\">");
    table.column<"id">()[0] = 1;

    // set_row / to_row 往返
    const row_type updated{20,
                           "beta-2",
                           Status::error,
                           999,
                           "2026-10-11T10:00:01Z",
                           Kind::bin,
                           "/assets/b2.bin"};
    table.set_row(1, updated);
    const row_type roundtrip = table.to_row(1);
    check(roundtrip.id == updated.id, "to_row id");
    check(roundtrip.name == updated.name, "to_row name");
    check(roundtrip.status == updated.status, "to_row status");
    check(roundtrip.size_bytes == updated.size_bytes, "to_row size_bytes");
    check(roundtrip.modified_at == updated.modified_at, "to_row modified_at");
    check(roundtrip.kind == updated.kind, "to_row kind");
    check(roundtrip.path == updated.path, "to_row path");
    check(table.column<"name">()[1] == "beta-2", "set_row name");
    check(table.column<"kind">()[1] == Kind::bin, "set_row kind");

    // move：源对象回到空状态，数据跟着走
    table_type moved = std::move(table);
    check(moved.size() == 4, "move size");
    check(table.size() == 0, "moved-from size");
    check(moved.column<"name">()[1] == "beta-2", "move keeps data");
    table = std::move(moved);
    check(table.size() == 4, "move back size");
    check(moved.size() == 0, "moved-from size 2");

    // clear
    table.clear();
    check(table.size() == 0, "clear size");
    check(table.column<"id">().empty(), "clear id");
    check(table.column<"path">().empty(), "clear path");
    check(all_columns_match_size(table), "clear columns size");

    if (failures == 0)
        std::cout << "all checks passed\n";
    else
        std::cerr << failures << " check(s) failed\n";
    return failures == 0 ? 0 : 1;
}
