#include <cstdint>
#include <iostream>
#include <exception>
#include <memory>
#include <vector>

// NOLINTBEGIN
#include <cstdint>
#include <bit>
#include <cassert>
#include <cstdio>

// ============ 1. 位域 struct ============
struct Packed
{
    std::uint32_t mode : 3;   // 低 3 位   bit 0..2
    std::uint32_t speed : 5;  // 接下来     bit 3..7
    std::uint32_t code : 8;   // 再         bit 8..15
    std::uint32_t value : 16; // 高         bit 16..31

    // ============ 3. 打包 / 解包辅助函数 ============
    static constexpr std::uint32_t to_value_type(const Packed &p) noexcept
    {
        return std::bit_cast<std::uint32_t>(p); // 编译期保证 sizeof 相等
    }
    static constexpr Packed from_value_type(std::uint32_t raw) noexcept
    {
        return std::bit_cast<Packed>(raw);
    }
};

// ============ 2. 编译期守卫（缺一不可）============
static_assert(std::is_trivially_copyable_v<Packed>,
              "bit_cast / memcpy 要求 trivially copyable");
static_assert(std::is_standard_layout_v<Packed>, "布局语义要求 standard layout");
static_assert(sizeof(Packed) == sizeof(std::uint32_t));

// NOLINTEND
int main()
try
{ // ---- 用法 1：对象方式，逐字段赋值 ----
    Packed p{5, 17, 165, 4660};
    assert(p.mode == 5 && p.speed == 17 && p.code == 0xA5 && p.value == 0x1234);
    p.mode = 5;       // 3 位，取值 0..7
    p.speed = 17;     // 5 位，取值 0..31
    p.code = 0xA5;    // 8 位，取值 0..255
    p.value = 0x1234; // 16 位，取值 0..65535

    // ---- 用法 2：整体当 uint32_t 用（零开销）----
    std::uint32_t raw = Packed::to_value_type(p);
    std::printf("raw = 0x%08X\n", raw); // 0x1234A555? 见下方布局说明

    // ---- 用法 3：从整数整体解包回对象 ----
    Packed q = Packed::from_value_type(raw);
    std::printf("mode=%u speed=%u code=0x%02X value=0x%04X\n", q.mode, q.speed, q.code,
                q.value);

    // ---- 用法 4：从字段直接构造 ----
    Packed r = Packed(3, 31, 0xFF, 0xBEEF);
    std::printf("r.raw = 0x%08X\n", Packed::to_value_type(r));

    // ---- 用法 5：整体赋值后按字段读 ----
    Packed s = Packed::from_value_type(0xDEADBEEF);
    std::printf("s.mode = %u\n", s.mode); // 取低 3 位

    // ---- 用法 6：当函数参数/返回值（按值传递，4 字节）----
    auto invert_high = [](Packed x) {
        x.value = static_cast<std::uint16_t>(~x.value);
        return x;
    };
    Packed t = invert_high(r);
    std::printf("t.raw = 0x%08X\n", Packed::to_value_type(t));
    std::cout << "main done\n";
    return 0;
}
catch (const std::exception &e)
{
    std::cerr << "Exception: " << e.what() << '\n';
    return 1;
}
catch (...)
{
    std::cerr << "Unknown exception\n";
    return 1;
}