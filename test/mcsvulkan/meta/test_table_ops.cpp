// 真正表格需要的 filter / sort / slice / projection / output
//
// 核心链路始终是：
//   table  --(table_views + index)-->  行子集
//          --(列投影/with_column)-->   列子集
//          --(to_rows / to_row)-->     输出或 copy
//
// 所有 Op 只改 index；table 的物理列从不移动。

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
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

using mcs::vulkan::table::op_set;
using mcs::vulkan::table::ops_views::filter_between;
using mcs::vulkan::table::ops_views::filter_eq;
using mcs::vulkan::table::ops_views::filter_ge;
using mcs::vulkan::table::ops_views::filter_gt;
using mcs::vulkan::table::ops_views::filter_in;
using mcs::vulkan::table::ops_views::filter_le;
using mcs::vulkan::table::ops_views::filter_lt;
using mcs::vulkan::table::ops_views::filter_ne;
using mcs::vulkan::table::ops_views::filter_not_in;
using mcs::vulkan::table::ops_views::filter_text_any_contains;
using mcs::vulkan::table::ops_views::filter_text_contains;
using mcs::vulkan::table::ops_views::filter_text_ends_with;
using mcs::vulkan::table::ops_views::filter_text_eq;
using mcs::vulkan::table::ops_views::filter_text_icontains;
using mcs::vulkan::table::ops_views::filter_text_ne;
using mcs::vulkan::table::ops_views::filter_text_starts_with;
using mcs::vulkan::table::ops_views::filter_where;
using mcs::vulkan::table::ops_views::limit;
using mcs::vulkan::table::ops_views::sort_by;
using mcs::vulkan::table::ops_views::sort_with;
using mcs::vulkan::table::run_views;
using mcs::vulkan::table::soa_table;
using mcs::vulkan::table::table_views;

using table_type = soa_table<row_type>;
using views_type = table_views<row_type>;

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

    std::string_view status_name(Status s) noexcept
    {
        switch (s)
        {
        case Status::ready: return "ready";
        case Status::busy: return "busy";
        case Status::error: return "error";
        }
        return "?";
    }

    std::string_view kind_name(Kind k) noexcept
    {
        switch (k)
        {
        case Kind::gltf: return "gltf";
        case Kind::png: return "png";
        case Kind::bin: return "bin";
        case Kind::json: return "json";
        }
        return "?";
    }

    row_type make_row(std::int64_t id, std::string name, Status status,
                      std::int64_t size, std::string path)
    {
        return {id, std::move(name), status, size, "2026-10-10T09:30:00Z",
                Kind::png, std::move(path)};
    }

    std::vector<std::uint32_t> keys(const views_type &view)
    {
        return {view.index().begin(), view.index().end()};
    }

    template <class T>
    std::string cell_text(const T &v)
    {
        if constexpr (std::is_same_v<T, std::string>)
            return v;
        else if constexpr (std::is_same_v<T, Status>)
            return std::string{status_name(v)};
        else if constexpr (std::is_same_v<T, Kind>)
            return std::string{kind_name(v)};
        else if constexpr (std::is_enum_v<T>)
            return std::to_string(static_cast<long long>(v));
        else
            return std::to_string(v);
    }

    std::vector<std::uint32_t> pick(
        std::initializer_list<std::string_view> names)
    {
        std::vector<std::uint32_t> ids;
        for (auto name : names)
        {
            const auto id = views_type::column_index(name);
            check(id < views_type::column_count, "column name resolves");
            ids.push_back(static_cast<std::uint32_t>(id));
        }
        return ids;
    }

    std::vector<std::vector<std::string>>
    submatrix(views_type &view, const std::vector<std::uint32_t> &cols)
    {
        std::vector<std::vector<std::string>> out(
            view.size(), std::vector<std::string>(cols.size()));
        for (std::size_t c = 0; c < cols.size(); ++c)
        {
            const bool ok = view.with_column(cols[c], [&](auto col) {
                for (std::size_t r = 0; r < view.size(); ++r)
                    out[r][c] = cell_text(col[r]);
            });
            check(ok, "with_column");
        }
        return out;
    }

    std::vector<std::vector<std::string>>
    matrix_of(const views_type &view, const std::vector<std::uint32_t> &cols)
    {
        std::vector<std::vector<std::string>> out(
            view.size(), std::vector<std::string>(cols.size()));
        for (std::size_t c = 0; c < cols.size(); ++c)
        {
            const bool ok = view.with_column(cols[c], [&](auto col) {
                for (std::size_t r = 0; r < view.size(); ++r)
                    out[r][c] = cell_text(col[r]);
            });
            check(ok, "with_column const read");
        }
        return out;
    }

    void print_matrix(std::string_view title,
                      const std::vector<std::string_view> &headers,
                      const std::vector<std::vector<std::string>> &rows)
    {
        std::vector<std::size_t> width(headers.size(), 0);
        for (std::size_t c = 0; c < headers.size(); ++c)
            width[c] = headers[c].size();
        for (const auto &row : rows)
            for (std::size_t c = 0; c < row.size(); ++c)
                width[c] = std::max(width[c], row[c].size());

        auto border = [&] {
            std::cout << '+';
            for (auto w : width)
                std::cout << std::string(w + 2, '-') << '+';
            std::cout << '\n';
        };
        auto line = [&](const auto &cells) {
            std::cout << '|';
            for (std::size_t c = 0; c < width.size(); ++c)
                std::cout << ' ' << std::left << std::setw(static_cast<int>(width[c]))
                          << cells[c] << " |";
            std::cout << '\n';
        };

        std::cout << "\n== " << title << "  (" << rows.size() << " rows x "
                  << headers.size() << " cols) ==\n";
        border();
        line(headers);
        border();
        for (const auto &row : rows)
            line(row);
        border();
    }

    void print_full_table(std::string_view title, views_type &view)
    {
        std::vector<std::uint32_t> cols;
        std::vector<std::string_view> headers;
        for (std::size_t c = 0; c < views_type::column_count; ++c)
        {
            cols.push_back(static_cast<std::uint32_t>(c));
            headers.push_back(views_type::column_name(c));
        }
        print_matrix(title, headers, matrix_of(view, cols));
    }

    void print_view(std::string_view title, const views_type &view,
                    std::initializer_list<std::string_view> names)
    {
        std::vector<std::uint32_t> cols;
        std::vector<std::string_view> headers;
        for (auto name : names)
        {
            const auto id = views_type::column_index(name);
            check(id < views_type::column_count, "print column name resolves");
            if (id >= views_type::column_count)
                continue;
            cols.push_back(static_cast<std::uint32_t>(id));
            headers.push_back(views_type::column_name(id));
        }
        print_matrix(title, headers, matrix_of(view, cols));
    }

    struct ci_less
    {
        static std::string lower(std::string_view s)
        {
            std::string out;
            out.reserve(s.size());
            for (char c : s)
                out.push_back(c >= 'A' && c <= 'Z'
                                  ? static_cast<char>(c - 'A' + 'a')
                                  : c);
            return out;
        }

        bool operator()(const std::string &a, const std::string &b) const
        {
            return lower(a) < lower(b);
        }
    };

    template <class Op>
    std::vector<std::uint32_t> apply_one(views_type &base, Op &op)
    {
        views_type view = base;
        run_views(view, op);
        return keys(view);
    }
} // namespace

int main()
{
    table_type table;
    table.reserve(16);
    table.push_back(make_row(1, "Alpha.png", Status::ready, 300, "/a.png"));
    table.push_back(make_row(2, "beta.txt", Status::busy, 100, "/b.txt"));
    table.push_back(make_row(3, "Gamma.png", Status::ready, 100, "/c.png"));
    table.push_back(make_row(4, "delta.png", Status::ready, 200, "/d.png"));
    table.push_back(make_row(5, "Epsilon.txt", Status::ready, 250, "/e.txt"));
    table.push_back(make_row(6, "zeta.png", Status::ready, 300, "/f.png"));
    table.push_back(make_row(7, "eta.png", Status::error, 150, "/g.png"));
    table.push_back(make_row(8, "theta.png", Status::ready, 50, "/h.png"));

    views_type identity(table);

    print_full_table("table: physical order, all columns", identity);

    // ── 数值比较 filter ───────────────────────────────────────────
    {
        filter_eq<"size_bytes"> eq{100};
        check(apply_one(identity, eq) == std::vector<std::uint32_t>{1, 2},
              "filter_eq");
    }
    {
        filter_ne<"size_bytes"> ne{100};
        check(apply_one(identity, ne) ==
                  std::vector<std::uint32_t>{0, 3, 4, 5, 6, 7},
              "filter_ne");
    }
    {
        filter_lt<"size_bytes"> lt{200};
        check(apply_one(identity, lt) == std::vector<std::uint32_t>{1, 2, 6, 7},
              "filter_lt");
    }
    {
        filter_le<"size_bytes"> le{200};
        check(apply_one(identity, le) ==
                  std::vector<std::uint32_t>{1, 2, 3, 6, 7},
              "filter_le");
    }
    {
        filter_gt<"size_bytes"> gt{200};
        check(apply_one(identity, gt) == std::vector<std::uint32_t>{0, 4, 5},
              "filter_gt");
    }
    {
        filter_ge<"size_bytes"> ge{200};
        check(apply_one(identity, ge) == std::vector<std::uint32_t>{0, 3, 4, 5},
              "filter_ge");
    }
    {
        filter_between<"size_bytes"> between{100, 200};
        check(apply_one(identity, between) ==
                  std::vector<std::uint32_t>{1, 2, 3, 6},
              "filter_between");
    }

    // ── 集合 filter ───────────────────────────────────────────────
    {
        filter_in<"status", Status::ready, Status::error> in;
        check(apply_one(identity, in) ==
                  std::vector<std::uint32_t>{0, 2, 3, 4, 5, 6, 7},
              "filter_in");
    }
    {
        filter_not_in<"status", Status::busy, Status::error> not_in;
        check(apply_one(identity, not_in) ==
                  std::vector<std::uint32_t>{0, 2, 3, 4, 5, 7},
              "filter_not_in");
    }

    // ── 字符串 filter ─────────────────────────────────────────────
    {
        filter_text_eq<"name"> eq{"Gamma.png"};
        check(apply_one(identity, eq) == std::vector<std::uint32_t>{2},
              "filter_text_eq");
    }
    {
        filter_text_ne<"name"> ne{"Gamma.png"};
        check(apply_one(identity, ne) ==
                  std::vector<std::uint32_t>{0, 1, 3, 4, 5, 6, 7},
              "filter_text_ne");
    }
    {
        filter_text_contains<"name"> contains{"ta"};
        check(apply_one(identity, contains) ==
                  std::vector<std::uint32_t>{1, 3, 5, 6, 7},
              "filter_text_contains");
    }
    {
        filter_text_starts_with<"name"> sw{"Ga"};
        check(apply_one(identity, sw) == std::vector<std::uint32_t>{2},
              "filter_text_starts_with");
    }
    {
        filter_text_ends_with<"path"> ew{".txt"};
        check(apply_one(identity, ew) == std::vector<std::uint32_t>{1, 4},
              "filter_text_ends_with");
    }
    {
        filter_text_icontains<"name"> ic{"ALPHA"};
        check(apply_one(identity, ic) == std::vector<std::uint32_t>{0},
              "filter_text_icontains");
    }
    {
        filter_text_any_contains<"name", "path"> any{"psilon"};
        check(apply_one(identity, any) == std::vector<std::uint32_t>{4},
              "filter_text_any_contains");
    }

    // ── 任意谓词：跨列 ────────────────────────────────────────────
    {
        auto pred = [](auto &&r) {
            return r.size_bytes > 200 && r.status == Status::ready;
        };
        filter_where<decltype(pred)> where{std::move(pred)};
        check(apply_one(identity, where) ==
                  std::vector<std::uint32_t>{0, 4, 5},
              "filter_where");
    }

    // ── 排序：单列、大小写不敏感、多列稳定排序 ────────────────────
    {
        filter_eq<"status", Status> ready{Status::ready};
        views_type ready_view = identity;
        run_views(ready_view, ready);
        print_view("view: status == ready", ready_view,
                   {"id", "name", "size_bytes", "status"});
    }
    {
        sort_by<"size_bytes"> desc{false};
        views_type sorted = identity;
        run_views(sorted, desc);
        print_view("view: sort by size desc", sorted,
                   {"id", "name", "size_bytes"});
    }
    {
        sort_by<"size_bytes"> desc{false};
        check(apply_one(identity, desc) ==
                  std::vector<std::uint32_t>{0, 5, 4, 3, 6, 1, 2, 7},
              "sort_by desc");
    }
    {
        sort_with<"name", ci_less> ci{ci_less{}};
        check(apply_one(identity, ci) ==
                  std::vector<std::uint32_t>{0, 1, 3, 4, 6, 2, 7, 5},
              "sort_with case insensitive");
    }
    {
        sort_by<"size_bytes"> size_desc{false};
        sort_by<"status"> status_asc{true};
        views_type view = identity;
        run_views(view, size_desc, status_asc);
        check(keys(view) ==
                  std::vector<std::uint32_t>{0, 5, 4, 3, 2, 7, 1, 6},
              "multi-column stable sort");
    }

    // ── 分页 + 子矩阵 + 输出 ──────────────────────────────────────
    {
        filter_eq<"status", Status> ready{Status::ready};
        filter_between<"size_bytes"> size{100, 300};
        sort_by<"size_bytes"> desc{false};
        limit page{0, 5};

        views_type view = identity;
        run_views(view, ready, size, desc, page);
        check(keys(view) == std::vector<std::uint32_t>{0, 5, 4, 3, 2},
              "ready + size range + sort + page");
        print_view("view: ready + size 100..300 + sort size desc + page 0..5",
                   view, {"name", "size_bytes", "status"});

        auto matrix = submatrix(view, pick({"name", "size_bytes", "status"}));
        const std::vector<std::vector<std::string>> expected{
            {"Alpha.png", "300", "ready"},
            {"zeta.png", "300", "ready"},
            {"Epsilon.txt", "250", "ready"},
            {"delta.png", "200", "ready"},
            {"Gamma.png", "100", "ready"},
        };
        check(matrix == expected, "projected submatrix");

        auto rows = view.to_rows();
        check(rows.size() == 5, "to_rows size");
        check(rows[0].id == 1 && rows[0].name == "Alpha.png", "to_rows row 0");
        check(rows[4].id == 3 && rows[4].size_bytes == 100, "to_rows row 4");
        rows[0].name = "mutated";
        check(table.column<"name">()[0] == "Alpha.png",
              "to_rows is independent copy");

        views_type second = identity;
        limit page2{2, 2};
        run_views(second, ready, size, desc, page2);
        check(keys(second) == std::vector<std::uint32_t>{4, 3}, "page offset");
    }

    // ── 运行时选择/排序：filter + filter + sort ────────────────────
    {
        using ops_type =
            op_set<filter_eq<"status", Status>, filter_between<"size_bytes">,
                   sort_by<"size_bytes">>;
        constexpr auto id_ready =
            ops_type::id<filter_eq<"status", Status>>();
        constexpr auto id_size = ops_type::id<filter_between<"size_bytes">>();
        constexpr auto id_sort = ops_type::id<sort_by<"size_bytes">>();

        filter_eq<"status", Status> ready{Status::ready};
        filter_between<"size_bytes"> size{100, 300};
        sort_by<"size_bytes"> desc{false};

        views_type view = identity;
        run_views(view, {id_ready, id_size, id_sort}, ready, size, desc);
        check(keys(view) == std::vector<std::uint32_t>{0, 5, 4, 3, 2},
              "runtime program filter + filter + sort");
        print_view("view: runtime program ready -> 100..300 -> size desc", view,
                   {"id", "name", "size_bytes", "status"});
    }

    // ── 列名/列号、空结果、越界页 ──────────────────────────────────
    check(views_type::column_name(2) == "status", "column_name");
    check(views_type::column_index("name") == 1, "column_index");
    check(views_type::column_index("no_such") == views_type::column_count,
          "column_index missing");

    {
        filter_text_contains<"path"> none{".zip"};
        views_type view = identity;
        run_views(view, none);
        check(view.empty(), "empty filter");
        check(view.to_rows().empty(), "empty to_rows");
    }
    {
        limit page{99, 3};
        views_type view = identity;
        run_views(view, page);
        check(view.empty(), "limit beyond end");
    }

    // table 物理顺序始终不变
    check(table.size() == 8, "table size");
    for (std::size_t i = 0; i < table.size(); ++i)
        check(table.column<"id">()[i] == static_cast<std::int64_t>(i + 1),
              "table physical id order");

    // 写：view[0] 是引用，直接改到 table 真数据；随后用 view 读并打印全表
    {
        views_type edit = identity;
        edit[0].name = "Alpha.edited";
        check(table.column<"name">()[0] == "Alpha.edited",
              "view write hits table data");
        print_full_table("table: after write through view[0].name", identity);
        edit[0].name = "Alpha.png";
    }

    if (failures == 0)
        std::cout << "all checks passed\n";
    else
        std::cerr << failures << " check(s) failed\n";
    return failures == 0 ? 0 : 1;
}
