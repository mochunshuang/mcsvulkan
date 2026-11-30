// table_bytes_prototype4_test.cpp
// C++26 + reflection；编译需要 -std=c++26 -freflection。
//
// 重点测试 tbl 外部的用户侧集成：
//   - handle: 渲染 / 输入 / 编辑 / 校验 / 选择 / 坐标
//   - effect: 渲染输出 / CSV 复制 / 统计 / 多 handle / 空视图
//   - 所有 handle/effect 都只依赖 tbl 的稳定接口和 concepts。

#define TBL_PROTOTYPE4_NO_MAIN
#include "table_bytes_prototype4.cpp"

#include <algorithm>
#include <format>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace test
{

    struct test_row
    {
        std::int64_t id;
        double price;
        std::int64_t qty;
        bool active;
    };

    using table_type = tbl::model::table<test_row>;
    using view_type = tbl::views::view<table_type>;

    table_type make_table()
    {
        table_type m(5);
        const test_row rows[] = {
            {1, 12.5, 3, true},
            {2, 7.0, 8, true},
            {3, 30.0, 1, false},
            {4, 7.0, 8, true},
            {5, 19.5, 5, false},
        };

        for (std::size_t i = 0; i < 5; ++i)
            m.set_row(i, rows[i]);
        return m;
    }

    void require(bool ok, std::string_view what)
    {
        if (!ok)
            throw std::runtime_error(std::string(what));
    }

    template <class T>
    void expect_eq(const T &a, const T &b, std::string_view what)
    {
        if (!(a == b))
            throw std::runtime_error(std::string(what));
    }

    // ── 用户 effect：渲染命令 ────────────────────────────────────────
    template <tbl::concepts::view View>
    std::vector<std::string> render_commands(const View &v)
    {
        std::vector<std::string> out;
        auto &m = *v.model();

        for (std::size_t r = 0; r < v.size(); ++r)
        {
            std::string line = std::format("{}:", v.key(r));
            for (std::size_t c = 0; c < v.width(); ++c)
            {
                tbl::model::cell cv = v.at(r, c);
                m.visit(cv, [&](auto *p, tbl::model::cell cell) {
                    line += std::format(" {}={}", m.name(cell.column_id),
                                        *p);
                });
            }
            out.push_back(std::move(line));
        }
        return out;
    }

    // ── 用户 effect：复制为 TSV ─────────────────────────────────────
    template <tbl::concepts::view View>
    std::string copy_tsv(const View &v)
    {
        std::ostringstream os;
        auto &m = *v.model();

        for (std::size_t c = 0; c < v.width(); ++c)
        {
            if (c != 0)
                os << '\t';
            os << m.name(v.column_key(c));
        }
        os << '\n';

        for (std::size_t r = 0; r < v.size(); ++r)
        {
            for (std::size_t c = 0; c < v.width(); ++c)
            {
                if (c != 0)
                    os << '\t';
                tbl::model::cell cv = v.at(r, c);
                m.visit(cv, [&](auto *p, tbl::model::cell) { os << *p; });
            }
            os << '\n';
        }
        return os.str();
    }

    // ── 用户 handle：坐标 + 值 ──────────────────────────────────────
    template <tbl::concepts::view View, class H>
        requires tbl::concepts::handle<H, typename View::model_type>
    void click_cell(const View &v, std::size_t r, std::size_t c, H &h)
    {
        auto &m = *v.model();
        m.visit(v.at(r, c), h);
    }

    // ── 用户 handle：文本输入 ──────────────────────────────────────
    template <tbl::concepts::view View>
    void type_cell(const View &v, std::size_t r, std::size_t c,
                   std::string_view text)
    {
        std::istringstream in{std::string(text)};
        auto input = [&](auto *p, tbl::model::cell) {
            using T = std::remove_pointer_t<decltype(p)>;
            if constexpr (std::is_arithmetic_v<T>)
                in >> *p;
        };
        click_cell(v, r, c, input);
    }

    // ── 用户选择状态：稳定 row key 集合 ────────────────────────────
    struct selection
    {
        std::vector<std::size_t> rows;

        [[nodiscard]] bool contains(std::size_t row) const
        {
            return std::find(rows.begin(), rows.end(), row) != rows.end();
        }

        void toggle(std::size_t row)
        {
            auto it = std::find(rows.begin(), rows.end(), row);
            if (it == rows.end())
                rows.push_back(row);
            else
                rows.erase(it);
        }
    };

    template <tbl::concepts::view View>
    std::size_t count_selected(const View &v, const selection &sel)
    {
        std::size_t n = 0;
        auto &m = *v.model();
        auto count = [&](auto *, tbl::model::cell) { ++n; };

        for (std::size_t r = 0; r < v.size(); ++r)
        {
            if (!sel.contains(v.key(r)))
                continue;
            for (std::size_t c = 0; c < v.width(); ++c)
                m.visit(v.at(r, c), count);
        }
        return n;
    }

    // ── 用户 effect：价格校验 ──────────────────────────────────────
    struct price_issue
    {
        std::size_t row{};
        double value{};
    };

    template <tbl::concepts::view View>
    std::vector<price_issue> validate_prices(const View &v)
    {
        std::vector<price_issue> out;
        auto &m = *v.model();
        constexpr auto price_col = table_type::column_id<"price">();

        for (std::size_t r = 0; r < v.size(); ++r)
        {
            for (std::size_t c = 0; c < v.width(); ++c)
            {
                tbl::model::cell cv = v.at(r, c);
                if (cv.column_id != price_col)
                    continue;

                m.visit(cv, [&](auto *p, tbl::model::cell cell) {
                    using T = std::remove_pointer_t<decltype(p)>;
                    if constexpr (std::is_same_v<T, double>)
                    {
                        if (*p <= 0.0)
                            out.push_back({cell.row_id, *p});
                    }
                });
            }
        }
        return out;
    }

    // ── 测试 ────────────────────────────────────────────────────────
    void test_handle_cell()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        constexpr auto price_col = table_type::column_id<"price">();
        constexpr auto active_col = table_type::column_id<"active">();

        std::vector<std::string> seen;
        auto render = [&](auto *p, tbl::model::cell c) {
            seen.push_back(
                std::format("{}:{}={}", c.row_id, c.column_id, *p));
        };
        static_assert(tbl::concepts::handle<decltype(render), table_type>);

        m.visit(all.at(0, price_col), render);
        require(seen.size() == 1, "one cell rendered");
        expect_eq(seen[0], std::string{"0:1=12.5"}, "cell coordinate/value");

        auto set_price = [](auto *p, tbl::model::cell) {
            using T = std::remove_pointer_t<decltype(p)>;
            if constexpr (std::is_same_v<T, double>)
                *p = 99.5;
        };
        static_assert(
            tbl::concepts::handle<decltype(set_price), table_type>);
        click_cell(all, 0, price_col, set_price);
        expect_eq(m.get_ref<price_col>(0), 99.5, "click edits price");

        auto toggle_active = [](auto *p, tbl::model::cell) {
            using T = std::remove_pointer_t<decltype(p)>;
            if constexpr (std::is_same_v<T, bool>)
                *p = !*p;
        };
        static_assert(
            tbl::concepts::handle<decltype(toggle_active), table_type>);
        click_cell(all, 0, active_col, toggle_active);
        expect_eq(m.get_ref<active_col>(0), false, "click toggles bool");
    }

    void test_input_cell()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        constexpr auto price_col = table_type::column_id<"price">();

        type_cell(all, 0, price_col, "42.5");
        expect_eq(m.get_ref<price_col>(0), 42.5, "text input writes price");

        auto filtered = tbl::views::filter<"qty">(
            all, [](std::int64_t q) { return q >= 5; });
        type_cell(filtered, 0, price_col, "8.25");
        expect_eq(m.get_ref<price_col>(1), 8.25,
              "text input on filtered view writes model row 1");
    }

    void test_render_effect()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);

        auto effect = [&](auto const &v) { return render_commands(v); };
        static_assert(tbl::concepts::effect<decltype(effect),
                                            decltype(all)>);

        auto cmds = effect(all);
        expect_eq(cmds.size(), std::size_t{5}, "render all rows");
        expect_eq(cmds[0],
              std::string{"0: id=1 price=12.5 qty=3 active=true"},
              "render first row");
    }

    void test_projection_effect()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        auto projected =
            tbl::views::project<"id", "qty">(all);

        auto cmds = render_commands(projected);
        expect_eq(cmds.size(), std::size_t{5}, "projected row count");
        expect_eq(cmds[0], std::string{"0: id=1 qty=3"},
              "projection only renders id/qty");
        require(cmds[0].find("price") == std::string::npos,
                "projection hides price");
    }

    void test_pipeline_effect()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        auto piped =
            tbl::views::make(m) | tbl::views::sort<"price"> |
            tbl::views::filter<"qty">(
                [](std::int64_t q) { return q >= 5; }) |
            tbl::views::project<"id", "qty"> |
            tbl::views::limit(0, 2);

        auto cmds = render_commands(piped);
        expect_eq(cmds.size(), std::size_t{2}, "pipeline limit rows");
        expect_eq(cmds[0], std::string{"1: id=2 qty=8"},
              "pipeline first row");
        expect_eq(cmds[1], std::string{"3: id=4 qty=8"},
              "pipeline second row");
    }

    void test_click_after_sort()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        auto sorted = tbl::views::sort<"price">(all);
        constexpr auto price_col = table_type::column_id<"price">();

        auto set_price = [](auto *p, tbl::model::cell) {
            using T = std::remove_pointer_t<decltype(p)>;
            if constexpr (std::is_same_v<T, double>)
                *p = 99.5;
        };

        // sort 后第 0 行是原 key=1，价格 7.0
        click_cell(sorted, 0, price_col, set_price);
        expect_eq(m.get_ref<price_col>(1), 99.5,
              "sorted view click edits stable row key 1");
    }

    void test_selection_effect()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        auto piped =
            tbl::views::make(m) | tbl::views::sort<"price"> |
            tbl::views::filter<"qty">(
                [](std::int64_t q) { return q >= 5; }) |
            tbl::views::project<"id", "qty">;

        selection sel;
        sel.toggle(1);
        sel.toggle(4);

        require(sel.contains(1) && sel.contains(4), "selection toggles");
        expect_eq(count_selected(piped, sel), std::size_t{4},
              "selection counts 2 rows x 2 columns");

        sel.toggle(1);
        require(!sel.contains(1), "toggle removes");
        expect_eq(count_selected(piped, sel), std::size_t{2},
              "selection after remove");
    }

    void test_validation_effect()
    {
        table_type m = make_table();
        constexpr auto price_col = table_type::column_id<"price">();
        m.set<price_col>(2, -1.0);

        auto all = tbl::views::make(m);
        auto issues = validate_prices(all);
        expect_eq(issues.size(), std::size_t{1}, "one invalid price");
        expect_eq(issues[0].row, std::size_t{2}, "invalid row key");
        expect_eq(issues[0].value, -1.0, "invalid value");

        auto qty5 = tbl::views::filter<"qty">(
            all, [](std::int64_t q) { return q >= 5; });
        expect_eq(validate_prices(qty5).size(), std::size_t{0},
              "filtered view hides invalid row 2");
    }

    void test_copy_tsv()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        auto projected = tbl::views::project<"id", "qty">(all);

        expect_eq(copy_tsv(projected),
              std::string{"id\tqty\n"
                          "1\t3\n"
                          "2\t8\n"
                          "3\t1\n"
                          "4\t8\n"
                          "5\t5\n"},
              "CSV/TSV copy from projected view");
    }

    void test_multiple_effects()
    {
        table_type m = make_table();
        auto piped =
            tbl::views::make(m) | tbl::views::sort<"price"> |
            tbl::views::filter<"qty">(
                [](std::int64_t q) { return q >= 5; }) |
            tbl::views::project<"id", "qty"> |
            tbl::views::limit(1, 2);

        int visited = 0;
        double sum = 0.0;
        auto count = [&](auto *, tbl::model::cell) { ++visited; };
        auto add = [&](auto *p, tbl::model::cell) {
            using T = std::remove_pointer_t<decltype(p)>;
            if constexpr (std::is_arithmetic_v<T>)
                sum += static_cast<double>(*p);
        };
        static_assert(tbl::concepts::handle<decltype(count), table_type>);
        static_assert(tbl::concepts::handle<decltype(add), table_type>);

        auto handles = std::make_tuple(count, add);
        auto effect = [&](auto const &v) {
            user::run_effect(v, handles);
        };
        static_assert(tbl::concepts::effect<decltype(effect),
                                            decltype(piped)>);
        effect(piped);

        expect_eq(visited, 4, "multi-handle visited cells");
        expect_eq(sum, 22.0, "multi-handle sum");

        // 同一批 cell 也可以同时产出渲染命令和复制文本。
        auto cmds = render_commands(piped);
        expect_eq(cmds.size(), std::size_t{2}, "render command count");
        require(copy_tsv(piped).find("4\t8") != std::string::npos,
                "copy sees same pipeline");
    }

    void test_empty_limit()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        auto empty = tbl::views::limit(all, 99, 10);

        require(empty.size() == 0, "limit beyond end is empty");
        require(render_commands(empty).empty(), "empty render");

        int visited = 0;
        auto count = [&](auto *, tbl::model::cell) { ++visited; };
        auto handles = std::make_tuple(count);
        user::run_effect(empty, handles);
        expect_eq(visited, 0, "empty effect visits nothing");
    }

    void test_projected_click()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        auto projected = tbl::views::project<"id", "qty">(all);
        constexpr auto id_col = table_type::column_id<"id">();
        constexpr auto qty_col = table_type::column_id<"qty">();

        auto set_qty = [](auto *p, tbl::model::cell) {
            using T = std::remove_pointer_t<decltype(p)>;
            if constexpr (std::is_same_v<T, std::int64_t>)
                *p = 99;
        };

        // 投影后第 1 列是 qty，不是 price。
        click_cell(projected, 0, 1, set_qty);
        expect_eq(m.get_ref<qty_col>(0), std::int64_t{99},
                  "projected column index maps to model qty");
        expect_eq(m.get_ref<id_col>(0), std::int64_t{1},
                  "projected click leaves id intact");
    }

    void test_handle_reuse()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        auto sorted = tbl::views::sort<"price">(all);

        std::vector<std::size_t> row_ids;
        auto collect = [&](auto *, tbl::model::cell c) {
            row_ids.push_back(c.row_id);
        };
        auto handles = std::make_tuple(collect);

        user::run_effect(all, handles);
        const std::size_t all_count = row_ids.size();
        require(!row_ids.empty() && row_ids.front() == 0,
                "all view starts at row 0");

        row_ids.clear();
        user::run_effect(sorted, handles);
        expect_eq(row_ids.size(), all_count,
                  "same handle sees same cell count");
        require(!row_ids.empty() && row_ids.front() == 1,
                "sorted view starts at row key 1");
    }

    void test_input_int_bool()
    {
        table_type m = make_table();
        auto all = tbl::views::make(m);
        constexpr auto qty_col = table_type::column_id<"qty">();
        constexpr auto active_col = table_type::column_id<"active">();

        type_cell(all, 0, qty_col, "42");
        expect_eq(m.get_ref<qty_col>(0), std::int64_t{42},
                  "text input writes int");

        type_cell(all, 0, active_col, "0");
        expect_eq(m.get_ref<active_col>(0), false,
                  "text input writes bool");
    }

} // namespace test

int main()
{
    int passed = 0;
    int failed = 0;

    const auto run = [&](std::string_view name, auto &&f) {
        try
        {
            f();
            ++passed;
            std::cout << "[PASS] " << name << "\n";
        }
        catch (const std::exception &e)
        {
            ++failed;
            std::cout << "[FAIL] " << name << ": " << e.what() << "\n";
        }
    };

    run("handle_cell", test::test_handle_cell);
    run("input_cell", test::test_input_cell);
    run("render_effect", test::test_render_effect);
    run("projection_effect", test::test_projection_effect);
    run("pipeline_effect", test::test_pipeline_effect);
    run("click_after_sort", test::test_click_after_sort);
    run("selection_effect", test::test_selection_effect);
    run("validation_effect", test::test_validation_effect);
    run("copy_tsv", test::test_copy_tsv);
    run("multiple_effects", test::test_multiple_effects);
    run("empty_limit", test::test_empty_limit);
    run("projected_click", test::test_projected_click);
    run("handle_reuse", test::test_handle_reuse);
    run("input_int_bool", test::test_input_int_bool);

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
