// 三角色重构测试（run_views 不再持有 base_）：
//
//   table_views   table* + index，读写原数据
//   ops_views     独立 Op 结构体，自己存状态，只改 index
//   run_views     只是组合：
//                   run_views(view, ops...)             编译期顺序
//                   run_views(view, program, ops...)    运行时选择/排序
//
// 编译：g++ -std=c++26 -freflection test_soa_view.cpp -o output\test_soa_view.exe

#include <cstdint>
#include <iostream>
#include <ranges>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "soa_view.hpp"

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
        std::string modified_at;
        Kind kind;
        std::string path;
    };

} // namespace

using mcs::vulkan::table::ops_view_like;
using mcs::vulkan::table::ops_views::filter_eq;
using mcs::vulkan::table::ops_views::filter_ge;
using mcs::vulkan::table::ops_views::filter_text_contains;
using mcs::vulkan::table::ops_views::filter_text_eq;
using mcs::vulkan::table::ops_views::sort_by;
using mcs::vulkan::table::op_set;
using mcs::vulkan::table::run_views;
using mcs::vulkan::table::soa_table;
using mcs::vulkan::table::table_views;
using mcs::vulkan::table::table_views_like;

using table_type = soa_table<row_type>;
using views_type = table_views<row_type>;

using ops_type = op_set<sort_by<"size_bytes">,       // 0
                        filter_ge<"size_bytes">,     // 1
                        filter_text_eq<"name">,      // 2
                        filter_eq<"status", Status>, // 3
                        sort_by<"id">                // 4
                        >;

constexpr auto id_sort_size = ops_type::id<sort_by<"size_bytes">>();
constexpr auto id_ge = ops_type::id<filter_ge<"size_bytes">>();
constexpr auto id_text = ops_type::id<filter_text_eq<"name">>();
constexpr auto id_ready = ops_type::id<filter_eq<"status", Status>>();
constexpr auto id_sort_id = ops_type::id<sort_by<"id">>();
static_assert(id_sort_size == 0 && id_ge == 1 && id_text == 2 && id_ready == 3 &&
              id_sort_id == 4);

static_assert(table_views_like<views_type>);
static_assert(ops_view_like<sort_by<"id">, views_type>);
static_assert(ops_view_like<filter_ge<"size_bytes">, views_type>);
static_assert(!ops_view_like<int, views_type>);

static_assert(std::is_same_v<decltype(std::declval<views_type &>().index()),
                             std::vector<std::uint32_t> &>);
static_assert(std::is_same_v<decltype(std::declval<views_type &>()[0].name),
                             std::string &>);
static_assert(std::is_same_v<decltype(std::declval<views_type &>().column<0>()[0]),
                             std::int64_t &>);
static_assert(
    std::is_same_v<decltype(std::declval<const views_type &>().column<0>()[0]),
                   const std::int64_t &>);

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

    row_type make_row(std::int64_t id, std::string name, Status status,
                      std::int64_t size, std::string modified, Kind kind,
                      std::string path)
    {
        return {id, std::move(name), status, size, std::move(modified), kind,
                std::move(path)};
    }

    std::vector<std::uint32_t> keys(const views_type &view)
    {
        return {view.index().begin(), view.index().end()};
    }

    template <class View>
    bool rows_aligned(View &view)
    {
        bool ok = true;
        for (std::size_t i = 0; i < view.size(); ++i)
        {
            const auto physical = view.key(i);
            template for (constexpr auto I :
                          std::views::indices(View::table_type::column_count))
            {
                ok = ok && (&view.template column<I>()[i] ==
                            &view.table().template column<I>()[physical]);
            }
        }
        return ok;
    }
} // namespace

int main()
{
    table_type table;
    table.reserve(8);
    table.push_back(make_row(1, "alpha", Status::ready, 300,
                             "2026-10-10T09:30:00Z", Kind::gltf, "/a.gltf"));
    table.push_back(make_row(2, "beta", Status::busy, 100,
                             "2026-10-11T10:00:00Z", Kind::png, "/b.png"));
    table.push_back(make_row(3, "gamma", Status::ready, 100,
                             "2026-10-12T11:30:00Z", Kind::json, "/c.json"));
    table.push_back(make_row(4, "delta", Status::error, 200,
                             "2026-10-13T12:00:00Z", Kind::bin, "/d.bin"));
    table.push_back(make_row(5, "epsilon", Status::ready, 100,
                             "2026-10-14T13:00:00Z", Kind::gltf, "/e.gltf"));

    // ── table_views：身份视图、读写、列走 ───────────────────────────
    views_type identity(table);
    check(keys(identity) == std::vector<std::uint32_t>{0, 1, 2, 3, 4},
          "identity index");
    check(identity[0].name == "alpha" && identity[4].path == "/e.gltf",
          "identity rows");
    check(identity.column<"name">()[2] == "gamma", "identity column");
    check(rows_aligned(identity), "identity aligned");

    std::vector<std::int64_t> walked;
    for (auto id : identity.column<"id">())
        walked.push_back(id);
    check(walked == std::vector<std::int64_t>{1, 2, 3, 4, 5}, "column walk");

    // ── Ops 独立使用 + 状态 ────────────────────────────────────────
    {
        views_type v = identity;
        sort_by<"size_bytes"> op{true};
        op(v);
        check(keys(v) == std::vector<std::uint32_t>{1, 2, 4, 3, 0},
              "sort_by asc");

        op.asc = false;
        views_type v2 = identity;
        op(v2);
        check(keys(v2) == std::vector<std::uint32_t>{0, 3, 1, 2, 4},
              "sort_by desc state");
    }
    {
        views_type v = identity;
        filter_ge<"size_bytes"> op{200};
        op(v);
        check(keys(v) == std::vector<std::uint32_t>{0, 3}, "filter_ge state");
    }
    {
        views_type v = identity;
        filter_eq<"status", Status> op{Status::ready};
        op(v);
        check(keys(v) == std::vector<std::uint32_t>{0, 2, 4}, "filter_eq state");
    }
    {
        views_type v = identity;
        filter_text_eq<"name"> op{"gamma"};
        op(v);
        check(keys(v) == std::vector<std::uint32_t>{2}, "filter_text_eq state");
    }
    {
        views_type v = identity;
        filter_text_contains<"path"> op{".json"};
        op(v);
        check(keys(v) == std::vector<std::uint32_t>{2},
              "filter_text_contains state");
    }

    // 固定 Ops，复用同一组对象做运行时实验
    sort_by<"size_bytes"> sort_size{true};
    filter_ge<"size_bytes"> ge{100};
    filter_text_eq<"name"> text{"gamma"};
    filter_eq<"status", Status> ready{Status::ready};
    sort_by<"id"> sort_id{};

    // ── run_views：编译期顺序，view 从参数进 ───────────────────────
    {
        views_type v = identity;
        run_views(v, sort_size, ge, text, ready, sort_id);
        check(keys(v) == std::vector<std::uint32_t>{2}, "fixed run all ops");
        check(keys(identity) == std::vector<std::uint32_t>{0, 1, 2, 3, 4},
              "fixed run does not touch the other view");
    }

    // 空 Ops：原地不动
    {
        views_type v = identity;
        run_views(v);
        check(keys(v) == keys(identity), "run with no ops");
    }

    // ── run_views：运行时 program 选择 + 顺序 ─────────────────────
    {
        views_type v = identity;
        run_views(v, {id_sort_size}, sort_size, ge, text, ready, sort_id);
        check(keys(v) == std::vector<std::uint32_t>{1, 2, 4, 3, 0},
              "program sort size");
    }
    {
        views_type v = identity;
        std::vector<std::uint32_t> program{id_ready, id_sort_size};
        run_views(v, program, sort_size, ge, text, ready, sort_id);
        check(keys(v) == std::vector<std::uint32_t>{2, 4, 0},
              "vector program ready then sort");
    }
    {
        views_type v = identity;
        run_views(v, {id_sort_size, id_sort_id}, sort_size, ge, text, ready,
                  sort_id);
        check(keys(v) == std::vector<std::uint32_t>{0, 1, 2, 3, 4},
              "program size then id");
    }
    {
        views_type v = identity;
        run_views(v, {id_sort_id, id_sort_size}, sort_size, ge, text, ready,
                  sort_id);
        check(keys(v) == std::vector<std::uint32_t>{1, 2, 4, 3, 0},
              "program id then size");
    }

    // 只选一个 filter
    {
        views_type v = identity;
        run_views(v, {id_ready}, sort_size, ge, text, ready, sort_id);
        check(keys(v) == std::vector<std::uint32_t>{0, 2, 4},
              "program filter ready");
    }
    {
        views_type v = identity;
        run_views(v, {id_text}, sort_size, ge, text, ready, sort_id);
        check(keys(v) == std::vector<std::uint32_t>{2}, "program filter text");
    }

    // 运行时改 Op 状态后重跑
    {
        views_type v = identity;
        ge.value = 200;
        run_views(v, {id_ge}, sort_size, ge, text, ready, sort_id);
        check(keys(v) == std::vector<std::uint32_t>{0, 3},
              "program ge 200 state");
        ge.value = 100;
    }
    {
        views_type v = identity;
        sort_size.asc = false;
        run_views(v, {id_sort_size}, sort_size, ge, text, ready, sort_id);
        check(keys(v) == std::vector<std::uint32_t>{0, 3, 1, 2, 4},
              "program sort desc state");
        sort_size.asc = true;
    }
    {
        views_type v = identity;
        text.value = "alpha";
        run_views(v, {id_text}, sort_size, ge, text, ready, sort_id);
        check(keys(v) == std::vector<std::uint32_t>{0}, "program text state");
        text.value = "gamma";
    }

    // 空 program
    {
        views_type v = identity;
        run_views(v, std::vector<std::uint32_t>{}, sort_size, ge, text, ready,
                  sort_id);
        check(keys(v) == keys(identity), "empty program");
    }

    // 非法 id
    {
        views_type v = identity;
        bool caught = false;
        try
        {
            run_views(v, {99}, sort_size, ge, text, ready, sort_id);
        }
        catch (const std::out_of_range &)
        {
            caught = true;
        }
        check(caught, "bad op id throws");
    }

    // ── 结果仍然读写原数据 ────────────────────────────────────────
    {
        views_type out = identity;
        run_views(out, sort_size, ge, text, ready, sort_id);
        check(rows_aligned(out), "run result aligned");
        check(out.key(0) == 2, "run result key");
        out[0].name = "gamma-x";
        check(table.column<"name">()[2] == "gamma-x", "run result row write");
        out.column<"status">()[0] = Status::busy;
        check(table.column<"status">()[2] == Status::busy,
              "run result column write");
        out.column<0>().raw(3) = 44;
        check(table.column<0>()[3] == 44, "run result raw write");
        check(identity[3].id == 44, "identity sees raw write");
    }

    // ── view 独立性 ───────────────────────────────────────────────
    {
        views_type copy = identity;
        copy.index().clear();
        check(identity.size() == 5, "copy clear does not touch source");

        views_type a = identity;
        views_type b = identity;
        run_views(a, {id_sort_size}, sort_size, ge, text, ready, sort_id);
        check(keys(b) == keys(identity), "run modifies only its view");
        check(keys(a) == std::vector<std::uint32_t>{1, 2, 4, 3, 0},
              "run result order");
    }

    // table 物理顺序不变
    check(table.column<0>()[0] == 1, "table row 0 unchanged");
    check(table.column<0>()[1] == 2, "table row 1 unchanged");
    check(table.column<0>()[2] == 3, "table row 2 unchanged");
    check(table.column<0>()[3] == 44, "table row 3 value");
    check(table.column<0>()[4] == 5, "table row 4 unchanged");

    // const view 读列
    const views_type &const_view = identity;
    check(const_view.column<0>()[0] == table.column<0>()[0],
          "const view column");
    check(const_view.column<"name">()[2] == "gamma-x", "const view name");

    if (failures == 0)
        std::cout << "all checks passed\n";
    else
        std::cerr << failures << " check(s) failed\n";
    return failures == 0 ? 0 : 1;
}
