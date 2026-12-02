#include <format>
#include <iostream>
#include <meta>
#include <ranges>
#include <string>
#include <string_view>

template <auto V>
struct Derive
{
    constexpr bool operator==(const Derive &) const noexcept = default;
};
template <auto V>
inline constexpr Derive<V> derive;

inline constexpr struct
{
} Debug;

template <class T>
consteval bool has_debug_annotation()
{
    return !std::meta::annotations_of_with_type(^^T, ^^Derive<Debug>).empty();
}

template <class T>
    requires(has_debug_annotation<T>())
struct std::formatter<T>
{
    constexpr auto parse(std::format_parse_context &ctx)
    {
        return ctx.begin(); // 不支持 width/alignment/spec
    }

    template <class Ctx>
    auto format(const T &value, Ctx &ctx) const
    {
        auto out = ctx.out();
        out = std::format_to(out, "{}", std::meta::identifier_of(^^T));
        out = std::format_to(out, "{}", "{");
        constexpr auto members = std::define_static_array(
            std::meta::nonstatic_data_members_of(
                ^^T, std::meta::access_context::current()));
        template for (constexpr auto I : std::views::indices(members.size()))
        {
            constexpr auto m = members[I];
            using MT = std::remove_cvref_t<decltype(value.[:m:])>;
            if (I != 0)
                out = std::format_to(out, ", ");
            out = std::format_to(out, ".{}=", std::meta::identifier_of(m));
            if constexpr (std::formattable<MT, char>)
                out = std::format_to(out, "{}", value.[:m:]);
            else
                out = std::format_to(out, "{}", "<unformattable>");
        }
        return std::format_to(out, "{}", "}");
    }
};

enum class Color
{
    red,
    green
};

struct [[= derive<Debug>]] Point
{
    int x;
    int y;
};

struct [[= derive<Debug>]] AllTypes
{
    bool b;
    char c;
    signed char sc;
    unsigned char uc;
    short s;
    unsigned short us;
    int i;
    unsigned int ui;
    long l;
    unsigned long ul;
    long long ll;
    unsigned long long ull;
    float f;
    double d;
    long double ld;
    std::string str;
    std::string_view sv;
    const char *cstr;
    char arr[8];
    Color color;
    void *ptr;
};

struct [[= derive<Debug>]] Plain
{
    int x;
};

int main()
{
    Point p{.x = 1, .y = 2};
    std::cout << std::format("p={}\n", p);

    AllTypes a{};
    a.b = true;
    a.c = 'A';
    a.sc = -1;
    a.uc = 2;
    a.s = -3;
    a.us = 4;
    a.i = -5;
    a.ui = 6;
    a.l = -7;
    a.ul = 8;
    a.ll = -9;
    a.ull = 10;
    a.f = 1.5F;
    a.d = 2.5;
    a.ld = 3.5L;
    a.str = "std::string";
    a.sv = "std::string_view";
    a.cstr = "const char*";
    std::snprintf(a.arr, sizeof(a.arr), "%s", "arr");
    a.color = Color::green;
    a.ptr = nullptr;
    std::cout << std::format("all={}\n", a);

    std::cout << "formattable:"
              << " bool=" << std::formattable<bool, char>
              << " int=" << std::formattable<int, char>
              << " long double=" << std::formattable<long double, char>
              << " string=" << std::formattable<std::string, char>
              << " string_view=" << std::formattable<std::string_view, char>
              << " const char*=" << std::formattable<const char *, char>
              << " char[8]=" << std::formattable<char[8], char>
              << " enum=" << std::formattable<Color, char>
              << " void*=" << std::formattable<void *, char> << "\n";
}
