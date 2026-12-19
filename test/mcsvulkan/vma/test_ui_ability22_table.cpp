#include <any>
#include <array>
#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <deque>
#include <format>
#include <functional>
#include <exception>
#include <flat_map>
#include <iostream>
#include <memory>
#include <optional>
#include <print>
#include <chrono>
#include <random>
#include <span>
#include <stdexcept>
#include <string_view>
#include <stdint.h>
#include <thread>
#include <tuple>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include <memory_resource> // pmr 内存资源

#include "../head.hpp"
#include "../meta/soa_view.hpp"

// IME 预编辑需要真正的 Win32 HWND（GLFWwindow* 不是 HWND）
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

using mcs::vulkan::Instance;
using mcs::vulkan::tool::create_instance;
using mcs::vulkan::tool::create_debugger;
using mcs::vulkan::tool::create_physical_device_selector;
using mcs::vulkan::vkMakeVersion;
using mcs::vulkan::vkApiVersion;

using mcs::vulkan::tool::enable_intance_build;
using mcs::vulkan::tool::structure_chain;
using mcs::vulkan::tool::create_queue_family_index_selector;
using mcs::vulkan::tool::create_logical_device;
using mcs::vulkan::tool::create_swapchain;
using mcs::vulkan::tool::create_pipeline_layout;
using mcs::vulkan::tool::create_graphics_pipeline;
using mcs::vulkan::tool::create_command_pool;
using mcs::vulkan::tool::frame_context;
using mcs::vulkan::tool::sType;
using mcs::vulkan::tool::create_descriptor_set_layout;
using mcs::vulkan::tool::create_descriptor_pool;

using mcs::vulkan::camera::camera_interface;
using mcs::vulkan::input::glfw_input;

using mcs::vulkan::raii_vulkan;
using mcs::vulkan::PhysicalDevice;
using mcs::vulkan::Debugger;
using mcs::vulkan::surface_impl;
using mcs::vulkan::wsi::glfw::Window;
using mcs::vulkan::Queue;

using mcs::vulkan::LogicalDevice;

using mcs::vulkan::tool::make_pNext;
using mcs::vulkan::tool::pNext;
using mcs::vulkan::tool::Flags;

using mcs::vulkan::CommandPool;
using mcs::vulkan::CommandBuffers;
using mcs::vulkan::CommandBuffer;
using mcs::vulkan::CommandBufferView;
using mcs::vulkan::Fence;

using mcs::vulkan::DescriptorSetLayout;
using mcs::vulkan::DescriptorPool;
using mcs::vulkan::DescriptorSets;
using mcs::vulkan::DescriptorSetLayout;

using raii_vma = mcs::vulkan::raii_vma;

using mcs::vulkan::tool::simple_copy_buffer;

using mcs::vulkan::meta::make_aggregate_ref;
using mcs::vulkan::meta::make_aggregate;
using mcs::vulkan::meta::field;
using mcs::vulkan::meta::method;
using mcs::vulkan::meta::static_string;

using mcs::vulkan::ecs::gen_soa_aggregate;
using mcs::vulkan::ecs::gen_soa_struct;
using mcs::vulkan::ecs::soa_vector;
using mcs::vulkan::ecs::proxy_value;

using mcs::vulkan::task::make_task;
using mcs::vulkan::task::init_task;
using mcs::vulkan::task::schedulable_task;

using mcs::vulkan::match;

using mcs::vulkan::fatal_error;

constexpr uint32_t WIDTH = 1536;
constexpr uint32_t HEIGHT = 1000; // 给底部能力条留空间

// 3D 占用的屏幕区域（UI 不覆盖这里）
constexpr float k3dAreaW = 300.0F;
constexpr float k3dAreaH = 240.0F;

// 底部能力条的 tile 网格
constexpr float kTileW = 100.0F;
constexpr float kTileH = 65.0F;
constexpr float kTileGap = 8.0F;
constexpr float kTileX = 20.0F;
constexpr float kTileY = 664.0F;

// 共用的混合/写掩码常量，避免每个 demo 块重复定义
constexpr VkColorComponentFlags kColorWriteRGBA =
    VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
    VK_COLOR_COMPONENT_A_BIT;
constexpr VkColorBlendEquationEXT kBlendNone{VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ZERO,
                                             VK_BLEND_OP_ADD,      VK_BLEND_FACTOR_ZERO,
                                             VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD};
constexpr auto TITLE = "test_my_triangle";

static constexpr auto MAX_FRAMES_IN_FLIGHT = 2;

namespace camera
{
    using mcs::vulkan::camera::composeTRS;
    using mcs::vulkan::camera::extractTranslationScale;
    using mcs::vulkan::camera::VulkanNDCConfig;
    using mcs::vulkan::camera::transform;
    using mcs::vulkan::camera::computeAnchorOffset;
    using mcs::vulkan::camera::transformPointToWorld;
    using mcs::vulkan::camera::RightHandedView;
    using mcs::vulkan::camera::LeftHandedView;
    using mcs::vulkan::camera::VulkanPerspectiveProjection;
    using mcs::vulkan::camera::VulkanOrthographicProjection;
    using mcs::vulkan::camera::VulkanUIOrthographicProjection;
    using mcs::vulkan::camera::GenCamera;
}; // namespace camera

namespace mesh
{
    using mcs::vulkan::memory::buffer_base;
    using mcs::vulkan::memory::auto_map_buffer;
    using mcs::vulkan::memory::create_simple_buffer;
    using mcs::vulkan::memory::create_staging_buffer;

    using index_type = uint32_t;

    using position_3d = glm::vec3;

}; // namespace mesh

namespace font
{
    // 2. Library Initialization
    using freetype_loader = mcs::vulkan::font::freetype::loader;

    using mcs::vulkan::font::FontType;

    using mcs::vulkan::font::texture_info;
    using mcs::vulkan::font::FontInfo;
    using mcs::vulkan::font::font_register;

    using mcs::vulkan::font::font_registration;

    using mcs::vulkan::font::GenFontContext;
    using mcs::vulkan::font::GenFontFactory;
    using mcs::vulkan::font::GenFontSelector;
    using mcs::vulkan::font::make_font_factory;

}; // namespace font

struct FrameClock
{
    using Clock = std::chrono::steady_clock;    // 单调时钟，适合测时间间隔
    Clock::time_point startTime = Clock::now(); // 程序启动时自动记录
    Clock::time_point lastTime = startTime;
    float deltaTime = 0.016f;

    // 返回从 startTime 到现在的秒数（float）
    float getElapsed() const noexcept
    {
        return std::chrono::duration<float>(Clock::now() - startTime).count();
    }
};

struct my_render
{

    struct image_info
    {
        struct trans
        {
            VkImageLayout layout;
            VkAccessFlags2 access_mask;
            VkPipelineStageFlags2 stage_mask;
        };
        VkImage image;
        VkImageAspectFlags aspect_mask;
        trans src;
        trans dst;
    };
    constexpr static VkImageMemoryBarrier2 to_barrier(const image_info &info) noexcept
    {
        return VkImageMemoryBarrier2{
            .sType = sType<VkImageMemoryBarrier2>(),
            // Specify the pipeline stages and access masks for the barrier
            .srcStageMask = info.src.stage_mask,
            .srcAccessMask = info.src.access_mask,
            .dstStageMask = info.dst.stage_mask,
            .dstAccessMask = info.dst.access_mask,
            // Specify the old and new layouts of the image
            .oldLayout = info.src.layout,
            .newLayout = info.dst.layout,
            // We are not changing the ownership between queues
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            // Specify the image to be affected by this barrier
            .image = info.image,
            // Define the subresource range (which parts of the image are affected)
            .subresourceRange = {.aspectMask = info.aspect_mask,
                                 .baseMipLevel = 0,
                                 .levelCount = VK_REMAINING_MIP_LEVELS,
                                 .baseArrayLayer = 0,
                                 .layerCount = VK_REMAINING_ARRAY_LAYERS}};
    }

    constexpr static void transition_image_layout(
        const CommandBufferView &commandBuffer,
        std::span<const VkImageMemoryBarrier2> barriers) noexcept
    {
        commandBuffer.pipelineBarrier2(VkDependencyInfo{
            .sType = sType<VkDependencyInfo>(),
            .pNext = nullptr,
            .dependencyFlags = 0,
            .memoryBarrierCount = 0,
            .pMemoryBarriers = nullptr,
            .bufferMemoryBarrierCount = 0,
            .pBufferMemoryBarriers = nullptr,
            .imageMemoryBarrierCount = static_cast<uint32_t>(barriers.size()),
            .pImageMemoryBarriers = barriers.data()});
    }
    template <std::same_as<image_info>... T>
    constexpr static void transition_image_layout(const CommandBufferView &commandBuffer,
                                                  T... info) noexcept
    {
        std::array<VkImageMemoryBarrier2, sizeof...(T)> barriers{to_barrier(info)...};
        transition_image_layout(commandBuffer, barriers);
    }

    // VkDependencyInfo 的数据头：完整表达 flags + 三类 barrier 数组
    struct barrier2_header
    {
        VkDependencyFlags flags;
        std::uint32_t memory_count;
        std::uint32_t buffer_count;
        std::uint32_t image_count;
    };

    static constexpr std::uint32_t align_up(std::uint32_t value,
                                            std::uint32_t alignment) noexcept
    {
        return (value + alignment - 1) / alignment * alignment;
    }

    // 解析函数版本：数据 = [header][memory][buffer][image] → vkCmdPipelineBarrier2
    static void parse_transition(std::span<const std::byte> data,
                                 const CommandBufferView &commandBuffer)
    {
        const auto *base = data.data();
        const auto *head = reinterpret_cast<const barrier2_header *>(base);
        std::uint32_t offset = static_cast<std::uint32_t>(sizeof(barrier2_header));

        offset = align_up(offset, alignof(VkMemoryBarrier2));
        const auto *memory = reinterpret_cast<const VkMemoryBarrier2 *>(base + offset);
        offset +=
            head->memory_count * static_cast<std::uint32_t>(sizeof(VkMemoryBarrier2));

        offset = align_up(offset, alignof(VkBufferMemoryBarrier2));
        const auto *buffer =
            reinterpret_cast<const VkBufferMemoryBarrier2 *>(base + offset);
        offset += head->buffer_count *
                  static_cast<std::uint32_t>(sizeof(VkBufferMemoryBarrier2));

        offset = align_up(offset, alignof(VkImageMemoryBarrier2));
        const auto *image =
            reinterpret_cast<const VkImageMemoryBarrier2 *>(base + offset);

        VkDependencyInfo info{};
        info.sType = sType<VkDependencyInfo>();
        info.dependencyFlags = head->flags;
        info.memoryBarrierCount = head->memory_count;
        info.pMemoryBarriers = memory;
        info.bufferMemoryBarrierCount = head->buffer_count;
        info.pBufferMemoryBarriers = buffer;
        info.imageMemoryBarrierCount = head->image_count;
        info.pImageMemoryBarriers = image;
        commandBuffer.pipelineBarrier2(info);
    }

    // copyImageToBuffer 的数据头
    struct copy_image_to_buffer_info
    {
        VkImage src;
        VkImageLayout layout;
        VkBuffer dst;
    };

    // 解析函数版本：数据 = [info][count][VkBufferImageCopy × count] → 发射。
    static void parse_copy_image_to_buffer(std::span<const std::byte> data,
                                           const CommandBufferView &commandBuffer)
    {
        const auto *info =
            reinterpret_cast<const copy_image_to_buffer_info *>(data.data());
        const auto *count = reinterpret_cast<const std::uint32_t *>(
            data.data() + sizeof(copy_image_to_buffer_info));
        constexpr auto align = static_cast<std::uint32_t>(alignof(VkBufferImageCopy));
        const auto header = static_cast<std::uint32_t>(sizeof(copy_image_to_buffer_info) +
                                                       sizeof(std::uint32_t));
        const auto offset = (header + align - 1) / align * align;
        const auto *regions =
            reinterpret_cast<const VkBufferImageCopy *>(data.data() + offset);

        commandBuffer.copyImageToBuffer(
            info->src, info->layout, info->dst,
            std::span<const VkBufferImageCopy>{regions, *count});
    }

    // blitImage 的数据头（pass 外：layer/主图之间的拷贝+缩放+格式转换）
    struct blit_image_header
    {
        VkImage src;
        VkImageLayout src_layout;
        VkImage dst;
        VkImageLayout dst_layout;
        VkFilter filter;
    };

    // 解析函数版本：数据 = [header][count][VkImageBlit × count] → 发射。
    static void parse_blit_image(std::span<const std::byte> data,
                                 const CommandBufferView &commandBuffer)
    {
        const auto *head = reinterpret_cast<const blit_image_header *>(data.data());
        const auto *count = reinterpret_cast<const std::uint32_t *>(
            data.data() + sizeof(blit_image_header));
        constexpr auto align = static_cast<std::uint32_t>(alignof(VkImageBlit));
        const auto header =
            static_cast<std::uint32_t>(sizeof(blit_image_header) + sizeof(std::uint32_t));
        const auto offset = (header + align - 1) / align * align;
        const auto *regions = reinterpret_cast<const VkImageBlit *>(data.data() + offset);

        commandBuffer.blitImage(head->src, head->src_layout, head->dst, head->dst_layout,
                                std::span<const VkImageBlit>{regions, *count},
                                head->filter);
    }
};

struct Vertex // NOLINT
{
    glm::vec3 pos;
    glm::vec2 texCoord;
    glm::vec3 normal{0.0F, 0.0F, 1.0F};
};
struct VertexAttribute
{
    glm::vec3 color; // 仅颜色
};

// diff: [test_dod14] start: 让3D和UI各自一份。推送常量切换
// 相机/灯光 UBO 定义在 test_ui_ability7_shader_abi.hpp
// diff: [test_dod14] end

// diff: [texture] start

void generateCheckerboardTexture(uint8_t *pixels, int width, int height,
                                 uint8_t color1[4], uint8_t color2[4],
                                 int checkerSize = 32)
{
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            int tileX = x / checkerSize;
            int tileY = y / checkerSize;
            bool isEven = ((tileX + tileY) % 2) == 0;

            uint8_t *pixel = &pixels[(y * width + x) * 4];
            if (isEven)
            {
                pixel[0] = color1[0];
                pixel[1] = color1[1];
                pixel[2] = color1[2];
                pixel[3] = color1[3];
            }
            else
            {
                pixel[0] = color2[0];
                pixel[1] = color2[1];
                pixel[2] = color2[2];
                pixel[3] = color2[3];
            }
        }
    }
}

void generateGradientTexture(uint8_t *pixels, int width, int height, uint8_t topColor[4],
                             uint8_t bottomColor[4])
{
    for (int y = 0; y < height; ++y)
    {
        float t = static_cast<float>(y) / (height - 1);
        for (int x = 0; x < width; ++x)
        {
            uint8_t *pixel = &pixels[(y * width + x) * 4];

            pixel[0] = static_cast<uint8_t>(topColor[0] * (1 - t) + bottomColor[0] * t);
            pixel[1] = static_cast<uint8_t>(topColor[1] * (1 - t) + bottomColor[1] * t);
            pixel[2] = static_cast<uint8_t>(topColor[2] * (1 - t) + bottomColor[2] * t);
            pixel[3] = 255;
        }
    }
}

// diff: [camera_perspective] end
//diff: [test_dod8] start
struct object_data
{
    glm::mat4 matrix;
};
struct VertexTransform
{
    glm::mat4 matrix = glm::mat4(1.0f);
};
struct UvTransform
{
    glm::vec2 scale{1.0f, 1.0f};
    glm::vec2 offset{0.0f, 0.0f};

    // 默认：完整纹理
    constexpr static UvTransform identity() noexcept
    {
        return {};
    }

    // 从目标矩形的四个纹理坐标构造
    static UvTransform from_target_verts(std::span<const glm::vec2> target)
    {
        // 对轴对齐矩形直接取边界
        float l = std::min({target[0].x, target[1].x, target[2].x, target[3].x});
        float r = std::max({target[0].x, target[1].x, target[2].x, target[3].x});
        float b = std::min({target[0].y, target[1].y, target[2].y, target[3].y});
        float t = std::max({target[0].y, target[1].y, target[2].y, target[3].y});
        return {.scale = {r - l, t - b}, .offset = {l, b}};
    }

    // 也可以接受 origin（默认为标准 [0,1]²）和目标，用于完整仿射
    static UvTransform from_verts(std::span<const glm::vec2> origin,
                                  std::span<const glm::vec2> target)
    {
        // 与 from_target_verts 类似，但考虑 origin 缩放
        float ol = std::min({origin[0].x, origin[1].x, origin[2].x, origin[3].x});
        float or_ = std::max({origin[0].x, origin[1].x, origin[2].x, origin[3].x});
        float ob = std::min({origin[0].y, origin[1].y, origin[2].y, origin[3].y});
        float ot = std::max({origin[0].y, origin[1].y, origin[2].y, origin[3].y});

        float tl = std::min({target[0].x, target[1].x, target[2].x, target[3].x});
        float tr = std::max({target[0].x, target[1].x, target[2].x, target[3].x});
        float tb = std::min({target[0].y, target[1].y, target[2].y, target[3].y});
        float tt = std::max({target[0].y, target[1].y, target[2].y, target[3].y});

        glm::vec2 originSize{or_ - ol, ot - ob};
        glm::vec2 targetSize{tr - tl, tt - tb};
        glm::vec2 originBase{ol, ob};
        glm::vec2 targetBase{tl, tb};

        glm::vec2 scale = targetSize / originSize;
        glm::vec2 offset = targetBase - originBase * scale;

        return {scale, offset};
    }
};

//diff: [test_dod16] start
// ABI v19：拾取像素不再是 (object_key, packed, object_entity) 的人为拼装，
// 而是 CPU 定义的 hover_data。这里只保留 CPU 侧的 dirty 版本号工具。
template <std::size_t Bits>
class render_version
{
    static_assert(Bits >= 1 && Bits <= 32,
                  "render_version: bit width must be in [1, 32]");

  public:
    // ── 最佳底层 uint 类型 ────────────────────────────────
    //   Bits <=  8 → uint8_t
    //   Bits <= 16 → uint16_t
    //   Bits <= 32 → uint32_t
    template <std::size_t B>
    using best_uint_t =
        std::conditional_t<(B <= 8), std::uint8_t,
                           std::conditional_t<(B <= 16), std::uint16_t, std::uint32_t>>;

    using underlying_t = best_uint_t<Bits>;

    static constexpr std::size_t bit_width = Bits;

    // ── 掩码：全 1 ────────────────────────────────────────
    //   用 lambda + if constexpr 避开 `1u << 32` 的 UB
    static constexpr underlying_t mask = [] {
        if constexpr (Bits >= 32)
            return static_cast<underlying_t>(~std::uint32_t{0});
        else
            return static_cast<underlying_t>((std::uint32_t{1} << Bits) - 1u);
    }();

    // ── 构造 ─────────────────────────────────────────────
    constexpr render_version() noexcept = default;

    // 从外部整数导入：自动按 mask 截断
    constexpr explicit render_version(std::uint32_t v) noexcept
        : value_{static_cast<underlying_t>(v & mask)}
    {
    }

    // ── 自增：到 mask 后回绕到 0，永不越界 ────────────────
    constexpr render_version &operator++() noexcept
    {
        value_ = static_cast<underlying_t>((value_ + 1u) & mask);
        return *this;
    }
    constexpr render_version operator++(int) noexcept
    {
        auto old = *this;
        ++*this;
        return old;
    }

    // ── 隐式转换到最佳 uint 类型 ──────────────────────────
    [[nodiscard]] constexpr operator underlying_t() const noexcept
    {
        return value_;
    }

    // 显式取 uint32（打包用）
    [[nodiscard]] constexpr std::uint32_t to_u32() const noexcept
    {
        return static_cast<std::uint32_t>(value_);
    }

    [[nodiscard]] constexpr bool operator==(const render_version &) const noexcept =
        default;

  private:
    underlying_t value_ = 0;
};
using render_version_t = render_version<16>; // 16 位版本号
//diff: [test_dod16] end
struct mesh_data
{
    uint32_t vertexCount;  // 网格的顶点数量
    uint32_t vertexOffset; // 在全局顶点池中的偏移
    uint32_t indexOffset;  // 在全局索引池中的偏移
    uint32_t indexCount;   // 索引数量

    [[nodiscard]] VkDrawIndexedIndirectCommand getDrawCommand(
        uint32_t instanceCount, uint32_t firstInstance = 0) const noexcept
    {
        return {.indexCount = indexCount,
                .instanceCount = instanceCount,
                .firstIndex = indexOffset,
                .vertexOffset = static_cast<int32_t>(vertexOffset),
                .firstInstance = firstInstance};
    }
    bool operator==(const mesh_data &o) const noexcept = default;
    constexpr bool valid() const noexcept
    {
        return vertexCount != 0 && indexCount != 0;
    }
};
inline constexpr mesh_data kQuadMesh{4, 0, 0, 6};

#include "test_ui_ability19_dao.hpp"
#include "test_ui_ability7_shader_buffers.hpp"

using shader_data::UniformBufferObject;

// ═══════════════════════════════════════════════════════════════════════════
// ABI v19：拾取像素的内容 = hover_data，完全由 CPU 定义。
//   着色器侧只有一条约束：outPicking = inst.hover（逐字搬运）。
//   因此这里就是唯一解释 hover_data 的地方。
// ═══════════════════════════════════════════════════════════════════════════
using shader_data::hover_data;
using shader_data::hover_none;

// ═══════════════════════════════════════════════════════════════════════════
// shader_data instance <-> specialized layers
//
// 每个 Instance 类型只定义自己的 Layers 类型，层类型嵌套在该类型内部；
// 不存在跨机制共享的 geometry/style/mvp/... 结构。
//   split(instance)     -> 该实例专属的 Layers
//   assemble(layers)    -> 还原原实例
//
// 分组按 shader 的实际读取路径，而不是 ABI 字段声明顺序：
//   mvp     = 每实例 model（view/proj 是帧级 camera 数据）
//   geometry= 局部覆盖形状/尺寸/描边/裁剪；pixel-space，shader 内 clamp
//   style   = 颜色、颜色渐变、透明度、ColorMatrix/渐变停止点
//   texture = 采样输入：UV、纹理/采样器、mask、LOD、九宫格
//   glyph   = TexQuad 的独立 glyph fragment 分支（mode/px_range/flags）
//   effect  = 分支开关、阴影、模糊、噪声/滤镜/光照参数
//   hit     = 只写 picking 附件，不产生颜色像素
// 这里只做逐字段搬运；参数 clamp/合法性仍由 GPU shader 决定。
// ===========================================================================
namespace shader_instance
{
    namespace detail
    {
        template <class T, std::size_t N>
        constexpr void copy_array(T (&dst)[N], const T (&src)[N]) noexcept
        {
            for (std::size_t i = 0; i < N; ++i)
                dst[i] = src[i];
        }
    } // namespace detail

    // ── 机制 0：Shape ──────────────────────────────────────────────────────
    struct ShapeLayers
    {
        using instance_type = shader_data::Shape;
        static constexpr shader_data::Program program = shader_data::Program::Shape;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F};
            glm::vec4 radii_px{0.0F};
            float border_px{0.0F};
            float border_soft_px{0.5F};
            glm::vec2 arc{0.0F};
        };
        struct Style
        {
            glm::vec4 colors[4]{};
            glm::vec4 border_color{1.0F};
            glm::vec4 shadow_color{0.0F};
            glm::vec4 gradient{0.0F};
        };
        struct Effect
        {
            std::uint32_t effects{0};
            glm::vec2 shadow_offset_px{0.0F}; // 只被 FX_SHADOW 分支和顶点扩展读取
            float blur_px{0.0F};
            float spread{1.0F};
            glm::vec2 maskParams{8.0F, 8.0F}; // shader 当前只读 .x
            std::uint32_t maskFlags{0};
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Effect effect{};
        Hit hit{};
    };

    [[nodiscard]] inline ShapeLayers split(const shader_data::Shape &in) noexcept
    {
        ShapeLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.radii_px = in.radii_px;
        out.geometry.border_px = in.border_px;
        out.geometry.border_soft_px = in.border_soft_px;
        out.geometry.arc = in.arc;
        detail::copy_array(out.style.colors, in.colors);
        out.style.border_color = in.border_color;
        out.style.shadow_color = in.shadow_color;
        out.style.gradient = in.gradient;
        out.effect.effects = in.effects;
        out.effect.shadow_offset_px = in.shadow_offset_px;
        out.effect.blur_px = in.blur_px;
        out.effect.spread = in.spread;
        out.effect.maskParams = in.maskParams;
        out.effect.maskFlags = in.maskFlags;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::Shape assemble(const ShapeLayers &in) noexcept
    {
        shader_data::Shape out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.radii_px = in.geometry.radii_px;
        out.border_px = in.geometry.border_px;
        out.border_soft_px = in.geometry.border_soft_px;
        out.arc = in.geometry.arc;
        detail::copy_array(out.colors, in.style.colors);
        out.border_color = in.style.border_color;
        out.shadow_color = in.style.shadow_color;
        out.gradient = in.style.gradient;
        out.effects = in.effect.effects;
        out.shadow_offset_px = in.effect.shadow_offset_px;
        out.blur_px = in.effect.blur_px;
        out.spread = in.effect.spread;
        out.maskParams = in.effect.maskParams;
        out.maskFlags = in.effect.maskFlags;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 1：PathFill ───────────────────────────────────────────────────
    struct PathFillLayers
    {
        using instance_type = shader_data::PathFill;
        static constexpr shader_data::Program program = shader_data::Program::PathFill;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F};
            std::uint32_t point_count{0}; // shader clamp 到 16
            std::uint32_t curve_count{0}; // shader clamp 到 4
            glm::vec2 points[shader_data::PATH_MAX_POINTS]{};
            glm::vec2 curve[16]{};
        };
        struct Style
        {
            glm::vec4 color{1.0F};
            glm::vec4 color_b{1.0F};
            std::uint32_t flags{0}; // bit0: color -> color_b（由 shader mix 生成像素）
        };
        struct Effect
        {
            float aa_width{1.0F};
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Effect effect{};
        Hit hit{};
    };

    [[nodiscard]] inline PathFillLayers split(const shader_data::PathFill &in) noexcept
    {
        PathFillLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.point_count = in.point_count;
        out.geometry.curve_count = in.curve_count;
        detail::copy_array(out.geometry.points, in.points);
        detail::copy_array(out.geometry.curve, in.curve);
        out.style.color = in.color;
        out.style.color_b = in.color_b;
        out.style.flags = in.flags;
        out.effect.aa_width = in.aa_width;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::PathFill assemble(const PathFillLayers &in) noexcept
    {
        shader_data::PathFill out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.point_count = in.geometry.point_count;
        out.curve_count = in.geometry.curve_count;
        detail::copy_array(out.points, in.geometry.points);
        detail::copy_array(out.curve, in.geometry.curve);
        out.color = in.style.color;
        out.color_b = in.style.color_b;
        out.flags = in.style.flags;
        out.aa_width = in.effect.aa_width;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 2：PathStroke ─────────────────────────────────────────────────
    struct PathStrokeLayers
    {
        using instance_type = shader_data::PathStroke;
        static constexpr shader_data::Program program = shader_data::Program::PathStroke;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F};
            float width{1.0F};
            std::uint32_t point_count{0}; // shader clamp 到 16
            std::uint32_t cap{1};
            glm::vec2 points[shader_data::PATH_MAX_POINTS]{};
            glm::vec2 dash{0.0F};
            std::uint32_t curve_count{0}; // shader clamp 到 4
            glm::vec2 curve[16]{};
        };
        struct Style
        {
            glm::vec4 color{1.0F};
            glm::vec4 color_b{1.0F}; // shader 总是 color -> color_b
        };
        struct Effect
        {
            float aa_width{1.0F};
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Effect effect{};
        Hit hit{};
    };

    [[nodiscard]] inline PathStrokeLayers split(
        const shader_data::PathStroke &in) noexcept
    {
        PathStrokeLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.width = in.width;
        out.geometry.point_count = in.point_count;
        out.geometry.cap = in.cap;
        detail::copy_array(out.geometry.points, in.points);
        out.geometry.dash = in.dash;
        out.geometry.curve_count = in.curve_count;
        detail::copy_array(out.geometry.curve, in.curve);
        out.style.color = in.color;
        out.style.color_b = in.color_b;
        out.effect.aa_width = in.aa_width;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::PathStroke assemble(
        const PathStrokeLayers &in) noexcept
    {
        shader_data::PathStroke out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.width = in.geometry.width;
        out.point_count = in.geometry.point_count;
        out.cap = in.geometry.cap;
        detail::copy_array(out.points, in.geometry.points);
        out.dash = in.geometry.dash;
        out.curve_count = in.geometry.curve_count;
        detail::copy_array(out.curve, in.geometry.curve);
        out.color = in.style.color;
        out.color_b = in.style.color_b;
        out.aa_width = in.effect.aa_width;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 3：TexQuad ────────────────────────────────────────────────────
    struct TexQuadLayers
    {
        using instance_type = shader_data::TexQuad;
        static constexpr shader_data::Program program = shader_data::Program::Texture;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F};
            glm::vec2 shape{0.0F};
        };
        struct Style
        {
            glm::vec4 color{1.0F};
            float opacity{1.0F};
        };
        struct Texture
        {
            UvTransform uvTransform{};
            std::uint32_t textureIndex{0};
            std::uint32_t samplerIndex{0};
            UvTransform maskUv{};
            std::uint32_t maskTextureIndex{0};
            std::uint32_t maskSamplerIndex{0};
            std::uint32_t maskFlags{0};
            float lod{0.0F};
            std::uint32_t lodMode{0};
            glm::vec2 src_size{96.0F, 96.0F};
            glm::vec4 border{0.0F};
        };
        // 独立分支：glyph_flags.bit1 为真时，fragment 不再走 maskCoverage/alpha-mask，
        // 而是进入 shadeGlyphTex（FONT_NONE / FONT_BITMAP / distance-field 三条出像素路径）。
        // 所以这三个字段不放 Texture，单独作为 Glyph layer。
        struct Glyph
        {
            std::uint32_t glyph_mode{0};
            float px_range{0.0F};
            std::uint32_t glyph_flags{0}; // bit0: modulate; bit1: is-glyph
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Texture texture{};
        Glyph glyph{};
        Hit hit{};
    };

    [[nodiscard]] inline TexQuadLayers split(const shader_data::TexQuad &in) noexcept
    {
        TexQuadLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.shape = in.shape;
        out.style.color = in.color;
        out.style.opacity = in.opacity;
        out.texture.uvTransform = in.uvTransform;
        out.texture.textureIndex = in.textureIndex;
        out.texture.samplerIndex = in.samplerIndex;
        out.texture.maskUv = in.maskUv;
        out.texture.maskTextureIndex = in.maskTextureIndex;
        out.texture.maskSamplerIndex = in.maskSamplerIndex;
        out.texture.maskFlags = in.maskFlags;
        out.texture.lod = in.lod;
        out.texture.lodMode = in.lodMode;
        out.texture.src_size = in.src_size;
        out.texture.border = in.border;
        out.glyph.glyph_mode = in.glyph_mode;
        out.glyph.px_range = in.px_range;
        out.glyph.glyph_flags = in.glyph_flags;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::TexQuad assemble(const TexQuadLayers &in) noexcept
    {
        shader_data::TexQuad out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.shape = in.geometry.shape;
        out.color = in.style.color;
        out.opacity = in.style.opacity;
        out.uvTransform = in.texture.uvTransform;
        out.textureIndex = in.texture.textureIndex;
        out.samplerIndex = in.texture.samplerIndex;
        out.maskUv = in.texture.maskUv;
        out.maskTextureIndex = in.texture.maskTextureIndex;
        out.maskSamplerIndex = in.texture.maskSamplerIndex;
        out.maskFlags = in.texture.maskFlags;
        out.lod = in.texture.lod;
        out.lodMode = in.texture.lodMode;
        out.src_size = in.texture.src_size;
        out.border = in.texture.border;
        out.glyph_mode = in.glyph.glyph_mode;
        out.px_range = in.glyph.px_range;
        out.glyph_flags = in.glyph.glyph_flags;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 4：BlurQuad ───────────────────────────────────────────────────
    struct BlurQuadLayers
    {
        using instance_type = shader_data::BlurQuad;
        static constexpr shader_data::Program program = shader_data::Program::Blur;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F};
            glm::vec2 shape{0.0F};
        };
        struct Style
        {
            glm::vec4 color{1.0F};
        };
        struct Texture
        {
            UvTransform uvTransform{};
            std::uint32_t textureIndex{0};
            std::uint32_t samplerIndex{0};
        };
        struct Effect
        {
            float radius{8.0F};
            std::uint32_t taps{3}; // shader clamp 到 1..6
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Texture texture{};
        Effect effect{};
        Hit hit{};
    };

    [[nodiscard]] inline BlurQuadLayers split(const shader_data::BlurQuad &in) noexcept
    {
        BlurQuadLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.shape = in.shape;
        out.style.color = in.color;
        out.texture.uvTransform = in.uvTransform;
        out.texture.textureIndex = in.textureIndex;
        out.texture.samplerIndex = in.samplerIndex;
        out.effect.radius = in.radius;
        out.effect.taps = in.taps;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::BlurQuad assemble(const BlurQuadLayers &in) noexcept
    {
        shader_data::BlurQuad out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.shape = in.geometry.shape;
        out.color = in.style.color;
        out.uvTransform = in.texture.uvTransform;
        out.textureIndex = in.texture.textureIndex;
        out.samplerIndex = in.texture.samplerIndex;
        out.radius = in.effect.radius;
        out.taps = in.effect.taps;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 5：ColorMatrix ────────────────────────────────────────────────
    struct ColorMatrixLayers
    {
        using instance_type = shader_data::ColorMatrix;
        static constexpr shader_data::Program program = shader_data::Program::ColorMatrix;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F};
            glm::vec2 shape{0.0F};
        };
        struct Style
        {
            glm::vec4 color{1.0F};
            glm::mat4 matrix{1.0F};
            glm::vec4 offset{0.0F};
            float opacity{1.0F};
        };
        struct Texture
        {
            UvTransform uvTransform{};
            std::uint32_t textureIndex{0};
            std::uint32_t samplerIndex{0};
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Texture texture{};
        Hit hit{};
    };

    [[nodiscard]] inline ColorMatrixLayers split(
        const shader_data::ColorMatrix &in) noexcept
    {
        ColorMatrixLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.shape = in.shape;
        out.style.color = in.color;
        out.style.matrix = in.matrix;
        out.style.offset = in.offset;
        out.style.opacity = in.opacity;
        out.texture.uvTransform = in.uvTransform;
        out.texture.textureIndex = in.textureIndex;
        out.texture.samplerIndex = in.samplerIndex;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::ColorMatrix assemble(
        const ColorMatrixLayers &in) noexcept
    {
        shader_data::ColorMatrix out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.shape = in.geometry.shape;
        out.color = in.style.color;
        out.matrix = in.style.matrix;
        out.offset = in.style.offset;
        out.opacity = in.style.opacity;
        out.uvTransform = in.texture.uvTransform;
        out.textureIndex = in.texture.textureIndex;
        out.samplerIndex = in.texture.samplerIndex;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 6：NoiseQuad ──────────────────────────────────────────────────
    struct NoiseQuadLayers
    {
        using instance_type = shader_data::NoiseQuad;
        static constexpr shader_data::Program program = shader_data::Program::Noise;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F};
            glm::vec2 shape{0.0F};
        };
        struct Style
        {
            glm::vec4 color_a{1.0F};
            glm::vec4 color_b{0.0F, 0.0F, 0.0F, 1.0F};
        };
        struct Effect
        {
            float frequency{6.0F};
            float seed{0.0F};
            std::uint32_t octaves{4}; // shader clamp 到 1..6
            std::uint32_t flags{1};
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Effect effect{};
        Hit hit{};
    };

    [[nodiscard]] inline NoiseQuadLayers split(const shader_data::NoiseQuad &in) noexcept
    {
        NoiseQuadLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.shape = in.shape;
        out.style.color_a = in.color_a;
        out.style.color_b = in.color_b;
        out.effect.frequency = in.frequency;
        out.effect.seed = in.seed;
        out.effect.octaves = in.octaves;
        out.effect.flags = in.flags;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::NoiseQuad assemble(
        const NoiseQuadLayers &in) noexcept
    {
        shader_data::NoiseQuad out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.shape = in.geometry.shape;
        out.color_a = in.style.color_a;
        out.color_b = in.style.color_b;
        out.frequency = in.effect.frequency;
        out.seed = in.effect.seed;
        out.octaves = in.effect.octaves;
        out.flags = in.effect.flags;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 7：GradientQuad ───────────────────────────────────────────────
    struct GradientQuadLayers
    {
        using instance_type = shader_data::GradientQuad;
        static constexpr shader_data::Program program = shader_data::Program::Gradient;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F};
            glm::vec2 shape{0.0F};
        };
        struct Style
        {
            glm::vec4 color{1.0F};
            std::uint32_t stop_count{2}; // shader clamp 到 2..8
            std::uint32_t mode{0};       // 0/1/2，另有 3=sRGB stop
            glm::vec2 p0{0.0F};
            glm::vec2 p1{1.0F};
            glm::vec4 stop_color[8]{};
            float stop_pos[8]{};
            float opacity{1.0F};
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Hit hit{};
    };

    [[nodiscard]] inline GradientQuadLayers split(
        const shader_data::GradientQuad &in) noexcept
    {
        GradientQuadLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.shape = in.shape;
        out.style.color = in.color;
        out.style.stop_count = in.stop_count;
        out.style.mode = in.mode;
        out.style.p0 = in.p0;
        out.style.p1 = in.p1;
        detail::copy_array(out.style.stop_color, in.stop_color);
        detail::copy_array(out.style.stop_pos, in.stop_pos);
        out.style.opacity = in.opacity;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::GradientQuad assemble(
        const GradientQuadLayers &in) noexcept
    {
        shader_data::GradientQuad out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.shape = in.geometry.shape;
        out.color = in.style.color;
        out.stop_count = in.style.stop_count;
        out.mode = in.style.mode;
        out.p0 = in.style.p0;
        out.p1 = in.style.p1;
        detail::copy_array(out.stop_color, in.style.stop_color);
        detail::copy_array(out.stop_pos, in.style.stop_pos);
        out.opacity = in.style.opacity;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 8：FilterQuad ─────────────────────────────────────────────────
    struct FilterQuadLayers
    {
        using instance_type = shader_data::FilterQuad;
        static constexpr shader_data::Program program = shader_data::Program::Filter;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F}; // 当前 shader 不读取
            glm::vec2 shape{0.0F};   // 当前 shader 不读取
        };
        struct Style
        {
            glm::vec4 color{1.0F};
        };
        struct Texture
        {
            UvTransform uvTransform{};
            std::uint32_t textureIndex{0};
            std::uint32_t samplerIndex{0};
            std::uint32_t texture2{0};
            std::uint32_t sampler2{0};
        };
        struct Effect
        {
            std::uint32_t mode{0};
            float radius{1.0F};
            glm::vec4 params{0.0F};
            glm::vec4 params2{0.0F}; // 当前 shader 用 params2.xy 作 texel 步长
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Texture texture{};
        Effect effect{};
        Hit hit{};
    };

    [[nodiscard]] inline FilterQuadLayers split(
        const shader_data::FilterQuad &in) noexcept
    {
        FilterQuadLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.shape = in.shape;
        out.style.color = in.color;
        out.texture.uvTransform = in.uvTransform;
        out.texture.textureIndex = in.textureIndex;
        out.texture.samplerIndex = in.samplerIndex;
        out.texture.texture2 = in.texture2;
        out.texture.sampler2 = in.sampler2;
        out.effect.mode = in.mode;
        out.effect.radius = in.radius;
        out.effect.params = in.params;
        out.effect.params2 = in.params2;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::FilterQuad assemble(
        const FilterQuadLayers &in) noexcept
    {
        shader_data::FilterQuad out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.shape = in.geometry.shape;
        out.color = in.style.color;
        out.uvTransform = in.texture.uvTransform;
        out.textureIndex = in.texture.textureIndex;
        out.samplerIndex = in.texture.samplerIndex;
        out.texture2 = in.texture.texture2;
        out.sampler2 = in.texture.sampler2;
        out.mode = in.effect.mode;
        out.radius = in.effect.radius;
        out.params = in.effect.params;
        out.params2 = in.effect.params2;
        out.hover = in.hit.hover;
        return out;
    }

    // ── 机制 9：MeshQuad ───────────────────────────────────────────────────
    struct MeshQuadLayers
    {
        using instance_type = shader_data::MeshQuad;
        static constexpr shader_data::Program program = shader_data::Program::Mesh;

        struct Mvp
        {
            glm::mat4 model{1.0F};
        };
        struct Geometry
        {
            glm::vec2 px_size{1.0F}; // 当前 shader 不读取
            glm::vec2 shape{0.0F};   // 当前 shader 不读取
        };
        struct Style
        {
            glm::vec4 color{1.0F};
        };
        struct Texture
        {
            UvTransform uvTransform{};
            std::uint32_t textureIndex{0};
            std::uint32_t samplerIndex{0};
        };
        struct Effect
        {
            std::uint32_t flags{0}; // bit0 lit；shader 另用 bit1 自发光
            float specular{0.0F};
            glm::vec4 params{0.0F}; // 当前 shader 不读取
        };
        struct Hit
        {
            shader_data::hover_data hover{};
        };

        Mvp mvp{};
        Geometry geometry{};
        Style style{};
        Texture texture{};
        Effect effect{};
        Hit hit{};
    };

    [[nodiscard]] inline MeshQuadLayers split(const shader_data::MeshQuad &in) noexcept
    {
        MeshQuadLayers out{};
        out.mvp.model = in.model;
        out.geometry.px_size = in.px_size;
        out.geometry.shape = in.shape;
        out.style.color = in.color;
        out.texture.uvTransform = in.uvTransform;
        out.texture.textureIndex = in.textureIndex;
        out.texture.samplerIndex = in.samplerIndex;
        out.effect.flags = in.flags;
        out.effect.specular = in.specular;
        out.effect.params = in.params;
        out.hit.hover = in.hover;
        return out;
    }

    [[nodiscard]] inline shader_data::MeshQuad assemble(const MeshQuadLayers &in) noexcept
    {
        shader_data::MeshQuad out{};
        out.model = in.mvp.model;
        out.px_size = in.geometry.px_size;
        out.shape = in.geometry.shape;
        out.color = in.style.color;
        out.uvTransform = in.texture.uvTransform;
        out.textureIndex = in.texture.textureIndex;
        out.samplerIndex = in.texture.samplerIndex;
        out.flags = in.effect.flags;
        out.specular = in.effect.specular;
        out.params = in.effect.params;
        out.hover = in.hit.hover;
        return out;
    }

    // 每个 Instance 的层类型只属于自己；这里显式固定这个性质。
    static_assert(!std::is_same_v<ShapeLayers::Geometry, PathFillLayers::Geometry>);
    static_assert(!std::is_same_v<PathFillLayers::Geometry, PathStrokeLayers::Geometry>);
    static_assert(!std::is_same_v<TexQuadLayers::Texture, BlurQuadLayers::Texture>);

    namespace test
    {
        inline void fill_matrix(glm::mat4 &m, float base) noexcept
        {
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    m[c][r] = base + static_cast<float>(c * 4 + r);
        }

        inline void fill_uv(UvTransform &uv, float base) noexcept
        {
            uv.scale = {base, base + 1.0F};
            uv.offset = {base + 2.0F, base + 3.0F};
        }

        template <class T>
        [[nodiscard]] T make() noexcept
        {
            T in{};
            in.hover.x = 1;
            in.hover.y = 2;
            in.hover.z = 3;
            in.hover.w = 4;
            fill_matrix(in.model, 10.0F);

            if constexpr (std::is_same_v<T, shader_data::Shape>)
            {
                in.effects = shader_data::FX_FILL | shader_data::FX_BORDER |
                             shader_data::FX_SHADOW;
                for (std::size_t i = 0; i < 4; ++i)
                    in.colors[i] = {
                        11.0F + static_cast<float>(i), 12.0F + static_cast<float>(i),
                        13.0F + static_cast<float>(i), 14.0F + static_cast<float>(i)};
                in.border_color = {15.0F, 16.0F, 17.0F, 18.0F};
                in.px_size = {19.0F, 20.0F};
                in.radii_px = {21.0F, 22.0F, 23.0F, 24.0F};
                in.border_px = 25.0F;
                in.border_soft_px = 26.0F;
                in.gradient = {1.0F, 28.0F, 29.0F, 30.0F};
                in.shadow_offset_px = {31.0F, 32.0F};
                in.blur_px = 33.0F;
                in.spread = 34.0F;
                in.shadow_color = {35.0F, 36.0F, 37.0F, 38.0F};
                in.maskParams = {39.0F, 40.0F};
                in.maskFlags = 3;
                in.arc = {42.0F, 43.0F};
            }
            else if constexpr (std::is_same_v<T, shader_data::PathFill>)
            {
                in.color = {1.0F, 2.0F, 3.0F, 4.0F};
                in.color_b = {5.0F, 6.0F, 7.0F, 8.0F};
                in.px_size = {9.0F, 10.0F};
                in.point_count = 11;
                in.flags = 1;
                in.aa_width = 13.0F;
                for (std::size_t i = 0; i < shader_data::PATH_MAX_POINTS; ++i)
                    in.points[i] = {14.0F + static_cast<float>(i),
                                    15.0F + static_cast<float>(i)};
                in.curve_count = 2;
                for (std::size_t i = 0; i < 16; ++i)
                    in.curve[i] = {17.0F + static_cast<float>(i),
                                   18.0F + static_cast<float>(i)};
            }
            else if constexpr (std::is_same_v<T, shader_data::PathStroke>)
            {
                in.color = {1.0F, 2.0F, 3.0F, 4.0F};
                in.color_b = {5.0F, 6.0F, 7.0F, 8.0F};
                in.px_size = {9.0F, 10.0F};
                in.width = 11.0F;
                in.point_count = 12;
                in.cap = 0;
                in.aa_width = 13.0F;
                for (std::size_t i = 0; i < shader_data::PATH_MAX_POINTS; ++i)
                    in.points[i] = {14.0F + static_cast<float>(i),
                                    15.0F + static_cast<float>(i)};
                in.dash = {16.0F, 17.0F};
                in.curve_count = 3;
                for (std::size_t i = 0; i < 16; ++i)
                    in.curve[i] = {19.0F + static_cast<float>(i),
                                   20.0F + static_cast<float>(i)};
            }
            else if constexpr (std::is_same_v<T, shader_data::TexQuad>)
            {
                fill_uv(in.uvTransform, 50.0F);
                in.color = {1.0F, 2.0F, 3.0F, 4.0F};
                in.px_size = {5.0F, 6.0F};
                in.shape = {7.0F, 8.0F};
                in.textureIndex = 9;
                in.samplerIndex = 10;
                in.opacity = 0.5F;
                in.glyph_mode = 4;
                in.px_range = 12.0F;
                in.glyph_flags = 3;
                fill_uv(in.maskUv, 60.0F);
                in.maskTextureIndex = 14;
                in.maskSamplerIndex = 15;
                in.maskFlags = 1;
                in.lod = 17.0F;
                in.lodMode = 1;
                in.src_size = {19.0F, 20.0F};
                in.border = {21.0F, 22.0F, 23.0F, 24.0F};
            }
            else if constexpr (std::is_same_v<T, shader_data::BlurQuad>)
            {
                fill_uv(in.uvTransform, 70.0F);
                in.color = {1.0F, 2.0F, 3.0F, 4.0F};
                in.px_size = {5.0F, 6.0F};
                in.shape = {7.0F, 8.0F};
                in.textureIndex = 9;
                in.samplerIndex = 10;
                in.radius = 11.0F;
                in.taps = 4;
            }
            else if constexpr (std::is_same_v<T, shader_data::ColorMatrix>)
            {
                fill_uv(in.uvTransform, 80.0F);
                in.color = {1.0F, 2.0F, 3.0F, 4.0F};
                fill_matrix(in.matrix, 90.0F);
                in.offset = {5.0F, 6.0F, 7.0F, 8.0F};
                in.px_size = {9.0F, 10.0F};
                in.textureIndex = 11;
                in.samplerIndex = 12;
                in.shape = {13.0F, 14.0F};
                in.opacity = 0.5F;
            }
            else if constexpr (std::is_same_v<T, shader_data::NoiseQuad>)
            {
                in.color_a = {1.0F, 2.0F, 3.0F, 4.0F};
                in.color_b = {5.0F, 6.0F, 7.0F, 8.0F};
                in.px_size = {9.0F, 10.0F};
                in.shape = {11.0F, 12.0F};
                in.frequency = 13.0F;
                in.seed = 14.0F;
                in.octaves = 3;
                in.flags = 1;
            }
            else if constexpr (std::is_same_v<T, shader_data::GradientQuad>)
            {
                in.px_size = {1.0F, 2.0F};
                in.shape = {3.0F, 4.0F};
                in.color = {5.0F, 6.0F, 7.0F, 8.0F};
                in.stop_count = 5;
                in.mode = 2;
                in.p0 = {9.0F, 10.0F};
                in.p1 = {11.0F, 12.0F};
                for (std::size_t i = 0; i < shader_data::GRADIENT_MAX_STOPS; ++i)
                {
                    in.stop_color[i] = {
                        13.0F + static_cast<float>(i), 14.0F + static_cast<float>(i),
                        15.0F + static_cast<float>(i), 16.0F + static_cast<float>(i)};
                    in.stop_pos[i] = 17.0F + static_cast<float>(i);
                }
                in.opacity = 0.5F;
            }
            else if constexpr (std::is_same_v<T, shader_data::FilterQuad>)
            {
                fill_uv(in.uvTransform, 100.0F);
                in.color = {1.0F, 2.0F, 3.0F, 4.0F};
                in.px_size = {5.0F, 6.0F};
                in.shape = {7.0F, 8.0F};
                in.textureIndex = 9;
                in.samplerIndex = 10;
                in.texture2 = 11;
                in.sampler2 = 12;
                in.mode = 5;
                in.radius = 2.0F;
                in.params = {15.0F, 16.0F, 17.0F, 18.0F};
                in.params2 = {19.0F, 20.0F, 21.0F, 22.0F};
            }
            else if constexpr (std::is_same_v<T, shader_data::MeshQuad>)
            {
                fill_uv(in.uvTransform, 110.0F);
                in.color = {1.0F, 2.0F, 3.0F, 4.0F};
                in.px_size = {5.0F, 6.0F};
                in.shape = {7.0F, 8.0F};
                in.textureIndex = 9;
                in.samplerIndex = 10;
                in.flags = 3;
                in.specular = 12.0F;
                in.params = {13.0F, 14.0F, 15.0F, 16.0F};
            }
            return in;
        }

        template <class T>
        [[nodiscard]] bool roundtrip() noexcept
        {
            const T in = make<T>();
            const auto mapped = split(in);
            using Mapped = std::decay_t<decltype(mapped)>;
            static_assert(std::is_same_v<typename Mapped::instance_type, T>);
            static_assert(Mapped::program == shader_data::program_of<T>());
            const T out = assemble(mapped);
            return std::memcmp(&in, &out, sizeof(T)) == 0;
        }
    } // namespace test

    inline int selftest()
    {
        int fails = 0;
        const auto check = [&](std::string_view what, bool ok) {
            std::println("  {} {}", ok ? "PASS" : "FAIL", what);
            if (!ok)
                ++fails;
        };

        check("shader split: Shape roundtrip", test::roundtrip<shader_data::Shape>());
        check("shader split: PathFill roundtrip",
              test::roundtrip<shader_data::PathFill>());
        check("shader split: PathStroke roundtrip",
              test::roundtrip<shader_data::PathStroke>());
        check("shader split: TexQuad roundtrip", test::roundtrip<shader_data::TexQuad>());
        check("shader split: BlurQuad roundtrip",
              test::roundtrip<shader_data::BlurQuad>());
        check("shader split: ColorMatrix roundtrip",
              test::roundtrip<shader_data::ColorMatrix>());
        check("shader split: NoiseQuad roundtrip",
              test::roundtrip<shader_data::NoiseQuad>());
        check("shader split: GradientQuad roundtrip",
              test::roundtrip<shader_data::GradientQuad>());
        check("shader split: FilterQuad roundtrip",
              test::roundtrip<shader_data::FilterQuad>());
        check("shader split: MeshQuad roundtrip",
              test::roundtrip<shader_data::MeshQuad>());

        {
            const auto in = test::make<shader_data::Shape>();
            auto mapped = split(in);
            mapped.style.border_color = {9.0F, 8.0F, 7.0F, 6.0F};
            mapped.geometry.radii_px = {5.0F, 4.0F, 3.0F, 2.0F};
            mapped.effect.shadow_offset_px = {1.25F, 2.5F};
            mapped.effect.blur_px = 1.5F;
            const auto out = assemble(mapped);
            check("shader split: Shape style/geometry/effect injection",
                  out.border_color == glm::vec4{9.0F, 8.0F, 7.0F, 6.0F} &&
                      out.radii_px == glm::vec4{5.0F, 4.0F, 3.0F, 2.0F} &&
                      out.shadow_offset_px == glm::vec2{1.25F, 2.5F} &&
                      out.blur_px == 1.5F && out.model == in.model &&
                      out.hover == in.hover);
        }
        {
            const auto in = test::make<shader_data::PathFill>();
            auto mapped = split(in);
            mapped.style.flags = 1;
            mapped.style.color = {9.0F, 8.0F, 7.0F, 6.0F};
            mapped.effect.aa_width = 0.0F;
            const auto out = assemble(mapped);
            check("shader split: PathFill style/effect injection",
                  out.flags == 1 && out.color == glm::vec4{9.0F, 8.0F, 7.0F, 6.0F} &&
                      out.aa_width == 0.0F && out.model == in.model);
        }
        {
            const auto in = test::make<shader_data::TexQuad>();
            auto mapped = split(in);
            mapped.texture.lod = 4.5F;
            mapped.style.opacity = 0.25F;
            mapped.geometry.px_size = {77.0F, 88.0F};
            mapped.glyph.glyph_mode = 7;
            mapped.glyph.px_range = 1.75F;
            mapped.glyph.glyph_flags = 2;
            const auto out = assemble(mapped);
            check("shader split: TexQuad texture/glyph/style/geometry injection",
                  out.lod == 4.5F && out.opacity == 0.25F &&
                      out.px_size == glm::vec2{77.0F, 88.0F} && out.glyph_mode == 7 &&
                      out.px_range == 1.75F && out.glyph_flags == 2 &&
                      out.model == in.model && out.hover == in.hover);
        }
        std::println("[shader split] {} failed", fails);
        return fails;
    }
} // namespace shader_instance

struct record_info
{
    uint32_t current_frame{};
    uint32_t image_index{};
};

struct pick_mouse
{
    glm::ivec2 pos{0, 0};
    bool valid = false;
};

// ─────────────────────────────────────────────────────────────────────────
// 全局具名资源表：名字 -> 对象指针；同类型多个的，一个类型一张 map<名字, T*>。
//
//   * 存对象指针，不是句柄值：拿到的就是能调用成员的那个对象；
//   * 全局：函数内 static + namespace 里的 resources()，任何函数都能取
//     （和 uiPipelines()/uiTextures()/hoverPool() 同款），不再受 main 限制；
//   * 不拥有资源：不析构、不 free、不转移所有权；
//   * 地址在 init 后不变：recreateSwapChain 换的是对象里的值，不是对象地址。
//
//   分三层，和“init 后对象不变 / per-frame 槽位 / recreateSwapChain 必须重建”
//   对齐；第二层逐项标注依赖 swapchain 的哪个属性。
// ─────────────────────────────────────────────────────────────────────────
namespace table_ui
{
    struct table_host;
} // namespace table_ui

namespace named_resource
{
    template <class T>
    using resource_map = std::flat_map<static_string, T *>;

    // Vulkan 侧：资源（Buffer/Image/...）+ 对象（Device/Queue/Swapchain/...）。
    //   spec 的“资源”是窄义（Resource Creation / Resource Descriptors 两章：
    //   Buffer、Image、ImageView、BufferView、Sampler、DescriptorSet*）。
    //   Device/Queue/Swapchain/Pipeline/CommandBuffer/同步对象属于 Object Model，
    //   严格说不叫资源；但 recreateSwapChain 和 draw 都要用，放同一张表。
    struct resource_table
    {
        // ══ 一、init 后对象不变：recreateSwapChain 完全不动 ══
        // Vulkan 对象
        LogicalDevice *device{};
        surface_impl<Window> *surface{};
        Queue *queue{};
        CommandPool *commandPool{};
        CommandBuffers *commandBuffers{}; // per-frame：reset + record
        mcs::vulkan::PipelineLayout *pipelineLayout{};
        // 资源描述符
        DescriptorSetLayout *descriptorSetLayout{};
        DescriptorPool *descriptorPool{};
        DescriptorSets *descriptorSets{}; // per-frame：只 update
        // 资源（Buffer）
        std::array<mcs::vulkan::memory::auto_map_buffer, MAX_FRAMES_IN_FLIGHT>
            *uniformBuffers{}; // per-frame：CPU 写
        std::array<mcs::vulkan::memory::auto_map_buffer, MAX_FRAMES_IN_FLIGHT>
            *pickingFrames{}; // per-frame：GPU copy 进、CPU 读
        std::array<shader_data::ShaderBuffers, MAX_FRAMES_IN_FLIGHT> *shaderBuffers{};

        // ══ 二、recreateSwapChain 必须处理（括注 = 依赖的 swapchain 属性）══
        mcs::vulkan::Swapchain *swapchain{};              // extent + format + imageCount
        mcs::vulkan::memory::resource *depthResource{};   // extent
        mcs::vulkan::memory::resource *msaaResource{};    // extent + format
        mcs::vulkan::memory::resource *pickResource{};    // 不依赖（WIDTH*HEIGHT 常量）
        mcs::vulkan::memory::resource *resolveResource{}; // 同上
        resource_map<mcs::vulkan::Pipeline> pipelines;    // format
        frame_context<MAX_FRAMES_IN_FLIGHT> *frameContext{}; // imageCount
    };

    // 宿主侧：不是资源，也不在 Vulkan 里创建 —— 每帧状态、窗口、建造配置。
    struct frame_state
    {
        Window *window{};
        record_info *frameInfo{};
        pick_mouse *pickMouse{};
        mcs::vulkan::memory::create_resources *depthResourcesBuild{};
        mcs::vulkan::memory::create_resources *msaaResourcesBuild{};
        mcs::vulkan::memory::create_resources *pickResourcesBuild{};
        mcs::vulkan::memory::create_resources *resolveResourcesBuild{};
    };

    // 全局唯一实例
    constexpr resource_table &resources() noexcept
    {
        static resource_table value{};
        return value;
    }
    constexpr frame_state &frameState() noexcept
    {
        static frame_state value{};
        return value;
    }

    // 名字 -> 对象指针（找不到返回 nullptr）
    template <class T>
    [[nodiscard]] constexpr T *find(resource_map<T> &map, std::string_view name)
    {
        for (auto &&[key, value] : map)
            if (key.view() == name)
                return value;
        return nullptr;
    }
}; // namespace named_resource

using PushData = shader_data::PushData;
namespace command
{
    using PushData = shader_data::PushData;

    struct command_context_data
    {
        // 录制过程需要的API,关联的全部类型+数据
    };

    // 比较两个 VkViewport 是否相等
    constexpr bool viewportEqual(const VkViewport &a, const VkViewport &b) noexcept
    {
        return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height &&
               a.minDepth == b.minDepth && a.maxDepth == b.maxDepth;
    }

    // 比较两个 VkRect2D 是否相等
    constexpr bool rect2DEqual(const VkRect2D &a, const VkRect2D &b) noexcept
    {
        return a.offset.x == b.offset.x && a.offset.y == b.offset.y &&
               a.extent.width == b.extent.width && a.extent.height == b.extent.height;
    }

    // PushData 里只有 cameraIndex 是 per-draw；
    // renderVersion 是帧级 picking 版本（和 hover 回读有关），不参与合批。
    // vertexAddress / instanceAddress / commandConstantsAddress 由 recorder
    // 在 solve 时按当前 frame 的 buffer 自动算。
    // 创建期与录制期共用的常量：从句柄创建到 draw 只写一份。
    struct recorder_config
    {
        static constexpr VkIndexType index_type = VK_INDEX_TYPE_UINT32;
        static constexpr std::uint32_t index_count = 6;
        static constexpr VkShaderStageFlags push_stages =
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    };

    constexpr bool blend_equation_equal(const VkColorBlendEquationEXT &a,
                                        const VkColorBlendEquationEXT &b) noexcept
    {
        return a.srcColorBlendFactor == b.srcColorBlendFactor &&
               a.dstColorBlendFactor == b.dstColorBlendFactor &&
               a.colorBlendOp == b.colorBlendOp &&
               a.srcAlphaBlendFactor == b.srcAlphaBlendFactor &&
               a.dstAlphaBlendFactor == b.dstAlphaBlendFactor &&
               a.alphaBlendOp == b.alphaBlendOp;
    }
    constexpr bool stencil_op_equal(const VkStencilOpState &a,
                                    const VkStencilOpState &b) noexcept
    {
        return a.failOp == b.failOp && a.passOp == b.passOp &&
               a.depthFailOp == b.depthFailOp && a.compareOp == b.compareOp &&
               a.compareMask == b.compareMask && a.writeMask == b.writeMask;
    }

    struct draw_state
    {
        VkPipeline pipeline{};
        VkPipelineLayout pipelineLayout{};
        VkDescriptorSet descriptorSet{};

        VkViewport viewport{};
        VkRect2D scissor{};
        std::uint32_t cameraIndex{};
        std::optional<std::uint32_t> stencilRef;

        // ── ext_dynamic_state2/3：blend / A2C / stencil（sticky）───────────
        bool dynamic_ui = false; // 该 pipeline 是否声明了这些动态状态
        std::array<VkBool32, 2> color_blend_enable{VK_TRUE, VK_FALSE};
        std::array<VkColorBlendEquationEXT, 2> color_blend_equation{
            VkColorBlendEquationEXT{VK_BLEND_FACTOR_ONE,
                                    VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_OP_ADD,
                                    VK_BLEND_FACTOR_ONE,
                                    VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_OP_ADD},
            VkColorBlendEquationEXT{VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ZERO,
                                    VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ZERO,
                                    VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD}};
        std::array<VkColorComponentFlags, 2> color_write_mask{
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT,
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT};
        VkBool32 alpha_to_coverage = VK_FALSE;
        VkBool32 stencil_test_enable = VK_FALSE;
        VkStencilOpState stencil_op{};

        constexpr bool dynamic_equal(const draw_state &o) const noexcept
        {
            return color_blend_enable == o.color_blend_enable &&
                   blend_equation_equal(color_blend_equation[0],
                                        o.color_blend_equation[0]) &&
                   blend_equation_equal(color_blend_equation[1],
                                        o.color_blend_equation[1]) &&
                   color_write_mask == o.color_write_mask &&
                   alpha_to_coverage == o.alpha_to_coverage &&
                   stencil_test_enable == o.stencil_test_enable &&
                   stencil_op_equal(stencil_op, o.stencil_op);
        }
        constexpr bool valid() const noexcept
        {
            return pipeline != nullptr && descriptorSet != nullptr &&
                   pipelineLayout != nullptr && (viewport.width > 0);
        }
        constexpr bool operator==(const draw_state &o) const noexcept
        {
            return pipeline == o.pipeline && pipelineLayout == o.pipelineLayout &&
                   descriptorSet == o.descriptorSet &&
                   viewportEqual(viewport, o.viewport) &&
                   rect2DEqual(scissor, o.scissor) && cameraIndex == o.cameraIndex &&
                   stencilRef == o.stencilRef && dynamic_ui == o.dynamic_ui &&
                   (!dynamic_ui || dynamic_equal(o));
        }
    };

    enum class stream_state : std::uint8_t
    {
        close,
        open,
        pending
    };

    enum class scope_state : std::uint8_t
    {
        PipelineBarrier2,
        BeginRendering, //NOTE: BeginRendering 之前不保证都能写一个PipelineBarrier2.参考 [19]
        EndRendering,
    };

    // 在 beginRendering 之前或 endRendering 之后记录.避免块内同步。块内需要额外扩展
    struct transition_image
    {
        using image_info = my_render::image_info;
        std::vector<VkImageMemoryBarrier2> data;
        constexpr auto apply(const CommandBufferView &commandBuffer) const noexcept
        {
            if (data.size() > 0)
                my_render::transition_image_layout(commandBuffer, data);
        }
    };

    /*
    typedef struct VkRenderingInfo {
        VkStructureType                     sType;
        const void*                         pNext;
        VkRenderingFlags                    flags;
        VkRect2D                            renderArea;
        uint32_t                            layerCount;
        uint32_t                            viewMask;
        uint32_t                            colorAttachmentCount;
        const VkRenderingAttachmentInfo*    pColorAttachments;
        const VkRenderingAttachmentInfo*    pDepthAttachment;
        const VkRenderingAttachmentInfo*    pStencilAttachment;
    } VkRenderingInfo;
    */
    struct rendering_info
    {
        struct rendering_info_submit
        {
            std::vector<VkRenderingAttachmentInfo> colorAttachments;
            std::optional<VkRenderingAttachmentInfo> depthAttachment;
            std::optional<VkRenderingAttachmentInfo> stencilAttachment;

            constexpr void apply(const rendering_info &info)
            {
                colorAttachments.resize(info.colorAttachments.size());
                for (size_t i = 0; i < info.colorAttachments.size(); ++i)
                    colorAttachments[i] = info.colorAttachments[i];

                depthAttachment = info.depthAttachment
                                      ? *info.depthAttachment
                                      : std::optional<VkRenderingAttachmentInfo>{};
                stencilAttachment = info.stencilAttachment
                                        ? *info.stencilAttachment
                                        : std::optional<VkRenderingAttachmentInfo>{};
            }

            [[nodiscard]] constexpr VkRenderingInfo operator()(
                const rendering_info &info) const noexcept
            {
                return {.sType = sType<VkRenderingInfo>(),
                        .pNext = *info.pNext,
                        .flags = info.flags,
                        .renderArea = info.renderArea,
                        .layerCount = info.layerCount,
                        .viewMask = info.viewMask,
                        .colorAttachmentCount =
                            static_cast<uint32_t>(colorAttachments.size()),
                        .pColorAttachments = colorAttachments.data(),
                        .pDepthAttachment =
                            depthAttachment ? &(*depthAttachment) : nullptr,
                        .pStencilAttachment =
                            stencilAttachment ? &(*stencilAttachment) : nullptr};
            }
        };

        /*
        typedef struct VkRenderingAttachmentInfo {
            VkStructureType          sType;
            const void*              pNext;
            VkImageView              imageView;
            VkImageLayout            imageLayout;
            VkResolveModeFlagBits    resolveMode;
            VkImageView              resolveImageView;
            VkImageLayout            resolveImageLayout;
            VkAttachmentLoadOp       loadOp;
            VkAttachmentStoreOp      storeOp;
            VkClearValue             clearValue;
        } VkRenderingAttachmentInfo;
        */
        struct rendering_attachment // NOLINTBEGIN
        {
            [[nodiscard]] operator VkRenderingAttachmentInfo() const noexcept
            {
                return {.sType = sType<VkRenderingAttachmentInfo>(),
                        .pNext = *pNext,
                        .imageView = imageView,
                        .imageLayout = imageLayout,
                        .resolveMode = resolveMode,
                        .resolveImageView = resolveImageView,
                        .resolveImageLayout = resolveImageLayout,
                        .loadOp = loadOp,
                        .storeOp = storeOp,
                        .clearValue = clearValue};
            }
            pNext pNext{};
            VkImageView imageView{};
            VkImageLayout imageLayout{};
            VkResolveModeFlagBits resolveMode{};
            VkImageView resolveImageView{};
            VkImageLayout resolveImageLayout{};
            VkAttachmentLoadOp loadOp{};
            VkAttachmentStoreOp storeOp{};
            VkClearValue clearValue{};
        }; // NOLINTEND
        // NOLINTBEGIN
        pNext pNext{};
        Flags<VkRenderingFlagBits> flags{};
        VkRect2D renderArea{};
        uint32_t layerCount{};
        uint32_t viewMask{};
        std::vector<rendering_attachment> colorAttachments;
        std::optional<rendering_attachment> depthAttachment;
        std::optional<rendering_attachment> stencilAttachment;
    }; // NOLINTEND

    class ByteBuffer
    {
      public:
        ByteBuffer() = default;
        explicit ByteBuffer(std::size_t cap)
            : data_(cap ? std::make_unique_for_overwrite<uint8_t[]>(cap) : nullptr),
              capacity_(cap)
        {
        }

        // 写入任意 trivially copyable 的 T
        template <class T>
        constexpr void write(const T &v)
        {
            static_assert(std::is_trivially_copyable_v<T>,
                          "ByteBuffer 只接受 trivially copyable 的类型");
            write_bytes(&v, sizeof(T));
        }

        // 写入 T 的数组
        template <class T>
        constexpr void write_array(const T *p, std::size_t n)
        {
            static_assert(std::is_trivially_copyable_v<T>);
            write_bytes(p, n * sizeof(T));
        }

        // 原始字节写入（内部统一走这里）
        constexpr void write_bytes(const void *src, std::size_t n)
        {
            reserve(size_ + n);
            std::memcpy(data_.get() + size_, src, n);
            size_ += n;
        }

        // 按偏移读出 T
        template <class T>
        constexpr T read(std::size_t off) const
        {
            static_assert(std::is_trivially_copyable_v<T>);
            if (off + sizeof(T) > size_)
                throw std::out_of_range("ByteBuffer::read out of range");
            T v;
            std::memcpy(&v, data_.get() + off, sizeof(T));
            return v;
        }

        constexpr uint8_t *data() noexcept
        {
            return data_.get();
        }
        constexpr const uint8_t *data() const noexcept
        {
            return data_.get();
        }
        constexpr std::size_t size() const noexcept
        {
            return size_;
        }
        constexpr std::size_t capacity() const noexcept
        {
            return capacity_;
        }
        constexpr void clear() noexcept
        {
            size_ = 0;
        }

      private:
        // 自动扩容：容量不足时按 2 倍增长，只搬运 size_ 个有效字节
        void reserve(std::size_t need)
        {
            if (need <= capacity_)
                return;

            const std::size_t max = std::numeric_limits<std::size_t>::max();
            std::size_t newcap = capacity_ ? capacity_ : 64;
            while (newcap < need)
            {
                if (newcap > max / 2)
                {
                    newcap = need;
                    break;
                } // 防溢出
                newcap *= 2;
            }

            // 注意：make_unique_for_overwrite 不初始化内存
            auto nd = std::make_unique_for_overwrite<uint8_t[]>(newcap);
            if (size_)
                std::memcpy(nd.get(), data_.get(), size_);
            data_ = std::move(nd);
            capacity_ = newcap;
        }

        std::unique_ptr<uint8_t[]> data_;
        std::size_t size_ = 0;
        std::size_t capacity_ = 0;
    };

    // 一个 scope 在 GPU 上的落地地址。只能由 record_builder::resolveStorage 产出；
    // command_recorder::record 必须拿到它才能录 vkCmd* —— 用类型把“先定地址、后录命令”
    // 固化成调用约束，避免先录命令、后扩容导致的地址失效。
    struct scope_binding
    {
        VkDeviceAddress vertex{};
        VkDeviceAddress heap{};
        VkDeviceAddress constants{};
        VkBuffer index_buffer{};
        VkBuffer indirect_buffer{};
        VkDeviceSize indirect_offset{};

        // 仅用于断言 / 回溯
        std::uint32_t heap_base{};
        std::uint32_t heap_bytes{};
        std::uint32_t constants_base{};
        std::uint32_t constants_bytes{};
        std::uint32_t indirect_base{};
        std::uint32_t indirect_bytes{};
    };

    struct command_recorder
    {
        named_resource::resource_table *resources{};
        std::vector<shader_data::CommandConstant> constants;
        std::vector<VkDrawIndexedIndirectCommand> commands;
        // 与 commands 一一对应的几何范围（CPU 侧，不上传）
        std::vector<mesh_data> command_meshes;
        mesh_data current_mesh{kQuadMesh};

        // 共享堆：由 record_builder 提供；本段只占 [heap_begin, heap_end)。
        ByteBuffer *heap = nullptr;
        std::uint32_t heap_begin = 0;
        std::uint32_t heap_end = 0;

        constexpr void attach(ByteBuffer &shared) noexcept
        {
            heap = &shared;
            heap_begin = static_cast<std::uint32_t>(shared.size());
            heap_end = heap_begin;
        }

        struct draw_data_range
        {
            struct span_info
            {
                std::uint32_t offset;
                std::uint32_t size;
            };
            span_info data_span;
            constexpr std::uint32_t draw_count() const noexcept
            {
                return data_span.size;
            }
            constexpr bool empty() const noexcept
            {
                return data_span.size == 0;
            }
            constexpr bool valid() const noexcept
            {
                return not empty();
            }
            template <class T>
            constexpr static auto to_span(std::span<T> v, span_info si) noexcept
            {
                return v.subspan(si.offset, si.size);
            }
            constexpr auto to_span(std::vector<shader_data::CommandConstant> &v) noexcept
            {
                return to_span(std::span{v}, data_span);
            }
            constexpr auto to_span(std::vector<VkDrawIndexedIndirectCommand> &v) noexcept
            {
                return to_span(std::span{v}, data_span);
            }
        };
        struct draw_item
        {
            draw_data_range data_ranges;
            draw_state draw_state;
        };

        std::vector<draw_item> draws;
        draw_data_range pendingData;
        draw_state draw_state;

        constexpr bool canSubmit() const noexcept
        {
            return draw_state.valid() && pendingData.valid();
        }
        void submitPending()
        {
            assert(canSubmit());
            draws.emplace_back(pendingData, draw_state);
            pendingData = {};
        }
        void trySubmit()
        {
            if (canSubmit()) //  submit by change state
                submitPending();
        }
        constexpr void setViewport(VkViewport viewport) noexcept
        {
            if (viewportEqual(draw_state.viewport, viewport)) //  skip
                return;
            trySubmit();
            draw_state.viewport = viewport; //new state
        }
        constexpr void setScissor(VkRect2D scissor) noexcept
        {
            if (rect2DEqual(draw_state.scissor, scissor))
                return;
            trySubmit();
            draw_state.scissor = scissor;
        }
        constexpr void setCameraIndex(std::uint32_t cameraIndex) noexcept
        {
            if (draw_state.cameraIndex == cameraIndex)
                return;
            trySubmit();
            draw_state.cameraIndex = cameraIndex;
        }
        constexpr void setStencilRef(std::optional<std::uint32_t> stencilRef) noexcept
        {
            if (draw_state.stencilRef == stencilRef)
                return;
            trySubmit();
            draw_state.stencilRef = stencilRef;
        }
        // ── ext_dynamic_state2/3：不新建管线，直接改状态 ──────────────────
        constexpr void setDynamicUI(bool enabled) noexcept
        {
            if (draw_state.dynamic_ui == enabled)
                return;
            trySubmit();
            draw_state.dynamic_ui = enabled;
        }
        constexpr void setBlendState(std::array<VkBool32, 2> enable,
                                     std::array<VkColorBlendEquationEXT, 2> equation,
                                     std::array<VkColorComponentFlags, 2> mask) noexcept
        {
            if (draw_state.color_blend_enable == enable &&
                draw_state.color_write_mask == mask &&
                blend_equation_equal(draw_state.color_blend_equation[0], equation[0]) &&
                blend_equation_equal(draw_state.color_blend_equation[1], equation[1]))
                return;
            trySubmit();
            draw_state.color_blend_enable = enable;
            draw_state.color_blend_equation = equation;
            draw_state.color_write_mask = mask;
        }
        constexpr void setAlphaToCoverage(VkBool32 enabled) noexcept
        {
            if (draw_state.alpha_to_coverage == enabled)
                return;
            trySubmit();
            draw_state.alpha_to_coverage = enabled;
        }
        constexpr void setStencilTest(VkBool32 enabled) noexcept
        {
            if (draw_state.stencil_test_enable == enabled)
                return;
            trySubmit();
            draw_state.stencil_test_enable = enabled;
        }
        constexpr void setStencilOp(VkStencilOpState op) noexcept
        {
            if (stencil_op_equal(draw_state.stencil_op, op))
                return;
            trySubmit();
            draw_state.stencil_op = op;
        }
        constexpr void setPipeline(VkPipeline pipeline) noexcept
        {
            if (draw_state.pipeline == pipeline)
                return;
            trySubmit();
            draw_state.pipeline = pipeline;
        }
        constexpr void setDescriptorSet(VkDescriptorSet descriptorSet) noexcept
        {
            if (draw_state.descriptorSet == descriptorSet)
                return;
            trySubmit();
            draw_state.descriptorSet = descriptorSet;
        }
        constexpr void setPipelineLayout(VkPipelineLayout pipelineLayout) noexcept
        {
            if (draw_state.pipelineLayout == pipelineLayout)
                return;
            trySubmit();
            draw_state.pipelineLayout = pipelineLayout;
        }

        // ── [beginRendering, endRendering] 段先录后放 ──────────────────────
        // 直接持有完整 rendering_info（pNext 链、任意颜色附件数都在里面），
        // 回放时由 rendering_info_submit 拼 VkRenderingInfo。
        std::optional<rendering_info> begin_info;

        void begin_rendering(rendering_info info)
        {
            begin_info = std::move(info);
            heap_end = static_cast<std::uint32_t>(heap->size());
        }

        // 段闭合：钉住本段的 heap 切片；endRendering 由 scope 的 closed 决定。
        void close()
        {
            if (heap)
                heap_end = static_cast<std::uint32_t>(heap->size());
        }

        void emit_begin_rendering(const CommandBufferView &commandBuffer) const
        {
            if (!begin_info)
                return;
            rendering_info::rendering_info_submit submit;
            submit.apply(*begin_info);
            commandBuffer.beginRendering(submit(*begin_info));
        }

        // renderVersion 只是 picking 回读的过滤标签，不属于 draw 录制状态；
        // 在发射时统一盖章，不参与 draw_state / 合批。
        // ── 阶段 2：只录 vkCmd*，地址全部来自 scope_binding ────────────────
        //   binding 由 record_builder::resolveStorage 产出；数据在阶段 1
        //   已全部写进 GPU buffer，这里不再扩容、不再写 heap。
        void record(const CommandBufferView &commandBuffer, const scope_binding &binding,
                    std::uint32_t renderVersion, bool closed)
        {
            trySubmit();

            const auto size = draws.size();
            if (size == 0)
            {
                emit_begin_rendering(commandBuffer);
                if (closed)
                    commandBuffer.endRendering();
                return;
            }

            assert(binding.vertex != 0);
            assert(binding.heap != 0);
            assert(binding.constants != 0);
            assert(binding.index_buffer != VK_NULL_HANDLE);
            assert(binding.indirect_buffer != VK_NULL_HANDLE);

            emit_begin_rendering(commandBuffer);

            // 数据已由 record_builder::resolveStorage 在阶段 1 写好；
            // 这里只录命令。绝不再重建 buffer —— 重建会让先录的地址失效。

            // 关键：gl_DrawIDARB 在每次 drawIndexedIndirect 内从 0 开始。
            // 每个 draw_item 的 push 必须指向它自己的 CommandConstant 区间，
            // 同时把绝对地址重新解析到当前 frame 的 buffer 槽。
            const auto resolvePush = [&](const draw_item &item) {
                PushData push{};
                push.vertexAddress = binding.vertex;
                push.instanceAddress = binding.heap;
                push.commandConstantsAddress =
                    binding.constants + item.data_ranges.data_span.offset *
                                            sizeof(shader_data::CommandConstant);
                push.cameraIndex = item.draw_state.cameraIndex;
                push.renderVersion = renderVersion;
                return push;
            };

            // ext_dynamic_state2/3：blend / A2C / stencil 一律走动态状态
            const auto emit_dynamic = [&](const command::draw_state &s) {
                const auto &vk = commandBuffer.functions();
                vk.vkCmdSetColorBlendEnableEXT(*commandBuffer, 0, 2,
                                               s.color_blend_enable.data());
                vk.vkCmdSetColorBlendEquationEXT(*commandBuffer, 0, 2,
                                                 s.color_blend_equation.data());
                vk.vkCmdSetColorWriteMaskEXT(*commandBuffer, 0, 2,
                                             s.color_write_mask.data());
                vk.vkCmdSetAlphaToCoverageEnableEXT(*commandBuffer, s.alpha_to_coverage);
                commandBuffer.setStencilTestEnable(s.stencil_test_enable);
                commandBuffer.setStencilOp(VK_STENCIL_FACE_FRONT_AND_BACK,
                                           s.stencil_op.failOp, s.stencil_op.passOp,
                                           s.stencil_op.depthFailOp,
                                           s.stencil_op.compareOp);
                commandBuffer.setStencilCompareMask(VK_STENCIL_FACE_FRONT_AND_BACK,
                                                    s.stencil_op.compareMask);
                commandBuffer.setStencilWriteMask(VK_STENCIL_FACE_FRONT_AND_BACK,
                                                  s.stencil_op.writeMask);
            };

            auto &first = draws[0];
            auto pre = first.draw_state;
            auto prePush = resolvePush(first);

            commandBuffer.bindPipeline(VK_PIPELINE_BIND_POINT_GRAPHICS, pre.pipeline);
            commandBuffer.bindDescriptorSets(VK_PIPELINE_BIND_POINT_GRAPHICS,
                                             pre.pipelineLayout, 0, 1, &pre.descriptorSet,
                                             0, nullptr);
            commandBuffer.setViewport(0, std::span<const VkViewport>{&pre.viewport, 1});
            commandBuffer.setScissor(0, std::span<const VkRect2D>{&pre.scissor, 1});
            commandBuffer.bindIndexBuffer(binding.index_buffer, 0,
                                          recorder_config::index_type);
            if (pre.stencilRef)
                commandBuffer.setStencilReference(VK_STENCIL_FACE_FRONT_AND_BACK,
                                                  *pre.stencilRef);
            commandBuffer.pushConstants(pre.pipelineLayout, recorder_config::push_stages,
                                        0, sizeof(PushData), &prePush);
            if (pre.dynamic_ui)
                emit_dynamic(pre);

            auto offset =
                binding.indirect_offset +
                first.data_ranges.data_span.offset * sizeof(VkDrawIndexedIndirectCommand);
            auto count = first.data_ranges.draw_count();
            commandBuffer.drawIndexedIndirect(binding.indirect_buffer, offset, count,
                                              sizeof(VkDrawIndexedIndirectCommand));

            for (std::size_t i = 1; i < size; ++i)
            {
                auto &item = draws[i];
                auto &cur = item.draw_state;
                auto curPush = resolvePush(item);

                if (cur.pipeline != pre.pipeline)
                    commandBuffer.bindPipeline(VK_PIPELINE_BIND_POINT_GRAPHICS,
                                               cur.pipeline);

                if (cur.pipelineLayout != pre.pipelineLayout ||
                    cur.descriptorSet != pre.descriptorSet)
                    commandBuffer.bindDescriptorSets(VK_PIPELINE_BIND_POINT_GRAPHICS,
                                                     cur.pipelineLayout, 0, 1,
                                                     &cur.descriptorSet, 0, nullptr);
                if (not viewportEqual(cur.viewport, pre.viewport))
                    commandBuffer.setViewport(
                        0, std::span<const VkViewport>{&cur.viewport, 1});

                if (not rect2DEqual(cur.scissor, pre.scissor))
                    commandBuffer.setScissor(0,
                                             std::span<const VkRect2D>{&cur.scissor, 1});

                if (cur.stencilRef != pre.stencilRef && cur.stencilRef)
                    commandBuffer.setStencilReference(VK_STENCIL_FACE_FRONT_AND_BACK,
                                                      *cur.stencilRef);

                if (cur.pipelineLayout != pre.pipelineLayout || curPush != prePush)
                    commandBuffer.pushConstants(cur.pipelineLayout,
                                                recorder_config::push_stages, 0,
                                                sizeof(PushData), &curPush);

                if (cur.dynamic_ui &&
                    (cur.pipeline != pre.pipeline || !cur.dynamic_equal(pre)))
                    emit_dynamic(cur);

                offset =
                    binding.indirect_offset + item.data_ranges.data_span.offset *
                                                  sizeof(VkDrawIndexedIndirectCommand);
                count = item.data_ranges.draw_count();
                commandBuffer.drawIndexedIndirect(binding.indirect_buffer, offset, count,
                                                  sizeof(VkDrawIndexedIndirectCommand));
                pre = cur;
                prePush = curPush;
            }

            if (closed)
                commandBuffer.endRendering();
        }

        // NOTE: [13] 确定了,state 不变 随便合批. 不同的 T 增加命令缓冲区即可. 不需要新增 drawIndexedIndirect
        template <class T>
        constexpr void addInsteance(T data)
        {
            assert(draw_state.valid());
            constexpr auto program_value = shader_data::program_value<T>();
            const auto initcmd = VkDrawIndexedIndirectCommand{
                .indexCount = current_mesh.indexCount,
                .instanceCount = 1,
                .firstIndex = current_mesh.indexOffset,
                .vertexOffset = static_cast<std::int32_t>(current_mesh.vertexOffset),
                .firstInstance = 0};
            const auto address_offset =
                static_cast<std::uint32_t>(heap->size() - heap_begin);
            heap->write(data);
            // CommandConstant.address_offset 相对 pc.dataAddress（本帧的实例堆起点）。
            const auto init_cc = shader_data::CommandConstant{
                .program = program_value, .address_offset = address_offset};
            if (pendingData.empty())
            {
                // new realy memory
                constants.emplace_back(init_cc);
                commands.emplace_back(initcmd);
                command_meshes.emplace_back(current_mesh);
                pendingData =
                    draw_data_range{.data_span = {.offset = static_cast<std::uint32_t>(
                                                      constants.size() - 1),
                                                  .size = 1}};
                return;
            }

            assert(pendingData.valid());
            if (auto &back_constant = pendingData.to_span(constants).back();
                program_value == back_constant.program &&
                command_meshes.back() == current_mesh)
            {
                // NOTE: 同一类型 + 同一 mesh,在多实例绘制支持下,不需要增加命令
                auto &back_command = pendingData.to_span(commands).back();
                back_command.instanceCount++; // 注意 gl_InstanceIndex = [0,instanceCount)
            }
            else
            {
                // NOTE: 需要增加命令.多实例只需要增加命令数据,无法合批. 才需要新 draw. state又不变
                constants.emplace_back(init_cc);
                commands.emplace_back(initcmd);
                command_meshes.emplace_back(current_mesh);
                pendingData.data_span.size++; //drawIndexedIndirect 命令参数的 count ++
            }
        }
        constexpr void setMesh(mesh_data mesh) noexcept
        {
            current_mesh = mesh;
        }
        void clear() noexcept
        {
            draws.clear();
            constants.clear();
            commands.clear();
            command_meshes.clear();
            current_mesh = kQuadMesh;
            if (heap)
            {
                heap_begin = static_cast<std::uint32_t>(heap->size());
                heap_end = heap_begin;
            }
            pendingData = {};
            draw_state = {};
        }

        // ── 阶段 1：把本段的 heap / constants / indirect 写进 GPU buffer ──
        //   b 的 base 由 record_builder 统一分配，保证各 scope 的区间不重叠。
        void writeStorage(shader_data::ShaderBuffers &sb, const scope_binding &b) const
        {
            if (b.heap_bytes != 0)
                sb.globalHeapBuffer.write(b.heap_base, heap->data() + heap_begin,
                                          b.heap_bytes);
            if (b.constants_bytes != 0)
                sb.commandConstantsBuffer.write(b.constants_base, constants.data(),
                                                b.constants_bytes);
            if (b.indirect_bytes != 0)
                sb.indirectDrawBuffer.write(b.indirect_base, commands.data(),
                                            b.indirect_bytes);
        }
    };

    // 单线程录制：一个 recorder 顺序录每帧；GPU 侧按 frame 槽隔离。
    inline command_recorder &globalRecorder() noexcept
    {
        static command_recorder value{};
        return value;
    }

    // ── 外部段：与 command_recorder 同级的“记录 → 回放”对象 ──────────────
    enum class outer_opcode : std::uint16_t
    {
        transition,
        copy_image_to_buffer,
        blit_image,
        Count
    };

    using parse_fn = void (*)(std::span<const std::byte> data,
                              const CommandBufferView &commandBuffer);

    struct outer_op
    {
        outer_opcode type; // 数据 → 类型（回溯）
        parse_fn parse;    // 数据 → Vulkan 调用（回放）
    };

    // API → 解析函数：由 tag 自动决定，调用方不手填。
    struct transition_cmd_tag
    {
    };
    struct copy_image_cmd_tag
    {
    };
    struct blit_cmd_tag
    {
    };

    template <class Tag>
    struct outer_codec;

    template <>
    struct outer_codec<transition_cmd_tag>
    {
        static constexpr outer_opcode type = outer_opcode::transition;
        static constexpr parse_fn parse = my_render::parse_transition;
    };

    template <>
    struct outer_codec<copy_image_cmd_tag>
    {
        static constexpr outer_opcode type = outer_opcode::copy_image_to_buffer;
        static constexpr parse_fn parse = my_render::parse_copy_image_to_buffer;
    };

    template <>
    struct outer_codec<blit_cmd_tag>
    {
        static constexpr outer_opcode type = outer_opcode::blit_image;
        static constexpr parse_fn parse = my_render::parse_blit_image;
    };

    template <class Tag>
    inline constexpr outer_op op_v{outer_codec<Tag>::type, outer_codec<Tag>::parse};

    struct command_recorder_outer
    {
        struct item
        {
            outer_op op;
            std::uint32_t offset;
            std::uint32_t size;
        };

        ByteBuffer *bytes = nullptr; // record_builder 的共享堆
        std::vector<item> items;

        void attach(ByteBuffer &shared) noexcept
        {
            bytes = &shared;
        }

        // 和 addInsteance 一样直接：录一个 barrier 段
        template <class... T>
            requires(std::same_as<T, my_render::image_info> && ...)
        void add_transition(T... infos)
        {
            const std::array barriers{my_render::to_barrier(infos)...};
            push_barrier2(0, {}, {}, barriers);
        }

        // 完整 vkCmdPipelineBarrier2：flags + memory/buffer/image 三类 barrier
        void add_pipeline_barrier2(const VkDependencyInfo &info)
        {
            assert(info.pNext == nullptr);
            push_barrier2(info.dependencyFlags,
                          {info.pMemoryBarriers, info.memoryBarrierCount},
                          {info.pBufferMemoryBarriers, info.bufferMemoryBarrierCount},
                          {info.pImageMemoryBarriers, info.imageMemoryBarrierCount});
        }

        void add_copy_image_to_buffer(VkImage src, VkImageLayout layout, VkBuffer dst,
                                      std::span<const VkBufferImageCopy> regions)
        {
            push<copy_image_cmd_tag>(
                my_render::copy_image_to_buffer_info{src, layout, dst}, regions);
        }

        // pass 外：layer/主图之间的 blit（拷贝 + 缩放 + 格式转换）
        void add_blit_image(VkImage src, VkImageLayout src_layout, VkImage dst,
                            VkImageLayout dst_layout,
                            std::span<const VkImageBlit> regions, VkFilter filter)
        {
            push<blit_cmd_tag>(
                my_render::blit_image_header{src, src_layout, dst, dst_layout, filter},
                regions);
        }

        // 手工组合：把还没发射的按顺序发射，cursor 前进；items 保留用于回溯。
        void flush(const CommandBufferView &commandBuffer)
        {
            for (; cursor_ < items.size(); ++cursor_)
            {
                const auto &it = items[cursor_];
                it.op.parse(
                    std::span<const std::byte>{
                        reinterpret_cast<const std::byte *>(bytes->data()) + it.offset,
                        it.size},
                    commandBuffer);
            }
        }

        [[nodiscard]] static constexpr std::string_view name(outer_opcode type) noexcept
        {
            switch (type)
            {
            case outer_opcode::transition:
                return "transition";
            case outer_opcode::copy_image_to_buffer:
                return "copy_image_to_buffer";
            case outer_opcode::blit_image:
                return "blit_image";
            case outer_opcode::Count:
                break;
            }
            return "?";
        }

        void clear() noexcept
        {
            items.clear();
            cursor_ = 0;
        }

        // 外部回溯：目录 + 原始数据（按 item.op.type 自行解释）
        [[nodiscard]] std::span<const item> entries() const noexcept
        {
            return items;
        }
        [[nodiscard]] std::span<const std::byte> payload(const item &it) const noexcept
        {
            return {reinterpret_cast<const std::byte *>(bytes->data()) + it.offset,
                    it.size};
        }

      private:
        void push_barrier2(VkDependencyFlags flags,
                           std::span<const VkMemoryBarrier2> memory,
                           std::span<const VkBufferMemoryBarrier2> buffer,
                           std::span<const VkImageMemoryBarrier2> image)
        {
            constexpr auto op = op_v<transition_cmd_tag>;
            const auto offset = align_to(16);
            write_value(my_render::barrier2_header{
                flags, static_cast<std::uint32_t>(memory.size()),
                static_cast<std::uint32_t>(buffer.size()),
                static_cast<std::uint32_t>(image.size())});
            align_to(alignof(VkMemoryBarrier2));
            if (!memory.empty())
                write_bytes(memory.data(), memory.size_bytes());
            align_to(alignof(VkBufferMemoryBarrier2));
            if (!buffer.empty())
                write_bytes(buffer.data(), buffer.size_bytes());
            align_to(alignof(VkImageMemoryBarrier2));
            if (!image.empty())
                write_bytes(image.data(), image.size_bytes());
            items.push_back(
                {op, offset, static_cast<std::uint32_t>(bytes->size() - offset)});
        }

        template <class Tag, class T>
        void push(std::span<const T> values)
        {
            static_assert(std::is_trivially_copyable_v<T>);
            constexpr auto op = op_v<Tag>;
            const auto offset = align_to(16);
            write_value(static_cast<std::uint32_t>(values.size()));
            align_to(alignof(T));
            if (!values.empty())
                write_bytes(values.data(), values.size() * sizeof(T));
            items.push_back(
                {op, offset, static_cast<std::uint32_t>(bytes->size() - offset)});
        }

        template <class Tag, class Header, class T>
        void push(const Header &header, std::span<const T> values)
        {
            static_assert(std::is_trivially_copyable_v<Header>);
            constexpr auto op = op_v<Tag>;
            const auto offset = align_to(16);
            write_value(header);
            write_value(static_cast<std::uint32_t>(values.size()));
            align_to(alignof(T));
            if (!values.empty())
                write_bytes(values.data(), values.size() * sizeof(T));
            items.push_back(
                {op, offset, static_cast<std::uint32_t>(bytes->size() - offset)});
        }

        std::uint32_t align_to(std::size_t alignment)
        {
            static constexpr std::byte zero{0};
            while (bytes->size() % alignment != 0)
                bytes->write_bytes(&zero, 1);
            return static_cast<std::uint32_t>(bytes->size());
        }
        void write_bytes(const void *src, std::size_t count)
        {
            if (count != 0)
                bytes->write_bytes(src, count);
        }
        template <class T>
        void write_value(const T &value)
        {
            static_assert(std::is_trivially_copyable_v<T>);
            write_bytes(&value, sizeof(T));
        }

        std::size_t cursor_ = 0;
    };

    // ── 帧级：[beginRendering, endRendering] 及 outer 记录 ──────────────────
    inline constexpr std::uint32_t no_scope = 0xFFFFFFFFu;

    struct scope_info
    {
        std::uint32_t outer = no_scope;
        std::uint32_t inter = no_scope;
        bool opened = false;     // beginRendering 已录
        bool closed = false;     // endRendering 已录（显式或自动）
        scope_binding binding{}; // 阶段 1 产出的 GPU 落地地址
    };

    struct record_builder
    {
        ByteBuffer heap;
        named_resource::resource_table *resources{};
        std::deque<command_recorder_outer> outers;
        std::deque<command_recorder> inters;
        std::vector<scope_info> scopes; // 顺序即 C API 走向

        // ── 外部代理：自动闭合当前 pass，落到当前/新建的 outer 段 ──
        template <class... T>
            requires(std::same_as<T, my_render::image_info> && ...)
        void add_transition(T... infos)
        {
            outer_segment().add_transition(infos...);
        }

        void add_copy_image_to_buffer(VkImage src, VkImageLayout layout, VkBuffer dst,
                                      std::span<const VkBufferImageCopy> regions)
        {
            outer_segment().add_copy_image_to_buffer(src, layout, dst, regions);
        }

        void add_blit_image(VkImage src, VkImageLayout src_layout, VkImage dst,
                            VkImageLayout dst_layout,
                            std::span<const VkImageBlit> regions, VkFilter filter)
        {
            outer_segment().add_blit_image(src, src_layout, dst, dst_layout, regions,
                                           filter);
        }

        void add_pipeline_barrier2(const VkDependencyInfo &info)
        {
            outer_segment().add_pipeline_barrier2(info);
        }

        // ── 内部代理：builder 持有并代理“激活未关闭”的 command_recorder ──
        void begin_rendering(rendering_info info)
        {
            end_rendering();
            if (scopes.empty() || scopes.back().inter != no_scope)
                scopes.push_back({});
            auto &scope = scopes.back();
            assert(scope.inter == no_scope && !scope.opened);

            scope.inter = static_cast<std::uint32_t>(inters.size());
            inters.emplace_back();
            auto &recorder = inters.back();
            recorder.attach(heap);
            recorder.clear();
            recorder.resources = resources;
            recorder.begin_rendering(std::move(info));
            scope.opened = true;
        }

        [[nodiscard]] command_recorder &active_inter()
        {
            assert(pending());
            return inters[scopes.back().inter];
        }

        template <class... A>
        void setPipeline(A &&...a)
        {
            active_inter().setPipeline(std::forward<A>(a)...);
        }
        template <class... A>
        void setPipelineLayout(A &&...a)
        {
            active_inter().setPipelineLayout(std::forward<A>(a)...);
        }
        template <class... A>
        void setDescriptorSet(A &&...a)
        {
            active_inter().setDescriptorSet(std::forward<A>(a)...);
        }
        template <class... A>
        void setViewport(A &&...a)
        {
            active_inter().setViewport(std::forward<A>(a)...);
        }
        template <class... A>
        void setScissor(A &&...a)
        {
            active_inter().setScissor(std::forward<A>(a)...);
        }
        template <class... A>
        void setCameraIndex(A &&...a)
        {
            active_inter().setCameraIndex(std::forward<A>(a)...);
        }
        template <class... A>
        void setMesh(A &&...a)
        {
            active_inter().setMesh(std::forward<A>(a)...);
        }
        template <class... A>
        void setStencilRef(A &&...a)
        {
            active_inter().setStencilRef(std::forward<A>(a)...);
        }
        // ext_dynamic_state2/3 代理
        void setDynamicUI(bool enabled)
        {
            active_inter().setDynamicUI(enabled);
        }
        void setBlendState(std::array<VkBool32, 2> enable,
                           std::array<VkColorBlendEquationEXT, 2> equation,
                           std::array<VkColorComponentFlags, 2> mask)
        {
            active_inter().setBlendState(enable, equation, mask);
        }
        void setAlphaToCoverage(VkBool32 enabled)
        {
            active_inter().setAlphaToCoverage(enabled);
        }
        void setStencilTest(VkBool32 enabled)
        {
            active_inter().setStencilTest(enabled);
        }
        void setStencilOp(VkStencilOpState op)
        {
            active_inter().setStencilOp(op);
        }
        template <class T>
        void addInsteance(T data)
        {
            active_inter().addInsteance(std::move(data));
        }

        // 幂等：没有开着的段就什么也不做。
        void end_rendering()
        {
            if (!pending())
                return;
            auto &scope = scopes.back();
            inters[scope.inter].close();
            scope.closed = true;
        }

        [[nodiscard]] bool pending() const noexcept
        {
            return !scopes.empty() && scopes.back().opened && !scopes.back().closed;
        }

        // 外部回溯（无回调）：段表 + 某段的 outer 记录
        [[nodiscard]] std::span<const scope_info> scopes_view() const noexcept
        {
            return scopes;
        }
        [[nodiscard]] const command_recorder_outer &outer_of(
            std::uint32_t scope_index) const
        {
            assert(scope_index < scopes.size() && scopes[scope_index].outer != no_scope);
            return outers[scopes[scope_index].outer];
        }

        // ── 阶段 1：定地址 + 推数据（不录任何 vkCmd*）────────────────────
        //   1. 统计所有 scope 的 heap / constants / indirect 总量
        //   2. 每个 scope 分配互不重叠、16 B 对齐的区间
        //   3. 一次性扩容；此后 realloc 不会再发生
        //   4. 全部写入 GPU buffer
        //   5. 产出 scope_binding，阶段 2 只读它
        static constexpr std::uint32_t kScopeGpuAlign = 16;
        static constexpr std::uint32_t alignScopeBase(std::uint32_t value) noexcept
        {
            return (value + kScopeGpuAlign - 1) / kScopeGpuAlign * kScopeGpuAlign;
        }

        void resolveStorage(std::size_t frame)
        {
            assert(resources != nullptr);
            auto &sb = (*resources->shaderBuffers)[frame];

            std::uint32_t heap_total = 0;
            std::uint32_t constants_total = 0;
            std::uint32_t indirect_total = 0;

            for (auto &scope : scopes)
            {
                if (scope.inter == no_scope)
                    continue;
                const auto &recorder = inters[scope.inter];
                auto &b = scope.binding;

                b.heap_base = heap_total;
                b.heap_bytes = recorder.heap_end - recorder.heap_begin;
                heap_total = alignScopeBase(heap_total + b.heap_bytes);

                b.constants_base = constants_total;
                b.constants_bytes = static_cast<std::uint32_t>(
                    recorder.constants.size() * sizeof(shader_data::CommandConstant));
                constants_total = alignScopeBase(constants_total + b.constants_bytes);

                b.indirect_base = indirect_total;
                b.indirect_bytes = static_cast<std::uint32_t>(
                    recorder.commands.size() * sizeof(VkDrawIndexedIndirectCommand));
                indirect_total = alignScopeBase(indirect_total + b.indirect_bytes);
            }

            const auto heap_need = heap_total == 0 ? 1u : heap_total;
            if (sb.globalHeapBuffer.capacity < heap_need)
                sb.globalHeapBuffer = shader_data::ShaderBuffers::newHeapBuffer(
                    *sb.globalHeapBuffer.buffer.device(), std::bit_ceil(heap_need));

            const auto constants_need = constants_total == 0 ? 1u : constants_total;
            if (sb.commandConstantsBuffer.capacity < constants_need)
                sb.commandConstantsBuffer = shader_data::ShaderBuffers::newConstantBuffer(
                    *sb.commandConstantsBuffer.buffer.device(),
                    std::bit_ceil(constants_need));

            const auto indirect_need = indirect_total == 0 ? 1u : indirect_total;
            if (sb.indirectDrawBuffer.capacity < indirect_need)
                sb.indirectDrawBuffer = shader_data::ShaderBuffers::newIndirectBuffer(
                    *sb.indirectDrawBuffer.buffer.device(), std::bit_ceil(indirect_need));

            assert(sb.globalHeapBuffer.capacity >= heap_total);
            assert(sb.commandConstantsBuffer.capacity >= constants_total);
            assert(sb.indirectDrawBuffer.capacity >= indirect_total);

            // 地址从此固定：阶段 2 不再扩容、不再写 heap。
            for (auto &scope : scopes)
            {
                if (scope.inter == no_scope)
                    continue;
                auto &recorder = inters[scope.inter];
                auto &b = scope.binding;

                recorder.writeStorage(sb, b);
                b.vertex = sb.globalVertexBuffer.address;
                b.heap = sb.globalHeapBuffer.address + b.heap_base;
                b.constants = sb.commandConstantsBuffer.address + b.constants_base;
                b.index_buffer = sb.globalIndexBuffer.buffer.buffer();
                b.indirect_buffer = sb.indirectDrawBuffer.buffer.buffer();
                b.indirect_offset = b.indirect_base;
            }
        }

        void replay(const CommandBufferView &commandBuffer, std::size_t frame,
                    std::uint32_t renderVersion)
        {
            end_rendering(); // 尾段未闭合时自动闭合

            resolveStorage(frame); // 阶段 1：地址稳定 + 数据就位

            // 阶段 2：只按顺序录 vkCmd*；binding 已经在阶段 1 定死。
            for (const auto &scope : scopes)
            {
                if (scope.outer != no_scope)
                    outers[scope.outer].flush(commandBuffer);
                if (scope.inter != no_scope)
                    inters[scope.inter].record(commandBuffer, scope.binding,
                                               renderVersion, scope.closed);
            }
        }

      private:
        command_recorder_outer &outer_segment()
        {
            end_rendering(); // outer API 自动闭合当前 pass

            if (scopes.empty() || scopes.back().inter != no_scope)
                scopes.push_back({});

            auto &scope = scopes.back();
            if (scope.outer == no_scope)
            {
                scope.outer = static_cast<std::uint32_t>(outers.size());
                outers.emplace_back();
                outers.back().attach(heap);
            }
            return outers[scope.outer];
        }
    };

}; // namespace command
//
// ═══════════════════════════════════════════════════════════════════════
// 离屏层（offscreen render target）
//
//   blur / backdrop blur / group opacity 的真实做法：先把内容画到离屏图像上，
//   再模糊 / 按组不透明度合成回主通道。这里的离屏图像同时具备两种身份：
//     · 渲染目标（COLOR_ATTACHMENT）
//     · 可被 bindless 数组采样的纹理（SAMPLED）
//   每 frame-in-flight 一套，尺寸固定成图块大小（比全屏省得多）。
// ═══════════════════════════════════════════════════════════════════════
struct ui_layer_ctx
{
    static constexpr uint32_t kPerFrame = 4; // A=模糊结果 B=糊的临时 C=组 D=背景
    static constexpr VkExtent2D kExtent{320, 192};
    struct layer
    {
        VkImage image{};
        VkImageView view{};
        uint32_t texture{};
        uint32_t sampler{};
    };
    std::array<std::array<layer, kPerFrame>, MAX_FRAMES_IN_FLIGHT> layers{};
};
ui_layer_ctx &uiLayers()
{
    static ui_layer_ctx ctx;
    return ctx;
}

// 建离屏层：用 create_texture 建（能生成视图、能进 bindless 数组），
// 初始内容是一张全透明图，之后每帧都会被 clear，所以内容无所谓。
constexpr auto initUiLayers(const LogicalDevice &device, const CommandPool &pool,
                            const Queue &queue, VkFormat format, uint32_t sampler_index,
                            auto &textureManager, auto &descriptorSetManager)
{
    auto &ctx = uiLayers();

    std::vector<uint8_t> zeros(static_cast<std::size_t>(ui_layer_ctx::kExtent.width) *
                                   ui_layer_ctx::kExtent.height * 4u,
                               0u);

    for (uint32_t frame = 0; frame < MAX_FRAMES_IN_FLIGHT; ++frame)
        for (uint32_t slot = 0; slot < ui_layer_ctx::kPerFrame; ++slot)
        {
            uint32_t texture_index = 0;
            for (auto i : textureManager.view_free_indexes())
            {
                texture_index = static_cast<uint32_t>(i);
                break;
            }

            mcs::vulkan::memory::create_texture builder{
                [format](mcs::vulkan::memory::create_texture::image_info imageInfo)
                    -> mcs::vulkan::memory::create_texture::create_info {
                    return {.imageType = VK_IMAGE_TYPE_2D,
                            .format = format,
                            .extent = {.width = imageInfo.extent.width,
                                       .height = imageInfo.extent.height,
                                       .depth = 1},
                            .mipLevels = 1,
                            .arrayLayers = 1,
                            .samples = VK_SAMPLE_COUNT_1_BIT,
                            .tiling = VK_IMAGE_TILING_OPTIMAL,
                            .usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                                     VK_IMAGE_USAGE_SAMPLED_BIT |
                                     VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                                     VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
                },
                mcs::vulkan::memory::gen_memory_allocate_info(
                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
                [](VkImageCreateInfo imageCreateInfo, VkImage image)
                    -> mcs::vulkan::memory::create_texture::view_create_info {
                    return {.image = image,
                            .viewType = VK_IMAGE_VIEW_TYPE_2D,
                            .format = imageCreateInfo.format,
                            .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                                 .baseMipLevel = 0,
                                                 .levelCount = 1,
                                                 .baseArrayLayer = 0,
                                                 .layerCount = 1}};
                }};

            auto resource = builder.build(
                device, pool, queue,
                mcs::vulkan::memory::create_texture::image_info{
                    .extent = ui_layer_ctx::kExtent,
                    .pixels = std::span<const uint8_t>{zeros.data(), zeros.size()},
                    .mipLevels = 1});

            ctx.layers[frame][slot] = ui_layer_ctx::layer{.image = resource.image(),
                                                          .view = resource.imageView(),
                                                          .texture = texture_index,
                                                          .sampler = sampler_index};

            textureManager.use_slot(texture_index, std::move(resource), "ui.layer");
        }

    descriptorSetManager.update_texture(textureManager.view_used_indexes());
}

constexpr auto inputInit(float aspect)
{
    auto camera = [&]() {
        using namespace camera; // 你的 camera 命名空间
        // 视图：从 eye/center/up 构建 ViewMatrixObject
        glm::vec3 eye(0.0f, 0.0f, 2.0f);
        glm::vec3 center(0.0f, 0.0f, 0.0f);
        glm::vec3 up(0.0f, 1.0f, 0.0f);
        glm::vec3 forward = glm::normalize(center - eye);
        RightHandedView view;
        view.setPosition(eye).setOrientation(glm::quatLookAt(forward, up)); // 右手系

        // 投影：注意原 fovy 是弧度，这里要转成度数，因为构造函数接收度数
        float fovDeg = glm::degrees(glm::radians(45.0f)); // 就是 45.0f
        VulkanPerspectiveProjection proj(fovDeg, aspect, 0.1f, 10.0f);
        return GenCamera(RightHandedView::lookAt(glm::vec3(0, 0, 2), glm::vec3(0, 0, 0),
                                                 glm::vec3(0, 1, 0)),
                         std::move(proj));
    }();
    // 在创建 camera 之后，创建 uiCamera.与i开始是单位矩阵
    auto uiCamera = []() {
        using namespace camera;
        // 视图：相机位于原点，无旋转 → 视图矩阵 = I
        auto uiView = camera::RightHandedView{
            glm::vec3(0.0f, 0.0f, 0.0f), // 位置为原点
            glm::identity<glm::quat>()   // 无旋转
        };
        // 投影：正交范围 [-1,1] 且 near=0, far=1 → 投影矩阵 = I //NOTE: -10.0f, 10.0f 避免绕 Y X 被裁剪
        auto uiProj = camera::VulkanUIOrthographicProjection{-1.0f, 1.0f,   -1.0f,
                                                             1.0f,  -10.0f, 10.0f};
        return camera::GenCamera(uiView, uiProj);
    }();
    auto input = std::make_unique<glfw_input>();
    return make_aggregate<"inputDataCtx", "input", "camera", "uiCamera", "clock">(
        std::move(input), std::move(camera), std::move(uiCamera), FrameClock{});
}
template <class InitInput>
struct genInputCtx
{
    using InputRef = decltype(*(std::declval<InitInput &>().input.get()));
    using CameraRef =
        std::add_lvalue_reference_t<decltype(std::declval<InitInput &>().camera)>;
    using UICameraRef =
        std::add_lvalue_reference_t<decltype(std::declval<InitInput &>().uiCamera)>;
    using ClockRef =
        std::add_lvalue_reference_t<decltype(std::declval<InitInput &>().clock)>;
    InputRef input;
    CameraRef camera;
    UICameraRef uiCamera;
    ClockRef clock;

    explicit constexpr genInputCtx(InitInput &initInput) noexcept
        : input{*initInput.input.get()}, camera{initInput.camera},
          uiCamera{initInput.uiCamera}, clock{initInput.clock}
    {
    }
};
using InputCtx = genInputCtx<decltype(inputInit(0))>;
namespace ui_new
{
    struct ScreenWidget; //NOTE: 指针用途前向声明
}

//

//diff: [test_dod8] end

//diff: [test_indirectdraw2] start
// NOLINTBEGIN

using mcs::vulkan::load::raw_stbi_image;

using Sampler = mcs::vulkan::Sampler;
using create_sampler = mcs::vulkan::tool::create_sampler;

auto generateGradientTexture(const LogicalDevice &device, const CommandPool &pool,
                             const Queue &queue, int textureType = 0, bool mipmap = true)
{
    auto texWidth_ = 256;
    auto texHeight_ = 256;

    mcs::vulkan::memory::create_texture create_texture{
        [](mcs::vulkan::memory::create_texture::image_info imageInfo)
            -> mcs::vulkan::memory::create_texture::create_info {
            return {.imageType = VK_IMAGE_TYPE_2D,
                    .format = VK_FORMAT_R8G8B8A8_SRGB,
                    .extent = {.width = imageInfo.extent.width,
                               .height = imageInfo.extent.height,
                               .depth = 1},
                    .mipLevels = imageInfo.mipLevels,
                    .arrayLayers = 1,
                    .samples = VK_SAMPLE_COUNT_1_BIT,
                    .tiling = VK_IMAGE_TILING_OPTIMAL,
                    .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                             VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                    .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
        },
        mcs::vulkan::memory::gen_memory_allocate_info(
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
        [](VkImageCreateInfo imageCreateInfo,
           VkImage image) -> mcs::vulkan::memory::create_texture::view_create_info {
            return {.image = image,
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = imageCreateInfo.format,
                    .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                         .baseMipLevel = 0,
                                         .levelCount = imageCreateInfo.mipLevels,
                                         .baseArrayLayer = 0,
                                         .layerCount = 1}};
        }};

    auto imageSize = texWidth_ * texHeight_ * STBI_rgb_alpha;
    auto pixels = std::make_unique_for_overwrite<uint8_t[]>(imageSize);
    if (textureType == 1)
    {
        // 生成红蓝棋盘纹理
        uint8_t color1[4] = {255, 0, 0, 255}; // 红色
        uint8_t color2[4] = {0, 0, 255, 255}; // 蓝色
        generateCheckerboardTexture(pixels.get(), texWidth_, texHeight_, color1, color2);
    }
    else if (textureType == 2)
    {
        // 生成绿色到黄色渐变纹理
        uint8_t topColor[4] = {0, 255, 0, 255};      // 绿色
        uint8_t bottomColor[4] = {255, 255, 0, 255}; // 黄色
        generateGradientTexture(pixels.get(), texWidth_, texHeight_, topColor,
                                bottomColor);
    }
    return create_texture.build(
        device, pool, queue,
        mcs::vulkan::memory::create_texture::image_info{
            .extent = {.width = static_cast<uint32_t>(texWidth_),
                       .height = static_cast<uint32_t>(texHeight_)},
            .pixels =
                std::span<const uint8_t>{pixels.get(), static_cast<uint64_t>(imageSize)},
            .mipLevels = mipmap ? mcs::vulkan::memory::create_texture::getMipLevels(
                                      texWidth_, texHeight_)
                                : 1});
}
// NOLINTEND
//diff: [test_indirectdraw2] end

// 删除了 UI 命名空间及其所有依赖（Container/Row/Column/Expanded/Text Trait, UIBuilder, FlatLayoutTree 等）

constexpr auto init()
{
    //NOTE: make_unique 保证地址稳定
    auto ctx = std::make_unique<raii_vulkan>();
    auto window = std::make_unique<Window>();
    window->setup({.width = WIDTH, .height = HEIGHT}, TITLE); // NOLINT

    auto enables = enable_intance_build{}
                       .enableDebugExtension()
                       .enableValidationLayer()
                       .enableSurfaceExtension<Window>();

    constexpr auto APIVERSION = VK_API_VERSION_1_4;
    enables.check();
    enables.print();
    auto instance = std::make_unique<Instance>(
        create_instance{}
            .setCreateInfo(
                {.applicationInfo = {.pApplicationName = "Hello Triangle",
                                     .applicationVersion = vkMakeVersion(1, 0, 0),
                                     .pEngineName = "No Engine",
                                     .engineVersion = vkMakeVersion(1, 0, 0),
                                     .apiVersion = APIVERSION},
                 .enabledLayers = enables.enabledLayers(),
                 .enabledExtensions = enables.enabledExtensions()})
            .build());
    auto debuger = std::make_unique<Debugger>(
        create_debugger{}
            .setCreateInfo(create_debugger::defaultCreateInfo())
            .build(*instance.get()));
    std::vector<const char *> requiredDeviceExtension = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_SPIRV_1_4_EXTENSION_NAME,
        VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME,
        VK_KHR_CREATE_RENDERPASS_2_EXTENSION_NAME}; // NOLINTEND
    requiredDeviceExtension.emplace_back(VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME);
    requiredDeviceExtension.emplace_back(VK_EXT_EXTENDED_DYNAMIC_STATE_2_EXTENSION_NAME);
    requiredDeviceExtension.emplace_back(VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME);
    structure_chain<VkPhysicalDeviceFeatures2, VkPhysicalDeviceVulkan13Features,
                    VkPhysicalDeviceVulkan12Features, VkPhysicalDeviceVulkan11Features,
                    VkPhysicalDeviceExtendedDynamicStateFeaturesEXT,
                    VkPhysicalDeviceExtendedDynamicState2FeaturesEXT,
                    VkPhysicalDeviceExtendedDynamicState3FeaturesEXT>
        enablefeatureChain = {
            {.features =
                 {
                     /*
                    当不同附件的混合状态（包括 colorWriteMask）不同时，即使所有附件的 blendEnable 都是 VK_FALSE，也必须启用 independentBlend 特性，否则就是非法。
                    你的两个附件 colorWriteMask 不同（一个包含 A，一个只有 R|G），因此需要该特性
                    */
                     //diff: [test_indirectdraw_no_pick] start
                     .independentBlend = VK_TRUE, // 新增
                     //diff: [test_indirectdraw_no_pick] end
                     // NOTE: test_ui_ability7.frag 用 gl_PrimitiveID，SPIR-V 会声明 Geometry
                     // capability；必须在 device 上打开 geometryShader。
                     .geometryShader = VK_TRUE,
                     //NOTE: gcc 要求。严格的初始化顺序。 multiDrawIndirect 要在前面
                     .multiDrawIndirect = VK_TRUE, //diff: [test_indirectdraw]
                     .samplerAnisotropy = VK_TRUE,
                     .shaderInt64 = VK_TRUE,

                 }},
            {.shaderDemoteToHelperInvocation = VK_TRUE,
             .synchronization2 = VK_TRUE,
             .dynamicRendering = VK_TRUE},
            {
                .descriptorIndexing = VK_TRUE,
                .shaderSampledImageArrayNonUniformIndexing = VK_TRUE,
                .descriptorBindingSampledImageUpdateAfterBind = VK_TRUE,
                .descriptorBindingStorageImageUpdateAfterBind = VK_TRUE,
                .descriptorBindingPartiallyBound = VK_TRUE,
                .descriptorBindingVariableDescriptorCount = VK_TRUE,

                .runtimeDescriptorArray = VK_TRUE,

                .scalarBlockLayout = VK_TRUE,
                .bufferDeviceAddress = VK_TRUE,

            },
            {
                .shaderDrawParameters = VK_TRUE //diff: [test_indirectdraw]
            },
            {.extendedDynamicState = VK_TRUE},
            {.extendedDynamicState2 = VK_TRUE},
            {}};

    // ext3 的字段太多，按需在链上就地打开（不用逐个写进聚合初始化）。
    {
        auto &ext3 =
            enablefeatureChain
                .template get<VkPhysicalDeviceExtendedDynamicState3FeaturesEXT>();
        ext3.extendedDynamicState3ColorBlendEnable = VK_TRUE;
        ext3.extendedDynamicState3ColorBlendEquation = VK_TRUE;
        ext3.extendedDynamicState3ColorWriteMask = VK_TRUE;
        ext3.extendedDynamicState3AlphaToCoverageEnable = VK_TRUE;
        ext3.extendedDynamicState3SampleMask = VK_TRUE;
    }

    auto [id [[maybe_unused]], physical_device [[maybe_unused]]] =
        create_physical_device_selector{}
            .requiredDeviceExtension(requiredDeviceExtension)
            .requiredProperties([](const VkPhysicalDeviceProperties
                                       &device_properties) constexpr noexcept {
                return device_properties.apiVersion >= VK_API_VERSION_1_3;
            })
            .requiredQueueFamily(
                [](const VkQueueFamilyProperties &qfp) constexpr noexcept {
                    return !!(qfp.queueFlags & VK_QUEUE_GRAPHICS_BIT);
                })
            .requiredFeatures([](const PhysicalDevice &physicalDevice) constexpr noexcept
                                  -> bool {
                auto query = structure_chain<
                    VkPhysicalDeviceFeatures2, VkPhysicalDeviceVulkan13Features,
                    VkPhysicalDeviceVulkan12Features, VkPhysicalDeviceVulkan11Features,
                    VkPhysicalDeviceExtendedDynamicStateFeaturesEXT,
                    VkPhysicalDeviceExtendedDynamicState2FeaturesEXT,
                    VkPhysicalDeviceExtendedDynamicState3FeaturesEXT>{{}, {}, {}, {},
                                                                      {}, {}, {}};
                physicalDevice.getFeatures2(&query.head());
                auto &features2 = query.template get<VkPhysicalDeviceFeatures2>();
                auto &query_vulkan13_features =
                    query.template get<VkPhysicalDeviceVulkan13Features>();
                auto &query_vulkan12_features =
                    query.template get<VkPhysicalDeviceVulkan12Features>();
                auto &query_vulkan11_features =
                    query.template get<VkPhysicalDeviceVulkan11Features>();
                auto &query_extended_dynamic_state_features =
                    query.template get<VkPhysicalDeviceExtendedDynamicStateFeaturesEXT>();
                auto &query_ext2 =
                    query
                        .template get<VkPhysicalDeviceExtendedDynamicState2FeaturesEXT>();
                auto &query_ext3 =
                    query
                        .template get<VkPhysicalDeviceExtendedDynamicState3FeaturesEXT>();
                return features2.features.samplerAnisotropy &&
                       features2.features.shaderInt64 &&
                       features2.features.geometryShader &&
                       features2.features.multiDrawIndirect && //diff: [test_indirectdraw]
                       features2.features
                           .independentBlend && //diff: [test_indirectdraw_no_pick]
                       query_vulkan13_features.dynamicRendering &&
                       query_vulkan13_features.synchronization2 &&
                       query_vulkan12_features.bufferDeviceAddress &&
                       query_vulkan12_features.scalarBlockLayout &&
                       query_vulkan12_features.runtimeDescriptorArray &&
                       query_vulkan12_features.descriptorBindingPartiallyBound &&
                       query_vulkan12_features.descriptorBindingVariableDescriptorCount &&
                       query_vulkan12_features.descriptorIndexing &&
                       query_vulkan12_features
                           .shaderSampledImageArrayNonUniformIndexing &&
                       query_vulkan11_features
                           .shaderDrawParameters && //diff: [test_indirectdraw]
                       query_extended_dynamic_state_features.extendedDynamicState &&
                       query_ext2.extendedDynamicState2 &&
                       query_ext3.extendedDynamicState3ColorBlendEnable &&
                       query_ext3.extendedDynamicState3ColorBlendEquation &&
                       query_ext3.extendedDynamicState3ColorWriteMask &&
                       query_ext3.extendedDynamicState3AlphaToCoverageEnable &&
                       query_ext3.extendedDynamicState3SampleMask;
            })
            .select(*instance.get())[0];
    auto physical = std::make_unique<PhysicalDevice>(std::move(physical_device));
    auto surface = std::make_unique<surface_impl<Window>>(*physical.get(), *window.get());
    const uint32_t GRAPHICS_QUEUE_FAMILY_IDX =
        create_queue_family_index_selector{}
            .requiredQueueFamily([&](const VkQueueFamilyProperties &qfp,
                                     uint32_t queueFamilyIndex) -> bool {
                return (qfp.queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
                       physical->getSurfaceSupportKHR(queueFamilyIndex, **surface);
            })
            .select(*physical.get())[0];
    auto device = std::make_unique<LogicalDevice>(
        create_logical_device{}
            .setCreateInfo({
                .pNext = make_pNext(enablefeatureChain),
                .queueCreateInfos = create_logical_device::makeQueueCreateInfos(
                    create_logical_device::queue_create_info{
                        .queueFamilyIndex = GRAPHICS_QUEUE_FAMILY_IDX,
                        .queueCount = 1,
                        .queuePrioritie = 1.0}),
                .enabledExtensions = requiredDeviceExtension,
            })
            .build(*physical.get()));
    auto GRAPHICS_AND_PRESENT = std::make_unique<Queue>(
        Queue{*device.get(),
              {.queue_family_index = GRAPHICS_QUEUE_FAMILY_IDX, .queue_index = 0}});
    auto commandPool = std::make_unique<CommandPool>(
        create_command_pool{}
            .setCreateInfo({.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
                            .queueFamilyIndex = GRAPHICS_QUEUE_FAMILY_IDX})
            .build(*device.get()));
    auto commandBuffers =
        std::make_unique<CommandBuffers>(commandPool->allocateCommandBuffers(
            {.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
             .commandBufferCount = MAX_FRAMES_IN_FLIGHT}));

    auto swapchainBuild =
        create_swapchain{}
            .setCreateInfo(
                {.changeMinImageCount =
                     [](uint32_t minImageCount) noexcept { return minImageCount + 1; },
                 .candidateSurfaceFormats = {{.format = VK_FORMAT_B8G8R8A8_SRGB,
                                              .colorSpace =
                                                  VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}},
                 .imageArrayLayers = 1,
                 .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                               VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                 .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
                 .queueFamilyIndices = {},
                 .preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
                 .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
                 .candidatePresentModes = {VK_PRESENT_MODE_MAILBOX_KHR,
                                           VK_PRESENT_MODE_IMMEDIATE_KHR},
                 .clipped = VK_TRUE})
            .setViewCreateInfo(
                {.viewType = VK_IMAGE_VIEW_TYPE_2D,
                 .components = {.r = VK_COMPONENT_SWIZZLE_IDENTITY,
                                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                                .a = VK_COMPONENT_SWIZZLE_IDENTITY},
                 .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                      .baseMipLevel = 0,
                                      .levelCount = 1,
                                      .baseArrayLayer = 0,
                                      .layerCount = 1}});
    auto swapchain = swapchainBuild.build(*device.get(), *surface.get());

    frame_context<MAX_FRAMES_IN_FLIGHT> frameContext{*device.get(),
                                                     swapchain.imagesSize()};
    // hardware
    return make_aggregate<"hardwareCtx", "vulkan", "window", "instance", "debuger",
                          "physicalDevice", "surface", "device", "queue", "commandPool",
                          "commandBuffers", "swapchainBuild", "swapchain",
                          "frameContext">(
        std::move(ctx), std::move(window), std::move(instance), std::move(debuger),
        std::move(physical), std::move(surface), std::move(device),
        std::move(GRAPHICS_AND_PRESENT), std::move(commandPool),
        std::move(commandBuffers), std::move(swapchainBuild), std::move(swapchain),
        std::move(frameContext));
}

using mcs::vulkan::tool::resource_manager;

constexpr static auto font_linear_sampler_key = "font_linear_sampler";
// UI 纹理用：线性过滤 + clamp + 完整 mip 链（九宫格不能 repeat，否则边缘会串色）
constexpr static auto ui_clamp_sampler_key = "ui_clamp_linear_sampler";
constexpr static auto font_nearest_neighbor_sampler_key = "font_nearest_neighbor_sampler";
constexpr static auto texture_ui_key = "white";
constexpr auto descriptorInit(auto &hardwareCtx)
{
    auto &physical_device = *hardwareCtx.physicalDevice.get();
    auto &surface = *hardwareCtx.surface.get();
    auto &device = *hardwareCtx.device.get();
    auto &GRAPHICS_AND_PRESENT = *hardwareCtx.queue.get();
    auto &commandPool = *hardwareCtx.commandPool.get();

    constexpr int MAX_TEXTURES = 64; // 预分配最大纹理槽位数（足够大）
    constexpr int SAMPLER_COUNT = 5; // 4 个原有 + 1 个 UI 用的 clamp 线性采样器

    std::array<VkDescriptorBindingFlags, 4> bindingFlags = {
        // 绑定0：Uniform Buffer - 通常不需要绑定后更新
        0,
        VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
            VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT, //允许不连续占用纹理槽（如 1、3、5、33）
        0,
        0, // 对应 binding 3（Storage Buffer）
    };

    auto descriptorSetLayoutPtr = std::make_unique<DescriptorSetLayout>(
        create_descriptor_set_layout{}
            .setCreateInfo(
                {.pNext = make_pNext(
                     structure_chain<VkDescriptorSetLayoutBindingFlagsCreateInfo>{
                         {.bindingCount = static_cast<uint32_t>(bindingFlags.size()),
                          .pBindingFlags = bindingFlags.data()}}),
                 .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
                 .bindings =
                     {
                         VkDescriptorSetLayoutBinding{
                             .binding = 0,
                             .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                             .descriptorCount = 1,
                             .stageFlags = command::recorder_config::push_stages},
                         VkDescriptorSetLayoutBinding{
                             .binding = 1,
                             .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                             .descriptorCount = MAX_TEXTURES,
                             .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                             .pImmutableSamplers = nullptr,
                         },
                         VkDescriptorSetLayoutBinding{
                             .binding = 2,
                             .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
                             .descriptorCount = SAMPLER_COUNT,
                             .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
                             .pImmutableSamplers = nullptr,
                         }, //diff: [test_indirectdraw] end
                         VkDescriptorSetLayoutBinding{
                             .binding = 3,
                             .descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                             .descriptorCount = 1,
                             // 顶点阶段读段数据、片元阶段读端点
                             .stageFlags = VK_SHADER_STAGE_VERTEX_BIT |
                                           VK_SHADER_STAGE_FRAGMENT_BIT,
                         }, //diff: [test_indirectdraw] end
                     }})
            .build(device));
    auto &descriptorSetLayout = *descriptorSetLayoutPtr.get();

    auto descriptorPoolPtr = std::make_unique<DescriptorPool>(
        create_descriptor_pool{}
            .setCreateInfo(
                {.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT |
                          VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
                 .maxSets = MAX_FRAMES_IN_FLIGHT,
                 .poolSizes =
                     {
                         VkDescriptorPoolSize{.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                              .descriptorCount = MAX_FRAMES_IN_FLIGHT},
                         VkDescriptorPoolSize{
                             .type = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                             .descriptorCount = MAX_TEXTURES * static_cast<uint32_t>(
                                                                   MAX_FRAMES_IN_FLIGHT),
                         },
                         VkDescriptorPoolSize{
                             .type = VK_DESCRIPTOR_TYPE_SAMPLER,
                             .descriptorCount =
                                 (SAMPLER_COUNT) *
                                 static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT),
                         }, //diff: [test_indirectdraw] start
                         VkDescriptorPoolSize{
                             .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                             .descriptorCount =
                                 MAX_FRAMES_IN_FLIGHT}, //diff: [test_indirectdraw] end
                     }})
            .build(device));
    using descriptorSetsType = decltype(descriptorPoolPtr->allocateDescriptorSets(
        {.descriptorSets = std::vector<VkDescriptorSetLayout>{MAX_FRAMES_IN_FLIGHT,
                                                              *descriptorSetLayout}}));
    auto descriptorSetsPtr =
        std::make_unique<descriptorSetsType>(descriptorPoolPtr->allocateDescriptorSets(
            {.descriptorSets = std::vector<VkDescriptorSetLayout>{
                 MAX_FRAMES_IN_FLIGHT, *descriptorSetLayout}}));
    auto &descriptorSets = *descriptorSetsPtr.get();

    // diff: [test_dod7] start: 不再是 vma 的内存
    auto uniformBuffersPtr = std::make_unique<
        std::array<mcs::vulkan::memory::auto_map_buffer, MAX_FRAMES_IN_FLIGHT>>();
    auto &uniformBuffers = *uniformBuffersPtr.get();
    {
        constexpr VkDeviceSize BUFFER_SIZE = sizeof(UniformBufferObject);
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
        {
            uniformBuffers[i] = mcs::vulkan::memory::auto_map_buffer(
                mcs::vulkan::memory::create_simple_buffer(
                    device,
                    {.size = BUFFER_SIZE,
                     .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                     .sharingMode = VK_SHARING_MODE_EXCLUSIVE},
                    VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT),
                BUFFER_SIZE);
        }
    }
    // diff: [test_dod7] end
    uint32_t create_texture_mipLevels = 1;
    mcs::vulkan::memory::create_texture create_texture{
        [&](mcs::vulkan::memory::create_texture::image_info imageInfo)
            -> mcs::vulkan::memory::create_texture::create_info {
            create_texture_mipLevels = imageInfo.mipLevels;
            return {.imageType = VK_IMAGE_TYPE_2D,
                    .format = VK_FORMAT_R8G8B8A8_SRGB,
                    .extent = {.width = imageInfo.extent.width,
                               .height = imageInfo.extent.height,
                               .depth = 1},
                    .mipLevels = imageInfo.mipLevels,
                    .arrayLayers = 1,
                    .samples = VK_SAMPLE_COUNT_1_BIT,
                    .tiling = VK_IMAGE_TILING_OPTIMAL,
                    .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                             VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                    .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                    .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
        },
        mcs::vulkan::memory::gen_memory_allocate_info(
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
        [](VkImageCreateInfo imageCreateInfo,
           VkImage image) -> mcs::vulkan::memory::create_texture::view_create_info {
            return {.image = image,
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = imageCreateInfo.format,
                    .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                         .baseMipLevel = 0,
                                         .levelCount = imageCreateInfo.mipLevels,
                                         .baseArrayLayer = 0,
                                         .layerCount = 1}};
        }};
    auto textureManagerPtr =
        std::make_unique<resource_manager<mcs::vulkan::memory::resource, MAX_TEXTURES>>();
    auto &textureManager = *textureManagerPtr.get();
    {

        std::vector<mcs::vulkan::memory::resource> upload;
        std::vector<std::string> upload_keys;
        upload.reserve(4);
        upload.push_back(create_texture.templateForImage2d(
            device, commandPool, GRAPHICS_AND_PRESENT,
            raw_stbi_image{"textures/texture.jpg", STBI_rgb_alpha}, true));
        upload_keys.emplace_back("texture");
        uint32_t white = 0xFFFFFFFF;
        upload.push_back(
            create_texture.build(device, commandPool, GRAPHICS_AND_PRESENT,
                                 mcs::vulkan::memory::create_texture::image_info{
                                     .extent = {.width = 1, .height = 1},
                                     .pixels = std::span<const uint8_t>(
                                         reinterpret_cast<const uint8_t *>(&white), 4),
                                     .mipLevels = 1})); //创建纯白纹理
        upload_keys.emplace_back("white");

        upload.push_back(generateGradientTexture(device, commandPool,
                                                 GRAPHICS_AND_PRESENT, 2)); // 渐变
        upload_keys.emplace_back("gradient");
        upload.push_back(generateGradientTexture(device, commandPool,
                                                 GRAPHICS_AND_PRESENT, 1)); // 棋盘
        upload_keys.emplace_back("chessboard");

        for (auto [resource, index, key] :
             std::views::zip(upload, textureManager.view_free_indexes(), upload_keys))
        {
            textureManager.use_slot(index, std::move(resource), std::move(key));
        }
    }
    auto samplerManagerPtr = std::make_unique<resource_manager<Sampler, SAMPLER_COUNT>>();
    auto &samplerManager = *samplerManagerPtr.get();
    {
        std::vector<Sampler> samplers;
        std::vector<std::string> upload_keys;

        samplers.reserve(SAMPLER_COUNT);
        samplers.emplace_back(
            create_sampler{}
                .setCreateInfo(create_sampler::templateLinear())
                .enableAnisotropy(
                    device.physicalDevice()->getProperties().limits.maxSamplerAnisotropy)
                .updateMaxLodByMipmap(create_texture_mipLevels)
                .build(device)); // 线性采样器
        upload_keys.emplace_back("linear_sampler");
        samplers.emplace_back(create_sampler{}
                                  .setCreateInfo(create_sampler::templateNearest())
                                  .build(device)); // 最近邻采样器
        upload_keys.emplace_back("nearest_neighbor_sampler");

        // 采样器类型2：线性过滤，重复寻址，各向异性
        samplers.emplace_back(
            create_sampler{}
                .setCreateInfo(
                    {.pNext = {},
                     .flags = {},
                     .magFilter = VK_FILTER_LINEAR,
                     .minFilter = VK_FILTER_LINEAR,
                     .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
                     .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
                     .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
                     .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
                     .mipLodBias = 0,
                     .anisotropyEnable = VK_TRUE, // NOTE: 各向异性器件特性启用
                     .maxAnisotropy =
                         physical_device.getProperties().limits.maxSamplerAnisotropy,
                     .compareEnable = VK_FALSE,
                     .compareOp = VK_COMPARE_OP_ALWAYS,
                     .minLod = 0,
                     .maxLod =
                         VK_LOD_CLAMP_NONE, // NOTE: vulkan 内置最大值，就能适配一切mip
                     .borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
                     .unnormalizedCoordinates = VK_FALSE})
                .build(device));
        upload_keys.emplace_back(font_linear_sampler_key);

        // 采样器类型1：最近邻过滤，钳位到边缘
        samplers.emplace_back(
            create_sampler{}
                .setCreateInfo({.pNext = {},
                                .flags = {},
                                .magFilter = VK_FILTER_NEAREST,
                                .minFilter = VK_FILTER_NEAREST,
                                .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
                                .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                .mipLodBias = 0,
                                .anisotropyEnable = VK_FALSE, // NOTE: 无各向异性器
                                .maxAnisotropy = 1,
                                .compareEnable = VK_FALSE,
                                .compareOp = VK_COMPARE_OP_ALWAYS,
                                .minLod = 0,
                                .maxLod = VK_LOD_CLAMP_NONE,
                                .borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
                                .unnormalizedCoordinates = VK_FALSE})
                .build(device));
        upload_keys.emplace_back(font_nearest_neighbor_sampler_key);

        // UI 专用：线性 + CLAMP_TO_EDGE + mipmap 线性（九宫格 / alpha mask / mipmap）
        samplers.emplace_back(
            create_sampler{}
                .setCreateInfo({.pNext = {},
                                .flags = {},
                                .magFilter = VK_FILTER_LINEAR,
                                .minFilter = VK_FILTER_LINEAR,
                                .mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
                                .addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                .addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                .addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                                .mipLodBias = 0,
                                .anisotropyEnable = VK_FALSE,
                                .maxAnisotropy = 1.0F,
                                .compareEnable = VK_FALSE,
                                .compareOp = VK_COMPARE_OP_ALWAYS,
                                .minLod = 0,
                                .maxLod = VK_LOD_CLAMP_NONE,
                                .borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
                                .unnormalizedCoordinates = VK_FALSE})
                .build(device));
        upload_keys.emplace_back(ui_clamp_sampler_key);

        for (auto [resource, index, key] :
             std::views::zip(samplers, samplerManager.view_free_indexes(), upload_keys))
        {
            samplerManager.use_slot(index, std::move(resource), std::move(key));
        }
    }
    auto descriptorSetManager = make_aggregate<"descriptorSetManager",
                                               "update_uniform_buffer", "update_texture",
                                               "update_sampler">(
        [&device, &uniformBuffers, &descriptorSets]() {
            constexpr auto dstBinding = 0;
            for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
            {
                VkDescriptorBufferInfo uniformInfo{.buffer = uniformBuffers[i].buffer(),
                                                   .offset = 0,
                                                   .range = sizeof(UniformBufferObject)};
                VkWriteDescriptorSet writes{
                    .sType = sType<VkWriteDescriptorSet>(),
                    .dstSet = descriptorSets[i],
                    .dstBinding = dstBinding,
                    .dstArrayElement = 0,
                    .descriptorCount = 1,
                    .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                    .pBufferInfo = &uniformInfo,
                };
                device.updateDescriptorSets(1, &writes, 0, nullptr);
            }
        },
        [&device, &textureManager, &descriptorSets](auto used_indexes) {
            constexpr auto dstBinding = 1;
            std::vector<VkDescriptorImageInfo> imageInfos(MAX_TEXTURES);
            for (auto index : used_indexes)
            {
                auto &image = textureManager.resources[index];
                imageInfos[index] = VkDescriptorImageInfo{
                    .sampler = nullptr,
                    .imageView = image.imageView(),
                    .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
            }
            for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
            {
                std::vector<VkWriteDescriptorSet> writes;
                for (uint32_t slot : used_indexes)
                {
                    writes.push_back({
                        .sType = sType<VkWriteDescriptorSet>(),
                        .dstSet = descriptorSets[i],
                        .dstBinding = dstBinding,
                        .dstArrayElement = slot,
                        .descriptorCount = 1,
                        .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                        .pImageInfo =
                            &imageInfos[slot], // 安全：imageInfos 生命周期远长于此处
                    });
                }
                device.updateDescriptorSets(static_cast<uint32_t>(writes.size()),
                                            writes.data(), 0, nullptr);
            }
        },
        [&device, &samplerManager, &descriptorSets](auto used_indexes) {
            constexpr auto dstBinding = 2;
            std::vector<VkDescriptorImageInfo> samplerInfos(SAMPLER_COUNT);
            for (auto index : used_indexes)
            {
                auto &sampler = samplerManager.resources[index];
                samplerInfos[index] =
                    VkDescriptorImageInfo{.sampler = sampler.data(),
                                          .imageView = nullptr,
                                          .imageLayout = VK_IMAGE_LAYOUT_UNDEFINED};
            }
            for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
            {
                std::vector<VkWriteDescriptorSet> writes;
                for (uint32_t slot : used_indexes)
                {
                    writes.push_back({
                        .sType = sType<VkWriteDescriptorSet>(),
                        .dstSet = descriptorSets[i],
                        .dstBinding = dstBinding,
                        .dstArrayElement = static_cast<uint32_t>(slot),
                        // NOTE: 上面是 shader的信息。下面是传输的信息
                        .descriptorCount = 1,
                        .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
                        .pImageInfo =
                            &samplerInfos[slot], // 安全：imageInfos 生命周期远长于此处
                    });
                }
                device.updateDescriptorSets(static_cast<uint32_t>(writes.size()),
                                            writes.data(), 0, nullptr);
            }
        });

    return make_aggregate<"descriptorCtx", "descriptorSetLayout", "descriptorPool",
                          "descriptorSets", "uniformBuffers", "textureManager",
                          "samplerManager", "descriptorSetManager">(
        std::move(descriptorSetLayoutPtr), std::move(descriptorPoolPtr),
        std::move(descriptorSetsPtr), std::move(uniformBuffersPtr),
        std::move(textureManagerPtr), std::move(samplerManagerPtr),
        std::move(descriptorSetManager));
}
constexpr auto initFont(auto &hardwareCtx, auto &descriptorCtx)
{
    auto &device = *hardwareCtx.device.get();
    auto &GRAPHICS_AND_PRESENT = *hardwareCtx.queue.get();
    auto &commandPool = *hardwareCtx.commandPool.get();

    auto &textureManager = *descriptorCtx.textureManager.get();
    auto &samplerManager = *descriptorCtx.samplerManager.get();

    //diff: [test_dod12] start: 加载字符纹理
    auto pre = std::string{MSDF_OUTPUT_DIR};
    const std::string TEXTURE_PATH_0 = pre + "/english_atlas.png";
    const std::string JSON_PATH_0 = pre + "/english_atlas.json";
    const std::string FONT_PATH_0 = pre + "/english_atlas.ttf";

    const std::string TEXTURE_PATH_1 = pre + "/msyh_chinese.png";
    const std::string JSON_PATH_1 = pre + "/msyh_chinese.json";
    const std::string FONT_PATH_1 = pre + "/msyh_chinese.ttc";

    const std::string TEXTURE_PATH_2 = pre + "/emoji.png";
    const std::string JSON_PATH_2 = pre + "/emoji.json";
    const std::string FONT_PATH_2 = pre + "/emoji.ttf";

    const std::string TEXTURE_PATH_3 = pre + "/arial_all.png";
    const std::string JSON_PATH_3 = pre + "/arial_all.json";
    const std::string FONT_PATH_3 = pre + "/arial_all.ttf";

    const std::string TEXTURE_PATH_4 = pre + "/missing_char.png";
    const std::string JSON_PATH_4 = pre + "/missing_char.json";
    const std::string FONT_PATH_4 = pre + "/missing_char.ttf";

    // 添加字体
    auto loaderPtr = std::make_unique<font::freetype_loader>();
    auto &loader = *loaderPtr.get();
    auto factory = font::make_font_factory(
        [&device, &commandPool, &GRAPHICS_AND_PRESENT, &textureManager,
         &samplerManager](font::FontInfo &info) {
            mcs::vulkan::memory::create_texture create_font_texture{
                [](mcs::vulkan::memory::create_texture::image_info imageInfo)
                    -> mcs::vulkan::memory::create_texture::create_info {
                    return {
                        .imageType = VK_IMAGE_TYPE_2D,
                        .format =
                            VK_FORMAT_R8G8B8A8_UNORM, //diff: [test_dod14] msdf是距离场。这个格式更好
                        .extent = {.width = imageInfo.extent.width,
                                   .height = imageInfo.extent.height,
                                   .depth = 1},
                        .mipLevels = imageInfo.mipLevels,
                        .arrayLayers = 1,
                        .samples = VK_SAMPLE_COUNT_1_BIT,
                        .tiling = VK_IMAGE_TILING_OPTIMAL,
                        .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                                 VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                                 VK_IMAGE_USAGE_SAMPLED_BIT,
                        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
                },
                mcs::vulkan::memory::gen_memory_allocate_info(
                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
                [](VkImageCreateInfo imageCreateInfo, VkImage image)
                    -> mcs::vulkan::memory::create_texture::view_create_info {
                    return {.image = image,
                            .viewType = VK_IMAGE_VIEW_TYPE_2D,
                            .format = imageCreateInfo.format,
                            .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                                 .baseMipLevel = 0,
                                                 .levelCount = imageCreateInfo.mipLevels,
                                                 .baseArrayLayer = 0,
                                                 .layerCount = 1}};
                }};

            using stbi_image_type = mcs::vulkan::font::texture_info::stbi_image_type;
            using texture_bind_sampler = mcs::vulkan::font::texture_bind_sampler;
            const auto &registration = info.registration;
            if (std::holds_alternative<stbi_image_type>(
                    registration.texture_info.image_variant))
            {
                auto sampler_index = samplerManager.find_slot_by_name(
                    info.registration.type == font::FontType::eMSDF
                        ? font_linear_sampler_key
                        : font_nearest_neighbor_sampler_key);
                if (not sampler_index)
                    throw std::logic_error{"couldn't find a suitable sampler_index"};

                using image_type = stbi_image_type::type;
                const auto &imageInfo =
                    std::get<stbi_image_type>(registration.texture_info.image_variant);
                auto image =
                    image_type{imageInfo.image_path.data(), imageInfo.image_format};
                auto texWidth = image.width();
                auto texHeight = image.height();
                auto imageSize = image.size();

                for (auto texture_index :
                     textureManager.view_free_indexes() | std::views::take(1))
                {
                    // NOTE: update: bind
                    info.registration.texture_info.bind = texture_bind_sampler{
                        .texture_index = static_cast<uint32_t>(texture_index),
                        .sampler_index = static_cast<uint32_t>(*sampler_index)};

                    textureManager.use_slot(
                        texture_index,
                        create_font_texture.build(
                            device, commandPool, GRAPHICS_AND_PRESENT,
                            mcs::vulkan::memory::create_texture::image_info{
                                .extent = {.width = static_cast<uint32_t>(texWidth),
                                           .height = static_cast<uint32_t>(texHeight)},
                                .pixels =
                                    std::span<const uint8_t>{
                                        image.data(), static_cast<uint64_t>(imageSize)},
                                .mipLevels = 1}),
                        imageInfo.image_path);
                    using ManagerType = std::remove_cvref_t<decltype(textureManager)>;
                    using auto_free_slot_type = typename ManagerType::auto_free_slot_type;
                    return auto_free_slot_type{textureManager, texture_index};
                }
                throw std::logic_error{"couldn't find a suitable texture_index"};
            }
            throw std::logic_error{"check image_variant"};
        },
        *loader);

    using factoryType = decltype(factory);
    auto font_factoryPtr = std::make_unique<factoryType>(std::move(factory));
    auto &fontFactory = *font_factoryPtr.get();
    auto fontSelect = font::GenFontSelector{&fontFactory, "zh-CN"}.load(
        font::font_register::makeFontInfos(
            loader, //
            {
                font::font_registration{
                    .font_path = FONT_PATH_0,
                    .json_path = JSON_PATH_0,
                    .type = font::FontType::eMSDF,
                    .texture_info = {.bind = {}, //NOTE: lazy_bind
                                     .image_variant =
                                         font::texture_info::stbi_image_type{
                                             .image_format = STBI_rgb_alpha,
                                             .image_path = TEXTURE_PATH_0}}},
                font::font_registration{
                    .font_path = FONT_PATH_1,
                    .json_path = JSON_PATH_1,
                    .type = font::FontType::eMSDF,
                    .texture_info = {.bind = {},
                                     .image_variant =
                                         font::texture_info::stbi_image_type{
                                             .image_format = STBI_rgb_alpha,
                                             .image_path = TEXTURE_PATH_1}}},
                font::font_registration{
                    .font_path = FONT_PATH_2,
                    .json_path = JSON_PATH_2,
                    .type = font::FontType::eBITMAP,
                    .texture_info = {.bind = {},
                                     .image_variant =
                                         font::texture_info::stbi_image_type{
                                             .image_format = STBI_rgb_alpha,
                                             .image_path = TEXTURE_PATH_2}}},
                font::font_registration{
                    .font_path = FONT_PATH_3,
                    .json_path = JSON_PATH_3,
                    .type = font::FontType::eMSDF,
                    .texture_info = {.bind = {},
                                     .image_variant =
                                         font::texture_info::stbi_image_type{
                                             .image_format = STBI_rgb_alpha,
                                             .image_path = TEXTURE_PATH_3}}},
                font::font_registration{
                    .font_path = FONT_PATH_4,
                    .json_path = JSON_PATH_4,
                    .type = font::FontType::eMSDF,
                    .texture_info = {.bind = {},
                                     .image_variant =
                                         font::texture_info::stbi_image_type{
                                             .image_format = STBI_rgb_alpha,
                                             .image_path = TEXTURE_PATH_4}}},
            }));
    fontSelect.initNotdefFont();
    assert(fontSelect.notdefFont() != nullptr);

    return make_aggregate<"fontCtx", "loader", "fontFactory", "fontSelect">(
        std::move(loaderPtr), std::move(font_factoryPtr), std::move(fontSelect));
}
using HardwareCtx = decltype(init());
using DescriptorCtx = decltype(descriptorInit(std::declval<HardwareCtx &>()));
using FontCtx =
    decltype(initFont(std::declval<HardwareCtx &>(), std::declval<DescriptorCtx &>()));
using FontSelect = std::remove_cvref_t<decltype(std::declval<FontCtx>().fontSelect)>;

// ═══════════════════════════════════════════════════════════════════════
// 真实纹理：九宫格 / alpha mask / mipmap
//
//   和前两轮的“程序化近似”不同，这里真的建了纹理：
//     · 真的像素数据（3x3 九宫格图、径向 alpha 遮罩、高频棋盘）
//     · 真的 mip 链（create_texture 会用 vkCmdBlitImage 逐级生成）
//     · 真的注册进 bindless 数组 + 更新描述符
//   着色器只负责 UV 分区 / 采样 / textureLod。
// ═══════════════════════════════════════════════════════════════════════
// 特殊管线池：混合模式与模板裁剪都要真的换 VkPipeline
//   0=UI(over) 1=add 2=multiply 3=erase 4=maskA 5=maskB 6=clipped
struct ui_pipeline_ctx
{
    // 存 Pipeline（RAII 对象）而不是裸 VkPipeline：临时对象析构会销毁管线
    std::array<std::optional<mcs::vulkan::Pipeline>, 12> pipes{};
    // 必须在 device 销毁前显式清理：函数内 static 的析构晚于 device，
    // 否则退出时会报 N 条 "VkPipeline ... has not been destroyed"
    void reset() noexcept
    {
        for (auto &p : pipes)
            p.reset();
    }
};
// ═══════════════════════════════════════════════════════════════════════
// 文本 Unicode：一行 = HarfBuzz shape 出来的字形序列（视觉顺序）
//   drawFrame 是无捕获 lambda，数据只能走文件作用域静态
// ═══════════════════════════════════════════════════════════════════════
struct text_glyph
{
    glm::vec4 uv;    // uv_bounds
    glm::vec4 plane; // plane_bounds（1em 归一化）
    float advance{0.0F};
    uint32_t tex{0};
    uint32_t samp{0};
    uint32_t shaderFont{4}; // FONT_*：2=SDF 3=PSDF 4=MSDF 5=MTSDF 6=BITMAP
    float pxRange{0.0F};
    bool yDown{false}; // atlas yOrigin == "top"
};
struct text_line
{
    std::vector<text_glyph> glyphs;
};
inline std::unordered_map<char32_t, text_glyph> &uiAsciiGlyphs() noexcept
{
    static std::unordered_map<char32_t, text_glyph> glyphs;
    return glyphs;
}

inline std::array<text_line, 4> &uiUnicodeLines() noexcept
{
    static std::array<text_line, 4> lines;
    return lines;
}

// 几何路径用的顶点缓冲（CPU 侧 tessellation 结果）
ui_pipeline_ctx &uiPipelines()
{
    static ui_pipeline_ctx ctx;
    return ctx;
}

struct ui_texture_ctx
{
    uint32_t nineSlice{};
    uint32_t alphaMask{};
    uint32_t checker{};
    uint32_t photo{~0u}; // descriptorInit 里已加载的 "texture" 槽（槽 0 合法）
    uint32_t white{~0u}; // descriptorInit 里已加载的 1x1 白纹理
    uint32_t sampler{};
    VkExtent2D nineSliceExtent{};
    VkExtent2D alphaMaskExtent{};
};
ui_texture_ctx &uiTextures()
{
    static ui_texture_ctx ctx;
    return ctx;
}

// 3D 演示用的 mesh range（draw lambda 不能捕获局部变量，和 uiTextures 同款访问器）
struct ui_mesh_ctx
{
    mesh_data cube{};
    mesh_data sphere{};
};
ui_mesh_ctx &uiMeshes()
{
    static ui_mesh_ctx ctx;
    return ctx;
}

constexpr auto initUiTextures(const LogicalDevice &device, const CommandPool &pool,
                              const Queue &queue, uint32_t sampler_index,
                              auto &textureManager, auto &descriptorSetManager)
{
    auto &ctx = uiTextures();
    ctx.sampler = sampler_index;

    // 通用的“像素 → 纹理”构造：RGBA8、可采样、可生成 mip
    auto create_ui_texture = [&](VkExtent2D extent, uint32_t mipLevels,
                                 const std::vector<uint8_t> &pixels) -> uint32_t {
        mcs::vulkan::memory::create_texture builder{
            [](mcs::vulkan::memory::create_texture::image_info imageInfo)
                -> mcs::vulkan::memory::create_texture::create_info {
                return {.imageType = VK_IMAGE_TYPE_2D,
                        .format = VK_FORMAT_R8G8B8A8_UNORM,
                        .extent = {.width = imageInfo.extent.width,
                                   .height = imageInfo.extent.height,
                                   .depth = 1},
                        .mipLevels = imageInfo.mipLevels,
                        .arrayLayers = 1,
                        .samples = VK_SAMPLE_COUNT_1_BIT,
                        .tiling = VK_IMAGE_TILING_OPTIMAL,
                        .usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                                 VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                                 VK_IMAGE_USAGE_SAMPLED_BIT,
                        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
                        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};
            },
            mcs::vulkan::memory::gen_memory_allocate_info(
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
            [](VkImageCreateInfo imageCreateInfo,
               VkImage image) -> mcs::vulkan::memory::create_texture::view_create_info {
                return {.image = image,
                        .viewType = VK_IMAGE_VIEW_TYPE_2D,
                        .format = imageCreateInfo.format,
                        .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                             .baseMipLevel = 0,
                                             .levelCount = imageCreateInfo.mipLevels,
                                             .baseArrayLayer = 0,
                                             .layerCount = 1}};
            }};

        auto resource = builder.build(
            device, pool, queue,
            mcs::vulkan::memory::create_texture::image_info{
                .extent = extent,
                .pixels = std::span<const uint8_t>{pixels.data(), pixels.size()},
                .mipLevels = mipLevels});

        uint32_t texture_index = 0;
        for (auto i : textureManager.view_free_indexes())
        {
            texture_index = static_cast<uint32_t>(i);
            break;
        }
        textureManager.use_slot(texture_index, std::move(resource), "ui.texture");
        return texture_index;
    };

    // ── 1. 九宫格源图：96x96，3x3 分区 + 6px 边框 + 1px 分区线 ──────────
    {
        constexpr uint32_t S = 96;
        constexpr uint32_t CELL = S / 3;
        constexpr uint32_t BORDER = 6;
        static const uint8_t palette[9][3] = {
            {230, 60, 60},  {60, 200, 80},   {60, 110, 230},
            {230, 200, 60}, {240, 240, 240}, {60, 210, 210},
            {200, 80, 210}, {240, 140, 60},  {140, 140, 140}};
        std::vector<uint8_t> px(static_cast<std::size_t>(S) * S * 4u);
        for (uint32_t y = 0; y < S; ++y)
            for (uint32_t x = 0; x < S; ++x)
            {
                const uint32_t cell = (y / CELL) * 3u + (x / CELL);
                uint8_t r = palette[cell][0];
                uint8_t g = palette[cell][1];
                uint8_t b = palette[cell][2];
                // 外框 + 分区线：这两类像素在拉伸时必须保持原宽度
                const bool frame =
                    x < BORDER || y < BORDER || x + BORDER >= S || y + BORDER >= S;
                const bool line = (x % CELL) < 1u || (y % CELL) < 1u;
                if (frame)
                {
                    r = static_cast<uint8_t>(r / 3);
                    g = static_cast<uint8_t>(g / 3);
                    b = static_cast<uint8_t>(b / 3);
                }
                else if (line)
                {
                    r = static_cast<uint8_t>(r / 2 + 60);
                    g = static_cast<uint8_t>(g / 2 + 60);
                    b = static_cast<uint8_t>(b / 2 + 60);
                }
                const std::size_t o = (static_cast<std::size_t>(y) * S + x) * 4u;
                px[o + 0] = r;
                px[o + 1] = g;
                px[o + 2] = b;
                px[o + 3] = 255;
            }
        ctx.nineSliceExtent = {S, S};
        ctx.nineSlice = create_ui_texture({S, S}, 1, px);
    }

    // ── 2. alpha 遮罩：128x128，径向渐变 + 一圈环 ──────────────────────
    {
        constexpr uint32_t S = 128;
        std::vector<uint8_t> px(static_cast<std::size_t>(S) * S * 4u);
        for (uint32_t y = 0; y < S; ++y)
            for (uint32_t x = 0; x < S; ++x)
            {
                const float fx = (static_cast<float>(x) + 0.5F) / S * 2.0F - 1.0F;
                const float fy = (static_cast<float>(y) + 0.5F) / S * 2.0F - 1.0F;
                const float r = std::sqrt(fx * fx + fy * fy);
                const float disc = glm::clamp((0.85F - r) / 0.12F, 0.0F, 1.0F);
                const float ring =
                    glm::clamp(1.0F - std::abs(r - 0.62F) / 0.05F, 0.0F, 1.0F);
                const float a = std::max(disc, ring * 0.9F);
                const std::size_t o = (static_cast<std::size_t>(y) * S + x) * 4u;
                px[o + 0] = 255;
                px[o + 1] = 255;
                px[o + 2] = 255;
                px[o + 3] = static_cast<uint8_t>(a * 255.0F);
            }
        ctx.alphaMaskExtent = {S, S};
        ctx.alphaMask = create_ui_texture({S, S}, 1, px);
    }

    // ── 3. 棋盘：256x256、8px 格，带完整 mip 链（8 级）─────────────────
    {
        constexpr uint32_t S = 256;
        constexpr uint32_t CELL = 8;
        constexpr uint32_t MIPS = 8; // 256 -> 1
        std::vector<uint8_t> px(static_cast<std::size_t>(S) * S * 4u);
        for (uint32_t y = 0; y < S; ++y)
            for (uint32_t x = 0; x < S; ++x)
            {
                const bool on = ((x / CELL) + (y / CELL)) % 2u == 0u;
                const uint8_t v = on ? 235 : 40;
                const std::size_t o = (static_cast<std::size_t>(y) * S + x) * 4u;
                px[o + 0] = v;
                px[o + 1] = v;
                px[o + 2] = v;
                px[o + 3] = 255;
            }
        ctx.checker = create_ui_texture({S, S}, MIPS, px);
    }

    // ── 4. 复用 descriptorInit 已加载的 "texture"（textures/texture.jpg，带 mip）
    if (auto slot = textureManager.find_slot_by_name("texture"))
        ctx.photo = *slot;
    if (auto slot = textureManager.find_slot_by_name("white"))
        ctx.white = *slot;

    descriptorSetManager.update_texture(textureManager.view_used_indexes());
}

struct mesh_manager
{
    std::vector<Vertex> allVertices;
    std::vector<uint32_t> allIndices;
    std::unordered_map<std::string, mesh_data> meshMap;

    constexpr void addMesh(const std::string &name, const std::span<const Vertex> &verts,
                           const std::span<const uint32_t> &indices)
    {
        assert(not name.empty());
        assert(not verts.empty());
        assert(not indices.empty());
        assert(not meshMap.contains(name));
        uint32_t vOff = static_cast<uint32_t>(allVertices.size());
        uint32_t iOff = static_cast<uint32_t>(allIndices.size());
        allVertices.insert(allVertices.end(), verts.begin(), verts.end());
        allIndices.insert(allIndices.end(), indices.begin(), indices.end());
        meshMap[name] = {static_cast<uint32_t>(verts.size()), vOff, iOff,
                         static_cast<uint32_t>(indices.size())};
    }
};

// NOTE: 考虑放到一个命名空间或等区域统一处理
constexpr std::array<Vertex, 4> quadVerts = {
    Vertex{{-0.5f, -0.5f, 0.0f}, {0.0f, 0.0f}}, // 左上
    Vertex{{0.5f, -0.5f, 0.0f}, {1.0f, 0.0f}},  // 右上
    Vertex{{0.5f, 0.5f, 0.0f}, {1.0f, 1.0f}},   // 右下
    Vertex{{-0.5f, 0.5f, 0.0f}, {0.0f, 1.0f}}   // 左下
};
constexpr auto quadIdx =
    std::array<uint32_t, command::recorder_config::index_count>{0, 1, 2, 0, 2, 3};
constexpr auto initMeshManager()
{
    mesh_manager m;
    m.addMesh("quad", std::span{quadVerts}, std::span{quadIdx});

    // 单位立方体：6 面 × 4 顶点，pos + uv；验证“任意 mesh + 相机槽”的最小几何
    std::array<Vertex, 24> cubeVerts = {
        // +Z
        Vertex{{-0.5F, -0.5F, 0.5F}, {0.0F, 1.0F}},
        Vertex{{0.5F, -0.5F, 0.5F}, {1.0F, 1.0F}},
        Vertex{{0.5F, 0.5F, 0.5F}, {1.0F, 0.0F}},
        Vertex{{-0.5F, 0.5F, 0.5F}, {0.0F, 0.0F}},
        // -Z
        Vertex{{0.5F, -0.5F, -0.5F}, {0.0F, 1.0F}},
        Vertex{{-0.5F, -0.5F, -0.5F}, {1.0F, 1.0F}},
        Vertex{{-0.5F, 0.5F, -0.5F}, {1.0F, 0.0F}},
        Vertex{{0.5F, 0.5F, -0.5F}, {0.0F, 0.0F}},
        // +X
        Vertex{{0.5F, -0.5F, 0.5F}, {0.0F, 1.0F}},
        Vertex{{0.5F, -0.5F, -0.5F}, {1.0F, 1.0F}},
        Vertex{{0.5F, 0.5F, -0.5F}, {1.0F, 0.0F}},
        Vertex{{0.5F, 0.5F, 0.5F}, {0.0F, 0.0F}},
        // -X
        Vertex{{-0.5F, -0.5F, -0.5F}, {0.0F, 1.0F}},
        Vertex{{-0.5F, -0.5F, 0.5F}, {1.0F, 1.0F}},
        Vertex{{-0.5F, 0.5F, 0.5F}, {1.0F, 0.0F}},
        Vertex{{-0.5F, 0.5F, -0.5F}, {0.0F, 0.0F}},
        // +Y
        Vertex{{-0.5F, 0.5F, 0.5F}, {0.0F, 0.0F}},
        Vertex{{0.5F, 0.5F, 0.5F}, {1.0F, 0.0F}},
        Vertex{{0.5F, 0.5F, -0.5F}, {1.0F, 1.0F}},
        Vertex{{-0.5F, 0.5F, -0.5F}, {0.0F, 1.0F}},
        // -Y
        Vertex{{-0.5F, -0.5F, -0.5F}, {0.0F, 0.0F}},
        Vertex{{0.5F, -0.5F, -0.5F}, {1.0F, 0.0F}},
        Vertex{{0.5F, -0.5F, 0.5F}, {1.0F, 1.0F}},
        Vertex{{-0.5F, -0.5F, 0.5F}, {0.0F, 1.0F}},
    };
    const std::array<glm::vec3, 6> faceNormals = {
        glm::vec3{0, 0, 1},  glm::vec3{0, 0, -1}, glm::vec3{1, 0, 0},
        glm::vec3{-1, 0, 0}, glm::vec3{0, 1, 0},  glm::vec3{0, -1, 0}};
    for (std::size_t i = 0; i < cubeVerts.size(); ++i)
        cubeVerts[i].normal = faceNormals[i / 4];
    std::array<uint32_t, 36> cubeIdx{};
    for (uint32_t f = 0; f < 6; ++f)
    {
        const uint32_t b = f * 4;
        cubeIdx[f * 6 + 0] = b;
        cubeIdx[f * 6 + 1] = b + 1;
        cubeIdx[f * 6 + 2] = b + 2;
        cubeIdx[f * 6 + 3] = b;
        cubeIdx[f * 6 + 4] = b + 2;
        cubeIdx[f * 6 + 5] = b + 3;
    }
    m.addMesh("cube", std::span{cubeVerts}, std::span{cubeIdx});

    // 程序化 UV 球：光源 gizmo 用
    constexpr int kStacks = 8;
    constexpr int kSlices = 16;
    std::vector<Vertex> sphereVerts;
    std::vector<uint32_t> sphereIdx;
    for (int i = 0; i <= kStacks; ++i)
    {
        const float phi = 3.14159265F * static_cast<float>(i) / kStacks;
        for (int j = 0; j <= kSlices; ++j)
        {
            const float theta = 6.2831853F * static_cast<float>(j) / kSlices;
            const glm::vec3 n{glm::sin(phi) * glm::cos(theta), glm::cos(phi),
                              glm::sin(phi) * glm::sin(theta)};
            sphereVerts.push_back(
                Vertex{n * 0.5F,
                       {static_cast<float>(j) / kSlices, static_cast<float>(i) / kStacks},
                       n});
        }
    }
    for (int i = 0; i < kStacks; ++i)
        for (int j = 0; j < kSlices; ++j)
        {
            const uint32_t a = static_cast<uint32_t>(i * (kSlices + 1) + j);
            const uint32_t b = a + static_cast<uint32_t>(kSlices + 1);
            sphereIdx.insert(sphereIdx.end(), {a, b, a + 1, a + 1, b, b + 1});
        }
    m.addMesh("sphere", std::span{sphereVerts}, std::span{sphereIdx});
    return m;
}

constexpr auto run_text_pipeline(auto &fontSelect, const auto *rawText,
                                 std::string_view langBcp47, bool ltr = true)
{
    constexpr auto ltr_value = 0; // NOLINT
    constexpr auto rtl_value = 1; // NOLINT
    namespace font_ns = mcs::vulkan::font;

    auto norm = font_ns::utf8proc::normalize(rawText);
    const std::vector<uint32_t> &codepoints = norm.codepoints;
    font_ns::utf8proc::print_normalized(norm, rawText);

    auto analyze_result = font_ns::bidi::analyze(codepoints, ltr ? ltr_value : rtl_value);
    font_ns::bidi::print_bidi_result(codepoints, analyze_result);

    auto test_text_runs = font_ns::assign_fonts(analyze_result, fontSelect);
    font_ns::print_text_runs(test_text_runs);

    auto test_shape_result = font_ns::harfbuzz::shape(
        analyze_result.mirrored_codepoints, test_text_runs, fontSelect.notdefFont());
    font_ns::harfbuzz::print_shape_result(analyze_result.mirrored_codepoints,
                                          test_shape_result);

    auto break_result = font_ns::libunibreak::analyze_line_breaks(
        analyze_result.mirrored_codepoints, langBcp47);
    font_ns::libunibreak::print_break_result(break_result,
                                             analyze_result.mirrored_codepoints);
    return make_aggregate<"text_pipeline_result", "codepoints", "shape_result",
                          "break_result">(std::move(analyze_result.mirrored_codepoints),
                                          std::move(test_shape_result),
                                          std::move(break_result));
}

constexpr auto initPipeline(auto &hardwareCtx, auto &descriptorCtx)
{
    auto &physical_device = *hardwareCtx.physicalDevice.get();
    auto &device = *hardwareCtx.device.get();

    auto &swapchainBuild = hardwareCtx.swapchainBuild;
    auto &swapchain = hardwareCtx.swapchain;

    auto &descriptorSetLayout = *descriptorCtx.descriptorSetLayout.get();

    auto depthResourcesBuild = mcs::vulkan::memory::build_simple_resource(
        {.imageType = VK_IMAGE_TYPE_2D,
         .format = mcs::vulkan::memory::create_resources::findSupportedFormat(
             physical_device,
             std::array<VkFormat, 3>{VkFormat::VK_FORMAT_D32_SFLOAT_S8_UINT,
                                     VkFormat::VK_FORMAT_D24_UNORM_S8_UINT,
                                     VkFormat::VK_FORMAT_D32_SFLOAT},
             VkImageTiling::VK_IMAGE_TILING_OPTIMAL,
             VkFormatFeatureFlagBits::VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT),
         .extent = {.width = swapchain.refImageExtent().width,
                    .height = swapchain.refImageExtent().height,
                    .depth = 1},
         .mipLevels = 1,
         .arrayLayers = 1,
         .samples = physical_device.getMaxUsableSampleCount(),
         .tiling = VK_IMAGE_TILING_OPTIMAL,
         .usage = VkImageUsageFlagBits::VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
         .sharingMode = VkSharingMode::VK_SHARING_MODE_EXCLUSIVE,
         .initialLayout = VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED},
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        [](VkImageCreateInfo imageCreateInfo, VkImage image) noexcept
            -> mcs::vulkan::memory::create_image::view_create_info {
            // 纯深度格式没有模板分量，aspectMask 只能是 DEPTH
            const bool stencil = imageCreateInfo.format == VK_FORMAT_D32_SFLOAT_S8_UINT ||
                                 imageCreateInfo.format == VK_FORMAT_D24_UNORM_S8_UINT ||
                                 imageCreateInfo.format == VK_FORMAT_D16_UNORM_S8_UINT ||
                                 imageCreateInfo.format == VK_FORMAT_S8_UINT;
            return {.image = image,
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = imageCreateInfo.format,
                    .subresourceRange = {.aspectMask = static_cast<VkImageAspectFlags>(
                                             stencil ? (VK_IMAGE_ASPECT_DEPTH_BIT |
                                                        VK_IMAGE_ASPECT_STENCIL_BIT)
                                                     : VK_IMAGE_ASPECT_DEPTH_BIT),
                                         .baseMipLevel = 0,
                                         .levelCount = 1,
                                         .baseArrayLayer = 0,
                                         .layerCount = 1}};
        });
    auto depthResource = depthResourcesBuild.build(device);
    const auto &depthFormat_ref = depthResourcesBuild.refCreateInfoFormat();
    std::cout << "depthResource hasStencilComponent: "
              << depthResourcesBuild.hasStencilComponent() << '\n';

    auto msaaResourcesBuild = mcs::vulkan::memory::build_simple_resource(
        {.imageType = VK_IMAGE_TYPE_2D,
         .format = swapchainBuild.refImageFormat(),
         .extent = {.width = swapchain.refImageExtent().width,
                    .height = swapchain.refImageExtent().height,
                    .depth = 1},
         .mipLevels = 1,
         .arrayLayers = 1,
         .samples = physical_device.getMaxUsableSampleCount(),
         .tiling = VK_IMAGE_TILING_OPTIMAL,
         .usage = VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT |
                  VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
         .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
         .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED},
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        [](VkImageCreateInfo imageCreateInfo, VkImage image) noexcept
            -> mcs::vulkan::memory::create_image::view_create_info {
            return {.image = image,
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = imageCreateInfo.format,
                    .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                         .baseMipLevel = 0,
                                         .levelCount = 1,
                                         .baseArrayLayer = 0,
                                         .layerCount = 1}};
        });
    auto msaaResource = msaaResourcesBuild.build(device);
    auto swapchainAttachments =
        make_aggregate<"swapchainAttachments", "depthResourcesBuild", "depthResource",
                       "msaaResourcesBuild", "msaaResource">(
            std::move(depthResourcesBuild), std::move(depthResource),
            std::move(msaaResourcesBuild), std::move(msaaResource));

    // ========== 拾取资源 =========
    auto pickResourcesBuild = mcs::vulkan::memory::build_simple_resource(
        {.imageType = VK_IMAGE_TYPE_2D,
         .format =
             VK_FORMAT_R32G32B32A32_UINT, // ABI v19: 128 位 = 一个原样搬运的 hover_data
         .extent = {.width = WIDTH, .height = HEIGHT, .depth = 1},
         .mipLevels = 1,
         .arrayLayers = 1,
         .samples = physical_device.getMaxUsableSampleCount(), //NOTE: 和主管线一样
         .tiling = VK_IMAGE_TILING_OPTIMAL,
         .usage =
             VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT //diff: [test_indirectdraw_no_pick] 没有任何代码从 pickingImage 进行拷贝或读取，因此 TRANSFER_SRC_BIT 完全没有必要
         // | VK_IMAGE_USAGE_TRANSFER_SRC_BIT
         ,
         .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
         .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED},
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        [](VkImageCreateInfo imageCreateInfo, VkImage image) noexcept
            -> mcs::vulkan::memory::create_image::view_create_info {
            return {.image = image,
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = imageCreateInfo.format,
                    .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                         .baseMipLevel = 0,
                                         .levelCount = 1,
                                         .baseArrayLayer = 0,
                                         .layerCount = 1}};
        });
    auto pickResource = pickResourcesBuild.build(device);

    auto resolveResourcesBuild = mcs::vulkan::memory::build_simple_resource(
        {.imageType = pickResourcesBuild.refCreateInfo().imageType,
         .format = pickResourcesBuild.refCreateInfo().format,
         .extent = pickResourcesBuild.refCreateInfo().extent,
         .mipLevels = pickResourcesBuild.refCreateInfo().mipLevels,
         .arrayLayers = pickResourcesBuild.refCreateInfo().arrayLayers,
         .samples = VK_SAMPLE_COUNT_1_BIT,
         .tiling = pickResourcesBuild.refCreateInfo().tiling,
         .usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT |   // 作为 resolve 目标
                  VK_IMAGE_USAGE_TRANSFER_SRC_BIT |   // 用于复制像素到缓冲区
                  VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT // ← 必须！
         ,
         .sharingMode = pickResourcesBuild.refCreateInfo().sharingMode,
         .initialLayout = pickResourcesBuild.refCreateInfo().initialLayout},
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        [](VkImageCreateInfo imageCreateInfo, VkImage image) noexcept
            -> mcs::vulkan::memory::create_image::view_create_info {
            return {.image = image,
                    .viewType = VK_IMAGE_VIEW_TYPE_2D,
                    .format = imageCreateInfo.format,
                    .subresourceRange = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                         .baseMipLevel = 0,
                                         .levelCount = 1,
                                         .baseArrayLayer = 0,
                                         .layerCount = 1}};
        });
    auto resolveResource = resolveResourcesBuild.build(device);
    std::array<mcs::vulkan::memory::auto_map_buffer, MAX_FRAMES_IN_FLIGHT> pickingFrames;
    for (auto &pf : pickingFrames)
    {
        constexpr auto BUFFER_SIZE =
            sizeof(shader_data::hover_data); // 16B = 一个 4×u32 texel
        pf = mcs::vulkan::memory::auto_map_buffer(
            mcs::vulkan::memory::create_simple_buffer(
                device,
                {.size = BUFFER_SIZE,
                 .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                 .sharingMode = VK_SHARING_MODE_EXCLUSIVE},
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                    VK_MEMORY_PROPERTY_HOST_COHERENT_BIT),
            BUFFER_SIZE);
    }
    pick_mouse pickMouse;
    auto pickingAttachments =
        make_aggregate<"pickingAttachments", "pickResourcesBuild", "pickResource",
                       "resolveResourcesBuild", "resolveResource", "pickingFrames",
                       "pickMouse">(
            std::move(pickResourcesBuild), std::move(pickResource),
            std::move(resolveResourcesBuild), std::move(resolveResource),
            std::move(pickingFrames), std::move(pickMouse));

    auto pipelineLayout =
        create_pipeline_layout{}
            .setCreateInfo(
                {.setLayouts = {*descriptorSetLayout},
                 // diff: [test_dod8] 推送常量传说地址更快，没有绑定的开销？
                 .pushConstantRanges = {{.stageFlags =
                                             command::recorder_config::push_stages,
                                         .offset = 0,
                                         .size = sizeof(PushData)}}})
            .build(device);

    using stage_info = create_graphics_pipeline::stage_info;
    // 定义两个颜色附件格式
    std::array<VkFormat, 2> mainColorFormats = {
        swapchainBuild.refImageFormat(), // location 0 (swapchain)
        VK_FORMAT_R32G32B32A32_UINT      // location 1 (picking)
    };

    /*
    管线名	                深度测试	    深度写入	混合(att0)	        典型用途
    pipelineOpaque3D	    ON (LESS)	    ON	        OFF	            不透明3D物体
    pipelineTransparent3D	ON (LESS)	    OFF	        ON	            半透明3D物体
    pipelineOpaqueUI	    OFF	            OFF	        OFF	            不透明UI（矩形、文字）
    pipelineTransparentUI	OFF	            OFF	        ON	            半透明UI（毛玻璃、淡入淡出）
    */
    auto makePipeline = [&](const VkBool32 depthTest, const VkBool32 depthWrite,
                            VkBool32 blendEnable) {
        return create_graphics_pipeline{}
            .setCreateInfo(
                {.pNext = make_pNext(structure_chain<VkPipelineRenderingCreateInfo>{
                     {//diff: [test_indirectdraw_no_pick] start
                      .colorAttachmentCount =
                          static_cast<uint32_t>(mainColorFormats.size()),
                      .pColorAttachmentFormats = mainColorFormats.data(),
                      //diff: [test_indirectdraw_no_pick] end
                      .depthAttachmentFormat = depthFormat_ref,
                      // 深度格式带模板分量时，管线必须同时声明 stencil 格式，
                      // 否则 VkRenderingInfo::pStencilAttachment 会触发 VUID-08917
                      .stencilAttachmentFormat = depthResourcesBuild.hasStencilComponent()
                                                     ? depthFormat_ref
                                                     : VK_FORMAT_UNDEFINED}}),
                 .stages = create_graphics_pipeline::makeStages(
                     stage_info{.stage = VK_SHADER_STAGE_VERTEX_BIT,
                                .filePath = VERT_SHADER_PATH,
                                .pName = "main"},
                     stage_info{.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
                                .filePath = FRAG_SHADER_PATH,
                                .pName = "main"}),
                 .vertexInputState = {},
                 .inputAssemblyState = {.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
                                        .primitiveRestartEnable = VK_FALSE},
                 .tessellationState = {},
                 .viewportState = {.viewports = {VkViewport{}}, .scissors = {VkRect2D{}}},
                 .rasterizationState = {.depthClampEnable = VK_FALSE,
                                        .rasterizerDiscardEnable = VK_FALSE,
                                        .polygonMode = VK_POLYGON_MODE_FILL,
                                        .cullMode = VK_CULL_MODE_NONE,
                                        .frontFace = VK_FRONT_FACE_CLOCKWISE,
                                        .depthBiasEnable = VK_FALSE,
                                        .lineWidth = 1.0F},
                 .multisampleState =
                     {
                         .rasterizationSamples =
                             physical_device.getMaxUsableSampleCount(),
                         .sampleShadingEnable = VK_FALSE,
                         .minSampleShading = 1.0F,
                         .sampleMask = {},
                         .alphaToCoverageEnable = VK_FALSE,
                         .alphaToOneEnable = VK_FALSE,
                     },
                 // 深度/模板状态: 片段着色器之后的固定操作. 控制丢弃片元
                 .depthStencilState = {.depthTestEnable = depthTest,
                                       .depthWriteEnable = depthWrite,
                                       .depthCompareOp = VK_COMPARE_OP_LESS,
                                       .depthBoundsTestEnable = VK_FALSE,
                                       .stencilTestEnable = VK_FALSE,
                                       .front = {},
                                       .back = {},
                                       .minDepthBounds = 0.0F,
                                       .maxDepthBounds = 1.0F},
                 // 颜色混合: 片段着色器之后的固定操作,控制画面颜色
                 .colorBlendState =
                     {.logicOpEnable = VK_FALSE,
                      .logicOp = VkLogicOp::VK_LOGIC_OP_COPY,
                      .attachments =
                          {
                              //附件0
                              {
                                  //diff: [test_dod12] start: 附件 0 – 开启混合，支持 MSDF 与普通纹理混合
                                  .blendEnable = blendEnable,
                                  .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
                                  .dstColorBlendFactor =
                                      VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                                  .colorBlendOp = VK_BLEND_OP_ADD,
                                  .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                                  .dstAlphaBlendFactor =
                                      VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                                  .alphaBlendOp = VK_BLEND_OP_ADD,
                                  .colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
                                                    VK_COLOR_COMPONENT_G_BIT |
                                                    VK_COLOR_COMPONENT_B_BIT |
                                                    VK_COLOR_COMPONENT_A_BIT,
                                  //diff: [test_dod12] end
                              },
                              //diff: [test_indirectdraw_no_pick] start
                              {
                                  // location 1 (拾取：ABI v19 原样输出 hover_data，无任何派生)
                                  .blendEnable = VK_FALSE,
                                  .colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
                                                    VK_COLOR_COMPONENT_G_BIT |
                                                    VK_COLOR_COMPONENT_B_BIT |
                                                    VK_COLOR_COMPONENT_A_BIT,
                              },
                              //diff: [test_indirectdraw_no_pick] end
                          }},
                 .dynamicState = {.dynamicStates =
                                      {
                                          VK_DYNAMIC_STATE_VIEWPORT,
                                          VK_DYNAMIC_STATE_SCISSOR,
                                          // ext 动态状态：blend / A2C / stencil
                                          VK_DYNAMIC_STATE_STENCIL_REFERENCE,
                                          VK_DYNAMIC_STATE_STENCIL_TEST_ENABLE,
                                          VK_DYNAMIC_STATE_STENCIL_OP,
                                          VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
                                          VK_DYNAMIC_STATE_STENCIL_WRITE_MASK,
                                          VK_DYNAMIC_STATE_COLOR_BLEND_ENABLE_EXT,
                                          VK_DYNAMIC_STATE_COLOR_BLEND_EQUATION_EXT,
                                          VK_DYNAMIC_STATE_COLOR_WRITE_MASK_EXT,
                                          VK_DYNAMIC_STATE_ALPHA_TO_COVERAGE_ENABLE_EXT,
                                      }},
                 .layout = *pipelineLayout})
            .build(device);
    };
    // 离屏层管线：只有一张颜色附件（离屏图像），无深度/无拾取
    auto makeLayerPipeline = [&]() {
        std::array<VkFormat, 1> layerColorFormats = {swapchainBuild.refImageFormat()};
        return create_graphics_pipeline{}
            .setCreateInfo(
                {.pNext = make_pNext(structure_chain<VkPipelineRenderingCreateInfo>{
                     {.colorAttachmentCount = 1,
                      .pColorAttachmentFormats = layerColorFormats.data(),
                      .depthAttachmentFormat = VK_FORMAT_UNDEFINED,
                      .stencilAttachmentFormat = VK_FORMAT_UNDEFINED}}),
                 .stages = create_graphics_pipeline::makeStages(
                     stage_info{.stage = VK_SHADER_STAGE_VERTEX_BIT,
                                .filePath = VERT_SHADER_PATH,
                                .pName = "main"},
                     stage_info{.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
                                .filePath = FRAG_SHADER_PATH,
                                .pName = "main"}),
                 .vertexInputState = {},
                 .inputAssemblyState = {.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
                                        .primitiveRestartEnable = VK_FALSE},
                 .tessellationState = {},
                 .viewportState = {.viewports = {VkViewport{}}, .scissors = {VkRect2D{}}},
                 .rasterizationState = {.depthClampEnable = VK_FALSE,
                                        .rasterizerDiscardEnable = VK_FALSE,
                                        .polygonMode = VK_POLYGON_MODE_FILL,
                                        .cullMode = VK_CULL_MODE_NONE,
                                        .frontFace = VK_FRONT_FACE_CLOCKWISE,
                                        .depthBiasEnable = VK_FALSE,
                                        .lineWidth = 1.0F},
                 .multisampleState = {.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
                                      .sampleShadingEnable = VK_FALSE,
                                      .minSampleShading = 1.0F,
                                      .sampleMask = {},
                                      .alphaToCoverageEnable = VK_FALSE,
                                      .alphaToOneEnable = VK_FALSE},
                 .depthStencilState = {.depthTestEnable = VK_FALSE,
                                       .depthWriteEnable = VK_FALSE,
                                       .depthCompareOp = VK_COMPARE_OP_ALWAYS,
                                       .depthBoundsTestEnable = VK_FALSE,
                                       .stencilTestEnable = VK_FALSE,
                                       .front = {},
                                       .back = {},
                                       .minDepthBounds = 0.0F,
                                       .maxDepthBounds = 1.0F},
                 .colorBlendState =
                     {.logicOpEnable = VK_FALSE,
                      .logicOp = VkLogicOp::VK_LOGIC_OP_COPY,
                      .attachments =
                          {{.blendEnable = VK_TRUE,
                            .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
                            .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                            .colorBlendOp = VK_BLEND_OP_ADD,
                            .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                            .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                            .alphaBlendOp = VK_BLEND_OP_ADD,
                            .colorWriteMask =
                                VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT}}},
                 .dynamicState = {.dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT,
                                                    VK_DYNAMIC_STATE_SCISSOR}},
                 .layout = *pipelineLayout})
            .build(device);
    };
    auto pipelineUILayer = makeLayerPipeline();

    // 通用管线工厂：混合 / 模板 / 颜色写掩码 都可配
    auto makePipelineEx = [&](VkPipelineColorBlendAttachmentState blendAttachment,
                              VkBool32 stencilEnable, VkStencilOpState stencilOp,
                              VkColorComponentFlags colorWrite,
                              const char *vsEntry = "main") {
        const VkPipelineColorBlendAttachmentState pickAttachmentState{
            .blendEnable = VK_FALSE,
            .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                              VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT};
        return create_graphics_pipeline{}
            .setCreateInfo(
                {.pNext = make_pNext(structure_chain<VkPipelineRenderingCreateInfo>{
                     {.colorAttachmentCount =
                          static_cast<uint32_t>(mainColorFormats.size()),
                      .pColorAttachmentFormats = mainColorFormats.data(),
                      .depthAttachmentFormat = depthFormat_ref,
                      .stencilAttachmentFormat = depthResourcesBuild.hasStencilComponent()
                                                     ? depthFormat_ref
                                                     : VK_FORMAT_UNDEFINED}}),
                 .stages = create_graphics_pipeline::makeStages(
                     stage_info{.stage = VK_SHADER_STAGE_VERTEX_BIT,
                                .filePath = VERT_SHADER_PATH,
                                .pName = vsEntry},
                     stage_info{.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
                                .filePath = FRAG_SHADER_PATH,
                                .pName = "main"}),
                 .vertexInputState = {},
                 .inputAssemblyState = {.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
                                        .primitiveRestartEnable = VK_FALSE},
                 .tessellationState = {},
                 .viewportState = {.viewports = {VkViewport{}}, .scissors = {VkRect2D{}}},
                 .rasterizationState = {.depthClampEnable = VK_FALSE,
                                        .rasterizerDiscardEnable = VK_FALSE,
                                        .polygonMode = VK_POLYGON_MODE_FILL,
                                        .cullMode = VK_CULL_MODE_NONE,
                                        .frontFace = VK_FRONT_FACE_CLOCKWISE,
                                        .depthBiasEnable = VK_FALSE,
                                        .lineWidth = 1.0F},
                 .multisampleState = {.rasterizationSamples =
                                          physical_device.getMaxUsableSampleCount(),
                                      .sampleShadingEnable = VK_FALSE,
                                      .minSampleShading = 1.0F,
                                      .sampleMask = {},
                                      .alphaToCoverageEnable = VK_FALSE,
                                      .alphaToOneEnable = VK_FALSE},
                 .depthStencilState = {.depthTestEnable = VK_FALSE,
                                       .depthWriteEnable = VK_FALSE,
                                       .depthCompareOp = VK_COMPARE_OP_ALWAYS,
                                       .depthBoundsTestEnable = VK_FALSE,
                                       .stencilTestEnable = stencilEnable,
                                       .front = stencilOp,
                                       .back = stencilOp,
                                       .minDepthBounds = 0.0F,
                                       .maxDepthBounds = 1.0F},
                 .colorBlendState = {.logicOpEnable = VK_FALSE,
                                     .logicOp = VkLogicOp::VK_LOGIC_OP_COPY,
                                     .attachments = {blendAttachment,
                                                     pickAttachmentState}},
                 .dynamicState = {.dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT,
                                                    VK_DYNAMIC_STATE_SCISSOR,
                                                    VK_DYNAMIC_STATE_STENCIL_REFERENCE}},
                 .layout = *pipelineLayout})
            .build(device);
    };

    const auto blendOver = VkPipelineColorBlendAttachmentState{
        .blendEnable = VK_TRUE,
        .srcColorBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .colorBlendOp = VK_BLEND_OP_ADD,
        .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
        .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
        .alphaBlendOp = VK_BLEND_OP_ADD,
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT};
    auto blendWith = [&](VkBlendFactor src, VkBlendFactor dst) {
        auto a = blendOver;
        a.srcColorBlendFactor = src;
        a.dstColorBlendFactor = dst;
        return a;
    };
    const auto noColorWrite =
        VkPipelineColorBlendAttachmentState{.blendEnable = VK_FALSE, .colorWriteMask = 0};
    const auto stencilAlwaysIncr =
        VkStencilOpState{.failOp = VK_STENCIL_OP_KEEP,
                         .passOp = VK_STENCIL_OP_INCREMENT_AND_CLAMP,
                         .depthFailOp = VK_STENCIL_OP_KEEP,
                         .compareOp = VK_COMPARE_OP_ALWAYS,
                         .compareMask = 0xFF,
                         .writeMask = 0xFF,
                         .reference = 0};
    auto stencilEqualIncr = stencilAlwaysIncr;
    stencilEqualIncr.compareOp = VK_COMPARE_OP_EQUAL;
    auto stencilEqualKeep = stencilAlwaysIncr;
    stencilEqualKeep.compareOp = VK_COMPARE_OP_EQUAL;
    stencilEqualKeep.passOp = VK_STENCIL_OP_KEEP;
    stencilEqualKeep.writeMask = 0x00;

    uiPipelines().pipes[1] =
        makePipelineEx(blendWith(VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE), VK_FALSE,
                       stencilAlwaysIncr, 0);
    uiPipelines().pipes[2] =
        makePipelineEx(blendWith(VK_BLEND_FACTOR_DST_COLOR, VK_BLEND_FACTOR_ZERO),
                       VK_FALSE, stencilAlwaysIncr, 0);
    uiPipelines().pipes[3] = makePipelineEx(
        blendWith(VK_BLEND_FACTOR_ZERO, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA), VK_FALSE,
        stencilAlwaysIncr, 0);
    uiPipelines().pipes[4] = makePipelineEx(noColorWrite, VK_TRUE, stencilAlwaysIncr, 0);
    uiPipelines().pipes[5] = makePipelineEx(noColorWrite, VK_TRUE, stencilEqualIncr, 0);
    // 几何管线：模板 INVERT（even-odd 奇偶计数）；多边形顶点由推送常量传入
    {
        auto stencilInvert = stencilAlwaysIncr;
        stencilInvert.passOp = VK_STENCIL_OP_INVERT;
        uiPipelines().pipes[7] = makePipelineEx(noColorWrite, VK_TRUE, stencilInvert, 0);
        // 8 = 路径描边：写颜色、不测模板（覆盖率由片元解析算）
        uiPipelines().pipes[8] =
            makePipelineEx(blendOver, VK_FALSE, stencilAlwaysIncr, 0);
    }

    uiPipelines().pipes[6] =
        makePipelineEx(blendOver, VK_TRUE, stencilEqualKeep,
                       VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT);

    // [08-4] 专用：blend OFF + 只写 R/G，B/A 保留 dst；用来观察 colorWriteMask。
    auto maskRG = blendOver;
    maskRG.blendEnable = VK_FALSE;
    maskRG.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT;
    uiPipelines().pipes[9] = makePipelineEx(maskRG, VK_FALSE, stencilAlwaysIncr, 0);

    // [08-7] 专用：blend ON + 只写 R/G（和 pipes[9] 只差 blendEnable）。
    auto maskRGBlend = maskRG;
    maskRGBlend.blendEnable = VK_TRUE;
    uiPipelines().pipes[10] = makePipelineEx(maskRGBlend, VK_FALSE, stencilAlwaysIncr, 0);

    // [08-3/4] 专用：stencil EQUAL + blend OFF。stencil pass 只决定“留/丢”，
    // 不会顺带发生 blend；source 通过后是直接写红色，不是混合。
    const auto noBlendAll = VkPipelineColorBlendAttachmentState{
        .blendEnable = VK_FALSE,
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                          VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT};
    uiPipelines().pipes[11] =
        makePipelineEx(noBlendAll, VK_TRUE, stencilEqualKeep,
                       VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT);

    // 创建4个管线
    auto pipelineOpaque3D = makePipeline(VK_TRUE, VK_TRUE, VK_FALSE);
    auto pipelineTransparent3D = makePipeline(VK_TRUE, VK_FALSE, VK_TRUE);
    auto pipelineOpaqueUI = makePipeline(VK_FALSE, VK_FALSE, VK_FALSE);
    auto pipelineTransparentUI = makePipeline(VK_FALSE, VK_FALSE, VK_TRUE);
    return make_aggregate<"mainPipelineCtx", "pipelineLayout", "pipelineOpaque3D",
                          "pipelineTransparent3D", "pipelineOpaqueUI",
                          "pipelineTransparentUI", "pipelineUILayer",
                          "swapchainAttachments", "pickingAttachments">(
        std::move(pipelineLayout), std::move(pipelineOpaque3D),
        std::move(pipelineTransparent3D), std::move(pipelineOpaqueUI),
        std::move(pipelineTransparentUI), std::move(pipelineUILayer),
        std::move(swapchainAttachments), std::move(pickingAttachments));
}

//diff: [test_dod22] start

namespace shader_data
{

    // NOTE:    ?
    // NOTE:  ?shader ?

    // ===================== hover  ?+   =====================
    //  ? ?  =  ?hover  ?
    //  ?object_entity over_fn = 0xFFFFFFFF  ?
    struct hover_pool
    {
        using hover_callback_t = void (*)(shader_data::hover_data, bool, InputCtx &,
                                          ui_new::ScreenWidget *) noexcept;
        std::vector<hover_callback_t> hover_fns;

        //  ?hover  ?  ?
        uint32_t bind(hover_callback_t fn)
        {
            hover_fns.push_back(std::move(fn));
            return hover_fns.size() - 1;
        }
        //  0xFFFFFFFF =  ?=
        void call(uint32_t entity, const shader_data::hover_data &r, bool enter,
                  InputCtx &inputCtx, ui_new::ScreenWidget *screen) noexcept
        {
            if (entity == ~0U)
                return;
            // 没有注册任何 hover 回调时（例如 ability3 的最小矩形），
            // picking 里回读到的 object_entity 可能是 0；这里直接忽略，不 assert。
            if (entity >= hover_fns.size())
                return;
            hover_fns[entity](r, enter, inputCtx, screen);
        }
    };

    //  ?cur ?cur   pre  leave ?
    struct hover_manager
    {
        shader_data::hover_data cur = shader_data::hover_none;
    };

}; // namespace shader_data

constexpr auto &hoverPool() noexcept
{
    static shader_data::hover_pool hoverPool{};
    return hoverPool;
}
static auto &cmdBuilder()
{
    static command::record_builder builder{}; // 表直接往 builder 里录 UI 实例
    return builder;
}
struct render_context
{
    command::record_builder *cmdBuilder;
    glfw_input *input;
    FrameClock *clock;
    FontSelect *fontSelect;
    // framebuffer 尺寸：只用于 UI 逻辑坐标 → scissor 的换算。
    float fb_w = 0.0F, fb_h = 0.0F;
};

//diff: [test_dod24.cpp] start
namespace ui_new
{
    template <typename T>
    concept constraints = requires(const T &t) {
        { t.isTight() } noexcept -> std::same_as<bool>;
        { t.isNormalized() } noexcept -> std::same_as<bool>;
    };

    // NOLINTBEGIN
    // clang-format off
    struct Size
    {
        double width, height;
    };
    struct Offset
    {
        double x, y;
    };
    enum class Axis               : std::uint8_t { horizontal, vertical };
    enum class FlexFit            : std::uint8_t { tight, loose };
    enum class MainAxisSize       : std::uint8_t { min, max };
    enum class MainAxisAlignment  : std::uint8_t { start, end, center, spaceBetween, spaceAround, spaceEvenly };
    enum class CrossAxisAlignment : std::uint8_t { start, end, center, stretch, baseline };
    enum class TextDirection      : std::uint8_t { rtl, ltr };
    enum class VerticalDirection  : std::uint8_t { up, down };
    enum class TextBaseline       : std::uint8_t { alphabetic, ideographic };

    struct EdgeInsetsGeometry
    {
        static constexpr auto inf = std::numeric_limits<double>::infinity();
        double left,right,top,bottom,start,end;
        
        static constexpr auto fromLRSETB(double left,double right,double start,double end,double top,double bottom) noexcept
        { return EdgeInsetsGeometry{.left=left,.right=right,.top=top,.bottom=bottom,.start=start,.end=end}; }
        static constexpr auto fromLTRB(double left,double top,double right,double bottom) noexcept 
        { return EdgeInsetsGeometry{.left=left,.right=right,.top=top,.bottom=bottom,.start=0,.end=0}; }
        static constexpr auto fromSTEB(double start,double top,double end,double bottom)noexcept
        { return EdgeInsetsGeometry{.left=0,.right=0,.top=top,.bottom=bottom,.start=start,.end=end}; }

        // api
        [[nodiscard]] constexpr auto horizontal()const noexcept { return left + right + start + end; }
        [[nodiscard]] constexpr auto vertical()const noexcept { return top + bottom; }
        // The total offset in the given direction.
        [[nodiscard]] constexpr double along(Axis axis) const noexcept
        {
            switch (axis) 
            {
                case  Axis::horizontal : return horizontal();
                case  Axis::vertical   : return vertical();
            };
        }
        [[nodiscard]] constexpr Size collapsedSize() const noexcept { return {horizontal(), vertical()}; }
        [[nodiscard]] constexpr bool isNonNegative() const noexcept { return left >= 0 && right >= 0 && top >= 0 && bottom >= 0 && start>=0 && end >= 0; }
    };
    struct EdgeInsets : EdgeInsetsGeometry
    {
        static constexpr auto all(double value) noexcept
        {
            return EdgeInsetsGeometry::fromLTRB(value,value,value,value);
        }
    };


    struct Alignment
    {
        double x, y;
        struct _Initializer{float x, y; constexpr operator Alignment() const noexcept { return {x, y};}};
        constexpr static _Initializer topLeft{-1, -1}, topCenter{0, -1}, topRight{1, -1};
        constexpr static _Initializer centerLeft{-1, 0}, center{0, 0}, centerRight{1, 0};
        constexpr static _Initializer bottomLeft{-1, 1}, bottomCenter{0, 1}, bottomRight{1, 1};
    };


    class BoxConstraints
    {
    public:
        static constexpr auto inf = std::numeric_limits<double>::infinity();
        constexpr explicit BoxConstraints(double minWidth = 0, double maxWidth = inf,
                                        double minHeight = 0, double maxHeight = inf)
            : minWidth_{minWidth}, maxWidth_{maxWidth}, minHeight_{minHeight},
            maxHeight_{maxHeight}
        {
        }

        [[nodiscard]] constexpr double minWidth() const noexcept { return minWidth_; }
        [[nodiscard]] constexpr double maxWidth() const noexcept { return maxWidth_; }
        [[nodiscard]] constexpr double minHeight() const noexcept { return minHeight_; }
        [[nodiscard]] constexpr double maxHeight() const noexcept { return maxHeight_; }

        // constraints  concept
        [[nodiscard]] constexpr bool hasTightWidth() const noexcept { return minWidth_ >= maxWidth_; }
        [[nodiscard]] constexpr bool hasTightHeight() const noexcept { return minHeight_ >= maxHeight_; }
        [[nodiscard]] constexpr bool isTight() const noexcept { return hasTightWidth() && hasTightHeight(); }
        [[nodiscard]] constexpr bool isNormalized() const noexcept
        { return minWidth_ >= 0.0 && minWidth_ <= maxWidth_ && minHeight_ >= 0.0 && minHeight_ <= maxHeight_; }
        [[nodiscard]] constexpr bool hasBoundedWidth() const noexcept { return maxWidth_ < inf; }
        [[nodiscard]] constexpr bool hasBoundedHeight() const noexcept { return maxHeight_ < inf; }
        [[nodiscard]] constexpr bool hasInfiniteWidth() const noexcept { return minWidth_ >= inf; }
        [[nodiscard]] constexpr bool hasInfiniteHeight() const noexcept { return minHeight_ >= inf; }

        [[nodiscard]] constexpr bool isSatisfiedBy(Size size) const noexcept 
        {     
            return  (minWidth_ <= size.width) && (size.width <= maxWidth_) &&
                    (minHeight_ <= size.height) && (size.height <= maxHeight_);
        }
        [[nodiscard]] constexpr auto normalize()const noexcept  
        {
            if (isNormalized())
                return *this;
            auto minWidth = minWidth_ >= 0.0 ? minWidth_ : 0.0;
            auto minHeight = minHeight_ >= 0.0 ? minHeight_ : 0.0;
            return BoxConstraints(
                    minWidth,
                    minWidth > maxWidth_ ? minWidth : maxWidth_,
                    minHeight,
                    minHeight > maxHeight_ ? minHeight : maxHeight_);
        }

        // 语义相关 API
        static constexpr auto tight(Size size) noexcept
        { return BoxConstraints{size.width,size.width,size.height,size.height}; }
        struct Optional {std::optional<double> width,height;};
        // null → 宽松;非 null 值 -> 紧
        static constexpr auto tightFor(Optional op) noexcept
        {
            auto [width,height] = op;
            return BoxConstraints{width.value_or(0.0),width.value_or(inf),height.value_or(0.0),height.value_or(inf)};
        }
        struct Finite {double width = inf, height = inf;};
        // infinity → 宽松; 有限数值 → 紧
        static constexpr auto tightForFinite(Finite op) noexcept
        {
            auto [width,height] = op;
            return BoxConstraints{width != inf ? width : 0.0,width != inf ? width : inf,height != inf ? height : 0.0,height != inf ? height : inf};
        }

        static constexpr auto loose(Size size) noexcept
        { return BoxConstraints{0,size.width,0,size.height}; }
        // expand 默认是无限大紧约束; 不设置维度，则该维度无限大
        static constexpr auto expand(Optional op = {}) noexcept
        {
            auto [width,height] = op;
            return BoxConstraints{width.value_or(inf),width.value_or(inf),height.value_or(inf),height.value_or(inf)};
        }

        // 成员API
        struct OptionalConstraints {std::optional<double> minWidth,maxWidth,minHeight,maxHeight;};
        // 无维度定义，则复制当前维度
        constexpr auto copyWith(OptionalConstraints c) const noexcept
        {
            auto [minWidth,maxWidth,minHeight,maxHeight] =c;
            return BoxConstraints{minWidth.value_or(minWidth_),maxWidth.value_or(maxWidth_),minHeight.value_or(minHeight_),maxHeight.value_or(maxHeight_)};
        }
        // 根据给定的边距（内边距）缩小当前的盒子约束，返回一个更紧的新约束，表示在扣除这些边距后，子组件可用的空间范围
        constexpr auto deflate(EdgeInsetsGeometry edges) const noexcept
        {
            double horizontal = edges.horizontal();
            double vertical = edges.vertical();
            double deflatedMinWidth = std::max(0.0, minWidth_ - horizontal);
            double deflatedMinHeight =  std::max(0.0, minHeight_ - vertical);
            return BoxConstraints{
            deflatedMinWidth,
            std::max(deflatedMinWidth, maxWidth_ - horizontal),
            deflatedMinHeight,
            std::max(deflatedMinHeight, maxHeight_ - vertical)};
        }
        constexpr auto enforce(BoxConstraints constraints) const noexcept
        {
            return BoxConstraints{
                std::clamp(minWidth_, constraints.minWidth_, constraints.maxWidth_),
                std::clamp(maxWidth_, constraints.minWidth_, constraints.maxWidth_),
                std::clamp(minHeight_, constraints.minHeight_, constraints.maxHeight_),
                std::clamp(maxHeight_, constraints.minHeight_, constraints.maxHeight_)};
        }
        constexpr auto tighten(Optional op) const noexcept
        {
            auto [ width,height] = op;
            return BoxConstraints{
                !width.has_value() ? minWidth_ : std::clamp(*width, minWidth_, maxWidth_),
                !width.has_value() ? maxWidth_ : std::clamp(*width, minWidth_, maxWidth_),
                !height.has_value() ? minHeight_ : std::clamp(*height, minHeight_, maxHeight_),
                !height.has_value() ? maxHeight_ : std::clamp(*height, minHeight_, maxHeight_)};
        }

        [[nodiscard]] constexpr auto loosen() const noexcept
        { return BoxConstraints{0.0, maxWidth_, 0.0, maxHeight_}; }

        [[nodiscard]] constexpr auto flipped() const noexcept
        { return BoxConstraints{minHeight_, maxHeight_, minWidth_, maxWidth_}; }
        
        constexpr auto constrainWidth(double width = inf ) const noexcept { return std::clamp(width, minWidth_, maxWidth_); } 
        constexpr auto constrainHeight(double height = inf ) const noexcept { return std::clamp(height, minHeight_, maxHeight_); } 
        constexpr Size constrain(Size size) const noexcept { return {constrainWidth(size.width), constrainHeight(size.height)}; }
        constexpr Size constrainDimensions(double width, double height) const noexcept { return constrain(Size{width,height}); }

        // The biggest size that satisfies the constraints.
        constexpr Size biggest() const noexcept { return Size(constrainWidth(), constrainHeight());}
        // The smallest size that satisfies the constraints.
        constexpr Size smallest() const noexcept { return Size(constrainWidth(0), constrainHeight(0));}

        [[nodiscard]] constexpr bool operator==(const BoxConstraints &) const noexcept = default;

        [[nodiscard]] std::string toString() const
        {
            auto fmt1 = [](double v) {
                if (std::isinf(v)) return std::string("inf");
                return std::to_string(v);
            };
            return "BoxConstraints(w=[" + fmt1(minWidth_) + "," + fmt1(maxWidth_) + "]"
                ", h=[" + fmt1(minHeight_) + "," + fmt1(maxHeight_) + "])";
        }
    private:
        double minWidth_;
        double maxWidth_;
        double minHeight_;
        double maxHeight_;
    };

    static_assert(constraints<BoxConstraints>, "should satisfy");


    // 在 Flutter 中，尺寸（w, h）先计算，位置（x, y）后设置
    struct ScreenWidget;
    struct Widget;
    struct RenderObject
    {
        virtual constexpr void render(ScreenWidget *screen, Widget *owner,
                                      render_context &context) = 0;
        // 每帧一次，从树根往下传（ScreenWidget::tick → DFS）
        virtual void tick(ScreenWidget *screen, Widget *owner,
                                      render_context &context) {}
        virtual ~RenderObject() = default;
    };

    // 自上而下传递约束（Constraints）
    // 自下而上汇报尺寸（Size）
    struct Widget
    { 
        std::string key{};
        Size size{};
        Offset offset{};
        std::unique_ptr<RenderObject> renderObject;

        virtual constexpr void layout(BoxConstraints c) = 0;
        virtual constexpr void updateOffset(Offset offset) noexcept = 0;
        [[nodiscard]] virtual std::span<const std::unique_ptr<Widget>> children() const noexcept = 0;
        virtual ~Widget() = default;
        constexpr auto& Self() noexcept { return *this; }


        // 前序遍历：先自己，再按顺序遍历每个子节点
        template <typename Fn>
        constexpr void visit(Fn &&fn)
        {
            fn(*this);
            for (auto &child : children())
                if (child) child->visit(std::forward<Fn>(fn));
        }

        // 前序查找第一个满足谓词的节点，找不到返回 nullptr
        template <typename Pred>
        constexpr Widget *findIf(Pred &&pred)
        {
            if (pred(*this)) return this;
            for (auto &child : children())
                if (child)
                    if (auto *found = child->findIf(std::forward<Pred>(pred)))
                        return found;
            return nullptr;
        }

        // 按 key 查找
        [[nodiscard]] constexpr Widget *findByKey(std::string_view k)
        {
            return findIf([k](const Widget &w) { return w.key == k; });
        }

      protected:
        Widget() noexcept = default;
        constexpr explicit Widget(std::string k,
                                  std::unique_ptr<RenderObject> ro = nullptr) noexcept
            : key(std::move(k)), renderObject(std::move(ro)) {}
    };

    template <typename B>
    concept WidgetBuild = requires(B &&b) {
        static_cast<std::unique_ptr<Widget>>(std::forward<B>(b));
    };
    struct ScreenWidget
    {

        constexpr render_version_t::underlying_t renderVersion() const noexcept { return renderVersion_ + static_cast<uint8_t>(versionDirty_);}

        constexpr void makeLayoutDirty(uint32_t frame) noexcept
        { layoutDirty_[frame] = true; makeVersionDirty(); }
        constexpr void clearLayoutDirty(uint32_t frame) noexcept
        { layoutDirty_[frame] = false; }
        constexpr bool isLayoutDirty(uint32_t frame) const noexcept
        { return layoutDirty_[frame]; }

        constexpr void makeRenderDirty(uint32_t frame) noexcept
        { renderDirty_[frame] = true; makeVersionDirty();}
        constexpr void clearRenderDirty(uint32_t frame) noexcept
        { renderDirty_[frame] = false; }
        constexpr bool isRenderDirty(uint32_t frame) const noexcept
        { return renderDirty_[frame]; }
        constexpr bool hasDirty(uint32_t frame) const noexcept {return isLayoutDirty(frame) || isRenderDirty(frame); }

        constexpr void layout()
        {
            if(auto *ptr = root_.get())
            {
                ptr->layout(BoxConstraints{0,size_.width,0,size_.height});
                ptr->updateOffset({0,0});
            }
        }
        // 每帧一次：从根 DFS，把 now 传给每个 renderObject
        void tick(render_context &context)
        {
                Widget* root = root_.get();
            if (root == nullptr) return;

            const auto dfs = [&, screen = this](this auto &self, Widget *node) {
                if (!node) return;

                // 命中就提交渲染；没命中就"路过"这个节点
                if (node->renderObject)
                    node->renderObject->tick(screen, node, context);

                // 无论有没有 renderObject，都继续下探子节点
                for (auto& child : node->children())
                    self(child.get());
            };
            dfs(root);
        }
        constexpr void updateSize(double width, double height) noexcept
        {
            if (size_.width == width && size_.height == height)
                return;
            size_ = {width, height};
            for (std::size_t f = 0; f < MAX_FRAMES_IN_FLIGHT; ++f)
                makeLayoutDirty(f);
        }

        void render(render_context &context) 
        {
            Widget* root = root_.get();
            if (root == nullptr) return;

            const auto dfs = [&, screen = this](this auto &self, Widget *node) {
                if (!node) return;

                // 命中就提交渲染；没命中就"路过"这个节点
                if (node->renderObject)
                    node->renderObject->render(screen, node, context);

                // 无论有没有 renderObject，都继续下探子节点
                for (auto& child : node->children())
                    self(child.get());
            };
            dfs(root);
        }
        void recorderCmd(uint32_t frame, render_context &context)
        {
            if(isLayoutDirty(frame))
            {
                layout();
                render(context);


                clearLayoutDirty(frame);
                clearRenderDirty(frame);
                toNextRenderVersion();
                return;
            }
            if(isRenderDirty(frame))
            {
                render(context); //NOTE: 布局不变，仅仅是数据渲染更新
                clearRenderDirty(frame);
                toNextRenderVersion();
                return;
            }
        }


        ScreenWidget()=default;
        constexpr ScreenWidget(Size size,std::unique_ptr<Widget> root) noexcept : size_(size) , root_(std::move(root)) { layoutDirty_.fill(true);renderDirty_.fill(true);}
        template <WidgetBuild Build>
        constexpr ScreenWidget(Size size,Build &&b) noexcept : ScreenWidget(size,static_cast<std::unique_ptr<Widget>>(std::forward<Build>(b))) {}
        
        constexpr auto& size(Size size) noexcept 
        {
            size_ = size;
            return *this;
        }
        constexpr auto& size(double width, double height) noexcept { return size({width,height});}
        [[nodiscard]] constexpr Size size() const noexcept { return size_; }
        
        template <WidgetBuild Build>
        constexpr auto &root(Build &&b) noexcept 
        { 
            root_ = static_cast<std::unique_ptr<Widget>>(std::forward<Build>(b));
            return *this;
        }

        // root 访问器：给外部拿根节点（需要时可加 const 重载）
        [[nodiscard]] constexpr Widget *root() noexcept { return root_.get(); }
        // 从根节点开始转发
        template <typename Fn>
        constexpr void visit(Fn &&fn) { if (root_) root_->visit(std::forward<Fn>(fn)); }

        template <typename Pred>
        constexpr Widget *findIf(Pred &&pred)
        { return root_ ? root_->findIf(std::forward<Pred>(pred)) : nullptr; }

        [[nodiscard]] constexpr Widget *findByKey(std::string_view k)
        { return root_ ? root_->findByKey(k) : nullptr; }

    private:
        std::array<bool, MAX_FRAMES_IN_FLIGHT> layoutDirty_;   // 默认全 false，构造时填 true
        std::array<bool, MAX_FRAMES_IN_FLIGHT> renderDirty_;
        Size size_;
        std::unique_ptr<Widget> root_;
        render_version_t renderVersion_{};   // 默认 0
        bool versionDirty_ = false;
        constexpr void makeVersionDirty() noexcept { versionDirty_ = true; }
        constexpr void clearVersionDirty() noexcept { versionDirty_ = false; }
        constexpr void toNextRenderVersion() noexcept { renderVersion_ = render_version_t{renderVersion()};clearVersionDirty(); }
    };

    // clang-format on
    // NOLINTEND

    struct ContainerWidget : Widget
    {

        ContainerWidget() = default; // NOLINTBEGIN
        constexpr ContainerWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                  std::optional<BoxConstraints> constraints,
                                  std::optional<Alignment> alignment,
                                  std::optional<EdgeInsetsGeometry> margin,
                                  std::optional<EdgeInsetsGeometry> border,
                                  std::optional<EdgeInsetsGeometry> padding,
                                  std::unique_ptr<Widget> child) noexcept
            : Widget(std::move(key), std::move(ro)), constraints_{constraints},
              alignment_{alignment}, margin_{margin}, border_{border}, padding_{padding},
              child_{std::move(child)} // NOLINTEND
        {
            assert(not constraints_.has_value() || (*constraints_).isNormalized());
            assert(not margin_.has_value() || (*margin_).isNonNegative());
            assert(not border_.has_value() || (*border_).isNonNegative());
            assert(not padding_.has_value() || (*padding_).isNonNegative());
        }

        [[nodiscard]] constexpr auto additionalWidth() const noexcept
        {
            return margin_.value_or({}).horizontal() + border_.value_or({}).horizontal() +
                   padding_.value_or({}).horizontal();
        }
        [[nodiscard]] constexpr auto additionalHeight() const noexcept
        {
            return margin_.value_or({}).vertical() + border_.value_or({}).vertical() +
                   padding_.value_or({}).vertical();
        }
        constexpr void layout(BoxConstraints c) override
        {
            const auto margin = margin_.value_or({});
            const auto border = border_.value_or({});
            const auto padding = padding_.value_or({});

            // ── 1. 先扣 margin，得到 ConstrainedBox 的可用区
            BoxConstraints afterMargin = c.deflate(margin);

            // ── 2. 应用用户 constraints_（若没有就是继承父约束）
            BoxConstraints inner = constraints_.has_value()
                                       ? (*constraints_).enforce(afterMargin)
                                       : afterMargin;

            // ── 3. 再扣 padding + border，得到 child 真正的可用区
            const EdgeInsetsGeometry inset = EdgeInsetsGeometry::fromLTRB(
                border.left + padding.left, border.top + padding.top,
                border.right + padding.right, border.bottom + padding.bottom);
            BoxConstraints childConstraints = inner.deflate(inset);

            if (child_)
            {
                Widget &childRef = *child_;

                // ── 4. 有 alignment → 给孩子松约束，让它算自己的尺寸
                //      无 alignment → 直接把 childConstraints 丢给它
                if (alignment_.has_value())
                {
                    childRef.layout(BoxConstraints{0.0, childConstraints.maxWidth(), 0.0,
                                                   childConstraints.maxHeight()});
                }
                else
                {
                    childRef.layout(childConstraints);
                }

                // ── 5. 内容区尺寸：
                //      有 alignment：Align 展开到内容区的 max（tight 时即 tight 值）
                //      无 alignment：就是孩子尺寸
                Size contentSize =
                    alignment_.has_value() ? childConstraints.biggest() : childRef.size;

                // Padding(padding).size = inner.constrain(child.size + padding + border)
                Size paddingBoxSize = inner.constrain(Size{
                    .width = contentSize.width + inset.horizontal(),
                    .height = contentSize.height + inset.vertical(),
                });

                // ── 6. 父自身 = 内容 + padding + border + margin
                // Padding(margin).size = c.constrain(paddingBox.size + margin)
                Self().size = c.constrain(Size{
                    .width = paddingBoxSize.width + margin.horizontal(),
                    .height = paddingBoxSize.height + margin.vertical(),
                });
            }
            else
            {
                // 无 child：只有 margin 计入自身尺寸，padding/border 不计
                BoxConstraints effective = constraints_.has_value()
                                               ? (*constraints_).enforce(afterMargin)
                                               : afterMargin;

                double w = 0.0, h = 0.0;
                if (constraints_.has_value() && constraints_->isTight())
                {
                    w = effective.maxWidth();
                    h = effective.maxHeight();
                }
                else
                {
                    w = effective.hasBoundedWidth() ? effective.maxWidth() : 0.0;
                    h = effective.hasBoundedHeight() ? effective.maxHeight() : 0.0;
                }
                Self().size = {
                    .width = w + margin.horizontal(),
                    .height = h + margin.vertical(),
                };
            }
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (!child_)
                return;

            Widget &childRef = *child_;

            const auto margin = margin_.value_or({});
            const auto border = border_.value_or({});
            const auto padding = padding_.value_or({});

            // 孩子左边缘 = 父偏移 + margin + border + padding
            double dx = offset.x + margin.left + border.left + padding.left;
            double dy = offset.y + margin.top + border.top + padding.top;

            // 有 alignment：再叠加内容区内的对齐偏移
            if (alignment_.has_value())
            {
                // 内容区尺寸 = 父自身 - padding - border - margin
                // 但更简单：直接用 layout 里算过的内容区尺寸反推
                // 这里从对齐公式出发，需要 free = contentSize - child.size
                // 而 contentSize = Self().size - inset - margin
                double contentW = Self().size.width - margin.horizontal() -
                                  border.horizontal() - padding.horizontal();
                double contentH = Self().size.height - margin.vertical() -
                                  border.vertical() - padding.vertical();

                double freeW = contentW - childRef.size.width;
                double freeH = contentH - childRef.size.height;

                dx += freeW * (alignment_->x + 1.0) * 0.5;
                dy += freeH * (alignment_->y + 1.0) * 0.5;
            }

            childRef.updateOffset({dx, dy});
        }
        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        std::optional<BoxConstraints> constraints_;
        std::optional<Alignment> alignment_;
        std::optional<EdgeInsetsGeometry> margin_;
        std::optional<EdgeInsetsGeometry> border_;
        std::optional<EdgeInsetsGeometry> padding_;
        std::unique_ptr<Widget> child_;
    };
    struct ContainerBuild
    {
        constexpr explicit ContainerBuild(std::string key) noexcept : key_(std::move(key))
        {
        }
        constexpr explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<ContainerWidget>(
                std::move(key_), std::move(renderObject_),
                width_.has_value() || height_.has_value()
                    ? std::optional<BoxConstraints>{BoxConstraints::tightFor(
                          {.width = width_, .height = height_})}
                    : std::nullopt,
                alignment_, margin_, border_, padding_, std::move(child_));
        }
        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }
        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        constexpr auto &width(double width) noexcept
        {
            width_ = width;
            return *this;
        }
        constexpr auto &height(double height) noexcept
        {
            height_ = height;
            return *this;
        }
        constexpr auto &margin(EdgeInsetsGeometry margin) noexcept
        {
            margin_ = margin;
            return *this;
        }
        constexpr auto &alignment(Alignment alignment) noexcept
        {
            alignment_ = alignment;
            return *this;
        }
        constexpr auto &border(EdgeInsetsGeometry border) noexcept
        {
            border_ = border;
            return *this;
        }
        constexpr auto &padding(EdgeInsetsGeometry padding) noexcept
        {
            padding_ = padding;
            return *this;
        }
        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        std::optional<double> width_;
        std::optional<double> height_;
        std::optional<Alignment> alignment_;
        std::optional<EdgeInsetsGeometry> margin_;
        std::optional<EdgeInsetsGeometry> border_;
        std::optional<EdgeInsetsGeometry> padding_;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto Container(std::string key = {}) noexcept // NOLINT
    {
        return ContainerBuild{std::move(key)};
    }

    struct AlignWidget : Widget
    {
        // NOLINTBEGIN
        AlignWidget(std::string key, std::unique_ptr<RenderObject> ro,
                    Alignment alignment, std::optional<double> widthFactor,
                    std::optional<double> heightFactor,
                    std::unique_ptr<Widget> child) noexcept // NOLINTEND
            : Widget(std::move(key), std::move(ro)), alignment_{alignment},
              widthFactor_{widthFactor}, heightFactor_{heightFactor},
              child_{std::move(child)}
        {
            assert(not widthFactor_.has_value() || *widthFactor_ >= 0);
            assert(not heightFactor_.has_value() || *heightFactor_ >= 0);
        }
        void layout(BoxConstraints c) override
        {
            const BoxConstraints constraints = c.normalize();

            if (child_)
            {
                Widget &childRef = *child_;

                // Align 给孩子松约束：最小值为 0，最大值保持不变。
                const BoxConstraints childConstraints = constraints.loosen();

                childRef.layout(childConstraints);

                const Size childSize = childRef.size;

                const double width = widthFactor_.has_value()
                                         ? childSize.width * (*widthFactor_)
                                         : constraints.maxWidth();

                const double height = heightFactor_.has_value()
                                          ? childSize.height * (*heightFactor_)
                                          : constraints.maxHeight();

                Self().size = constraints.constrain(Size{width, height});
            }
            else
            {
                const double width = widthFactor_.has_value()
                                         ? constraints.minWidth() * (*widthFactor_)
                                         : constraints.maxWidth();

                const double height = heightFactor_.has_value()
                                          ? constraints.minHeight() * (*heightFactor_)
                                          : constraints.maxHeight();

                Self().size = constraints.constrain(Size{width, height});
            }
        }

        void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;

            if (!child_)
                return;

            Widget &childRef = *child_;

            double freeWidth = Self().size.width - childRef.size.width;
            double freeHeight = Self().size.height - childRef.size.height;

            // Alignment:
            // (-1, -1) => 左上
            // ( 0,  0) => 居中
            // ( 1,  1) => 右下
            double dx = freeWidth * (alignment_.x + 1.0) * 0.5;
            double dy = freeHeight * (alignment_.y + 1.0) * 0.5;

            childRef.updateOffset(Offset{.x = offset.x + dx, .y = offset.y + dy});
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        Alignment alignment_;
        std::optional<double> widthFactor_;
        std::optional<double> heightFactor_;
        std::unique_ptr<Widget> child_;
    };
    struct AlignBuild
    {
        explicit AlignBuild(std::string key) noexcept : key_(std::move(key)) {}
        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<AlignWidget>(
                std::move(key_), std::move(renderObject_), alignment_, widthFactor_,
                heightFactor_, std::move(child_));
        }
        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }
        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        constexpr AlignBuild &alignment(Alignment alignment) noexcept
        {
            alignment_ = alignment;
            return *this;
        }
        constexpr auto &widthFactor(double widthFactor) noexcept
        {
            widthFactor_ = widthFactor;
            return *this;
        }
        constexpr auto &heightFactor(double heightFactor) noexcept
        {
            heightFactor_ = heightFactor;
            return *this;
        }
        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        Alignment alignment_ = Alignment::center;
        std::optional<double> widthFactor_;
        std::optional<double> heightFactor_;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto Align(std::string key = {}) noexcept // NOLINT
    {
        return AlignBuild{std::move(key)};
    }

    struct CenterWidget : AlignWidget
    {
    };
    struct CenterBuild : AlignBuild
    {
        using AlignBuild::AlignBuild;
        constexpr AlignBuild &alignment(Alignment alignment) noexcept = delete;
    };
    static constexpr auto Center(std::string key = {}) noexcept // NOLINT
    {
        return CenterBuild{std::move(key)};
    }

    struct SizedBoxWidget : Widget
    {
        // NOLINTBEGIN
        constexpr SizedBoxWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                 std::optional<double> width,
                                 std::optional<double> height,
                                 std::unique_ptr<Widget> child) noexcept
            : Widget(std::move(key), std::move(ro)), width_{width}, height_{height},
              child_{std::move(child)} // NOLINTEND
        {
            assert(not width_.has_value() || *width_ >= 0);
            assert(not height_.has_value() || *height_ >= 0);
        }
        constexpr void layout(BoxConstraints c) override
        {
            // Flutter: RenderConstrainedBox(additionalConstraints: tightFor(width, height))
            BoxConstraints effective =
                BoxConstraints::tightFor({.width = width_, .height = height_}).enforce(c);

            if (child_)
            {
                Widget &childRef = *child_;
                childRef.layout(effective);
                // 自身尺寸 = 孩子的尺寸
                Self().size = childRef.size;
            }
            else
            {
                // Flutter: size = effective.constrain(Size.zero)
                Self().size = effective.smallest();
            }
        }
        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (child_)
            {
                // SizedBox 无 margin/padding，孩子与自身同原点
                Widget &childRef = *child_;
                childRef.updateOffset(offset);
            }
        }
        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        std::optional<double> width_;
        std::optional<double> height_;
        std::unique_ptr<Widget> child_;
    };
    struct SizedBoxBuild
    {
        explicit SizedBoxBuild(std::string key) noexcept : key_(std::move(key)) {}

        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<SizedBoxWidget>(std::move(key_),
                                                    std::move(renderObject_), width_,
                                                    height_, std::move(child_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }
        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        constexpr auto &width(double width) noexcept
        {
            width_ = width;
            return *this;
        }
        constexpr auto &height(double height) noexcept
        {
            height_ = height;
            return *this;
        }
        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        std::optional<double> width_;
        std::optional<double> height_;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto SizedBox(std::string key = {}) noexcept // NOLINT
    {
        return SizedBoxBuild{std::move(key)};
    }

    struct PaddingWidget : Widget
    {
        constexpr PaddingWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                EdgeInsetsGeometry padding,
                                std::unique_ptr<Widget> child) noexcept
            : Widget(std::move(key), std::move(ro)), padding_{padding},
              child_{std::move(child)}
        {
            assert(padding_.isNonNegative());
        }

        constexpr void layout(BoxConstraints c) override
        {
            if (child_)
            {
                Widget &childRef = *child_;

                // 1. 缩水约束：c.deflate(padding) 给孩子
                childRef.layout(c.deflate(padding_));

                // 2. 自身尺寸 = 孩子尺寸 + padding，再被父约束夹住
                Self().size = c.constrain(Size{
                    .width = childRef.size.width + padding_.horizontal(),
                    .height = childRef.size.height + padding_.vertical(),
                });
            }
            else
            {
                Self().size = c.constrain(Size{
                    .width = padding_.horizontal(),
                    .height = padding_.vertical(),
                });
            }
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (child_)
            {
                Widget &childRef = *child_;
                // padding 就是孩子的内缩量（LTR 情况下 start=left, end=right）
                childRef.updateOffset(Offset{
                    .x = offset.x + padding_.left,
                    .y = offset.y + padding_.top,
                });
            }
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        EdgeInsetsGeometry padding_;
        std::unique_ptr<Widget> child_;
    };
    struct PaddingBuild
    {
        constexpr explicit PaddingBuild(std::string key) noexcept : key_(std::move(key))
        {
        }

        explicit operator std::unique_ptr<Widget>()
        {
            if (not padding_.has_value())
                throw std::logic_error{"PaddingBuild required padding value"};
            return std::make_unique<PaddingWidget>(
                std::move(key_), std::move(renderObject_), *padding_, std::move(child_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }
        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        constexpr auto &padding(EdgeInsetsGeometry padding) noexcept
        {
            padding_ = padding;
            return *this;
        }
        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        std::optional<EdgeInsetsGeometry> padding_;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto Padding(std::string key = {}) noexcept // NOLINT
    {
        return PaddingBuild{std::move(key)};
    }

    struct ConstrainedBoxWidget : Widget
    {
        constexpr ConstrainedBoxWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                       BoxConstraints constraints,
                                       std::unique_ptr<Widget> child) noexcept
            : Widget(std::move(key), std::move(ro)), constraints_{constraints},
              child_{std::move(child)}
        {
            assert(constraints_.isNormalized());
        }

        constexpr void layout(BoxConstraints c) override
        {
            // Flutter: RenderConstrainedBox(additionalConstraints: constraints_)
            BoxConstraints effective = constraints_.enforce(c);

            if (child_)
            {
                Widget &childRef = *child_;
                childRef.layout(effective);
                // 自身尺寸 = 孩子的尺寸
                Self().size = childRef.size;
            }
            else
            {
                // Flutter: size = effective.constrain(Size.zero)
                Self().size = effective.smallest();
            }
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (child_)
            {
                // 无 margin/padding，孩子与自身同原点
                child_->updateOffset(offset);
            }
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        BoxConstraints constraints_; // The additional constraints to impose on the child.
        std::unique_ptr<Widget> child_;
    };
    struct ConstrainedBoxBuild
    {
        constexpr explicit ConstrainedBoxBuild(std::string key) noexcept
            : key_(std::move(key))
        {
        }

        explicit operator std::unique_ptr<Widget>()
        {
            if (not constraints_.has_value())
                throw std::logic_error{"ConstrainedBoxWidget required constraints value"};
            return std::make_unique<ConstrainedBoxWidget>(
                std::move(key_), std::move(renderObject_), *constraints_,
                std::move(child_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }
        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        constexpr auto &constraints(BoxConstraints constraints) noexcept
        {
            constraints_ = constraints;
            return *this;
        }
        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        std::optional<BoxConstraints> constraints_;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto ConstrainedBox(std::string key = {}) noexcept // NOLINT
    {
        return ConstrainedBoxBuild{std::move(key)};
    }

    enum class OverflowBoxFit : std::uint8_t
    {
        max,          // 自身 = 父约束允许的最大尺寸（默认）
        deferToChild, // 自身 = 父约束对 child.size 夹取后的尺寸
    };
    struct OverflowBoxWidget : Widget
    {
        // NOLINTBEGIN
        constexpr OverflowBoxWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                    Alignment alignment, std::optional<double> minWidth,
                                    std::optional<double> maxWidth,
                                    std::optional<double> minHeight,
                                    std::optional<double> maxHeight, OverflowBoxFit fit,
                                    std::unique_ptr<Widget> child) noexcept // NOLINTEND
            : Widget(std::move(key), std::move(ro)), alignment_{alignment},
              minWidth_{minWidth}, maxWidth_{maxWidth}, minHeight_{minHeight},
              maxHeight_{maxHeight}, fit_{fit}, child_{std::move(child)}
        {
        }

        constexpr void layout(BoxConstraints c) override
        {
            // 1) 用「显式覆盖值 + 从父约束继承」组合出 child 的约束
            const BoxConstraints inner = innerConstraints(c);

            if (child_)
            {
                Widget &childRef = *child_;

                // 2) child 用 inner 布局（可能溢出父约束，这正是 OverflowBox 的用意）
                childRef.layout(inner);

                // 3) 自身尺寸：deferToChild → 夹取 child.size；max → 父允许的最大
                Self().size = (fit_ == OverflowBoxFit::deferToChild)
                                  ? c.constrain(childRef.size)
                                  : c.biggest();
            }
            else
            {
                // 无 child：仍按 fit 决定自身尺寸
                Self().size = (fit_ == OverflowBoxFit::deferToChild)
                                  ? c.constrain(inner.smallest())
                                  : c.biggest();
            }
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (!child_)
                return;

            Widget &childRef = *child_;

            // child 可以大于 / 小于自身，因此 freeW / freeH 可能为负（溢出时）
            const double freeW = Self().size.width - childRef.size.width;
            const double freeH = Self().size.height - childRef.size.height;

            const double dx = offset.x + freeW * (alignment_.x + 1.0) * 0.5;
            const double dy = offset.y + freeH * (alignment_.y + 1.0) * 0.5;

            childRef.updateOffset({dx, dy});
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        [[nodiscard]] constexpr BoxConstraints innerConstraints(
            BoxConstraints c) const noexcept
        {
            // 未提供的分量 → 沿用父约束；提供的分量 → 覆盖
            return BoxConstraints{
                minWidth_.value_or(c.minWidth()),
                maxWidth_.value_or(c.maxWidth()),
                minHeight_.value_or(c.minHeight()),
                maxHeight_.value_or(c.maxHeight()),
            };
        }

        Alignment alignment_;
        std::optional<double> minWidth_;
        std::optional<double> maxWidth_;
        std::optional<double> minHeight_;
        std::optional<double> maxHeight_;
        OverflowBoxFit fit_;
        std::unique_ptr<Widget> child_;
    };
    struct OverflowBoxBuild
    {
        constexpr explicit OverflowBoxBuild(std::string key) noexcept
            : key_(std::move(key))
        {
        }

        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<OverflowBoxWidget>(
                std::move(key_), std::move(renderObject_), alignment_, minWidth_,
                maxWidth_, minHeight_, maxHeight_, fit_, std::move(child_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }
        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        constexpr auto &alignment(Alignment alignment) noexcept
        {
            alignment_ = alignment;
            return *this;
        }
        constexpr auto &minWidth(double v) noexcept
        {
            minWidth_ = v;
            return *this;
        }
        constexpr auto &maxWidth(double v) noexcept
        {
            maxWidth_ = v;
            return *this;
        }
        constexpr auto &minHeight(double v) noexcept
        {
            minHeight_ = v;
            return *this;
        }
        constexpr auto &maxHeight(double v) noexcept
        {
            maxHeight_ = v;
            return *this;
        }
        constexpr auto &fit(OverflowBoxFit f) noexcept
        {
            fit_ = f;
            return *this;
        }
        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        Alignment alignment_ = Alignment::center;
        std::optional<double> minWidth_;
        std::optional<double> maxWidth_;
        std::optional<double> minHeight_;
        std::optional<double> maxHeight_;
        OverflowBoxFit fit_ = OverflowBoxFit::max;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto OverflowBox(std::string key = {}) noexcept // NOLINT
    {
        return OverflowBoxBuild{std::move(key)};
    }

    // =========================================================================
    // UnconstrainedBox
    //
    // 语义（对应 Flutter 里的 ConstraintsTransformBox）：
    //   constrainedAxis == null
    //       两轴都放开  → child 约束 = [0, inf] x [0, inf]
    //   constrainedAxis == horizontal
    //       保留宽度约束，高度放开 → child 约束 = [c.minW, c.maxW] x [0, inf]
    //   constrainedAxis == vertical
    //       保留高度约束，宽度放开 → child 约束 = [0, inf] x [c.minH, c.maxH]
    //
    // 自身尺寸 = 父约束夹取 child.size；child 相对自身按 alignment 对齐。
    // 若 child 溢出，对应方向会出现负 free 值（此处不报警，交由上层或调试期处理）。
    // =========================================================================
    struct UnconstrainedBoxWidget : Widget
    {
        // NOLINTBEGIN
        constexpr UnconstrainedBoxWidget(
            std::string key, std::unique_ptr<RenderObject> ro, Alignment alignment,
            std::optional<Axis> constrainedAxis,
            std::unique_ptr<Widget> child) noexcept // NOLINTEND
            : Widget(std::move(key), std::move(ro)), alignment_{alignment},
              constrainedAxis_{constrainedAxis}, child_{std::move(child)}
        {
        }

        constexpr void layout(BoxConstraints c) override
        {
            const BoxConstraints inner = transform(c);

            if (child_)
            {
                Widget &childRef = *child_;

                // child 用放开后的约束布局
                childRef.layout(inner);

                // 自身 = 父约束夹取 child.size（可能因为 child 溢出而被夹住）
                Self().size = c.constrain(childRef.size);
            }
            else
            {
                // 无 child：取父约束下的最小值
                Self().size = c.smallest();
            }
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (!child_)
                return;

            Widget &childRef = *child_;

            // child 可能比自身大（溢出），freeW / freeH 允许为负
            const double freeW = Self().size.width - childRef.size.width;
            const double freeH = Self().size.height - childRef.size.height;

            const double dx = offset.x + freeW * (alignment_.x + 1.0) * 0.5;
            const double dy = offset.y + freeH * (alignment_.y + 1.0) * 0.5;

            childRef.updateOffset({dx, dy});
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        // 三种约束变换（对应 Flutter 的 BoxConstraintsTransform）
        [[nodiscard]] constexpr BoxConstraints transform(BoxConstraints c) const noexcept
        {
            constexpr auto inf = std::numeric_limits<double>::infinity();

            if (!constrainedAxis_.has_value())
            {
                // unconstrained: 两轴都放开
                return BoxConstraints{0.0, inf, 0.0, inf};
            }

            if (*constrainedAxis_ == Axis::horizontal)
            {
                // heightUnconstrained: 保留宽度，高度放开
                return BoxConstraints{c.minWidth(), c.maxWidth(), 0.0, inf};
            }

            // Axis::vertical → widthUnconstrained: 保留高度，宽度放开
            return BoxConstraints{0.0, inf, c.minHeight(), c.maxHeight()};
        }

        Alignment alignment_;
        std::optional<Axis> constrainedAxis_;
        std::unique_ptr<Widget> child_;
    };
    struct UnconstrainedBoxBuild
    {
        constexpr explicit UnconstrainedBoxBuild(std::string key) noexcept
            : key_(std::move(key))
        {
        }

        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<UnconstrainedBoxWidget>(
                std::move(key_), std::move(renderObject_), alignment_, constrainedAxis_,
                std::move(child_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }

        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }

        constexpr auto &alignment(Alignment alignment) noexcept
        {
            alignment_ = alignment;
            return *this;
        }

        constexpr auto &constrainedAxis(Axis axis) noexcept
        {
            constrainedAxis_ = axis;
            return *this;
        }
        constexpr auto &clearConstrainedAxis() noexcept
        {
            constrainedAxis_.reset();
            return *this;
        }

        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        Alignment alignment_ = Alignment::center;
        std::optional<Axis> constrainedAxis_;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto UnconstrainedBox(std::string key = {}) noexcept // NOLINT
    {
        return UnconstrainedBoxBuild{std::move(key)};
    }

    struct LimitedBoxWidget : Widget
    {
        // NOLINTBEGIN
        constexpr LimitedBoxWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                   double maxWidth, double maxHeight,
                                   std::unique_ptr<Widget> child) noexcept // NOLINTEND
            : Widget(std::move(key), std::move(ro)), maxWidth_{maxWidth},
              maxHeight_{maxHeight}, child_{std::move(child)}
        {
            assert(maxWidth_ >= 0.0);
            assert(maxHeight_ >= 0.0);
        }

        constexpr void layout(BoxConstraints c) override
        {
            const BoxConstraints inner = innerConstraints(c);

            if (child_)
            {
                Widget &childRef = *child_;
                childRef.layout(inner);
                Self().size = c.constrain(childRef.size);
            }
            else
            {
                Self().size = c.constrain(inner.smallest());
            }
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (child_)
                child_->updateOffset(offset);
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        [[nodiscard]] constexpr BoxConstraints innerConstraints(
            BoxConstraints c) const noexcept
        {
            constexpr auto inf = std::numeric_limits<double>::infinity();

            return BoxConstraints{
                c.minWidth(),
                c.maxWidth() == inf ? maxWidth_ : c.maxWidth(),
                c.minHeight(),
                c.maxHeight() == inf ? maxHeight_ : c.maxHeight(),
            };
        }

        double maxWidth_;
        double maxHeight_;
        std::unique_ptr<Widget> child_;
    };
    struct LimitedBoxBuild
    {
        constexpr explicit LimitedBoxBuild(std::string key) noexcept
            : key_(std::move(key))
        {
        }

        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<LimitedBoxWidget>(std::move(key_),
                                                      std::move(renderObject_), maxWidth_,
                                                      maxHeight_, std::move(child_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }

        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }

        constexpr auto &maxWidth(double maxWidth) noexcept
        {
            maxWidth_ = maxWidth;
            return *this;
        }

        constexpr auto &maxHeight(double maxHeight) noexcept
        {
            maxHeight_ = maxHeight;
            return *this;
        }

        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }

        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        static constexpr auto inf = std::numeric_limits<double>::infinity();

        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        double maxWidth_{inf};
        double maxHeight_{inf};
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto LimitedBox(std::string key = {}) noexcept // NOLINT
    {
        return LimitedBoxBuild{std::move(key)};
    }

    // =========================================================================
    // AspectRatio
    //
    // 语义（对应 Flutter RenderAspectRatio）：
    //   aspectRatio = width / height，必须 > 0。
    //
    //   1. 先把宽度设成 maxWidth；若宽度无界，则取 height * aspectRatio
    //      （height = maxHeight）或者 0（两轴都无界）。
    //   2. 由 width 推出 height = width / aspectRatio。
    //   3. 依次做 4 步“夹取修正”，保证 height ∈ [minH, maxH] 且 width ∈ [minW, maxW]：
    //        · height > maxHeight  → 用 maxHeight 反推 width
    //        · width  < minWidth   → 用 minWidth  反推 height
    //        · height < minHeight  → 用 minHeight 反推 width
    //   4. size = c.constrain(Size(width, height))
    //   5. child 用 BoxConstraints::tight(size) 布局（保证子级不会改变比例）
    //
    //   无 child 时：size = c.smallest()。
    // =========================================================================
    struct AspectRatioWidget : Widget
    {
        // NOLINTBEGIN
        constexpr AspectRatioWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                    double aspectRatio,
                                    std::unique_ptr<Widget> child) noexcept // NOLINTEND
            : Widget(std::move(key), std::move(ro)), aspectRatio_{aspectRatio},
              child_{std::move(child)}
        {
            assert(aspectRatio_ > 0.0);
        }

        constexpr void layout(BoxConstraints c) override
        {
            if (!child_)
            {
                Self().size = c.smallest();
                return;
            }

            // ── 1. 决定初始宽度
            double width = c.maxWidth();
            if (!c.hasBoundedWidth())
            {
                width = c.hasBoundedHeight() ? c.maxHeight() * aspectRatio_ : 0.0;
            }

            // ── 2. 由宽度反推高度
            double height = width / aspectRatio_;

            // ── 3. 四步夹取修正（顺序与 Flutter 完全一致）
            if (height > c.maxHeight())
            {
                height = c.maxHeight();
                width = height * aspectRatio_;
            }
            if (width < c.minWidth())
            {
                width = c.minWidth();
                height = width / aspectRatio_;
            }
            if (height < c.minHeight())
            {
                height = c.minHeight();
                width = height * aspectRatio_;
            }

            // ── 4. 自身尺寸 = 约束夹取后的 (w, h)
            Self().size = c.constrain(Size{width, height});

            // ── 5. child 用 tight 约束布局（保证 child 内部不改变比例）
            child_->layout(BoxConstraints::tight(Self().size));
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (child_)
            {
                // AspectRatio 无 margin/padding，child 与自身同原点
                child_->updateOffset(offset);
            }
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        double aspectRatio_;
        std::unique_ptr<Widget> child_;
    };
    struct AspectRatioBuild
    {
        constexpr explicit AspectRatioBuild(std::string key, double aspectRatio) noexcept
            : key_(std::move(key)), aspectRatio_{aspectRatio}
        {
        }

        explicit operator std::unique_ptr<Widget>()
        {
            if (!(aspectRatio_ > 0.0))
                throw std::logic_error{"AspectRatio requires aspectRatio > 0"};
            return std::make_unique<AspectRatioWidget>(std::move(key_),
                                                       std::move(renderObject_),
                                                       aspectRatio_, std::move(child_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }

        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }

        constexpr auto &aspectRatio(double aspectRatio) noexcept
        {
            aspectRatio_ = aspectRatio;
            return *this;
        }

        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        double aspectRatio_;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto AspectRatio(std::string key,
                                      double aspectRatio) noexcept // NOLINT
    {
        return AspectRatioBuild{std::move(key), aspectRatio};
    }

    // =========================================================================
    // FractionallySizedBox
    //
    // 语义（对应 Flutter RenderFractionallySizedOverflowBox）：
    //   widthFactor  != null → child 收到严格宽度约束 = maxWidth * widthFactor
    //   widthFactor  == null → child 原样继承父的宽度约束
    //   heightFactor != null → child 收到严格高度约束 = maxHeight * heightFactor
    //   heightFactor == null → child 原样继承父的高度约束
    //
    //   自身尺寸 = c.constrain(child.size)（可能比 child 小，从而产生溢出）
    //   child 相对自身按 alignment 对齐
    // =========================================================================
    struct FractionallySizedBoxWidget : Widget
    {
        // NOLINTBEGIN
        constexpr FractionallySizedBoxWidget(
            std::string key, std::unique_ptr<RenderObject> ro, Alignment alignment,
            std::optional<double> widthFactor, std::optional<double> heightFactor,
            std::unique_ptr<Widget> child) noexcept // NOLINTEND
            : Widget(std::move(key), std::move(ro)), alignment_{alignment},
              widthFactor_{widthFactor}, heightFactor_{heightFactor},
              child_{std::move(child)}
        {
            assert(!widthFactor_.has_value() || *widthFactor_ >= 0.0);
            assert(!heightFactor_.has_value() || *heightFactor_ >= 0.0);
        }

        constexpr void layout(BoxConstraints c) override
        {
            const BoxConstraints inner = innerConstraints(c);

            if (child_)
            {
                Widget &childRef = *child_;

                // 1. child 用「按比例缩放后的约束」布局
                childRef.layout(inner);

                // 2. 自身尺寸 = 父约束夹取 child.size
                //    （若 widthFactor > 1，child 溢出，自身被夹回 maxWidth）
                Self().size = c.constrain(childRef.size);
            }
            else
            {
                // 3. 无 child：取缩放后约束下的最小尺寸（与 Flutter 一致）
                Self().size = c.constrain(inner.smallest());
            }
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (!child_)
                return;

            Widget &childRef = *child_;

            // free 值可能为负 → child 溢出时按 alignment 反向偏移（与 Flutter 溢出行为一致）
            const double freeW = Self().size.width - childRef.size.width;
            const double freeH = Self().size.height - childRef.size.height;

            const double dx = offset.x + freeW * (alignment_.x + 1.0) * 0.5;
            const double dy = offset.y + freeH * (alignment_.y + 1.0) * 0.5;

            childRef.updateOffset({dx, dy});
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        // 对应 Flutter 的 RenderFractionallySizedOverflowBox._getInnerConstraints
        [[nodiscard]] constexpr BoxConstraints innerConstraints(
            BoxConstraints c) const noexcept
        {
            double minWidth = c.minWidth();
            double maxWidth = c.maxWidth();
            if (widthFactor_.has_value())
            {
                const double width = maxWidth * (*widthFactor_);
                minWidth = width;
                maxWidth = width;
            }

            double minHeight = c.minHeight();
            double maxHeight = c.maxHeight();
            if (heightFactor_.has_value())
            {
                const double height = maxHeight * (*heightFactor_);
                minHeight = height;
                maxHeight = height;
            }

            return BoxConstraints{minWidth, maxWidth, minHeight, maxHeight};
        }

        Alignment alignment_;
        std::optional<double> widthFactor_;
        std::optional<double> heightFactor_;
        std::unique_ptr<Widget> child_;
    };

    struct FractionallySizedBoxBuild
    {
        constexpr explicit FractionallySizedBoxBuild(std::string key) noexcept
            : key_(std::move(key))
        {
        }

        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<FractionallySizedBoxWidget>(
                std::move(key_), std::move(renderObject_), alignment_, widthFactor_,
                heightFactor_, std::move(child_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }

        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }

        constexpr auto &alignment(Alignment alignment) noexcept
        {
            alignment_ = alignment;
            return *this;
        }

        constexpr auto &widthFactor(double factor) noexcept
        {
            widthFactor_ = factor;
            return *this;
        }

        constexpr auto &heightFactor(double factor) noexcept
        {
            heightFactor_ = factor;
            return *this;
        }

        constexpr auto &clearWidthFactor() noexcept
        {
            widthFactor_.reset();
            return *this;
        }

        constexpr auto &clearHeightFactor() noexcept
        {
            heightFactor_.reset();
            return *this;
        }

        constexpr auto &child(std::unique_ptr<Widget> child) noexcept
        {
            child_ = std::move(child);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        Alignment alignment_ = Alignment::center;
        std::optional<double> widthFactor_;
        std::optional<double> heightFactor_;
        std::unique_ptr<Widget> child_;
    };

    static constexpr auto FractionallySizedBox(std::string key = {}) noexcept // NOLINT
    {
        return FractionallySizedBoxBuild{std::move(key)};
    }

    // ===============================================================================================
    // flex 模式 [start]
    // ===============================================================================================
    // =========================================================================
    // FlexInfo —— Flex 对每个子节点的记账信息
    // 与 children_ 一一对应，仅存在于 Flex 内部，不进 Widget 抽象
    // =========================================================================
    struct FlexInfo
    {
        int flex = 0;                 // 0 表示非弹性
        FlexFit fit = FlexFit::tight; // flex > 0 时才有意义
    };

    //NOTE: Spacer 引入 takeChild。 这是部分flex 语义的。因为这些标签是有关联的。因为CPP和dart是不一样的
    // =========================================================================
    // FlexChildBuilder concept：任何能向 Flex 贡献 (child, flex, fit) 的构建器
    // =========================================================================
    template <typename B>
    concept FlexChildBuilder = requires(B &b) {
        { b.flexValue() } -> std::convertible_to<int>;
        { b.fitValue() } -> std::convertible_to<FlexFit>;
        { b.takeChild() } -> std::convertible_to<std::unique_ptr<Widget>>;
    };

    // =========================================================================
    // FlexibleBuild —— 构建期 DSL，运行时不是 Widget
    // 通过 FlexBuild::addChild(FlexibleBuild&) 被解包为 (child, flex, fit)
    // =========================================================================
    struct FlexibleBuild
    {
        constexpr explicit FlexibleBuild(std::string key = {}) noexcept
            : key_(std::move(key))
        {
        }

        constexpr auto &key(std::string k) noexcept
        {
            key_ = std::move(k);
            return *this;
        }
        constexpr auto &flex(int f) noexcept
        {
            flex_ = f;
            return *this;
        }
        constexpr auto &fit(FlexFit f) noexcept
        {
            fit_ = f;
            return *this;
        }

        constexpr auto &child(std::unique_ptr<Widget> c) noexcept
        {
            child_ = std::move(c);
            return *this;
        }
        constexpr auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

        // 供 FlexBuild 使用
        [[nodiscard]] constexpr int flexValue() const noexcept
        {
            return flex_;
        }
        [[nodiscard]] constexpr FlexFit fitValue() const noexcept
        {
            return fit_;
        }
        [[nodiscard]] std::unique_ptr<Widget> takeChild() noexcept
        {
            return std::move(child_);
        }

      private:
        std::string key_;
        int flex_ = 1;
        FlexFit fit_ = FlexFit::loose; // Flutter 默认 loose
        std::unique_ptr<Widget> child_;
    };

    struct FlexWidget : Widget
    {
        constexpr FlexWidget(std::string key, std::unique_ptr<RenderObject> ro,
                             Axis direction, MainAxisAlignment mainAxisAlignment,
                             MainAxisSize mainAxisSize,
                             CrossAxisAlignment crossAxisAlignment,
                             std::optional<TextDirection> textDirection,
                             VerticalDirection verticalDirection,
                             std::optional<TextBaseline> textBaseline,
                             std::vector<std::unique_ptr<Widget>> children,
                             std::vector<FlexInfo> flexes) noexcept
            : Widget(std::move(key), std::move(ro)), direction_{direction},
              mainAxisAlignment_{mainAxisAlignment}, mainAxisSize_{mainAxisSize},
              crossAxisAlignment_{crossAxisAlignment}, textDirection_{textDirection},
              verticalDirection_{verticalDirection}, textBaseline_{textBaseline},
              children_{std::move(children)}, flexes_{std::move(flexes)}
        {
            assert(crossAxisAlignment_ != CrossAxisAlignment::baseline ||
                   textBaseline_.has_value());
            assert(children_.size() == flexes_.size());
        }

        constexpr void layout(BoxConstraints c) override
        {
            constexpr auto inf = std::numeric_limits<double>::infinity();
            const bool h = direction_ == Axis::horizontal;
            const double maxMain = h ? c.maxWidth() : c.maxHeight();
            const double maxCross = h ? c.maxHeight() : c.maxWidth();
            const bool canFlex = std::isfinite(maxMain);
            const bool stretch = crossAxisAlignment_ == CrossAxisAlignment::stretch;

            // ── 空 children 边界 ────────────────────────────────────────
            if (children_.empty())
            {
                const double main =
                    (mainAxisSize_ == MainAxisSize::max && canFlex) ? maxMain : 0.0;
                Self().size = c.constrain(h ? Size{main, 0.0} : Size{0.0, main});
                return;
            }

            // ── 第 1 遍：所有非弹性子节点用「主轴无界」约束 layout ──────
            int totalFlex = 0;
            double allocated = 0.0;
            double maxChildCross = 0.0;
            size_t lastFlexIdx = SIZE_MAX;

            for (size_t i = 0; i < children_.size(); ++i)
            {
                if (flexes_[i].flex > 0)
                {
                    totalFlex += flexes_[i].flex;
                    lastFlexIdx = i;
                }
                else
                {
                    const BoxConstraints cc =
                        h ? BoxConstraints{0.0, inf, stretch ? maxCross : 0.0, maxCross}
                          : BoxConstraints{stretch ? maxCross : 0.0, maxCross, 0.0, inf};
                    children_[i]->layout(cc);
                    allocated += h ? children_[i]->size.width : children_[i]->size.height;
                    const double cs =
                        h ? children_[i]->size.height : children_[i]->size.width;
                    if (cs > maxChildCross)
                        maxChildCross = cs;
                }
            }

            // ── 第 2 遍：把剩余主轴按 flex 分配，tight/loose 决定 min ───
            const double freeSpace = std::max(0.0, (canFlex ? maxMain : 0.0) - allocated);
            double allocatedFlexSpace = 0.0;

            if (totalFlex > 0)
            {
                const double spacePerFlex = canFlex ? (freeSpace / totalFlex) : inf;

                for (size_t i = 0; i < children_.size(); ++i)
                {
                    if (flexes_[i].flex <= 0)
                        continue;

                    const double maxChildExtent = !canFlex ? inf
                                                  : (i == lastFlexIdx)
                                                      ? (freeSpace - allocatedFlexSpace)
                                                      : (spacePerFlex * flexes_[i].flex);

                    const double minChildExtent =
                        (flexes_[i].fit == FlexFit::tight) ? maxChildExtent : 0.0;

                    const double minCrossSize = stretch ? maxCross : 0.0;
                    const BoxConstraints cc =
                        h ? BoxConstraints{minChildExtent, maxChildExtent, minCrossSize,
                                           maxCross}
                          : BoxConstraints{minCrossSize, maxCross, minChildExtent,
                                           maxChildExtent};
                    children_[i]->layout(cc);

                    allocated += h ? children_[i]->size.width : children_[i]->size.height;
                    allocatedFlexSpace += maxChildExtent;
                    const double cs =
                        h ? children_[i]->size.height : children_[i]->size.width;
                    if (cs > maxChildCross)
                        maxChildCross = cs;
                }
            }

            // ── 自身尺寸 ────────────────────────────────────────────────
            const double idealMain =
                (mainAxisSize_ == MainAxisSize::max && canFlex) ? maxMain : allocated;
            const double idealCross = stretch ? maxCross : maxChildCross;

            Self().size = c.constrain(h ? Size{idealMain, idealCross}
                                        : Size{idealCross, idealMain});
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (children_.empty())
                return;

            const bool h = direction_ == Axis::horizontal;
            const double selfMain = h ? Self().size.width : Self().size.height;
            const double selfCross = h ? Self().size.height : Self().size.width;

            double allocated = 0.0;
            for (auto &child : children_)
                allocated += h ? child->size.width : child->size.height;

            const double remaining = std::max(0.0, selfMain - allocated);
            const auto n = static_cast<double>(children_.size());

            double lead = 0.0, between = 0.0;
            switch (mainAxisAlignment_)
            {
            case MainAxisAlignment::start:
                break;
            case MainAxisAlignment::end:
                lead = remaining;
                break;
            case MainAxisAlignment::center:
                lead = remaining / 2.0;
                break;
            case MainAxisAlignment::spaceBetween:
                between = (n > 1.0) ? remaining / (n - 1.0) : 0.0;
                break;
            case MainAxisAlignment::spaceAround:
                between = remaining / n;
                lead = between / 2.0;
                break;
            case MainAxisAlignment::spaceEvenly:
                between = remaining / (n + 1.0);
                lead = between;
                break;
            }

            const bool startTopLeftMain =
                h ? (textDirection_.value_or(TextDirection::ltr) == TextDirection::ltr)
                  : (verticalDirection_ == VerticalDirection::down);
            const bool startTopLeftCross =
                h ? (verticalDirection_ == VerticalDirection::down)
                  : (textDirection_.value_or(TextDirection::ltr) == TextDirection::ltr);
            const bool flipMain = !startTopLeftMain;
            const bool flipCross = !startTopLeftCross;

            double cursor = lead;
            for (auto &child : children_)
            {
                const double childMain = h ? child->size.width : child->size.height;
                const double childCross = h ? child->size.height : child->size.width;

                const double lm = cursor;
                double lc = 0.0;
                switch (crossAxisAlignment_)
                {
                case CrossAxisAlignment::start:
                case CrossAxisAlignment::baseline:
                case CrossAxisAlignment::stretch:
                    lc = 0.0;
                    break;
                case CrossAxisAlignment::end:
                    lc = selfCross - childCross;
                    break;
                case CrossAxisAlignment::center:
                    lc = (selfCross - childCross) / 2.0;
                    break;
                }

                const double am = flipMain ? selfMain - lm - childMain : lm;
                const double ac = flipCross ? selfCross - lc - childCross : lc;

                double dx, dy;
                if (h)
                {
                    dx = offset.x + am;
                    dy = offset.y + ac;
                }
                else
                {
                    dx = offset.x + ac;
                    dy = offset.y + am;
                }

                child->updateOffset({dx, dy});
                cursor += childMain + between;
            }
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            return children_;
        }

      private:
        Axis direction_;
        MainAxisAlignment mainAxisAlignment_;
        MainAxisSize mainAxisSize_;
        CrossAxisAlignment crossAxisAlignment_;
        std::optional<TextDirection> textDirection_;
        VerticalDirection verticalDirection_;
        std::optional<TextBaseline> textBaseline_;
        std::vector<std::unique_ptr<Widget>> children_;
        std::vector<FlexInfo> flexes_; // 与 children_ 一一对应
    };
    struct FlexBuild
    {
        constexpr FlexBuild(std::string key) noexcept : key_(std::move(key)) {}

        constexpr explicit operator std::unique_ptr<Widget>()
        {
            if (!direction_)
                throw std::logic_error{"Flex requires direction value"};
            return std::make_unique<FlexWidget>(
                std::move(key_), std::move(renderObject_), *direction_,
                mainAxisAlignment_, mainAxisSize_, crossAxisAlignment_, textDirection_,
                verticalDirection_, textBaseline_, std::move(children_),
                std::move(flexes_));
        }

        constexpr auto &key(std::string key) noexcept
        {
            key_ = std::move(key);
            return *this;
        }
        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        constexpr auto &direction(Axis v) noexcept
        {
            direction_ = v;
            return *this;
        }
        constexpr auto &mainAxisAlignment(MainAxisAlignment v) noexcept
        {
            mainAxisAlignment_ = v;
            return *this;
        }
        constexpr auto &mainAxisSize(MainAxisSize v) noexcept
        {
            mainAxisSize_ = v;
            return *this;
        }
        constexpr auto &crossAxisAlignment(CrossAxisAlignment v) noexcept
        {
            crossAxisAlignment_ = v;
            return *this;
        }
        constexpr auto &textDirection(TextDirection v) noexcept
        {
            textDirection_ = v;
            return *this;
        }
        constexpr auto &clearTextDirection() noexcept
        {
            textDirection_.reset();
            return *this;
        }
        constexpr auto &verticalDirection(VerticalDirection v) noexcept
        {
            verticalDirection_ = v;
            return *this;
        }
        constexpr auto &textBaseline(TextBaseline v) noexcept
        {
            textBaseline_ = v;
            return *this;
        }

        // =====================================================================
        // ── FlexBuild::addChild 三个重载 ─────────────────────────────────
        // (1) 普通子 Widget：flex = 0
        constexpr auto &addChild(std::unique_ptr<Widget> child) noexcept
        {
            children_.push_back(std::move(child));
            flexes_.push_back(FlexInfo{.flex = 0, .fit = FlexFit::tight});
            return *this;
        }
        // (2) WidgetBuild 概念（如 SizedBoxBuild / PaddingBuild …）：转成 Widget 走 (1)
        constexpr auto &addChild(WidgetBuild auto &&b) noexcept
        {
            return addChild(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }
        // (3) FlexibleBuild / ExpandedBuild / SpacerBuild：解包为 (child, flex, fit)
        template <FlexChildBuilder B>
        constexpr auto &addChild(B &&fb) noexcept
        {
            children_.push_back(fb.takeChild());
            flexes_.push_back(FlexInfo{fb.flexValue(), fb.fitValue()});
            return *this;
        }
        // =====================================================================

        // ── Flexible DSL：解包为 (child, flex, fit) ──────────────────
        constexpr auto &addChild(FlexibleBuild &fb) noexcept
        {
            children_.push_back(fb.takeChild());
            flexes_.push_back(FlexInfo{fb.flexValue(), fb.fitValue()});
            return *this;
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        std::optional<Axis> direction_;
        MainAxisAlignment mainAxisAlignment_ = MainAxisAlignment::start;
        MainAxisSize mainAxisSize_ = MainAxisSize::max;
        CrossAxisAlignment crossAxisAlignment_ = CrossAxisAlignment::center;
        std::optional<TextDirection> textDirection_;
        VerticalDirection verticalDirection_ = VerticalDirection::down;
        std::optional<TextBaseline> textBaseline_;
        std::vector<std::unique_ptr<Widget>> children_;
        std::vector<FlexInfo> flexes_;
    };
    static constexpr auto Flex(std::string key = {}) noexcept // NOLINT
    {
        return FlexBuild{std::move(key)};
    }

    // ===============================================================================================
    // Row / Column —— Flex 的语法糖
    //
    // 语义（对应 Dart 的 Row / Column）：
    //   Row    = Flex(direction: Axis::horizontal)
    //   Column = Flex(direction: Axis::vertical)
    //
    // 方向是固定值，调用方不可覆盖；其余字段（mainAxisAlignment / mainAxisSize /
    // crossAxisAlignment / textDirection / verticalDirection / textBaseline / children）
    // 全部继承自 FlexBuild。
    // ===============================================================================================
    struct RowBuild : FlexBuild
    {
        constexpr RowBuild(std::string key) noexcept : FlexBuild(std::move(key))
        {
            FlexBuild::direction(Axis::horizontal);
        }
        // Row 方向固定为 horizontal：删掉继承来的 direction() 以禁止覆盖
        FlexBuild &direction(Axis) noexcept = delete;
    };
    struct ColumnBuild : FlexBuild
    {
        constexpr ColumnBuild(std::string key) noexcept : FlexBuild(std::move(key))
        {
            FlexBuild::direction(Axis::vertical);
        }
        // Column 方向固定为 vertical：删掉继承来的 direction() 以禁止覆盖
        FlexBuild &direction(Axis) noexcept = delete;
    };
    static constexpr auto Row(std::string key = {}) noexcept // NOLINT
    {
        return RowBuild{std::move(key)};
    }
    static constexpr auto Column(std::string key = {}) noexcept // NOLINT
    {
        return ColumnBuild{std::move(key)};
    }

    //NOTE: ParentDataWidget<FlexParentData> 的解决是，引入 FlexibleBuild 重构 flex. 当前和flutter的有点不一样了。但是 FlexInfo 将传递方便很多。影响访问是明确的
    static constexpr auto Flexible(std::string key = {}) noexcept // NOLINT
    {
        return FlexibleBuild{std::move(key)};
    }

    // =========================================================================
    // ExpandedBuild —— Flexible(fit: FlexFit.tight) 的语法糖
    // 复用 FlexibleBuild 的全部字段与解包逻辑，只把 fit 锁死为 tight
    // =========================================================================
    struct ExpandedBuild : FlexibleBuild
    {
        constexpr explicit ExpandedBuild(std::string key = {}) noexcept
            : FlexibleBuild(std::move(key))
        {
            FlexibleBuild::fit(FlexFit::tight);
        }

        // 禁止外部覆盖 fit：Expanded 的语义就是 tight
        FlexibleBuild &fit(FlexFit) noexcept = delete;
    };
    static constexpr auto Expanded(std::string key = {}) noexcept // NOLINT
    {
        return ExpandedBuild{std::move(key)};
    }

    // NOTE: Spacer 生成一个携带 key 的 0×0 SizedBoxWidget，同时把 (flex, tight) 交给 Flex 记账。
    // NOTE: 唯一的改动是把 FlexBuild::addChild(FlexibleBuild&) 泛化成 concept 重载，让 Spacer 也能走同一条路

    // =========================================================================
    // SpacerBuild —— Spacer 的等价物
    // 运行时树里生成一个真实存在的、携带 key 的 0×0 SizedBoxWidget；
    // 同时以 (flex, FlexFit::tight) 参与 Flex 的记账。
    // =========================================================================
    struct SpacerBuild
    {
        constexpr explicit SpacerBuild(std::string key = {}) noexcept
            : key_(std::move(key))
        {
            assert(flex_ > 0); // Dart: assert(flex > 0)
        }

        constexpr auto &key(std::string k) noexcept
        {
            key_ = std::move(k);
            return *this;
        }

        constexpr auto &flex(int f) noexcept
        {
            assert(f > 0); // Dart: assert(flex > 0)
            flex_ = f;
            return *this;
        }

        // ── 供 FlexBuild 解包（与 FlexibleBuild 相同接口）──────────────
        [[nodiscard]] constexpr int flexValue() const noexcept
        {
            return flex_;
        }
        [[nodiscard]] constexpr FlexFit fitValue() const noexcept
        {
            return FlexFit::tight;
        }

        [[nodiscard]] std::unique_ptr<Widget> takeChild() noexcept
        {
            // 0×0 空盒子，key 由 Spacer 提供
            return std::make_unique<SizedBoxWidget>(std::move(key_), nullptr,
                                                    std::nullopt, std::nullopt, nullptr);
        }

      private:
        std::string key_;
        int flex_ = 1;
    };
    static constexpr auto Spacer(std::string key = {}) noexcept // NOLINT
    {
        return SpacerBuild{std::move(key)};
    }

    enum class WrapAlignment : std::uint8_t
    {
        start,
        end,
        center,
        spaceBetween,
        spaceAround,
        spaceEvenly
    };
    enum class WrapCrossAlignment : std::uint8_t
    {
        start,
        end,
        center
    };
    struct WrapWidget : Widget
    {
        // NOLINTBEGIN
        constexpr WrapWidget(std::string key, std::unique_ptr<RenderObject> ro,
                             Axis direction, WrapAlignment alignment, double spacing,
                             WrapAlignment runAlignment, double runSpacing,
                             WrapCrossAlignment crossAxisAlignment,
                             std::optional<TextDirection> textDirection,
                             VerticalDirection verticalDirection,
                             std::vector<std::unique_ptr<Widget>> children) noexcept
            : Widget(std::move(key), std::move(ro)), direction_{direction},
              alignment_{alignment}, spacing_{spacing}, runAlignment_{runAlignment},
              runSpacing_{runSpacing}, crossAxisAlignment_{crossAxisAlignment},
              textDirection_{textDirection}, verticalDirection_{verticalDirection},
              children_{std::move(children)} // NOLINTEND
        {
        }

        constexpr void layout(BoxConstraints c) override
        {
            constexpr auto inf = std::numeric_limits<double>::infinity();
            const bool h = direction_ == Axis::horizontal;
            const double maxMain = h ? c.maxWidth() : c.maxHeight();

            // ── 空 children：返回 constraints.smallest ────────────────
            if (children_.empty())
            {
                Self().size = c.smallest();
                runs_.clear();
                return;
            }

            // ── flip 判定（严格按 RenderWrap.performLayout）────────────
            flipMainAxis_ =
                h ? (textDirection_.value_or(TextDirection::ltr) == TextDirection::rtl)
                  : (verticalDirection_ == VerticalDirection::up);
            flipCrossAxis_ =
                h ? (verticalDirection_ == VerticalDirection::up)
                  : (textDirection_.value_or(TextDirection::ltr) == TextDirection::rtl);

            // ── 子节点约束：只约束主轴 max，其他无界 ──────────────────
            const BoxConstraints childConstraints =
                h ? BoxConstraints{0.0, maxMain, 0.0, inf}
                  : BoxConstraints{0.0, inf, 0.0, maxMain};

            // ── 阶段 1：逐个子节点布局并分组为 runs ───────────────────
            runs_.clear();
            double runMain = 0.0;
            double runCross = 0.0;
            size_t runStart = 0;
            int childCount = 0;
            double mainAxisExtent = 0.0;
            double crossAxisExtent = 0.0;

            for (size_t i = 0; i < children_.size(); ++i)
            {
                auto &child = children_[i];
                child->layout(childConstraints);

                const double childMain = h ? child->size.width : child->size.height;
                const double childCross = h ? child->size.height : child->size.width;

                // 换行判定：runMain + spacing + childMain > mainAxisLimit
                if (childCount > 0 && runMain + spacing_ + childMain > maxMain)
                {
                    mainAxisExtent = std::max(mainAxisExtent, runMain);
                    crossAxisExtent += runCross;
                    if (!runs_.empty())
                        crossAxisExtent += runSpacing_;
                    runs_.push_back(RunInfo{runMain, runCross, runStart,
                                            static_cast<size_t>(childCount)});
                    runMain = 0.0;
                    runCross = 0.0;
                    childCount = 0;
                    runStart = i;
                }

                runMain += childMain;
                if (childCount > 0)
                    runMain += spacing_;
                runCross = std::max(runCross, childCross);
                ++childCount;
            }
            // flush 最后一个 run
            if (childCount > 0)
            {
                mainAxisExtent = std::max(mainAxisExtent, runMain);
                crossAxisExtent += runCross;
                if (!runs_.empty())
                    crossAxisExtent += runSpacing_;
                runs_.push_back(RunInfo{runMain, runCross, runStart,
                                        static_cast<size_t>(childCount)});
            }

            // ── 阶段 2：自身尺寸 ──────────────────────────────────────
            Self().size = c.constrain(h ? Size{mainAxisExtent, crossAxisExtent}
                                        : Size{crossAxisExtent, mainAxisExtent});

            // ── 缓存给 updateOffset 用 ────────────────────────────────
            containerMainExt_ = h ? Self().size.width : Self().size.height;
            containerCrossExt_ = h ? Self().size.height : Self().size.width;
            totalMainExt_ = mainAxisExtent;
            totalCrossExt_ = crossAxisExtent;
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (children_.empty() || runs_.empty())
                return;

            const bool h = direction_ == Axis::horizontal;

            // ── runs 在交叉轴对齐 ────────────────────────────────────
            const double crossAxisFreeSpace =
                std::max(0.0, containerCrossExt_ - totalCrossExt_);
            const int runCount = static_cast<int>(runs_.size());

            double runLeadingSpace = 0.0;
            double runBetweenSpace = 0.0;
            switch (runAlignment_)
            {
            case WrapAlignment::start:
                break;
            case WrapAlignment::end:
                runLeadingSpace = crossAxisFreeSpace;
                break;
            case WrapAlignment::center:
                runLeadingSpace = crossAxisFreeSpace / 2.0;
                break;
            case WrapAlignment::spaceBetween:
                runBetweenSpace =
                    runCount > 1 ? crossAxisFreeSpace / (runCount - 1) : 0.0;
                break;
            case WrapAlignment::spaceAround:
                runBetweenSpace = crossAxisFreeSpace / runCount;
                runLeadingSpace = runBetweenSpace / 2.0;
                break;
            case WrapAlignment::spaceEvenly:
                runBetweenSpace = crossAxisFreeSpace / (runCount + 1);
                runLeadingSpace = runBetweenSpace;
                break;
            }
            runBetweenSpace += runSpacing_; // ← 基础 runSpacing

            double crossAxisOffset =
                flipCrossAxis_ ? containerCrossExt_ - runLeadingSpace : runLeadingSpace;

            for (int i = 0; i < runCount; ++i)
            {
                const auto &run = runs_[i];
                const double runMain = run.mainSize;
                const double runCross = run.crossSize;
                const int cnt = static_cast<int>(run.childCount);

                // ── run 内主轴对齐 ────────────────────────────────────
                const double mainAxisFreeSpace =
                    std::max(0.0, containerMainExt_ - runMain);

                double childLeadingSpace = 0.0;
                double childBetweenSpace = 0.0;
                switch (alignment_)
                {
                case WrapAlignment::start:
                    break;
                case WrapAlignment::end:
                    childLeadingSpace = mainAxisFreeSpace;
                    break;
                case WrapAlignment::center:
                    childLeadingSpace = mainAxisFreeSpace / 2.0;
                    break;
                case WrapAlignment::spaceBetween:
                    childBetweenSpace = cnt > 1 ? mainAxisFreeSpace / (cnt - 1) : 0.0;
                    break;
                case WrapAlignment::spaceAround:
                    childBetweenSpace = mainAxisFreeSpace / cnt;
                    childLeadingSpace = childBetweenSpace / 2.0;
                    break;
                case WrapAlignment::spaceEvenly:
                    childBetweenSpace = mainAxisFreeSpace / (cnt + 1);
                    childLeadingSpace = childBetweenSpace;
                    break;
                }
                childBetweenSpace += spacing_; // ← 基础 spacing

                double childMainPosition = flipMainAxis_
                                               ? containerMainExt_ - childLeadingSpace
                                               : childLeadingSpace;

                // flipCrossAxis 时，run 的交叉轴起点先向下/向上移动一个 runCross
                if (flipCrossAxis_)
                    crossAxisOffset -= runCross;

                for (size_t k = 0; k < run.childCount; ++k)
                {
                    auto &child = children_[run.startIdx + k];
                    const double childMain = h ? child->size.width : child->size.height;
                    const double childCross = h ? child->size.height : child->size.width;

                    // ── run 内交叉轴对齐（考虑 flipCrossAxis）────────
                    const double freeSpace = runCross - childCross;
                    double childCrossOffset = 0.0;
                    switch (crossAxisAlignment_)
                    {
                    case WrapCrossAlignment::start:
                        childCrossOffset = flipCrossAxis_ ? freeSpace : 0.0;
                        break;
                    case WrapCrossAlignment::end:
                        childCrossOffset = flipCrossAxis_ ? 0.0 : freeSpace;
                        break;
                    case WrapCrossAlignment::center:
                        childCrossOffset = freeSpace / 2.0;
                        break;
                    }

                    // flipMainAxis 时，主轴位置先回退一个 childMain
                    if (flipMainAxis_)
                        childMainPosition -= childMain;

                    const double mPos = childMainPosition;
                    const double cPos = crossAxisOffset + childCrossOffset;

                    double dx, dy;
                    if (h)
                    {
                        dx = offset.x + mPos;
                        dy = offset.y + cPos;
                    }
                    else
                    {
                        dx = offset.x + cPos;
                        dy = offset.y + mPos;
                    }

                    child->updateOffset({dx, dy});

                    if (flipMainAxis_)
                        childMainPosition -= childBetweenSpace;
                    else
                        childMainPosition += childMain + childBetweenSpace;
                }

                // ── 进入下一个 run ───────────────────────────────────
                if (flipCrossAxis_)
                    crossAxisOffset -= runBetweenSpace;
                else
                    crossAxisOffset += runCross + runBetweenSpace;
            }
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            return children_;
        }

      private:
        struct RunInfo
        {
            double mainSize;   // 该 run 的主轴尺寸（含 run 内 spacing）
            double crossSize;  // 该 run 的交叉轴尺寸
            size_t startIdx;   // children_ 中的起始下标
            size_t childCount; // 该 run 中子节点数
        };

        Axis direction_;
        WrapAlignment alignment_;
        double spacing_;
        WrapAlignment runAlignment_;
        double runSpacing_;
        WrapCrossAlignment crossAxisAlignment_;
        std::optional<TextDirection> textDirection_;
        VerticalDirection verticalDirection_;
        std::vector<std::unique_ptr<Widget>> children_;

        // layout 阶段填充；updateOffset 阶段读取
        std::vector<RunInfo> runs_;
        bool flipMainAxis_ = false;
        bool flipCrossAxis_ = false;
        double containerMainExt_ = 0.0;  // 自身尺寸在主轴的投影（constrain 后）
        double containerCrossExt_ = 0.0; // 自身尺寸在交叉轴的投影（constrain 后）
        double totalMainExt_ = 0.0;      // 所有 run 累加主轴尺寸
        double totalCrossExt_ = 0.0;     // 所有 run 累加交叉轴尺寸（含 runSpacing）
    };
    struct WrapBuild
    {
        constexpr explicit WrapBuild(std::string key = {}) noexcept : key_(std::move(key))
        {
        }

        constexpr auto &key(std::string k) noexcept
        {
            key_ = std::move(k);
            return *this;
        }
        constexpr auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        constexpr auto &direction(Axis v) noexcept
        {
            direction_ = v;
            return *this;
        }
        constexpr auto &alignment(WrapAlignment v) noexcept
        {
            alignment_ = v;
            return *this;
        }
        constexpr auto &spacing(double v) noexcept
        {
            spacing_ = v;
            return *this;
        }
        constexpr auto &runAlignment(WrapAlignment v) noexcept
        {
            runAlignment_ = v;
            return *this;
        }
        constexpr auto &runSpacing(double v) noexcept
        {
            runSpacing_ = v;
            return *this;
        }
        constexpr auto &crossAxisAlignment(WrapCrossAlignment v) noexcept
        {
            crossAxisAlignment_ = v;
            return *this;
        }
        constexpr auto &textDirection(TextDirection v) noexcept
        {
            textDirection_ = v;
            return *this;
        }
        constexpr auto &clearTextDirection() noexcept
        {
            textDirection_.reset();
            return *this;
        }
        constexpr auto &verticalDirection(VerticalDirection v) noexcept
        {
            verticalDirection_ = v;
            return *this;
        }

        constexpr auto &addChild(std::unique_ptr<Widget> child) noexcept
        {
            children_.push_back(std::move(child));
            return *this;
        }
        constexpr auto &addChild(WidgetBuild auto &&b) noexcept
        {
            return addChild(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

        constexpr explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<WrapWidget>(
                std::move(key_), std::move(renderObject_), direction_, alignment_,
                spacing_, runAlignment_, runSpacing_, crossAxisAlignment_, textDirection_,
                verticalDirection_, std::move(children_));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        Axis direction_ = Axis::horizontal;
        WrapAlignment alignment_ = WrapAlignment::start;
        double spacing_ = 0.0;
        WrapAlignment runAlignment_ = WrapAlignment::start;
        double runSpacing_ = 0.0;
        WrapCrossAlignment crossAxisAlignment_ = WrapCrossAlignment::start;
        std::optional<TextDirection> textDirection_;
        VerticalDirection verticalDirection_ = VerticalDirection::down;
        std::vector<std::unique_ptr<Widget>> children_;
    };
    static constexpr auto Wrap(std::string key = {}) noexcept // NOLINT
    {
        return WrapBuild{std::move(key)};
    }

    // =========================================================================
    // StackFit
    // =========================================================================
    enum class StackFit : std::uint8_t
    {
        loose,
        expand,
        passthrough
    };
    // =========================================================================
    // StackChildInfo —— Stack 对每个子节点的记账（与 children_ 平行）
    // 未设置任何属性 = 非定位；任一非 null = 定位
    // =========================================================================
    struct StackChildInfo
    {
        std::optional<double> left, top, right, bottom, width, height;

        [[nodiscard]] bool isPositioned() const noexcept
        {
            return left.has_value() || top.has_value() || right.has_value() ||
                   bottom.has_value() || width.has_value() || height.has_value();
        }
    };
    // =========================================================================
    // PositionedBuild —— Stack 的定位 DSL（构建期，运行时不是 Widget）
    // =========================================================================
    struct PositionedBuild
    {
        std::optional<double> left_, top_, right_, bottom_, width_, height_;
        std::unique_ptr<Widget> child_;

        auto &left(double v) noexcept
        {
            left_ = v;
            return *this;
        }
        auto &top(double v) noexcept
        {
            top_ = v;
            return *this;
        }
        auto &right(double v) noexcept
        {
            right_ = v;
            return *this;
        }
        auto &bottom(double v) noexcept
        {
            bottom_ = v;
            return *this;
        }
        auto &width(double v) noexcept
        {
            width_ = v;
            return *this;
        }
        auto &height(double v) noexcept
        {
            height_ = v;
            return *this;
        }

        // 便捷：四边都为 0（对应 Positioned.fill）
        auto &fill() noexcept
        {
            left_ = 0;
            top_ = 0;
            right_ = 0;
            bottom_ = 0;
            return *this;
        }

        // 便捷：fromRect(left, top, width, height)
        auto &fromRect(double l, double t, double w, double h) noexcept
        {
            left_ = l;
            top_ = t;
            width_ = w;
            height_ = h;
            return *this;
        }

        // 便捷：fromRelativeRect(left, top, right, bottom)
        auto &fromLTRB(double l, double t, double r, double b) noexcept
        {
            left_ = l;
            top_ = t;
            right_ = r;
            bottom_ = b;
            return *this;
        }

        // 便捷：directional（把 start/end 按 textDirection 解析为 left/right）
        auto &directional(TextDirection dir, double start, double top,
                          std::optional<double> end = std::nullopt,
                          std::optional<double> bottom = std::nullopt) noexcept
        {
            if (dir == TextDirection::ltr)
            {
                left_ = start;
                if (end)
                    right_ = *end;
            }
            else
            {
                right_ = start;
                if (end)
                    left_ = *end;
            }
            top_ = top;
            if (bottom)
                bottom_ = *bottom;
            return *this;
        }

        auto &child(std::unique_ptr<Widget> c) noexcept
        {
            child_ = std::move(c);
            return *this;
        }
        auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

        [[nodiscard]] StackChildInfo info() const noexcept
        {
            return StackChildInfo{left_, top_, right_, bottom_, width_, height_};
        }

        [[nodiscard]] std::unique_ptr<Widget> takeChild() noexcept
        {
            return std::move(child_);
        }
    };
    static constexpr auto Positioned() noexcept // NOLINT
    {
        return PositionedBuild{};
    }
    // =========================================================================
    // StackWidget
    // =========================================================================
    struct StackWidget : Widget
    {
        StackWidget(std::string key, std::unique_ptr<RenderObject> ro,
                    Alignment alignment, StackFit fit,
                    std::vector<std::unique_ptr<Widget>> children,
                    std::vector<StackChildInfo> infos) noexcept
            : Widget(std::move(key), std::move(ro)), alignment_{alignment}, fit_{fit},
              children_{std::move(children)}, infos_{std::move(infos)}
        {
            assert(children_.size() == infos_.size());
        }

        void layout(BoxConstraints c) override
        {
            // ── 空 children ─────────────────────────────────────────
            if (children_.empty())
            {
                const Size big = c.biggest();
                const bool finite = std::isfinite(big.width) && std::isfinite(big.height);
                Self().size = finite ? big : c.smallest();
                return;
            }

            // ── 非定位子节点的约束（按 fit 变换）────────────────────
            BoxConstraints npc;
            switch (fit_)
            {
            case StackFit::loose:
                npc = c.loosen();
                break;
            case StackFit::expand:
                npc = BoxConstraints::tight(c.biggest());
                break;
            case StackFit::passthrough:
                npc = c;
                break;
            }

            // ── 布局非定位子节点，累加最大尺寸 ─────────────────────
            bool hasNonPositioned = false;
            double width = c.minWidth();
            double height = c.minHeight();

            for (size_t i = 0; i < children_.size(); ++i)
            {
                if (!infos_[i].isPositioned())
                {
                    hasNonPositioned = true;
                    children_[i]->layout(npc);
                    width = std::max(width, children_[i]->size.width);
                    height = std::max(height, children_[i]->size.height);
                }
            }

            // ── Stack 尺寸 ─────────────────────────────────────────
            Self().size = hasNonPositioned ? Size{width, height} : c.biggest();

            // ── 布局定位子节点 ─────────────────────────────────────
            for (size_t i = 0; i < children_.size(); ++i)
            {
                if (infos_[i].isPositioned())
                    layoutPositionedChild(*children_[i], infos_[i]);
            }
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;

            for (size_t i = 0; i < children_.size(); ++i)
            {
                auto &child = children_[i];
                auto &info = infos_[i];

                double x, y;
                if (!info.isPositioned())
                {
                    const double freeW = Self().size.width - child->size.width;
                    const double freeH = Self().size.height - child->size.height;
                    x = freeW * (alignment_.x + 1.0) / 2.0;
                    y = freeH * (alignment_.y + 1.0) / 2.0;
                }
                else
                {
                    // 水平
                    if (info.left)
                        x = *info.left;
                    else if (info.right)
                        x = Self().size.width - *info.right - child->size.width;
                    else
                    {
                        const double freeW = Self().size.width - child->size.width;
                        x = freeW * (alignment_.x + 1.0) / 2.0;
                    }
                    // 垂直
                    if (info.top)
                        y = *info.top;
                    else if (info.bottom)
                        y = Self().size.height - *info.bottom - child->size.height;
                    else
                    {
                        const double freeH = Self().size.height - child->size.height;
                        y = freeH * (alignment_.y + 1.0) / 2.0;
                    }
                }

                child->updateOffset({offset.x + x, offset.y + y});
            }
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            return children_;
        }

      private:
        // 对应 RenderStack.layoutPositionedChild
        void layoutPositionedChild(Widget &child, const StackChildInfo &info)
        {
            BoxConstraints cc{0.0, BoxConstraints::inf, 0.0, BoxConstraints::inf};

            if (info.left && info.right)
            {
                const double w = Self().size.width - *info.right - *info.left;
                cc = BoxConstraints{w, w, cc.minHeight(), cc.maxHeight()};
            }
            else if (info.width)
            {
                const double w = *info.width;
                cc = BoxConstraints{w, w, cc.minHeight(), cc.maxHeight()};
            }

            if (info.top && info.bottom)
            {
                const double h = Self().size.height - *info.bottom - *info.top;
                cc = BoxConstraints{cc.minWidth(), cc.maxWidth(), h, h};
            }
            else if (info.height)
            {
                const double h = *info.height;
                cc = BoxConstraints{cc.minWidth(), cc.maxWidth(), h, h};
            }

            child.layout(cc);
        }

        Alignment alignment_ =
            Alignment::topLeft; // = AlignmentDirectional.topStart (ltr)
        StackFit fit_ = StackFit::loose;
        std::vector<std::unique_ptr<Widget>> children_;
        std::vector<StackChildInfo> infos_;
    };
    // =========================================================================
    // StackBuild / Stack
    // =========================================================================
    struct StackBuild
    {
        explicit StackBuild(std::string key = {}) noexcept : key_(std::move(key)) {}

        auto &key(std::string k) noexcept
        {
            key_ = std::move(k);
            return *this;
        }
        auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        auto &alignment(Alignment a) noexcept
        {
            alignment_ = a;
            return *this;
        }
        auto &fit(StackFit f) noexcept
        {
            fit_ = f;
            return *this;
        }

        // 非定位子节点
        auto &addChild(std::unique_ptr<Widget> child) noexcept
        {
            children_.push_back(std::move(child));
            infos_.push_back({}); // 未设置任何属性 → 非定位
            return *this;
        }
        auto &addChild(WidgetBuild auto &&b) noexcept
        {
            return addChild(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

        // 定位子节点
        auto &addChild(PositionedBuild &pb) noexcept
        {
            infos_.push_back(pb.info());
            children_.push_back(pb.takeChild());
            return *this;
        }

        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<StackWidget>(
                std::move(key_), std::move(renderObject_), alignment_, fit_,
                std::move(children_), std::move(infos_));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        Alignment alignment_ = Alignment::topLeft;
        StackFit fit_ = StackFit::loose;
        std::vector<std::unique_ptr<Widget>> children_;
        std::vector<StackChildInfo> infos_;
    };
    static constexpr auto Stack(std::string key = {}) noexcept // NOLINT
    {
        return StackBuild{std::move(key)};
    }

    ///NORE: Baseline 是针对文本布局的，现在不需要

    struct OffstageWidget : Widget
    {
        OffstageWidget(std::string key, std::unique_ptr<RenderObject> ro, bool offstage,
                       std::unique_ptr<Widget> child) noexcept
            : Widget(std::move(key), std::move(ro)), offstage_{offstage},
              child_{std::move(child)}
        {
        }

        void layout(BoxConstraints c) override
        {
            // child 无论 offstage 与否都拿到原约束并 layout
            if (child_)
                child_->layout(c);

            // 自身 size：
            //   offstage=true  → constraints.smallest
            //   offstage=false → child.size（无 child 时也是 smallest）
            if (offstage_ || !child_)
                Self().size = c.smallest();
            else
                Self().size = child_->size;
        }

        constexpr void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (child_)
                child_->updateOffset(offset); // 相对 Offstage 恒为 (0,0)
        }
        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        bool offstage_;
        std::unique_ptr<Widget> child_;
    };
    struct OffstageBuild
    {
        explicit OffstageBuild(std::string key = {}) noexcept : key_(std::move(key)) {}
        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<OffstageWidget>(
                std::move(key_), std::move(renderObject_), offstage_, std::move(child_));
        }

        auto &key(std::string k) noexcept
        {
            key_ = std::move(k);
            return *this;
        }
        auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        auto &offstage(bool v) noexcept
        {
            offstage_ = v;
            return *this;
        }

        auto &child(std::unique_ptr<Widget> c) noexcept
        {
            child_ = std::move(c);
            return *this;
        }
        auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        bool offstage_ = true;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto Offstage(std::string key = {}) noexcept // NOLINT
    {
        return OffstageBuild{std::move(key)};
    }

    // NOTE: CustomSingleChildLayout 就是把这个决策权直接暴露给用户的 widget
    // =========================================================================
    // SingleChildLayoutDelegate —— 用户自定义单子节点布局的接口
    // 三个方法全部在 layout 阶段调用，返回值直接决定 W/H + Offset
    // =========================================================================
    struct SingleChildLayoutDelegate
    {
        virtual ~SingleChildLayoutDelegate() = default;

        /// 返回自身想要的尺寸，会被父约束 constrain
        virtual Size getSize(BoxConstraints c) const
        {
            return c.biggest();
        }

        /// 返回传给 child 的约束（不会被框架再处理，delegate 负责合理性）
        virtual BoxConstraints getConstraintsForChild(BoxConstraints c) const
        {
            return c;
        }

        /// 返回 child 相对自身的偏移
        virtual Offset getPositionForChild(Size selfSize, Size childSize) const
        {
            return {0.0, 0.0};
        }
    };
    struct CustomSingleChildLayoutWidget : Widget
    {
        CustomSingleChildLayoutWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                      std::unique_ptr<SingleChildLayoutDelegate> delegate,
                                      std::unique_ptr<Widget> child) noexcept
            : Widget(std::move(key), std::move(ro)), delegate_{std::move(delegate)},
              child_{std::move(child)}
        {
            assert(delegate_);
        }

        void layout(BoxConstraints c) override
        {
            // 1. 自身尺寸 = constrain(delegate.getSize(c))
            Self().size = c.constrain(delegate_->getSize(c));

            // 2. child 用 delegate 给定的约束 layout
            if (child_)
                child_->layout(delegate_->getConstraintsForChild(c));
        }

        void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (!child_)
                return;

            // 3. 位置 = delegate.getPositionForChild(自身 size, child size)
            const Offset p = delegate_->getPositionForChild(Self().size, child_->size);
            child_->updateOffset({offset.x + p.x, offset.y + p.y});
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        std::unique_ptr<SingleChildLayoutDelegate> delegate_;
        std::unique_ptr<Widget> child_;
    };
    struct CustomSingleChildLayoutBuild
    {
        explicit CustomSingleChildLayoutBuild(std::string key = {}) noexcept
            : key_(std::move(key))
        {
        }

        auto &key(std::string k) noexcept
        {
            key_ = std::move(k);
            return *this;
        }

        auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }

        auto &delegate(std::unique_ptr<SingleChildLayoutDelegate> d) noexcept
        {
            delegate_ = std::move(d);
            return *this;
        }

        auto &child(std::unique_ptr<Widget> c) noexcept
        {
            child_ = std::move(c);
            return *this;
        }
        auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

        explicit operator std::unique_ptr<Widget>()
        {
            if (!delegate_)
                throw std::logic_error{"CustomSingleChildLayout requires a delegate"};
            return std::make_unique<CustomSingleChildLayoutWidget>(
                std::move(key_), std::move(renderObject_), std::move(delegate_),
                std::move(child_));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        std::unique_ptr<SingleChildLayoutDelegate> delegate_;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto CustomSingleChildLayout(std::string key = {}) noexcept // NOLINT
    {
        return CustomSingleChildLayoutBuild{std::move(key)};
    }

    // =========================================================================
    // MultiChildLayoutContext —— delegate.performLayout 里用来操作 children
    // hasChild / layoutChild / positionChild 对应 Flutter 的同名 API
    // =========================================================================
    struct MultiChildLayoutContext
    {
        Size size{};
        std::function<bool(const std::string &)> hasChild;
        std::function<Size(const std::string &, BoxConstraints)> layoutChild;
        std::function<void(const std::string &, Offset)> positionChild;
    };
    // =========================================================================
    // MultiChildLayoutDelegate
    // =========================================================================
    struct MultiChildLayoutDelegate
    {
        virtual ~MultiChildLayoutDelegate() = default;

        /// 返回自身想要的尺寸，被父约束 constrain
        virtual Size getSize(BoxConstraints c) const
        {
            return c.biggest();
        }

        /// 在 layout 阶段调用：用 ctx.layoutChild / ctx.positionChild 摆放 children
        virtual void performLayout(Size size, MultiChildLayoutContext &ctx) const = 0;
    };
    // =========================================================================
    // LayoutIdBuild —— 把 (id, child) 绑定起来给 delegate 引用
    // 运行时不是 Widget，被 CustomMultiChildLayoutBuild 解包
    // =========================================================================
    struct LayoutIdBuild
    {
        std::string id_;
        std::unique_ptr<Widget> child_;

        explicit LayoutIdBuild(std::string id) : id_{std::move(id)} {}

        auto &child(std::unique_ptr<Widget> c)
        {
            child_ = std::move(c);
            return *this;
        }
        auto &child(WidgetBuild auto &&b)
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }
    };
    static auto LayoutId(std::string id) noexcept // NOLINT
    {
        return LayoutIdBuild{std::move(id)};
    }
    struct CustomMultiChildLayoutWidget : Widget
    {
        CustomMultiChildLayoutWidget(std::string key, std::unique_ptr<RenderObject> ro,
                                     std::unique_ptr<MultiChildLayoutDelegate> delegate,
                                     std::vector<std::unique_ptr<Widget>> children,
                                     std::vector<std::string> ids) noexcept
            : Widget(std::move(key), std::move(ro)), delegate_{std::move(delegate)},
              children_{std::move(children)}, ids_{std::move(ids)}
        {
            assert(delegate_);
            assert(children_.size() == ids_.size());
            for (size_t i = 0; i < ids_.size(); ++i)
                idToIndex_[ids_[i]] = i;
            positions_.resize(children_.size(), Offset{0.0, 0.0});
        }

        void layout(BoxConstraints c) override
        {
            // 1. 自身尺寸 = constrain(delegate.getSize(c))
            Self().size = c.constrain(delegate_->getSize(c));

            // 2. 重置所有 child 位置为 (0, 0)
            std::fill(positions_.begin(), positions_.end(), Offset{0.0, 0.0});

            // 3. 构造 context 交给 delegate
            MultiChildLayoutContext ctx;
            ctx.size = Self().size;
            ctx.hasChild = [this](const std::string &id) -> bool {
                return idToIndex_.count(id) > 0;
            };
            ctx.layoutChild = [this](const std::string &id, BoxConstraints cc) -> Size {
                auto it = idToIndex_.find(id);
                if (it == idToIndex_.end())
                    return {0.0, 0.0};
                auto &child = children_[it->second];
                child->layout(cc);
                return child->size;
            };
            ctx.positionChild = [this](const std::string &id, Offset o) {
                auto it = idToIndex_.find(id);
                if (it == idToIndex_.end())
                    return;
                positions_[it->second] = o;
            };

            delegate_->performLayout(Self().size, ctx);
        }

        void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            for (size_t i = 0; i < children_.size(); ++i)
                children_[i]->updateOffset({
                    offset.x + positions_[i].x,
                    offset.y + positions_[i].y,
                });
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            return children_;
        }

      private:
        std::unique_ptr<MultiChildLayoutDelegate> delegate_;
        std::vector<std::unique_ptr<Widget>> children_;
        std::vector<std::string> ids_;
        std::unordered_map<std::string, size_t> idToIndex_;
        std::vector<Offset> positions_;
    };
    struct CustomMultiChildLayoutBuild
    {
        explicit CustomMultiChildLayoutBuild(std::string key = {}) noexcept
            : key_(std::move(key))
        {
        }

        auto &key(std::string k) noexcept
        {
            key_ = std::move(k);
            return *this;
        }

        auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }

        auto &delegate(std::unique_ptr<MultiChildLayoutDelegate> d) noexcept
        {
            delegate_ = std::move(d);
            return *this;
        }

        auto &addChild(LayoutIdBuild &lib) noexcept
        {
            ids_.push_back(lib.id_);
            children_.push_back(std::move(lib.child_));
            return *this;
        }

        explicit operator std::unique_ptr<Widget>()
        {
            if (!delegate_)
                throw std::logic_error{"CustomMultiChildLayout requires a delegate"};
            return std::make_unique<CustomMultiChildLayoutWidget>(
                std::move(key_), std::move(renderObject_), std::move(delegate_),
                std::move(children_), std::move(ids_));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        std::unique_ptr<MultiChildLayoutDelegate> delegate_;
        std::vector<std::unique_ptr<Widget>> children_;
        std::vector<std::string> ids_;
    };
    static auto CustomMultiChildLayout(std::string key = {}) noexcept // NOLINT
    {
        return CustomMultiChildLayoutBuild{std::move(key)};
    }

    struct RotatedBoxWidget : Widget
    {
        RotatedBoxWidget(std::string key, std::unique_ptr<RenderObject> ro,
                         int quarterTurns, std::unique_ptr<Widget> child) noexcept
            : Widget(std::move(key), std::move(ro)), quarterTurns_{quarterTurns},
              child_{std::move(child)}
        {
        }

        void layout(BoxConstraints c) override
        {
            if (!child_)
            {
                Self().size = c.smallest();
                return;
            }

            const bool odd = (quarterTurns_ % 2) != 0;

            // 奇数 quarterTurns：约束宽高互换
            const BoxConstraints childC =
                odd ? BoxConstraints{c.minHeight(), c.maxHeight(), c.minWidth(),
                                     c.maxWidth()}
                    : c;

            child_->layout(childC);

            // 自身 size = constrain(旋转后 childSize)
            Size s = child_->size;
            if (odd)
                std::swap(s.width, s.height);
            Self().size = c.constrain(s);
        }

        void updateOffset(Offset offset) noexcept override
        {
            Self().offset = offset;
            if (!child_)
                return;

            const int q = ((quarterTurns_ % 4) + 4) % 4;
            const Size cs = child_->size; // 未旋转的 child 尺寸

            Offset p;
            switch (q)
            {
            case 0:
                p = {0.0, 0.0};
                break;
            case 1:
                p = {cs.height, 0.0};
                break;
            case 2:
                p = {cs.width, cs.height};
                break;
            default:
                p = {0.0, cs.width};
                break; // q == 3
            }

            child_->updateOffset({offset.x + p.x, offset.y + p.y});
        }

        [[nodiscard]] constexpr std::span<const std::unique_ptr<Widget>> children()
            const noexcept override
        {
            if (!child_)
                return {};
            return std::span<const std::unique_ptr<Widget>>{&child_, 1};
        }

      private:
        int quarterTurns_;
        std::unique_ptr<Widget> child_;
    };
    struct RotatedBoxBuild
    {
        explicit RotatedBoxBuild(std::string key = {}) noexcept : key_(std::move(key)) {}

        auto &key(std::string k) noexcept
        {
            key_ = std::move(k);
            return *this;
        }
        auto &renderObject(std::unique_ptr<RenderObject> ro) noexcept
        {
            renderObject_ = std::move(ro);
            return *this;
        }
        auto &quarterTurns(int q) noexcept
        {
            quarterTurns_ = q;
            return *this;
        }

        auto &child(std::unique_ptr<Widget> c) noexcept
        {
            child_ = std::move(c);
            return *this;
        }
        auto &child(WidgetBuild auto &&b) noexcept
        {
            return child(
                static_cast<std::unique_ptr<Widget>>(std::forward<decltype(b)>(b)));
        }

        explicit operator std::unique_ptr<Widget>()
        {
            return std::make_unique<RotatedBoxWidget>(std::move(key_),
                                                      std::move(renderObject_),
                                                      quarterTurns_, std::move(child_));
        }

      private:
        std::string key_;
        std::unique_ptr<RenderObject> renderObject_;
        int quarterTurns_ = 0;
        std::unique_ptr<Widget> child_;
    };
    static constexpr auto RotatedBox(std::string key = {}) noexcept // NOLINT
    {
        return RotatedBoxBuild{std::move(key)};
    }

    // ===============================================================================================
    // flex 模式 [end]
    // ===============================================================================================
}; // namespace ui_new

// shader_data::Glyph

// NOTE: hover在帧稳定才触发，noexcept 没有问题

//diff: [test_dod24.cpp] end [替换旧的布局，并更新录制的算法]

//diff: [test_dod22] end

// ═══════════════════════════════════════════════════════════════════════
// 【原样保留】事件系统
// ═══════════════════════════════════════════════════════════════════════
using mcs::vulkan::meta::class_utils;
template <typename... Extra>
struct type_erased_invoker
{
    static consteval std::optional<std::meta::info> find_function(std::meta::info cls,
                                                                  static_string name)
    {
        return class_utils::find_member(
            cls, name,
            [](std::meta::info m) -> bool {
                return std::meta::is_function(m) || std::meta::is_function_template(m);
            },
            std::meta::access_context::current());
    }
    static consteval std::optional<std::meta::info> find_nonstatic_data_member(
        std::meta::info cls, static_string name)
    {
        return class_utils::find_member(
            cls, name,
            [](std::meta::info m) -> bool {
                return std::meta::is_nonstatic_data_member(m);
            },
            std::meta::access_context::current());
    }

    using invoke_type = void (*)(void *ptr, const void *type, void *data,
                                 Extra...) noexcept;
    constexpr void invoke(void *ptr, const void *type, void *data, Extra... e) noexcept
    {
        assert(invoke_ != nullptr);
        invoke_(ptr, type, data, e...);
    }

    type_erased_invoker() = default;
    constexpr explicit type_erased_invoker(invoke_type invoke) noexcept : invoke_{invoke}
    {
    }

    template <class Obj, static_string name>
    struct invoke_type_info
    {
        constexpr static bool in_function = find_function(^^Obj, name).has_value();
        constexpr static bool in_data_member =
            find_nonstatic_data_member(^^Obj, name).has_value();

        template <class... Args>
        static consteval auto can_noexcept_invoke()
        {
            // NOTE: 默认反射的是当前的类型，而不是从父类继承下来的
            if constexpr (requires(Obj &&obj, Args &&...args) {
                              {
                                  obj.template invoke<name>(std::forward<Args>(args)...)
                              } noexcept;
                          })
                return true;
            else if constexpr (in_function || in_data_member)
            {
                constexpr auto m = in_function ? *find_function(^^Obj, name)
                                               : *find_nonstatic_data_member(^^Obj, name);
                return requires(Obj &&obj, Args &&...args) {
                    { obj.[:m:](std::forward<Args>(args)...) } noexcept;
                } || requires(Obj &&obj, Args &&...args) {
                    { obj.template[:m:](std::forward<Args>(args)...) } noexcept;
                };
            }
            else
                return false;
        }
    };

    template <static_string name, typename Obj, typename... Ts>
    static constexpr void dispatch_invoke(Obj *ptr, std::tuple<Ts...> *, const void *type,
                                          void *p, Extra &&...e) noexcept
        requires(
            (invoke_type_info<Obj, name>::template can_noexcept_invoke<Ts, Extra...>() ||
             ...))
    {
        using Info = invoke_type_info<Obj, name>;
        using mcs::vulkan::runtime_type_v;
        auto &obj = *ptr;
        auto invoke = [&]<typename... Args>(Args &&...args) noexcept {
            if constexpr (requires() {
                              {
                                  obj.template invoke<name>(std::forward<Args>(args)...)
                              } noexcept;
                          })
                obj.template invoke<name>(std::forward<Args>(args)...);
            else
            {
                constexpr auto m = Info::in_function
                                       ? *find_function(^^Obj, name)
                                       : *find_nonstatic_data_member(^^Obj, name);
                if constexpr (requires() {
                                  { obj.[:m:](std::forward<Args>(args)...) } noexcept;
                              })
                    obj.[:m:](std::forward<Args>(args)...);
                else
                    obj.template[:m:](std::forward<Args>(args)...);
            }
        };
        ((Info::template can_noexcept_invoke<Ts, Extra...>() &&
          type == runtime_type_v<Ts> &&
          (invoke(*static_cast<Ts *>(p), std::forward<Extra>(e)...), true)) ||
         ...);
    }

    template <static_string callable_name, typename data_tuple, class T>
    static constexpr auto build() noexcept
    {
        using object_type = std::remove_cvref_t<T>;
        return type_erased_invoker{invoke_type{
            [](void *ptr, const void *type, void *data, Extra... args) noexcept {
                auto *obj = static_cast<object_type *>(ptr);
                dispatch_invoke<callable_name, object_type>(
                    obj, static_cast<data_tuple *>(nullptr), type, data, args...);
            }}};
    }

  private:
    invoke_type invoke_{};
};

template <class Handler>
class multicast_sink
{
  public:
    using index_t = std::uint32_t;
    static constexpr index_t npos = ~index_t{0};

    struct handle
    {
        index_t slot = npos;
        std::uint64_t gen = 0;
        [[nodiscard]] constexpr bool valid() const noexcept
        {
            return slot != npos;
        }
        [[nodiscard]] constexpr explicit operator bool() const noexcept
        {
            return valid();
        }
    };

    class scoped_binding
    {
        multicast_sink *owner_ = nullptr;
        handle h_{};

      public:
        scoped_binding() noexcept = default;

        scoped_binding(multicast_sink &o, handle hh) noexcept : owner_(&o), h_(hh) {}

        constexpr scoped_binding(scoped_binding &&other) noexcept
            : owner_(std::exchange(other.owner_, nullptr)),
              h_(std::exchange(other.h_, {}))
        {
        }
        constexpr scoped_binding &operator=(scoped_binding &&other) noexcept
        {
            if (this != &other)
            {
                release();
                owner_ = std::exchange(other.owner_, nullptr);
                h_ = std::exchange(other.h_, {});
            }
            return *this;
        }
        scoped_binding(const scoped_binding &) = delete;
        scoped_binding &operator=(const scoped_binding &) = delete;

        constexpr ~scoped_binding() noexcept
        {
            release();
        }

        constexpr void release() noexcept
        {
            if (owner_ && h_.valid())
                owner_->unbind(h_);
            owner_ = nullptr;
            h_ = {};
        }
        constexpr void activate() noexcept
        {
            if (owner_ && h_.valid())
                owner_->activate(h_);
        }
        constexpr void deactivate() noexcept
        {
            if (owner_ && h_.valid())
                owner_->deactivate(h_);
        }
        constexpr bool valid() const noexcept
        {
            return owner_ && h_.valid();
        }
        constexpr handle get_handle() const noexcept
        {
            return h_;
        }
    };

    constexpr multicast_sink() = default;
    multicast_sink(const multicast_sink &) = delete;
    multicast_sink &operator=(const multicast_sink &) = delete;

    // 可能抛 bad_alloc（slots_ realloc）
    constexpr handle bind(void *obj, Handler handler)
    {
        index_t idx;
        if (distributing_ || free_head_ == npos)
        {
            idx = static_cast<index_t>(slots_.size());
            slot s;
            s.obj = obj;
            s.handler = handler;
            s.gen = 1;
            s.occupied = true;
            s.active = true;
            slots_.push_back(s);
        }
        else
        {
            idx = free_head_;
            auto &s = slots_[idx];
            free_head_ = s.free_next;
            s.free_next = npos;
            s.obj = obj;
            s.handler = handler;
            s.gen += 1;
            s.occupied = true;
            s.active = true;
        }
        slots_[idx].active_pos = static_cast<index_t>(active_list_.size());
        active_list_.push_back(idx);
        return {idx, slots_[idx].gen};
    }

    // 分发外：swap-remove active_list_ + 进 free_head_。分发中：只标 occupied。
    constexpr void unbind(handle h) noexcept
    {
        if (h.slot >= slots_.size())
            return;
        auto &s = slots_[h.slot];
        if (!s.occupied || s.gen != h.gen)
            return;
        s.occupied = false;
        s.obj = nullptr;
        s.handler = {};
        s.free_next = free_head_;
        free_head_ = h.slot;
        if (!distributing_)
            swap_remove_active_(h.slot);
        else
            dirty_ = true;
    }

    // ★ attach 只做 sink 层封装：obj + handler，无类型擦除
    scoped_binding attach(void *obj, Handler handler)
    {
        return scoped_binding{*this, bind(obj, std::move(handler))};
    }
    void attach(scoped_binding &out, void *obj, Handler handler)
    {
        out = attach(obj, std::move(handler));
    }

    constexpr void activate(handle h) noexcept
    {
        if (h.slot >= slots_.size())
            return;
        auto &s = slots_[h.slot];
        if (!s.occupied || s.gen != h.gen)
            return;
        if (s.active)
            return;
        s.active = true;
        if (s.active_pos == npos)
        {
            s.active_pos = static_cast<index_t>(active_list_.size());
            active_list_.push_back(h.slot);
        }
    }

    constexpr void deactivate(handle h) noexcept
    {
        if (h.slot >= slots_.size())
            return;
        auto &s = slots_[h.slot];
        if (!s.occupied || s.gen != h.gen)
            return;
        if (!s.active)
            return;
        s.active = false;
        if (!distributing_)
            swap_remove_active_(h.slot);
        else
            dirty_ = true;
    }

    template <class... Args>
    constexpr void dispatch(Args &&...args) noexcept
    {
        const bool outer = !distributing_;
        if (outer)
        {
            distributing_ = true;
            n_snapshot_ = static_cast<index_t>(active_list_.size());
        }
        for (index_t i = 0; i < n_snapshot_; ++i)
        {
            index_t idx = active_list_[i];
            auto &s = slots_[idx];
            if (!s.occupied || !s.active)
                continue;
            s.handler.invoke(s.obj, std::forward<Args>(args)...);
        }
        if (outer)
        {
            distributing_ = false;
            if (dirty_)
            {
                compact_active_();
                dirty_ = false;
            }
        }
    }

    [[nodiscard]] constexpr const Handler *handler_of(handle h) const noexcept
    {
        if (h.slot >= slots_.size())
            return nullptr;
        const auto &s = slots_[h.slot];
        if (!s.occupied || s.gen != h.gen)
            return nullptr;
        return &s.handler;
    }
    [[nodiscard]] constexpr void *context_of(handle h) const noexcept
    {
        if (h.slot >= slots_.size())
            return nullptr;
        const auto &s = slots_[h.slot];
        if (!s.occupied || s.gen != h.gen)
            return nullptr;
        return s.obj;
    }

    template <class... Args>
    constexpr void invoke(handle h, Args &&...args) const noexcept
    {
        if (h.slot >= slots_.size())
            return;
        const auto &s = slots_[h.slot];
        if (!s.occupied || s.gen != h.gen)
            return;
        s.handler.invoke(s.obj, std::forward<Args>(args)...);
    }

    [[nodiscard]] constexpr std::size_t slot_count() const noexcept
    {
        return slots_.size();
    }
    [[nodiscard]] constexpr std::size_t live_count() const noexcept
    {
        return active_list_.size();
    }
    [[nodiscard]] constexpr std::size_t active_list_size() const noexcept
    {
        return active_list_.size();
    }

    constexpr void reserve(std::size_t n)
    {
        slots_.reserve(n);
    }

  private:
    struct slot
    {
        void *obj = nullptr;
        Handler handler{};
        index_t free_next = npos;
        index_t active_pos = npos;
        std::uint64_t gen = 0;
        bool occupied = false;
        bool active = true;
    };

    std::vector<slot> slots_;
    index_t free_head_ = npos;
    std::vector<index_t> active_list_;
    index_t n_snapshot_ = 0;
    bool distributing_ = false;
    bool dirty_ = false;

    constexpr void swap_remove_active_(index_t idx) noexcept
    {
        auto &s = slots_[idx];
        index_t p = s.active_pos;
        if (p == npos)
            return;
        index_t last = static_cast<index_t>(active_list_.size() - 1);
        if (p != last)
        {
            index_t moved = active_list_[last];
            active_list_[p] = moved;
            slots_[moved].active_pos = p;
        }
        active_list_.pop_back();
        s.active_pos = npos;
    }

    constexpr void compact_active_() noexcept
    {
        index_t write = 0;
        for (index_t read = 0; read < active_list_.size(); ++read)
        {
            index_t idx = active_list_[read];
            auto &s = slots_[idx];
            if (s.occupied && s.active)
            {
                active_list_[write] = idx;
                s.active_pos = write;
                ++write;
            }
            else
            {
                s.active_pos = npos;
            }
        }
        active_list_.resize(write);
    }
};
struct glfw_input_translation
{
    using time_point_type = std::chrono::steady_clock::time_point;

    using keyboard_event = mcs::vulkan::event::keyboard_event;
    using mousebutton_event = mcs::vulkan::event::mousebutton_event;
    using scroll_event = mcs::vulkan::event::scroll_event;
    using position2d_event = mcs::vulkan::event::position2d_event;
    using cursor_enter_event = mcs::vulkan::event::cursor_enter_event;

    using char_event = mcs::vulkan::event::char_event;
    using drop_event = mcs::vulkan::event::drop_event;

    using window_focus_event = mcs::vulkan::event::window_focus_event;
    using window_pos_event = mcs::vulkan::event::window_pos_event;
    using window_size_event = mcs::vulkan::event::window_size_event;
    using window_iconify_event = mcs::vulkan::event::window_iconify_event;
    using window_maximize_event = mcs::vulkan::event::window_maximize_event;
    using framebuffer_size_event = mcs::vulkan::event::framebuffer_size_event;

    using data_tuple =
        std::tuple<keyboard_event, mousebutton_event, scroll_event, position2d_event,
                   cursor_enter_event, char_event, drop_event, window_focus_event,
                   window_pos_event, window_size_event, window_iconify_event,
                   window_maximize_event, framebuffer_size_event>;
    using proxy_class_type = type_erased_invoker<>;

    template <typename event_type>
    struct event_dispatcher
    {
        constexpr static auto &instance() noexcept
        {
            namespace event = mcs::vulkan::event;
            if constexpr (std::is_same_v<keyboard_event, event_type>)
                return event::keyboard_event_dispatcher::instance();
            else if constexpr (std::is_same_v<mousebutton_event, event_type>)
                return event::mousebutton_event_dispatcher::instance();
            else if constexpr (std::is_same_v<scroll_event, event_type>)
                return event::scroll_event_dispatcher::instance();
            else if constexpr (std::is_same_v<position2d_event, event_type>)
                return event::position2d_event_dispatcher::instance();
            else if constexpr (std::is_same_v<cursor_enter_event, event_type>)
                return event::cursor_enter_event_dispatcher::instance();
            else if constexpr (std::is_same_v<char_event, event_type>)
                return event::char_event_dispatcher::instance();
            else if constexpr (std::is_same_v<drop_event, event_type>)
                return event::drop_event_dispatcher::instance();
            else if constexpr (std::is_same_v<window_focus_event, event_type>)
                return event::window_focus_event_dispatcher::instance();
            else if constexpr (std::is_same_v<window_pos_event, event_type>)
                return event::window_pos_event_dispatcher::instance();
            else if constexpr (std::is_same_v<window_size_event, event_type>)
                return event::window_size_event_dispatcher::instance();
            else if constexpr (std::is_same_v<window_iconify_event, event_type>)
                return event::window_iconify_event_dispatcher::instance();
            else if constexpr (std::is_same_v<window_maximize_event, event_type>)
                return event::window_maximize_event_dispatcher::instance();
            else if constexpr (std::is_same_v<framebuffer_size_event, event_type>)
                return event::framebuffer_size_event_dispatcher::instance();
            else
                static_assert(false, "not find dispatcher");
        }
    };

    template <typename... Events>
    static constexpr void subscribe_all(void *ptr, std::tuple<Events...> *)
    {
        (event_dispatcher<Events>::instance().subscribe(ptr, &forwarding<Events>), ...);
    }
    template <typename... Events>
    static constexpr void unsubscribe_all(void *ptr, std::tuple<Events...> *) noexcept
    {
        static_assert((noexcept(event_dispatcher<Events>::instance().unsubscribe(
                           ptr, &forwarding<Events>)) &&
                       ...),
                      "~class() need noexcept is true");
        (event_dispatcher<Events>::instance().unsubscribe(ptr, &forwarding<Events>), ...);
    }
    constexpr explicit glfw_input_translation()
    {
        subscribe_all(this, static_cast<data_tuple *>(nullptr));
    }
    constexpr ~glfw_input_translation() noexcept
    {
        unsubscribe_all(this, static_cast<data_tuple *>(nullptr));
    }
    glfw_input_translation(const glfw_input_translation &) = delete;
    glfw_input_translation(glfw_input_translation &&) = delete;
    glfw_input_translation &operator=(const glfw_input_translation &) = delete;
    glfw_input_translation &operator=(glfw_input_translation &&) = delete;

    using multicast_t = multicast_sink<proxy_class_type>;
    using handle = multicast_t::handle;
    using scoped_binding = multicast_t::scoped_binding;

    template <typename event_type>
    constexpr static void forwarding(void *self, event_type e) noexcept
    {
        auto *impl = static_cast<glfw_input_translation *>(self);
        using mcs::vulkan::runtime_type_v;
        impl->sinks_.dispatch(runtime_type_v<event_type>, &e);
    }

    // ★ 类型擦除在这里发生：Obj → (void*, proxy_class_type)
    template <typename Obj>
        requires(requires() {
            proxy_class_type::build<"input_event", data_tuple, Obj>();
        })
    constexpr scoped_binding attach(Obj &obj)
    {
        return sinks_.attach(&obj,
                             proxy_class_type::build<"input_event", data_tuple, Obj>());
    }

    template <typename Obj>
        requires(requires() {
            proxy_class_type::build<"input_event", data_tuple, Obj>();
        })
    constexpr void attach(scoped_binding &out, Obj &obj)
    {
        out = attach(obj);
    }
    constexpr void reserve(std::size_t n)
    {
        sinks_.reserve(n);
    }

  private:
    multicast_t sinks_;
};

namespace intent
{
    using mcs::vulkan::meta::static_string;
    using time_point = std::chrono::milliseconds;

    using mcs::vulkan::meta::template_args;

    // 下标类型，一处可换。
    //   约定：**位置 / 编号 / 扫描计数**用它；**长度与容量**（kinds.size()、
    //   数组 extent、位图字数）仍用 std::size_t —— 后者是"多少个"，不是"第几个"。
    //   想压窄（std::uint32_t / std::uint16_t）只改这一行；改完还写着
    //   std::size_t 的地方，恰好就是"长度 → 下标"需要复核的边界。
    using index_t = std::size_t;

    // ═══════════════════════════════════════════════════════════════════
    // 0. 词汇
    // ═══════════════════════════════════════════════════════════════════

    // 识别器对仲裁层唯一能说的话
    //
    //   idle  —— 我没有 claim
    //   hold  —— 我有一个 claim，但这一帧没有事件（参与压制，不发射）
    //   ready —— 我有一个 claim，这一帧有事件（可以被允许发射）
    //
    // ready 不是“交互结束”，而是“这一帧有一个事件要发”。一个长 claim
    // （drag）可以在 hold/ready 之间来回很多次；非流式只是 ready 一次的特化。
    //
    // 没有 done / aborted / reset：帧不改变 claim 时，识别器把当前状态
    // 原样再说一遍；自己放弃就回 idle（放弃不是判决，不产生事件）。
    enum class claim_state : std::uint8_t
    {
        idle,
        hold,
        ready
    };

    enum class verdict : std::uint8_t
    {
        accepted,  // 赢
        superseded // 让位
    };

    // ═══════════════════════════════════════════════════════════════════
    // 0.1 识别器 ↔ 裁决器：四个方法，两个方向
    //
    //   识别器 → session（每次 feed / tick 的返回值）：
    //     ① idle / hold / ready —— 我现在是什么
    //     ② 吃哪种帧            —— 编译期由 feed 重载决定；law_of 用它算 accepted-frame 集合
    //
    //   arbiter → 识别器（裁决之后，只可能调一个）：
    //     ③ win()  —— 允许发射这一帧的事件；是否结束 claim 由识别器决定
    //     ④ lose() —— 更具体的赢了：丢掉并结束这条 claim
    //
    //   裁决器本身只看到 report[] 和静态表；它不调用识别器。
    //   调用 win/lose 的是 session。
    //
    //   没有 reset。识别器的内部状态只由它自己写；session 没有它的指针，
    //   也不在裁决之后替它"清一下"。win/lose 是消息，不是复位。
    //
    //   ── 识别器的义务（裁决器安全/活性证明依赖这六条）──────────────
    //   R1 一槽一条：同一时刻一个 kind 至多一条活着的 claim。
    //   R2 单调：ready 的 claim 在收到 win/lose 之前不能自己降回 idle/hold。
    //   R3 收到 win/lose 后，该 claim 必须结束；同一交互不得再次申报。
    //   R4 feed/tick 只读自己的状态、无其它副作用、noexcept；tick 只推进时间。
    //   R5 及时：一次交互从它的第一帧起就必须有 claim（hold），不能等
    //      更低优先级的解释已经赢了之后再补报。
    //   R6 事件消费：win 之后不得对同一个事件再次 ready；下一个 ready 必须
    //      是新事件。长 claim 可以多次 ready，但每次都是不同事件。
    // ═══════════════════════════════════════════════════════════════════
    namespace recognizer
    {
        // 识别器只做三件事：吃帧、过时间、投递/退休。
        // 裁决器只吃 claim_state 数组，不认识 Frame、payload、span。
        template <class M, class Self, class Frame>
        concept can_feed = requires(M &m, Self &self, const Frame &f, time_point t) {
            { m.feed(self, f, t) } noexcept -> std::same_as<claim_state>;
        };
    } // namespace recognizer

    // 一条观测记录（定长、可拷贝、不分配）
    struct observation
    {
        std::string_view name{};
        verdict v{};
        time_point at{}; // 裁决时刻
    };

    // ── 观测：只写不读，不参与判决。整块可换 ──
    //    trace：定长记录，满了计数丢弃（不覆盖、不分配）
    struct trace
    {
        static constexpr std::size_t capacity = 64;
        std::array<observation, capacity> buf{};
        std::size_t n = 0, dropped_n = 0;

        constexpr void push(const observation &e) noexcept
        {
            if (n < capacity)
                buf[n++] = e;
            else
                ++dropped_n;
        }
        constexpr std::span<const observation> events() const noexcept
        {
            return {buf.data(), n};
        }
        constexpr void clear() noexcept
        {
            n = 0;
        }
        constexpr std::size_t dropped() const noexcept
        {
            return dropped_n;
        }
    };

    // 无观测版本：编译期被 if constexpr 剪掉，不产生任何记录。
    struct null_trace
    {
    };

    // ═══════════════════════════════════════════════════════════════════
    // 1. plan：编译期的声明表（L1 同态律）
    //      kinds  : 每片叶子的名字 / 回调名
    //      awaits : (i,j) —— i 是 j 的抽象版
    //      excl   : (i,j) —— i 与 j 不能共存
    // ═══════════════════════════════════════════════════════════════════
    struct kind_desc
    {
        static_string name{};    // 日志标签：不参与查找/分发，不要求唯一
        static_string fn_name{}; // 回调的名字：invoke<fn_name>，可以多个 kind 共用一个

        friend constexpr bool operator==(const kind_desc &, const kind_desc &) = default;
    };
    struct plan_data
    {
        std::vector<kind_desc> kinds;
        // 下标一律 index_t：它只可能来自 kinds.size() 或循环计数，
        // 负数不是"约定上不该有"，而是根本产生不出来 —— 也没有 -1 哨兵的需求。
        std::vector<std::pair<index_t, index_t>> awaits;
        std::vector<std::pair<index_t, index_t>> excl;

        // 拼接：b 追加到a, b 的所有编号 + base （换坐标系）
        friend consteval plan_data operator+(plan_data a, const plan_data &b)
        {
            const index_t base = static_cast<index_t>(a.kinds.size());
            a.kinds.append_range(b.kinds);
            for (auto [i, j] : b.awaits)
                a.awaits.push_back({i + base, j + base});
            for (auto [i, j] : b.excl)
                a.excl.push_back({i + base, j + base});
            return a;
        }
    };

    // 叶子 = 纯类型：两个名字 + 状态机类型。
    //   它不持有状态机：状态机住在 ui 的扁平元组里。
    //
    //   两个名字各管一摊，不耦合：
    //     Name   —— kind 的身份。进日志、蓝图、报错；要求唯一（它是"谁"）。
    //     FnName —— 回调的名字。sink 只会做 invoke<FnName>(payload)；
    //               多个 kind 可以共用同一个回调。
    //   “能吃哪些帧”不再手写：由 feed 重载在 law_of 里编译期算出来，
    //   关系两端能不能相遇也由这个集合决定，不靠 channel 字符串。
    template <class Fsm>
    struct leaf
    {
        using protocol = Fsm; // 叶子协议：我的状态机类型（反射靠它认出叶子）
        static constexpr auto name = Fsm::name;       // kind 的身份
        static constexpr auto fn_name = Fsm::fn_name; // 回调的名字（invoke<fn_name>）
        using consume_t = Fsm::consume_t;

        static consteval plan_data plan()
        {
            return plan_data{.kinds = {{name, fn_name}}, .awaits = {}, .excl = {}};
        }
    };

    // 并行：不加任何关系
    template <class... Rs>
    struct all_of
    {
        using children_t = std::tuple<Rs...>; // 组合子协议（仅类型）

        static consteval plan_data plan()
        {
            plan_data p;
            ((p = p + Rs::plan()), ...);
            return p;
        }
    };

    // 互斥：任意两个不同子树之间填满 excl
    template <class... Rs>
    struct one_of
    {
        using children_t = std::tuple<Rs...>;

        static consteval plan_data plan()
        {
            constexpr std::size_t K = sizeof...(Rs);
            std::array<plan_data, K> parts{}; //收集每个子树的 plan_data
            index_t k = 0;
            ((parts[k++] = Rs::plan()), ...);

            // 前缀和 off 与拼接 p
            plan_data p;
            std::array<index_t, K + 1> off{};
            for (std::size_t i = 0; i < K; ++i)
            {
                off[i + 1] = off[i] + static_cast<index_t>(parts[i].kinds.size());
                p = p + parts[i];
            }
            /*
            外层 (a, b)：枚举所有不同的子树对，并且强制 a < b（按声明序，a 在前）。
            内层 (x, y)：x 遍历子树 a 的所有叶子下标，y 遍历子树 b 的所有叶子下标。
            把每一对 (x, y) 加入 excl
            */
            // NOTE: 任意两个不同子树之间的叶子两两互斥
            for (index_t a = 0; a < K; ++a)
                for (index_t b = a + 1; b < K; ++b)
                    for (index_t x = off[a]; x < off[a + 1]; ++x)
                        for (index_t y = off[b]; y < off[b + 1]; ++y)
                            p.excl.push_back({x, y});
            return p;
        }
    };

    // 细化：A 里每片叶子都等 B 里每片叶子的失败
    template <class A, class B>
    struct refines
    {
        using children_t = std::tuple<A, B>;

        static consteval plan_data plan()
        {
            auto pa = A::plan();
            auto pb = B::plan();
            const index_t na = static_cast<index_t>(pa.kinds.size());
            auto p = pa + pb; // NOTE: 先简单拼接，再在下面添加边
            // NOTE: A 的元素  全部 等 B 的元素
            for (index_t i = 0; i < na; ++i)
                for (index_t j = na; j < static_cast<index_t>(p.kinds.size()); ++j)
                    p.awaits.push_back({i, j});
            return p;
        }
    };

    // ═══════════════════════════════════════════════════════════════════
    // 2. validate：坏结构编译不过（00-goal 第 3 条）
    //    ① 无自环 ② 细化×互斥不矛盾 ③ awaits 无环
    //
    //    “关系两端能不能相遇”不在这里：那要看 feed 重载，是
    //    law_of 里按 accepted-frame 集合做的编译期检查。
    //    name 只是日志标签，不参与查找/分发，所以**不要求唯一**；
    //    fn_name 是回调名，也不查重 —— 多个 kind 共用一个回调是合法用法。
    //    真正的结构约束是“同一个 FSM 类型不能在同一棵树里出现两次”，
    //    那个在 shape 里查。
    // ═══════════════════════════════════════════════════════════════════
    consteval void validate(const plan_data &p)
    {
        const std::size_t n = p.kinds.size(); // 多少个 kind：这是长度

        for (auto [i, j] : p.awaits)
            if (i == j)
                throw "awaits self-loop";
        for (auto [i, j] : p.excl)
            if (i == j)
                throw "excl self-loop";
        for (auto [i, j] : p.awaits)
            for (auto [x, y] : p.excl)
                if ((i == x && j == y) || (i == y && j == x))
                    throw "refines x excl conflict";

        // awaits 无环检查（拓扑排序 / Kahn）。
        //
        // 语义：awaits 里的 (i, j) 读作「i 在等 j」。
        // 有环 ⇔ 存在一组节点互相等待（死锁），细化关系不成立 → throw。
        //
        // 做法（三句话）：
        //   1. indeg[i] = 「i 还欠几个人没等到」（不是图论入度，名字别较真）
        //   2. 反复找 indeg == 0 的节点（谁也不欠 → 自由），完成它，
        //      再让所有「在等它」的节点少欠一个（--indeg）
        //   3. 某一轮一个自由的都没找到 → 剩下的互相等 → 有环
        //
        // 复杂度 O(n² · |awaits|)：每完成一个节点就重扫整张 awaits 表。
        // max_kinds = 64 的注释里说「爆点在 validate 的 Kahn」就是指这里。
        std::vector<std::size_t> indeg(n, 0); // indeg[i] = i 还欠几个"等"
        for (auto [i, j] : p.awaits)
            ++indeg[i]; // i 等 j：i 欠一个

        std::vector<bool> done(n, false);     // done[i]  = i 是否已完成
        for (std::size_t left = n; left > 0;) // left = 还没完成的节点数
        {
            bool prog = false; // 本轮是否至少完成了一个
            for (index_t i = 0; i < n; ++i)
                if (!done[i] && indeg[i] == 0) // 不欠任何人了 → 自由
                {
                    done[i] = true;
                    --left;
                    prog = true;
                    // 完成 i 之后，所有"在等 i"的 x 都少欠一个。
                    // (x, y) 且 y == i 就是「x 在等 i」。
                    for (auto [x, y] : p.awaits)
                        if (y == i)
                            --indeg[x];
                    // 注意：内层 for 不 break，本轮内新变自由的节点会顺手处理。
                }
            if (!prog) // 一轮下来没人自由 → 死锁 → 有环
                throw "refines cycle";
        }
    }

    // ═══════════════════════════════════════════════════════════════════
    // 3. bset：一张位图，也是这套语义里唯一的"集合"
    //
    //    ── 位 i 的含义由**使用位置**决定，不在类型里 ──
    //      law::beats[i]   第 j 位 = "i 打得赢 j"      （行 = 我赢谁）
    //      live          第 i 位 = "第 i 个 kind 有活着的 claim"
    //      ready         第 i 位 = "本拍有事件"
    //      advance       第 i 位 = "本拍被这一帧推进过"
    //
    //    ── 为什么是它：裁决的每一步都是集合运算，一一对应 ──
    //      blocked = ∪ 行(活着的)        →  for j: blocked |= beats[j]
    //      win     = ready ∖ blocked     →  ready & ~blocked
    //      lose    = ∪ 行(赢家) ∩ live   →  for i: lose |= beats[i]; lose &= live
    //    "谁赢 i"没有单独存：用行并回答（∪行(j) 就是"能赢这些人的全体"），
    //    所以 blocked 只需要行，不需要转置表。
    //
    //    ── 关于 64：S 没有 64 这个上限 ──
    //      位数 = ⌈S/64⌉ 个字，64 只是一个字的宽度（S=70 就是两个字，S=6 是一个字）。
    //      代价是平方的：beats 占 S×⌈S/64⌉×8 字节；每帧 blocked 要 S×⌈S/64⌉ 次字或；
    //      编译期 closure 是 S²×⌈S/64⌉。先撞墙的其实不是矩阵，是 validate 的 Kahn
    //      （它每个节点重扫一遍 awaits 列表；S=200 会撞 GCC 的 constexpr 运算上限）。
    //
    //    ── 约定（改代码时请保持）──
    //      · 只由 set/clr 产生，合法区间永远是 [0,S)
    //      · ~ 只在 [0,S) 内闭合（尾字抹零）⇒ 任何 x & ~y 都不需要前提
    //      · 判空用 none()；不要用 !has(0) 代替
    //      · | 是并、& 是交、差集写 x & ~y（不是 x ∖ y）
    // ═══════════════════════════════════════════════════════════════════
    template <std::size_t S>
    struct bset
    {
        static constexpr std::size_t W = (S + 63) / 64;
        std::array<std::uint64_t, W> w{};

        constexpr void set(index_t i) noexcept
        {
            w[i / 64] |= std::uint64_t{1} << (i % 64);
        }
        constexpr void clr(index_t i) noexcept
        {
            w[i / 64] &= ~(std::uint64_t{1} << (i % 64));
        }
        // "这个集合里有 i 吗"：读一位，不写任何东西。
        // 同一个函数在三种角色上意思不同，由上下文给：
        //   law::beats[i].has(j)  → i 打得赢 j 吗
        //   live.has(i)           → 第 i 个 kind 有活着的 claim 吗
        //   advance.has(i)        → 本帧推进了这一列吗
        constexpr bool has(index_t i) const noexcept
        {
            return (w[i / 64] >> (i % 64)) & 1;
        }
        // 只遍历置位：O(popcount)，不是 O(S)
        template <class Fn>
        constexpr void for_each(Fn &&f) const noexcept
        {
            for (std::size_t k = 0; k < W; ++k)
            {
                auto x = w[k];
                while (x)
                {
                    const auto b = std::countr_zero(x);
                    const auto i = static_cast<index_t>(k * 64 + b);
                    if (i < static_cast<index_t>(S))
                        f(i);
                    x &= x - 1;
                }
            }
        }
        // 空吗？"没人能赢"、"没有结论"、"表清空" 都用它
        constexpr bool none() const noexcept
        {
            for (auto x : w)
                if (x)
                    return false;
            return true;
        }
        constexpr bset &operator|=(const bset &b) noexcept
        {
            for (std::size_t k = 0; k < W; ++k)
                w[k] |= b.w[k];
            return *this;
        }
        constexpr bset &operator&=(const bset &b) noexcept
        {
            for (std::size_t k = 0; k < W; ++k)
                w[k] &= b.w[k];
            return *this;
        }
        friend constexpr bset operator|(bset a, const bset &b) noexcept
        {
            return a |= b;
        }
        friend constexpr bset operator&(bset a, const bset &b) noexcept
        {
            return a &= b;
        }
        friend constexpr bset operator~(bset a) noexcept
        {
            for (std::size_t k = 0; k < W; ++k)
                a.w[k] = ~a.w[k];
            // 补集只在 [0,S) 里闭合：高位一律抹掉，
            // 调用方就不用替它记着"左边那个操作数是干净的"
            if constexpr (S % 64 != 0)
                a.w[W - 1] &= (std::uint64_t{1} << (S % 64)) - 1;
            return a;
        }
        constexpr bool operator==(const bset &) const noexcept = default;
    };
    // ═══════════════════════════════════════════════════════════════════
    // 4. 树的形状（shape）—— 树只是类型，不产生任何对象
    //
    //    一个类型说清几件事，全部是编译期：
    //      leaf_count     : 几片叶子
    //      recognizers    : 它们的状态机元组（声明序）
    //      consume_t      : 所有 leaf consume_t 的去重并集
    //      consume_of<I>  : 第 I 片叶子自己的 consume_t（不去重）
    //      unique_machines: 同一个 FSM 类型没有出现两次
    //
    //    "这棵树认不认识帧 F"不在这里另开一个成员：用 advance_mask<Tree,F>() 回答，
    //    它就是"哪些列认识 F"的位图，空就是不认识（见下面 4.3）。
    // ═══════════════════════════════════════════════════════════════════
    namespace detail
    {
        // 组合子 = 声明了成员类型别名 children_t 的类。
        // 子节点 = children_t（std::tuple<Rs...>）的模板实参。
        consteval std::vector<std::meta::info> child_types(std::meta::info node)
        {
            if (!std::meta::is_class_type(node))
                return {};

            constexpr auto ctx = std::meta::access_context::current();
            for (auto m : std::meta::members_of(node, ctx))
            {
                if (!std::meta::has_identifier(m) ||
                    std::meta::identifier_of(m) != "children_t")
                    continue;
                if (!std::meta::is_type_alias(m))
                    continue;

                auto tup = std::meta::dealias(m); // std::tuple<Rs...>
                std::vector<std::meta::info> out;
                for (auto a : std::meta::template_arguments_of(tup))
                    if (std::meta::is_type(a))
                        out.push_back(std::meta::remove_cvref(a));
                return out;
            }
            return {};
        }

        // 按声明序收集叶子（叶子 = 声明了 protocol 的节点）
        consteval std::vector<std::meta::info> leaf_infos(std::meta::info node)
        {
            constexpr auto ctx = std::meta::access_context::current();
            std::vector<std::meta::info> out;
            for (auto m : std::meta::members_of(node, ctx))
                if (std::meta::has_identifier(m) &&
                    std::meta::identifier_of(m) == "protocol")
                {
                    out.push_back(node);
                    return out;
                }

            for (auto c : child_types(node))
                for (auto x : leaf_infos(c))
                    out.push_back(x);
            return out;
        }

        template <class... Ls>
        struct shape
        {
            static constexpr std::size_t leaf_count = sizeof...(Ls);
            using recognizers = std::tuple<typename Ls::protocol...>;

            // 同一个 FSM 类型出现两次 ⇒ 两个无法区分的 claim；这是结构错误。
            // name 是日志标签，不承担这个约束。
            static constexpr bool unique_machines = []() consteval {
                constexpr std::size_t N = sizeof...(Ls);
                std::array<std::meta::info, N> m{^^typename Ls::protocol...};
                for (std::size_t i = 0; i < N; ++i)
                    for (std::size_t j = i + 1; j < N; ++j)
                        if (m[i] == m[j])
                            return false;
                return true;
            }();
            static_assert(unique_machines, "同一个 FSM 类型不能在同一棵树里出现两次");

            // 所有 leaf 的 consume_t 并集，按第一次出现的顺序去重。
            static consteval auto consume_args()
            {
                std::vector<std::meta::info> out;
                auto add = [&out]<class L>() {
                    for (auto a : template_args<typename L::protocol::consume_t>())
                    {
                        bool seen = false;
                        for (auto b : out)
                            if (a == b)
                            {
                                seen = true;
                                break;
                            }
                        if (!seen)
                            out.push_back(a);
                    }
                };
                (add.template operator()<Ls>(), ...);
                return out;
            }

            using consume_t =
                typename[:std::meta::substitute(^^std::tuple, consume_args()):];
            // consume_t 只用于编译期校验（关系两端有没有共同 change）；
            // 它不是运行期路由表，路由由 feed(frame<T>) 的重载完成。

            // 第 I 个 leaf 自己的 consume_t：不去重，用来和 I 对账。
            template <std::size_t I>
            using consume_of = typename std::tuple_element_t<I, recognizers>::consume_t;
        };

        template <class Tree>
        using shape_of = typename[:std::meta::substitute(^^shape, leaf_infos(^^Tree)):];

        // T 是否在 Tuple 的模板实参里
        template <class T, class Tuple>
        static consteval bool in_tuple() noexcept
        {
            for (auto a : template_args<Tuple>())
                if (std::meta::dealias(a) == std::meta::dealias(^^T))
                    return true;
            return false;
        }

    } // namespace detail

    // ═══════════════════════════════════════════════════════════════════
    // 4.3 advance_mask<Tree, Frame>()：这一帧会**推进**哪些列
    // 判断当前的 Frame 是否能够推进。就是Tree是否有识别器使用这个类型的输入
    // ═══════════════════════════════════════════════════════════════════
    template <class Tree, class Self, class Frame>
    consteval auto advance_mask() noexcept
    {
        using Shape = typename detail::shape_of<Tree>;
        using Recognizers = Shape::recognizers;
        constexpr std::size_t S = Shape::leaf_count;
        bset<S> m{};
        template for (constexpr auto I : std::ranges::views::indices(S))
        {
            if constexpr (recognizer::can_feed<std::tuple_element_t<I, Recognizers>, Self,
                                               Frame>)
                m.set(static_cast<index_t>(I));
        }
        return m;
    }

    // ═══════════════════════════════════════════════════════════════════
    // 4.2 一片树最多多少片叶子：硬上限 64
    //
    //   64 不是"位图装不下"——位图是 ⌈S/64⌉ 个字，任意 S 都放得下。
    //   它是**当前实现的编译期上限**，实测出来的：
    //     稠密 refines（A 侧 S/2 × B 侧 S/2，边数 = S²/4）
    //       S=70 → 能编译
    //       S=96 → 'constexpr' operation count exceeds limit of 33554432
    //     爆点不在矩阵（closure 只要 S²×⌈S/64⌉），在 validate 的 Kahn：
    //     它每处理一个节点就把整个 awaits 列表重扫一遍，约 O(n²·E)。
    //
    //   所以这里写死 64（一个 uint64 位图正好装下），宁可编译期一句人话报错，
    //   也不要让人撞一屏模板展开。要放宽：先把 validate 的 Kahn 改成 O(n+E)，
    //   再把这个数调大。
    // ═══════════════════════════════════════════════════════════════════
    inline constexpr std::size_t max_kinds = 64;

    // ═══════════════════════════════════════════════════════════════════
    // 4.5 传递闭包（位行 Warshall）：i→k、k→j ⇒ i→j
    //     单独拎出来，是因为它可以被单独喂数据测试（见 test_matrix_series.cpp B4）。
    //     在 law_of::beats 里它跑一次；测试里可以用一条手搭的 3 链看它确实补边。
    // ═══════════════════════════════════════════════════════════════════
    template <std::size_t S>
    consteval std::array<bset<S>, S> closure(std::array<bset<S>, S> m)
    {
        for (std::size_t k = 0; k < S; ++k)
            for (std::size_t i = 0; i < S; ++i)
                if (m[i].has(k))
                    m[i] |= m[k];
        return m;
    }

    // ═══════════════════════════════════════════════════════════════════
    // 5. 法则：一张矩阵说完所有裁决
    //
    //    beats[i] = 第 i 行 = "i 打得赢谁"。两条来源，都是声明里已经说过的：
    //      refines<A,B> ：B 的每片叶子打败 A 的每片叶子（更具体的赢）
    //      one_of<R...> ：先声明的打败后声明的（互斥对之间唯一的平局规则）
    //    再跑一遍传递闭包，矩阵自带传递性 —— 运行期不再推导任何东西。
    //
    //    构造完断言对角线为空 ⇒ 矩阵是**严格偏序** ⇒ 极大元唯一
    //    ⇒ 下面的选择律与"谁先被看"无关。这就是自然选择。
    // ═══════════════════════════════════════════════════════════════════
    template <class Tree>
    struct law_of
    {
        using shape = detail::shape_of<Tree>;
        // 所有 leaf 的 consume_t 去重并集；运行期裁决只读 beats，不读它。
        using change_types = typename shape::consume_t;
        static constexpr std::size_t S = shape::leaf_count;
        static constexpr std::size_t C = std::tuple_size_v<change_types>;

        // 上限先断言：S 超过 max_kinds 就别往下算了（理由见 max_kinds 的注释）
        static_assert(S >= 1, "一片叶子都没有的树没有意义");
        static_assert(S <= max_kinds,
                      "叶子太多：上限见 intent::max_kinds（=64）。"
                      "位图放得下，是 validate 的 Kahn 会撞编译期运算上限");
        static_assert(C >= 1, "change_types 不能为空");

        // 行：i 打得赢谁
        static constexpr std::array<bset<S>, S> beats = []() consteval {
            std::array<bset<S>, S> m{};
            const auto p = Tree::plan();
            validate(p);                 // 无自环 / 细化×互斥 / awaits 无环
            for (auto [a, b] : p.awaits) // a 等 b ⇒ b 赢 a
                m[b].set(a);
            for (auto [a, b] : p.excl) // 互斥对是无序的：谁先声明谁赢
            {
                if (b < a)
                    std::swap(a, b); // 让 a 永远是"先声明的那一个"
                m[a].set(b);         // 于是直接写：先声明的赢
            }
            m = closure<S>(m); // 传递闭包（位行 Warshall）
            for (index_t i = 0; i < S; ++i)
                if (m[i].has(i))
                    throw "beats 有环：refines / one_of 互相指向，结构不成立";

            // 每个 kind 消费哪些 change：来自它自己的 consume_t（不去重）。
            // consumes 只在编译期用，不参与运行期裁决；运行期路由是
            // feed(frame<T>) 的重载。这里只回答一条边两端有没有共同 change。
            std::array<bset<C>, S> consumes{};
            template for (constexpr auto I : std::ranges::views::indices(S))
            {
                using owned = typename shape::template consume_of<I>;
                template for (constexpr auto J : std::ranges::views::indices(C))
                {
                    using Ch = std::tuple_element_t<J, change_types>;
                    if constexpr (detail::in_tuple<Ch, owned>())
                        consumes[I].set(J);
                }
                if (consumes[I].none())
                    throw "kind 不消费任何 input_frame change";
            }

            // 关系两端必须能相遇：否则这条边是数据/实现不匹配，编译期就拒绝。
            for (index_t i = 0; i < S; ++i)
                for (index_t j = 0; j < S; ++j)
                    if (m[i].has(j) && (consumes[i] & consumes[j]).none())
                        throw "beats 跨 change：关系两端没有共同变化类型";
            return m;
        }();

        // 每槽的名字（播报用）—— 和矩阵同一个下标。
        //   static_string 本体只有一个 const char*（8 B），string_view 是 16 B；
        //   名字很短、播报又稀疏，view() 时那次 strlen 可忽略，换来这张表减半。
        static constexpr std::array<static_string, S> names = []() consteval {
            std::array<static_string, S> r{};
            const auto p = Tree::plan();
            for (index_t i = 0; i < S; ++i)
                r[i] = p.kinds[i].name;
            return r;
        }();
    };

    // ═══════════════════════════════════════════════════════════════════
    // 6. 裁决器：一个纯函数
    //
    //    输入：report[N]（每个识别器最近一次上报的 claim_state）
    //          beats[N]（编译期静态表）
    //    输出：win / lose 两个位图
    //
    //    它不知道 Frame、arena_event、payload、span、识别器类型，
    //    也不调用任何识别器。调用 win/lose 是 arbiter 的事。
    // ═══════════════════════════════════════════════════════════════════
    template <std::size_t S>
    struct decision
    {
        bset<S> win{}, lose{}; // 不相交；win 是反链
    };

    // 裁决
    template <std::size_t S>
    constexpr decision<S> arbitrate(const std::array<claim_state, S> &report,
                                    const std::array<bset<S>, S> &beats) noexcept
    {
        // ① 一次扫，建 live / ready；这是局部量，不保存为成员
        bset<S> live{}, ready{};
        for (index_t i = 0; i < S; ++i)
        {
            if (report[i] != claim_state::idle)
                live.set(i);
            if (report[i] == claim_state::ready)
                ready.set(i);
        }
        if (ready.none())
            return {}; // 没 ready 就没 win，没 win 就没 lose

        // ② 只遍历 live 的置位
        bset<S> blocked{};
        live.for_each([&](index_t j) noexcept { blocked |= beats[j]; });

        // ③ ready 里的极大元
        const bset<S> win = ready & ~blocked;

        // ④ 只遍历 win 的置位
        bset<S> lose{};
        win.for_each([&](index_t i) noexcept { lose |= beats[i]; });
        lose &= live & ~win;

        return {win, lose};
    }

    // ═══════════════════════════════════════════════════════════════════
    // 9. arbiter：识别器和裁决器的唯一接线处
    // ═══════════════════════════════════════════════════════════════════
    template <class Tree>
    struct arbiter
    {
        using shape = detail::shape_of<Tree>;
        using law = law_of<Tree>;
        static constexpr std::size_t S = shape::leaf_count;
        using Recognizers = typename shape::recognizers;

        Recognizers recognizers{};
        std::array<claim_state, S> reports{}; // 最近一次上报；唯一状态源

        // 无观测版本
        template <class Self, class Frame>
        constexpr void feed(Self &self, const Frame &f, time_point now) noexcept
        {
            null_trace t{};
            feed<Self, Frame, null_trace>(self, f, now, t);
        }

        // 带 Trace 模板参数的版本：由 debug_arbiter 调用
        template <class Self, class Frame, class Trace>
        constexpr void feed(Self &self, const Frame &f, time_point now, Trace &t) noexcept
        {
            constexpr bset<S> advance = advance_mask<Tree, Self, Frame>();
            if constexpr (advance.none())
                return; // 没有列接受这个 Frame：不推进，也不再裁决

            template for (constexpr auto I : std::ranges::views::indices(S))
            {
                if constexpr (advance.has(static_cast<index_t>(I)))
                    reports[I] = std::get<I>(recognizers).feed(self, f, now);
            }
            resolve(self, now, t);
        }

        // 无观测版本
        template <class Self>
        constexpr void tick(Self &self, time_point now) noexcept
        {
            null_trace t{};
            tick<Self, null_trace>(self, now, t);
        }

        // 带 Trace 模板参数的版本：由 debug_arbiter 调用
        template <class Self, class Trace>
        constexpr void tick(Self &self, time_point now, Trace &t) noexcept
        {
            template for (constexpr auto I : std::ranges::views::indices(S))
            {
                reports[I] = std::get<I>(recognizers).tick(self, now);
            }
            resolve(self, now, t);
        }

      private:
        // report -> verdict -> 落地。先让位，再放行。
        template <class Self, class Trace>
        constexpr void resolve(Self &self, time_point now, Trace &t) noexcept
        {
            const auto d = arbitrate(reports, law::beats);

            template for (constexpr auto I : std::ranges::views::indices(S))
            {
                if (d.lose.has(I))
                    deliver<I>(self, false, now, t);
            }
            template for (constexpr auto I : std::ranges::views::indices(S))
            {
                if (d.win.has(I))
                    deliver<I>(self, true, now, t);
            }
        }

        // 唯一副作用点：win/lose 返回“裁决之后我是什么状态”，
        // 立刻写回 report；下一拍不会拿旧的 ready 再判一次。
        template <std::size_t Flat, class Self, class Trace>
        constexpr void deliver(Self &self, bool won, time_point at, Trace &t) noexcept
        {
            auto &m = std::get<Flat>(recognizers);
            reports[Flat] = won ? m.win(self) : m.lose(self);

            if constexpr (!std::is_same_v<Trace, null_trace>)
                t.push({law::names[Flat].view(),
                        won ? verdict::accepted : verdict::superseded, at});
        }
    };

    // ═══════════════════════════════════════════════════════════════════
    // 10. debug_arbiter:  arbiter + 观测
    //
    //   只覆盖 feed/tick 的无观测版本，显式把 trace 作为模板参数传下去。
    //   主 arbiter 没有 trace 成员、没有虚函数；
    // ═══════════════════════════════════════════════════════════════════
    template <class Tree, class Trace = trace>
    struct debug_arbiter : arbiter<Tree>
    {
        using law = law_of<Tree>;
        using base = arbiter<Tree>;

        Trace obs{};

        template <class Self, class Frame>
        constexpr void feed(Self &self, const Frame &f, time_point now) noexcept
        {
            base::template feed<Self, Frame, Trace>(self, f, now, obs);
        }

        template <class Self>
        constexpr void tick(Self &self, time_point now) noexcept
        {
            base::template tick<Self, Trace>(self, now, obs);
        }

        template <class Self>
        constexpr decltype(auto) events(this Self &&self) noexcept
            requires(requires() { std::forward_like<Self>(self.obs).events(); })
        {
            return std::forward_like<Self>(self.obs).events();
        }
        template <class Self>
        constexpr void clear_events(this Self &&self) noexcept
            requires(requires() { std::forward_like<Self>(self.obs).clear(); })
        {
            std::forward_like<Self>(self.obs).clear();
        }
        template <class Self>
        constexpr decltype(auto) dropped(this Self &&self) noexcept
            requires(requires() { std::forward_like<Self>(self.obs).dropped(); })
        {
            return std::forward_like<Self>(self.obs).dropped();
        }
    };

} // namespace intent

// ═══════════════════════════════════════════════════════════════════════════
//  arena_event：GLFW 与识别器之间的跨平台中间层
//    event_context：变化前仍成立的全部状态（keys / buttons / modifier / pointer）
//    frame<T>：context + 本帧变化 T（T 是具体的 change 类型）
//  FSM 只看 input_frame::frame<T>，不看 GLFW 事件。
// ═══════════════════════════════════════════════════════════════════════════
using mcs::vulkan::event::keyboard_event;
using mcs::vulkan::event::scroll_event;
using mcs::vulkan::event::mousebutton_event;
using mcs::vulkan::event::position2d_event;
using mcs::vulkan::event::cursor_enter_event;
using mcs::vulkan::event::Key;
using mcs::vulkan::event::MouseButtons;
using mcs::vulkan::event::ModifierKey;
using mcs::vulkan::event::Action;

struct input_frame
{

    enum class PointerDevice : std::uint8_t
    {
        Unknown,
        Touch,
        Mouse,
        Stylus,
        InvertedStylus,
        Trackpad
    };

    using Key = mcs::vulkan::event::Key;
    using scroll_event = mcs::vulkan::event::scroll_event;
    using cursor_enter_event = mcs::vulkan::event::cursor_enter_event;

    enum class MouseButton : std::uint8_t
    {
        eUNDEFINED = 0xFF,
        eMOUSE_BUTTON_1 = 0,
        eMOUSE_BUTTON_2 = 1,
        eMOUSE_BUTTON_3 = 2,
        eMOUSE_BUTTON_4 = 3,
        eMOUSE_BUTTON_5 = 4,
        eMOUSE_BUTTON_6 = 5,
        eMOUSE_BUTTON_7 = 6,
        eMOUSE_BUTTON_8 = 7,
        eMOUSE_BUTTON_LAST = eMOUSE_BUTTON_8,
        eMOUSE_BUTTON_LEFT = eMOUSE_BUTTON_1,
        eMOUSE_BUTTON_RIGHT = eMOUSE_BUTTON_2,
        eMOUSE_BUTTON_MIDDLE = eMOUSE_BUTTON_3,
        eSIZE = static_cast<std::uint8_t>(eMOUSE_BUTTON_LAST) + 1
    };

    enum class HeldState : std::uint8_t
    {
        Up,
        Down
    };
    enum class Transition : std::uint8_t
    {
        Press,
        Release
    };
    enum class PointerState : std::uint8_t
    {
        Outside,
        Hover,
        Down,
        DownMove
    };

    struct event_context
    {
        std::array<HeldState, std::to_underlying(Key::eSIZE)> keys{};
        std::array<HeldState, static_cast<std::size_t>(MouseButton::eSIZE)> buttons{};
        ModifierKey modifier{};

        PointerState pointer_state = PointerState::Outside;
        PointerDevice pointer_device = PointerDevice::Unknown;
        double pointer_x = 0.0;
        double pointer_y = 0.0;
        bool pointer_position_valid = false;

        constexpr decltype(auto) get_keyboard_event(this auto &&self, Key k) noexcept
        {
            return std::forward_like<decltype(self)>(self.keys[std::to_underlying(k)]);
        }

        constexpr decltype(auto) get_mousebutton_event(this auto &&self,
                                                       MouseButton b) noexcept
        {
            return std::forward_like<decltype(self)>(self.buttons[std::to_underlying(b)]);
        }

        constexpr bool any_button_down() const noexcept
        {
            for (auto s : buttons)
                if (s == HeldState::Down)
                    return true;
            return false;
        }
    };

    struct key_change
    {
        Key key{};
        Transition transition{};
        bool repeat{};
        ModifierKey modifier{};
    };

    struct button_change
    {
        MouseButton button{};
        Transition transition{};
        bool repeat{};
        ModifierKey modifier{};
    };

    struct move_change
    {
        double x = 0.0, y = 0.0;
        double dx = 0.0, dy = 0.0;
    };

    struct char_change
    {
        unsigned codepoint = 0;
    };

    template <class T>
    struct frame
    {
        event_context context;
        T change;
    };

    // NOTE: 枚举转发到下游的全部类型
    template <class T>
    static consteval bool is_change()
    {
        return std::same_as<T, key_change> || std::same_as<T, button_change> ||
               std::same_as<T, move_change> ||
               std::same_as<T, mcs::vulkan::event::scroll_event> ||
               std::same_as<T, mcs::vulkan::event::cursor_enter_event> ||
               std::same_as<T, char_change>;
    }

    template <class... Ts>
    struct changes_checked
    {
        static_assert((is_change<Ts>() && ...),
                      "consume_t 只允许 input_frame 的 change 类型");
        using type = std::tuple<Ts...>;
    };

    template <class... Ts>
    using changes = typename changes_checked<Ts...>::type;

    template <class PlatformButton>
    static constexpr MouseButton map_button(PlatformButton b) noexcept
    {
        using P = PlatformButton;
        switch (b)
        {
        case P::eMOUSE_BUTTON_LEFT:
            return MouseButton::eMOUSE_BUTTON_LEFT;
        case P::eMOUSE_BUTTON_RIGHT:
            return MouseButton::eMOUSE_BUTTON_RIGHT;
        case P::eMOUSE_BUTTON_MIDDLE:
            return MouseButton::eMOUSE_BUTTON_MIDDLE;
        case P::eMOUSE_BUTTON_4:
            return MouseButton::eMOUSE_BUTTON_4;
        case P::eMOUSE_BUTTON_5:
            return MouseButton::eMOUSE_BUTTON_5;
        case P::eMOUSE_BUTTON_6:
            return MouseButton::eMOUSE_BUTTON_6;
        case P::eMOUSE_BUTTON_7:
            return MouseButton::eMOUSE_BUTTON_7;
        case P::eMOUSE_BUTTON_8:
            return MouseButton::eMOUSE_BUTTON_8;
        case P::eMOUSE_BUTTON_LAST:
            return MouseButton::eMOUSE_BUTTON_LAST;
        default:
            return MouseButton::eUNDEFINED;
        }
    }

    template <class Event>
    static constexpr auto build_change(const event_context &ctx, const Event &e) noexcept
    {
        using T = std::remove_cvref_t<Event>;

        if constexpr (std::same_as<T, mcs::vulkan::event::keyboard_event>)
        {
            return frame<key_change>{ctx, key_change{e.key,
                                                     (e.press() || e.repeat())
                                                         ? Transition::Press
                                                         : Transition::Release,
                                                     e.repeat(), e.modifier_key}};
        }
        else if constexpr (std::same_as<T, mcs::vulkan::event::mousebutton_event>)
        {
            return frame<button_change>{ctx, button_change{map_button(e.button),
                                                           (e.press() || e.repeat())
                                                               ? Transition::Press
                                                               : Transition::Release,
                                                           e.repeat(), e.modifier_key}};
        }
        else if constexpr (std::same_as<T, mcs::vulkan::event::position2d_event>)
        {
            const double dx = ctx.pointer_position_valid ? e.xpos - ctx.pointer_x : 0.0;
            const double dy = ctx.pointer_position_valid ? e.ypos - ctx.pointer_y : 0.0;
            return frame<move_change>{ctx, move_change{e.xpos, e.ypos, dx, dy}};
        }
        else if constexpr (std::same_as<T, mcs::vulkan::event::scroll_event>)
        {
            return frame<mcs::vulkan::event::scroll_event>{ctx, e};
        }
        else if constexpr (std::same_as<T, mcs::vulkan::event::cursor_enter_event>)
        {
            return frame<mcs::vulkan::event::cursor_enter_event>{ctx, e};
        }
        else if constexpr (std::same_as<T, mcs::vulkan::event::char_event>)
        {
            return frame<char_change>{ctx, char_change{e.codepoint}};
        }
        // 其余事件没有 return：auto 推导为 void，调用方不转发。
    }

    template <class T>
    static constexpr void apply_change(event_context &ctx, const frame<T> &f) noexcept
    {
        using U = std::remove_cvref_t<T>;

        if constexpr (std::same_as<U, key_change>)
        {
            ctx.keys[std::to_underlying(f.change.key)] =
                f.change.transition == Transition::Press ? HeldState::Down
                                                         : HeldState::Up;
            ctx.modifier = f.change.modifier;
        }
        else if constexpr (std::same_as<U, button_change>)
        {
            ctx.buttons[std::to_underlying(f.change.button)] =
                f.change.transition == Transition::Press ? HeldState::Down
                                                         : HeldState::Up;
            ctx.modifier = f.change.modifier;

            if (f.change.transition == Transition::Press)
            {
                ctx.pointer_device = PointerDevice::Mouse;
                if (ctx.pointer_state != PointerState::DownMove)
                    ctx.pointer_state = PointerState::Down;
            }
            else
            {
                if (ctx.any_button_down())
                {
                    if (ctx.pointer_state != PointerState::DownMove)
                        ctx.pointer_state = PointerState::Down;
                }
                else
                {
                    ctx.pointer_state = (ctx.pointer_state == PointerState::Outside)
                                            ? PointerState::Outside
                                            : PointerState::Hover;
                }
            }
        }
        else if constexpr (std::same_as<U, move_change>)
        {
            ctx.pointer_x = f.change.x;
            ctx.pointer_y = f.change.y;
            ctx.pointer_position_valid = true;
            ctx.pointer_state =
                ctx.any_button_down() ? PointerState::DownMove : PointerState::Hover;
            if (ctx.pointer_device == PointerDevice::Unknown)
                ctx.pointer_device = PointerDevice::Mouse;
        }
        else if constexpr (std::same_as<U, mcs::vulkan::event::cursor_enter_event>)
        {
            if (f.change.value)
            {
                ctx.pointer_device = PointerDevice::Mouse;
                ctx.pointer_state =
                    ctx.any_button_down() ? PointerState::Down : PointerState::Hover;
            }
            else
            {
                ctx.pointer_device = PointerDevice::Unknown;
                ctx.pointer_state = PointerState::Outside;
                ctx.pointer_position_valid = false;
            }
        }
        // scroll / char：不改变 ctx
    }
};

namespace gesture
{
    using intent::claim_state;
    using intent::time_point;

    struct none_payload
    {
        friend constexpr bool operator==(none_payload, none_payload) = default;
    };

    template <class T>
    inline constexpr bool is_none_payload = std::is_same_v<T, none_payload>;

    namespace state
    {
        constexpr claim_state latch(claim_state &cur, claim_state s) noexcept
        {
            if (cur == claim_state::ready && s != claim_state::idle)
                s = claim_state::ready;
            cur = s;
            return s;
        }
        constexpr claim_state hold(claim_state &cur) noexcept
        {
            return latch(cur, claim_state::hold);
        }
        constexpr claim_state idle(claim_state &cur) noexcept
        {
            return latch(cur, claim_state::idle);
        }
        constexpr claim_state ready(claim_state &cur) noexcept
        {
            return latch(cur, claim_state::ready);
        }
        constexpr claim_state keep(claim_state &cur) noexcept
        {
            return latch(cur, cur);
        }
    } // namespace state

    // 非局部 base：name / fn_name / policy / payload_t 都在库里
    template <class Payload, static_string Name, static_string Fn, class Policy>
    struct trait_base
    {
        using payload_t = Payload;
        static constexpr auto name = Name;
        static constexpr auto fn_name = Fn;
        using policy = Policy;
    };

    // 数据槽：只有 data；none_payload 时为空
    template <class Trait, bool = is_none_payload<typename Trait::payload_t>>
    struct slot;

    template <class Trait>
    struct slot<Trait, false>
    {
        using payload_t = typename Trait::payload_t;
        [[no_unique_address]] payload_t data{};

        template <class Event>
        constexpr void collect(time_point t, const Event &e) noexcept
        {
            Trait::collect(t, data, e);
        }
    };

    template <class Trait>
    struct slot<Trait, true>
    {
        template <class... Args>
        constexpr void collect(Args &&...) noexcept
        {
        }
    };

    template <class Policy>
    struct press_watch
    {
        bool down{};
        time_point down_at{};
        double down_x{};
        double down_y{};

        constexpr int operator()(const input_frame::frame<input_frame::button_change> &f,
                                 time_point now) noexcept
        {
            const auto &b = f.change;
            if (b.button != Policy::button)
                return 0;
            if (b.transition == input_frame::Transition::Press)
            {
                if (b.repeat)
                    return 0;
                down = true;
                down_at = now;
                down_x = f.context.pointer_x;
                down_y = f.context.pointer_y;
                return 1;
            }
            if (!down)
                return 0;
            down = false;
            const bool quick = now - down_at <= time_point{Policy::tap_max_ms};
            const bool still =
                std::hypot(f.context.pointer_x - down_x, f.context.pointer_y - down_y) <=
                Policy::slop_px;
            return (quick && still) ? 2 : -1;
        }

        constexpr void clear() noexcept
        {
            down = false;
        }
    };

    // ── 语义事件 ────────────────────────────────────────────────────
    struct click_event
    {
        double x{}, y{};
        time_point at{};
    };
    struct multi_click_event
    {
        double x{}, y{};
        int count{};
        time_point at{};
    };
    enum class drag_phase : std::uint8_t
    {
        begin,
        move,
        end
    };
    struct drag_event
    {
        drag_phase phase{};
        double x{}, y{}, dx{}, dy{};
        double total_dx{}, total_dy{};
        time_point at{};
        ModifierKey modifier{};
    };
    struct wheel_event
    {
        int delta{};
        time_point at{};
    };
    struct key_event
    {
        Key key{};
        input_frame::Transition transition{};
        time_point at{};
        bool repeat{};
    };

    // ── click_template ──────────────────────────────────────────────
    template <class Trait>
    struct click_template
    {
        using policy = typename Trait::policy;
        static constexpr auto name = Trait::name;
        static constexpr auto fn_name = Trait::fn_name;
        using consume_t = input_frame::changes<input_frame::button_change>;

        claim_state cur{};
        press_watch<policy> watch{};
        slot<Trait> in{};

        template <class Self>
        constexpr claim_state feed(
            Self &self, const input_frame::frame<input_frame::button_change> &f,
            time_point now) noexcept
        {
            switch (watch(f, now))
            {
            case 1:
                return state::hold(cur);
            case 2:
                in.collect(now,
                           click_event{f.context.pointer_x, f.context.pointer_y, now});
                return state::ready(cur);
            case -1:
                return state::idle(cur);
            default:
                return watch.down ? state::hold(cur) : state::keep(cur);
            }
        }

        template <class Self>
        constexpr claim_state tick(Self &, time_point) noexcept
        {
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state win(Self &self) noexcept
        {
            self.template invoke<fn_name>(in.data);
            cur = claim_state::idle;
            return cur;
        }

        template <class Self>
        constexpr claim_state lose(Self &) noexcept
        {
            watch.clear();
            cur = claim_state::idle;
            return cur;
        }
    };

    // ── multi_click_template ────────────────────────────────────────
    template <class Trait>
    struct multi_click_template
    {
        using policy = typename Trait::policy;
        static constexpr auto name = Trait::name;
        static constexpr auto fn_name = Trait::fn_name;
        using consume_t = input_frame::changes<input_frame::button_change>;

        claim_state cur{};
        press_watch<policy> watch{};
        slot<Trait> in{};
        int clicks{};
        time_point last{};
        bool armed{};

        template <class Self>
        constexpr claim_state feed(
            Self &self, const input_frame::frame<input_frame::button_change> &f,
            time_point now) noexcept
        {
            if (armed && now - last > time_point{policy::gap_ms})
            {
                reset_chain();
                (void)state::idle(cur);
            }
            switch (watch(f, now))
            {
            case 1:
                return state::hold(cur);
            case 2: {
                ++clicks;
                armed = true;
                last = now;
                if (clicks >= policy::count)
                {
                    const int count = clicks;
                    reset_chain();
                    in.collect(now, multi_click_event{f.context.pointer_x,
                                                      f.context.pointer_y, count, now});
                    return state::ready(cur);
                }
                return state::hold(cur);
            }
            case -1:
                reset_chain();
                return state::idle(cur);
            default:
                return (armed || clicks > 0 || watch.down) ? state::hold(cur)
                                                           : state::keep(cur);
            }
        }

        template <class Self>
        constexpr claim_state tick(Self &, time_point now) noexcept
        {
            if (armed && now - last > time_point{policy::gap_ms})
            {
                reset_chain();
                return state::idle(cur);
            }
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state win(Self &self) noexcept
        {
            self.template invoke<fn_name>(in.data);
            reset_chain();
            cur = claim_state::idle;
            return cur;
        }

        template <class Self>
        constexpr claim_state lose(Self &) noexcept
        {
            reset_chain();
            cur = claim_state::idle;
            return cur;
        }

        constexpr void reset_chain() noexcept
        {
            clicks = 0;
            armed = false;
            watch.clear();
        }
    };

    // ── drag_template ───────────────────────────────────────────────
    template <class Trait>
    struct drag_template
    {
        using policy = typename Trait::policy;
        static constexpr auto name = Trait::name;
        static constexpr auto fn_name = Trait::fn_name;
        using consume_t =
            input_frame::changes<input_frame::button_change, input_frame::move_change>;

        claim_state cur{};
        slot<Trait> in{};
        double down_x{}, down_y{}, last_x{}, last_y{};
        bool down{}, dragging{}, finished_{};

        template <class Self>
        constexpr claim_state feed(
            Self &self, const input_frame::frame<input_frame::button_change> &f,
            time_point now) noexcept
        {
            if (f.change.button != policy::button)
                return state::keep(cur);
            if (f.change.transition == input_frame::Transition::Press)
            {
                if (f.change.repeat)
                    return state::keep(cur);
                if (cur != claim_state::idle)
                    (void)state::idle(cur);
                down = true;
                dragging = false;
                down_x = last_x = f.context.pointer_x;
                down_y = last_y = f.context.pointer_y;
                return state::hold(cur);
            }
            down = false;
            if (!dragging)
                return state::idle(cur);
            dragging = false;
            finished_ = true;
            in.collect(
                now, drag_event{drag_phase::end, f.context.pointer_x, f.context.pointer_y,
                                0.0, 0.0, f.context.pointer_x - down_x,
                                f.context.pointer_y - down_y, now, f.context.modifier});
            return state::ready(cur);
        }

        template <class Self>
        constexpr claim_state feed(Self &self,
                                   const input_frame::frame<input_frame::move_change> &f,
                                   time_point now) noexcept
        {
            if (!down)
                return state::keep(cur);
            const auto &m = f.change;
            if (!dragging)
            {
                if (std::hypot(m.x - down_x, m.y - down_y) <= policy::slop_px)
                {
                    last_x = m.x;
                    last_y = m.y;
                    return state::hold(cur);
                }
                dragging = true;
                last_x = m.x;
                last_y = m.y;
                in.collect(now,
                           drag_event{drag_phase::begin, m.x, m.y, 0.0, 0.0, m.x - down_x,
                                      m.y - down_y, now, f.context.modifier});
                return state::ready(cur);
            }
            const double dx = m.x - last_x;
            const double dy = m.y - last_y;
            last_x = m.x;
            last_y = m.y;
            in.collect(now, drag_event{drag_phase::move, m.x, m.y, dx, dy, m.x - down_x,
                                       m.y - down_y, now, f.context.modifier});
            return state::ready(cur);
        }

        template <class Self>
        constexpr claim_state tick(Self &, time_point) noexcept
        {
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state win(Self &self) noexcept
        {
            self.template invoke<fn_name>(in.data);
            cur = finished_ ? claim_state::idle : claim_state::hold;
            finished_ = false;
            return cur;
        }

        template <class Self>
        constexpr claim_state lose(Self &) noexcept
        {
            down = false;
            dragging = false;
            finished_ = false;
            cur = claim_state::idle;
            return cur;
        }
    };

    // ── hover_template（none） ─────────────────────────────────────
    template <class Trait>
    struct hover_template
    {
        static constexpr auto name = Trait::name;
        static constexpr auto fn_name = Trait::fn_name;
        using consume_t = input_frame::changes<input_frame::cursor_enter_event>;

        claim_state cur{};
        slot<Trait> in{};

        template <class Self>
        constexpr claim_state feed(
            Self &self, const input_frame::frame<input_frame::cursor_enter_event> &f,
            time_point) noexcept
        {
            if (f.change.value)
                return state::ready(cur);
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state tick(Self &, time_point) noexcept
        {
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state win(Self &self) noexcept
        {
            self.template invoke<fn_name>();
            cur = claim_state::idle;
            return cur;
        }

        template <class Self>
        constexpr claim_state lose(Self &) noexcept
        {
            cur = claim_state::idle;
            return cur;
        }
    };

    // ── wheel_template ─────────────────────────────────────────────
    template <class Trait>
    struct wheel_template
    {
        static constexpr auto name = Trait::name;
        static constexpr auto fn_name = Trait::fn_name;
        using consume_t = input_frame::changes<scroll_event>;

        claim_state cur{};
        slot<Trait> in{};

        template <class Self>
        constexpr claim_state feed(Self &self, const input_frame::frame<scroll_event> &f,
                                   time_point now) noexcept
        {
            in.collect(now, wheel_event{static_cast<int>(f.change.yoffset), now});
            return state::ready(cur);
        }

        template <class Self>
        constexpr claim_state tick(Self &, time_point) noexcept
        {
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state win(Self &self) noexcept
        {
            self.template invoke<fn_name>(in.data);
            cur = claim_state::idle;
            return cur;
        }

        template <class Self>
        constexpr claim_state lose(Self &) noexcept
        {
            cur = claim_state::idle;
            return cur;
        }
    };

    // ── key_template（none） ───────────────────────────────────────
    template <class Trait>
    struct key_template
    {
        using policy = typename Trait::policy;
        static constexpr auto name = Trait::name;
        static constexpr auto fn_name = Trait::fn_name;
        using consume_t = input_frame::changes<input_frame::key_change>;

        claim_state cur{};
        slot<Trait> in{};

        template <class Self>
        constexpr claim_state feed(Self &self,
                                   const input_frame::frame<input_frame::key_change> &f,
                                   time_point) noexcept
        {
            if (f.change.transition == input_frame::Transition::Press &&
                !f.change.repeat && f.change.key == policy::key)
                return state::ready(cur);
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state tick(Self &, time_point) noexcept
        {
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state win(Self &self) noexcept
        {
            self.template invoke<fn_name>();
            cur = claim_state::idle;
            return cur;
        }

        template <class Self>
        constexpr claim_state lose(Self &) noexcept
        {
            cur = claim_state::idle;
            return cur;
        }
    };

    // ── key_observer_template ──────────────────────────────────────
    template <class Trait>
    struct key_observer_template
    {
        static constexpr auto name = Trait::name;
        static constexpr auto fn_name = Trait::fn_name;
        using consume_t = input_frame::changes<input_frame::key_change>;

        claim_state cur{};
        slot<Trait> in{};

        template <class Self>
        constexpr claim_state feed(Self &self,
                                   const input_frame::frame<input_frame::key_change> &f,
                                   time_point now) noexcept
        {
            in.collect(
                now, key_event{f.change.key, f.change.transition, now, f.change.repeat});
            return state::ready(cur);
        }

        template <class Self>
        constexpr claim_state tick(Self &, time_point) noexcept
        {
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state win(Self &self) noexcept
        {
            self.template invoke<fn_name>(in.data);
            cur = claim_state::idle;
            return cur;
        }

        template <class Self>
        constexpr claim_state lose(Self &) noexcept
        {
            cur = claim_state::idle;
            return cur;
        }
    };

    // ── chord_template ─────────────────────────────────────────────
    template <class Trait>
    struct chord_template
    {
        static constexpr auto name = Trait::name;
        static constexpr auto fn_name = Trait::fn_name;
        using consume_t = input_frame::changes<input_frame::key_change>;

        claim_state cur{};
        slot<Trait> in{};

        template <class Self>
        constexpr claim_state feed(Self &self,
                                   const input_frame::frame<input_frame::key_change> &f,
                                   time_point now) noexcept
        {
            if (auto e = Trait::match(f.change, now))
            {
                in.collect(now, *e);
                return state::ready(cur);
            }
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state tick(Self &, time_point) noexcept
        {
            return state::keep(cur);
        }

        template <class Self>
        constexpr claim_state win(Self &self) noexcept
        {
            self.template invoke<fn_name>(in.data);
            cur = claim_state::idle;
            return cur;
        }

        template <class Self>
        constexpr claim_state lose(Self &) noexcept
        {
            cur = claim_state::idle;
            return cur;
        }
    };
} // namespace gesture

auto &inputTranslation()
{
    static auto input = glfw_input_translation{};
    return input;
}

using hover_fn_t = void (*)(shader_data::hover_data r, InputCtx &, ui_new::ScreenWidget *,
                            void *obj) noexcept;
struct object_info
{
    void *object{};
    hover_fn_t hover_fn{};
    object_info() = default;
    object_info(const object_info &) = delete;
    object_info &operator=(const object_info &) = delete;
    constexpr object_info(object_info &&o) noexcept
        : object{std::exchange(o.object, {})}, hover_fn{std::exchange(o.hover_fn, {})} {};
    constexpr object_info &operator=(object_info &&o) noexcept
    {
        if (this != &o)
        {
            object = std::exchange(o.object, {});
            hover_fn = std::exchange(o.hover_fn, {});
        }
        return *this;
    };
    constexpr ~object_info() noexcept
    {
        object = {};
        hover_fn = {};
    }
};
using ObjectPool = soa_vector<object_info>;
using ProxyObject = proxy_value<ObjectPool>;
auto &object_pool()
{
    static ObjectPool pool{};
    return pool;
}

// table 生成的对象根需要同时提供 hover_fn（对象身份）与 hover_protocol /
// hover_handler（GPU 通知入口）；input_binding 与 input_event 也必须成对出现。
// 这些概念把原来分散在 asRenderObject 里的四个 requires 探测合并成显式契约。
template <class Agg>
concept HasHoverField = requires(Agg &agg) { agg.hover_fn; };
template <class Agg>
concept HasHoverProtocol = requires(Agg &agg) {
    agg.template invoke<"hover_protocol">();
    requires std::is_pointer_v<
        std::remove_cvref_t<decltype(agg.template invoke<"hover_protocol">())>>;
};
template <class Agg>
concept HasHoverHandler = requires(Agg &agg) {
    agg.template invoke<"hover_handler">(std::declval<shader_data::hover_data>(),
                                         std::declval<InputCtx &>(),
                                         static_cast<ui_new::ScreenWidget *>(nullptr));
};
template <class Agg>
concept HasInputBinding = requires(Agg &agg) { agg.input_binding; };
template <class Agg>
concept HasInputEvent = requires(Agg &agg) {
    agg.template invoke<"input_event">(
        std::declval<const mcs::vulkan::event::position2d_event &>());
};

namespace render
{
    // NOTE: 实现 RenderObject 的匿名实现类的效果
    template <class Agg>
    struct AggRenderObject final : ui_new::RenderObject
    {
        Agg agg;

        constexpr explicit AggRenderObject(Agg a) noexcept : agg(std::move(a)) {}

        constexpr void render(ui_new::ScreenWidget *s, ui_new::Widget *owner,
                              render_context &ctx) override
        {
            agg.template invoke<"render">(s, owner, ctx);
        }

        constexpr void tick(ui_new::ScreenWidget *s, ui_new::Widget *owner,
                            render_context &ctx) override
        {
            agg.template invoke<"tick">(s, owner, ctx);
        }
    };

    template <class Agg>
    [[nodiscard]] constexpr auto asRenderObject(Agg &&a)
    {
        using D = std::decay_t<Agg>;
        auto renderObject = std::make_unique<AggRenderObject<D>>(std::forward<Agg>(a));
        constexpr bool has_hover = HasHoverField<D>;
        static_assert(has_hover == HasHoverProtocol<D>,
                      "hover_fn and hover_protocol must be provided together");
        if constexpr (has_hover)
        {
            using hover_protocol = std::remove_pointer_t<
                decltype(std::declval<D>().template invoke<"hover_protocol">())>;
            renderObject->agg.hover_fn = object_pool().make_soa_value(
                &renderObject->agg, hover_fn_t{&hover_protocol::hover_handler});
        }

        // CPU raw input 仍按 Widget 订阅；是否激活由该表的 GPU hover 状态决定。
        constexpr bool has_input = HasInputBinding<D>;
        static_assert(has_input == HasInputEvent<D>,
                      "input_binding and input_event must be provided together");
        if constexpr (has_input)
            inputTranslation().attach(renderObject->agg.input_binding, renderObject->agg);
        return renderObject;
    }
}; // namespace render

//diff: [test_intent] end
namespace app
{
    inline constexpr std::int64_t click_max_ms = 250;
    inline constexpr std::int64_t dbl_gap_ms = 300;
    inline constexpr std::int64_t triple_gap_ms = 250;
    inline constexpr double drag_slop_px = 4.0;
    using intent::time_point;

    struct policy
    {
        struct click
        {
            static constexpr auto button = input_frame::MouseButton::eMOUSE_BUTTON_LEFT;
            static constexpr std::int64_t tap_max_ms = click_max_ms;
            static constexpr double slop_px = drag_slop_px;
        };
        struct multi
        {
            static constexpr auto button = input_frame::MouseButton::eMOUSE_BUTTON_LEFT;
            static constexpr std::int64_t tap_max_ms = click_max_ms;
            static constexpr double slop_px = drag_slop_px;
            static constexpr int count = 2;
            static constexpr std::int64_t gap_ms = dbl_gap_ms;
        };
        struct multi3
        {
            static constexpr auto button = input_frame::MouseButton::eMOUSE_BUTTON_LEFT;
            static constexpr std::int64_t tap_max_ms = click_max_ms;
            static constexpr double slop_px = drag_slop_px;
            static constexpr int count = 3;
            static constexpr std::int64_t gap_ms = triple_gap_ms;
        };
        struct drag
        {
            static constexpr auto button = input_frame::MouseButton::eMOUSE_BUTTON_LEFT;
            static constexpr double slop_px = drag_slop_px;
        };
        struct hover
        {
        };
        struct wheel
        {
        };
        // 右键：和左键一样是 click_template，只是按钮不同。
        struct right_click
        {
            static constexpr auto button = input_frame::MouseButton::eMOUSE_BUTTON_RIGHT;
            static constexpr std::int64_t tap_max_ms = click_max_ms;
            static constexpr double slop_px = drag_slop_px;
        };
        // key_observer 不消费 button policy；这里只是 trait_base 的类型位。
        struct key
        {
        };
        struct shortcut
        {
        };
    };

    inline time_point elapsed_ms() noexcept
    {
        static const auto t0 = std::chrono::steady_clock::now();
        return std::chrono::duration_cast<time_point>(std::chrono::steady_clock::now() -
                                                      t0);
    }
}; // namespace app
namespace table_ui
{
    // ═════════════════════════════════════════════════════════════════════
    // 输入适配层：gesture traits / JSON → row / field_traits。
    // row_type 只在这一层和文件末尾的 backend 段出现；table 框架不引用具体 row。
    // ═════════════════════════════════════════════════════════════════════
    using app::time_point;
    using app::policy;
    namespace input
    {
        struct click_payload
        {
            double x{}, y{};
            time_point at{};
        };
        struct Trait_click : gesture::trait_base<click_payload, static_string{"click"},
                                                 static_string{"on_click"}, policy::click>
        {
            static void collect(time_point, payload_t &d,
                                const gesture::click_event &e) noexcept
            {
                d = {e.x, e.y, e.at};
            }
        };
        using click_template_recognizer = gesture::click_template<Trait_click>;

        struct multi_click_payload
        {
            double x{}, y{};
            int count{};
            time_point at{};
        };
        struct Trait_double_click
            : gesture::trait_base<multi_click_payload, static_string{"double_click"},
                                  static_string{"on_double_click"}, policy::multi>
        {
            static void collect(time_point, payload_t &d,
                                const gesture::multi_click_event &e) noexcept
            {
                d = {e.x, e.y, e.count, e.at};
            }
        };
        struct Trait_triple_click
            : gesture::trait_base<multi_click_payload, static_string{"triple_click"},
                                  static_string{"on_triple_click"}, policy::multi3>
        {
            static void collect(time_point, payload_t &d,
                                const gesture::multi_click_event &e) noexcept
            {
                d = {e.x, e.y, e.count, e.at};
            }
        };

        struct drag_payload
        {
            gesture::drag_phase phase{};
            double x{}, y{}, dx{}, dy{};
            double total_dx{}, total_dy{};
            ModifierKey modifier{};
            time_point at{};
        };
        struct Trait_drag : gesture::trait_base<drag_payload, static_string{"drag"},
                                                static_string{"on_drag"}, policy::drag>
        {
            static void collect(time_point, payload_t &d,
                                const gesture::drag_event &e) noexcept
            {
                d = {e.phase,    e.x,        e.y,        e.dx, e.dy,
                     e.total_dx, e.total_dy, e.modifier, e.at};
            }
        };

        struct Trait_hover
            : gesture::trait_base<gesture::none_payload, static_string{"hover"},
                                  static_string{"on_hover"}, policy::hover>
        {
        };

        struct wheel_payload
        {
            int delta{};
            time_point at{};
        };
        struct Trait_wheel : gesture::trait_base<wheel_payload, static_string{"wheel"},
                                                 static_string{"on_wheel"}, policy::wheel>
        {
            static void collect(time_point, payload_t &d,
                                const gesture::wheel_event &e) noexcept
            {
                d = {e.delta, e.at};
            }
        };

        // ── 事件范围扩展：右键 / 键盘 / 文本 ──────────────────────────
        struct Trait_right_click
            : gesture::trait_base<click_payload, static_string{"right_click"},
                                  static_string{"on_right_click"}, policy::right_click>
        {
            static void collect(time_point, payload_t &d,
                                const gesture::click_event &e) noexcept
            {
                d = {e.x, e.y, e.at};
            }
        };

        struct key_payload
        {
            Key key{};
            input_frame::Transition transition{};
            time_point at{};
            bool repeat{};
        };
        struct Trait_key : gesture::trait_base<key_payload, static_string{"key"},
                                               static_string{"on_key"}, policy::key>
        {
            static void collect(time_point, payload_t &d,
                                const gesture::key_event &e) noexcept
            {
                d = {e.key, e.transition, e.at, e.repeat};
            }
        };

        // 文本不是手势：由 input_event 直接投递 on_char，不经过 arbiter。
        struct char_payload
        {
            unsigned codepoint{};
            time_point at{};
        };

        // 事件范围 = 这棵类型树 + char 的直投通道。
        // 加事件：加一个 trait + 一个 leaf；表对象补对应 on_xxx。
        using input_tree_path = intent::all_of<
            intent::refines<
                intent::leaf<click_template_recognizer>,
                intent::all_of<intent::leaf<gesture::drag_template<Trait_drag>>,
                               intent::refines<intent::leaf<gesture::multi_click_template<
                                                   Trait_double_click>>,
                                               intent::leaf<gesture::multi_click_template<
                                                   Trait_triple_click>>>>>,
            intent::leaf<gesture::hover_template<Trait_hover>>,
            intent::leaf<gesture::wheel_template<Trait_wheel>>,
            intent::leaf<gesture::click_template<Trait_right_click>>,
            intent::leaf<gesture::key_observer_template<Trait_key>>>;
    }; // namespace input

    template <class Self>
    struct Protocol
    {
        static constexpr void hover_handler(shader_data::hover_data r, InputCtx &inputCtx,
                                            ui_new::ScreenWidget *screen,
                                            void *obj) noexcept
        {
            assert(obj != nullptr);
            static_cast<Self *>(obj)->template invoke<"hover_handler">(r, inputCtx,
                                                                       screen);
        }
    };

    inline constexpr std::string_view kBackendResponseJson = R"json(
    {
    "columns": [
        { "key": "id",          "title": "ID",       "type": "int" },
        { "key": "name",        "title": "Name",     "type": "text" },
        { "key": "status",      "title": "Status",   "type": "int" },
        { "key": "size_bytes",  "title": "Size",     "type": "int" },
        { "key": "modified_at", "title": "Modified", "type": "timestamp" },
        { "key": "kind",        "title": "Kind",     "type": "int" },
        { "key": "path",        "title": "Path",     "type": "text" },
        { "key": "note",        "title": "Note",     "type": "text" }
    ],
    "rows": [
        { "id": 1,  "name": "asset_00.gltf", "status": 0, "size_bytes": 12288,  "modified_at": "2026-10-10T09:30:00Z", "kind": 0, "path": "assets/scene/sub00/asset_00.gltf", "note": "cached" },
        { "id": 2,  "name": "asset_01.gltf", "status": 1, "size_bytes": 19456,  "modified_at": "2026-10-11T14:05:00Z", "kind": 1, "path": "assets/scene/sub00/asset_01.gltf", "note": "3 blocks" },
        { "id": 3,  "name": "asset_02.gltf", "status": 2, "size_bytes": 26624,  "modified_at": "2026-10-12T08:12:00Z", "kind": 2, "path": "assets/scene/sub00/asset_02.gltf", "note": "hot" },
        { "id": 4,  "name": "asset_03.gltf", "status": 0, "size_bytes": 33792,  "modified_at": "2026-10-13T19:40:00Z", "kind": 3, "path": "assets/scene/sub00/asset_03.gltf", "note": "cold" },
        { "id": 5,  "name": "asset_04.gltf", "status": 1, "size_bytes": 40960,  "modified_at": "2026-10-14T11:20:00Z", "kind": 0, "path": "assets/scene/sub00/asset_04.gltf", "note": "cached" },
        { "id": 6,  "name": "asset_05.gltf", "status": 2, "size_bytes": 48128,  "modified_at": "2026-10-15T16:55:00Z", "kind": 1, "path": "assets/scene/sub00/asset_05.gltf", "note": "3 blocks" },
        { "id": 7,  "name": "asset_06.gltf", "status": 0, "size_bytes": 55296,  "modified_at": "2026-10-16T07:05:00Z", "kind": 2, "path": "assets/scene/sub00/asset_06.gltf", "note": null },
        { "id": 8,  "name": "asset_07.gltf", "status": 1, "size_bytes": 62464,  "modified_at": "2026-10-17T21:30:00Z", "kind": 3, "path": "assets/scene/sub00/asset_07.gltf", "note": "hot" },
        { "id": 9,  "name": "asset_08.gltf", "status": 2, "size_bytes": 69632,  "modified_at": "2026-10-18T10:10:00Z", "kind": 0, "path": "assets/scene/sub00/asset_08.gltf", "note": "cold" },
        { "id": 10, "name": "asset_09.gltf", "status": 0, "size_bytes": 76800,  "modified_at": "2026-10-19T13:45:00Z", "kind": 1, "path": "assets/scene/sub00/asset_09.gltf", "note": "cached" },
        { "id": 11, "name": "asset_10.gltf", "status": 1, "size_bytes": 83968,  "modified_at": "2026-10-20T18:20:00Z", "kind": 2, "path": "assets/scene/sub01/asset_10.gltf", "note": "3 blocks" },
        { "id": 12, "name": "asset_11.gltf", "status": 2, "size_bytes": 91136,  "modified_at": "2026-10-21T05:55:00Z", "kind": 3, "path": "assets/scene/sub01/asset_11.gltf", "note": "hot" }
    ]
    }
    )json";
    // ---- 你的枚举（按实际取值补全）----
    // 名字和渲染层一致；JSON 仍是后端原始 int code，名字用数组按 code 查。

    // 枚举名字全部来自反射（enumerators_of + identifier_of），不再手写数组。
    template <class E>
    [[nodiscard]] std::string_view enum_name(E value) noexcept
    {
        constexpr auto enumerators =
            std::define_static_array(std::meta::enumerators_of(^^E));
        constexpr std::size_t count = enumerators.size();
        template for (constexpr auto I : std::views::indices(count))
        {
            constexpr auto e = enumerators[I];
            constexpr auto name = std::meta::identifier_of(e);
            constexpr auto candidate = [:e:];
            if (value == candidate)
                return name;
        }
        return "?";
    }
    namespace field_detail
    {
        template <class T>
        inline constexpr bool is_char_array_v = false;
        template <std::size_t N>
        inline constexpr bool is_char_array_v<char[N]> = true;

        template <class T>
        inline constexpr bool is_optional_v = false;
        template <class T>
        inline constexpr bool is_optional_v<std::optional<T>> = true;
    } // namespace field_detail

    // ═════════════════════════════════════════════════════════════════════
    // field_traits<T>：C++ 字段类型 <-> JSON 的映射点。
    //
    //   from_json : JSON -> T（string/算术/bool 直接 get；enum 支持名字或数字；
    //               char[N] 拷贝；std::optional 支持 NULL）
    //   to_text   : T -> 展示文本（enum 名字来自反射）
    //   less      : 排序比较（optional: null 最小；char[N]: 字典序）
    //
    //   数据库映射出现的新类型（decimal、chrono、blob...）只需要特化
    //   field_traits<MyType>，parse/model/views 都不用改。
    // ═════════════════════════════════════════════════════════════════════
    template <class T>
    struct field_traits
    {
        static constexpr bool sortable = [] {
            if constexpr (std::is_enum_v<T> || field_detail::is_char_array_v<T>)
                return true;
            else if constexpr (field_detail::is_optional_v<T>)
                return field_traits<typename T::value_type>::sortable;
            else if constexpr (requires(const T &a, const T &b) { a < b; })
                return true;
            else
                return false;
        }();

        static void from_json(T &dst, const nlohmann::json &v)
        {
            if constexpr (std::is_enum_v<T>)
            {
                if (v.is_string())
                {
                    const auto text = v.get<std::string>();
                    constexpr auto enumerators =
                        std::define_static_array(std::meta::enumerators_of(^^T));
                    constexpr std::size_t count = enumerators.size();
                    template for (constexpr auto I : std::views::indices(count))
                    {
                        constexpr auto e = enumerators[I];
                        constexpr auto name = std::meta::identifier_of(e);
                        constexpr auto value = [:e:];
                        if (text == name)
                        {
                            dst = value;
                            return;
                        }
                    }
                    throw std::runtime_error("unknown enum value '" + text + "'");
                }
                dst = static_cast<T>(v.get<std::int64_t>());
            }
            else if constexpr (field_detail::is_optional_v<T>)
            {
                if (v.is_null())
                {
                    dst.reset();
                    return;
                }
                if (!dst)
                    dst.emplace();
                field_traits<typename T::value_type>::from_json(*dst, v);
            }
            else if constexpr (field_detail::is_char_array_v<T>)
            {
                const auto text = v.get<std::string>();
                const std::size_t n = std::min(text.size(), sizeof(T) - 1);
                std::memcpy(dst, text.data(), n);
                dst[n] = '\0';
            }
            else
            {
                dst = v.get<T>();
            }
        }

        static void to_text(const T &v, std::string &out)
        {
            if constexpr (std::is_enum_v<T>)
                out += enum_name(v);
            else if constexpr (field_detail::is_optional_v<T>)
            {
                if (!v)
                    out += "<null>";
                else
                    field_traits<typename T::value_type>::to_text(*v, out);
            }
            else if constexpr (field_detail::is_char_array_v<T>)
                out += std::string_view(&v[0]);
            else
                out += std::format("{}", v);
        }

        static bool less(const T &a, const T &b)
        {
            if constexpr (std::is_enum_v<T>)
                return static_cast<std::underlying_type_t<T>>(a) <
                       static_cast<std::underlying_type_t<T>>(b);
            else if constexpr (field_detail::is_optional_v<T>)
            {
                if (!b)
                    return false;
                if (!a)
                    return true;
                return field_traits<typename T::value_type>::less(*a, *b);
            }
            else if constexpr (field_detail::is_char_array_v<T>)
                return std::string_view(&a[0]) < std::string_view(&b[0]);
            else if constexpr (requires { a < b; })
                return a < b;
            else
                return false;
        }
    };

    // ---- 核心转换函数：字段名 / 类型从反射来，类型细节交给 field_traits ----
    template <class Row>
    std::vector<Row> parse_rows(std::string_view json_text)
    {
        nlohmann::json j;
        try
        {
            j = nlohmann::json::parse(json_text);
        }
        catch (const nlohmann::json::parse_error &e)
        {
            throw std::runtime_error(std::string("invalid json: ") + e.what());
        }

        if (!j.is_object() || !j.contains("rows") || !j["rows"].is_array())
            throw std::runtime_error("missing 'rows' array");

        const auto &rows = j["rows"];
        std::vector<Row> out;
        out.reserve(rows.size());

        constexpr auto members = mcs::vulkan::meta::static_nsdms_of(^^Row);
        constexpr std::size_t column_count = members.size();

        for (std::size_t i = 0; i < rows.size(); ++i)
        {
            const auto &r = rows[i];
            if (!r.is_object())
                throw std::runtime_error("row " + std::to_string(i) +
                                         " is not an object");

            Row row{};
            template for (constexpr auto I : std::views::indices(column_count))
            {
                constexpr auto m = members[I];
                constexpr std::string_view key = std::meta::identifier_of(m);
                using T = [:std::meta::type_of(m):];
                const auto it = r.find(std::string{key});
                if (it == r.end())
                    continue; // 缺列：保留默认值
                try
                {
                    field_traits<T>::from_json(row.[:m:], *it);
                }
                catch (const std::exception &e)
                {
                    throw std::runtime_error("row " + std::to_string(i) + " field '" +
                                             std::string{key} + "': " + e.what());
                }
            }
            out.push_back(std::move(row));
        }
        return out;
    }
} // namespace table_ui

namespace table_ui
{

    // ═══════════════════════════════════════════════════════════════════════
    // table 框架：只依赖输入类型（View / columns / config），不出现具体 row 类型。
    // 列数 N 从输入的 columns 数组自动推出；render / tick / on_* 是 backend 的
    // 定制点，框架只负责几何、滚动、命中和协议。
    // ═══════════════════════════════════════════════════════════════════════

    // ═══════════════════════════════════════════════════════════════════════
    // hover_data 的解释：三个数字，没有枚举。
    //   x = element —— 该单元里的第几个元素，就是 render_function 里
    //                  [column, element] 的第二个下标（源码里 // [2,0] // [2,1] 那两个数）。
    //                  0xFFFFFFFF = 单元本身（面板 / 表头底 / 单元格底）。
    //   y = row     —— 物理行；0xFFFFFFFF = 没有行（面板 / 表头）。
    //   z = column  —— 物理列；0xFFFFFFFF = 没有列（面板）。
    //   w = object  —— 对象池下标（派发入口）；0xFFFFFFFF = 没有对象。
    // 四个字段共用同一个无效值（hover_data::none / hover_invalid）。
    // 解释权在 CPU：这三个数怎么读，由写 [column, element] 的人决定。
    // 着色器对这四个字一个字节的解释都没有，只做 outPicking = inst.hover。
    // ═══════════════════════════════════════════════════════════════════════
    inline constexpr std::uint32_t hover_no_index = shader_data::hover_invalid;

    // ═══════════════════════════════════════════════════════════════════════
    // 表格滚动 / resize 总纲
    // -----------------------------------------------------------------------
    // 主线（不随实现变）：
    //   view      过滤/排序/limit 后的行序；与 table 大小无关
    //   resize    只改 viewport 容量；不改 view
    //   initial   visible = view[0, capacity)
    //   window    visible + overscan（像素滚动防露边）
    //   scroll    只改 window 在 view 上的位置，不改 viewport
    //   scissor   只裁像素，不选数据
    //
    // 骨架（每帧一次，顺序即依赖）：
    //   intent → view_spec → view_cache
    //          → metrics(view, columns)
    //          → layout(owner, size, metrics, columns)
    //          → limits(layout, metrics)
    //          → normalize(scroll, limits)
    //          → window(view_cache, layout, scroll)
    //          → bars(layout, limits, scroll) + grip(layout)
    //          → frame（只读快照）→ render
    //
    // 单一责任：
    //   intent 只写意图；calc_* 只派生；frame 只读；
    //   metrics 只答“内容多大”；columns 只答“显示哪些列”；
    //   bars 依赖 limits+scroll；grip 只依赖 layout。
    //
    // render_function：
    //   cell_surface  → 整格背景 + picking（每 cell 一个 Shape）
    //   其余列函数     → 文字 / 胶囊 / 圆点等内容
    //
    // 逻辑子组件（不是 Widget）：
    //   scroll_bar v/h、resize_grip、cell(hover/active)
    //   都有独立状态与视觉反馈；table 统一提交，不引入子节点生命周期。
    //
    // Key：
    //   1. resize 先于 scroll；layout 的输入不含 scroll。
    //   2. window 只引用 view，不复制；大表每帧 O(visible)。
    //   3. view 只在 spec.revision 变化时重建；scroll/resize 不重建。
    //   4. bars/grip 命中失败看 z==column_bar；hover_none.z == hover_no_index。
    //   5. scissor 用 framebuffer 坐标；rect_ui 是 UI 逻辑坐标。
    //   6. cell 身份 = row+column；hover/active 不按 cell 存对象。
    // ═══════════════════════════════════════════════════════════════════════
    // ── style / policy / schema ───────────────────────────────────────────
    // style：视觉尺寸；policy：行为约束；schema：列事实。
    // 框架只读这些 token，不把列数/列宽散落在算法里。
    struct table_style
    {
        float row_h = 30.0F;
        float header_h = 36.0F;
        float margin = 96.0F;
        float bar = 8.0F;
        float corner = 16.0F;
        float thumb_min = 24.0F;
        float default_w = 1100.0F;
        float default_h = 680.0F;
        float table_radius = 8.0F;
        float border_width = 1.0F;
    };

    struct table_policy
    {
        float min_w = 420.0F;
        int min_rows = 3;
        int overscan = 1;
        float snap_px = 0.02F;
        float ease_rate = 22.0F;
        int wheel_rows = 3;
        float hscroll_step = 40.0F;
        float min_dt = 0.001F;
        float default_dt = 0.016F;
    };

    // 列事实由输入提供：框架只读 width 做布局；
    // name / right 属于 backend 的渲染语义，不是框架契约。
    struct table_column_spec
    {
        std::string_view name;
        float width;
        bool right;
    };

    // table 的运行时配置：layout / behavior。demo 属于 backend_impl。
    struct table_config
    {
        table_style layout{};
        table_policy policy{};
    };

    inline constexpr std::uint32_t column_bar = 8;
    inline constexpr std::uint32_t bar_track = 0;
    inline constexpr std::uint32_t bar_thumb = 1;
    inline constexpr std::uint32_t hbar_track = 2;
    inline constexpr std::uint32_t hbar_thumb = 3;
    inline constexpr std::uint32_t resize_grip = 4;

    using rect_ui = ui_dao::rect_px;

    // 用户尺寸意图：只存 preferred/min，不存派生布局。
    struct table_size_intent
    {
        float preferred_w = 0.0F;
        float preferred_h = 0.0F;
        float min_w = 0.0F;
        float min_h = 0.0F;
    };

    // 滚动意图：当前/目标；layout 不读它。
    // x 归底部 hbar；y 归右侧 vbar；两者独立，view 变化只由 limits clamp。
    struct table_scroll_intent
    {
        double x = 0.0, y = 0.0;
        double target_x = 0.0, target_y = 0.0;
    };

    // 滚动条方向；几何/拖拽都只认这个轴。
    enum class bar_axis : std::uint8_t
    {
        vertical,
        horizontal
    };

    // thumb 拖拽只关心轴和抓取点；resize 只关心尺寸起点。
    struct table_thumb_drag
    {
        bar_axis axis = bar_axis::vertical;
        double grab = 0.0;
    };
    struct table_resize_drag
    {
        float start_w = 0.0F, start_h = 0.0F;
        double start_px = 0.0, start_py = 0.0;
    };

    // 瞬时拖拽状态：只在 begin/move/end 内有效。
    struct table_drag_intent
    {
        enum class mode : std::uint8_t
        {
            none,
            thumb,
            resize
        } value = mode::none;

        table_thumb_drag thumb{};
        table_resize_drag resize{};

        template <class Event>
        void move_resize(const ui_new::Widget *owner, table_size_intent &size,
                         const table_style &layout, const Event &e) const noexcept
        {
            if (owner == nullptr)
                return;
            const float avail_w = std::max(
                static_cast<float>(owner->size.width) - 2.0F * layout.margin, 1.0F);
            const float avail_h = std::max(
                static_cast<float>(owner->size.height) - 2.0F * layout.margin, 1.0F);
            size.preferred_w =
                std::clamp(resize.start_w + static_cast<float>(e.x - resize.start_px),
                           size.min_w, avail_w);
            size.preferred_h =
                std::clamp(resize.start_h + static_cast<float>(e.y - resize.start_py),
                           size.min_h, avail_h);
        }
    };

    // 表格协议：与 row_type 无关的 target / pointer / identity。
    namespace table_protocol
    {
        // 指针原始状态：hover/press 是协议数据；pressed 只是当前按压相位。
        // press 在释放后保留，供 click 使用；active 由 pressed 派生。
        struct pointer_state
        {
            shader_data::hover_data hover = shader_data::hover_none;
            shader_data::hover_data press = shader_data::hover_none;
            bool pressed = false;
        };

        // 逻辑子组件的身份：同一份 hover_data 协议。
        enum class part : std::uint8_t
        {
            none,
            vtrack,
            vthumb,
            htrack,
            hthumb,
            grip
        };

        // cell 身份：row/column 同一套 hover_data 协议。
        struct cell
        {
            std::uint32_t row = hover_no_index;
            std::uint32_t column = hover_no_index;

            [[nodiscard]] bool valid() const noexcept
            {
                return row != hover_no_index || column != hover_no_index;
            }
        };

        // hover_data 的唯一合成函数：table 拥有 element/row/column/object 协议。
        // 0 是合法值；hover_no_index (0xFFFFFFFF) 才表示该维不存在。
        [[nodiscard]] inline constexpr shader_data::hover_data make_hover(
            std::uint32_t element, std::uint32_t row, std::uint32_t column,
            std::uint32_t object) noexcept
        {
            return {element, row, column, object};
        }

        // hover_data → 逻辑组件 part；只有 column_bar 段才算 chrome。
        [[nodiscard]] inline part part_from_hover(
            const shader_data::hover_data &r) noexcept
        {
            if (r.z != column_bar)
                return part::none;
            switch (r.x)
            {
            case bar_track:
                return part::vtrack;
            case bar_thumb:
                return part::vthumb;
            case hbar_track:
                return part::htrack;
            case hbar_thumb:
                return part::hthumb;
            case resize_grip:
                return part::grip;
            default:
                return part::none;
            }
        }

        // hover_data → cell(row,column)；chrome 不算 cell；header 用 row=no_index。
        [[nodiscard]] inline cell cell_from_hover(
            const shader_data::hover_data &r) noexcept
        {
            if (r.z == hover_no_index || r.z == column_bar)
                return {};
            return {r.y, r.z};
        }

        // hover_data → 可转发目标；每个 on_xxx 只面对 target，不面对裸坐标。
        struct none_target
        {
        };
        struct surface_target
        {
        };
        struct header_target
        {
            std::uint32_t column = hover_no_index;
        };
        struct body_target
        {
            cell cell{};
        };
        struct bar_target
        {
            bar_axis axis = bar_axis::vertical;
            bool thumb = false;
        };
        struct grip_target
        {
        };

        using target = std::variant<none_target, surface_target, header_target,
                                    body_target, bar_target, grip_target>;

        [[nodiscard]] inline target target_from_hover(
            const shader_data::hover_data &r) noexcept
        {
            if (r.w == hover_no_index)
                return none_target{};
            if (r.z == column_bar)
            {
                switch (part_from_hover(r))
                {
                case part::vtrack:
                    return bar_target{bar_axis::vertical, false};
                case part::vthumb:
                    return bar_target{bar_axis::vertical, true};
                case part::htrack:
                    return bar_target{bar_axis::horizontal, false};
                case part::hthumb:
                    return bar_target{bar_axis::horizontal, true};
                case part::grip:
                    return grip_target{};
                case part::none:
                    return none_target{};
                }
            }
            if (r.z != hover_no_index)
            {
                if (r.y == hover_no_index)
                    return header_target{r.z};
                return body_target{{r.y, r.z}};
            }
            return surface_target{};
        }

    } // namespace table_protocol

    // ═══════════════════════════════════════════════════════════════════════
    // table：约束命名空间。
    //
    // 所有权矩阵（ability20 切片，代码即契约）：
    //   table owns:
    //     view_spec(columns+revision) / view_cache / frame(metrics/layout/limits/
    //     window/bars/grip/hover_cell/active_cell/scissors) / pointer_state /
    //     scroll/size/drag intent / owner / tick 与 render 相位/scissor /
    //     通用 chrome(surface/bars/grip) / object id→hover_data.w /
    //     行 key→hover_data.y / 命中协议组装 / DrawSink 适配。
    //   Impl provides:
    //     row SoA + schema/columns width + config/theme/resize_grip_style。
    //     apply_tick(Impl&) -> tick_result（invalidate_view / columns）；
    //     build_view(Impl&) -> views_type。
    //     apply_render(Impl&, render_context&, phase) → header/body 内容。
    //     on_click/... = 语义 target + 自己的状态；on_key 用只读 event_context。
    //   Impl never sees:
    //     Self& / frame / pointer_state / view_cache / view_spec / hover_fn /
    //     object_pool。输出只能走 draw_context(Sink)，命中只能走 hit_*。
    //   Draw:
    //     table 做 DrawSink 适配并负责 chrome/scissor 顺序；Impl 提交 UI 实例
    //     或切 pipeline/camera/mesh 状态后提交 MeshQuad（同一出口）。
    //   Hit:
    //     GPU 回读 hover_data；table 解析 target/chrome，Impl 只在 hit_* 给语义
    //     element/row/column；0 是合法对象/元素/列；0xFFFFFFFF 才是无效值。
    //   Lifecycle:
    //     tick → table 执行请求/revision/重建/清 pointer/更新 frame。
    //     render → table chrome + Impl header→body；events → table 过滤并定 target。
    //
    // 输入集合（backend_impl / backend_impl2）的元素：
    //   Data   : row_type / views_type / columns / config / noexcept move
    //   Visual : style.theme / style.resize_grip_style
    //   Render : apply_tick / build_view / apply_render(header/body phase)
    //   Events : on_click / on_right_click / on_double_click /
    //            on_triple_click / on_key / on_char（均 noexcept）
    //
    // cell/header 内容怎么注入属于 Render 的内部实现，是输入集合里的一个元素；
    // 框架不把它单独拆成概念，只约束 Render 这一步。
    //
    // 函数形状：
    //   template <table::impl::Data Impl>
    //   auto make_table_object(Impl) -> Object
    //   入口检查 impl::Data；组装 Object；再用 impl::Input<Impl> 检查完整输入。
    //   （Input 不再依赖 Self）。
    // ═══════════════════════════════════════════════════════════════════════
    namespace table
    {
        // ── core：table 的哲学轮廓 ────────────────────────────────────────
        // 只回答“table 由什么构成”，不关心 SoA / 固定数组 / 具体 backend。
        namespace core
        {
            template <class T>
            concept Column = requires(const T &c) {
                { c.width } -> std::convertible_to<float>;
            };

            template <class S>
            concept Schema = requires(const S &s, std::size_t i) {
                requires Column<std::remove_cvref_t<decltype(s[i])>>;
            };

            template <class R>
            concept Rows = requires(const R &r, std::size_t i) {
                { r.size() } -> std::convertible_to<std::size_t>;
                // core 不绑定 uint32；impl 的 hover 协议用 uint32 是 impl 细节。
                { r.key(i) } -> std::convertible_to<std::size_t>;
            };

            template <class V>
            concept View = Rows<V> && requires(const V &v) { v.index(); };

            template <class F>
            concept Frame = requires(const F &f) {
                { f.valid } -> std::convertible_to<bool>;
                { f.metrics.rows } -> std::convertible_to<int>;
                { f.layout.table.w } -> std::convertible_to<float>;
                { f.layout.body.h } -> std::convertible_to<float>;
                { f.limits.max_scroll_y } -> std::convertible_to<float>;
                { f.window.first } -> std::convertible_to<std::size_t>;
                { f.window.count } -> std::convertible_to<std::size_t>;
            };

            // table 的数据/几何本质：schema + view + frame。
            // render/events 是 impl 的输入元素，不放进 core 的形状里。
            template <class SchemaT, class ViewT, class FrameT>
            concept Table = Schema<SchemaT> && View<ViewT> && Frame<FrameT>;
        } // namespace core

        // ── UI 组件契约：框架组件能直接消费的最小 theme / style ──────────
        template <class T>
        concept SurfaceTheme = requires(const T &t) {
            { t.background } -> std::convertible_to<glm::vec4>;
            { t.border } -> std::convertible_to<glm::vec4>;
        };

        template <class T>
        concept CellTheme = requires(const T &t) {
            { t.cell_hover } -> std::convertible_to<glm::vec4>;
            { t.cell_active } -> std::convertible_to<glm::vec4>;
        };

        template <class T>
        concept ScrollBarTheme = requires(const T &t) {
            { t.bar_track } -> std::convertible_to<glm::vec4>;
            { t.bar_track_hover } -> std::convertible_to<glm::vec4>;
            { t.bar_thumb } -> std::convertible_to<glm::vec4>;
            { t.bar_thumb_hover } -> std::convertible_to<glm::vec4>;
            { t.bar_thumb_active } -> std::convertible_to<glm::vec4>;
        };

        template <class T>
        concept GripTheme = requires(const T &t) {
            { t.grip } -> std::convertible_to<glm::vec4>;
            { t.grip_hover } -> std::convertible_to<glm::vec4>;
            { t.grip_active } -> std::convertible_to<glm::vec4>;
            { t.grip_dot } -> std::convertible_to<glm::vec4>;
        };

        template <class T>
        concept ComponentTheme =
            SurfaceTheme<T> && CellTheme<T> && ScrollBarTheme<T> && GripTheme<T>;

        template <class T>
        concept ResizeGripStyle = requires(const T &t, float box_h, int i) {
            { t.radius } -> std::convertible_to<float>;
            { t.dot } -> std::convertible_to<float>;
            { t.step } -> std::convertible_to<float>;
            { t.pad } -> std::convertible_to<float>;
            { t.dot_y(box_h, i) } -> std::convertible_to<float>;
            { t.dot_x(i) } -> std::convertible_to<float>;
        };

        // ── 输出边界：绘制出口 / 语义命中 / 帧相位 ────────────────────────
        // DrawSink 是 table、Impl 与 GPU 的唯一出口：状态切换 + 实例提交。
        // 不绑定 command::record_builder，也不绑定 ui_dao；UI 与 3D 走同一个出口。
        // draw_context 由 table 生成；Impl 只提交绘制项、读取像素尺寸、用 hit_*
        // 取语义命中身份（object/row/column/element 的合成由 table 完成）。
        enum class render_phase : std::uint8_t
        {
            header,
            body
        };

        template <class Sink>
        concept DrawSink =
            requires(Sink &sink, const shader_data::Shape &shape,
                     const shader_data::TexQuad &tex_quad,
                     const shader_data::MeshQuad &mesh_instance, VkRect2D scissor,
                     VkPipeline pipeline, VkPipelineLayout pipeline_layout,
                     VkDescriptorSet descriptor_set, VkViewport viewport,
                     std::uint32_t camera_index, mesh_data mesh,
                     std::optional<std::uint32_t> stencil_ref, bool dynamic_ui,
                     std::array<VkBool32, 2> blend_enable,
                     std::array<VkColorBlendEquationEXT, 2> blend_equation,
                     std::array<VkColorComponentFlags, 2> color_write,
                     VkBool32 alpha_to_coverage, VkBool32 stencil_test,
                     VkStencilOpState stencil_op) {
                sink.set_scissor(scissor);
                sink.set_pipeline(pipeline);
                sink.set_pipeline_layout(pipeline_layout);
                sink.set_descriptor_set(descriptor_set);
                sink.set_viewport(viewport);
                sink.set_camera_index(camera_index);
                sink.set_mesh(mesh);
                sink.set_stencil_ref(stencil_ref);
                sink.set_dynamic_ui(dynamic_ui);
                sink.set_blend_state(blend_enable, blend_equation, color_write);
                sink.set_alpha_to_coverage(alpha_to_coverage);
                sink.set_stencil_test(stencil_test);
                sink.set_stencil_op(stencil_op);
                sink.submit(shape);
                sink.submit(tex_quad);
                sink.submit(mesh_instance);
            };

        // 只用于 concept 检查的 Sink 探针；submit 丢弃实例。
        struct sink_probe
        {
            template <class T>
            void submit(T &&)
            {
            }
            void set_scissor(VkRect2D) {}
            void set_pipeline(VkPipeline) {}
            void set_pipeline_layout(VkPipelineLayout) {}
            void set_descriptor_set(VkDescriptorSet) {}
            void set_viewport(VkViewport) {}
            void set_camera_index(std::uint32_t) {}
            void set_mesh(mesh_data) {}
            void set_stencil_ref(std::optional<std::uint32_t>) {}
            void set_dynamic_ui(bool) {}
            void set_blend_state(std::array<VkBool32, 2>,
                                 std::array<VkColorBlendEquationEXT, 2>,
                                 std::array<VkColorComponentFlags, 2>)
            {
            }
            void set_alpha_to_coverage(VkBool32) {}
            void set_stencil_test(VkBool32) {}
            void set_stencil_op(VkStencilOpState) {}
        };
        static_assert(DrawSink<sink_probe>);

        // Impl / table chrome 共用的绘制 + 命中上下文。
        // sink 由 table 绑定；pixels 是 UI 像素尺寸；object 是 table-owned 对象身份。
        template <class Sink>
        struct draw_context
        {
            ui_dao::view pixels{};

            draw_context() = default;
            draw_context(Sink *sink, ui_dao::view view, std::uint32_t object) noexcept
                : pixels(view), sink_(sink), object_(object)
            {
            }

            template <class T>
            void submit(T &&instance) const
            {
                sink_->submit(std::forward<T>(instance));
            }

            void set_scissor(VkRect2D scissor) const
            {
                sink_->set_scissor(scissor);
            }
            void set_pipeline(VkPipeline pipeline) const
            {
                sink_->set_pipeline(pipeline);
            }
            void set_pipeline_layout(VkPipelineLayout layout) const
            {
                sink_->set_pipeline_layout(layout);
            }
            void set_descriptor_set(VkDescriptorSet set) const
            {
                sink_->set_descriptor_set(set);
            }
            void set_viewport(VkViewport viewport) const
            {
                sink_->set_viewport(viewport);
            }
            void set_camera_index(std::uint32_t index) const
            {
                sink_->set_camera_index(index);
            }
            void set_mesh(mesh_data mesh) const
            {
                sink_->set_mesh(mesh);
            }
            void set_stencil_ref(std::optional<std::uint32_t> ref) const
            {
                sink_->set_stencil_ref(ref);
            }
            void set_dynamic_ui(bool enabled) const
            {
                sink_->set_dynamic_ui(enabled);
            }
            void set_blend_state(std::array<VkBool32, 2> enable,
                                 std::array<VkColorBlendEquationEXT, 2> equation,
                                 std::array<VkColorComponentFlags, 2> mask) const
            {
                sink_->set_blend_state(enable, equation, mask);
            }
            void set_alpha_to_coverage(VkBool32 enabled) const
            {
                sink_->set_alpha_to_coverage(enabled);
            }
            void set_stencil_test(VkBool32 enabled) const
            {
                sink_->set_stencil_test(enabled);
            }
            void set_stencil_op(VkStencilOpState op) const
            {
                sink_->set_stencil_op(op);
            }

            // 语义 hit → hover_data 的唯一合成点：object/row/column/element 的
            // 协议由 table 决定；Impl 只给语义坐标，不接触 object_pool / hover_fn。
            [[nodiscard]] shader_data::hover_data hit_surface() const noexcept
            {
                return table_protocol::make_hover(hover_no_index, hover_no_index,
                                                  hover_no_index, object_);
            }
            [[nodiscard]] shader_data::hover_data hit_header(
                std::uint32_t column,
                std::uint32_t element = hover_no_index) const noexcept
            {
                return table_protocol::make_hover(element, hover_no_index, column,
                                                  object_);
            }
            [[nodiscard]] shader_data::hover_data hit_cell(
                std::uint32_t row_key, std::uint32_t column,
                std::uint32_t element = hover_no_index) const noexcept
            {
                return table_protocol::make_hover(element, row_key, column, object_);
            }
            [[nodiscard]] shader_data::hover_data hit_chrome(
                std::uint32_t element) const noexcept
            {
                return table_protocol::make_hover(element, hover_no_index, column_bar,
                                                  object_);
            }

          private:
            Sink *sink_{};
            std::uint32_t object_{hover_no_index};
        };

    } // namespace table

    // 表体容器：背景 + 边框。无列/行数据，不属于 render_function 的列内容。
    struct table_surface
    {
        rect_ui rect{};

        template <class Sink, table::SurfaceTheme Theme>
        void draw(const table::draw_context<Sink> &draw, const Theme &theme,
                  const table_style &layout) const
        {
            const auto hover = draw.hit_surface();
            draw.submit(ui_dao::sdf_shape(rect, draw.pixels, layout.table_radius,
                                          theme.background, {}, 0.0F, 0.0F, 1.0F, hover));
            draw.submit(ui_dao::shape_border(rect, draw.pixels, layout.table_radius,
                                             theme.border, layout.border_width, hover));
        }
    };

    // cell 逻辑组件：身份 + 几何 + 独立 hover/active + 自绘。
    // 只作为可见 cell 的轻量 view 存在，不按全表 cell 建对象。
    struct table_cell_view
    {
        table_protocol::cell cell{};
        rect_ui rect{};
        bool hovered = false;
        bool active = false;

        template <table::CellTheme Theme>
        [[nodiscard]] glm::vec4 background_fill(const Theme &theme) const noexcept
        {
            if (active)
                return theme.cell_active;
            if (hovered)
                return theme.cell_hover;
            return {0.0F, 0.0F, 0.0F, 0.0F};
        }

        // 同一个 Shape 同时承担背景与 picking：空闲时 alpha=0，仍写 hover_data。
        template <class Sink, table::CellTheme Theme>
        void draw(const table::draw_context<Sink> &draw, const Theme &theme) const
        {
            const hover_data hover = draw.hit_cell(cell.row, cell.column);
            draw.submit(ui_dao::sdf_shape(rect, draw.pixels, 0.0F, background_fill(theme),
                                          {}, 0.0F, 0.0F, 1.0F, hover));
        }
    };

    // 列子集：order 决定显示顺序，count 决定参与布局的列数。
    // N 由输入的 columns 数组自动推出，框架不要求 backend 再声明 column_count。
    template <std::size_t N>
    struct table_columns
    {
        std::array<std::size_t, N> order{};
        std::size_t count = N;

        [[nodiscard]] bool operator==(const table_columns &) const noexcept = default;
    };

    template <std::size_t N>
    [[nodiscard]] constexpr table_columns<N> all_columns() noexcept
    {
        table_columns<N> out{};
        for (std::size_t i = 0; i < N; ++i)
            out.order[i] = i;
        out.count = N;
        return out;
    }

    // 生产输入：filter / sort / limit / columns 的规格。
    // revision 是 table-owned 的 view_cache 失效键：只由 table_tick 递增。
    // Impl 通过 tick_result 请求，不能直接改它。spec 的 columns 变化时，table
    // revision 只影响 row identity，不重置 scroll intent。
    template <std::size_t N>
    struct table_view_spec
    {
        table_columns<N> columns = all_columns<N>();
        std::uint64_t revision = 0;
    };

    // 内容事实：只由 view + columns 决定，不存列规格。
    template <std::size_t N>
    struct table_content_metrics
    {
        int rows = 0;
        float content_w = 0.0F, content_h = 0.0F;
        std::array<float, N> col_w{}; // 未选中列为 0
    };

    // 物理布局：resize 的输出；scissor 为 framebuffer 坐标。
    template <std::size_t N>
    struct table_layout
    {
        rect_ui table{};
        rect_ui body{};
        std::array<float, N> col_x{}; // 相对表体左缘
        VkRect2D header_scissor{};    // framebuffer
        VkRect2D body_scissor{};      // framebuffer
    };

    // 屏幕列几何：layout + scroll_x 的派生结果，不改变 frame。
    template <std::size_t N>
    struct table_column_geometry
    {
        std::array<float, N> x{}; // 屏幕 x
        std::array<float, N> w{}; // 列宽
    };

    // 滚动上限：content 与 viewport 的差；只决定是否溢出。
    struct scroll_limits
    {
        float max_scroll_x = 0.0F, max_scroll_y = 0.0F;
        bool has_v = false, has_h = false;
    };

    // 滚动条逻辑组件：几何 + 独立 hover/active + 视觉反馈。
    // vertical = 右侧 bar（scroll.y）；horizontal = 底部 bar（scroll.x）。
    struct scroll_bar
    {
        bar_axis axis = bar_axis::vertical;
        rect_ui track{};
        rect_ui thumb{};
        bool track_hovered = false;
        bool thumb_hovered = false;
        bool active = false;

        template <table::ScrollBarTheme Theme>
        [[nodiscard]] glm::vec4 track_fill(const Theme &theme) const noexcept
        {
            return track_hovered ? theme.bar_track_hover : theme.bar_track;
        }
        template <table::ScrollBarTheme Theme>
        [[nodiscard]] glm::vec4 thumb_fill(const Theme &theme) const noexcept
        {
            if (active)
                return theme.bar_thumb_active;
            if (thumb_hovered)
                return theme.bar_thumb_hover;
            return theme.bar_thumb;
        }

        // track 点击翻页；方向由 thumb 与点击位置决定。
        template <class Event>
        void page(const Event &e, float page_px, const scroll_limits &limits,
                  table_scroll_intent &scroll) const noexcept
        {
            if (axis == bar_axis::vertical)
            {
                const bool up = e.y < thumb.y;
                scroll.target_y = std::clamp(scroll.target_y + (up ? -page_px : page_px),
                                             0.0, double(limits.max_scroll_y));
            }
            else
            {
                const bool left = e.x < thumb.x;
                scroll.target_x =
                    std::clamp(scroll.target_x + (left ? -page_px : page_px), 0.0,
                               double(limits.max_scroll_x));
            }
        }

        // thumb 拖动只依赖自己的 track/thumb/axis。
        template <class Event>
        void drag(const Event &e, double grab, const scroll_limits &limits,
                  table_scroll_intent &scroll) const noexcept
        {
            const bool vertical = axis == bar_axis::vertical;
            const float span = vertical ? track.h - thumb.h : track.w - thumb.w;
            if (span <= 0.0F)
                return;
            const float pos =
                vertical
                    ? std::clamp(static_cast<float>(e.y - grab), track.y, track.y + span)
                    : std::clamp(static_cast<float>(e.x - grab), track.x, track.x + span);
            const float ratio = (pos - (vertical ? track.y : track.x)) / span;
            if (vertical)
                scroll.y = scroll.target_y =
                    static_cast<double>(ratio) * limits.max_scroll_y;
            else
                scroll.x = scroll.target_x =
                    static_cast<double>(ratio) * limits.max_scroll_x;
        }

        // 组件自绘：track → thumb；颜色由 hover/active 决定。
        template <class Sink, table::ScrollBarTheme Theme>
        void draw(const table::draw_context<Sink> &draw, const Theme &theme) const
        {
            const std::uint32_t track_el =
                axis == bar_axis::vertical ? bar_track : hbar_track;
            const std::uint32_t thumb_el =
                axis == bar_axis::vertical ? bar_thumb : hbar_thumb;
            const float radius =
                axis == bar_axis::vertical ? track.w * 0.5F : track.h * 0.5F;
            draw.submit(ui_dao::sdf_shape(track, draw.pixels, radius, track_fill(theme),
                                          {}, 0.0F, 0.0F, 1.0F,
                                          draw.hit_chrome(track_el)));
            draw.submit(ui_dao::sdf_shape(thumb, draw.pixels, radius, thumb_fill(theme),
                                          {}, 0.0F, 0.0F, 1.0F,
                                          draw.hit_chrome(thumb_el)));
        }
    };

    // resize 手柄逻辑组件：几何 + 独立 hover/active + 视觉反馈。
    struct table_resize_grip
    {
        rect_ui rect{};
        bool hovered = false;
        bool active = false;

        template <table::GripTheme Theme>
        [[nodiscard]] glm::vec4 fill(const Theme &theme) const noexcept
        {
            if (active)
                return theme.grip_active;
            if (hovered)
                return theme.grip_hover;
            return theme.grip;
        }

        // 组件自绘：底板 + 三个点；状态只影响底板。
        template <class Sink, table::GripTheme Theme, table::ResizeGripStyle Style>
        void draw(const table::draw_context<Sink> &draw, const Theme &theme,
                  const Style &style) const
        {
            const auto hover = draw.hit_chrome(resize_grip);
            draw.submit(ui_dao::sdf_shape(rect, draw.pixels, style.radius, fill(theme),
                                          {}, 0.0F, 0.0F, 1.0F, hover));
            for (int i = 0; i < 3; ++i)
                draw.submit(ui_dao::sdf_shape(
                    {rect.x + style.dot_x(i), rect.y + style.dot_y(rect.h, i), style.dot,
                     style.dot},
                    draw.pixels, style.dot * 0.5F, theme.grip_dot, {}, 0.0F, 0.0F, 1.0F,
                    hover));
        }
    };

    // 非拥有窗口：view 上的 [first,count)，不复制、不分配。
    template <class View>
    struct range_window
    {
        const View *base = nullptr;
        std::size_t first = 0;
        std::size_t count = 0;

        [[nodiscard]] std::size_t size() const noexcept
        {
            return count;
        }
        [[nodiscard]] auto key(std::size_t i) const noexcept
        {
            return base->key(first + i);
        }
        template <std::size_t I>
        [[nodiscard]] auto column() const noexcept
        {
            auto &col = std::as_const(base->table()).template column<I>();
            using T = typename std::remove_reference_t<decltype(col)>::value_type;
            const auto *idx = base->index().data();
            if (count != 0)
                idx += first;
            return mcs::vulkan::table::column_accessor<const T>{col.data(), idx, count};
        }
    };

    // 一帧只读快照：tick 生成，render/hit 只消费。
    // 只有 View（输入的数据视图）和列数 N；不需要知道 backend / row_type。
    template <class View, std::size_t N>
    struct table_frame
    {
        bool valid = false;
        table_content_metrics<N> metrics{}; // 内容事实
        table_layout<N> layout{};           // resize 后的物理布局
        scroll_limits limits{};             // 是否溢出 / 最大滚动
        range_window<View> window{};        // [first,count)
        scroll_bar vbar{};                  // 竖向逻辑组件
        scroll_bar hbar{};                  // 横向逻辑组件
        table_resize_grip grip{};           // 手柄逻辑组件
        table_protocol::cell hover_cell{};  // 当前 hover 的 cell
        table_protocol::cell active_cell{}; // 当前按下的 cell
        double scroll_x = 0.0;              // 横向像素偏移
        float frac_y = 0.0F;                // 首行内的纵向像素偏移
        VkRect2D full_scissor{};            // 恢复全屏裁剪
    };

    // 列数从输入的 columns 数组推出：backend 不用再为框架声明 column_count。
    template <class Impl>
    inline constexpr std::size_t table_input_column_count =
        std::tuple_size_v<std::remove_cvref_t<decltype(std::declval<Impl &>().columns)>>;

    namespace table
    {
        // Impl 在 apply_tick 里返回的 view 请求。table 拥有 view_spec.revision /
        // view_cache / frame / pointer_state：Impl 只声明“按我的状态需要什么”，
        // 由 table 决定是否递增 revision、重建 view、清 pointer 与更新 frame。
        //   invalidate_view : filter/sort/limit 变化，行数/行集变了。
        //   columns         : 有值则以它替换当前列子集（与旧值不同则自动失效）。
        template <std::size_t N>
        struct tick_result
        {
            bool invalidate_view = false;
            std::optional<table_columns<N>> columns{};
        };

        // Impl render 的只读上下文：只暴露几何、可见窗口、hover/active 语义。
        // 像素尺寸在 draw_context。不暴露 frame / pointer_state / view_cache / Self。
        // 语义命中统一走 draw.hit_*；row_key 是数据行身份，不是可见行下标。
        template <class View, std::size_t N, class Sink>
        struct render_context
        {
            const table_layout<N> &layout;
            const table_column_geometry<N> &columns;
            const range_window<View> &window;
            float body_y = 0.0F; // body.y - frac_y：第一个可见行的内容 y
            table_protocol::cell hover_cell{};
            table_protocol::cell active_cell{};
            draw_context<Sink> draw{};

            [[nodiscard]] std::size_t visible_count() const noexcept
            {
                return window.size();
            }
            [[nodiscard]] std::uint32_t row_key(std::size_t visible_index) const noexcept
            {
                return static_cast<std::uint32_t>(window.key(visible_index));
            }
            [[nodiscard]] bool cell_hovered(std::uint32_t row,
                                            std::uint32_t column) const noexcept
            {
                return hover_cell.row == row && hover_cell.column == column;
            }
            [[nodiscard]] bool cell_active(std::uint32_t row,
                                           std::uint32_t column) const noexcept
            {
                return active_cell.row == row && active_cell.column == column;
            }
            [[nodiscard]] bool header_hovered(std::uint32_t column) const noexcept
            {
                return cell_hovered(hover_no_index, column);
            }
            [[nodiscard]] bool header_active(std::uint32_t column) const noexcept
            {
                return cell_active(hover_no_index, column);
            }
            [[nodiscard]] bool row_hovered(std::uint32_t row) const noexcept
            {
                return hover_cell.row == row && hover_cell.column != hover_no_index;
            }
            [[nodiscard]] bool row_active(std::uint32_t row) const noexcept
            {
                return active_cell.row == row && active_cell.column != hover_no_index;
            }
            template <std::size_t I>
            [[nodiscard]] auto column() const noexcept
            {
                return window.template column<I>();
            }
        };

        // Impl 事件钩子（目前只有 on_key 需要表状态）的只读窄上下文。
        template <class View, std::size_t N>
        class event_context
        {
          public:
            explicit event_context(const table_frame<View, N> &frame) noexcept
                : frame_(&frame)
            {
            }
            [[nodiscard]] bool valid() const noexcept
            {
                return frame_ != nullptr && frame_->valid;
            }
            [[nodiscard]] std::size_t visible_count() const noexcept
            {
                return frame_ ? frame_->window.size() : 0;
            }
            [[nodiscard]] std::uint32_t visible_key(
                std::size_t visible_index) const noexcept
            {
                return static_cast<std::uint32_t>(frame_->window.key(visible_index));
            }

          private:
            const table_frame<View, N> *frame_{};
        };

        template <class Impl, class Sink>
        using render_context_for = render_context<typename Impl::views_type,
                                                  table_input_column_count<Impl>, Sink>;
        template <class Impl>
        using key_event_context_for =
            event_context<typename Impl::views_type, table_input_column_count<Impl>>;

        // ── impl：table 的输入契约 ────────────────────────────────────────
        // Impl 只提供 table 消费的数据与钩子。Impl 自己额外的字段、缓存、
        // 样式与 demo 状态不属于 table 契约，table 也不读取它们。
        // 钩子不再接收 Self&：table-owned 状态由 table 在 tick/render/input
        // 统一执行；Impl 只拿 Impl&（自己的数据）和只读上下文 draw_context。
        //
        // 概念只检查“形状”；以下语义同样是接口的一部分，必须由每个 Impl 遵守。
        //
        //   Data:
        //     * columns 按 row 字段顺序提供布局宽度；列数 N = tuple_size。
        //     * views_type 的元素是 row_type；table 只通过 view.index()/key()
        //       通过 row accessor 读当前可见行。
        //     * config 必须是 table_config；table 读取 layout/policy。
        //     * Impl 会被按值移动进 table_interface；必须 noexcept 可移动。
        //
        //   Visual:
        //     * style.theme / style.resize_grip_style 是 table 通用 chrome
        //       （surface / bar / grip）直接消费的最小视觉集合。
        //     * cell 主题 token 在 Impl 构造 table_cell_view 时使用。
        //
        //   Render:
        //     * apply_tick(Impl&) -> tick_result<N>：只更新 Impl 自己的状态并返回
        //       请求。不得直接写 view_spec/view_cache/frame/pointer_state；
        //       table 负责递增 revision、重建 view、清 pointer、更新 frame。
        //     * build_view(Impl&) -> views_type：table 仅在 view 失效时调用并缓存。
        //       可以读写 Impl 自己的 demo/排序状态。
        //     * apply_render(Impl&, const render_context&, render_phase)。
        //       table 拥有 scissor、chrome 与 header→body 相位顺序；Impl 只提供
        //       header/body 内容。输出只能走 ctx.draw（DrawSink）；命中身份只能
        //       通过 ctx.draw.hit_*，不得接触 object_pool / hover_fn.entity()。
        //     * table 拥有 view_cache / frame / pointer_state / 绘制出口的生命周期。
        //
        //   Events:
        //     * table 完成 GPU hover 对象过滤、hover/active 派生与 header/body
        //       target 解析后才调用；Impl 不判断鼠标是否在表内、不读 pointer_state。
        //     * on_click/on_right_click/on_double_click/on_triple_click 接收语义
        //       target + payload；on_key 额外接收只读 event_context（可见窗口）。
        //       on_char 只接收 payload。所有事件钩子必须 noexcept。
        namespace impl
        {
            // SoA 数据视图：当前实现的具体形态。
            template <class T>
            concept Views = mcs::vulkan::table::table_views_like<T>;

            // 列数 N 从输入的 columns 数组推出；当前实现要求定长数组。
            template <class T>
            concept ColumnArray =
                requires { typename std::tuple_size<std::remove_cvref_t<T>>::type; };

            // 数据输入：row 身份 + 数据视图 + 列事实 + 配置 + noexcept 可移动。
            template <class Impl>
            concept Data = requires(Impl &impl) {
                typename Impl::row_type;
                typename Impl::views_type;

                requires std::is_nothrow_move_constructible_v<Impl>;
                requires Views<typename Impl::views_type>;
                requires std::same_as<typename Impl::views_type::row_type,
                                      typename Impl::row_type>;

                requires core::Schema<decltype(impl.columns)>;
                requires ColumnArray<decltype(impl.columns)>;
                requires std::same_as<std::remove_cvref_t<decltype(impl.config)>,
                                      table_config>;
            };

            // 视觉输入：table 通用组件能直接消费的最小 theme / grip style。
            template <class Impl>
            concept Visual = requires(const Impl &impl) {
                requires ComponentTheme<decltype(impl.style.theme)>;
                requires ResizeGripStyle<decltype(impl.style.resize_grip_style)>;
            };

            // 渲染输入按真实 backend 需求拆成三个检查点，但仍是同一个 Impl：
            // tick（请求）、build_view（数据）、apply_render（header/body 内容）。
            template <class Impl>
            concept Tick = requires(Impl &impl) {
                {
                    Impl::apply_tick(impl)
                } -> std::same_as<tick_result<table_input_column_count<Impl>>>;
            };
            template <class Impl>
            concept BuildView = requires(Impl &impl) {
                { Impl::build_view(impl) } -> std::same_as<typename Impl::views_type>;
            };
            template <class Impl>
            concept Draw =
                requires(Impl &impl, const render_context_for<Impl, sink_probe> &ctx) {
                    {
                        Impl::apply_render(impl, ctx, render_phase::header)
                    } -> std::same_as<void>;
                    {
                        Impl::apply_render(impl, ctx, render_phase::body)
                    } -> std::same_as<void>;
                };
            template <class Impl>
            concept Render = Tick<Impl> && BuildView<Impl> && Draw<Impl>;

            // 事件输入：事件范围由 input::input_tree_path + char 直投通道类型定义。
            // 框架调用点都是 noexcept，所以钩子也必须是 noexcept。
            template <class Impl>
            concept Events =
                requires(Impl &impl, const key_event_context_for<Impl> &event_ctx,
                         const table_protocol::header_target &header,
                         const table_protocol::body_target &body,
                         const input::Trait_click::payload_t &click,
                         const input::Trait_right_click::payload_t &right_click,
                         const input::Trait_double_click::payload_t &double_click,
                         const input::Trait_triple_click::payload_t &triple_click,
                         const input::key_payload &key,
                         const input::char_payload &character) {
                    {
                        Impl::on_click(impl, header, click)
                    } noexcept -> std::same_as<void>;
                    { Impl::on_click(impl, body, click) } noexcept -> std::same_as<void>;
                    {
                        Impl::on_right_click(impl, header, right_click)
                    } noexcept -> std::same_as<void>;
                    {
                        Impl::on_right_click(impl, body, right_click)
                    } noexcept -> std::same_as<void>;
                    {
                        Impl::on_double_click(impl, header, double_click)
                    } noexcept -> std::same_as<void>;
                    {
                        Impl::on_double_click(impl, body, double_click)
                    } noexcept -> std::same_as<void>;
                    {
                        Impl::on_triple_click(impl, header, triple_click)
                    } noexcept -> std::same_as<void>;
                    {
                        Impl::on_triple_click(impl, body, triple_click)
                    } noexcept -> std::same_as<void>;
                    { Impl::on_key(impl, event_ctx, key) } noexcept -> std::same_as<void>;
                    { Impl::on_char(impl, character) } noexcept -> std::same_as<void>;
                };

            // 完整输入边界：不再需要 Self。Data/Visual/Render/Events 四项由两个
            // 真实 backend 与最小 test_backend 同时需要，因此不拆成多个 Impl 对象。
            // 差异体现在 row schema、columns、style、render 内容与事件语义。
            template <class Impl>
            concept Input = Data<Impl> && Visual<Impl> && Render<Impl> && Events<Impl>;

        } // namespace impl
    } // namespace table

    // table 自己拥有的 view 缓存。views_type 内部保存指向 Impl::data.storage
    // 的指针，所以移动缓存时只能丢弃 view，等下一次 tick 重建；不能把旧
    // 地址的视图指针带过去。
    template <class View>
    struct table_view_cache
    {
        std::optional<View> view;
        std::uint64_t revision = 0;

        table_view_cache() = default;
        table_view_cache(const table_view_cache &) = delete;
        table_view_cache &operator=(const table_view_cache &) = delete;
        table_view_cache(table_view_cache &&other) noexcept
            : view{}, revision(other.revision)
        {
            other.view.reset();
            other.revision = 0;
        }
        table_view_cache &operator=(table_view_cache &&other) noexcept
        {
            if (this != &other)
            {
                view.reset();
                revision = other.revision;
                other.view.reset();
                other.revision = 0;
            }
            return *this;
        }
    };

    // table interface：与 row_type 无关的通用状态。
    // 这里是 table 自己拥有的状态（尺寸/滚动/拖拽/指针/帧/视图规格/view 缓存），
    // 以及唯一的 Impl 输入实例。Impl 的钩子不再拿 Self&，只拿 Impl& 与上面的
    // tick_result / render_context / event_context / draw_context。
    template <class Impl>
    struct table_interface
    {
        static constexpr std::size_t column_count = table_input_column_count<Impl>;

        ui_new::Widget *owner = nullptr;
        table_size_intent size_intent{};
        table_scroll_intent scroll_intent{};
        table_drag_intent drag_intent{};
        table_protocol::pointer_state pointer_state{};
        table_view_spec<column_count> view_spec{};
        table_frame<typename Impl::views_type, column_count> frame{};
        table_view_cache<typename Impl::views_type> view_cache{};
        Impl impl;

        explicit table_interface(Impl value)
            : size_intent{value.config.layout.default_w, value.config.layout.default_h,
                          value.config.policy.min_w,
                          value.config.layout.header_h +
                              static_cast<float>(value.config.policy.min_rows) *
                                  value.config.layout.row_h +
                              value.config.layout.corner},
              impl(std::move(value))
        {
        }
    };

    // 与 backend_row 无关的纯几何：metrics → layout → limits → window → bars/grip。
    namespace table_geometry
    {
        // UI 逻辑矩形 → framebuffer scissor；fb 与 screen 不同尺寸时按比例换算。
        [[nodiscard]] inline VkRect2D to_scissor(const rect_ui &r, float screen_w,
                                                 float screen_h, float fb_w,
                                                 float fb_h) noexcept
        {
            const float sx = fb_w > 0.0F ? fb_w / screen_w : 1.0F;
            const float sy = fb_h > 0.0F ? fb_h / screen_h : 1.0F;
            const int x0 = std::max(0, static_cast<int>(std::floor(r.x * sx)));
            const int y0 = std::max(0, static_cast<int>(std::floor(r.y * sy)));
            const int x1 = std::min(static_cast<int>(fb_w > 0.0F ? fb_w : screen_w),
                                    static_cast<int>(std::ceil((r.x + r.w) * sx)));
            const int y1 = std::min(static_cast<int>(fb_h > 0.0F ? fb_h : screen_h),
                                    static_cast<int>(std::ceil((r.y + r.h) * sy)));
            return {{x0, y0},
                    {static_cast<std::uint32_t>(std::max(0, x1 - x0)),
                     static_cast<std::uint32_t>(std::max(0, y1 - y0))}};
        }

        // 内容事实：view 的行数 + 选中列宽 → rows/content_w/content_h/col_w。
        // 不写 layout、不写 columns、不读 scroll。
        template <class View, std::size_t N, table::core::Schema Specs>
        [[nodiscard]] inline table_content_metrics<N> metrics(
            const View &view, const table_columns<N> &columns, const Specs &column_specs,
            const table_style &layout) noexcept
        {
            // 列宽来自运行时 column_specs。
            table_content_metrics<N> m{};
            m.rows = static_cast<int>(view.size());
            m.col_w.fill(0.0F);
            for (std::size_t i = 0; i < columns.count; ++i)
            {
                const std::size_t c = columns.order[i];
                m.col_w[c] = column_specs[c].width;
                m.content_w += column_specs[c].width;
            }
            m.content_h = static_cast<float>(m.rows) * layout.row_h;
            return m;
        }

        // resize 输出：表框/表体/列位置/两个 scissor。
        // 输入只有 owner + size + metrics + columns；不读 scroll。
        template <std::size_t N>
        [[nodiscard]] inline table_layout<N> layout(
            const ui_new::Widget *owner, const table_size_intent &size,
            const table_content_metrics<N> &metrics, const table_columns<N> &columns,
            const table_style &cfg, float screen_w, float screen_h, float fb_w,
            float fb_h) noexcept
        {
            table_layout<N> vp{};
            if (owner == nullptr)
                return vp;
            const float avail_w = std::max(owner->size.width - 2.0 * cfg.margin, 1.0);
            const float avail_h = std::max(owner->size.height - 2.0 * cfg.margin, 1.0);
            const float w = std::min(std::max(size.preferred_w, size.min_w), avail_w);
            const float h = std::min(std::max(size.preferred_h, size.min_h), avail_h);
            vp.table = {static_cast<float>(owner->offset.x) + cfg.margin,
                        static_cast<float>(owner->offset.y) + cfg.margin, w, h};
            vp.body = {vp.table.x, vp.table.y + cfg.header_h, vp.table.w,
                       std::max(0.0F, vp.table.h - cfg.header_h)};
            vp.col_x.fill(0.0F);
            float pen = 0.0F;
            for (std::size_t i = 0; i < columns.count; ++i)
            {
                const std::size_t c = columns.order[i];
                vp.col_x[c] = pen;
                pen += metrics.col_w[c];
            }
            vp.header_scissor =
                to_scissor({vp.table.x, vp.table.y, vp.table.w, cfg.header_h}, screen_w,
                           screen_h, fb_w, fb_h);
            vp.body_scissor = to_scissor(vp.body, screen_w, screen_h, fb_w, fb_h);
            return vp;
        }

        // layout + scroll_x → 屏幕列几何；只读派生，不写 frame。
        template <std::size_t N>
        [[nodiscard]] inline table_column_geometry<N> column_geometry(
            const table_layout<N> &vp, const table_content_metrics<N> &metrics,
            float scroll_x) noexcept
        {
            table_column_geometry<N> g{};
            for (std::size_t c = 0; c < N; ++c)
            {
                g.x[c] = vp.table.x + vp.col_x[c] - scroll_x;
                g.w[c] = metrics.col_w[c];
            }
            return g;
        }

        // 滚动上限：content - viewport；同时给出是否出现两条滚动条。
        template <std::size_t N>
        [[nodiscard]] inline scroll_limits limits(
            const table_layout<N> &vp, const table_content_metrics<N> &metrics) noexcept
        {
            scroll_limits e{};
            e.max_scroll_x = std::max(0.0F, metrics.content_w - vp.table.w);
            e.max_scroll_y = std::max(0.0F, metrics.content_h - vp.body.h);
            e.has_v = e.max_scroll_y > 0.0F;
            e.has_h = e.max_scroll_x > 0.0F;
            return e;
        }

        // 每帧归一化：先 clamp 当前/目标，再向目标缓动；只改 scroll intent。
        inline void normalize_scroll(table_scroll_intent &s, const scroll_limits &e,
                                     float dt, const table_policy &policy) noexcept
        {
            s.target_x = std::clamp(s.target_x, 0.0, double(e.max_scroll_x));
            s.target_y = std::clamp(s.target_y, 0.0, double(e.max_scroll_y));
            s.x = std::clamp(s.x, 0.0, double(e.max_scroll_x));
            s.y = std::clamp(s.y, 0.0, double(e.max_scroll_y));
            const float k =
                1.0F - std::exp(-std::max(dt, policy.min_dt) * policy.ease_rate);
            s.x += (s.target_x - s.x) * k;
            s.y += (s.target_y - s.y) * k;
            if (std::abs(s.target_x - s.x) < policy.snap_px)
                s.x = s.target_x;
            if (std::abs(s.target_y - s.y) < policy.snap_px)
                s.y = s.target_y;
        }

        // view + layout + scroll → 可见/预渲染窗口 [first, count)。
        // 像素滚动靠 first/frac_y；capacity+1 是 overscan，不是内容。
        template <class View, std::size_t N>
        [[nodiscard]] inline range_window<View> window(
            const View &view, const table_layout<N> &vp,
            const table_content_metrics<N> &metrics, const table_scroll_intent &s,
            const table_style &cfg, const table_policy &policy) noexcept
        {
            range_window<View> w{};
            w.base = &view;
            if (metrics.rows <= 0)
            {
                w.first = 0;
                w.count = 0;
                return w;
            }
            const int capacity = static_cast<int>(std::ceil(vp.body.h / cfg.row_h));
            const int first =
                std::min(static_cast<int>(std::floor(s.y / cfg.row_h)), metrics.rows - 1);
            w.first = static_cast<std::size_t>(std::max(first, 0));
            w.count = std::min<std::size_t>(
                static_cast<std::size_t>(capacity + policy.overscan),
                static_cast<std::size_t>(metrics.rows) - w.first);
            return w;
        }

        // 单个滚动条组件：layout + limits + scroll → track/thumb。
        // 几何与状态分离：这里只算几何，hover/active 由 frame 从 pointer 派生。
        template <std::size_t N>
        [[nodiscard]] inline scroll_bar bar(bar_axis axis, const table_layout<N> &layout,
                                            const scroll_limits &limits,
                                            const table_scroll_intent &scroll,
                                            const table_style &cfg) noexcept
        {
            scroll_bar bar{};
            bar.axis = axis;
            if (axis == bar_axis::vertical)
            {
                bar.track = {layout.table.x + layout.table.w - cfg.bar, layout.body.y,
                             cfg.bar, std::max(0.0F, layout.body.h - cfg.corner)};
                const float content_h = limits.max_scroll_y + layout.body.h;
                const float thumb_h =
                    std::clamp(bar.track.h * layout.body.h / std::max(content_h, 1.0F),
                               std::min(cfg.thumb_min, bar.track.h), bar.track.h);
                const float thumb_y =
                    bar.track.y + (limits.max_scroll_y > 0.0F
                                       ? static_cast<float>(scroll.y) /
                                             limits.max_scroll_y * (bar.track.h - thumb_h)
                                       : 0.0F);
                bar.thumb = {bar.track.x, thumb_y, bar.track.w, thumb_h};
            }
            else
            {
                bar.track = {layout.table.x, layout.body.y + layout.body.h - cfg.bar,
                             std::max(0.0F, layout.table.w - cfg.corner), cfg.bar};
                const float content_w = limits.max_scroll_x + layout.table.w;
                const float thumb_w =
                    std::clamp(bar.track.w * layout.table.w / std::max(content_w, 1.0F),
                               std::min(cfg.thumb_min, bar.track.w), bar.track.w);
                const float thumb_x =
                    bar.track.x + (limits.max_scroll_x > 0.0F
                                       ? static_cast<float>(scroll.x) /
                                             limits.max_scroll_x * (bar.track.w - thumb_w)
                                       : 0.0F);
                bar.thumb = {thumb_x, bar.track.y, thumb_w, bar.track.h};
            }
            return bar;
        }

        // resize 手柄几何：只依赖 layout；右下角固定 config.layout.corner。
        template <std::size_t N>
        [[nodiscard]] inline table_resize_grip grip(const table_layout<N> &layout,
                                                    const table_style &cfg) noexcept
        {
            table_resize_grip grip{};
            grip.rect = {layout.table.x + layout.table.w - cfg.corner,
                         layout.table.y + layout.table.h - cfg.corner, cfg.corner,
                         cfg.corner};
            return grip;
        }

    } // namespace table_geometry

    namespace table_geometry
    {
        // 一帧的组合根：metrics → layout → limits → normalize → window → bars/grip → pointer 派生。
        // 只有这里按依赖顺序调用；render/hit 不再派生。
        template <class View, std::size_t N, table::core::Schema Specs>
        inline void update(const ui_new::Widget *owner, const View &view,
                           const table_columns<N> &columns, const Specs &column_specs,
                           const table_config &config, const table_size_intent &size,
                           table_scroll_intent &scroll,
                           const table_protocol::pointer_state &pointer,
                           table_frame<View, N> &frame, float screen_w, float screen_h,
                           float fb_w, float fb_h, float dt) noexcept
        {
            frame.metrics = metrics(view, columns, column_specs, config.layout);
            frame.layout = layout(owner, size, frame.metrics, columns, config.layout,
                                  screen_w, screen_h, fb_w, fb_h);
            frame.limits = limits(frame.layout, frame.metrics);
            // 顺序就是依赖顺序：layout -> limits -> normalize -> window -> bars/grip
            normalize_scroll(scroll, frame.limits, dt, config.policy);
            frame.window = window(view, frame.layout, frame.metrics, scroll,
                                  config.layout, config.policy);
            frame.vbar = bar(bar_axis::vertical, frame.layout, frame.limits, scroll,
                             config.layout);
            frame.hbar = bar(bar_axis::horizontal, frame.layout, frame.limits, scroll,
                             config.layout);
            frame.grip = grip(frame.layout, config.layout);

            // 组件状态从原始 pointer 派生；不另存一份 interaction。
            const table_protocol::part hover_part =
                table_protocol::part_from_hover(pointer.hover);
            const table_protocol::part active_part =
                pointer.pressed ? table_protocol::part_from_hover(pointer.press)
                                : table_protocol::part::none;
            frame.vbar.track_hovered = hover_part == table_protocol::part::vtrack;
            frame.vbar.thumb_hovered = hover_part == table_protocol::part::vthumb;
            frame.vbar.active = active_part == table_protocol::part::vthumb;
            frame.hbar.track_hovered = hover_part == table_protocol::part::htrack;
            frame.hbar.thumb_hovered = hover_part == table_protocol::part::hthumb;
            frame.hbar.active = active_part == table_protocol::part::hthumb;
            frame.grip.hovered = hover_part == table_protocol::part::grip;
            frame.grip.active = active_part == table_protocol::part::grip;
            frame.hover_cell = table_protocol::cell_from_hover(pointer.hover);
            frame.active_cell = pointer.pressed
                                    ? table_protocol::cell_from_hover(pointer.press)
                                    : table_protocol::cell{};
            frame.scroll_x = scroll.x; // 横向像素偏移快照
            frame.frac_y = static_cast<float>(scroll.y) -
                           static_cast<float>(frame.window.first) * config.layout.row_h;
            frame.full_scissor =
                to_scissor({0, 0, screen_w, screen_h}, screen_w, screen_h, fb_w, fb_h);
            frame.valid = true;
        }
    } // namespace table_geometry

    namespace table_input
    {
        // 纯几何命中：grip；有效命中 z=column_bar，未命中返回 hover_none。
        template <class View, std::size_t N>
        [[nodiscard]] inline shader_data::hover_data hit_grip(
            const table_frame<View, N> &f, double x, double y,
            std::uint32_t object) noexcept
        {
            if (!f.valid)
                return shader_data::hover_none;
            const auto &r = f.grip.rect;
            if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
                return table_protocol::make_hover(resize_grip, hover_no_index, column_bar,
                                                  object);
            return shader_data::hover_none;
        }

        // 纯几何命中：先 track，再判断 thumb；未命中返回 hover_none。
        template <class View, std::size_t N>
        [[nodiscard]] inline shader_data::hover_data hit_bars(
            const table_frame<View, N> &f, double x, double y,
            std::uint32_t object) noexcept
        {
            if (!f.valid)
                return shader_data::hover_none;
            const auto in = [](double px, double py, const rect_ui &r) {
                return px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h;
            };
            if (f.limits.has_v && in(x, y, f.vbar.track))
                return table_protocol::make_hover(in(x, y, f.vbar.thumb) ? bar_thumb
                                                                         : bar_track,
                                                  hover_no_index, column_bar, object);
            if (f.limits.has_h && in(x, y, f.hbar.track))
                return table_protocol::make_hover(in(x, y, f.hbar.thumb) ? hbar_thumb
                                                                         : hbar_track,
                                                  hover_no_index, column_bar, object);
            return shader_data::hover_none;
        }

        template <class Self>
        [[nodiscard]] inline auto &bar_for(Self &self, bar_axis axis) noexcept
        {
            return axis == bar_axis::vertical ? self.table.frame.vbar
                                              : self.table.frame.hbar;
        }

        template <class Self, class Event>
        inline void wheel(Self &self, const Event &e, bool horizontal) noexcept
        {
            auto &f = self.table.frame;
            if (!f.valid)
                return;
            const auto &cfg = self.table.impl.config;
            const double step = static_cast<double>(e.delta) * cfg.policy.wheel_rows;
            if (horizontal || self.input_state.modifier.shift())
                self.table.scroll_intent.target_x = std::clamp(
                    self.table.scroll_intent.target_x - step * cfg.policy.hscroll_step,
                    0.0, double(f.limits.max_scroll_x));
            else
                self.table.scroll_intent.target_y = std::clamp(
                    self.table.scroll_intent.target_y - step * cfg.layout.row_h, 0.0,
                    double(f.limits.max_scroll_y));
        }

        template <class Self, class Event>
        inline void page(Self &self, bar_axis axis, const Event &e) noexcept
        {
            auto &f = self.table.frame;
            if (!f.valid)
                return;
            auto &bar = bar_for(self, axis);
            const float page_px =
                axis == bar_axis::vertical ? f.layout.body.h : f.layout.table.w;
            bar.page(e, page_px, f.limits, self.table.scroll_intent);
        }

        // 每个 on_xxx 只转发到 target；target 由 hover_data 解释。
        template <class Self, class Event, class Target>
        inline void on_wheel(Self &self, const Target &target, const Event &e) noexcept
        {
            if constexpr (std::is_same_v<Target, table_protocol::none_target> ||
                          std::is_same_v<Target, table_protocol::grip_target>)
                return;
            else if constexpr (std::is_same_v<Target, table_protocol::bar_target>)
                wheel(self, e, target.axis == bar_axis::horizontal);
            else
                wheel(self, e, self.input_state.modifier.shift());
        }

        template <class Self, class Event, class Target>
        inline void on_click(Self &self, const Target &target, const Event &e) noexcept
        {
            if constexpr (std::is_same_v<Target, table_protocol::bar_target>)
            {
                if (!target.thumb)
                    page(self, target.axis, e);
            }
            else if constexpr (std::is_same_v<Target, table_protocol::header_target> ||
                               std::is_same_v<Target, table_protocol::body_target>)
            {
                using Impl = std::remove_cvref_t<decltype(self.table.impl)>;
                Impl::on_click(self.table.impl, target, e);
            }
            else
                (void)self, (void)e;
        }

        template <class Self, class Event, class Target>
        inline void on_right_click(Self &self, const Target &target,
                                   const Event &e) noexcept
        {
            if constexpr (std::is_same_v<Target, table_protocol::header_target> ||
                          std::is_same_v<Target, table_protocol::body_target>)
            {
                using Impl = std::remove_cvref_t<decltype(self.table.impl)>;
                Impl::on_right_click(self.table.impl, target, e);
            }
            else
                (void)self, (void)e;
        }

        template <class Self, class Event, class Target>
        inline void on_triple_click(Self &self, const Target &target,
                                    const Event &e) noexcept
        {
            if constexpr (std::is_same_v<Target, table_protocol::bar_target>)
            {
                if (!target.thumb)
                    page(self, target.axis, e);
            }
            else if constexpr (std::is_same_v<Target, table_protocol::header_target> ||
                               std::is_same_v<Target, table_protocol::body_target>)
            {
                using Impl = std::remove_cvref_t<decltype(self.table.impl)>;
                Impl::on_triple_click(self.table.impl, target, e);
            }
            else
                (void)self, (void)e;
        }

        template <class Self, class Event, class Target>
        inline void on_double_click(Self &self, const Target &target,
                                    const Event &e) noexcept
        {
            if constexpr (std::is_same_v<Target, table_protocol::bar_target>)
            {
                if (!target.thumb)
                    page(self, target.axis, e);
            }
            else if constexpr (std::is_same_v<Target, table_protocol::header_target> ||
                               std::is_same_v<Target, table_protocol::body_target>)
            {
                using Impl = std::remove_cvref_t<decltype(self.table.impl)>;
                Impl::on_double_click(self.table.impl, target, e);
            }
            else
                (void)self, (void)e;
        }

        template <class Self, class Event, class Target>
        inline void on_drag_begin(Self &self, const Target &target,
                                  const Event &e) noexcept
        {
            auto &d = self.table.drag_intent;
            d = {};
            if constexpr (std::is_same_v<Target, table_protocol::bar_target>)
            {
                if (!target.thumb || !self.table.frame.valid)
                    return;
                const double start_px = e.x - e.total_dx;
                const double start_py = e.y - e.total_dy;
                d.value = table_drag_intent::mode::thumb;
                d.thumb.axis = target.axis;
                d.thumb.grab = target.axis == bar_axis::vertical
                                   ? start_py - self.table.frame.vbar.thumb.y
                                   : start_px - self.table.frame.hbar.thumb.x;
            }
            else if constexpr (std::is_same_v<Target, table_protocol::grip_target>)
            {
                if (!self.table.frame.valid)
                    return;
                d.value = table_drag_intent::mode::resize;
                d.resize.start_w = self.table.size_intent.preferred_w;
                d.resize.start_h = self.table.size_intent.preferred_h;
                d.resize.start_px = e.x - e.total_dx;
                d.resize.start_py = e.y - e.total_dy;
            }
            else
                (void)target, (void)e;
        }

        template <class Self, class Event, class Target>
        inline void on_drag_move(Self &self, const Target &target,
                                 const Event &e) noexcept
        {
            if constexpr (std::is_same_v<Target, table_protocol::bar_target>)
            {
                if (self.table.drag_intent.value == table_drag_intent::mode::thumb &&
                    self.table.drag_intent.thumb.axis == target.axis &&
                    self.table.frame.valid)
                {
                    auto &bar = bar_for(self, target.axis);
                    bar.drag(e, self.table.drag_intent.thumb.grab,
                             self.table.frame.limits, self.table.scroll_intent);
                }
            }
            else if constexpr (std::is_same_v<Target, table_protocol::grip_target>)
            {
                if (self.table.drag_intent.value == table_drag_intent::mode::resize)
                    self.table.drag_intent.move_resize(self.table.owner,
                                                       self.table.size_intent,
                                                       self.table.impl.config.layout, e);
            }
            else
                (void)self, (void)e;
        }

        template <class Self, class Event, class Target>
        inline void on_drag_end(Self &self, const Target &target, const Event &e) noexcept
        {
            if constexpr (std::is_same_v<Target, table_protocol::bar_target>)
            {
                if (self.table.drag_intent.value == table_drag_intent::mode::thumb)
                    self.table.drag_intent = {};
            }
            else if constexpr (std::is_same_v<Target, table_protocol::grip_target>)
            {
                if (self.table.drag_intent.value == table_drag_intent::mode::resize)
                    self.table.drag_intent = {};
            }
            else
                (void)target, (void)e;
        }

        // 命中顺序是表格 chrome 规则：grip 优先，其次 bars；否则回退 GPU hover。
        template <class View, std::size_t N>
        [[nodiscard]] inline shader_data::hover_data table_hit_chrome(
            const table_frame<View, N> &f, double x, double y,
            std::uint32_t object) noexcept
        {
            auto hit = hit_grip(f, x, y, object);
            if (hit.z != column_bar)
                hit = hit_bars(f, x, y, object);
            return hit;
        }

        // 按下才固化 press target：click/drag/active 都以它为起点。
        template <class Self>
        inline void pointer_down(Self &self, double x, double y) noexcept
        {
            const std::uint32_t object =
                self.hover_fn ? self.hover_fn.entity() : hover_no_index;
            const auto hit = table_hit_chrome(self.table.frame, x, y, object);
            self.table.pointer_state.press =
                hit.z == column_bar ? hit : self.table.pointer_state.hover;
            self.table.pointer_state.pressed = true;
        }

        template <class Self>
        inline void pointer_up(Self &self) noexcept
        {
            self.table.pointer_state.pressed = false;
        }

        // 原始 button event 只维护 press 相位；click/drag/right_click 在之后再转发。
        template <class Self, class Event>
        inline void pointer_button(Self &self, const Event &e) noexcept
        {
            const bool left = e.button == MouseButtons::eMOUSE_BUTTON_LEFT;
            const bool right = e.button == MouseButtons::eMOUSE_BUTTON_RIGHT;
            if (!left && !right)
                return;
            if (e.press())
                pointer_down(self, self.input_state.pointer_x,
                             self.input_state.pointer_y);
            else
                pointer_up(self);
        }

    } // namespace table_input

    // ═══════════════════════════════════════════════════════════════════════
    // backend：table_impl<Row>（生成数据/schema） + backend_impl（具体实现）
    // 下面开始是输入侧：row_type 反射只出现在这里，框架不再引用具体 row 类型。
    // ═══════════════════════════════════════════════════════════════════════

    // row_type 反射 → 列名；列宽/对齐在 backend_impl 的 columns 成员里。
    template <class Row>
    consteval auto make_column_names()
    {
        constexpr auto members = mcs::vulkan::meta::static_nsdms_of(^^Row);
        constexpr std::size_t count = members.size();
        std::array<std::string_view, count> names{};
        template for (constexpr auto i : std::views::indices(count)) names[i] =
            std::meta::identifier_of(members[i]);
        return names;
    }

    template <class Row>
    inline constexpr std::size_t table_column_count =
        mcs::vulkan::meta::static_nsdms_of(^^Row).size();

    // row_type 的成员名 → 列下标；列 id 不再手写。
    template <class Row, static_string Name>
    consteval std::size_t table_column_index()
    {
        constexpr auto members = mcs::vulkan::meta::static_nsdms_of(^^Row);
        template for (constexpr auto i : std::views::indices(members.size()))
        {
            constexpr auto m = members[i];
            if (std::meta::identifier_of(m) == Name)
                return i;
        }
        return members.size();
    }

    // ---- tableImpl<Row>：row_type 的数据与自动 schema ----
    template <class Row>
    struct table_impl
    {
        using row_type = Row;
        using views_type = mcs::vulkan::table::table_views<row_type>;

        table_impl() = default;
        table_impl(const table_impl &) = delete;
        table_impl &operator=(const table_impl &) = delete;
        table_impl(table_impl &&) noexcept = default;
        table_impl &operator=(table_impl &&) noexcept = default;

        explicit table_impl(mcs::vulkan::table::soa_table<row_type> storage_) noexcept
            : storage(std::move(storage_))
        {
        }

        mcs::vulkan::table::soa_table<row_type> storage;

        static constexpr std::size_t column_count = table_column_count<row_type>;
    };

    // backend_row 的集成点：列元数据 + 渲染函数 + 渲染算法 + 事件。
    // style/config/columns 都是 backend_impl 的运行时成员。
    // 这是输入类型：表数据 / 列 / 配置 / 样式 / render / tick / events；
    // 框架只通过 table::impl::Data / Visual / Render / Events / Input 看它。
    struct backend_impl
    {
        enum class Status : std::int32_t
        {
            ready = 0,
            busy = 1,
            error = 2
        };
        enum class Kind : std::int32_t
        {
            gltf = 0,
            png = 1,
            bin = 2,
            json = 3
        };

        struct row
        {
            std::int64_t id;
            std::string name;
            Status status;
            std::int64_t size_bytes;
            std::string modified_at;
            Kind kind;
            std::string path;
        };

        struct demo_config
        {
            int phase_count = 6;
            std::chrono::milliseconds interval{2000};
        };

        struct demo_state
        {
            int phase = 0;
            std::chrono::steady_clock::time_point last_switch{};
        };

        struct theme
        {
            glm::vec4 background{0.09F, 0.10F, 0.13F, 1.0F};
            glm::vec4 border{1.0F, 1.0F, 1.0F, 0.10F};
            glm::vec4 header_bg{0.14F, 0.16F, 0.20F, 1.0F};
            glm::vec4 header_hover{0.18F, 0.21F, 0.26F, 1.0F};
            glm::vec4 header_text{0.78F, 0.82F, 0.90F, 1.0F};
            glm::vec4 cell_text{0.90F, 0.92F, 0.96F, 1.0F};
            glm::vec4 path_text{0.62F, 0.68F, 0.78F, 1.0F};
            glm::vec4 cell_hover{1.0F, 1.0F, 1.0F, 0.06F};
            glm::vec4 cell_active{0.43F, 0.68F, 0.98F, 0.18F};

            glm::vec4 bar_track{1.0F, 1.0F, 1.0F, 0.06F};
            glm::vec4 bar_track_hover{1.0F, 1.0F, 1.0F, 0.10F};
            glm::vec4 bar_thumb{0.43F, 0.68F, 0.98F, 0.90F};
            glm::vec4 bar_thumb_hover{0.55F, 0.78F, 1.0F, 1.0F};
            glm::vec4 bar_thumb_active{0.70F, 0.86F, 1.0F, 1.0F};
            glm::vec4 grip{1.0F, 1.0F, 1.0F, 0.05F};
            glm::vec4 grip_hover{1.0F, 1.0F, 1.0F, 0.12F};
            glm::vec4 grip_active{0.43F, 0.68F, 0.98F, 0.22F};
            glm::vec4 grip_dot{0.65F, 0.72F, 0.85F, 0.75F};

            glm::vec4 status_ready{0.30F, 0.72F, 0.48F, 1.0F};
            glm::vec4 status_busy{0.88F, 0.66F, 0.26F, 1.0F};
            glm::vec4 status_error{0.88F, 0.35F, 0.32F, 1.0F};
            glm::vec4 status_unknown{0.60F, 0.60F, 0.60F, 1.0F};

            glm::vec4 kind_gltf{0.42F, 0.72F, 0.98F, 1.0F};
            glm::vec4 kind_png{0.95F, 0.72F, 0.38F, 1.0F};
            glm::vec4 kind_bin{0.70F, 0.55F, 0.95F, 1.0F};
            glm::vec4 kind_json{0.45F, 0.85F, 0.62F, 1.0F};
            glm::vec4 kind_unknown{0.70F, 0.70F, 0.70F, 1.0F};
        };

        // 整表共用的文本度量：baseline 与缺字 advance 都属于字体，不属于某列。
        struct text_style
        {
            float baseline_offset = 5.0F;
            float fallback_advance = 0.5F;
        };

        // 只属于 header 单元格的几何。
        struct header_style
        {
            float pad_x = 10.0F;
            float text_px = 14.0F;
            static constexpr std::uint32_t element_background = 0;
            static constexpr std::uint32_t element_text = 1;
        };

        // 只属于普通文本单元格的几何。
        struct text_cell_style
        {
            float pad_x = 10.0F;
            float text_px = 14.0F;
            static constexpr std::uint32_t element_text = 0;
        };

        // 只属于 status 单元格的几何：[2,0] 是 pill，[2,1] 是 label。
        struct status_cell_style
        {
            float pad_x = 10.0F;
            float pill_h = 20.0F;
            float pill_extra_w = 18.0F;
            float text_px = 13.0F;
            float label_inset = 9.0F;
            float pill_alpha = 0.25F;
            static constexpr std::uint32_t element_pill = 0;
            static constexpr std::uint32_t element_label = 1;

            [[nodiscard]] float pill_y(float row_h) const noexcept
            {
                return (row_h - pill_h) * 0.5F;
            }
            [[nodiscard]] float pill_radius() const noexcept
            {
                return pill_h * 0.5F;
            }
            [[nodiscard]] float label_x() const noexcept
            {
                return pad_x + label_inset;
            }
        };

        // 只属于 kind 单元格的几何：[5,0] 是点，[5,1] 是标签。
        // 10 是单元格内容左 padding；8 是点径；4 是点半径；11 是点在行内居中。
        struct kind_cell_style
        {
            float pad_x = 10.0F;
            float dot = 8.0F;
            float label_gap = 10.0F;
            float text_px = 14.0F;
            static constexpr std::uint32_t element_dot = 0;
            static constexpr std::uint32_t element_label = 1;

            [[nodiscard]] float dot_y(float row_h) const noexcept
            {
                return (row_h - dot) * 0.5F;
            }
            [[nodiscard]] float dot_radius() const noexcept
            {
                return dot * 0.5F;
            }
            [[nodiscard]] float label_x() const noexcept
            {
                return pad_x + dot + label_gap;
            }
        };

        // 只属于 resize 手柄的局部几何。
        struct resize_grip_style
        {
            float radius = 4.0F;
            float dot = 2.0F;
            float step = 4.0F;
            float pad = 4.0F;

            [[nodiscard]] float dot_y(float box_h, int i) const noexcept
            {
                return box_h - pad - dot - static_cast<float>(i) * step;
            }
            [[nodiscard]] float dot_x(int i) const noexcept
            {
                return pad + static_cast<float>(i) * step;
            }
        };

        // 运行时样式：CSS-like；修改这个对象即可改变 table 外观。
        struct style
        {
            theme theme{};
            text_style text_style{};
            header_style header_style{};
            text_cell_style text_cell_style{};
            status_cell_style status_cell_style{};
            kind_cell_style kind_cell_style{};
            resize_grip_style resize_grip_style{};
        };

        struct traits
        {
            std::array<float, 7> widths{64.0F,  200.0F, 100.0F, 100.0F,
                                        190.0F, 90.0F,  300.0F};
            std::array<bool, 7> rights{true, false, false, true, false, false, false};

            [[nodiscard]] float width(std::size_t i) const noexcept
            {
                return widths[i];
            }
            [[nodiscard]] bool right(std::size_t i) const noexcept
            {
                return rights[i];
            }
        };

        using impl_type = backend_impl;
        using row_type = row;
        using base = table_impl<row>;
        using views_type = base::views_type;
        static constexpr std::size_t column_count = base::column_count;
        using style_type = style;
        using traits_type = traits;

        enum class status_part : std::uint32_t
        {
            pill = 0,
            label = 1
        };
        enum class kind_part : std::uint32_t
        {
            dot = 0,
            label = 1
        };

        traits_type traits{};
        table_config config{};
        demo_config demo_cfg{};
        demo_state demo{};
        std::array<table_column_spec, column_count> columns{};
        style_type style{};
        base data;

        static constexpr std::size_t id_column = table_column_index<row, "id">();
        static constexpr std::size_t name_column = table_column_index<row, "name">();
        static constexpr std::size_t status_column = table_column_index<row, "status">();
        static constexpr std::size_t size_column =
            table_column_index<row, "size_bytes">();
        static constexpr std::size_t modified_column =
            table_column_index<row, "modified_at">();
        static constexpr std::size_t kind_column = table_column_index<row, "kind">();
        static constexpr std::size_t path_column = table_column_index<row, "path">();

        [[nodiscard]] static constexpr float table_measure_text(
            std::string_view s, float px, const text_style &text_style) noexcept
        {
            const auto &glyphs = uiAsciiGlyphs();
            float out = 0.0F;
            for (char ch : s)
            {
                const auto it =
                    glyphs.find(static_cast<char32_t>(static_cast<unsigned char>(ch)));
                out += it == glyphs.end() ? px * text_style.fallback_advance
                                          : it->second.advance * px;
            }
            return out;
        }

        template <class Draw>
        static constexpr void table_draw_text(const Draw &draw, float cx, float cy,
                                              float cw, float ch, float x0,
                                              std::string_view s, float px,
                                              glm::vec4 color, hover_data hover,
                                              const text_style &text_style)
        {
            const auto &glyphs = uiAsciiGlyphs();
            const float baseline = cy + ch * 0.5F + text_style.baseline_offset;
            float pen = x0;
            for (char ch2 : s)
            {
                if (pen > cx + cw)
                    break;
                const auto it =
                    glyphs.find(static_cast<char32_t>(static_cast<unsigned char>(ch2)));
                if (it == glyphs.end())
                {
                    pen += px * text_style.fallback_advance;
                    continue;
                }
                const text_glyph &g = it->second;
                const float ydir = g.yDown ? 1.0F : -1.0F;
                const float left = pen + g.plane.x * px;
                const float right = pen + g.plane.z * px;
                const float top = baseline + ydir * g.plane.y * px;
                const float bottom = baseline + ydir * g.plane.w * px;
                UvTransform uv{};
                uv.scale = {g.uv.z - g.uv.x, g.uv.w - g.uv.y};
                uv.offset = {g.uv.x, g.uv.y};
                draw.submit(ui_dao::glyph_quad({left, top, right - left, bottom - top},
                                               draw.pixels, g.tex, g.samp, g.shaderFont,
                                               g.pxRange, color, uv, hover));
                pen += g.advance * px;
            }
        }

        static_assert(table::ComponentTheme<theme>);
        static_assert(table::ResizeGripStyle<resize_grip_style>);
        static_assert(table::core::Schema<decltype(columns)>);

        [[nodiscard]] static glm::vec4 status_color(Status s,
                                                    const theme &colors) noexcept
        {
            switch (s)
            {
            case Status::ready:
                return colors.status_ready;
            case Status::busy:
                return colors.status_busy;
            case Status::error:
                return colors.status_error;
            }
            return colors.status_unknown;
        }

        [[nodiscard]] static glm::vec4 kind_color(Kind k, const theme &colors) noexcept
        {
            switch (k)
            {
            case Kind::gltf:
                return colors.kind_gltf;
            case Kind::png:
                return colors.kind_png;
            case Kind::bin:
                return colors.kind_bin;
            case Kind::json:
                return colors.kind_json;
            }
            return colors.kind_unknown;
        }

        [[nodiscard]] static std::string_view status_name(Status s) noexcept
        {
            return enum_name(s);
        }
        [[nodiscard]] static std::string_view kind_name(Kind k) noexcept
        {
            return enum_name(k);
        }

        [[nodiscard]] static std::string format_id(std::int64_t v)
        {
            return std::format("{}", v);
        }
        [[nodiscard]] static std::string format_size(std::int64_t v)
        {
            return std::format("{:.1f} KB", static_cast<double>(v) / 1024.0);
        }
        [[nodiscard]] static std::string plain(const std::string &v)
        {
            return v;
        }

        template <class Draw>
        [[nodiscard]] static bool visible(const Draw &d, std::uint32_t col) noexcept
        {
            return d.w[col] > 0.0F;
        }

        template <class Draw, class Values>
        static void draw_status_pill(const Draw &d, const Values &status)
        {
            if (!visible(d, status_column))
                return;
            const auto &style = d.style.status_cell_style;
            const auto &text_style = d.style.text_style;
            for (std::size_t r = 0; r < d.rows; ++r)
            {
                const std::string s{status_name(status[r])};
                const float pw =
                    table_measure_text(s, style.text_px, text_style) + style.pill_extra_w;
                const float y = d.y0 + static_cast<float>(r) * d.layout.row_h;
                const auto c = status_color(status[r], d.style.theme);
                d.draw.submit(ui_dao::sdf_shape(
                    {d.x[status_column] + style.pad_x, y + style.pill_y(d.layout.row_h),
                     pw, style.pill_h},
                    d.draw.pixels, style.pill_radius(), {c.r, c.g, c.b, style.pill_alpha},
                    {}, 0.0F, 0.0F, 1.0F,
                    d.draw.hit_cell(d.row_of(r), status_column, style.element_pill)));
            }
        }

        template <class Draw, class Values>
        static void draw_status_label(const Draw &d, const Values &status)
        {
            if (!visible(d, status_column))
                return;
            const auto &style = d.style.status_cell_style;
            const auto &text_style = d.style.text_style;
            for (std::size_t r = 0; r < d.rows; ++r)
            {
                const auto c = status_color(status[r], d.style.theme);
                table_draw_text(
                    d.draw, d.x[status_column],
                    d.y0 + static_cast<float>(r) * d.layout.row_h, d.w[status_column],
                    d.layout.row_h, d.x[status_column] + style.label_x(),
                    std::string{status_name(status[r])}, style.text_px, c,
                    d.draw.hit_cell(d.row_of(r), status_column, style.element_label),
                    text_style);
            }
        }

        template <class Draw, class Values>
        static void draw_kind_dot(const Draw &d, const Values &kind)
        {
            if (!visible(d, kind_column))
                return;
            const auto &style = d.style.kind_cell_style;
            for (std::size_t r = 0; r < d.rows; ++r)
                d.draw.submit(ui_dao::sdf_shape(
                    {d.x[kind_column] + style.pad_x,
                     d.y0 + static_cast<float>(r) * d.layout.row_h +
                         style.dot_y(d.layout.row_h),
                     style.dot, style.dot},
                    d.draw.pixels, style.dot_radius(), kind_color(kind[r], d.style.theme),
                    {}, 0.0F, 0.0F, 1.0F,
                    d.draw.hit_cell(d.row_of(r), kind_column, style.element_dot)));
        }

        template <class Draw, class Values>
        static void draw_kind_label(const Draw &d, const Values &kind)
        {
            if (!visible(d, kind_column))
                return;
            const auto &style = d.style.kind_cell_style;
            const auto &text_style = d.style.text_style;
            for (std::size_t r = 0; r < d.rows; ++r)
                table_draw_text(
                    d.draw, d.x[kind_column],
                    d.y0 + static_cast<float>(r) * d.layout.row_h, d.w[kind_column],
                    d.layout.row_h, d.x[kind_column] + style.label_x(),
                    std::string{kind_name(kind[r])}, style.text_px,
                    kind_color(kind[r], d.style.theme),
                    d.draw.hit_cell(d.row_of(r), kind_column, style.element_label),
                    text_style);
        }

        template <class Draw, class Values>
        static void render_status(const Draw &d, const Values &status, status_part part)
        {
            if (part == status_part::pill)
                draw_status_pill(d, status);
            else
                draw_status_label(d, status);
        }

        template <class Draw, class Values>
        static void render_kind(const Draw &d, const Values &kind, kind_part part)
        {
            if (part == kind_part::dot)
                draw_kind_dot(d, kind);
            else
                draw_kind_label(d, kind);
        }

        template <class Sink>
        static void apply_render(
            impl_type &self,
            const table::render_context<views_type, column_count, Sink> &ctx,
            table::render_phase phase)
        {
            using namespace mcs::vulkan::table;
            using namespace mcs::vulkan::table::ops_views;

            // render 只读 table 给出的几何、可见窗口/命中语义；scissor、chrome 与
            // 相位顺序都由 table 负责，Impl 这里只生产 header / body 内容。
            const auto &vp = ctx.layout;
            const auto &win = ctx.window;
            const auto &columns = ctx.columns;

            // 一次 render 的公共输入；列数据仍由各渲染函数单独接收。
            struct table_draw
            {
                const table::draw_context<Sink> &draw;
                const table::render_context<views_type, column_count, Sink> &ctx;
                const std::array<float, impl_type::column_count> &x;
                const std::array<float, impl_type::column_count> &w;
                float y0;
                std::size_t rows;
                const style_type &style;
                const table_style &layout;
                const std::array<table_column_spec, impl_type::column_count> &specs;

                std::uint32_t row_of(std::size_t r) const noexcept
                {
                    return ctx.row_key(r);
                }
                [[nodiscard]] bool cell_hovered(std::uint32_t row,
                                                std::uint32_t column) const noexcept
                {
                    return ctx.cell_hovered(row, column);
                }
                [[nodiscard]] bool cell_active(std::uint32_t row,
                                               std::uint32_t column) const noexcept
                {
                    return ctx.cell_active(row, column);
                }
            };
            const table_draw header_draw{ctx.draw,    ctx, columns.x,  columns.w,
                                         vp.table.y,  0,   self.style, self.config.layout,
                                         self.columns};

            // 列 accessor 只覆盖 window；不可见列 col_w=0，由 column_visible 跳过。
            auto id = win.template column<0>();
            auto name = win.template column<1>();
            auto status = win.template column<2>();
            auto size = win.template column<3>();
            auto modified = win.template column<4>();
            auto kind = win.template column<5>();
            auto path = win.template column<6>();

            // 列是否参与当前 layout；w=0 只表示不可见，不是数据被选中。
            static constexpr auto column_visible = [](const auto &w,
                                                      std::uint32_t column) {
                return w[column] > 0.0F;
            };

            // 表头背景：只画 opaque 底和背景 hover；身份 element=0。
            static constexpr auto header_background = [](const table_draw &d,
                                                         std::uint32_t col) {
                if (!column_visible(d.w, col))
                    return;
                const hover_data hover =
                    d.draw.hit_header(col, d.style.header_style.element_background);
                const bool hot = d.cell_hovered(hover_no_index, col) ||
                                 d.cell_active(hover_no_index, col);
                d.draw.submit(ui_dao::sdf_shape(
                    {d.x[col], d.y0, d.w[col], d.layout.header_h}, d.draw.pixels, 0.0F,
                    hot ? d.style.theme.header_hover : d.style.theme.header_bg, {}, 0.0F,
                    0.0F, 1.0F, hover));
            };

            // 表头文字：只画标题；身份 element=1，不碰背景。
            static constexpr auto header_text = [](const table_draw &d,
                                                   std::uint32_t col) {
                if (!column_visible(d.w, col))
                    return;
                const hover_data hover =
                    d.draw.hit_header(col, d.style.header_style.element_text);
                table_draw_text(d.draw, d.x[col], d.y0, d.w[col], d.layout.header_h,
                                d.x[col] + d.style.header_style.pad_x, d.specs[col].name,
                                d.style.header_style.text_px, d.style.theme.header_text,
                                hover, d.style.text_style);
            };
            static constexpr auto text_column = [](const table_draw &d, std::uint32_t col,
                                                   const auto &values, glm::vec4 color,
                                                   bool right, auto format,
                                                   std::uint32_t element) {
                if (!column_visible(d.w, col))
                    return;
                // 所有普通 text 列共用这个 visible guard。
                for (std::size_t r = 0; r < d.rows; ++r)
                {
                    const std::string s = format(values[r]);
                    const float tw = table_measure_text(
                        s, d.style.text_cell_style.text_px, d.style.text_style);
                    const float tx =
                        right ? d.x[col] + d.w[col] - d.style.text_cell_style.pad_x - tw
                              : d.x[col] + d.style.text_cell_style.pad_x;
                    // element 由调用点给；row/column 是物理身份。
                    const hover_data hover = d.draw.hit_cell(d.row_of(r), col, element);
                    table_draw_text(
                        d.draw, d.x[col], d.y0 + static_cast<float>(r) * d.layout.row_h,
                        d.w[col], d.layout.row_h, tx, s, d.style.text_cell_style.text_px,
                        color, hover, d.style.text_style);
                }
            };

            // 逻辑列只保留入口；实际绘制在 table_impl。
            static constexpr auto status_render =
                [](auto &&, const table_draw &d, const auto &status, status_part part) {
                    impl_type::render_status(d, status, part);
                };
            static constexpr auto kind_render = [](auto &&, const table_draw &d,
                                                   const auto &kind, kind_part part) {
                impl_type::render_kind(d, kind, part);
            };

            // render_function 只在 render 内部定义和使用。
            static constexpr auto render_function =
                make_aggregate<"render_function", "cell_surface", "status", "kind",
                               "id_text", "name_text", "size_text", "modified_text",
                               "path_text", "header_background", "header_text">(
                    // cell_surface：填满整格的背景/picking；每个可见 cell 一个 Shape。
                    [](auto &&, const table_draw &d) {
                        for (std::uint32_t c = 0; c < impl_type::column_count; ++c)
                        {
                            if (!column_visible(d.w, c))
                                continue;
                            for (std::size_t r = 0; r < d.rows; ++r)
                            {
                                const std::uint32_t row = d.row_of(r);
                                const table_cell_view cell{
                                    {row, c},
                                    {d.x[c],
                                     d.y0 + static_cast<float>(r) * d.layout.row_h,
                                     d.w[c], d.layout.row_h},
                                    d.cell_hovered(row, c),
                                    d.cell_active(row, c)};
                                cell.draw(d.draw, d.style.theme);
                            }
                        }
                    },
                    // 一个逻辑列一个入口；part 选择 pass。
                    status_render, kind_render,
                    // [0,0]
                    [](auto &&, const table_draw &d, const auto &id) {
                        text_column(d, impl_type::id_column, id, d.style.theme.cell_text,
                                    d.specs[impl_type::id_column].right,
                                    impl_type::format_id,
                                    d.style.text_cell_style.element_text);
                    },
                    // [1,0]
                    [](auto &&, const table_draw &d, const auto &name) {
                        text_column(
                            d, impl_type::name_column, name, d.style.theme.cell_text,
                            d.specs[impl_type::name_column].right, impl_type::plain,
                            d.style.text_cell_style.element_text);
                    },
                    // [3,0]
                    [](auto &&, const table_draw &d, const auto &size) {
                        text_column(
                            d, impl_type::size_column, size, d.style.theme.cell_text,
                            d.specs[impl_type::size_column].right, impl_type::format_size,
                            d.style.text_cell_style.element_text);
                    },
                    // [4,0]
                    [](auto &&, const table_draw &d, const auto &modified) {
                        text_column(d, impl_type::modified_column, modified,
                                    d.style.theme.cell_text,
                                    d.specs[impl_type::modified_column].right,
                                    impl_type::plain,
                                    d.style.text_cell_style.element_text);
                    },
                    // [6,0]
                    [](auto &&, const table_draw &d, const auto &path) {
                        text_column(
                            d, impl_type::path_column, path, d.style.theme.path_text,
                            d.specs[impl_type::path_column].right, impl_type::plain,
                            d.style.text_cell_style.element_text);
                    },
                    // header_background：所有列的 Shape，一次连续 Shape batch。
                    [](auto &&, const table_draw &d) {
                        for (std::uint32_t c = 0; c < impl_type::column_count; ++c)
                            header_background(d, c);
                    },
                    // header_text：所有列的 Glyph，一次连续 Glyph batch。
                    [](auto &&, const table_draw &d) {
                        for (std::uint32_t c = 0; c < impl_type::column_count; ++c)
                            header_text(d, c);
                    });

            if (phase == table::render_phase::header)
            {
                // 表头：先全部 Shape 底，再全部 Glyph 字。
                render_function.template invoke<"header_background">(header_draw);
                render_function.template invoke<"header_text">(header_draw);
                return;
            }

            // 表体：先画 cell_surface，再画内容。
            const table_draw body_draw{
                ctx.draw,   ctx,        columns.x,          columns.w,   ctx.body_y,
                win.size(), self.style, self.config.layout, self.columns};
            render_function.template invoke<"cell_surface">(body_draw);
            render_function.template invoke<"status">(body_draw, status,
                                                      status_part::pill);
            render_function.template invoke<"kind">(body_draw, kind, kind_part::dot);
            render_function.template invoke<"id_text">(body_draw, id);
            render_function.template invoke<"name_text">(body_draw, name);
            render_function.template invoke<"status">(body_draw, status,
                                                      status_part::label);
            render_function.template invoke<"size_text">(body_draw, size);
            render_function.template invoke<"modified_text">(body_draw, modified);
            render_function.template invoke<"kind">(body_draw, kind, kind_part::label);
            render_function.template invoke<"path_text">(body_draw, path);
        }

        // 构建一次当前 demo phase 对应的 view。table 框架只在
        // tick_result 请求失效时调用它，并缓存返回值。
        static views_type build_view(backend_impl &self)
        {
            using namespace mcs::vulkan::table;
            using namespace mcs::vulkan::table::ops_views;

            views_type view{self.data.storage};
            auto &demo = self.demo;
            switch (demo.phase)
            {
            case 0:
                break;
            case 1: {
                filter_eq<"status", Status> ready{Status::ready};
                sort_by<"size_bytes"> desc{false};
                run_views(view, ready, desc);
                break;
            }
            case 2: {
                filter_eq<"kind", Kind> png{Kind::png};
                sort_by<"name"> asc{true};
                run_views(view, png, asc);
                break;
            }
            case 3: {
                filter_between<"size_bytes"> range{20000, 60000};
                sort_by<"size_bytes"> desc{false};
                sort_by<"status"> status{true};
                run_views(view, range, desc, status);
                break;
            }
            case 4: {
                filter_in<"status", Status::ready, Status::error> in;
                sort_by<"id"> desc{false};
                limit page{0, 4};
                run_views(view, in, desc, page);
                break;
            }
            case 5: {
                filter_text_any_contains<"name", "path"> search{"a"};
                sort_by<"size_bytes"> asc{true};
                limit page{0, 3};
                run_views(view, search, asc, page);
                break;
            }
            }
            std::println("[view] phase={} rows={}", demo.phase, view.size());
            return view;
        }

        // 后端只更新自己的策略状态并返回 view 请求；view_spec.revision、
        // pointer_state 清理、frame 几何都由 table 的 tick 统一完成。
        static table::tick_result<column_count> apply_tick(backend_impl &self)
        {
            table::tick_result<column_count> out{};
            // demo 只负责时间；行集/排序变化请求重建 view，列子集变化时 table
            // 比较 columns 后自动失效。
            auto &demo = self.demo;
            const auto now = std::chrono::steady_clock::now();
            if (demo.last_switch.time_since_epoch().count() == 0)
                demo.last_switch = now;
            if (now - demo.last_switch >= self.demo_cfg.interval)
            {
                static constexpr std::size_t phase_count = 6;
                using columns_type = table_columns<column_count>;
                static constexpr std::array<columns_type, phase_count> phase_columns{{
                    all_columns<column_count>(),
                    columns_type{{0, 1, 2, 3}, 4},
                    columns_type{{0, 1, 5, 6}, 4},
                    columns_type{{0, 3, 2}, 3},
                    columns_type{{0, 1, 6}, 3},
                    columns_type{{0, 1, 3}, 3},
                }};
                demo.phase = (demo.phase + 1) % phase_count;
                out.columns = phase_columns[demo.phase];
                out.invalidate_view = true;
                demo.last_switch = now;
            }
            return out;
        }

        template <class Event>
        static void on_click(backend_impl &, const table_protocol::header_target &,
                             const Event &) noexcept
        {
        }
        template <class Event>
        static void on_click(backend_impl &, const table_protocol::body_target &,
                             const Event &) noexcept
        {
        }
        template <class Event>
        static void on_double_click(backend_impl &, const table_protocol::header_target &,
                                    const Event &) noexcept
        {
        }
        template <class Event>
        static void on_double_click(backend_impl &, const table_protocol::body_target &,
                                    const Event &) noexcept
        {
        }
        template <class Event>
        static void on_triple_click(backend_impl &, const table_protocol::header_target &,
                                    const Event &) noexcept
        {
        }
        template <class Event>
        static void on_triple_click(backend_impl &, const table_protocol::body_target &,
                                    const Event &) noexcept
        {
        }
        template <class Event>
        static void on_right_click(backend_impl &, const table_protocol::header_target &,
                                   const Event &) noexcept
        {
        }
        template <class Event>
        static void on_right_click(backend_impl &, const table_protocol::body_target &,
                                   const Event &) noexcept
        {
        }
        static void on_key(backend_impl &,
                           const table::event_context<views_type, column_count> &,
                           const input::key_payload &) noexcept
        {
        }
        static void on_char(backend_impl &, const input::char_payload &) noexcept {}

        explicit backend_impl(mcs::vulkan::table::soa_table<row> storage)
            : data{std::move(storage)}
        {
            constexpr auto names = make_column_names<row>();
            for (std::size_t i = 0; i < column_count; ++i)
                columns[i] = {names[i], traits.width(i), traits.right(i)};
        }
    };

    // core 哲学轮廓的实例化检查：两个输入共享同一 schema/view/frame 形状。
    template <class Impl>
    using table_frame_for = table_frame<typename Impl::views_type, Impl::column_count>;

    static_assert(table::core::Schema<decltype(backend_impl::columns)>);
    static_assert(table::core::View<backend_impl::views_type>);
    static_assert(table::core::Frame<table_frame_for<backend_impl>>);
    static_assert(
        table::core::Table<decltype(backend_impl::columns), backend_impl::views_type,
                           table_frame_for<backend_impl>>);

    // command::record_builder 的绘制出口适配器：table/Impl 只看见 DrawSink。
    // 这里把状态切换与任意实例提交转给现有命令层（不把 table 锁死在 cmdBuilder）。
    struct command_draw_sink
    {
        command::record_builder &builder;

        template <class T>
        void submit(T &&data)
        {
            builder.addInsteance(std::forward<T>(data));
        }
        void set_scissor(VkRect2D scissor)
        {
            builder.setScissor(scissor);
        }
        void set_pipeline(VkPipeline pipeline)
        {
            builder.setPipeline(pipeline);
        }
        void set_pipeline_layout(VkPipelineLayout layout)
        {
            builder.setPipelineLayout(layout);
        }
        void set_descriptor_set(VkDescriptorSet set)
        {
            builder.setDescriptorSet(set);
        }
        void set_viewport(VkViewport viewport)
        {
            builder.setViewport(viewport);
        }
        void set_camera_index(std::uint32_t index)
        {
            builder.setCameraIndex(index);
        }
        void set_mesh(mesh_data mesh)
        {
            builder.setMesh(mesh);
        }
        void set_stencil_ref(std::optional<std::uint32_t> ref)
        {
            builder.setStencilRef(ref);
        }
        void set_dynamic_ui(bool enabled)
        {
            builder.setDynamicUI(enabled);
        }
        void set_blend_state(std::array<VkBool32, 2> enable,
                             std::array<VkColorBlendEquationEXT, 2> equation,
                             std::array<VkColorComponentFlags, 2> mask)
        {
            builder.setBlendState(enable, equation, mask);
        }
        void set_alpha_to_coverage(VkBool32 enabled)
        {
            builder.setAlphaToCoverage(enabled);
        }
        void set_stencil_test(VkBool32 enabled)
        {
            builder.setStencilTest(enabled);
        }
        void set_stencil_op(VkStencilOpState op)
        {
            builder.setStencilOp(op);
        }
    };
    static_assert(table::DrawSink<command_draw_sink>);

    // table 通用 render：table 拥有 scissor、chrome（surface/bars/grip）和
    // header→body 相位顺序；Impl 只生产两个相位的内容，经同一个 DrawSink 提交。
    // 也供 headless 测试直接传入 mock sink 验证 UI + 非 UI 命令边界。
    template <class Self, class Sink>
    inline void table_render(Self &self, ui_new::ScreenWidget *screen, Sink &sink)
    {
        static_assert(table::DrawSink<Sink>);
        using Backend = std::remove_cvref_t<decltype(self.table.impl)>;
        using View = typename Backend::views_type;
        constexpr std::size_t N = table_input_column_count<Backend>;

        auto &f = self.table.frame;
        auto &cache = self.table.view_cache;
        if (screen == nullptr || !f.valid || !cache.view)
            return;

        const auto [sw, sh] = screen->size();
        const ui_dao::view pixels{static_cast<float>(sw), static_cast<float>(sh)};
        const std::uint32_t object =
            self.hover_fn ? self.hover_fn.entity() : hover_no_index;
        table::draw_context<Sink> draw{&sink, pixels, object};
        const auto columns = table_geometry::column_geometry(
            f.layout, f.metrics, static_cast<float>(f.scroll_x));
        table::render_context<View, N, Sink> ctx{
            f.layout,     columns,       f.window, f.layout.body.y - f.frac_y,
            f.hover_cell, f.active_cell, draw};
        auto &impl = self.table.impl;

        // 抽屉顺序固定：全屏 → 表体容器 → header → body → 全屏 chrome。
        // 当前契约假设 body 返回时 sink 仍处于进入 render 的 UI 状态：
        // Impl 若在 body 中切 3D pipeline/mesh，必须自己恢复；table 不持有
        // UI pipeline/descriptor/viewport 句柄。完整 3D 混合需要后续把
        // UI state 快照/恢复纳入 DrawSink 或由宿主在 table_render 后重设。
        draw.set_scissor(f.full_scissor);
        table_surface{{f.layout.table}}.draw(draw, impl.style.theme, impl.config.layout);
        draw.set_scissor(f.layout.header_scissor);
        Backend::apply_render(impl, ctx, table::render_phase::header);
        draw.set_scissor(f.layout.body_scissor);
        Backend::apply_render(impl, ctx, table::render_phase::body);
        draw.set_scissor(f.full_scissor);
        if (f.limits.has_v)
            f.vbar.draw(draw, impl.style.theme);
        if (f.limits.has_h)
            f.hbar.draw(draw, impl.style.theme);
        f.grip.draw(draw, impl.style.theme, impl.style.resize_grip_style);
    }

    // table 的通用 tick：先让 Impl 更新自己的策略状态并返回 tick_result，
    // 再由 table 统一处理列子集、递增 revision、重建 view_cache、清
    // pointer_state、更新 frame。Impl 不接触 revision/view 缓存/指针状态。
    template <class Self>
    inline void table_tick(Self &self, ui_new::ScreenWidget *screen,
                           ui_new::Widget *owner, render_context &ctx)
    {
        using Backend = std::remove_cvref_t<decltype(self.table.impl)>;

        self.table.owner = owner;
        self.arbiter.tick(self, app::elapsed_ms());
        if (owner == nullptr)
            return;

        auto request = Backend::apply_tick(self.table.impl);
        auto &spec = self.table.view_spec;
        if (request.columns && !(*request.columns == spec.columns))
        {
            spec.columns = *request.columns;
            request.invalidate_view = true;
        }
        if (request.invalidate_view)
            ++spec.revision;

        auto &cache = self.table.view_cache;
        if (!cache.view || cache.revision != spec.revision)
        {
            cache.view.emplace(Backend::build_view(self.table.impl));
            cache.revision = spec.revision;

            // view 变化只让 cell 身份失效。scroll 是 table intent：x/y 各自
            // 属于底部/右侧 bar，不因 row set 变化被重置；下一帧只做 clamp。
            const bool chrome_drag =
                self.table.drag_intent.value != table_drag_intent::mode::none &&
                self.table.pointer_state.pressed;
            if (!chrome_drag)
            {
                self.table.pointer_state.hover = shader_data::hover_none;
                self.table.pointer_state.press = shader_data::hover_none;
                self.table.pointer_state.pressed = false;
            }
        }

        const auto [sw, sh] = screen->size();
        const float dt = ctx.clock ? std::max(ctx.clock->deltaTime,
                                              self.table.impl.config.policy.min_dt)
                                   : self.table.impl.config.policy.default_dt;
        table_geometry::update(
            owner, *cache.view, self.table.view_spec.columns, self.table.impl.columns,
            self.table.impl.config, self.table.size_intent, self.table.scroll_intent,
            self.table.pointer_state, self.table.frame, static_cast<float>(sw),
            static_cast<float>(sh), ctx.fb_w, ctx.fb_h, dt);
    }

    // ═══════════════════════════════════════════════════════════════════════
    // headless 自测用的最小 backend。
    // 它只实现 table::impl::Input 最小集合，验证：
    //   * 概念边界足够小，不依赖任何 Vulkan / GLFW 窗口；
    //   * Impl 额外数据（chars）只被自己的钩子使用；
    //   * 每个 widget 拿到独立的 hover 对象身份，输入按该身份过滤。
    // ═══════════════════════════════════════════════════════════════════════
    struct test_backend
    {
        struct row
        {
            std::int64_t id{};
        };

        struct theme_type
        {
            glm::vec4 background{};
            glm::vec4 border{};
            glm::vec4 cell_hover{};
            glm::vec4 cell_active{};
            glm::vec4 bar_track{};
            glm::vec4 bar_track_hover{};
            glm::vec4 bar_thumb{};
            glm::vec4 bar_thumb_hover{};
            glm::vec4 bar_thumb_active{};
            glm::vec4 grip{};
            glm::vec4 grip_hover{};
            glm::vec4 grip_active{};
            glm::vec4 grip_dot{};
        };
        struct resize_grip_style_type
        {
            float radius = 4.0F;
            float dot = 2.0F;
            float step = 4.0F;
            float pad = 4.0F;
            [[nodiscard]] float dot_y(float box_h, int i) const noexcept
            {
                return box_h - pad - dot - static_cast<float>(i) * step;
            }
            [[nodiscard]] float dot_x(int i) const noexcept
            {
                return pad + static_cast<float>(i) * step;
            }
        };
        struct style_type
        {
            theme_type theme{};
            resize_grip_style_type resize_grip_style{};
        };

        using base = table_impl<row>;
        using row_type = row;
        using views_type = base::views_type;
        static constexpr std::size_t column_count = base::column_count;

        base data;
        std::array<table_column_spec, column_count> columns{};
        table_config config{};
        style_type style{};
        std::size_t chars = 0;       // 只由 test_backend::on_char 使用
        std::size_t view_builds = 0; // 只由 test_backend::build_view 使用
        std::size_t ticks = 0;       // table tick 调用次数
        bool request_view = false;   // 测试用 tick 请求：行数/行集变了
        bool request_columns = false;
        table_columns<column_count> next_columns = all_columns<column_count>();

        // 边界探针：body 相位提交一个 UI Shape（hit 身份由 table 合成），再切换
        // 到非 UI 管线/网格状态并提交一个 MeshQuad；header 相位提交另一个语义 hit。
        // 只在 headless 测试直接以 mock sink 调用 table_render 时被观察。
        template <class Sink>
        static void apply_render(
            test_backend &,
            const table::render_context<views_type, column_count, Sink> &ctx,
            table::render_phase phase)
        {
            const std::uint32_t row_key = ctx.visible_count() != 0 ? ctx.row_key(0) : 0;
            if (phase == table::render_phase::header)
            {
                ctx.draw.submit(ui_dao::sdf_shape(
                    {ctx.layout.table.x, ctx.layout.table.y, 10.0F, 10.0F},
                    ctx.draw.pixels, 0.0F, {1.0F, 1.0F, 1.0F, 1.0F}, {}, 0.0F, 0.0F, 1.0F,
                    ctx.draw.hit_header(0, 3)));
                return;
            }
            ctx.draw.submit(
                ui_dao::sdf_shape({ctx.layout.body.x, ctx.body_y, 10.0F, 10.0F},
                                  ctx.draw.pixels, 0.0F, {1.0F, 1.0F, 1.0F, 1.0F}, {},
                                  0.0F, 0.0F, 1.0F, ctx.draw.hit_cell(row_key, 0, 7)));
            ctx.draw.set_camera_index(0);
            ctx.draw.set_pipeline(
                reinterpret_cast<VkPipeline>(static_cast<std::uintptr_t>(0x1234)));
            ctx.draw.set_mesh(mesh_data{
                .vertexCount = 1, .vertexOffset = 0, .indexOffset = 0, .indexCount = 3});
            shader_data::MeshQuad mesh{};
            mesh.hover = ctx.draw.hit_cell(row_key, 0, 8);
            ctx.draw.submit(mesh);
        }
        static table::tick_result<column_count> apply_tick(test_backend &self) noexcept
        {
            ++self.ticks;
            table::tick_result<column_count> out{};
            out.invalidate_view = std::exchange(self.request_view, false);
            if (std::exchange(self.request_columns, false))
                out.columns = self.next_columns;
            return out;
        }
        static views_type build_view(test_backend &self)
        {
            ++self.view_builds;
            return views_type{self.data.storage};
        }
        template <class Target, class Event>
        static void on_click(test_backend &, const Target &, const Event &) noexcept
        {
        }
        template <class Target, class Event>
        static void on_right_click(test_backend &, const Target &, const Event &) noexcept
        {
        }
        template <class Target, class Event>
        static void on_double_click(test_backend &, const Target &,
                                    const Event &) noexcept
        {
        }
        template <class Target, class Event>
        static void on_triple_click(test_backend &, const Target &,
                                    const Event &) noexcept
        {
        }
        static void on_key(test_backend &,
                           const table::event_context<views_type, column_count> &,
                           const input::key_payload &) noexcept
        {
        }
        static void on_char(test_backend &self, const input::char_payload &) noexcept
        {
            ++self.chars;
        }
    };
    static_assert(table::impl::Data<test_backend>);
    static_assert(table::impl::Visual<test_backend>);
    static_assert(table::impl::Render<test_backend>);
    static_assert(table::impl::Events<test_backend>);
    static_assert(table::impl::Input<test_backend>);

    inline test_backend make_test_backend()
    {
        test_backend impl{};
        impl.columns[0] = {"id", 80.0F, false};
        impl.data.storage.reserve(1);
        impl.data.storage.push_back(test_backend::row{1});
        return impl;
    }

    // 自动推出的列数必须和 backend 自己的 schema 一致；不一致在编译期暴露。
    static_assert(table_input_column_count<backend_impl> == backend_impl::column_count);

    // table 的输入边界由 table::impl::Data / Visual / Render / Events 组合。
    // 组合成 table::impl::Input；这里只做两件事：组装对象根，检查完整输入。
    //
    // 工厂契约：
    //   * 入口只要求 table::impl::Data（views / columns / config）；
    //   * static_assert table::impl::Input<Impl> 检查 render / tick / build_view /
    //     render / tick / events / visual，缺什么在工厂边界报错；
    //   * cell/header 内容注入属于 Impl::apply_render（header/body 相位）内部，
    //     通用 chrome 与 scissor 由 table_render 统一负责。
    template <table::impl::Data Impl>
    auto make_table_object(Impl impl)
    {
        using input::Trait_click;
        using input::Trait_right_click;
        using input::Trait_double_click;
        using input::Trait_triple_click;
        using input::Trait_drag;
        using input::Trait_wheel;
        using input::Trait_key;

        table_interface<Impl> table_state{std::move(impl)};

        auto table = make_aggregate<"table">(
            // widget part start
            // table 是唯一对象根；impl 在 table.impl 内。
            field<"table">(std::move(table_state)),
            method<"render">([](auto &&self, ui_new::ScreenWidget *screen,
                                ui_new::Widget *owner, render_context &ctx) {
                (void)owner;
                if (ctx.cmdBuilder == nullptr)
                    return;
                command_draw_sink sink{*ctx.cmdBuilder};
                table_render(self, screen, sink);
            }),
            method<"tick">(
                [](auto &&self, ui_new::ScreenWidget *screen, ui_new::Widget *owner,
                   render_context &ctx) { table_tick(self, screen, owner, ctx); }),
            // widget part end

            // gpu callback start
            field<"hover_fn">(ProxyObject{}),
            method<"hover_protocol">([](auto &&self) consteval noexcept {
                using Self = std::remove_cvref_t<decltype(self)>;
                return static_cast<Protocol<Self> *>(nullptr);
            }),
            method<"hover_handler">([](auto &&self, hover_data r, InputCtx &input,
                                       ui_new::ScreenWidget *screen) noexcept {
                self.table.pointer_state.hover = r;
                (void)input;
                (void)screen;

                // leave：必须清掉 press/active，否则下一次 raw click 会按旧 cell 落表。
                if (r.w == hover_no_index)
                {
                    if (self.table.drag_intent.value == table_drag_intent::mode::none)
                    {
                        self.table.pointer_state.press = shader_data::hover_none;
                        self.table.pointer_state.pressed = false;
                    }
                    return;
                }

                // ABI v19：x/y/z 只是 CPU 协议数字；框架只做原样读取。
                const bool has_row = r.y != hover_no_index;
                const bool has_column = r.z != hover_no_index;

                // 框架只解释协议数字；行内容的解释权在 backend 的 render/hover 定制点。
                std::println("[hover v19] element={} row={} column={} object={}",
                             r.x == hover_no_index ? -1LL : static_cast<long long>(r.x),
                             has_row ? static_cast<long long>(r.y) : -1LL,
                             has_column ? static_cast<long long>(r.z) : -1LL, r.w);
            }),
            // gpu callback end

            // input part start
            // input 相关定义的数据段
            field<"arbiter">(intent::debug_arbiter<input::input_tree_path>{}),
            field<"input_state">(input_frame::event_context{}),
            field<"input_binding">(glfw_input_translation::scoped_binding{}),
            method<"input_event">([](auto &&self, auto e) noexcept {
                const auto now = app::elapsed_ms();
                using event_t = std::remove_cvref_t<decltype(e)>;

                // GPU hover 就是鼠标是否在这个 Widget/table box 内的上下文。
                // 不在本 object 上：CPU 事件直接过滤，不 pointer、不喂 arbiter。
                const std::uint32_t self_object =
                    self.hover_fn ? self.hover_fn.entity() : hover_no_index;
                if (self_object == hover_no_index ||
                    self.table.pointer_state.hover.w != self_object)
                    return;

                if constexpr (std::is_same_v<event_t, mousebutton_event>)
                    table_input::pointer_button(self, e);

                // 文本不是手势：直接进 on_char，不经过 arbiter。
                if constexpr (std::is_same_v<event_t, mcs::vulkan::event::char_event>)
                {
                    self.template invoke<"on_char">(
                        input::char_payload{e.codepoint, now});
                    return;
                }

                using frame_t = decltype(input_frame::build_change(self.input_state, e));
                if constexpr (not std::is_void_v<frame_t>)
                {
                    auto f = input_frame::build_change(self.input_state, e);
                    self.arbiter.feed(self, f, now);
                    input_frame::apply_change(self.input_state, f);
                }
            }),
            method<"on_click">([](auto &&self, const Trait_click::payload_t &e) noexcept {
                // click 只找 target，再由 target 决定组件行为。
                const auto target =
                    table_protocol::target_from_hover(self.table.pointer_state.press);
                std::visit([&](const auto &t) { table_input::on_click(self, t, e); },
                           target);
            }),
            method<"on_double_click">(
                [](auto &&self, const Trait_double_click::payload_t &e) noexcept {
                    const auto target =
                        table_protocol::target_from_hover(self.table.pointer_state.press);
                    std::visit(
                        [&](const auto &t) { table_input::on_double_click(self, t, e); },
                        target);
                }),
            method<"on_triple_click">(
                [](auto &&self, const Trait_triple_click::payload_t &e) noexcept {
                    const auto target =
                        table_protocol::target_from_hover(self.table.pointer_state.press);
                    std::visit(
                        [&](const auto &t) { table_input::on_triple_click(self, t, e); },
                        target);
                }),
            method<"on_drag">([](auto &&self, const Trait_drag::payload_t &e) noexcept {
                const auto target =
                    table_protocol::target_from_hover(self.table.pointer_state.press);
                if (e.phase == gesture::drag_phase::begin)
                    std::visit(
                        [&](const auto &t) { table_input::on_drag_begin(self, t, e); },
                        target);
                else if (e.phase == gesture::drag_phase::move)
                    std::visit(
                        [&](const auto &t) { table_input::on_drag_move(self, t, e); },
                        target);
                else
                {
                    std::visit(
                        [&](const auto &t) { table_input::on_drag_end(self, t, e); },
                        target);
                    self.table.pointer_state.pressed = false;
                }
            }),
            method<"on_hover">(
                [](auto &&self) noexcept { std::println("  >>> 悬停    进入窗口"); }),
            method<"on_wheel">([](auto &&self, const Trait_wheel::payload_t &e) noexcept {
                // wheel 也按当前 hover target 转发；body/header/surface 再分轴。
                const auto target =
                    table_protocol::target_from_hover(self.table.pointer_state.hover);
                std::visit([&](const auto &t) { table_input::on_wheel(self, t, e); },
                           target);
            }),
            method<"on_right_click">(
                [](auto &&self, const Trait_right_click::payload_t &e) noexcept {
                    const auto target =
                        table_protocol::target_from_hover(self.table.pointer_state.press);
                    std::visit(
                        [&](const auto &t) { table_input::on_right_click(self, t, e); },
                        target);
                }),
            method<"on_key">([](auto &&self, const Trait_key::payload_t &e) noexcept {
                using Backend = std::remove_cvref_t<decltype(self.table.impl)>;
                const table::event_context<typename Backend::views_type,
                                           table_input_column_count<Backend>>
                    event_ctx{self.table.frame};
                Backend::on_key(self.table.impl, event_ctx, e);
            }),
            method<"on_char">([](auto &&self, const input::char_payload &e) noexcept {
                using Backend = std::remove_cvref_t<decltype(self.table.impl)>;
                Backend::on_char(self.table.impl, e);
            })
            // input part end
        );
        static_assert(table::impl::Input<Impl>,
                      "table input must satisfy table::impl::Input "
                      "(Data + Visual + Render + Events)");
        return table;
    }

    // ═══════════════════════════════════════════════════════════════════════
    // --selftest：table 框架 headless 自测。
    // 不创建 GLFW 窗口、不创建 Vulkan 设备，直接驱动 aggregate 方法。
    // ═══════════════════════════════════════════════════════════════════════
    inline int selftest()
    {
        int fails = 0;
        const auto check = [&](std::string_view what, bool ok) {
            std::println("  {} {}", ok ? "PASS" : "FAIL", what);
            if (!ok)
                ++fails;
        };
        check("protocol: hover_none is all invalid",
              hover_none.x == hover_no_index && hover_none.y == hover_no_index &&
                  hover_none.z == hover_no_index && hover_none.w == hover_no_index);

        // 1) table_impl 只搬运 storage；table_view_cache 移动时必须丢弃
        //    指向旧 storage 的 view，由下一次 table tick 重建。
        {
            test_backend::base a{};
            a.storage.push_back(test_backend::row{7});
            test_backend::base b{std::move(a)};
            check("impl move: storage preserved", b.storage.size() == 1);

            table_view_cache<test_backend::views_type> cache{};
            cache.view.emplace(b.storage);
            cache.revision = 3;
            table_view_cache<test_backend::views_type> moved{std::move(cache)};
            check("view cache move: view dropped", !moved.view.has_value());
            check("view cache move: source cleared", !cache.view.has_value());
            check("view cache move: revision preserved", moved.revision == 3);
            moved.view.emplace(b.storage);
            check("view cache rebuild at new address", moved.view->table().size() == 1);
        }

        // 2) 两个 widget 各自注册 hover_fn，对象身份非 0 且互不相同。
        auto inputData = inputInit(16.0F / 9.0F);
        auto inputCtx = InputCtx(inputData);
        auto widget_a =
            render::asRenderObject(make_table_object<test_backend>(make_test_backend()));
        auto widget_b =
            render::asRenderObject(make_table_object<test_backend>(make_test_backend()));
        auto &a = widget_a->agg;
        auto &b = widget_b->agg;

        const auto a_object = a.hover_fn ? a.hover_fn.entity() : hover_no_index;
        const auto b_object = b.hover_fn ? b.hover_fn.entity() : hover_no_index;
        check("object id: valid",
              a_object != hover_no_index && b_object != hover_no_index);
        check("object id: distinct", a_object != b_object);
        check("object id: zero is a valid first object", a_object == 0);

        // 2b) table 自己拥有 view 缓存和 frame 生命周期：tick 只构建一次，
        //     revision 不变时复用，revision 变化时重建。
        auto root = ui_new::Container("table_root");
        root.width(800.0).height(600.0).renderObject(std::move(widget_a));
        std::unique_ptr<ui_new::Widget> root_widget =
            static_cast<std::unique_ptr<ui_new::Widget>>(std::move(root));
        ui_new::ScreenWidget screen{ui_new::Size{800.0, 600.0}, std::move(root_widget)};
        screen.layout();
        render_context tick_ctx{.cmdBuilder = nullptr,
                                .input = nullptr,
                                .clock = nullptr,
                                .fontSelect = nullptr,
                                .fb_w = 800.0F,
                                .fb_h = 600.0F};
        screen.tick(tick_ctx);
        check("table tick: builds view once", a.table.impl.view_builds == 1);
        check("table tick: frame valid", a.table.frame.valid);
        screen.tick(tick_ctx);
        check("table tick: view is cached", a.table.impl.view_builds == 1);
        a.table.impl.request_view = true;
        screen.tick(tick_ctx);
        check("table tick: impl request rebuilds view", a.table.impl.view_builds == 2);
        check("table tick: impl tick invoked", a.table.impl.ticks == 3);

        // table 自己比较 columns 并递增 revision：Impl 只返回想要的列子集，
        // 不需要（也不能）手工 ++revision。改列子集单独就能触发重建。
        a.table.impl.next_columns = table_columns<test_backend::column_count>{{0}, 0};
        a.table.impl.request_columns = true;
        screen.tick(tick_ctx);
        check("table tick: column request rebuilds view", a.table.impl.view_builds == 3);
        check("table tick: table applied requested columns",
              a.table.view_spec.columns.count == 0);
        a.table.impl.next_columns = all_columns<test_backend::column_count>();
        a.table.impl.request_columns = true;
        screen.tick(tick_ctx);
        check("table tick: restore columns rebuilds view", a.table.impl.view_builds == 4);

        // 2c) 新绘制/命中边界：table 拥有 scissor、chrome、object 身份、
        //     hover_data 合成；Impl 只提交绘制项和语义 hit 坐标。用 mock sink
        //     同时验证 UI 实例与非 UI（pipeline/mesh/MeshQuad）命令可表达。
        {
            struct capture_sink
            {
                int shapes = 0;
                int texquads = 0;
                int mesh_instances = 0;
                int pipeline_switches = 0;
                int mesh_switches = 0;
                int camera_switches = 0;
                int scissor_switches = 0;
                std::uint32_t camera = hover_no_index;
                VkPipeline pipeline{};
                mesh_data mesh{};
                std::vector<hover_data> hovers;

                [[nodiscard]] bool has(hover_data value) const
                {
                    for (const auto &h : hovers)
                        if (h == value)
                            return true;
                    return false;
                }
                void submit(const shader_data::Shape &data)
                {
                    ++shapes;
                    hovers.push_back(data.hover);
                }
                void submit(const shader_data::TexQuad &data)
                {
                    ++texquads;
                    hovers.push_back(data.hover);
                }
                void submit(const shader_data::MeshQuad &data)
                {
                    ++mesh_instances;
                    hovers.push_back(data.hover);
                }
                void set_scissor(VkRect2D)
                {
                    ++scissor_switches;
                }
                void set_pipeline(VkPipeline value)
                {
                    ++pipeline_switches;
                    pipeline = value;
                }
                void set_pipeline_layout(VkPipelineLayout) {}
                void set_descriptor_set(VkDescriptorSet) {}
                void set_viewport(VkViewport) {}
                void set_camera_index(std::uint32_t value)
                {
                    ++camera_switches;
                    camera = value;
                }
                void set_mesh(mesh_data value)
                {
                    ++mesh_switches;
                    mesh = value;
                }
                void set_stencil_ref(std::optional<std::uint32_t>) {}
                void set_dynamic_ui(bool) {}
                void set_blend_state(std::array<VkBool32, 2>,
                                     std::array<VkColorBlendEquationEXT, 2>,
                                     std::array<VkColorComponentFlags, 2>)
                {
                }
                void set_alpha_to_coverage(VkBool32) {}
                void set_stencil_test(VkBool32) {}
                void set_stencil_op(VkStencilOpState) {}
            };
            capture_sink sink{};
            table_render(a, &screen, sink);
            const auto row_key =
                a.table.frame.window.count != 0
                    ? static_cast<std::uint32_t>(a.table.frame.window.key(0))
                    : 0U;
            const hover_data cell_hit{7, row_key, 0, a_object};
            const hover_data mesh_hit{8, row_key, 0, a_object};
            const hover_data header_hit{3, hover_no_index, 0, a_object};
            const hover_data grip_hit{resize_grip, hover_no_index, column_bar, a_object};
            const hover_data surface_hit{hover_no_index, hover_no_index, hover_no_index,
                                         a_object};
            check("draw boundary: UI instance submitted", sink.shapes > 0);
            check("draw boundary: non-UI state switched",
                  sink.pipeline_switches == 1 && sink.mesh_switches == 1 &&
                      sink.camera_switches == 1 && sink.camera == 0);
            check("draw boundary: non-UI instance submitted", sink.mesh_instances == 1);
            check("hit: table assembles cell identity (0 is valid)",
                  sink.has(cell_hit) && cell_hit.w == 0 && cell_hit.z == 0);
            check("hit: table assembles mesh identity", sink.has(mesh_hit));
            check("hit: table assembles header identity", sink.has(header_hit));
            check("hit: grip chrome uses column_bar", sink.has(grip_hit));
            check("hit: surface keeps object identity", sink.has(surface_hit));
        }

        const auto hover_of = [](std::size_t object) {
            hover_data r{};
            r.w = static_cast<std::uint32_t>(object);
            return r;
        };
        const auto set_hover = [&](auto &table, const hover_data &r) {
            table.template invoke<"hover_handler">(r, inputCtx, nullptr);
        };
        const auto send_char = [&](auto &table, std::uint32_t cp) {
            table.template invoke<"input_event">(mcs::vulkan::event::char_event{cp});
        };

        // 3) 只有 hover.w == 自身 object 的表收到字符。
        set_hover(a, hover_of(a_object));
        send_char(a, U'A');
        send_char(b, U'B');
        check("filter: hovered table gets char", a.table.impl.chars == 1);
        check("filter: other table is rejected", b.table.impl.chars == 0);

        // 4) 外部/陈旧 object id 不能唤醒本表。
        set_hover(a, hover_of(b_object));
        send_char(a, U'C');
        check("filter: foreign object is rejected", a.table.impl.chars == 1);

        // 5) leave 清空 hover/press/pressed，之后事件被拒绝。
        a.table.pointer_state.pressed = true;
        a.table.pointer_state.press = hover_of(a_object);
        set_hover(a, hover_none);
        check("leave: hover cleared", a.table.pointer_state.hover.w == hover_no_index);
        check("leave: press/pressed cleared",
              !a.table.pointer_state.pressed &&
                  a.table.pointer_state.press.w == hover_no_index);
        send_char(a, U'D');
        check("leave: later char rejected", a.table.impl.chars == 1);

        // 6) 两个表各自收到自己的 hover，字符互不串扰。
        set_hover(a, hover_of(a_object));
        set_hover(b, hover_of(b_object));
        send_char(a, U'E');
        send_char(b, U'F');
        check("two tables: each gets own char",
              a.table.impl.chars == 2 && b.table.impl.chars == 1);
        send_char(a, U'G');
        check("two tables: only A increments",
              a.table.impl.chars == 3 && b.table.impl.chars == 1);

        std::println("[selftest] table framework: {} failed", fails);
        return fails;
    }

    auto make_table()
    {
        auto parsed = parse_rows<backend_impl::row>(kBackendResponseJson);
        {
            // 行数 ×3：内容超过表格高度，bar 才有比例（静态 demo，和 11 × 4 行同理）
            const auto base = parsed;
            for (std::int64_t k = 1; k <= 2; ++k)
                for (auto r : base)
                {
                    r.id += k * 100;
                    parsed.push_back(std::move(r));
                }
        }
        mcs::vulkan::table::soa_table<backend_impl::row> storage;
        storage.reserve(parsed.size());
        for (auto &r : parsed)
            storage.push_back(std::move(r));

        backend_impl impl{std::move(storage)};
        // 左表：占屏幕 14/25；卡片内边距缩小，给两表并排留空间。
        impl.config.layout.margin = 28.0F;
        impl.config.layout.default_w = 820.0F;
        impl.config.layout.default_h = 920.0F;
        impl.config.layout.table_radius = 10.0F;
        return make_table_object<backend_impl>(std::move(impl));
    }

    auto makeTableRenderObject()
    {
        return render::asRenderObject(make_table());
    }

    namespace column_probe
    {
        struct column_layout
        {
            float x;
            float y;
            float w;
            float h;
        };

        inline float measure_ascii(std::string_view text, float px)
        {
            const auto &glyphs = uiAsciiGlyphs();
            float total = 0.0F;
            for (char ch : text)
            {
                const auto it = glyphs.find(static_cast<char32_t>(
                    static_cast<unsigned char>(ch)));
                if (it != glyphs.end())
                    total += it->second.advance;
                else if (ch == ' ')
                    total += 0.5F;
            }
            return total * px;
        }

        inline void emit_ascii(std::string_view text, float x, float baseline,
                               float px, glm::vec4 color,
                               const ui_dao::view &view, render_context &ctx)
        {
            const auto &glyphs = uiAsciiGlyphs();
            float pen = x;
            for (char ch : text)
            {
                const auto it = glyphs.find(static_cast<char32_t>(
                    static_cast<unsigned char>(ch)));
                if (it == glyphs.end())
                {
                    if (ch == ' ')
                        pen += 0.5F * px;
                    continue;
                }
                const text_glyph &g = it->second;
                const float ydir = g.yDown ? 1.0F : -1.0F;
                const float left = pen + g.plane.x * px;
                const float right = pen + g.plane.z * px;
                const float top = baseline + ydir * g.plane.y * px;
                const float bottom = baseline + ydir * g.plane.w * px;
                if (right > left)
                {
                    shader_instance::TexQuadLayers l{};
                    l.mvp.model = ui_dao::model_for(
                        {left, top, right - left, bottom - top}, view);
                    l.geometry.px_size = {1.0F, 1.0F};
                    l.geometry.shape = {0.0F, 0.0F};
                    l.style.color = color;
                    l.style.opacity = 1.0F;
                    l.texture.uvTransform.scale = {g.uv.z - g.uv.x,
                                                  g.uv.w - g.uv.y};
                    l.texture.uvTransform.offset = {g.uv.x, g.uv.y};
                    l.texture.textureIndex = g.tex;
                    l.texture.samplerIndex = g.samp;
                    l.glyph.glyph_mode = g.shaderFont;
                    l.glyph.px_range = g.pxRange;
                    l.glyph.glyph_flags = 3U;
                    ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
                }
                pen += g.advance * px;
            }
        }

        inline void emit_fitted(std::string_view text, float x, float baseline,
                                float px, float max_w, glm::vec4 color,
                                const ui_dao::view &view, render_context &ctx)
        {
            if (text.empty() || max_w <= 0.0F)
                return;
            const float width = measure_ascii(text, px);
            if (width > max_w)
                px *= max_w / width;
            emit_ascii(text, x, baseline, px, color, view, ctx);
        }

        // Raw backend schemas. Their values live in the render fixture;
        // column_probe only owns the types and the rendering rules.
        struct process_row
        {
            std::string_view name;
            std::string_view detail;
            std::string_view badge;
            float usage;
            glm::vec4 accent;
            bool selected;
            bool hovered;
        };

        struct process_data
        {
            std::array<process_row, 5> rows;
        };

        struct resource_row
        {
            std::string_view label;
            float value;
            std::string_view delta;
            std::array<float, 8> trend;
            glm::vec4 accent;
            bool selected;
        };

        struct resource_data
        {
            std::array<resource_row, 5> rows;
        };

        // Metadata, format and cell style are separate components.
        struct column_meta
        {
            std::string_view title;
            std::string_view field;
        };

        struct text_style
        {
            float px;
            glm::vec4 color;
        };

        struct texture_ref
        {
            std::uint32_t texture;
            std::uint32_t sampler;
        };

        struct percent_format
        {
            int decimals{0};

            std::string operator()(float value) const
            {
                const float scaled = value * 100.0F;
                switch (decimals)
                {
                case 0:
                    return std::format("{:.0f}%", scaled);
                case 1:
                    return std::format("{:.1f}%", scaled);
                case 2:
                    return std::format("{:.2f}%", scaled);
                default:
                    return std::format("{:.0f}%", scaled);
                }
            }
        };

        struct process_style
        {
            text_style title;
            text_style detail;
            texture_ref avatar;
            float row_height;
            float row_gap;
            float card_radius;
            glm::vec4 card_base;
            glm::vec4 card_hovered;
            glm::vec4 card_selected;
        };

        struct resource_style
        {
            text_style label;
            text_style value;
            text_style delta;
            float row_height;
            float row_gap;
            float card_radius;
            float sparkline_width;
            glm::vec4 card_base;
            glm::vec4 card_selected;
        };

        // Recipe = data meta + format + style (style carries the texture handle).
        struct process_recipe
        {
            column_meta meta;
            percent_format format;
            process_style style;
        };

        struct resource_recipe
        {
            column_meta meta;
            percent_format format;
            resource_style style;
        };

        // Composed render data: raw row + meta + format + style + derived text.
        struct process_render_row
        {
            const process_row &raw;
            const column_meta &meta;
            const percent_format &format;
            const process_style &style;
            std::string usage_text;
        };

        struct resource_render_row
        {
            const resource_row &raw;
            const column_meta &meta;
            const percent_format &format;
            const resource_style &style;
            std::string value_text;
        };

        inline process_render_row compose_cell(const process_row &raw,
                                               const process_recipe &recipe)
        {
            return process_render_row{
                raw, recipe.meta, recipe.format, recipe.style,
                recipe.format(raw.usage)};
        }

        inline resource_render_row compose_cell(const resource_row &raw,
                                                const resource_recipe &recipe)
        {
            return resource_render_row{
                raw, recipe.meta, recipe.format, recipe.style,
                recipe.format(raw.value)};
        }

        // A column is a raw-data view plus its recipe and paint interface.
        template <class RawData, class Recipe>
        struct layer_column
        {
            using paint_fn = void (*)(const RawData &, const Recipe &,
                                      const column_layout &, render_context &,
                                      const ui_dao::view &);

            const RawData &raw;
            Recipe recipe;
            paint_fn paint_impl{nullptr};

            layer_column(const RawData &raw_data, Recipe value, paint_fn fn)
                : raw(raw_data), recipe(std::move(value)), paint_impl(fn)
            {
            }

            void paint(const column_layout &layout, render_context &ctx,
                       const ui_dao::view &view) const
            {
                if (paint_impl != nullptr)
                    paint_impl(raw, recipe, layout, ctx, view);
            }
        };

        inline void paint_process_column(const process_data &data,
                                         const process_recipe &recipe,
                                         const column_layout &layout,
                                         render_context &ctx,
                                         const ui_dao::view &view)
        {
            const float pad = 12.0F;
            const float header_h = 30.0F;
            const float header_gap = 12.0F;
            const float row_h = recipe.style.row_height;
            const float row_gap = recipe.style.row_gap;
            const float card_x = layout.x + pad;
            const float card_w = layout.w - pad * 2.0F;
            const float rows_y = layout.y + 10.0F + header_h + header_gap;

            {
                shader_instance::ShapeLayers l{};
                const rect_ui r{layout.x, layout.y, layout.w, layout.h};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {r.w, r.h};
                l.geometry.radii_px = glm::vec4(16.0F);
                l.geometry.border_px = 1.0F;
                l.geometry.border_soft_px = 0.8F;
                l.effect.effects =
                    shader_data::FX_FILL | shader_data::FX_BORDER;
                for (int i = 0; i < 4; ++i)
                    l.style.colors[i] = {0.075F, 0.090F, 0.120F, 1.0F};
                l.style.border_color = {1.0F, 1.0F, 1.0F, 0.06F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            }

            struct CellRule
            {
                std::function<void(const process_render_row &, const rect_ui &)> paint;
            };
            std::vector<CellRule> rules;
            rules.reserve(14);
            auto add_rule =
                [&](std::function<void(const process_render_row &, const rect_ui &)> fn) {
                    rules.push_back({std::move(fn)});
                };

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                shader_instance::ShapeLayers l{};
                l.mvp.model = ui_dao::model_for(cell, view);
                l.geometry.px_size = {cell.w, cell.h};
                l.geometry.radii_px = glm::vec4(row.style.card_radius);
                l.geometry.border_px = 1.0F;
                l.geometry.border_soft_px = 0.8F;
                l.effect.effects = shader_data::FX_FILL |
                                   shader_data::FX_BORDER |
                                   shader_data::FX_SHADOW;
                l.effect.shadow_offset_px = {0.0F, 5.0F};
                l.effect.blur_px = 12.0F;
                l.effect.spread = 0.97F;

                const glm::vec4 base =
                    row.raw.selected ? row.style.card_selected
                    : row.raw.hovered ? row.style.card_hovered
                                      : row.style.card_base;
                l.style.gradient = {0.0F, 0.0F, 0.0F, 0.0F};
                l.style.colors[0] =
                    base + glm::vec4{0.035F, 0.045F, 0.060F, 0.0F};
                l.style.colors[1] =
                    base + glm::vec4{0.010F, 0.012F, 0.018F, 0.0F};
                l.style.colors[2] =
                    base - glm::vec4{0.015F, 0.018F, 0.020F, 0.0F};
                l.style.colors[3] = base;
                l.style.border_color =
                    row.raw.selected
                        ? glm::vec4{row.raw.accent.r, row.raw.accent.g,
                                    row.raw.accent.b, 0.82F}
                    : row.raw.hovered ? glm::vec4{1.0F, 1.0F, 1.0F, 0.20F}
                                      : glm::vec4{1.0F, 1.0F, 1.0F, 0.08F};
                l.style.shadow_color = {0.0F, 0.0F, 0.0F, 0.38F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                if (!row.raw.selected)
                    return;
                shader_instance::ShapeLayers l{};
                const rect_ui r{cell.x, cell.y + 14.0F, 4.0F,
                                cell.h - 28.0F};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {r.w, r.h};
                l.geometry.radii_px = glm::vec4(2.0F);
                l.effect.effects = shader_data::FX_FILL;
                for (int i = 0; i < 4; ++i)
                    l.style.colors[i] = row.raw.accent;
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                constexpr float halo = 60.0F;
                const rect_ui r{cell.x + 14.0F,
                                cell.y + (cell.h - halo) * 0.5F, halo, halo};
                shader_instance::ShapeLayers l{};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {halo, halo};
                l.geometry.radii_px = glm::vec4(halo * 0.5F);
                l.effect.effects = shader_data::FX_FILL;
                l.style.gradient = {1.0F, halo * 0.5F, halo * 0.5F,
                                    halo * 0.47F};
                const float a = row.raw.selected ? 0.36F
                                : row.raw.hovered ? 0.28F
                                                  : 0.20F;
                l.style.colors[0] = {row.raw.accent.r, row.raw.accent.g,
                                     row.raw.accent.b, a};
                l.style.colors[1] = {row.raw.accent.r, row.raw.accent.g,
                                     row.raw.accent.b, 0.02F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                constexpr float size = 52.0F;
                const rect_ui r{cell.x + 18.0F,
                                cell.y + (cell.h - size) * 0.5F, size, size};
                shader_instance::TexQuadLayers l{};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {size, size};
                l.geometry.shape = {size * 0.5F, 1.0F};
                l.style.color = {1.0F, 1.0F, 1.0F, 1.0F};
                l.style.opacity = 1.0F;
                l.texture.textureIndex = row.style.avatar.texture;
                l.texture.samplerIndex = row.style.avatar.sampler;
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &, const rect_ui &cell) {
                constexpr float ring = 16.0F;
                const rect_ui r{cell.x + 54.0F, cell.y + 58.0F, ring, ring};
                shader_instance::ShapeLayers l{};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {ring, ring};
                l.geometry.radii_px = glm::vec4(ring * 0.5F);
                l.effect.effects = shader_data::FX_FILL;
                for (int i = 0; i < 4; ++i)
                    l.style.colors[i] = {0.06F, 0.08F, 0.11F, 1.0F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                const rect_ui r{cell.x + 57.0F, cell.y + 61.0F, 10.0F,
                                10.0F};
                shader_instance::ShapeLayers l{};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {r.w, r.h};
                l.geometry.radii_px = glm::vec4(5.0F);
                l.effect.effects = shader_data::FX_FILL;
                for (int i = 0; i < 4; ++i)
                    l.style.colors[i] = row.raw.accent;
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                constexpr float badge_w = 56.0F;
                const float badge_x = cell.x + cell.w - 44.0F - badge_w;
                const float max_w = badge_x - 14.0F - (cell.x + 84.0F);
                emit_fitted(row.raw.name, cell.x + 84.0F, cell.y + 34.0F,
                            row.style.title.px, max_w, row.style.title.color,
                            view, ctx);
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                constexpr float badge_w = 56.0F;
                const float badge_x = cell.x + cell.w - 44.0F - badge_w;
                const float max_w = badge_x - 14.0F - (cell.x + 84.0F);
                emit_fitted(row.raw.detail, cell.x + 84.0F, cell.y + 53.0F,
                            row.style.detail.px, max_w,
                            row.style.detail.color, view, ctx);
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                constexpr float badge_w = 56.0F;
                constexpr float badge_h = 22.0F;
                const rect_ui r{cell.x + cell.w - 44.0F - badge_w,
                                cell.y + 15.0F, badge_w, badge_h};
                shader_instance::ShapeLayers l{};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {badge_w, badge_h};
                l.geometry.radii_px = glm::vec4(badge_h * 0.5F);
                l.geometry.border_px = 1.0F;
                l.geometry.border_soft_px = 0.75F;
                l.effect.effects =
                    shader_data::FX_FILL | shader_data::FX_BORDER;
                const float a = row.raw.selected ? 0.24F : 0.16F;
                for (int i = 0; i < 4; ++i)
                    l.style.colors[i] = {row.raw.accent.r, row.raw.accent.g,
                                         row.raw.accent.b, a};
                l.style.border_color =
                    {row.raw.accent.r, row.raw.accent.g, row.raw.accent.b,
                     0.58F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                constexpr float badge_w = 56.0F;
                const float badge_x = cell.x + cell.w - 44.0F - badge_w;
                const float tw = measure_ascii(row.raw.badge, 10.0F);
                emit_fitted(row.raw.badge,
                            badge_x + (badge_w - tw) * 0.5F,
                            cell.y + 30.0F, 10.0F, badge_w - 16.0F,
                            glm::vec4{row.raw.accent.r, row.raw.accent.g,
                                      row.raw.accent.b, 0.96F},
                            view, ctx);
            });

            add_rule([&](const process_render_row &, const rect_ui &cell) {
                const float track_w =
                    std::max(40.0F, cell.w - 84.0F - 142.0F);
                constexpr float track_h = 5.0F;
                const rect_ui r{cell.x + 84.0F, cell.y + 71.0F, track_w,
                                track_h};
                shader_instance::ShapeLayers l{};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {r.w, r.h};
                l.geometry.radii_px = glm::vec4(track_h * 0.5F);
                l.effect.effects = shader_data::FX_FILL;
                for (int i = 0; i < 4; ++i)
                    l.style.colors[i] = {1.0F, 1.0F, 1.0F, 0.08F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                const float track_w =
                    std::max(40.0F, cell.w - 84.0F - 142.0F);
                const float fill_w =
                    std::max(2.0F, track_w *
                                       std::clamp(row.raw.usage, 0.0F, 1.0F));
                constexpr float track_h = 5.0F;
                const rect_ui r{cell.x + 84.0F, cell.y + 71.0F, fill_w,
                                track_h};
                shader_instance::ShapeLayers l{};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {r.w, r.h};
                l.geometry.radii_px = glm::vec4(track_h * 0.5F);
                l.effect.effects = shader_data::FX_FILL;
                l.style.gradient = {0.0F, 0.0F, 0.0F, 0.0F};
                for (int i = 0; i < 4; ++i)
                    l.style.colors[i] = {row.raw.accent.r, row.raw.accent.g,
                                         row.raw.accent.b, 1.0F};
                l.style.colors[0].r =
                    std::min(1.0F, row.raw.accent.r + 0.10F);
                l.style.colors[1].r =
                    std::min(1.0F, row.raw.accent.r + 0.10F);
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                const float track_w =
                    std::max(40.0F, cell.w - 84.0F - 142.0F);
                emit_fitted(std::string_view{row.usage_text},
                            cell.x + 84.0F + track_w + 10.0F,
                            cell.y + 78.0F, 10.5F, 44.0F,
                            glm::vec4{row.raw.accent.r, row.raw.accent.g,
                                      row.raw.accent.b, 0.95F},
                            view, ctx);
            });

            add_rule([&](const process_render_row &row, const rect_ui &cell) {
                const rect_ui r{cell.x + cell.w - 32.0F, cell.y + 38.0F,
                                10.0F, 20.0F};
                shader_instance::PathStrokeLayers l{};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {r.w, r.h};
                l.geometry.width = 2.2F;
                l.geometry.point_count = 3;
                l.geometry.cap = 1;
                l.geometry.dash = {0.0F, 0.0F};
                l.geometry.curve_count = 0;
                l.geometry.points[0] = {0.25F, 0.15F};
                l.geometry.points[1] = {0.75F, 0.50F};
                l.geometry.points[2] = {0.25F, 0.85F};
                l.style.color = {0.72F, 0.78F, 0.88F,
                                 row.raw.hovered || row.raw.selected ? 0.92F
                                                                     : 0.58F};
                l.style.color_b = l.style.color;
                l.effect.aa_width = 1.0F;
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            });

            {
                shader_instance::ShapeLayers hl{};
                const rect_ui hr{card_x, layout.y + 10.0F, card_w, header_h};
                hl.mvp.model = ui_dao::model_for(hr, view);
                hl.geometry.px_size = {hr.w, hr.h};
                hl.geometry.radii_px = glm::vec4(10.0F);
                hl.geometry.border_px = 1.0F;
                hl.geometry.border_soft_px = 0.8F;
                hl.effect.effects =
                    shader_data::FX_FILL | shader_data::FX_BORDER;
                for (int i = 0; i < 4; ++i)
                    hl.style.colors[i] = {0.12F, 0.15F, 0.20F, 1.0F};
                hl.style.border_color = {1.0F, 1.0F, 1.0F, 0.08F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(hl));

                emit_ascii(recipe.meta.title, card_x + 12.0F,
                           layout.y + 30.0F, 12.0F,
                           glm::vec4{0.80F, 0.84F, 0.92F, 1.0F}, view,
                           ctx);
                const std::string info = std::format(
                    "field: {} / {} cells / {} rules", recipe.meta.field,
                    data.rows.size(), rules.size());
                const float info_w = measure_ascii(info, 10.0F);
                emit_ascii(std::string_view{info},
                           card_x + card_w - 12.0F - info_w,
                           layout.y + 30.0F, 10.0F,
                           glm::vec4{0.47F, 0.55F, 0.67F, 1.0F}, view,
                           ctx);
            }

            for (std::size_t r = 0; r < data.rows.size(); ++r)
            {
                const process_render_row row =
                    compose_cell(data.rows[r], recipe);
                const rect_ui cell{
                    card_x,
                    rows_y + static_cast<float>(r) * (row_h + row_gap),
                    card_w, row_h};
                for (const CellRule &rule : rules)
                    rule.paint(row, cell);
            }
        }

        inline void paint_resource_column(const resource_data &data,
                                          const resource_recipe &recipe,
                                          const column_layout &layout,
                                          render_context &ctx,
                                          const ui_dao::view &view)
        {
            const float pad = 12.0F;
            const float header_h = 30.0F;
            const float header_gap = 12.0F;
            const float row_h = recipe.style.row_height;
            const float row_gap = recipe.style.row_gap;
            const float card_x = layout.x + pad;
            const float card_w = layout.w - pad * 2.0F;
            const float rows_y = layout.y + 10.0F + header_h + header_gap;

            {
                shader_instance::ShapeLayers l{};
                const rect_ui r{layout.x, layout.y, layout.w, layout.h};
                l.mvp.model = ui_dao::model_for(r, view);
                l.geometry.px_size = {r.w, r.h};
                l.geometry.radii_px = glm::vec4(16.0F);
                l.geometry.border_px = 1.0F;
                l.geometry.border_soft_px = 0.8F;
                l.effect.effects =
                    shader_data::FX_FILL | shader_data::FX_BORDER;
                for (int i = 0; i < 4; ++i)
                    l.style.colors[i] = {0.078F, 0.092F, 0.125F, 1.0F};
                l.style.border_color = {1.0F, 1.0F, 1.0F, 0.06F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(l));
            }

            {
                shader_instance::ShapeLayers hl{};
                const rect_ui hr{card_x, layout.y + 10.0F, card_w, header_h};
                hl.mvp.model = ui_dao::model_for(hr, view);
                hl.geometry.px_size = {hr.w, hr.h};
                hl.geometry.radii_px = glm::vec4(10.0F);
                hl.geometry.border_px = 1.0F;
                hl.geometry.border_soft_px = 0.8F;
                hl.effect.effects =
                    shader_data::FX_FILL | shader_data::FX_BORDER;
                for (int i = 0; i < 4; ++i)
                    hl.style.colors[i] = {0.12F, 0.145F, 0.19F, 1.0F};
                hl.style.border_color = {1.0F, 1.0F, 1.0F, 0.08F};
                ctx.cmdBuilder->addInsteance(shader_instance::assemble(hl));

                emit_ascii(recipe.meta.title, card_x + 12.0F,
                           layout.y + 30.0F, 12.0F,
                           glm::vec4{0.80F, 0.84F, 0.92F, 1.0F}, view,
                           ctx);
                const std::string info = std::format(
                    "field: {} / {} cells / line paint", recipe.meta.field,
                    data.rows.size());
                const float info_w = measure_ascii(info, 10.0F);
                emit_ascii(std::string_view{info},
                           card_x + card_w - 12.0F - info_w,
                           layout.y + 30.0F, 10.0F,
                           glm::vec4{0.47F, 0.55F, 0.67F, 1.0F}, view,
                           ctx);
            }

            for (std::size_t r = 0; r < data.rows.size(); ++r)
            {
                const resource_render_row row =
                    compose_cell(data.rows[r], recipe);
                const rect_ui cell{
                    card_x,
                    rows_y + static_cast<float>(r) * (row_h + row_gap),
                    card_w, row_h};

                {
                    shader_instance::ShapeLayers l{};
                    l.mvp.model = ui_dao::model_for(cell, view);
                    l.geometry.px_size = {cell.w, cell.h};
                    l.geometry.radii_px = glm::vec4(row.style.card_radius);
                    l.geometry.border_px = 1.0F;
                    l.geometry.border_soft_px = 0.8F;
                    l.effect.effects = shader_data::FX_FILL |
                                       shader_data::FX_BORDER |
                                       shader_data::FX_SHADOW;
                    l.effect.shadow_offset_px = {0.0F, 5.0F};
                    l.effect.blur_px = 12.0F;
                    l.effect.spread = 0.97F;
                    const glm::vec4 base = row.raw.selected
                                               ? row.style.card_selected
                                               : row.style.card_base;
                    l.style.gradient = {0.0F, 0.0F, 0.0F, 0.0F};
                    l.style.colors[0] =
                        base + glm::vec4{0.035F, 0.045F, 0.060F, 0.0F};
                    l.style.colors[1] =
                        base + glm::vec4{0.010F, 0.012F, 0.018F, 0.0F};
                    l.style.colors[2] =
                        base - glm::vec4{0.015F, 0.018F, 0.020F, 0.0F};
                    l.style.colors[3] = base;
                    l.style.border_color =
                        row.raw.selected
                            ? glm::vec4{row.raw.accent.r, row.raw.accent.g,
                                        row.raw.accent.b, 0.82F}
                            : glm::vec4{1.0F, 1.0F, 1.0F, 0.07F};
                    l.style.shadow_color = {0.0F, 0.0F, 0.0F, 0.38F};
                    ctx.cmdBuilder->addInsteance(
                        shader_instance::assemble(l));
                }

                {
                    const rect_ui r{cell.x + 16.0F, cell.y + 16.0F, 28.0F,
                                    28.0F};
                    shader_instance::ShapeLayers l{};
                    l.mvp.model = ui_dao::model_for(r, view);
                    l.geometry.px_size = {r.w, r.h};
                    l.geometry.radii_px = glm::vec4(14.0F);
                    l.geometry.border_px = 1.0F;
                    l.geometry.border_soft_px = 0.75F;
                    l.effect.effects =
                        shader_data::FX_FILL | shader_data::FX_BORDER;
                    for (int i = 0; i < 4; ++i)
                        l.style.colors[i] = {row.raw.accent.r,
                                             row.raw.accent.g,
                                             row.raw.accent.b, 0.16F};
                    l.style.border_color = {row.raw.accent.r,
                                            row.raw.accent.g,
                                            row.raw.accent.b, 0.58F};
                    ctx.cmdBuilder->addInsteance(
                        shader_instance::assemble(l));
                }

                {
                    const rect_ui r{cell.x + 26.0F, cell.y + 26.0F, 8.0F,
                                    8.0F};
                    shader_instance::ShapeLayers l{};
                    l.mvp.model = ui_dao::model_for(r, view);
                    l.geometry.px_size = {r.w, r.h};
                    l.geometry.radii_px = glm::vec4(4.0F);
                    l.effect.effects = shader_data::FX_FILL;
                    for (int i = 0; i < 4; ++i)
                        l.style.colors[i] = row.raw.accent;
                    ctx.cmdBuilder->addInsteance(
                        shader_instance::assemble(l));
                }

                emit_ascii(row.raw.label, cell.x + 56.0F, cell.y + 31.0F,
                           row.style.label.px, row.style.label.color, view,
                           ctx);
                const float value_w =
                    measure_ascii(row.value_text, row.style.value.px);
                emit_ascii(std::string_view{row.value_text},
                           cell.x + cell.w - 16.0F - value_w,
                           cell.y + 36.0F, row.style.value.px,
                           row.style.value.color, view, ctx);
                emit_fitted(row.raw.delta, cell.x + 56.0F, cell.y + 51.0F,
                            row.style.delta.px, cell.w - 72.0F,
                            row.style.delta.color, view, ctx);

                const auto [lo_it, hi_it] =
                    std::minmax_element(row.raw.trend.begin(),
                                        row.raw.trend.end());
                const float lo = *lo_it;
                const float span = std::max(0.001F, *hi_it - lo);
                const auto map_y = [&](float v) {
                    return 1.0F -
                           (0.15F + ((v - lo) / span) * 0.70F);
                };
                const rect_ui spark{cell.x + 56.0F, cell.y + 58.0F,
                                    cell.w - 72.0F, 26.0F};

                {
                    const rect_ui r{spark.x, spark.y + spark.h, spark.w,
                                    1.0F};
                    shader_instance::ShapeLayers l{};
                    l.mvp.model = ui_dao::model_for(r, view);
                    l.geometry.px_size = {r.w, r.h};
                    l.effect.effects = shader_data::FX_FILL;
                    for (int i = 0; i < 4; ++i)
                        l.style.colors[i] = {1.0F, 1.0F, 1.0F, 0.06F};
                    ctx.cmdBuilder->addInsteance(
                        shader_instance::assemble(l));
                }

                {
                    shader_instance::PathStrokeLayers l{};
                    l.mvp.model = ui_dao::model_for(spark, view);
                    l.geometry.px_size = {spark.w, spark.h};
                    l.geometry.width = row.style.sparkline_width;
                    l.geometry.point_count =
                        static_cast<std::uint32_t>(row.raw.trend.size());
                    l.geometry.cap = 1;
                    l.geometry.dash = {0.0F, 0.0F};
                    l.geometry.curve_count = 0;
                    for (std::size_t i = 0; i < row.raw.trend.size(); ++i)
                        l.geometry.points[i] = {
                            static_cast<float>(i) /
                                static_cast<float>(row.raw.trend.size() - 1),
                            map_y(row.raw.trend[i])};
                    l.style.color = {row.raw.accent.r, row.raw.accent.g,
                                     row.raw.accent.b, 0.95F};
                    l.style.color_b = l.style.color;
                    l.effect.aa_width = 1.0F;
                    ctx.cmdBuilder->addInsteance(
                        shader_instance::assemble(l));
                }

                {
                    constexpr float dot = 7.0F;
                    const float end_y = map_y(row.raw.trend.back());
                    const rect_ui r{
                        spark.x + spark.w - dot * 0.5F,
                        spark.y + spark.h * end_y - dot * 0.5F, dot, dot};
                    shader_instance::ShapeLayers l{};
                    l.mvp.model = ui_dao::model_for(r, view);
                    l.geometry.px_size = {dot, dot};
                    l.geometry.radii_px = glm::vec4(dot * 0.5F);
                    l.effect.effects = shader_data::FX_FILL;
                    for (int i = 0; i < 4; ++i)
                        l.style.colors[i] = row.raw.accent;
                    ctx.cmdBuilder->addInsteance(
                        shader_instance::assemble(l));
                }
            }
        }

        inline process_recipe make_process_recipe(texture_ref avatar)
        {
            return process_recipe{
                column_meta{"PROCESS", "name"},
                percent_format{0},
                process_style{
                    text_style{17.0F, glm::vec4{0.95F, 0.97F, 1.0F, 1.0F}},
                    text_style{12.0F, glm::vec4{0.62F, 0.70F, 0.82F, 1.0F}},
                    avatar,
                    96.0F,
                    10.0F,
                    16.0F,
                    glm::vec4{0.105F, 0.130F, 0.175F, 1.0F},
                    glm::vec4{0.14F, 0.17F, 0.23F, 1.0F},
                    glm::vec4{0.17F, 0.21F, 0.29F, 1.0F},
                },
            };
        }

        inline resource_recipe make_resource_recipe()
        {
            return resource_recipe{
                column_meta{"RESOURCES", "label"},
                percent_format{0},
                resource_style{
                    text_style{12.0F, glm::vec4{0.64F, 0.72F, 0.84F, 1.0F}},
                    text_style{22.0F, glm::vec4{0.95F, 0.97F, 1.0F, 1.0F}},
                    text_style{11.0F, glm::vec4{0.74F, 0.80F, 0.90F, 1.0F}},
                    96.0F,
                    10.0F,
                    16.0F,
                    1.8F,
                    glm::vec4{0.105F, 0.130F, 0.175F, 1.0F},
                    glm::vec4{0.17F, 0.21F, 0.29F, 1.0F},
                },
            };
        }
    } // namespace column_probe

    auto make_table2()
    {
        using input::Trait_click;
        using input::Trait_double_click;
        using input::Trait_triple_click;
        using input::Trait_drag;
        using input::Trait_wheel;

        return make_aggregate<"table">(
            // widget part start
            // 输入只写 intent/spec/demo；render/hit 只读 frame。
            field<"owner">(static_cast<ui_new::Widget *>(nullptr)),
            field<"size_intent">(table_size_intent{}),
            field<"scroll_intent">(table_scroll_intent{}),
            field<"drag_intent">(table_drag_intent{}),
            method<"render">([](auto &&self, ui_new::ScreenWidget *screen,
                                ui_new::Widget *owner, render_context &ctx) {
                self.owner = owner;
                if (screen == nullptr || owner == nullptr || ctx.cmdBuilder == nullptr)
                    return;

                const auto [sw, sh] = screen->size();
                const ui_dao::view view{static_cast<float>(sw),
                                        static_cast<float>(sh)};
                const rect_ui panel{static_cast<float>(owner->offset.x),
                                    static_cast<float>(owner->offset.y),
                                    static_cast<float>(owner->size.width),
                                    static_cast<float>(owner->size.height)};
                ctx.cmdBuilder->addInsteance(ui_dao::sdf_shape(
                    panel, view, 12.0F, glm::vec4{0.10F, 0.12F, 0.16F, 1.0F}));

                // Raw fixture data: local to this render call.
                const column_probe::process_data process_raw{
                    std::array<column_probe::process_row, 5>{{
                        {"aurora-engine", "render / core", "GPU", 0.78F,
                         glm::vec4{0.32F, 0.82F, 0.52F, 1.0F}, true, false},
                        {"borealis-x", "ui / compositor", "CPU", 0.42F,
                         glm::vec4{0.98F, 0.68F, 0.28F, 1.0F}, false, true},
                        {"cinder-io", "io / scheduler", "IO", 0.91F,
                         glm::vec4{0.95F, 0.38F, 0.34F, 1.0F}, false, false},
                        {"dusk-text", "text / shaper", "TXT", 0.26F,
                         glm::vec4{0.34F, 0.62F, 0.96F, 1.0F}, false, false},
                        {"ember-core", "shader / lab", "FX", 0.63F,
                         glm::vec4{0.68F, 0.45F, 0.94F, 1.0F}, false, false},
                    }}};
                const column_probe::resource_data resource_raw{
                    std::array<column_probe::resource_row, 5>{{
                        {"CPU", 0.78F, "+4.2",
                         {0.42F, 0.55F, 0.49F, 0.63F, 0.60F, 0.71F, 0.68F,
                          0.78F},
                         glm::vec4{0.32F, 0.82F, 0.52F, 1.0F}, false},
                        {"GPU", 0.52F, "+1.8",
                         {0.38F, 0.45F, 0.50F, 0.44F, 0.56F, 0.50F, 0.57F,
                          0.52F},
                         glm::vec4{0.98F, 0.68F, 0.28F, 1.0F}, true},
                        {"IO", 0.31F, "-0.6",
                         {0.44F, 0.36F, 0.39F, 0.32F, 0.35F, 0.28F, 0.33F,
                          0.31F},
                         glm::vec4{0.34F, 0.62F, 0.96F, 1.0F}, false},
                        {"NET", 0.64F, "+2.4",
                         {0.51F, 0.54F, 0.58F, 0.55F, 0.62F, 0.60F, 0.66F,
                          0.64F},
                         glm::vec4{0.68F, 0.45F, 0.94F, 1.0F}, false},
                        {"MEM", 0.88F, "+0.9",
                         {0.78F, 0.80F, 0.82F, 0.79F, 0.84F, 0.86F, 0.85F,
                          0.88F},
                         glm::vec4{0.95F, 0.38F, 0.34F, 1.0F}, false},
                    }}};

                // Recipe = meta + format + cell style, including runtime textures.
                const auto process_recipe = column_probe::make_process_recipe(
                    column_probe::texture_ref{uiTextures().photo,
                                              uiTextures().sampler});
                const auto resource_recipe =
                    column_probe::make_resource_recipe();

                using process_column_t =
                    column_probe::layer_column<column_probe::process_data,
                                               column_probe::process_recipe>;
                using resource_column_t =
                    column_probe::layer_column<column_probe::resource_data,
                                               column_probe::resource_recipe>;
                const process_column_t process_column{
                    process_raw, process_recipe,
                    &column_probe::paint_process_column};
                const resource_column_t resource_column{
                    resource_raw, resource_recipe,
                    &column_probe::paint_resource_column};

                constexpr float margin = 24.0F;
                constexpr float gap = 20.0F;
                const float total_w =
                    std::min(panel.w - margin * 2.0F, 920.0F);
                const float column_w = (total_w - gap) * 0.5F;
                const float columns_top = panel.y + 92.0F;
                const float columns_h =
                    std::min(620.0F, panel.h -
                                         (columns_top - panel.y) - 24.0F);

                column_probe::emit_ascii(
                    "layer_column x2 / raw data + recipe composition",
                    panel.x + margin, panel.y + 30.0F, 20.0F,
                    glm::vec4{0.94F, 0.96F, 1.0F, 1.0F}, view, ctx);
                column_probe::emit_fitted(
                    "raw values are local to render; column_probe wraps raw + meta + format + style + texture",
                    panel.x + margin, panel.y + 51.0F, 11.5F,
                    panel.w - margin * 2.0F,
                    glm::vec4{0.62F, 0.70F, 0.80F, 1.0F}, view, ctx);
                column_probe::emit_fitted(
                    "left: process cards; right: resource sparkline cards; paint(layout) receives x,y,w,h",
                    panel.x + margin, panel.y + 68.0F, 10.5F,
                    panel.w - margin * 2.0F,
                    glm::vec4{0.47F, 0.55F, 0.67F, 1.0F}, view, ctx);

                const column_probe::column_layout left{
                    panel.x + margin, columns_top, column_w, columns_h};
                const column_probe::column_layout right{
                    panel.x + margin + column_w + gap, columns_top, column_w,
                    columns_h};
                process_column.paint(left, ctx, view);
                resource_column.paint(right, ctx, view);
            }),
            method<"tick">([](auto &&self, ui_new::ScreenWidget *screen,
                              ui_new::Widget *owner, render_context &ctx) {

            }),
            // widget part end

            // gpu callback start
            field<"hover_fn">(ProxyObject{}),
            method<"hover_protocol">([](auto &&self) consteval noexcept {
                using Self = std::remove_cvref_t<decltype(self)>;
                return static_cast<Protocol<Self> *>(nullptr);
            }),
            method<"hover_handler">([](auto &&self, hover_data r, InputCtx &input,
                                       ui_new::ScreenWidget *screen) noexcept {

            }),
            // gpu callback end

            // input part start
            // input 相关定义的数据段
            field<"arbiter">(intent::debug_arbiter<input::input_tree_path>{}),
            field<"input_state">(input_frame::event_context{}),
            field<"input_binding">(glfw_input_translation::scoped_binding{}),
            method<"input_event">([](auto &&self, auto e) noexcept {

            }),
            method<"on_click">([](auto &&self, const Trait_click::payload_t &e) noexcept {

            }),
            method<"on_double_click">(
                [](auto &&self, const Trait_double_click::payload_t &e) noexcept {

                }),
            method<"on_triple_click">(
                [](auto &&self, const Trait_triple_click::payload_t &e) noexcept {

                }),
            method<"on_drag">([](auto &&self, const Trait_drag::payload_t &e) noexcept {

            }),
            method<"on_hover">(
                [](auto &&self) noexcept { std::println("  >>> 悬停    进入窗口"); }),
            method<"on_wheel">([](auto &&self, const Trait_wheel::payload_t &e) noexcept {

            })
            // input part end
        );
    }

    auto makeTableRenderObject2()
    {
        return render::asRenderObject(make_table2());
    }

    // 两个 table 的屏幕占比：左 14/25 + 右 11/25。
    // 版面是宿主/输入的一部分；table 框架只拿 owner 的 size，不关心自己占多少。
    inline ui_new::ScreenWidget make_screen()
    {
        auto row = ui_new::Row("tables");
        row.mainAxisSize(ui_new::MainAxisSize::max);
        row.crossAxisAlignment(ui_new::CrossAxisAlignment::stretch);
        row.addChild(ui_new::Expanded("left").flex(2).child(
            ui_new::Container("panel0").renderObject(makeTableRenderObject())));
        row.addChild(ui_new::Expanded("right").flex(23).child(
            ui_new::Container("panel1").renderObject(makeTableRenderObject2())));
        return ui_new::ScreenWidget{ui_new::Size{WIDTH, HEIGHT},
                                    static_cast<std::unique_ptr<ui_new::Widget>>(row)};
    }

} // namespace table_ui

// Self-test for the layer/span data model using the real shader_instance layers.
// Known inputs:
//   * table layout + cell[row, column]
//   * layer array [cell][height] of real ShapeLayers/TexQuadLayers/PathStrokeLayers
//   * spans over flattened cell indices with multiple partial geometry/texture/
//     style/effect setters (CSS-like: a setter only claims its own fields)
// Output under test: explicit boundary metadata, equal-stack merge, active height.
// Then simulates makeTableRenderObject2's two-column card table: layout + raw
// matrix + style/draw injection -> layer set -> fixed batch order through
// command::record_builder. Stops before vkCmd replay / GPU device creation.
static int layer_span_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    struct cell_rect
    {
        float x{};
        float y{};
        float w{};
        float h{};
        bool operator==(const cell_rect &) const noexcept = default;
    };

    struct grid_layout
    {
        int rows{};
        int cols{};
        float cell_w{};
        float cell_h{};
        float gap{};

        [[nodiscard]] cell_rect cell(int row, int col) const noexcept
        {
            return {static_cast<float>(col) * (cell_w + gap),
                    static_cast<float>(row) * (cell_h + gap), cell_w, cell_h};
        }
    };

    constexpr std::size_t kRows = 3;
    constexpr std::size_t kCols = 2;
    constexpr std::size_t kCells = kRows * kCols;
    constexpr std::size_t kHeights = 3;
    const grid_layout layout{static_cast<int>(kRows), static_cast<int>(kCols),
                             100.0F, 40.0F, 4.0F};

    using shape_layer = shader_instance::ShapeLayers;
    using tex_layer = shader_instance::TexQuadLayers;
    using path_layer = shader_instance::PathStrokeLayers;
    using layer_variant = std::variant<shape_layer, tex_layer, path_layer>;
    using layer_stack = std::array<std::optional<layer_variant>, kHeights>;
    using layer_array = std::array<layer_stack, kCells>;
    layer_array cells{};

    check("layout: cell[row,column] is the built-in rect",
          layout.cell(0, 0) == cell_rect{0.0F, 0.0F, 100.0F, 40.0F} &&
              layout.cell(2, 1) == cell_rect{104.0F, 88.0F, 100.0F, 40.0F});

    const glm::vec4 fill_base{0.18F, 0.22F, 0.30F, 1.0F};
    const glm::vec4 fill_override{0.55F, 0.80F, 0.95F, 1.0F};
    const glm::vec4 border_base{1.0F, 1.0F, 1.0F, 0.08F};
    const glm::vec4 border_override{1.0F, 1.0F, 1.0F, 0.25F};

    shape_layer shape_base{};
    shape_base.geometry.radii_px = {4.0F, 4.0F, 4.0F, 4.0F};
    shape_base.geometry.border_px = 1.0F;
    for (auto &color : shape_base.style.colors)
        color = fill_base;
    shape_base.style.border_color = border_base;
    shape_base.effect.effects = shader_data::FX_FILL;

    for (std::size_t cell = 0; cell < kCells; ++cell)
    {
        const cell_rect slot =
            layout.cell(static_cast<int>(cell / kCols),
                        static_cast<int>(cell % kCols));
        shape_layer layer = shape_base;
        layer.geometry.px_size = {slot.w, slot.h}; // built-in cell size
        cells[cell][0] = layer_variant{layer};
    }

    tex_layer tex_base{};
    tex_base.geometry.px_size = {32.0F, 32.0F};
    tex_base.geometry.shape = {6.0F, 1.0F};
    tex_base.style.color = {1.0F, 1.0F, 1.0F, 1.0F};
    tex_base.texture.textureIndex = 7;
    tex_base.texture.samplerIndex = 3;
    tex_base.glyph.glyph_mode = 1;
    tex_base.glyph.px_range = 4.0F;
    tex_base.glyph.glyph_flags = 2U;

    path_layer path_base{};
    path_base.geometry.px_size = {80.0F, 20.0F};
    path_base.geometry.width = 1.5F;
    path_base.geometry.point_count = 2;
    path_base.geometry.points[0] = {0.0F, 0.5F};
    path_base.geometry.points[1] = {1.0F, 0.5F};
    path_base.style.color = {0.75F, 0.85F, 1.0F, 1.0F};
    path_base.style.color_b = path_base.style.color;
    path_base.effect.aa_width = 1.0F;

    std::vector<std::size_t> raw_boundaries{0, kCells};
    const auto mark_span = [&](std::size_t begin, std::size_t end) {
        raw_boundaries.push_back(begin);
        raw_boundaries.push_back(end);
    };
    const auto activate = [&](std::size_t height, std::size_t begin,
                              std::size_t end, const layer_variant &value) {
        mark_span(begin, end);
        for (std::size_t cell = begin; cell < end; ++cell)
            cells[cell][height] = value;
    };

    mark_span(0, kCells);
    activate(1, 1, kCells, layer_variant{tex_base});
    activate(2, 2, 4, layer_variant{path_base});

    // Each setter only claims its own fields; unset fields stay as the base layer.
    const auto set_shape_style = [&](layer_variant &value) {
        auto *layer = std::get_if<shape_layer>(&value);
        if (layer == nullptr)
            return;
        for (auto &color : layer->style.colors)
            color = fill_override;
        layer->style.border_color = border_override;
    };
    const auto set_shape_geometry = [](layer_variant &value) {
        auto *layer = std::get_if<shape_layer>(&value);
        if (layer == nullptr)
            return;
        layer->geometry.radii_px = {10.0F, 10.0F, 10.0F, 10.0F};
        layer->geometry.border_px = 2.0F;
    };
    const auto set_shape_effect = [](layer_variant &value) {
        auto *layer = std::get_if<shape_layer>(&value);
        if (layer == nullptr)
            return;
        layer->effect.effects |= shader_data::FX_BORDER | shader_data::FX_SHADOW;
        layer->effect.blur_px = 8.0F;
        layer->effect.spread = 0.95F;
        layer->style.shadow_color = {0.0F, 0.0F, 0.0F, 0.4F};
    };
    const auto set_tex_geometry = [](layer_variant &value) {
        auto *layer = std::get_if<tex_layer>(&value);
        if (layer == nullptr)
            return;
        layer->geometry.shape = {12.0F, 2.0F};
    };
    const auto set_tex_texture = [](layer_variant &value) {
        auto *layer = std::get_if<tex_layer>(&value);
        if (layer == nullptr)
            return;
        layer->texture.textureIndex = 9;
        layer->texture.samplerIndex = 4;
        layer->texture.uvTransform.scale = {0.5F, 0.5F};
        layer->texture.uvTransform.offset = {0.25F, 0.25F};
    };
    const auto set_tex_style = [](layer_variant &value) {
        auto *layer = std::get_if<tex_layer>(&value);
        if (layer == nullptr)
            return;
        layer->style.color = {0.8F, 0.9F, 1.0F, 1.0F};
        layer->style.opacity = 0.5F;
    };
    const auto set_path_geometry = [](layer_variant &value) {
        auto *layer = std::get_if<path_layer>(&value);
        if (layer == nullptr)
            return;
        layer->geometry.width = 3.0F;
        layer->geometry.point_count = 3;
        layer->geometry.points[0] = {0.1F, 0.5F};
        layer->geometry.points[1] = {0.5F, 0.2F};
        layer->geometry.points[2] = {0.9F, 0.5F};
    };
    const auto set_path_style = [](layer_variant &value) {
        auto *layer = std::get_if<path_layer>(&value);
        if (layer == nullptr)
            return;
        layer->style.color = {0.9F, 0.5F, 0.2F, 1.0F};
        layer->style.color_b = layer->style.color;
    };
    const auto set_path_effect = [](layer_variant &value) {
        auto *layer = std::get_if<path_layer>(&value);
        if (layer == nullptr)
            return;
        layer->effect.aa_width = 0.5F;
    };

    const auto for_span = [&](std::size_t height, std::size_t begin,
                              std::size_t end, auto &&setter) {
        mark_span(begin, end);
        for (std::size_t cell = begin; cell < end; ++cell)
            if (cells[cell][height].has_value())
                setter(*cells[cell][height]);
    };

    for_span(0, 1, kCells, set_shape_style);
    for_span(0, 2, 4, set_shape_geometry);
    for_span(0, 3, kCells, set_shape_effect);
    for_span(1, 1, 4, set_tex_geometry);
    for_span(1, 2, 5, set_tex_texture);
    for_span(1, 5, kCells, set_tex_texture);
    for_span(1, 3, kCells, set_tex_style);
    for_span(2, 2, 4, set_path_geometry);
    for_span(2, 2, 4, set_path_style);
    for_span(2, 2, 4, set_path_effect);

    std::sort(raw_boundaries.begin(), raw_boundaries.end());
    raw_boundaries.erase(
        std::unique(raw_boundaries.begin(), raw_boundaries.end()),
        raw_boundaries.end());
    check("input: explicit span boundaries",
          raw_boundaries == std::vector<std::size_t>{0, 1, 2, 3, 4, 5, 6});

    const auto shape_of = [&](std::size_t cell) -> const shape_layer & {
        return std::get<shape_layer>(*cells[cell][0]);
    };
    const auto tex_of = [&](std::size_t cell) -> const tex_layer & {
        return std::get<tex_layer>(*cells[cell][1]);
    };
    const auto path_of = [&](std::size_t cell) -> const path_layer & {
        return std::get<path_layer>(*cells[cell][2]);
    };

    const auto shape2 = shader_instance::assemble(shape_of(2));
    const auto shape3 = shader_instance::assemble(shape_of(3));
    const auto shape4 = shader_instance::assemble(shape_of(4));
    check("set: shape style and geometry coexist",
          shape2.colors[0] == fill_override &&
              shape2.border_color == border_override &&
              shape2.radii_px == glm::vec4{10.0F, 10.0F, 10.0F, 10.0F} &&
              shape2.border_px == 2.0F &&
              shape2.effects == shader_data::FX_FILL);
    check("set: effect setter preserves style and geometry",
          shape3.effects == (shader_data::FX_FILL | shader_data::FX_BORDER |
                             shader_data::FX_SHADOW) &&
              shape3.blur_px == 8.0F &&
              shape3.colors[0] == fill_override &&
              shape3.radii_px == glm::vec4{10.0F, 10.0F, 10.0F, 10.0F});
    check("set: style/effect do not clear base geometry",
          shape4.radii_px == glm::vec4{4.0F, 4.0F, 4.0F, 4.0F} &&
              shape4.border_px == 1.0F &&
              shape4.colors[0] == fill_override &&
              shape4.effects == (shader_data::FX_FILL | shader_data::FX_BORDER |
                                 shader_data::FX_SHADOW));

    const auto tex1 = shader_instance::assemble(tex_of(1));
    const auto tex3 = shader_instance::assemble(tex_of(3));
    const auto tex4 = shader_instance::assemble(tex_of(4));
    check("set: tex geometry setter preserves base texture",
          tex1.shape == glm::vec2{12.0F, 2.0F} &&
              tex1.textureIndex == 7 && tex1.opacity == 1.0F);
    check("set: tex geometry/texture/style/glyph coexist",
          tex3.shape == glm::vec2{12.0F, 2.0F} &&
              tex3.textureIndex == 9 && tex3.samplerIndex == 4 &&
              tex3.uvTransform.scale == glm::vec2{0.5F, 0.5F} &&
              tex3.opacity == 0.5F && tex3.glyph_mode == 1 &&
              tex3.px_range == 4.0F && tex3.glyph_flags == 2U);
    check("set: tex texture/style preserve base geometry",
          tex4.shape == glm::vec2{6.0F, 1.0F} &&
              tex4.textureIndex == 9 && tex4.opacity == 0.5F);

    const auto path2 = shader_instance::assemble(path_of(2));
    check("set: path geometry/style/effect coexist",
          path2.width == 3.0F && path2.point_count == 3 &&
              path2.aa_width == 0.5F &&
              path2.color == glm::vec4{0.9F, 0.5F, 0.2F, 1.0F} &&
              path2.points[2] == glm::vec2{0.9F, 0.5F});

    check("geometry: built-in cell size feeds the shape layer",
          shape4.px_size == glm::vec2{100.0F, 40.0F});
    check("geometry: cell slots stay distinct after merge candidate",
          !(layout.cell(2, 0) == layout.cell(2, 1)) &&
              layout.cell(2, 0).x == 0.0F && layout.cell(2, 1).x == 104.0F);

    std::array<int, kCells> active_counts{};
    std::array<int, kCells> top_heights{};
    top_heights.fill(-1);
    std::size_t layer_count = 0;
    for (std::size_t cell = 0; cell < kCells; ++cell)
        for (std::size_t height = 0; height < kHeights; ++height)
            if (cells[cell][height].has_value())
            {
                ++active_counts[cell];
                top_heights[cell] = static_cast<int>(height);
                ++layer_count;
            }
    check("usage: active heights per cell",
          active_counts == std::array<int, kCells>{1, 2, 3, 3, 2, 2});
    check("usage: top height per cell",
          top_heights == std::array<int, kCells>{0, 1, 2, 2, 1, 1});
    check("layer array: 6 shape + 5 tex + 2 path", layer_count == 13);

    const auto same_uv = [](const UvTransform &a, const UvTransform &b) {
        return a.scale == b.scale && a.offset == b.offset;
    };
    const auto same_shape = [](const shape_layer &a, const shape_layer &b) {
        if (a.geometry.px_size != b.geometry.px_size ||
            a.geometry.radii_px != b.geometry.radii_px ||
            a.geometry.border_px != b.geometry.border_px ||
            a.geometry.border_soft_px != b.geometry.border_soft_px ||
            a.geometry.arc != b.geometry.arc)
            return false;
        for (std::size_t i = 0; i < 4; ++i)
            if (a.style.colors[i] != b.style.colors[i])
                return false;
        return a.style.border_color == b.style.border_color &&
               a.style.shadow_color == b.style.shadow_color &&
               a.style.gradient == b.style.gradient &&
               a.effect.effects == b.effect.effects &&
               a.effect.shadow_offset_px == b.effect.shadow_offset_px &&
               a.effect.blur_px == b.effect.blur_px &&
               a.effect.spread == b.effect.spread &&
               a.effect.maskParams == b.effect.maskParams &&
               a.effect.maskFlags == b.effect.maskFlags;
    };
    const auto same_tex = [&](const tex_layer &a, const tex_layer &b) {
        return a.geometry.px_size == b.geometry.px_size &&
               a.geometry.shape == b.geometry.shape &&
               a.style.color == b.style.color &&
               a.style.opacity == b.style.opacity &&
               same_uv(a.texture.uvTransform, b.texture.uvTransform) &&
               a.texture.textureIndex == b.texture.textureIndex &&
               a.texture.samplerIndex == b.texture.samplerIndex &&
               same_uv(a.texture.maskUv, b.texture.maskUv) &&
               a.texture.maskTextureIndex == b.texture.maskTextureIndex &&
               a.texture.maskSamplerIndex == b.texture.maskSamplerIndex &&
               a.texture.maskFlags == b.texture.maskFlags &&
               a.texture.lod == b.texture.lod &&
               a.texture.lodMode == b.texture.lodMode &&
               a.texture.src_size == b.texture.src_size &&
               a.texture.border == b.texture.border &&
               a.glyph.glyph_mode == b.glyph.glyph_mode &&
               a.glyph.px_range == b.glyph.px_range &&
               a.glyph.glyph_flags == b.glyph.glyph_flags;
    };
    const auto same_path = [](const path_layer &a, const path_layer &b) {
        if (a.geometry.px_size != b.geometry.px_size ||
            a.geometry.width != b.geometry.width ||
            a.geometry.point_count != b.geometry.point_count ||
            a.geometry.cap != b.geometry.cap ||
            a.geometry.dash != b.geometry.dash ||
            a.geometry.curve_count != b.geometry.curve_count ||
            a.style.color != b.style.color ||
            a.style.color_b != b.style.color_b ||
            a.effect.aa_width != b.effect.aa_width)
            return false;
        for (std::size_t i = 0; i < shader_data::PATH_MAX_POINTS; ++i)
            if (a.geometry.points[i] != b.geometry.points[i])
                return false;
        for (std::size_t i = 0; i < 16; ++i)
            if (a.geometry.curve[i] != b.geometry.curve[i])
                return false;
        return true;
    };
    const auto same_layer = [&](const layer_variant &a,
                                const layer_variant &b) {
        if (a.index() != b.index())
            return false;
        if (const auto *sa = std::get_if<shape_layer>(&a))
            return same_shape(*sa, std::get<shape_layer>(b));
        if (const auto *ta = std::get_if<tex_layer>(&a))
            return same_tex(*ta, std::get<tex_layer>(b));
        return same_path(std::get<path_layer>(a), std::get<path_layer>(b));
    };
    const auto same_stack = [&](const layer_stack &a, const layer_stack &b) {
        for (std::size_t height = 0; height < kHeights; ++height)
        {
            if (a[height].has_value() != b[height].has_value())
                return false;
            if (a[height].has_value() && !same_layer(*a[height], *b[height]))
                return false;
        }
        return true;
    };

    bool interval_constant = true;
    for (std::size_t i = 0; i + 1 < raw_boundaries.size(); ++i)
    {
        const std::size_t begin = raw_boundaries[i];
        const std::size_t end = raw_boundaries[i + 1];
        for (std::size_t cell = begin + 1; cell < end; ++cell)
            interval_constant =
                interval_constant && same_stack(cells[begin], cells[cell]);
    }
    check("span: every boundary interval has one constant layer stack",
          interval_constant);
    check("merge: cells 4 and 5 share the real layer stack",
          same_stack(cells[4], cells[5]));

    struct span_run
    {
        std::size_t begin{};
        std::size_t end{};
        int min_active{};
        int max_active{};
        int top_height{};
    };
    std::vector<span_run> runs;
    std::size_t raw_segments = 0;
    for (std::size_t i = 0; i + 1 < raw_boundaries.size(); ++i)
    {
        const std::size_t begin = raw_boundaries[i];
        const std::size_t end = raw_boundaries[i + 1];
        if (begin == end)
            continue;
        ++raw_segments;
        span_run segment{};
        segment.begin = begin;
        segment.end = end;
        segment.min_active = active_counts[begin];
        segment.max_active = active_counts[begin];
        segment.top_height = top_heights[begin];
        for (std::size_t cell = begin + 1; cell < end; ++cell)
        {
            segment.min_active =
                std::min(segment.min_active, active_counts[cell]);
            segment.max_active =
                std::max(segment.max_active, active_counts[cell]);
            segment.top_height =
                std::max(segment.top_height, top_heights[cell]);
        }

        if (!runs.empty() &&
            same_stack(cells[runs.back().begin], cells[begin]))
        {
            runs.back().end = end;
            runs.back().min_active =
                std::min(runs.back().min_active, segment.min_active);
            runs.back().max_active =
                std::max(runs.back().max_active, segment.max_active);
            runs.back().top_height =
                std::max(runs.back().top_height, segment.top_height);
        }
        else
        {
            runs.push_back(segment);
        }
    }

    std::vector<std::size_t> merged_boundaries;
    merged_boundaries.reserve(runs.size() + 1);
    for (const span_run &run : runs)
        merged_boundaries.push_back(run.begin);
    merged_boundaries.push_back(kCells);

    check("span: explicit boundaries split the cells", raw_segments == 6);
    check("merge: adjacent equal stacks coalesce", runs.size() == 5);
    check("merge: boundary 5 disappears",
          std::find(raw_boundaries.begin(), raw_boundaries.end(), 5) !=
                  raw_boundaries.end() &&
              merged_boundaries ==
                  std::vector<std::size_t>{0, 1, 2, 3, 4, 6});
    check("merge: merged run keeps active-height metadata",
          runs.size() == 5 && runs.back().begin == 4 &&
              runs.back().end == 6 && runs.back().min_active == 2 &&
              runs.back().max_active == 2 && runs.back().top_height == 1);

    // ── Table render simulation: layout + raw matrix + style injection →
    //    submitted layer set → fixed batch order → command::record_builder. ──
    {
        struct cell_data
        {
            std::string_view label;
            int value{};
            bool selected{};
        };
        struct column_style
        {
            glm::vec4 background{};
            glm::vec4 border{};
            glm::vec4 text{};
            glm::vec4 accent{};
        };
        enum class phase : std::uint8_t
        {
            background,
            text,
            path
        };
        struct phase_span
        {
            phase role{};
            std::size_t column{};
            std::size_t begin_row{};
            std::size_t end_row{};
        };
        struct submitted_layer
        {
            phase role{};
            std::size_t row{};
            std::size_t column{};
            layer_variant layer{};
        };

        const grid_layout sim_layout{5, 2, 280.0F, 96.0F, 10.0F};
        const std::array<std::array<cell_data, 2>, 5> matrix{{
            {cell_data{"aurora-engine", 78, true},
             cell_data{"CPU", 78, false}},
            {cell_data{"borealis-x", 42, false},
             cell_data{"GPU", 52, true}},
            {cell_data{"cinder-io", 91, false},
             cell_data{"IO", 31, false}},
            {cell_data{"dusk-text", 26, false},
             cell_data{"NET", 64, false}},
            {cell_data{"ember-core", 63, false},
             cell_data{"MEM", 88, false}},
        }};
        const std::array<column_style, 2> styles{{
            {glm::vec4{0.105F, 0.130F, 0.175F, 1.0F},
             glm::vec4{1.0F, 1.0F, 1.0F, 0.08F},
             glm::vec4{0.95F, 0.97F, 1.0F, 1.0F},
             glm::vec4{0.32F, 0.82F, 0.52F, 1.0F}},
            {glm::vec4{0.078F, 0.092F, 0.125F, 1.0F},
             glm::vec4{1.0F, 1.0F, 1.0F, 0.07F},
             glm::vec4{0.95F, 0.97F, 1.0F, 1.0F},
             glm::vec4{0.98F, 0.68F, 0.28F, 1.0F}},
        }};
        check("table: cell[row,column] layout",
              sim_layout.cell(0, 0) ==
                      cell_rect{0.0F, 0.0F, 280.0F, 96.0F} &&
                  sim_layout.cell(4, 1) ==
                      cell_rect{290.0F, 424.0F, 280.0F, 96.0F});

        // Fixed table-specific draw plan. Spans are row ranges inside a column;
        // phase-major ordering batches backgrounds, then text, then paths.
        const std::array<phase_span, 6> plan{{
            {phase::background, 0, 0, 5},
            {phase::background, 1, 0, 5},
            {phase::text, 0, 0, 5},
            {phase::text, 1, 0, 5},
            {phase::path, 0, 0, 5},
            {phase::path, 1, 0, 5},
        }};

        const auto make_background =
            [](const cell_data &data, const column_style &style,
               const cell_rect &slot) {
                shape_layer layer{};
                layer.geometry.px_size = {slot.w, slot.h};
                layer.geometry.radii_px = {16.0F, 16.0F, 16.0F, 16.0F};
                layer.geometry.border_px = 1.0F;
                layer.geometry.border_soft_px = 0.8F;
                for (auto &color : layer.style.colors)
                    color = style.background;
                layer.style.border_color =
                    data.selected ? style.accent : style.border;
                layer.effect.effects =
                    shader_data::FX_FILL | shader_data::FX_BORDER;
                if (data.selected)
                {
                    layer.effect.effects |= shader_data::FX_SHADOW;
                    layer.effect.shadow_offset_px = {0.0F, 5.0F};
                    layer.effect.blur_px = 12.0F;
                    layer.effect.spread = 0.97F;
                    layer.style.shadow_color = {0.0F, 0.0F, 0.0F, 0.38F};
                }
                return layer;
            };
        const auto make_text =
            [](const cell_data &data, const column_style &style,
               const cell_rect &slot, bool value) {
                tex_layer layer{};
                if (value)
                {
                    layer.geometry.px_size = {72.0F, 28.0F};
                    layer.style.color = style.accent;
                }
                else
                {
                    layer.geometry.px_size = {
                        std::min(slot.w - 64.0F,
                                 static_cast<float>(data.label.size()) * 8.0F +
                                     16.0F),
                        18.0F};
                    layer.style.color = style.text;
                }
                layer.style.opacity = 1.0F;
                layer.texture.textureIndex = 0;
                layer.texture.samplerIndex = 0;
                layer.glyph.glyph_mode = 0;
                layer.glyph.px_range = 4.0F;
                layer.glyph.glyph_flags = 3U;
                return layer;
            };
        const auto make_path = [](const cell_data &data,
                                  const column_style &style,
                                  const cell_rect &slot) {
            path_layer layer{};
            layer.geometry.px_size = {slot.w - 32.0F, 24.0F};
            layer.geometry.width = 1.5F;
            layer.geometry.point_count = 3;
            layer.geometry.points[0] = {0.0F, 0.5F};
            layer.geometry.points[1] = {
                0.5F, 1.0F - static_cast<float>(data.value) / 100.0F};
            layer.geometry.points[2] = {1.0F, 0.5F};
            layer.style.color = style.accent;
            layer.style.color_b = style.accent;
            layer.effect.aa_width = 1.0F;
            return layer;
        };

        bool spans_valid = true;
        for (const phase_span &span : plan)
            spans_valid = spans_valid && span.begin_row < span.end_row &&
                          span.end_row <= 5 && span.column < 2;
        check("table: fixed spans cover all rows in both columns",
              spans_valid);

        std::vector<submitted_layer> layer_set;
        layer_set.reserve(40);
        for (const phase_span &span : plan)
        {
            const column_style &style = styles[span.column];
            for (std::size_t row = span.begin_row; row < span.end_row; ++row)
            {
                const cell_data &data = matrix[row][span.column];
                const cell_rect slot = sim_layout.cell(
                    static_cast<int>(row), static_cast<int>(span.column));
                switch (span.role)
                {
                case phase::background:
                    layer_set.push_back(
                        {phase::background, row, span.column,
                         layer_variant{
                             make_background(data, style, slot)}});
                    break;
                case phase::text:
                    layer_set.push_back(
                        {phase::text, row, span.column,
                         layer_variant{make_text(data, style, slot, false)}});
                    layer_set.push_back(
                        {phase::text, row, span.column,
                         layer_variant{make_text(data, style, slot, true)}});
                    break;
                case phase::path:
                    layer_set.push_back(
                        {phase::path, row, span.column,
                         layer_variant{make_path(data, style, slot)}});
                    break;
                }
            }
        }

        check("table: layer set has 10 background + 20 text + 10 path layers",
              layer_set.size() == 40);
        bool phase_order = true;
        for (std::size_t i = 1; i < layer_set.size(); ++i)
            phase_order = phase_order &&
                          static_cast<int>(layer_set[i - 1].role) <=
                              static_cast<int>(layer_set[i].role);
        check("table: fixed global phase order (background → text → path)",
              phase_order);

        bool cell_order = true;
        for (std::size_t row = 0; row < 5; ++row)
            for (std::size_t column = 0; column < 2; ++column)
            {
                std::size_t background_index = layer_set.size();
                std::size_t first_text_index = layer_set.size();
                std::size_t path_index = layer_set.size();
                for (std::size_t i = 0; i < layer_set.size(); ++i)
                {
                    if (layer_set[i].row != row ||
                        layer_set[i].column != column)
                        continue;
                    if (layer_set[i].role == phase::background &&
                        background_index == layer_set.size())
                        background_index = i;
                    if (layer_set[i].role == phase::text &&
                        first_text_index == layer_set.size())
                        first_text_index = i;
                    if (layer_set[i].role == phase::path &&
                        path_index == layer_set.size())
                        path_index = i;
                }
                cell_order =
                    cell_order && background_index < first_text_index &&
                    first_text_index < path_index &&
                    path_index < layer_set.size();
            }
        check("table: every cell paints button/card background before text",
              cell_order);

        std::array<int, 6> phase_counts{};
        for (const submitted_layer &item : layer_set)
            ++phase_counts[static_cast<std::size_t>(item.role) * 2 +
                           item.column];
        check("table: both columns feed all phases",
              phase_counts == std::array<int, 6>{5, 5, 10, 10, 5, 5});

        bool disjoint = true;
        for (std::size_t a = 0; a < 10; ++a)
            for (std::size_t b = a + 1; b < 10; ++b)
            {
                const cell_rect ra =
                    sim_layout.cell(static_cast<int>(a / 2),
                                    static_cast<int>(a % 2));
                const cell_rect rb =
                    sim_layout.cell(static_cast<int>(b / 2),
                                    static_cast<int>(b % 2));
                const bool overlap =
                    ra.x < rb.x + rb.w && rb.x < ra.x + ra.w &&
                    ra.y < rb.y + rb.h && rb.y < ra.y + ra.h;
                disjoint = disjoint && !overlap;
            }
        check("table: cell slots are disjoint for cross-cell reorder",
              disjoint);

        const shape_layer &selected_background =
            std::get<shape_layer>(layer_set[0].layer);
        const shape_layer &normal_background =
            std::get<shape_layer>(layer_set[5].layer);
        check("style: selected background declares shadow effect",
              (selected_background.effect.effects &
               shader_data::FX_SHADOW) != 0 &&
                  (normal_background.effect.effects &
                   shader_data::FX_SHADOW) == 0);

        command::record_builder builder{};
        builder.begin_rendering(command::rendering_info{});
        const auto pipeline = reinterpret_cast<VkPipeline>(
            static_cast<std::uintptr_t>(0x1000));
        const auto layout_handle = reinterpret_cast<VkPipelineLayout>(
            static_cast<std::uintptr_t>(0x2000));
        const auto descriptor_set = reinterpret_cast<VkDescriptorSet>(
            static_cast<std::uintptr_t>(0x3000));
        const VkViewport viewport{0.0F, 0.0F, 800.0F, 600.0F, 0.0F, 1.0F};
        const VkRect2D scissor{{0, 0}, {800, 600}};
        builder.setPipeline(pipeline);
        builder.setPipelineLayout(layout_handle);
        builder.setDescriptorSet(descriptor_set);
        builder.setViewport(viewport);
        builder.setScissor(scissor);
        builder.setCameraIndex(1);
        builder.setDynamicUI(true);
        builder.setMesh(kQuadMesh);
        for (const submitted_layer &item : layer_set)
            std::visit(
                [&](const auto &layer) {
                    builder.addInsteance(shader_instance::assemble(layer));
                },
                item.layer);
        builder.active_inter().trySubmit();
        builder.end_rendering();

        const auto scopes = builder.scopes_view();
        check("command: one rendering scope", scopes.size() == 1);
        if (!scopes.empty())
        {
            const auto &rec = builder.inters[scopes[0].inter];
            check("command: fixed three-batch command stream",
                  rec.commands.size() == 3 && rec.constants.size() == 3);
            if (rec.commands.size() == 3 && rec.constants.size() == 3)
            {
                check("command: batch sizes are background=10, text=20, path=10",
                      rec.commands[0].instanceCount == 10U &&
                          rec.commands[1].instanceCount == 20U &&
                          rec.commands[2].instanceCount == 10U);
                check("command: program order is Shape, TexQuad, PathStroke",
                      rec.constants[0].program ==
                              shader_data::program_value<shader_data::Shape>() &&
                          rec.constants[1].program ==
                              shader_data::program_value<shader_data::TexQuad>() &&
                          rec.constants[2].program ==
                              shader_data::program_value<
                                  shader_data::PathStroke>());
                check("command: every indirect command uses the quad mesh",
                      rec.commands[0].indexCount == kQuadMesh.indexCount &&
                          rec.commands[1].indexCount == kQuadMesh.indexCount &&
                          rec.commands[2].indexCount == kQuadMesh.indexCount);
            }
            check("command: one draw item contains three indirect commands",
                  rec.draws.size() == 1 &&
                      rec.draws[0].data_ranges.draw_count() == 3);
            if (!rec.draws.empty())
                check("command: fixed draw state is attached",
                      rec.draws[0].draw_state.valid() &&
                          rec.draws[0].draw_state.cameraIndex == 1 &&
                          rec.draws[0].draw_state.dynamic_ui);
            check("command: command data is committed",
                  rec.pendingData.empty() && rec.begin_info.has_value());
        }
    }

    if (fails != 0)
        std::println("[selftest] layer/span + table render: {} failed", fails);
    else
        std::println("[selftest] layer/span + table render: all passed");
    return fails;
}
// View-aware table plan. It is deliberately outside the self-tests:
// the plan is the route from view/window + layer cache to the command sink.
namespace table_view_plan
{
    enum class phase : std::uint8_t
    {
        background,
        text,
        path
    };

    using layer = std::variant<shader_instance::ShapeLayers,
                               shader_instance::TexQuadLayers,
                               shader_instance::PathStrokeLayers>;

    // Spans are in visible-row coordinates. The table plan is fixed, but the
    // view/window result clips it; raw storage indices never appear here.
    struct span
    {
        phase role{};
        std::size_t column{};
        std::size_t begin_row{};
        std::size_t end_row{};
    };

    struct entry
    {
        phase role{};
        std::size_t part{}; // 0 background, 1 label, 2 value, 3 path
        std::size_t column{};
        std::size_t visible_row{};
        std::uint32_t row_key{};
        const layer *source{};
    };

    struct result
    {
        std::vector<entry> entries;
        std::array<std::size_t, 3> type_counts{}; // Shape, TexQuad, PathStroke
    };

    template <class View, class Window, class ColumnVisible, class LayerLookup>
    result make_plan(const View &view, const Window &window,
                     std::span<const span> spans,
                     ColumnVisible &&column_visible, LayerLookup &&lookup)
    {
        result out{};
        const std::size_t window_rows =
            window.first >= view.size()
                ? 0
                : std::min(window.size(), view.size() - window.first);

        const auto emit_part = [&](const span &s, std::size_t row,
                                   std::size_t part) {
            const auto key = static_cast<std::uint32_t>(window.key(row));
            if (const layer *source = lookup(key, s.column, part))
            {
                out.entries.push_back(
                    {s.role, part, s.column, row, key, source});
                ++out.type_counts[static_cast<std::size_t>(s.role)];
            }
        };

        for (const span &s : spans)
        {
            if (!column_visible(s.column))
                continue;
            const std::size_t begin = std::min(s.begin_row, window_rows);
            const std::size_t end = std::min(s.end_row, window_rows);
            for (std::size_t row = begin; row < end; ++row)
            {
                switch (s.role)
                {
                case phase::background:
                    emit_part(s, row, 0);
                    break;
                case phase::text:
                    emit_part(s, row, 1);
                    emit_part(s, row, 2);
                    break;
                case phase::path:
                    emit_part(s, row, 3);
                    break;
                }
            }
        }
        return out;
    }
} // namespace table_view_plan

// ── View/plan experiment ─────────────────────────────────────────────────────
// Same table content as the render simulation, but the visible rows come from
// table_views + filter/sort/limit + range_window, and the plan is an independent
// function. Three layer-collection routes are compared:
//   precollect-all      : cache every physical row before the view is applied
//   collect-after-view  : cache the view rows (filter/sort/limit), before window
//   collect-after-window: cache only the window rows that the plan will submit
// Layer cache entries are view-independent configs; geometry and view-dependent
// row styling are applied when the plan result is emitted.
static int view_plan_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    using namespace mcs::vulkan::table;
    using namespace mcs::vulkan::table::ops_views;
    using Row = table_ui::backend_impl::row;
    using Status = table_ui::backend_impl::Status;
    using Kind = table_ui::backend_impl::Kind;
    namespace plan = table_view_plan;
    using phase = plan::phase;
    using layer = plan::layer;
    using shape_layer = shader_instance::ShapeLayers;
    using tex_layer = shader_instance::TexQuadLayers;
    using path_layer = shader_instance::PathStrokeLayers;

    struct cell_rect
    {
        float x{};
        float y{};
        float w{};
        float h{};
    };
    struct grid_layout
    {
        int rows{};
        int cols{};
        float cell_w{};
        float cell_h{};
        float gap{};

        [[nodiscard]] cell_rect cell(int row, int col) const noexcept
        {
            return {static_cast<float>(col) * (cell_w + gap),
                    static_cast<float>(row) * (cell_h + gap), cell_w, cell_h};
        }
    };

    const grid_layout layout{5, 2, 280.0F, 96.0F, 10.0F};
    constexpr std::size_t kRows = 12;

    soa_table<Row> storage;
    storage.reserve(kRows);
    for (std::size_t i = 0; i < kRows; ++i)
    {
        Row row{};
        row.id = static_cast<std::int64_t>(i);
        row.name = std::format("row-{:02}", i);
        row.status = (i % 2 == 0) ? Status::ready : Status::busy;
        row.size_bytes = static_cast<std::int64_t>(i) * 1000;
        row.modified_at = "2026-12-19T00:00:00Z";
        row.kind = (i % 2 == 1) ? Kind::png : Kind::gltf;
        row.path = std::format("/row/{:02}", i);
        storage.push_back(std::move(row));
    }
    check("views: raw table has 12 rows", storage.size() == kRows);

    const auto &names = storage.template column<1>();
    const auto &sizes = storage.template column<3>();

    const std::array<glm::vec4, 2> backgrounds{{
        {0.105F, 0.130F, 0.175F, 1.0F},
        {0.078F, 0.092F, 0.125F, 1.0F},
    }};
    const std::array<glm::vec4, 2> accents{{
        {0.32F, 0.82F, 0.52F, 1.0F},
        {0.98F, 0.68F, 0.28F, 1.0F},
    }};
    const glm::vec4 text_color{0.95F, 0.97F, 1.0F, 1.0F};
    const glm::vec4 border_color{1.0F, 1.0F, 1.0F, 0.08F};
    const glm::vec4 stripe_delta{0.06F, 0.06F, 0.06F, 0.0F};

    struct cache_cell
    {
        std::array<std::optional<layer>, 4> layers{};
    };
    struct layer_cache
    {
        std::array<std::vector<cache_cell>, 2> columns;
        std::size_t collected{};

        [[nodiscard]] const layer *find(std::uint32_t key,
                                        std::size_t column,
                                        std::size_t part) const
        {
            if (column >= columns.size() || key >= columns[column].size())
                return nullptr;
            const auto &slot = columns[column][key].layers[part];
            return slot ? &*slot : nullptr;
        }
    };

    const auto make_cache_cell = [&](std::uint32_t key,
                                     std::size_t column) {
        cache_cell cell{};

        shape_layer background{};
        background.geometry.radii_px = {16.0F, 16.0F, 16.0F, 16.0F};
        background.geometry.border_px = 1.0F;
        background.geometry.border_soft_px = 0.8F;
        for (auto &color : background.style.colors)
            color = backgrounds[column];
        background.style.border_color = border_color;
        background.effect.effects =
            shader_data::FX_FILL | shader_data::FX_BORDER;

        tex_layer label{};
        label.style.color = text_color;
        label.texture.textureIndex = 0;
        label.texture.samplerIndex = 0;
        label.glyph.glyph_mode = 0;
        label.glyph.px_range = 4.0F;
        label.glyph.glyph_flags = 3U;

        tex_layer value = label;
        value.style.color = accents[column];

        path_layer path{};
        path.geometry.width = 1.5F;
        path.geometry.point_count = 3;
        path.geometry.points[0] = {0.0F, 0.5F};
        const float v =
            static_cast<float>((sizes[key] / 1000) % 12) / 11.0F;
        path.geometry.points[1] = {0.5F, 1.0F - v};
        path.geometry.points[2] = {1.0F, 0.5F};
        path.style.color = accents[column];
        path.style.color_b = accents[column];
        path.effect.aa_width = 1.0F;

        cell.layers[0] = layer{background};
        cell.layers[1] = layer{label};
        cell.layers[2] = layer{value};
        cell.layers[3] = layer{path};
        return cell;
    };

    const auto make_cache = [&]() {
        layer_cache cache{};
        for (auto &column : cache.columns)
            column.resize(kRows);
        return cache;
    };
    const auto collect_all = [&]() {
        layer_cache cache = make_cache();
        for (std::size_t column = 0; column < 2; ++column)
            for (std::uint32_t key = 0; key < kRows; ++key)
            {
                cache.columns[column][key] = make_cache_cell(key, column);
                cache.collected += 4;
            }
        return cache;
    };
    const auto collect_view = [&](const auto &view,
                                  const std::array<bool, 2> &columns) {
        layer_cache cache = make_cache();
        for (std::size_t column = 0; column < 2; ++column)
            if (columns[column])
                for (std::size_t i = 0; i < view.size(); ++i)
                {
                    const auto key = view.key(i);
                    cache.columns[column][key] = make_cache_cell(key, column);
                    cache.collected += 4;
                }
        return cache;
    };
    const auto collect_window = [&](const auto &window,
                                    const std::array<bool, 2> &columns) {
        layer_cache cache = make_cache();
        for (std::size_t column = 0; column < 2; ++column)
            if (columns[column])
                for (std::size_t i = 0; i < window.size(); ++i)
                {
                    const auto key = window.key(i);
                    cache.columns[column][key] = make_cache_cell(key, column);
                    cache.collected += 4;
                }
        return cache;
    };

    const std::array<plan::span, 6> plan_spans{{
        {phase::background, 0, 0, 5},
        {phase::background, 1, 0, 5},
        {phase::text, 0, 0, 5},
        {phase::text, 1, 0, 5},
        {phase::path, 0, 0, 5},
        {phase::path, 1, 0, 5},
    }};

    const auto build_plan = [&](const auto &view, const auto &window,
                                const std::array<bool, 2> &columns,
                                const layer_cache &cache) {
        return plan::make_plan(
            view, window, plan_spans,
            [&](std::size_t column) { return columns[column]; },
            [&](std::uint32_t key, std::size_t column, std::size_t part) {
                return cache.find(key, column, part);
            });
    };

    struct entry_meta
    {
        std::uint32_t row_key{};
        std::size_t column{};
        std::size_t part{};
        std::size_t visible_row{};
        bool operator==(const entry_meta &) const noexcept = default;
    };
    const auto meta_of = [](const plan::result &result) {
        std::vector<entry_meta> out;
        out.reserve(result.entries.size());
        for (const plan::entry &entry : result.entries)
            out.push_back({entry.row_key, entry.column, entry.part,
                           entry.visible_row});
        return out;
    };

    const auto emit_layers = [&](const plan::result &result) {
        std::vector<layer> out;
        out.reserve(result.entries.size());
        for (const plan::entry &entry : result.entries)
        {
            layer current = *entry.source;
            const cell_rect slot = layout.cell(
                static_cast<int>(entry.visible_row),
                static_cast<int>(entry.column));
            std::visit(
                [&](auto &typed) {
                    using T = std::decay_t<decltype(typed)>;
                    if constexpr (std::is_same_v<T, shape_layer>)
                    {
                        typed.geometry.px_size = {slot.w, slot.h};
                        if (entry.part == 0 &&
                            (entry.visible_row % 2U) == 1U)
                            for (auto &color : typed.style.colors)
                                color = backgrounds[entry.column] +
                                        stripe_delta;
                    }
                    else if constexpr (std::is_same_v<T, tex_layer>)
                    {
                        typed.geometry.px_size =
                            entry.part == 1
                                ? glm::vec2{
                                      std::min(slot.w - 64.0F,
                                               static_cast<float>(
                                                   names[entry.row_key].size()) *
                                                       8.0F +
                                                   16.0F),
                                      18.0F}
                                : glm::vec2{72.0F, 28.0F};
                    }
                    else
                    {
                        typed.geometry.px_size = {slot.w - 32.0F, 24.0F};
                    }
                },
                current);
            out.push_back(std::move(current));
        }
        return out;
    };

    struct case_result
    {
        std::array<std::size_t, 3> counts{};
        std::size_t used{};
        std::vector<entry_meta> entries;
        std::vector<layer> emitted;
    };

    const auto run_case = [&](std::string_view name, const auto &view,
                              const auto &window,
                              const std::array<bool, 2> &columns,
                              std::array<std::size_t, 3> expected_counts,
                              std::array<std::size_t, 3> expected_collected,
                              std::size_t expected_used) -> case_result {
        layer_cache cache_all = collect_all();
        layer_cache cache_view = collect_view(view, columns);
        layer_cache cache_window = collect_window(window, columns);

        const plan::result plan_all =
            build_plan(view, window, columns, cache_all);
        const plan::result plan_view =
            build_plan(view, window, columns, cache_view);
        const plan::result plan_window =
            build_plan(view, window, columns, cache_window);

        const std::vector<entry_meta> sig_all = meta_of(plan_all);
        const std::vector<entry_meta> sig_view = meta_of(plan_view);
        const std::vector<entry_meta> sig_window = meta_of(plan_window);
        check(std::format("view-plan {}: all collection routes agree", name),
              sig_all == sig_view && sig_view == sig_window);
        check(std::format("view-plan {}: used layer counts", name),
              plan_window.type_counts == expected_counts &&
                  plan_window.entries.size() == expected_used);
        check(std::format("view-plan {}: collection costs", name),
              cache_all.collected == expected_collected[0] &&
                  cache_view.collected == expected_collected[1] &&
                  cache_window.collected == expected_collected[2]);

        const std::size_t visible_columns =
            static_cast<std::size_t>(columns[0]) +
            static_cast<std::size_t>(columns[1]);
        std::println(
            "[view-plan] {}: raw={} view={} window={} columns={} | "
            "collected(all/view/window)={}/{}/{} used={} | "
            "types(shape/tex/path)={}/{}/{}",
            name, kRows, view.size(), window.size(), visible_columns,
            cache_all.collected, cache_view.collected,
            cache_window.collected, plan_window.entries.size(),
            plan_window.type_counts[0], plan_window.type_counts[1],
            plan_window.type_counts[2]);

        std::vector<layer> emitted = emit_layers(plan_window);
        check(std::format("view-plan {}: emitted layer count", name),
              emitted.size() == plan_window.entries.size());

        case_result out{};
        out.counts = plan_window.type_counts;
        out.used = plan_window.entries.size();
        out.entries = meta_of(plan_window);
        out.emitted = std::move(emitted);
        return out;
    };

    // ── View scenarios from the real table_views type ────────────────────
    table_views<Row> view_all{storage};
    table_ui::range_window<table_views<Row>> window_all{&view_all, 0, 5};
    const std::array<bool, 2> columns_all{true, true};
    check("views: all rows plus window [0,5)",
          view_all.size() == 12 && window_all.size() == 5 &&
              window_all.key(0) == 0 && window_all.key(4) == 4);

    table_views<Row> view_filtered{storage};
    {
        filter_eq<"status", Status> ready{Status::ready};
        sort_by<"size_bytes"> desc{false};
        limit page{0, 4};
        run_views(view_filtered, ready, desc, page);
    }
    table_ui::range_window<table_views<Row>> window_filtered{
        &view_filtered, 0, 4};
    const std::array<bool, 2> columns_filtered{true, true};
    check("views: filter ready + size desc + limit 4",
          view_filtered.index() ==
                  std::vector<std::uint32_t>{10, 8, 6, 4} &&
              window_filtered.size() == 4);

    table_views<Row> view_kind{storage};
    {
        filter_eq<"kind", Kind> png{Kind::png};
        sort_by<"name"> asc{true};
        limit page{0, 3};
        run_views(view_kind, png, asc, page);
    }
    table_ui::range_window<table_views<Row>> window_kind{&view_kind, 0, 2};
    const std::array<bool, 2> columns_kind{true, false};
    check("views: filter png + name asc + limit 3 + one visible column",
          view_kind.index() == std::vector<std::uint32_t>{1, 3, 5} &&
              window_kind.size() == 2 && window_kind.key(1) == 3 &&
              !columns_kind[1]);

    const case_result all = run_case(
        "all", view_all, window_all, columns_all, {10, 20, 10},
        {96, 96, 40}, 40);
    const case_result filtered = run_case(
        "filter+sort+limit", view_filtered, window_filtered, columns_filtered,
        {8, 16, 8}, {96, 32, 32}, 32);
    const case_result kind = run_case(
        "filter+sort+limit+column-subset", view_kind, window_kind, columns_kind,
        {2, 4, 2}, {96, 12, 8}, 8);

    // Same physical row (key 4) is visible row 4 in "all" and visible row 3 in
    // "filter+sort+limit". The row stripe is view-dependent, so the emitted
    // background layer for that key must change even though the cache entry is
    // shared.
    const auto find_background = [](const case_result &result,
                                    std::uint32_t key)
        -> std::optional<std::size_t> {
        for (std::size_t i = 0; i < result.entries.size(); ++i)
            if (result.entries[i].row_key == key &&
                result.entries[i].column == 0 &&
                result.entries[i].part == 0)
                return i;
        return std::nullopt;
    };
    const auto all_bg = find_background(all, 4);
    const auto filtered_bg = find_background(filtered, 4);
    check("views: key 4 changes visible-row parity",
          all_bg.has_value() && filtered_bg.has_value() &&
              all.entries[*all_bg].visible_row == 4 &&
              filtered.entries[*filtered_bg].visible_row == 3);
    if (all_bg.has_value() && filtered_bg.has_value())
    {
        const auto &all_layer = std::get<shape_layer>(all.emitted[*all_bg]);
        const auto &filtered_layer =
            std::get<shape_layer>(filtered.emitted[*filtered_bg]);
        check("views: same cached row emits different final background layer",
              all_layer.style.colors[0] != filtered_layer.style.colors[0] &&
                  all_layer.style.colors[0] == backgrounds[0] &&
                  filtered_layer.style.colors[0] ==
                      backgrounds[0] + stripe_delta);
    }

    // Endpoint for the filtered case: plan + views → command::record_builder.
    // Batch sizes must equal the plan's type counts, not the raw/cache counts.
    command::record_builder builder{};
    builder.begin_rendering(command::rendering_info{});
    const auto pipeline = reinterpret_cast<VkPipeline>(
        static_cast<std::uintptr_t>(0x1000));
    const auto layout_handle = reinterpret_cast<VkPipelineLayout>(
        static_cast<std::uintptr_t>(0x2000));
    const auto descriptor_set = reinterpret_cast<VkDescriptorSet>(
        static_cast<std::uintptr_t>(0x3000));
    const VkViewport viewport{0.0F, 0.0F, 800.0F, 600.0F, 0.0F, 1.0F};
    const VkRect2D scissor{{0, 0}, {800, 600}};
    builder.setPipeline(pipeline);
    builder.setPipelineLayout(layout_handle);
    builder.setDescriptorSet(descriptor_set);
    builder.setViewport(viewport);
    builder.setScissor(scissor);
    builder.setCameraIndex(1);
    builder.setDynamicUI(true);
    builder.setMesh(kQuadMesh);
    for (const layer &item : filtered.emitted)
        std::visit(
            [&](const auto &typed) {
                builder.addInsteance(shader_instance::assemble(typed));
            },
            item);
    builder.active_inter().trySubmit();
    builder.end_rendering();

    const auto scopes = builder.scopes_view();
    check("view-plan endpoint: one scope", scopes.size() == 1);
    if (!scopes.empty())
    {
        const auto &rec = builder.inters[scopes[0].inter];
        check("view-plan endpoint: three plan batches",
              rec.commands.size() == 3 && rec.constants.size() == 3);
        if (rec.commands.size() == 3 && rec.constants.size() == 3)
        {
            check("view-plan endpoint: batch sizes follow view+plan",
                  rec.commands[0].instanceCount == filtered.counts[0] &&
                      rec.commands[1].instanceCount == filtered.counts[1] &&
                      rec.commands[2].instanceCount == filtered.counts[2]);
            check("view-plan endpoint: program order follows plan phases",
                  rec.constants[0].program ==
                          shader_data::program_value<shader_data::Shape>() &&
                      rec.constants[1].program ==
                          shader_data::program_value<shader_data::TexQuad>() &&
                      rec.constants[2].program ==
                          shader_data::program_value<
                              shader_data::PathStroke>());
        }
        check("view-plan endpoint: fixed draw state",
              rec.draws.size() == 1 && rec.draws[0].draw_state.valid() &&
                  rec.draws[0].draw_state.cameraIndex == 1 &&
                  rec.draws[0].draw_state.dynamic_ui);
        check("view-plan endpoint: command data committed",
              rec.pendingData.empty() && rec.begin_info.has_value());
    }
    check("view-plan: used layers are far below precollect-all for small windows",
          all.used == 40 && filtered.used == 32 && kind.used == 8);

    if (fails != 0)
        std::println("[selftest] view plan: {} failed", fails);
    else
        std::println("[selftest] view plan: all passed");
    return fails;
}

// ── Runtime layer selector / modifier experiment ────────────────────────────
// The plan answers "which layer at which column/cell/layout". This namespace
// answers "which of those layers does a string key select, and how is its typed
// payload modified?". The selector sees only row/column keys, named cell sets,
// named textures and named components. It never sees the row type.
//
// Shape of a key:
//     table:<column>:<cell-set-or-/id>:<component>
// Examples:
//     table:process:selected:background
//     table:process:all:label
//     table:process:#4:background
//
// Column metadata is an Impl-style named aggregate (the named-field
// counterpart of a tuple). The table keeps it behind an erased column handle:
//      (column) -> void* -> typed handle at the use site
// The typed use sites are the static thunks below. Rules are deferred: they are
// registered early and applied after the view/window/layout plan is concrete.
namespace layer_selector_probe
{
    using shape_layer = shader_instance::ShapeLayers;
    using tex_layer = shader_instance::TexQuadLayers;
    using path_layer = shader_instance::PathStrokeLayers;
    using layer_variant = table_view_plan::layer;

    struct cell_rect
    {
        float x{};
        float y{};
        float w{};
        float h{};
    };

    struct cell_ref
    {
        std::size_t visible_row{};
        std::uint32_t row_key{};
        std::size_t column{};
    };

    struct placement
    {
        cell_ref cell{};
        cell_rect slot{};
    };

    struct cell_context
    {
        placement place{};
        std::function_ref<std::uint32_t(std::string_view)> texture_by_name;
    };

    // These types live outside the column classes because GCC needs their
    // default member initializers before the enclosing class is complete when
    // they are used in the metadata type expression. The columns still expose
    // them by name as sets_type/textures_type.
    struct process_sets_type
    {
        std::vector<std::uint32_t> selected{};
    };

    struct process_textures_type
    {
        std::uint32_t avatar{7};
        std::uint32_t glyph{0};
    };

    struct resource_sets_type
    {
        std::vector<std::uint32_t> selected{};
    };

    struct resource_textures_type
    {
        std::uint32_t spark{3};
        std::uint32_t glyph{0};
    };

    struct process_column
    {
        static constexpr std::string_view name{"process"};

        using sets_type = process_sets_type;
        using textures_type = process_textures_type;

        // Named metadata: sets and textures live together and are read by name.
        using metadata_type = decltype(make_aggregate<"process_metadata">(
            field<"sets">(sets_type{}), field<"textures">(textures_type{})));
        metadata_type meta{};

        [[nodiscard]] std::uint32_t cell_key(const cell_ref &cell) const noexcept
        {
            return cell.row_key;
        }

        [[nodiscard]] bool in_set(std::string_view set,
                                  const cell_ref &cell) const noexcept
        {
            if (set == "all")
                return true;
            if (set == "selected")
                return std::find(meta.sets.selected.begin(),
                                 meta.sets.selected.end(),
                                 cell.row_key) != meta.sets.selected.end();
            if (set == "odd")
                return (cell.visible_row % 2U) != 0U;
            if (set == "even")
                return (cell.visible_row % 2U) == 0U;
            return false;
        }

        [[nodiscard]] std::uint32_t texture(std::string_view name) const noexcept
        {
            if (name == "avatar")
                return meta.textures.avatar;
            if (name == "glyph")
                return meta.textures.glyph;
            return 0;
        }

        [[nodiscard]] std::optional<std::size_t>
        component_part(std::string_view component) const noexcept
        {
            if (component == "background")
                return 0;
            if (component == "label")
                return 1;
            if (component == "value")
                return 2;
            if (component == "path")
                return 3;
            return std::nullopt;
        }
    };

    struct resource_column
    {
        static constexpr std::string_view name{"resources"};

        using sets_type = resource_sets_type;
        using textures_type = resource_textures_type;

        using metadata_type = decltype(make_aggregate<"resources_metadata">(
            field<"sets">(sets_type{}), field<"textures">(textures_type{})));
        metadata_type meta{};

        [[nodiscard]] std::uint32_t cell_key(const cell_ref &cell) const noexcept
        {
            return cell.row_key;
        }

        [[nodiscard]] bool in_set(std::string_view set,
                                  const cell_ref &cell) const noexcept
        {
            if (set == "all")
                return true;
            if (set == "selected")
                return std::find(meta.sets.selected.begin(),
                                 meta.sets.selected.end(),
                                 cell.row_key) != meta.sets.selected.end();
            if (set == "odd")
                return (cell.visible_row % 2U) != 0U;
            if (set == "even")
                return (cell.visible_row % 2U) == 0U;
            return false;
        }

        [[nodiscard]] std::uint32_t texture(std::string_view name) const noexcept
        {
            if (name == "spark")
                return meta.textures.spark;
            if (name == "glyph")
                return meta.textures.glyph;
            return 0;
        }

        [[nodiscard]] std::optional<std::size_t>
        component_part(std::string_view component) const noexcept
        {
            if (component == "background")
                return 0;
            if (component == "label")
                return 1;
            if (component == "value")
                return 2;
            if (component == "path")
                return 3;
            return std::nullopt;
        }
    };

    // The table-side view of a column. Every operation is type-erased; the
    // concrete column type only appears inside the thunks.
    struct column_binding
    {
        std::string_view name{};
        void *handle{};
        std::uint32_t (*cell_key)(void *, const cell_ref &){};
        bool (*in_set)(void *, std::string_view, const cell_ref &){};
        std::uint32_t (*texture)(void *, std::string_view){};
        std::optional<std::size_t> (*component_part)(void *, std::string_view){};
    };

    template <class Column>
    std::uint32_t cell_key_thunk(void *handle, const cell_ref &cell)
    {
        return static_cast<Column *>(handle)->cell_key(cell);
    }

    template <class Column>
    bool in_set_thunk(void *handle, std::string_view set, const cell_ref &cell)
    {
        return static_cast<Column *>(handle)->in_set(set, cell);
    }

    template <class Column>
    std::uint32_t texture_thunk(void *handle, std::string_view name)
    {
        return static_cast<Column *>(handle)->texture(name);
    }

    template <class Column>
    std::optional<std::size_t> component_part_thunk(void *handle,
                                                    std::string_view component)
    {
        return static_cast<Column *>(handle)->component_part(component);
    }

    template <class Column>
    [[nodiscard]] void *erase_column(Column &column) noexcept
    {
        return static_cast<void *>(&column);
    }

    template <class Column>
    column_binding bind_column(Column &column)
    {
        return {.name = Column::name,
                .handle = erase_column(column),
                .cell_key = &cell_key_thunk<Column>,
                .in_set = &in_set_thunk<Column>,
                .texture = &texture_thunk<Column>,
                .component_part = &component_part_thunk<Column>};
    }

    static_assert(
        std::is_same_v<std::remove_cvref_t<decltype(column_binding::handle)>, void *>);
    static_assert(std::is_same_v<
                  std::remove_cvref_t<decltype(cell_context::texture_by_name)>,
                  std::function_ref<std::uint32_t(std::string_view)>>);

    struct plan_entry
    {
        std::size_t column{};
        std::size_t visible_row{};
        std::uint32_t row_key{};
        std::size_t part{};
    };

    struct planned_cell
    {
        plan_entry entry{};
        layer_variant layer{};
        placement place{};
    };

    struct modifier_rule
    {
        std::string key{};
        std::string column{};
        std::size_t column_index{};
        std::string cell_selector{};
        std::string component{};
        std::size_t part{};
        std::optional<std::uint32_t> direct_key{};
        int specificity{};
        int order{};
        void *state{};
        void (*apply)(void *, void *, const cell_context &){};
    };

    struct key_parts
    {
        std::string column{};
        std::string cell_selector{};
        std::string component{};
    };

    [[nodiscard]] std::optional<key_parts> parse_key(std::string_view key)
    {
        std::array<std::string_view, 4> split{};
        std::size_t count = 0;
        std::size_t start = 0;
        for (std::size_t i = 0; i <= key.size(); ++i)
        {
            if (i == key.size() || key[i] == ':')
            {
                if (count >= split.size())
                    return std::nullopt;
                split[count++] = key.substr(start, i - start);
                start = i + 1;
            }
        }
        if (count != 4 || split[0] != "table" || split[1].empty() ||
            split[2].empty() || split[3].empty())
            return std::nullopt;
        return key_parts{std::string{split[1]}, std::string{split[2]},
                         std::string{split[3]}};
    }

    [[nodiscard]] std::optional<std::uint32_t>
    parse_direct_key(std::string_view text)
    {
        if (!text.starts_with('#') || text.size() < 2)
            return std::nullopt;
        std::uint32_t value = 0;
        for (const char c : text.substr(1))
        {
            if (c < '0' || c > '9')
                return std::nullopt;
            value = value * 10U + static_cast<std::uint32_t>(c - '0');
        }
        return value;
    }

    class selector_engine
    {
      public:
        std::vector<column_binding> columns{};
        std::vector<modifier_rule> rules{};
        int next_order{};

        [[nodiscard]] std::optional<std::size_t>
        find_column(std::string_view name) const
        {
            for (std::size_t i = 0; i < columns.size(); ++i)
            {
                if (columns[i].name == name)
                    return i;
            }
            return std::nullopt;
        }

        bool add_rule(std::string_view key, void *state,
                      void (*apply)(void *, void *, const cell_context &))
        {
            if (apply == nullptr)
                return false;
            const auto parsed = parse_key(key);
            if (!parsed)
                return false;
            const auto column_index = find_column(parsed->column);
            if (!column_index)
                return false;
            const column_binding &column = columns[*column_index];
            const auto part =
                column.component_part(column.handle, parsed->component);
            if (!part)
                return false;

            std::optional<std::uint32_t> direct{};
            int specificity = 1;
            if (parsed->cell_selector.starts_with('#'))
            {
                direct = parse_direct_key(parsed->cell_selector);
                if (!direct)
                    return false;
                specificity = 2;
            }
            else if (parsed->cell_selector == "all")
            {
                specificity = 0;
            }
            else if (parsed->cell_selector != "selected" &&
                     parsed->cell_selector != "odd" &&
                     parsed->cell_selector != "even")
            {
                // The named sets in this experiment are explicit column
                // vocabulary. A production table can replace this with a
                // named-set lookup thunk in column_binding.
                return false;
            }

            rules.push_back(modifier_rule{
                .key = std::string{key},
                .column = parsed->column,
                .column_index = *column_index,
                .cell_selector = parsed->cell_selector,
                .component = parsed->component,
                .part = *part,
                .direct_key = direct,
                .specificity = specificity,
                .order = next_order++,
                .state = state,
                .apply = apply,
            });
            return true;
        }

        static void *layer_of_part(layer_variant &layer, std::size_t part)
        {
            if (part == 0)
                return &std::get<shape_layer>(layer);
            if (part == 1 || part == 2)
                return &std::get<tex_layer>(layer);
            return &std::get<path_layer>(layer);
        }

        std::size_t apply(std::vector<planned_cell> &cells)
        {
            std::stable_sort(
                rules.begin(), rules.end(),
                [](const modifier_rule &lhs, const modifier_rule &rhs) {
                    if (lhs.specificity != rhs.specificity)
                        return lhs.specificity < rhs.specificity;
                    return lhs.order < rhs.order;
                });

            std::size_t hits = 0;
            for (const modifier_rule &rule : rules)
            {
                const column_binding &column = columns[rule.column_index];
                for (planned_cell &planned : cells)
                {
                    if (planned.entry.column != rule.column_index ||
                        planned.entry.part != rule.part)
                        continue;

                    const cell_ref cell{
                        .visible_row = planned.entry.visible_row,
                        .row_key = planned.entry.row_key,
                        .column = planned.entry.column,
                    };
                    const bool matched =
                        rule.direct_key
                            ? column.cell_key(column.handle, cell) ==
                                  *rule.direct_key
                            : column.in_set(column.handle, rule.cell_selector,
                                            cell);
                    if (!matched)
                        continue;

                    const auto texture_lookup = [&](std::string_view name) {
                        return column.texture(column.handle, name);
                    };
                    const std::function_ref<std::uint32_t(std::string_view)>
                        texture_ref = texture_lookup;
                    const cell_context context{
                        .place = planned.place,
                        .texture_by_name = texture_ref,
                    };
                    rule.apply(rule.state,
                               layer_of_part(planned.layer, rule.part),
                               context);
                    ++hits;
                }
            }
            return hits;
        }
    };

    struct color_state
    {
        glm::vec4 value{};
        std::size_t hits{};
    };

    struct radius_state
    {
        float scale{};
        std::size_t hits{};
    };

    struct texture_state
    {
        std::string_view name{};
        std::size_t hits{};
    };

    void apply_shape_fill(void *state, void *layer, const cell_context &)
    {
        auto &s = *static_cast<color_state *>(state);
        auto &shape = *static_cast<shape_layer *>(layer);
        for (auto &color : shape.style.colors)
            color = s.value;
        ++s.hits;
    }

    void apply_shape_radius_from_layout(void *state, void *layer,
                                        const cell_context &ctx)
    {
        auto &s = *static_cast<radius_state *>(state);
        auto &shape = *static_cast<shape_layer *>(layer);
        shape.geometry.radii_px =
            glm::vec4{std::max(0.0F, ctx.place.slot.h) * s.scale};
        ++s.hits;
    }

    void apply_shape_border(void *state, void *layer, const cell_context &)
    {
        auto &s = *static_cast<color_state *>(state);
        auto &shape = *static_cast<shape_layer *>(layer);
        shape.style.border_color = s.value;
        ++s.hits;
    }

    void apply_label_texture(void *state, void *layer, const cell_context &ctx)
    {
        auto &s = *static_cast<texture_state *>(state);
        auto &texture = *static_cast<tex_layer *>(layer);
        texture.texture.textureIndex = ctx.texture_by_name(s.name);
        ++s.hits;
    }
} // namespace layer_selector_probe

static int layer_selector_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    using namespace mcs::vulkan::table;
    using namespace mcs::vulkan::table::ops_views;
    using Row = table_ui::backend_impl::row;
    using Status = table_ui::backend_impl::Status;
    using Kind = table_ui::backend_impl::Kind;
    namespace plan = table_view_plan;
    namespace probe = layer_selector_probe;
    using phase = plan::phase;
    using layer = plan::layer;
    using shape_layer = probe::shape_layer;
    using tex_layer = probe::tex_layer;
    using path_layer = probe::path_layer;

    constexpr std::size_t kRows = 12;
    soa_table<Row> storage;
    storage.reserve(kRows);
    for (std::size_t i = 0; i < kRows; ++i)
    {
        Row row{};
        row.id = static_cast<std::int64_t>(i);
        row.name = std::format("row-{:02}", i);
        row.status = (i % 2 == 0) ? Status::ready : Status::busy;
        row.size_bytes = static_cast<std::int64_t>(i) * 1000;
        row.modified_at = "2026-12-19T00:00:00Z";
        row.kind = (i % 2 == 1) ? Kind::png : Kind::gltf;
        row.path = std::format("/row/{:02}", i);
        storage.push_back(std::move(row));
    }
    check("selector: raw table has 12 rows", storage.size() == kRows);

    table_views<Row> view{storage};
    {
        filter_eq<"status", Status> ready{Status::ready};
        sort_by<"size_bytes"> desc{false};
        limit page{0, 4};
        run_views(view, ready, desc, page);
    }
    table_ui::range_window<table_views<Row>> window{&view, 0, 4};
    check("selector: view is filter ready + size desc + limit 4",
          view.index() == std::vector<std::uint32_t>{10, 8, 6, 4} &&
              window.size() == 4);

    // ── Column namespace / named metadata ──────────────────────────────
    auto columns = make_aggregate<"selector_column_probe">(
        field<"process">(probe::process_column{}),
        field<"resources">(probe::resource_column{}));
    columns.process.meta.sets.selected = {4, 8, 11};
    columns.resources.meta.sets.selected = {6};
    columns.process.meta.textures.avatar = 7;
    columns.resources.meta.textures.spark = 3;
    check("column namespace: sets and textures are named metadata",
          columns.process.meta.sets.selected ==
                  std::vector<std::uint32_t>{4, 8, 11} &&
              columns.process.meta.textures.avatar == 7 &&
              columns.resources.meta.textures.spark == 3);

    probe::selector_engine engine;
    engine.columns.push_back(probe::bind_column(columns.process));
    engine.columns.push_back(probe::bind_column(columns.resources));
    check("type erasure: erased column handle is the column object",
          engine.columns[0].handle == probe::erase_column(columns.process) &&
              engine.columns[1].handle == probe::erase_column(columns.resources));

    // ── Named visual data and rules ────────────────────────────────────
    const std::array<glm::vec4, 2> backgrounds{{
        {0.105F, 0.130F, 0.175F, 1.0F},
        {0.078F, 0.092F, 0.125F, 1.0F},
    }};
    const std::array<glm::vec4, 2> accents{{
        {0.32F, 0.82F, 0.52F, 1.0F},
        {0.98F, 0.68F, 0.28F, 1.0F},
    }};
    const glm::vec4 text_color{0.95F, 0.97F, 1.0F, 1.0F};
    const glm::vec4 base_border{1.0F, 1.0F, 1.0F, 0.08F};
    const glm::vec4 blue{0.10F, 0.30F, 0.80F, 1.0F};
    const glm::vec4 green{0.10F, 0.65F, 0.25F, 1.0F};
    const glm::vec4 red{0.85F, 0.15F, 0.15F, 1.0F};
    const glm::vec4 selected_border{0.98F, 0.85F, 0.20F, 1.0F};
    constexpr float base_radius = 16.0F;
    constexpr float radius_scale = 0.125F;
    constexpr float grid_cell_w = 280.0F;
    constexpr float grid_cell_h = 96.0F;
    constexpr float grid_gap = 10.0F;

    probe::color_state direct_state{.value = red};
    probe::color_state all_state{.value = blue};
    probe::color_state selected_state{.value = green};
    probe::radius_state radius_state{.scale = radius_scale};
    probe::color_state border_state{.value = selected_border};
    probe::texture_state process_label_state{.name = "avatar"};
    probe::texture_state resource_label_state{.name = "spark"};

    // Register the most specific rule first to prove specificity, not order,
    // decides the winner. All rules are deferred until apply().
    check("selector: #4 background rule accepted",
          engine.add_rule("table:process:#4:background", &direct_state,
                          &probe::apply_shape_fill));
    check("selector: all background rule accepted",
          engine.add_rule("table:process:all:background", &all_state,
                          &probe::apply_shape_fill));
    check("selector: selected background rule accepted",
          engine.add_rule("table:process:selected:background", &selected_state,
                          &probe::apply_shape_fill));
    check("selector: selected radius rule accepted",
          engine.add_rule("table:process:selected:background", &radius_state,
                          &probe::apply_shape_radius_from_layout));
    check("selector: selected border rule accepted",
          engine.add_rule("table:process:selected:background", &border_state,
                          &probe::apply_shape_border));
    check("selector: process label texture rule accepted",
          engine.add_rule("table:process:selected:label",
                          &process_label_state, &probe::apply_label_texture));
    check("selector: resource label texture rule accepted",
          engine.add_rule("table:resources:selected:label",
                          &resource_label_state, &probe::apply_label_texture));
    check("selector: unknown component rejected",
          !engine.add_rule("table:process:selected:bogus", nullptr,
                           &probe::apply_shape_fill));
    check("selector: unknown column rejected",
          !engine.add_rule("table:missing:selected:background", nullptr,
                           &probe::apply_shape_fill));
    check("selector: malformed cell id rejected",
          !engine.add_rule("table:process:#x:background", nullptr,
                           &probe::apply_shape_fill));
    check("deferred: no modifier ran during registration",
          direct_state.hits == 0 && all_state.hits == 0 &&
              selected_state.hits == 0 && radius_state.hits == 0 &&
              border_state.hits == 0 && process_label_state.hits == 0 &&
              resource_label_state.hits == 0);

    // ── View/window plan and view-independent layer cache ───────────────
    const auto &names = storage.template column<1>();
    const auto &sizes = storage.template column<3>();

    using cache_cell = std::array<std::optional<layer>, 4>;
    using layer_cache = std::array<std::vector<cache_cell>, 2>;
    layer_cache cache{};
    for (auto &column : cache)
        column.resize(kRows);

    const auto make_cache_cell = [&](std::uint32_t key,
                                     std::size_t column) {
        cache_cell cell{};

        shape_layer background{};
        background.geometry.radii_px = {base_radius, base_radius, base_radius,
                                        base_radius};
        background.geometry.border_px = 1.0F;
        background.geometry.border_soft_px = 0.8F;
        for (auto &color : background.style.colors)
            color = backgrounds[column];
        background.style.border_color = base_border;
        background.effect.effects =
            shader_data::FX_FILL | shader_data::FX_BORDER;

        tex_layer label{};
        label.style.color = text_color;
        label.texture.textureIndex = 0;
        label.texture.samplerIndex = 0;
        label.glyph.glyph_mode = 0;
        label.glyph.px_range = 4.0F;
        label.glyph.glyph_flags = 3U;

        tex_layer value = label;
        value.style.color = accents[column];

        path_layer path{};
        path.geometry.width = 1.5F;
        path.geometry.point_count = 3;
        path.geometry.points[0] = {0.0F, 0.5F};
        const float v =
            static_cast<float>((sizes[key] / 1000) % 12) / 11.0F;
        path.geometry.points[1] = {0.5F, 1.0F - v};
        path.geometry.points[2] = {1.0F, 0.5F};
        path.style.color = accents[column];
        path.style.color_b = accents[column];
        path.effect.aa_width = 1.0F;

        cell[0] = layer{background};
        cell[1] = layer{label};
        cell[2] = layer{value};
        cell[3] = layer{path};
        return cell;
    };

    std::size_t collected = 0;
    for (std::size_t column = 0; column < 2; ++column)
    {
        for (std::size_t i = 0; i < window.size(); ++i)
        {
            const auto key = window.key(i);
            cache[column][key] = make_cache_cell(key, column);
            collected += 4;
        }
    }
    check("selector: window cache collected only visible cells",
          collected == 32);

    const auto find_cached = [&](std::uint32_t key, std::size_t column,
                                 std::size_t part) -> const layer * {
        if (column >= cache.size() || key >= kRows)
            return nullptr;
        const auto &slot = cache[column][key][part];
        return slot ? &*slot : nullptr;
    };

    const std::array<plan::span, 6> plan_spans{{
        {phase::background, 0, 0, 5},
        {phase::background, 1, 0, 5},
        {phase::text, 0, 0, 5},
        {phase::text, 1, 0, 5},
        {phase::path, 0, 0, 5},
        {phase::path, 1, 0, 5},
    }};
    const plan::result planned = plan::make_plan(
        view, window, plan_spans, [](std::size_t) { return true; },
        [&](std::uint32_t key, std::size_t column, std::size_t part) {
            return find_cached(key, column, part);
        });
    check("selector: plan comes from view+window and has 32 entries",
          planned.entries.size() == 32 &&
              planned.type_counts == std::array<std::size_t, 3>{8, 16, 8});
    bool has_non_visible_key = false;
    for (const plan::entry &entry : planned.entries)
        if (entry.row_key == 11)
            has_non_visible_key = true;
    check("selector: selected non-visible key 11 never enters the plan",
          !has_non_visible_key);
    check("deferred: plan did not trigger modifiers", all_state.hits == 0 &&
                                                           direct_state.hits == 0);

    // ── Layout + deferred modifiers: final layer per column/cell ───────
    const auto layout_cell = [&](std::size_t row, std::size_t column) {
        return probe::cell_rect{
            static_cast<float>(column) * (grid_cell_w + grid_gap),
            static_cast<float>(row) * (grid_cell_h + grid_gap),
            grid_cell_w,
            grid_cell_h,
        };
    };

    std::vector<probe::planned_cell> cells;
    cells.reserve(planned.entries.size());
    for (const plan::entry &entry : planned.entries)
    {
        layer current = *entry.source;
        const probe::cell_rect slot = layout_cell(entry.visible_row,
                                                  entry.column);
        std::visit(
            [&](auto &typed) {
                using T = std::decay_t<decltype(typed)>;
                if constexpr (std::is_same_v<T, shape_layer>)
                {
                    typed.geometry.px_size = {slot.w, slot.h};
                }
                else if constexpr (std::is_same_v<T, tex_layer>)
                {
                    typed.geometry.px_size =
                        entry.part == 1
                            ? glm::vec2{
                                  std::min(slot.w - 64.0F,
                                           static_cast<float>(
                                               names[entry.row_key].size()) *
                                                   8.0F +
                                               16.0F),
                                  18.0F}
                            : glm::vec2{72.0F, 28.0F};
                }
                else
                {
                    typed.geometry.px_size = {slot.w - 32.0F, 24.0F};
                }
            },
            current);
        cells.push_back(probe::planned_cell{
            .entry =
                {
                    .column = entry.column,
                    .visible_row = entry.visible_row,
                    .row_key = entry.row_key,
                    .part = entry.part,
                },
            .layer = std::move(current),
            .place =
                {
                    .cell =
                        {
                            .visible_row = entry.visible_row,
                            .row_key = entry.row_key,
                            .column = entry.column,
                        },
                    .slot = slot,
                },
        });
    }
    check("selector: layout+plan produced one final cell per entry",
          cells.size() == planned.entries.size());
    check("deferred: layout did not trigger modifiers",
          all_state.hits == 0 && direct_state.hits == 0 &&
              selected_state.hits == 0 && radius_state.hits == 0 &&
              border_state.hits == 0 && process_label_state.hits == 0 &&
              resource_label_state.hits == 0);

    const std::size_t applied = engine.apply(cells);
    check("batch: seven rules applied to fourteen planned layers",
          applied == 14);
    check("batch: all=4 selected=2 #4=1",
          all_state.hits == 4 && selected_state.hits == 2 &&
              direct_state.hits == 1);
    check("batch: layout=2 border=2 label process=2 label resource=1",
          radius_state.hits == 2 && border_state.hits == 2 &&
              process_label_state.hits == 2 && resource_label_state.hits == 1);

    const auto find_cell = [&](std::size_t column, std::size_t part,
                               std::uint32_t key) -> const probe::planned_cell * {
        for (const probe::planned_cell &cell : cells)
        {
            if (cell.entry.column == column && cell.entry.part == part &&
                cell.entry.row_key == key)
                return &cell;
        }
        return nullptr;
    };
    const auto shape_of = [&](std::size_t column,
                              std::uint32_t key) -> const shape_layer * {
        const probe::planned_cell *cell = find_cell(column, 0, key);
        return cell ? &std::get<shape_layer>(cell->layer) : nullptr;
    };
    const auto label_of = [&](std::size_t column,
                              std::uint32_t key) -> const tex_layer * {
        const probe::planned_cell *cell = find_cell(column, 1, key);
        return cell ? &std::get<tex_layer>(cell->layer) : nullptr;
    };

    const shape_layer *p10 = shape_of(0, 10);
    const shape_layer *p8 = shape_of(0, 8);
    const shape_layer *p6 = shape_of(0, 6);
    const shape_layer *p4 = shape_of(0, 4);
    const shape_layer *r4 = shape_of(1, 4);
    const tex_layer *l10 = label_of(0, 10);
    const tex_layer *l8 = label_of(0, 8);
    const tex_layer *l6 = label_of(0, 6);
    const tex_layer *l4 = label_of(0, 4);
    const tex_layer *rl10 = label_of(1, 10);
    const tex_layer *rl6 = label_of(1, 6);

    check("cascade: #4 remains red even though it was registered first",
          p4 && p4->style.colors[0] == red);
    check("cascade: selected row 8 is green, non-selected rows 10/6 are blue",
          p8 && p8->style.colors[0] == green && p10 &&
              p10->style.colors[0] == blue && p6 &&
              p6->style.colors[0] == blue);
    check("layout: shape size follows the layout slot",
          p10 && p10->geometry.px_size == glm::vec2{grid_cell_w, grid_cell_h});
    check("layout: selected modifier reads slot height",
          p8 && p8->geometry.radii_px == glm::vec4{12.0F} && p4 &&
              p4->geometry.radii_px == glm::vec4{12.0F} && p10 &&
              p10->geometry.radii_px == glm::vec4{base_radius});
    check("modifier: border applies only to selected cells",
          p8 && p8->style.border_color == selected_border && p4 &&
              p4->style.border_color == selected_border && p10 &&
              p10->style.border_color == base_border);
    check("type erasure: process label reads named texture through void* column",
          l8 && l8->texture.textureIndex == 7 && l4 &&
              l4->texture.textureIndex == 7 && l10 &&
              l10->texture.textureIndex == 0 && l6 &&
              l6->texture.textureIndex == 0);
    check("selector isolation: resource background unchanged, resource texture is 3",
          r4 && r4->style.colors[0] == backgrounds[1] && rl6 &&
              rl6->texture.textureIndex == 3 && rl10 &&
              rl10->texture.textureIndex == 0);

    const layer *cached4 = find_cached(4, 0, 0);
    const layer *cached8 = find_cached(8, 0, 0);
    const shape_layer *cache_shape4 =
        cached4 ? &std::get<shape_layer>(*cached4) : nullptr;
    const shape_layer *cache_shape8 =
        cached8 ? &std::get<shape_layer>(*cached8) : nullptr;
    check("deferred: cache base layers are not modified",
          cache_shape4 &&
              cache_shape4->style.colors[0] == backgrounds[0] &&
              cache_shape4->geometry.radii_px == glm::vec4{base_radius} &&
              cache_shape8 && cache_shape8->style.colors[0] == backgrounds[0]);

    std::println(
        "[layer-selector] rules={} applied={} hits(all/sel/#4/radius/border/"
        "labelP/labelR)={}/{}/{}/{}/{}/{}/{}",
        engine.rules.size(), applied, all_state.hits, selected_state.hits,
        direct_state.hits, radius_state.hits, border_state.hits,
        process_label_state.hits, resource_label_state.hits);
    if (p4 && p8 && p10)
        std::println("[layer-selector] final process bg: #10=({:.2f},{:.2f},"
                     "{:.2f}) #8=({:.2f},{:.2f},{:.2f}) #4=({:.2f},{:.2f},{:.2f}) "
                     "radii #8=#4={} label tex P#8/P#4={}/{}",
                     p10->style.colors[0].x, p10->style.colors[0].y,
                     p10->style.colors[0].z, p8->style.colors[0].x,
                     p8->style.colors[0].y, p8->style.colors[0].z,
                     p4->style.colors[0].x, p4->style.colors[0].y,
                     p4->style.colors[0].z, p4->geometry.radii_px.x,
                     l8 ? l8->texture.textureIndex : 0,
                     l4 ? l4->texture.textureIndex : 0);

    // ── Command endpoint: layout + modifiers reach the submitted bytes ──
    command::record_builder builder{};
    builder.begin_rendering(command::rendering_info{});
    const auto pipeline = reinterpret_cast<VkPipeline>(
        static_cast<std::uintptr_t>(0x1000));
    const auto layout_handle = reinterpret_cast<VkPipelineLayout>(
        static_cast<std::uintptr_t>(0x2000));
    const auto descriptor_set = reinterpret_cast<VkDescriptorSet>(
        static_cast<std::uintptr_t>(0x3000));
    const VkViewport viewport{0.0F, 0.0F, 800.0F, 600.0F, 0.0F, 1.0F};
    const VkRect2D scissor{{0, 0}, {800, 600}};
    builder.setPipeline(pipeline);
    builder.setPipelineLayout(layout_handle);
    builder.setDescriptorSet(descriptor_set);
    builder.setViewport(viewport);
    builder.setScissor(scissor);
    builder.setCameraIndex(1);
    builder.setDynamicUI(true);
    builder.setMesh(kQuadMesh);
    for (const probe::planned_cell &cell : cells)
        std::visit(
            [&](const auto &typed) {
                builder.addInsteance(shader_instance::assemble(typed));
            },
            cell.layer);
    builder.active_inter().trySubmit();
    builder.end_rendering();

    const auto scopes = builder.scopes_view();
    check("selector endpoint: one rendering scope", scopes.size() == 1);
    if (!scopes.empty())
    {
        const auto &rec = builder.inters[scopes[0].inter];
        check("selector endpoint: three batches keep the plan order",
              rec.commands.size() == 3 && rec.constants.size() == 3);
        if (rec.commands.size() == 3 && rec.constants.size() == 3)
        {
            check("selector endpoint: batch counts are plan counts 8/16/8",
                  rec.commands[0].instanceCount == planned.type_counts[0] &&
                      rec.commands[1].instanceCount == planned.type_counts[1] &&
                      rec.commands[2].instanceCount == planned.type_counts[2]);
            check("selector endpoint: program order Shape/TexQuad/PathStroke",
                  rec.constants[0].program ==
                          shader_data::program_value<shader_data::Shape>() &&
                      rec.constants[1].program ==
                          shader_data::program_value<shader_data::TexQuad>() &&
                      rec.constants[2].program ==
                          shader_data::program_value<shader_data::PathStroke>());
            check("selector endpoint: batch heap offsets follow the plan",
                  rec.constants[0].address_offset == 0 &&
                      rec.constants[1].address_offset ==
                          planned.type_counts[0] * sizeof(shader_data::Shape) &&
                      rec.constants[2].address_offset ==
                          planned.type_counts[0] * sizeof(shader_data::Shape) +
                              planned.type_counts[1] *
                                  sizeof(shader_data::TexQuad));
            check("selector endpoint: fixed draw state",
                  rec.draws.size() == 1 && rec.draws[0].draw_state.valid() &&
                      rec.draws[0].draw_state.cameraIndex == 1 &&
                      rec.draws[0].draw_state.dynamic_ui);
            check("selector endpoint: command data committed",
                  rec.pendingData.empty() && rec.begin_info.has_value());
        }
        check("selector endpoint: one draw item", rec.draws.size() == 1);

        const std::size_t shape_count = planned.type_counts[0];
        const std::size_t tex_count = planned.type_counts[1];
        const std::size_t path_count = planned.type_counts[2];
        const std::size_t shape_bytes = shape_count * sizeof(shader_data::Shape);
        const std::size_t tex_bytes = tex_count * sizeof(shader_data::TexQuad);
        check("selector endpoint: heap bytes equal submitted layer data",
              builder.heap.size() ==
                  shape_bytes + tex_bytes +
                      path_count * sizeof(shader_data::PathStroke));
        if (builder.heap.size() >=
            shape_bytes + tex_bytes + path_count * sizeof(shader_data::PathStroke))
        {
            const auto read_shape = [&](std::size_t index) {
                return builder.heap.read<shader_data::Shape>(
                    index * sizeof(shader_data::Shape));
            };
            const auto read_tex = [&](std::size_t index) {
                return builder.heap.read<shader_data::TexQuad>(
                    shape_bytes + index * sizeof(shader_data::TexQuad));
            };
            const auto h0 = read_shape(0);
            const auto h1 = read_shape(1);
            const auto h2 = read_shape(2);
            const auto h3 = read_shape(3);
            const auto h4 = read_shape(4);
            const auto t2 = read_tex(2);
            const auto t6 = read_tex(6);
            const auto t12 = read_tex(12);

            check("selector endpoint: submitted colors follow the cascade",
                  h0.colors[0] == blue && h1.colors[0] == green &&
                      h2.colors[0] == blue && h3.colors[0] == red &&
                      h4.colors[0] == backgrounds[1]);
            check("selector endpoint: submitted radii follow layout modifier",
                  h1.radii_px == glm::vec4{12.0F} &&
                      h3.radii_px == glm::vec4{12.0F} &&
                      h0.radii_px == glm::vec4{base_radius});
            check("selector endpoint: submitted label textures follow type-erased lookup",
                  t2.textureIndex == 7 && t6.textureIndex == 7 &&
                      t12.textureIndex == 3 && t2.samplerIndex == 0);
            std::println(
                "[layer-selector] endpoint heap: shape[0] color=({:.2f},{:.2f},"
                "{:.2f}) px=({},{}) radius={:.1f}; shape[1] color=({:.2f},{:.2f},"
                "{:.2f}) radius={:.1f}; shape[3] color=({:.2f},{:.2f},{:.2f}) "
                "radius={:.1f}; labels P#8/P#4/R#6 tex={}/{}/{}",
                h0.colors[0].x, h0.colors[0].y, h0.colors[0].z, h0.px_size.x,
                h0.px_size.y, h0.radii_px.x, h1.colors[0].x, h1.colors[0].y,
                h1.colors[0].z, h1.radii_px.x, h3.colors[0].x, h3.colors[0].y,
                h3.colors[0].z, h3.radii_px.x, t2.textureIndex,
                t6.textureIndex, t12.textureIndex);
        }
    }

    if (fails != 0)
        std::println("[selftest] layer selector: {} failed", fails);
    else
        std::println("[selftest] layer selector: all passed");
    return fails;
}

// Standalone, framework-free submit-flow experiment.
//
// Route:
//   raw backend rows
//     -> table_views (filter/sort/limit) + range_window
//     -> widget layout + table layout config
//     -> per-column layer input cache (real shader_instance layers)
//     -> selector keys
//        table : column : cell-pattern : component-pattern
//     -> column-owned selectorMap(static_string) -> component id handle
//     -> handle.id_to_component(row, column) -> real typed layer
//     -> type-erased data modifiers
//     -> pre-submit layer cache
//     -> batch plan built from cache data
//     -> command::record_builder
//
// Selector/component ids are column-local. The engine only passes opaque ids
// through the column's own mapping; it has no global component schema.
namespace layer_submit_probe
{
    using static_string = mcs::vulkan::meta::static_string;
    using shape_layer = shader_instance::ShapeLayers;
    using tex_layer = shader_instance::TexQuadLayers;
    using path_layer = shader_instance::PathStrokeLayers;
    using layer = std::variant<shape_layer, tex_layer, path_layer>;

    inline constexpr std::uint32_t invalid_component =
        std::numeric_limits<std::uint32_t>::max();

    struct selector_entry
    {
        static_string name{};
        std::uint32_t id{};
    };

    // The id is column-local. selectorMap returns this small handle, and the
    // handle keeps the resolver to the column that produced the id.
    struct component_id
    {
        std::uint32_t value{invalid_component};
        void *owner{};
        void *(*resolve)(void *, std::uint32_t, std::size_t,
                          std::size_t) noexcept{};

        [[nodiscard]] bool valid() const noexcept
        {
            return resolve != nullptr && value != invalid_component;
        }

        [[nodiscard]] void *id_to_component(std::size_t row,
                                            std::size_t column) const noexcept
        {
            return resolve ? resolve(owner, value, row, column) : nullptr;
        }
    };

    struct cell_layers
    {
        shape_layer background{};
        tex_layer label{};
        tex_layer value{};
        path_layer path{};
    };

    struct process_column_tag
    {
        static constexpr std::string_view name{"process"};
        static constexpr std::size_t column_index{0};
        static constexpr std::array<std::uint32_t, 2> selected_keys{{4, 8}};
        static constexpr std::uint32_t background_id{0};
        static constexpr std::uint32_t label_id{1};
        static constexpr std::uint32_t value_id{2};
        static constexpr std::uint32_t path_id{3};
        static constexpr std::uint32_t label_texture{7};
        static constexpr static_string label_texture_name{"avatar"};
        static constexpr std::array<selector_entry, 4> selectors{{
            {static_string{"background"}, background_id},
            {static_string{"label"}, label_id},
            {static_string{"value"}, value_id},
            {static_string{"path"}, path_id},
        }};
    };

    struct resources_column_tag
    {
        static constexpr std::string_view name{"resources"};
        static constexpr std::size_t column_index{1};
        static constexpr std::array<std::uint32_t, 1> selected_keys{{6}};
        static constexpr std::uint32_t background_id{4};
        static constexpr std::uint32_t label_id{5};
        static constexpr std::uint32_t value_id{6};
        static constexpr std::uint32_t path_id{7};
        static constexpr std::uint32_t label_texture{3};
        static constexpr static_string label_texture_name{"spark"};
        static constexpr std::array<selector_entry, 4> selectors{{
            {static_string{"background"}, background_id},
            {static_string{"label"}, label_id},
            {static_string{"value"}, value_id},
            {static_string{"sparkline"}, path_id},
        }};
    };

    template <class Tag>
    struct column_model
    {
        using tag = Tag;
        static constexpr std::string_view name{Tag::name};
        static constexpr std::size_t column_index{Tag::column_index};

        std::vector<cell_layers> cells{};

        [[nodiscard]] static std::span<const selector_entry>
        selectorEntries() noexcept
        {
            return {Tag::selectors.data(), Tag::selectors.size()};
        }

        [[nodiscard]] bool cellSelected(std::uint32_t row_key) const noexcept
        {
            for (const std::uint32_t key : Tag::selected_keys)
                if (key == row_key)
                    return true;
            return false;
        }

        [[nodiscard]] component_id selectorMap(static_string name) noexcept
        {
            for (const selector_entry &entry : Tag::selectors)
                if (entry.name.view() == name.view())
                    return component_id{entry.id, this, &resolve_component};
            return {};
        }

        static void *resolve_component(void *owner, std::uint32_t id,
                                       std::size_t row,
                                       std::size_t column) noexcept
        {
            auto &self = *static_cast<column_model *>(owner);
            if (column != Tag::column_index || row >= self.cells.size())
                return nullptr;
            cell_layers &cell = self.cells[row];
            if (id == Tag::background_id)
                return &cell.background;
            if (id == Tag::label_id)
                return &cell.label;
            if (id == Tag::value_id)
                return &cell.value;
            if (id == Tag::path_id)
                return &cell.path;
            return nullptr;
        }
    };

    using process_column = column_model<process_column_tag>;
    using resources_column = column_model<resources_column_tag>;

    struct column_binding
    {
        std::string_view name{};
        void *object{};
        std::span<const selector_entry> (*entries)(void *) noexcept{};
        component_id (*selector_map)(void *, static_string) noexcept{};
        bool (*cell_selected)(void *, std::uint32_t) noexcept{};
    };

    template <class Column>
    std::span<const selector_entry> entries_thunk(void *) noexcept
    {
        return Column::selectorEntries();
    }

    template <class Column>
    component_id selector_map_thunk(void *object, static_string name) noexcept
    {
        return static_cast<Column *>(object)->selectorMap(name);
    }

    template <class Column>
    bool cell_selected_thunk(void *object, std::uint32_t row_key) noexcept
    {
        return static_cast<Column *>(object)->cellSelected(row_key);
    }

    template <class Column>
    column_binding bind_column(Column &column) noexcept
    {
        return column_binding{
            .name = Column::name,
            .object = &column,
            .entries = &entries_thunk<Column>,
            .selector_map = &selector_map_thunk<Column>,
            .cell_selected = &cell_selected_thunk<Column>,
        };
    }

    inline constexpr bool glob_match(std::string_view pattern,
                                     std::string_view text) noexcept
    {
        std::size_t p = 0;
        std::size_t t = 0;
        std::size_t star = std::string_view::npos;
        std::size_t retry = 0;
        while (t < text.size())
        {
            if (p < pattern.size() &&
                (pattern[p] == '?' || pattern[p] == text[t]))
            {
                ++p;
                ++t;
            }
            else if (p < pattern.size() && pattern[p] == '*')
            {
                star = p++;
                retry = t;
            }
            else if (star != std::string_view::npos)
            {
                p = star + 1;
                t = ++retry;
            }
            else
            {
                return false;
            }
        }
        while (p < pattern.size() && pattern[p] == '*')
            ++p;
        return p == pattern.size();
    }

    struct selector_key
    {
        std::array<std::string_view, 4> parts{};
        bool valid{};
    };

    inline constexpr selector_key parse_selector_key(
        std::string_view key) noexcept
    {
        selector_key out{};
        std::size_t start = 0;
        std::size_t count = 0;
        for (std::size_t i = 0; i <= key.size(); ++i)
        {
            if (i != key.size() && key[i] != ':')
                continue;
            if (count >= out.parts.size() || i == start)
                return {};
            out.parts[count++] = key.substr(start, i - start);
            start = i + 1;
        }
        out.valid = count == out.parts.size();
        return out;
    }

    inline bool cell_key_matches(std::string_view pattern,
                                 std::uint32_t row_key,
                                 std::size_t visible_row,
                                 bool selected)
    {
        if (selected && glob_match(pattern, "selected"))
            return true;
        if ((visible_row & 1U) != 0U)
        {
            if (glob_match(pattern, "odd"))
                return true;
        }
        else if (glob_match(pattern, "even"))
        {
            return true;
        }
        return glob_match(pattern, std::format("#{}", row_key));
    }
} // namespace layer_submit_probe

// Small independent selector/column mapping experiment. It proves that the
// mapping is column-owned, that ids are column-local, and that
// selectorMap(...).id_to_component(row, column) reaches the real typed layer.
static int layer_selector_map_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    namespace probe = layer_submit_probe;
    probe::process_column process{};
    probe::resources_column resources{};
    process.cells.resize(2);
    resources.cells.resize(2);

    const auto p_background =
        process.selectorMap(static_string{"background"});
    const auto p_label = process.selectorMap(static_string{"label"});
    const auto r_background =
        resources.selectorMap(static_string{"background"});
    const auto r_label = resources.selectorMap(static_string{"label"});
    const auto r_sparkline =
        resources.selectorMap(static_string{"sparkline"});

    check("map: process background is column-local id 0",
          p_background.valid() &&
              p_background.value == probe::process_column_tag::background_id);
    check("map: resources background is column-local id 4",
          r_background.valid() &&
              r_background.value == probe::resources_column_tag::background_id);
    check("map: same component name maps independently in each column",
          p_label.valid() && r_label.valid() &&
              p_label.value == probe::process_column_tag::label_id &&
              r_label.value == probe::resources_column_tag::label_id &&
              p_label.value != r_label.value);
    check("map: resources sparkline resolves to column-local id 7",
          r_sparkline.valid() &&
              r_sparkline.value == probe::resources_column_tag::path_id);
    check("map: selector names stay column-private",
          !process.selectorMap(static_string{"sparkline"}).valid() &&
              !resources.selectorMap(static_string{"path"}).valid() &&
              !process.selectorMap(static_string{"bogus"}).valid());

    check("resolve: background handle reaches ShapeLayers in process row 0",
          p_background.id_to_component(0, 0) ==
              &process.cells[0].background);
    check("resolve: label handle reaches TexQuadLayers in process row 1",
          p_label.id_to_component(1, 0) == &process.cells[1].label);
    check("resolve: resources sparkline reaches PathStrokeLayers",
          r_sparkline.id_to_component(0, 1) ==
              &resources.cells[0].path);
    check("resolve: column and row coordinates are checked",
          p_background.id_to_component(0, 1) == nullptr &&
              r_background.id_to_component(0, 0) == nullptr &&
              p_background.id_to_component(2, 0) == nullptr);

    auto *shape =
        static_cast<shader_instance::ShapeLayers *>(
            p_background.id_to_component(0, 0));
    const glm::vec4 marker{0.25F, 0.50F, 0.75F, 1.0F};
    shape->style.colors[0] = marker;
    check("resolve: void* is the live typed layer, not a copy",
          process.cells[0].background.style.colors[0] == marker);

    const auto ids_for = [](const auto &column, std::string_view pattern) {
        std::vector<std::uint32_t> ids;
        for (const probe::selector_entry &entry : column.selectorEntries())
            if (probe::glob_match(pattern, entry.name.view()))
                ids.push_back(entry.id);
        return ids;
    };
    check("wildcard: la* matches only labels, with distinct local ids",
          ids_for(process, "la*") == std::vector<std::uint32_t>{1} &&
              ids_for(resources, "la*") ==
                  std::vector<std::uint32_t>{5});
    check("wildcard: * enumerates each column's own local ids",
          ids_for(process, "*") ==
                  std::vector<std::uint32_t>{0, 1, 2, 3} &&
              ids_for(resources, "*") ==
                  std::vector<std::uint32_t>{4, 5, 6, 7});
    check("wildcard: spark* matches resource sparkline, not process path",
          ids_for(resources, "spark*") ==
                  std::vector<std::uint32_t>{7} &&
              ids_for(process, "spark*").empty());

    const auto parsed =
        probe::parse_selector_key("table:process:#4:background");
    check("key: four colon-separated segments are parsed",
          parsed.valid && parsed.parts[0] == "table" &&
              parsed.parts[1] == "process" && parsed.parts[2] == "#4" &&
              parsed.parts[3] == "background");
    check("key: malformed key is rejected",
          !probe::parse_selector_key("table:process:#4").valid &&
              !probe::parse_selector_key("table::selected:background").valid);
    check("cell filter: selected and #id match only the intended cell",
          probe::cell_key_matches("selected", 4, 3, true) &&
              !probe::cell_key_matches("selected", 10, 0, false) &&
              probe::cell_key_matches("#4", 4, 3, true) &&
              !probe::cell_key_matches("#4", 8, 1, true));

    std::println(
        "[submit-flow/selector-map] entries P/R={}/{} local ids P=0..3 "
        "R=4..7; exact+wildcard handles resolve through id_to_component",
        probe::process_column::selectorEntries().size(),
        probe::resources_column::selectorEntries().size());

    if (fails != 0)
        std::println("[selftest] layer selector map: {} failed", fails);
    else
        std::println("[selftest] layer selector map: all passed");
    return fails;
}

// One end-to-end test function for the full route: raw data, view/window,
// widget+table layout, selector rules, pre-submit layer cache, batch plan, and
// record_builder bytes.
static int layer_submit_pipeline_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    using namespace mcs::vulkan::table;
    using namespace mcs::vulkan::table::ops_views;
    using Row = table_ui::backend_impl::row;
    using Status = table_ui::backend_impl::Status;
    using Kind = table_ui::backend_impl::Kind;
    namespace probe = layer_submit_probe;
    using shape_layer = probe::shape_layer;
    using tex_layer = probe::tex_layer;
    using path_layer = probe::path_layer;

    // ── 1. Raw backend rows and view/window filtering ──────────────────
    constexpr std::size_t kRows = 12;
    soa_table<Row> storage;
    storage.reserve(kRows);
    for (std::size_t i = 0; i < kRows; ++i)
    {
        Row row{};
        row.id = static_cast<std::int64_t>(i);
        row.name = std::format("row-{:02}", i);
        row.status = (i % 2 == 0) ? Status::ready : Status::busy;
        row.size_bytes = static_cast<std::int64_t>(i) * 1000;
        row.modified_at = "2026-12-19T00:00:00Z";
        row.kind = (i % 2 == 1) ? Kind::png : Kind::gltf;
        row.path = std::format("/row/{:02}", i);
        storage.push_back(std::move(row));
    }
    check("flow: raw backend table has 12 rows", storage.size() == kRows);

    table_views<Row> view{storage};
    {
        filter_eq<"status", Status> ready{Status::ready};
        sort_by<"size_bytes"> desc{false};
        limit page{0, 4};
        run_views(view, ready, desc, page);
    }
    table_ui::range_window<table_views<Row>> window{&view, 0, 4};
    check("flow: filter+sort+limit+window gives {10,8,6,4}",
          view.index() == std::vector<std::uint32_t>{10, 8, 6, 4} &&
              window.size() == 4);

    // ── 2. Widget layout information + table layout configuration ──────
    struct rect
    {
        float x{};
        float y{};
        float w{};
        float h{};
    };
    struct widget_layout
    {
        rect frame{};
        float pixel_w{800.0F};
        float pixel_h{600.0F};
    };
    struct table_layout_config
    {
        float header_h{36.0F};
        float pad_x{12.0F};
        float pad_y{10.0F};
        std::array<float, 2> column_w{300.0F, 240.0F};
        float column_gap{12.0F};
        float row_h{96.0F};
        float row_gap{10.0F};
        float block_radius{12.0F};
        float inset_x{10.0F};
        float label_y{10.0F};
        float label_h{18.0F};
        float value_y{32.0F};
        float value_h{24.0F};
        float path_y{62.0F};
        float path_h{22.0F};
    };
    struct component_rects
    {
        rect background{};
        rect label{};
        rect value{};
        rect path{};
    };

    const widget_layout widget{
        rect{40.0F, 30.0F, 620.0F, 500.0F},
        800.0F,
        600.0F,
    };
    const table_layout_config table{};

    const auto cell_rect_of = [&](std::size_t visible_row,
                                  std::size_t column) {
        float x = widget.frame.x + table.pad_x;
        for (std::size_t c = 0; c < column; ++c)
            x += table.column_w[c] + table.column_gap;
        const float y = widget.frame.y + table.header_h + table.pad_y +
                        static_cast<float>(visible_row) *
                            (table.row_h + table.row_gap);
        return rect{x, y, table.column_w[column], table.row_h};
    };
    const auto component_rects_of = [&](const rect &cell) {
        const float inner_w = cell.w - table.inset_x * 2.0F;
        return component_rects{
            cell,
            rect{cell.x + table.inset_x, cell.y + table.label_y, inner_w,
                 table.label_h},
            rect{cell.x + table.inset_x, cell.y + table.value_y, inner_w,
                 table.value_h},
            rect{cell.x + table.inset_x, cell.y + table.path_y, inner_w,
                 table.path_h},
        };
    };
    const auto model_for = [&](const rect &r) {
        const glm::vec2 center{
            r.x / widget.pixel_w * 2.0F - 1.0F + r.w / widget.pixel_w,
            r.y / widget.pixel_h * 2.0F - 1.0F + r.h / widget.pixel_h,
        };
        const glm::vec2 scale{
            r.w / widget.pixel_w * 2.0F,
            r.h / widget.pixel_h * 2.0F,
        };
        return glm::translate(glm::mat4{1.0F},
                              glm::vec3{center.x, center.y, 0.0F}) *
               glm::scale(glm::mat4{1.0F},
                          glm::vec3{scale.x, scale.y, 1.0F});
    };

    bool layout_fits = true;
    for (std::size_t row = 0; row < window.size(); ++row)
        for (std::size_t column = 0; column < 2; ++column)
        {
            const rect cell = cell_rect_of(row, column);
            layout_fits =
                layout_fits && cell.x >= widget.frame.x &&
                cell.y >= widget.frame.y &&
                cell.x + cell.w <= widget.frame.x + widget.frame.w &&
                cell.y + cell.h <= widget.frame.y + widget.frame.h;
        }
    const bool widget_inside_view =
        widget.frame.x >= 0.0F && widget.frame.y >= 0.0F &&
        widget.frame.x + widget.frame.w <= widget.pixel_w &&
        widget.frame.y + widget.frame.h <= widget.pixel_h;
    check("flow: widget frame lies inside the pixel view", widget_inside_view);
    check("flow: table slots fit inside the widget content frame",
          layout_fits);

    // ── 3. Per-column layer input set from layout + raw row data ────────
    probe::process_column process{};
    probe::resources_column resources{};
    process.cells.resize(window.size());
    resources.cells.resize(window.size());

    const auto &sizes = storage.template column<3>();
    const std::array<glm::vec4, 2> backgrounds{{
        {0.105F, 0.130F, 0.175F, 1.0F},
        {0.078F, 0.092F, 0.125F, 1.0F},
    }};
    const std::array<glm::vec4, 2> accents{{
        {0.32F, 0.82F, 0.52F, 1.0F},
        {0.98F, 0.68F, 0.28F, 1.0F},
    }};
    const glm::vec4 text_color{0.95F, 0.97F, 1.0F, 1.0F};
    const glm::vec4 base_border{1.0F, 1.0F, 1.0F, 0.08F};
    const glm::vec4 selected_fill{0.16F, 0.45F, 0.90F, 1.0F};
    const glm::vec4 selected_border{0.98F, 0.85F, 0.20F, 1.0F};
    const glm::vec4 direct_fill{0.92F, 0.35F, 0.12F, 1.0F};
    const glm::vec4 label_override{0.95F, 0.80F, 0.25F, 1.0F};
    const glm::vec4 resource_path_override{0.90F, 0.25F, 0.75F, 1.0F};
    constexpr float base_radius = 12.0F;
    constexpr float selected_radius = 18.0F;
    constexpr float base_path_width = 1.5F;
    constexpr float process_path_width = 2.25F;
    constexpr float resource_path_width = 3.0F;

    const auto fill_cell = [&](probe::cell_layers &cell,
                               std::size_t visible_row, std::size_t column,
                               std::uint32_t row_key,
                               const glm::vec4 &background_color,
                               const glm::vec4 &accent_color,
                               std::uint32_t label_texture) {
        const rect slot = cell_rect_of(visible_row, column);
        const component_rects parts = component_rects_of(slot);

        shape_layer &background = cell.background;
        background.mvp.model = model_for(parts.background);
        background.geometry.px_size = {parts.background.w,
                                       parts.background.h};
        background.geometry.radii_px = glm::vec4{table.block_radius};
        background.geometry.border_px = 1.0F;
        background.geometry.border_soft_px = 0.8F;
        for (auto &color : background.style.colors)
            color = background_color;
        background.style.border_color = base_border;
        background.effect.effects =
            shader_data::FX_FILL | shader_data::FX_BORDER;

        tex_layer &label = cell.label;
        label.mvp.model = model_for(parts.label);
        label.geometry.px_size = {parts.label.w, parts.label.h};
        label.style.color = text_color;
        label.style.opacity = 1.0F;
        label.texture.textureIndex = label_texture;
        label.texture.samplerIndex = 0U;
        label.glyph.glyph_mode = 0U;
        label.glyph.px_range = 4.0F;
        label.glyph.glyph_flags = 3U;

        tex_layer &value = cell.value;
        value.mvp.model = model_for(parts.value);
        value.geometry.px_size = {parts.value.w, parts.value.h};
        value.style.color = accent_color;
        value.style.opacity = 1.0F;
        value.texture.textureIndex = 0U;
        value.texture.samplerIndex = 0U;
        value.glyph.glyph_mode = 0U;
        value.glyph.px_range = 4.0F;
        value.glyph.glyph_flags = 3U;

        path_layer &path = cell.path;
        path.mvp.model = model_for(parts.path);
        path.geometry.px_size = {parts.path.w, parts.path.h};
        path.geometry.width = base_path_width;
        path.geometry.point_count = 3U;
        const float v =
            static_cast<float>((sizes[row_key] / 1000) % 12) / 11.0F;
        path.geometry.points[0] = {0.0F, 0.5F};
        path.geometry.points[1] = {0.5F, 1.0F - v};
        path.geometry.points[2] = {1.0F, 0.5F};
        path.style.color = accent_color;
        path.style.color_b = accent_color;
        path.effect.aa_width = 1.0F;
    };

    for (std::size_t row = 0; row < window.size(); ++row)
    {
        const std::uint32_t key = window.key(row);
        fill_cell(process.cells[row], row, 0, key, backgrounds[0],
                  accents[0], probe::process_column_tag::label_texture);
        fill_cell(resources.cells[row], row, 1, key, backgrounds[1],
                  accents[1], probe::resources_column_tag::label_texture);
    }
    const std::size_t input_cells =
        process.cells.size() + resources.cells.size();
    const std::size_t input_layers = input_cells * 4;
    check("flow: widget/table layout yields 8 cells and 32 layer inputs",
          input_cells == 8 && input_layers == 32);

    // ── 4. Selector rules over the input layer set ──────────────────────
    // Key grammar: table : column : cell : component.
    // Columns own selectorMap(name) -> component_id, and every resolved
    // component_id resolves its own void* row/column layer through the column.
    struct rule_context
    {
        std::uint32_t row_key{};
        std::size_t visible_row{};
        std::size_t column{};
        std::string_view column_name{};
        std::uint32_t component_id{};
        std::string_view component_name{};
    };
    struct rule
    {
        std::string_view key{};
        void *state{};
        void (*apply)(void *, void *, const rule_context &){};
        std::size_t hits{};
    };
    struct background_state
    {
        glm::vec4 fill{};
        glm::vec4 border{};
        float radius{};
    };
    struct fill_state
    {
        glm::vec4 fill{};
    };
    struct label_state
    {
        glm::vec4 color{};
    };
    struct path_state
    {
        float width{};
        glm::vec4 color{};
    };

    const auto apply_background_style =
        +[](void *state, void *layer, const rule_context &) {
            const auto &style = *static_cast<background_state *>(state);
            auto &shape = *static_cast<shape_layer *>(layer);
            for (auto &color : shape.style.colors)
                color = style.fill;
            shape.style.border_color = style.border;
            shape.geometry.radii_px = glm::vec4{style.radius};
        };
    const auto apply_direct_fill =
        +[](void *state, void *layer, const rule_context &) {
            const auto &style = *static_cast<fill_state *>(state);
            auto &shape = *static_cast<shape_layer *>(layer);
            for (auto &color : shape.style.colors)
                color = style.fill;
        };
    const auto apply_label_color =
        +[](void *state, void *layer, const rule_context &) {
            const auto &style = *static_cast<label_state *>(state);
            auto &label = *static_cast<tex_layer *>(layer);
            label.style.color = style.color;
        };
    const auto apply_path_style =
        +[](void *state, void *layer, const rule_context &) {
            const auto &style = *static_cast<path_state *>(state);
            auto &path = *static_cast<path_layer *>(layer);
            path.geometry.width = style.width;
            path.style.color = style.color;
            path.style.color_b = style.color;
        };

    background_state selected_background_state{
        selected_fill, selected_border, selected_radius};
    fill_state direct_background_state{direct_fill};
    label_state label_state_value{label_override};
    path_state process_path_state{process_path_width, accents[0]};
    path_state resource_path_state{resource_path_width,
                                   resource_path_override};

    std::vector<rule> rules;
    rules.push_back(
        {std::string_view{"table:*:selected:background"},
         &selected_background_state, apply_background_style});
    rules.push_back(
        {std::string_view{"table:process:#4:background"},
         &direct_background_state, apply_direct_fill});
    rules.push_back(
        {std::string_view{"table:*:*:la*"}, &label_state_value,
         apply_label_color});
    rules.push_back(
        {std::string_view{"table:resources:*:spark*"},
         &resource_path_state, apply_path_style});
    rules.push_back(
        {std::string_view{"table:process:*:path"}, &process_path_state,
         apply_path_style});
    check("flow: selector route registers five keyed modification rules",
          rules.size() == 5);

    const std::array<probe::column_binding, 2> bindings{{
        probe::bind_column(process),
        probe::bind_column(resources),
    }};

    std::size_t invalid_rule_count = 0;
    bool mapping_failed = false;
    std::size_t selector_map_calls = 0;
    std::size_t id_to_component_calls = 0;
    std::size_t selector_applied = 0;
    for (rule &current_rule : rules)
    {
        const probe::selector_key parsed =
            probe::parse_selector_key(current_rule.key);
        if (!parsed.valid)
        {
            ++invalid_rule_count;
            continue;
        }
        if (!probe::glob_match(parsed.parts[0], "table"))
            continue;

        for (std::size_t row = 0; row < window.size(); ++row)
        {
            const std::uint32_t row_key = window.key(row);
            for (std::size_t column = 0; column < bindings.size(); ++column)
            {
                const probe::column_binding &binding = bindings[column];
                if (!probe::glob_match(parsed.parts[1], binding.name))
                    continue;
                const bool selected =
                    binding.cell_selected(binding.object, row_key);
                if (!probe::cell_key_matches(parsed.parts[2], row_key, row,
                                             selected))
                    continue;

                const auto entries = binding.entries(binding.object);
                for (const probe::selector_entry &entry : entries)
                {
                    if (!probe::glob_match(parsed.parts[3],
                                           entry.name.view()))
                        continue;
                    ++selector_map_calls;
                    const probe::component_id component =
                        binding.selector_map(binding.object, entry.name);
                    if (!component.valid())
                    {
                        mapping_failed = true;
                        continue;
                    }
                    void *layer = component.id_to_component(row, column);
                    ++id_to_component_calls;
                    if (layer == nullptr)
                    {
                        mapping_failed = true;
                        continue;
                    }
                    const rule_context context{
                        row_key,
                        row,
                        column,
                        binding.name,
                        entry.id,
                        entry.name.view(),
                    };
                    current_rule.apply(current_rule.state, layer, context);
                    ++current_rule.hits;
                    ++selector_applied;
                }
            }
        }
    }
    check("flow: every selector rule key has four colon-separated segments",
          invalid_rule_count == 0);
    check("flow: selectorMap + id_to_component resolve every matched target",
          !mapping_failed && selector_map_calls == id_to_component_calls &&
              selector_applied == selector_map_calls);
    check("flow: selector hits are selected backgrounds(3), direct(1), "
          "labels(8), resource sparklines(4), process paths(4)",
          rules.size() == 5 && rules[0].hits == 3 && rules[1].hits == 1 &&
              rules[2].hits == 8 && rules[3].hits == 4 &&
              rules[4].hits == 4);
    check("flow: exactly 20 column-mapped layers were modified",
          selector_map_calls == 20 && id_to_component_calls == 20 &&
              selector_applied == 20);

    // ── 5. Pre-submit layer cache after selector rules ──────────────────
    struct cache_entry
    {
        std::uint32_t row_key{};
        std::size_t visible_row{};
        std::size_t column{};
        std::uint32_t component_id{};
        std::string_view component{};
        probe::layer layer{};
    };
    std::vector<cache_entry> cache;
    cache.reserve(input_layers);
    const auto append_cell = [&](std::size_t row, std::size_t column,
                                 const probe::cell_layers &cell,
                                 std::uint32_t background_id,
                                 std::uint32_t label_id,
                                 std::uint32_t value_id,
                                 std::uint32_t path_id,
                                 std::string_view path_name) {
        const std::uint32_t row_key = window.key(row);
        cache.push_back({row_key, row, column, background_id, "background",
                         probe::layer{cell.background}});
        cache.push_back({row_key, row, column, label_id, "label",
                         probe::layer{cell.label}});
        cache.push_back({row_key, row, column, value_id, "value",
                         probe::layer{cell.value}});
        cache.push_back({row_key, row, column, path_id, path_name,
                         probe::layer{cell.path}});
    };
    for (std::size_t row = 0; row < window.size(); ++row)
    {
        append_cell(
            row, 0, process.cells[row],
            probe::process_column_tag::background_id,
            probe::process_column_tag::label_id,
            probe::process_column_tag::value_id,
            probe::process_column_tag::path_id, "path");
        append_cell(
            row, 1, resources.cells[row],
            probe::resources_column_tag::background_id,
            probe::resources_column_tag::label_id,
            probe::resources_column_tag::value_id,
            probe::resources_column_tag::path_id, "sparkline");
    }
    check("flow: pre-submit cache holds 32 final layers",
          cache.size() == 32);

    const auto find_cached =
        [&](std::uint32_t key, std::size_t column,
            std::string_view component) -> const probe::layer * {
        for (const cache_entry &entry : cache)
            if (entry.row_key == key && entry.column == column &&
                entry.component == component)
                return &entry.layer;
        return nullptr;
    };
    const auto cached_shape = [&](std::uint32_t key,
                                  std::size_t column) -> const shape_layer * {
        const probe::layer *layer =
            find_cached(key, column, "background");
        return layer ? &std::get<shape_layer>(*layer) : nullptr;
    };
    const auto cached_label = [&](std::uint32_t key,
                                  std::size_t column) -> const tex_layer * {
        const probe::layer *layer = find_cached(key, column, "label");
        return layer ? &std::get<tex_layer>(*layer) : nullptr;
    };
    const auto cached_path = [&](std::uint32_t key, std::size_t column,
                                 std::string_view component)
        -> const path_layer * {
        const probe::layer *layer = find_cached(key, column, component);
        return layer ? &std::get<path_layer>(*layer) : nullptr;
    };

    const shape_layer *cached_s8 = cached_shape(8, 0);
    const shape_layer *cached_s4 = cached_shape(4, 0);
    const shape_layer *cached_s10 = cached_shape(10, 0);
    const shape_layer *cached_r6 = cached_shape(6, 1);
    check("flow: cached backgrounds contain selected and direct results",
          cached_s8 && cached_s8->style.colors[0] == selected_fill &&
              cached_s4 && cached_s4->style.colors[0] == direct_fill &&
              cached_s10 &&
              cached_s10->style.colors[0] == backgrounds[0] &&
              cached_r6 && cached_r6->style.colors[0] == selected_fill);
    check("flow: direct rule overrides fill only; selected radius/border stay",
          cached_s8 && cached_s4 && cached_s10 &&
              cached_s8->geometry.radii_px ==
                  glm::vec4{selected_radius} &&
              cached_s4->geometry.radii_px ==
                  glm::vec4{selected_radius} &&
              cached_s4->style.border_color == selected_border &&
              cached_s10->geometry.radii_px == glm::vec4{base_radius});

    const tex_layer *cached_l4 = cached_label(4, 0);
    const tex_layer *cached_lr6 = cached_label(6, 1);
    const tex_layer *cached_l10 = cached_label(10, 0);
    check("flow: cached labels follow wildcard rule and column textures",
          cached_l4 && cached_l4->style.color == label_override &&
              cached_l4->texture.textureIndex ==
                  probe::process_column_tag::label_texture &&
              cached_lr6 && cached_lr6->style.color == label_override &&
              cached_lr6->texture.textureIndex ==
                  probe::resources_column_tag::label_texture &&
              cached_l10 && cached_l10->style.color == label_override);

    const path_layer *cached_p4 =
        cached_path(4, 0, "path");
    const path_layer *cached_pr6 =
        cached_path(6, 1, "sparkline");
    check("flow: path rules use per-column component names",
          cached_p4 &&
              cached_p4->geometry.width == process_path_width &&
              cached_p4->style.color == accents[0] &&
              cached_pr6 &&
              cached_pr6->geometry.width == resource_path_width &&
              cached_pr6->style.color == resource_path_override);

    // ── 6. Plan over the cache: batch optimization by layer program ─────
    struct submit_plan_batch
    {
        std::uint8_t phase{};
        std::size_t begin{};
        std::size_t count{};
    };
    struct submit_plan
    {
        std::vector<std::size_t> order{};
        std::vector<submit_plan_batch> batches{};
    };
    const auto phase_of = [](const probe::layer &layer) -> std::uint8_t {
        if (std::holds_alternative<shape_layer>(layer))
            return 0U;
        if (std::holds_alternative<tex_layer>(layer))
            return 1U;
        return 2U;
    };
    const auto make_submit_plan =
        [&](const std::vector<cache_entry> &entries) {
            submit_plan result{};
            result.order.resize(entries.size());
            for (std::size_t i = 0; i < entries.size(); ++i)
                result.order[i] = i;
            std::stable_sort(
                result.order.begin(), result.order.end(),
                [&](std::size_t lhs, std::size_t rhs) {
                    return phase_of(entries[lhs].layer) <
                           phase_of(entries[rhs].layer);
                });
            for (std::size_t i = 0; i < result.order.size();)
            {
                const std::uint8_t phase =
                    phase_of(entries[result.order[i]].layer);
                std::size_t end = i + 1;
                while (end < result.order.size() &&
                       phase_of(entries[result.order[end]].layer) == phase)
                    ++end;
                result.batches.push_back({phase, i, end - i});
                i = end;
            }
            return result;
        };

    const submit_plan planned = make_submit_plan(cache);
    check("flow: plan consumes all 32 cached layers",
          planned.order.size() == 32);
    check("flow: plan groups Shape/Texture/PathStroke batches as 8/16/8",
          planned.batches.size() == 3 &&
              planned.batches[0].phase == 0 &&
              planned.batches[0].begin == 0 &&
              planned.batches[0].count == 8 &&
              planned.batches[1].phase == 1 &&
              planned.batches[1].begin == 8 &&
              planned.batches[1].count == 16 &&
              planned.batches[2].phase == 2 &&
              planned.batches[2].begin == 24 &&
              planned.batches[2].count == 8);

    // ── 7. command::record_builder consumes the planned cache ──────────
    const auto pipeline = reinterpret_cast<VkPipeline>(
        static_cast<std::uintptr_t>(0x1000));
    const auto pipeline_layout = reinterpret_cast<VkPipelineLayout>(
        static_cast<std::uintptr_t>(0x2000));
    const auto descriptor_set = reinterpret_cast<VkDescriptorSet>(
        static_cast<std::uintptr_t>(0x3000));
    const VkViewport viewport{0.0F, 0.0F, 800.0F, 600.0F, 0.0F, 1.0F};
    const VkRect2D scissor{{0, 0}, {800, 600}};
    const auto configure = [&](command::record_builder &builder) {
        builder.begin_rendering(command::rendering_info{});
        builder.setPipeline(pipeline);
        builder.setPipelineLayout(pipeline_layout);
        builder.setDescriptorSet(descriptor_set);
        builder.setViewport(viewport);
        builder.setScissor(scissor);
        builder.setCameraIndex(1);
        builder.setDynamicUI(true);
        builder.setMesh(kQuadMesh);
    };
    const auto add_layers = [&](command::record_builder &builder,
                                const auto &order) {
        for (const std::size_t index : order)
            std::visit(
                [&](const auto &typed) {
                    builder.addInsteance(
                        shader_instance::assemble(typed));
                },
                cache[index].layer);
    };

    command::record_builder unbatched{};
    configure(unbatched);
    for (const cache_entry &entry : cache)
        std::visit(
            [&](const auto &typed) {
                unbatched.addInsteance(
                    shader_instance::assemble(typed));
            },
            entry.layer);
    unbatched.active_inter().trySubmit();
    unbatched.end_rendering();
    const auto unbatched_scopes = unbatched.scopes_view();
    std::size_t unbatched_commands = 0;
    if (unbatched_scopes.size() == 1)
        unbatched_commands =
            unbatched.inters[unbatched_scopes[0].inter].commands.size();
    check("flow: unbatched cell-order cache would issue 24 commands",
          unbatched_scopes.size() == 1 && unbatched_commands == 24);

    command::record_builder submitted{};
    configure(submitted);
    add_layers(submitted, planned.order);
    submitted.active_inter().trySubmit();
    submitted.end_rendering();
    const auto scopes = submitted.scopes_view();
    std::size_t planned_commands = 0;
    check("flow: submitted command stream has one rendering scope",
          scopes.size() == 1);
    if (!scopes.empty())
    {
        const auto &rec = submitted.inters[scopes[0].inter];
        planned_commands = rec.commands.size();
        check("flow: planned stream has three commands/constants",
              rec.commands.size() == 3 && rec.constants.size() == 3);
        if (rec.commands.size() == 3 && rec.constants.size() == 3)
        {
            check("flow: command batches match plan counts 8/16/8",
                  rec.commands[0].instanceCount == 8U &&
                      rec.commands[1].instanceCount == 16U &&
                      rec.commands[2].instanceCount == 8U);
            check("flow: command programs are Shape, TexQuad, PathStroke",
                  rec.constants[0].program ==
                          shader_data::program_value<
                              shader_data::Shape>() &&
                      rec.constants[1].program ==
                          shader_data::program_value<
                              shader_data::TexQuad>() &&
                      rec.constants[2].program ==
                          shader_data::program_value<
                              shader_data::PathStroke>());
            check("flow: command heap offsets follow the plan batches",
                  rec.constants[0].address_offset == 0 &&
                      rec.constants[1].address_offset ==
                          8 * sizeof(shader_data::Shape) &&
                      rec.constants[2].address_offset ==
                          8 * sizeof(shader_data::Shape) +
                              16 * sizeof(shader_data::TexQuad));
            check("flow: every indirect command uses the quad mesh",
                  rec.commands[0].indexCount == kQuadMesh.indexCount &&
                      rec.commands[1].indexCount == kQuadMesh.indexCount &&
                      rec.commands[2].indexCount == kQuadMesh.indexCount);
        }
        check("flow: command data is committed",
              rec.pendingData.empty() && rec.begin_info.has_value());
        check("flow: one draw item with three indirect commands",
              rec.draws.size() == 1 &&
                  rec.draws[0].data_ranges.draw_count() == 3);
        if (rec.draws.size() == 1)
            check("flow: fixed draw state is attached",
                  rec.draws[0].draw_state.valid() &&
                      rec.draws[0].draw_state.cameraIndex == 1 &&
                      rec.draws[0].draw_state.dynamic_ui);

        constexpr std::size_t shape_count = 8;
        constexpr std::size_t tex_count = 16;
        constexpr std::size_t path_count = 8;
        constexpr std::size_t shape_bytes =
            shape_count * sizeof(shader_data::Shape);
        constexpr std::size_t tex_bytes =
            tex_count * sizeof(shader_data::TexQuad);
        constexpr std::size_t path_bytes =
            path_count * sizeof(shader_data::PathStroke);
        check("flow: heap bytes equal the planned instance data",
              submitted.heap.size() ==
                  shape_bytes + tex_bytes + path_bytes);

        if (submitted.heap.size() == shape_bytes + tex_bytes + path_bytes)
        {
            const auto read_shape = [&](std::size_t index) {
                return submitted.heap.read<shader_data::Shape>(
                    index * sizeof(shader_data::Shape));
            };
            const auto read_tex = [&](std::size_t index) {
                return submitted.heap.read<shader_data::TexQuad>(
                    shape_bytes + index * sizeof(shader_data::TexQuad));
            };
            const auto read_path = [&](std::size_t index) {
                return submitted.heap.read<shader_data::PathStroke>(
                    shape_bytes + tex_bytes +
                    index * sizeof(shader_data::PathStroke));
            };

            const auto s0 = read_shape(0);
            const auto s1 = read_shape(1);
            const auto s2 = read_shape(2);
            const auto s5 = read_shape(5);
            const auto s6 = read_shape(6);
            check("flow: final shape batch has selected/direct/base colors",
                  s0.colors[0] == backgrounds[0] &&
                      s1.colors[0] == backgrounds[1] &&
                      s2.colors[0] == selected_fill &&
                      s5.colors[0] == selected_fill &&
                      s6.colors[0] == direct_fill);
            check("flow: final shape batch keeps selector precedence",
                  s0.radii_px == glm::vec4{base_radius} &&
                      s0.border_color == base_border &&
                      s2.radii_px == glm::vec4{selected_radius} &&
                      s2.border_color == selected_border &&
                      s6.radii_px == glm::vec4{selected_radius} &&
                      s6.border_color == selected_border);

            const rect cell0 = cell_rect_of(0, 0);
            const rect cell1 = cell_rect_of(0, 1);
            const glm::mat4 model0 = model_for(cell0);
            const glm::mat4 model1 = model_for(cell1);
            const auto approx = [](float a, float b) {
                return std::abs(a - b) <= 1.0e-6F;
            };
            check("flow: final shape px_size comes from table layout",
                  s0.px_size == glm::vec2{cell0.w, cell0.h} &&
                      s1.px_size == glm::vec2{cell1.w, cell1.h});
            check("flow: final shape translation comes from widget+table layout",
                  approx(s0.model[3][0], model0[3][0]) &&
                      approx(s0.model[3][1], model0[3][1]) &&
                      approx(s1.model[3][0], model1[3][0]) &&
                      approx(s1.model[3][1], model1[3][1]));

            const auto t0 = read_tex(0);
            const auto t1 = read_tex(1);
            const auto t2 = read_tex(2);
            const auto t3 = read_tex(3);
            const auto t4 = read_tex(4);
            check("flow: final labels are modified, values stay untouched",
                  t0.color == label_override &&
                      t2.color == label_override &&
                      t4.color == label_override &&
                      t1.color == accents[0] &&
                      t3.color == accents[1]);
            check("flow: final label textures come from column metadata",
                  t0.textureIndex ==
                          probe::process_column_tag::label_texture &&
                      t2.textureIndex ==
                          probe::resources_column_tag::label_texture &&
                      t1.textureIndex == 0 && t3.textureIndex == 0);
            const rect label0_rect =
                component_rects_of(cell0).label;
            const glm::mat4 label0_model = model_for(label0_rect);
            check("flow: final label px_size/model come from table layout",
                  t0.px_size ==
                          glm::vec2{label0_rect.w, label0_rect.h} &&
                      approx(t0.model[3][0], label0_model[3][0]) &&
                      approx(t0.model[3][1], label0_model[3][1]));

            const auto p0 = read_path(0);
            const auto p1 = read_path(1);
            const auto p2 = read_path(2);
            check("flow: final path batch follows per-column selector rules",
                  p0.width == process_path_width &&
                      p0.color == accents[0] &&
                      p1.width == resource_path_width &&
                      p1.color == resource_path_override &&
                      p2.width == process_path_width);
            const float raw_v =
                static_cast<float>(
                    (sizes[window.key(0)] / 1000) % 12) /
                11.0F;
            check("flow: final path points consume raw backend row data",
                  p0.point_count == 3U &&
                      approx(p0.points[1].y, 1.0F - raw_v));
            const rect path0_rect =
                component_rects_of(cell0).path;
            check("flow: final path px_size comes from table layout",
                  p0.px_size ==
                      glm::vec2{path0_rect.w, path0_rect.h});
        }
    }

    std::println(
        "[submit-flow] raw={} view={} window={} | cells={} inputs={} | "
        "rules={} selector targets={}",
        kRows, view.size(), window.size(), input_cells, input_layers,
        rules.size(), selector_applied);
    std::println(
        "[submit-flow] cache={} plan_batches={} | unbatched commands={} "
        "planned commands={} | final batch counts shape/text/path=8/16/8",
        cache.size(), planned.batches.size(), unbatched_commands,
        planned_commands);
    std::println(
        "[submit-flow] selector/column layout: ids P=0..3 R=4..7; widget "
        "frame=({},{},{},{}) col_w=({},{}) row_h={}",
        widget.frame.x, widget.frame.y, widget.frame.w, widget.frame.h,
        table.column_w[0], table.column_w[1], table.row_h);

    if (fails != 0)
        std::println("[selftest] layer submit pipeline: {} failed", fails);
    else
        std::println("[selftest] layer submit pipeline: all passed");
    return fails;
}

// ═══════════════════════════════════════════════════════════════════════════
// submit_framework
//
// 目标：把“任意 row_type + 任意 view_type 规则 + 任意 column selector”的
// 表格提交路径，收束成一个由概念约束主干、由类型擦除实现组合的框架。
//
// 主线（编译期概念）：
//   RowSource<Source>
//     -> row_type
//     -> ViewRule(source) -> RowView（结果类型运行期擦除）
//     -> TableLayout::cell(row, column)
//     -> ColumnModel（列对象运行期擦除）
//     -> CellModel（列内 cell 的组件运行期擦除）
//     -> delayed selector rules（owning std::move_only_function）
//     -> submit cache -> batch plan -> command::record_builder
//
// 自定义点：
//   RowSource : 表数据怎么按 row_key 访问，row_type 是什么。
//   ViewRule  : 过滤/排序/limit/window 产生哪种 view_type。
//   TableLayout : widget 信息 + 表布局配置如何给出 cell_rect。
//   ColumnModel : 列的 selector 名映射、cell 集合、cell 生成与访问。
//   CellModel   : cell 内组件的存储、按组件 id 取层、同步遍历组件。
//   layer_adapter<Layer> : 某类层如何进入批量 key，如何提交到 record_builder。
//   add_rule    : 选择器键 + 延迟修改回调。
//
// 类型擦除层次：
//   - view_type 结果 -> any_row_view（OO）
//   - column      -> column_base<Row, Layout>（OO）
//   - cell 组件   -> void* + layer_ops*（按层类型定制的函数表）
//   - selector rule callback -> owning std::move_only_function
//   - component selector id -> component_id handle -> id_to_component(row,column)
// 同步、非拥有的 cell 组件访问使用 std::function_ref，绝不把它存进延迟规则。
//
// selector key 语法：table : column : cell : component，支持 '*' 和 '?'。
// cell 过滤支持 selected / odd / even / #<row_key>。
// ═══════════════════════════════════════════════════════════════════════════
namespace submit_framework
{
    using static_string = mcs::vulkan::meta::static_string;
    using row_key = std::uint32_t;

    inline constexpr std::uint32_t invalid_component =
        std::numeric_limits<std::uint32_t>::max();

    struct cell_rect
    {
        float x{};
        float y{};
        float w{};
        float h{};
    };

    // 框架拥有的 row 身份；row 的内容通过 RowSource::row(key) 取得。
    struct row_ref
    {
        row_key key{};
        std::size_t visible_row{};
    };

    struct cell_slot
    {
        row_ref row{};
        std::size_t column{};
        cell_rect rect{};
    };

    // 层的最终出口由这个窄接口擦除。流水线/selector/column 不依赖具体
    // Shape/TexQuad/PathStroke，只把已组装好的层交给 sink；sink 可以是
    // record_builder，也可以是 table::draw_context 的适配器。
    class layer_sink
    {
      public:
        virtual ~layer_sink() = default;
        virtual void submit(const shader_data::Shape &) = 0;
        virtual void submit(const shader_data::TexQuad &) = 0;
        virtual void submit(const shader_data::PathStroke &) = 0;
    };

    class record_builder_layer_sink final : public layer_sink
    {
      public:
        explicit record_builder_layer_sink(
            command::record_builder &builder) noexcept
            : builder_(builder)
        {
        }

        void submit(const shader_data::Shape &instance) override
        {
            builder_.addInsteance(instance);
        }
        void submit(const shader_data::TexQuad &instance) override
        {
            builder_.addInsteance(instance);
        }
        void submit(const shader_data::PathStroke &instance) override
        {
            builder_.addInsteance(instance);
        }

      private:
        command::record_builder &builder_;
    };

    // 一层怎么进提交流，完全由该层的 adapter 决定。batch_key 只表达排序分组，
    // 框架不知道它对应 Shape / TexQuad / PathStroke 中的哪一种；submit 只把
    // 该层的产物送进薄 sink 接口。
    struct layer_ops
    {
        std::uint32_t batch_key{};
        void (*submit)(const void *, layer_sink &){};
    };

    struct component_view
    {
        std::uint32_t id{};
        void *layer{};
        const layer_ops *ops{};
    };

    // 层类型适配器：主模板故意不定义，由模型侧按层类型特化。
    template <class Layer>
    struct layer_adapter;

    template <class Layer>
    inline constexpr layer_ops layer_ops_for{
        layer_adapter<Layer>::batch_key,
        +[](const void *raw, layer_sink &sink) {
            layer_adapter<Layer>::submit(
                *static_cast<const Layer *>(raw), sink);
        },
    };

    struct selector_entry
    {
        static_string name{};
        std::uint32_t id{};
    };

    // selectorMap 返回的组件句柄。组件 id 是列内局部值，句柄记住了创建它的
    // 列，所以同一数字在不同列里不会串线。
    struct component_id
    {
        std::uint32_t value{invalid_component};
        void *owner{};
        void *(*resolve)(void *, std::uint32_t, std::size_t,
                          std::size_t){};

        [[nodiscard]] bool valid() const noexcept
        {
            return resolve != nullptr && value != invalid_component;
        }

        [[nodiscard]] void *id_to_component(std::size_t row,
                                            std::size_t column) const
        {
            return resolve ? resolve(owner, value, row, column) : nullptr;
        }
    };

    template <class Cell>
    concept CellModel = requires(Cell &cell, std::uint32_t id,
                                 std::function_ref<void(component_view)> visit) {
        { cell.component(id) } -> std::convertible_to<void *>;
        { cell.visitComponents(visit) } -> std::same_as<void>;
    };

    template <class Source>
    concept RowSource = requires(const Source &source, row_key key) {
        typename Source::row_type;
        { source.size() } -> std::convertible_to<std::size_t>;
        {
            source.row(key)
        } -> std::convertible_to<const typename Source::row_type &>;
    };

    template <class Layout>
    concept TableLayout = requires(const Layout &layout,
                                   std::size_t visible_row,
                                   std::size_t column) {
        { layout.cell(visible_row, column) } -> std::convertible_to<cell_rect>;
    };

    template <class View>
    concept RowView = requires(const View &view, std::size_t i) {
        { view.size() } -> std::convertible_to<std::size_t>;
        { view.key(i) } -> std::convertible_to<row_key>;
    };

    template <class Rule, class Source>
    concept ViewRule =
        RowSource<Source> &&
        requires(const std::remove_cvref_t<Rule> &rule, const Source &source) {
            { rule(source) } -> RowView;
        };

    template <class Column, class Row, class Layout>
    concept ColumnModel =
        requires(const Column &column, row_key key, static_string name) {
            typename Column::row_type;
            typename Column::cell_type;
            requires std::same_as<typename Column::row_type, Row>;
            requires CellModel<typename Column::cell_type>;
            { column.name() } -> std::convertible_to<std::string_view>;
            {
                column.selectorEntries()
            } -> std::convertible_to<std::span<const selector_entry>>;
            {
                column.selectorId(name)
            } -> std::same_as<std::optional<std::uint32_t>>;
            { column.cellSelected(key) } -> std::convertible_to<bool>;
        } &&
        requires(Column &column, const Row &row, const cell_slot &slot,
                 const Layout &layout, std::size_t visible_row) {
            { column.buildCell(row, slot, layout) } -> std::same_as<void>;
            {
                column.cellAt(visible_row)
            } -> std::same_as<typename Column::cell_type &>;
        };

    // 可复用的 cell 模型：组件类型由列决定，组件顺序即 tuple 顺序，组件 id 由
    // 列填写。组件遍历只提供同步 std::function_ref，不拥有回调。
    template <class... Layers>
    struct cell_model
    {
        using tuple_type = std::tuple<Layers...>;
        static constexpr std::size_t component_count = sizeof...(Layers);

        tuple_type layers{};
        std::array<std::uint32_t, component_count> component_ids{};

        template <class... L>
        requires (sizeof...(L) == component_count)
        void set_layers(L &&...items)
        {
            layers = std::make_tuple(std::forward<L>(items)...);
        }

        void set_component_ids(
            std::array<std::uint32_t, component_count> ids) noexcept
        {
            component_ids = ids;
        }

        template <std::size_t... I>
        [[nodiscard]] void *component_impl(
            std::uint32_t id, std::index_sequence<I...>) noexcept
        {
            void *found = nullptr;
            ((component_ids[I] == id
                  ? static_cast<void>(found =
                                          static_cast<void *>(
                                              &std::get<I>(layers)))
                  : static_cast<void>(0)),
             ...);
            return found;
        }

        [[nodiscard]] void *component(std::uint32_t id) noexcept
        {
            return component_impl(
                id, std::index_sequence_for<Layers...>{});
        }

        template <std::size_t... I>
        [[nodiscard]] const void *component_impl(
            std::uint32_t id, std::index_sequence<I...>) const noexcept
        {
            const void *found = nullptr;
            ((component_ids[I] == id
                  ? static_cast<void>(found =
                                          static_cast<const void *>(
                                              &std::get<I>(layers)))
                  : static_cast<void>(0)),
             ...);
            return found;
        }

        [[nodiscard]] const void *component(std::uint32_t id) const noexcept
        {
            return component_impl(
                id, std::index_sequence_for<Layers...>{});
        }

        template <std::size_t... I>
        void visit_impl(std::function_ref<void(component_view)> visit,
                        std::index_sequence<I...>)
        {
            (visit(component_view{
                 component_ids[I],
                 static_cast<void *>(&std::get<I>(layers)),
                 &layer_ops_for<std::remove_cvref_t<
                     std::tuple_element_t<I, tuple_type>>>,
             }),
             ...);
        }

        void visitComponents(std::function_ref<void(component_view)> visit)
        {
            visit_impl(visit, std::index_sequence_for<Layers...>{});
        }
    };

    struct rule_context
    {
        row_ref row{};
        std::size_t column{};
        cell_rect rect{};
        std::string_view column_name{};
        std::uint32_t component_id{};
        std::string_view component_name{};
    };

    // view 结果只有 size/key 进主干，具体 view_type 在 set_view_rule 时擦除。
    class any_row_view
    {
      public:
        virtual ~any_row_view() = default;
        [[nodiscard]] virtual std::size_t size() const = 0;
        [[nodiscard]] virtual row_key key(std::size_t i) const = 0;
    };

    template <class View>
    class row_view_model final : public any_row_view
    {
      public:
        explicit row_view_model(View view) : view_(std::move(view)) {}

        [[nodiscard]] std::size_t size() const override
        {
            return static_cast<std::size_t>(view_.size());
        }

        [[nodiscard]] row_key key(std::size_t i) const override
        {
            return static_cast<row_key>(view_.key(i));
        }

      private:
        View view_;
    };

    // 列的类型擦除接口。模型侧只负责局部 selector id、cell 生成与 cell 存储；
    // 框架在这里统一提供 selectorMap -> component_id 与
    // handle.id_to_component(row,column) 的中间层。
    template <class Row, class Layout>
    class column_base
    {
      public:
        using row_type = Row;
        using layout_type = Layout;
        virtual ~column_base() = default;

        [[nodiscard]] virtual std::string_view name() const = 0;
        [[nodiscard]] virtual std::span<const selector_entry>
        selectorEntries() const = 0;
        [[nodiscard]] virtual std::optional<std::uint32_t> selectorId(
            static_string name) const = 0;
        [[nodiscard]] virtual bool cellSelected(row_key key) const = 0;
        virtual void buildCell(const Row &row, const cell_slot &slot,
                               const Layout &layout) = 0;
        [[nodiscard]] virtual void *resolveComponent(
            std::uint32_t id, std::size_t visible_row) = 0;
        virtual void visitComponents(
            std::size_t visible_row,
            std::function_ref<void(component_view)> visit) = 0;

        [[nodiscard]] component_id selectorMap(static_string name)
        {
            const std::optional<std::uint32_t> id = selectorId(name);
            if (!id.has_value())
                return {};
            return component_id{*id, this, &resolve_thunk};
        }

        [[nodiscard]] void *id_to_component(std::uint32_t id,
                                            std::size_t row,
                                            std::size_t column)
        {
            if (column != column_index_)
                return nullptr;
            return resolveComponent(id, row);
        }

        void setColumnIndex(std::size_t index) noexcept
        {
            column_index_ = index;
        }

        [[nodiscard]] std::size_t columnIndex() const noexcept
        {
            return column_index_;
        }

      private:
        [[nodiscard]] static void *resolve_thunk(
            void *owner, std::uint32_t id, std::size_t row,
            std::size_t column)
        {
            return static_cast<column_base *>(owner)->id_to_component(
                id, row, column);
        }

        std::size_t column_index_{};
    };

    template <class Column, class Row, class Layout>
    requires ColumnModel<Column, Row, Layout>
    class column_adapter final : public column_base<Row, Layout>
    {
      public:
        explicit column_adapter(Column column)
            : column_(std::move(column))
        {
        }

        [[nodiscard]] std::string_view name() const override
        {
            return column_.name();
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const override
        {
            return column_.selectorEntries();
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string name) const override
        {
            return column_.selectorId(name);
        }

        [[nodiscard]] bool cellSelected(row_key key) const override
        {
            return column_.cellSelected(key);
        }

        void buildCell(const Row &row, const cell_slot &slot,
                       const Layout &layout) override
        {
            column_.buildCell(row, slot, layout);
        }

        [[nodiscard]] void *resolveComponent(
            std::uint32_t id, std::size_t visible_row) override
        {
            return column_.cellAt(visible_row).component(id);
        }

        void visitComponents(
            std::size_t visible_row,
            std::function_ref<void(component_view)> visit) override
        {
            column_.cellAt(visible_row).visitComponents(visit);
        }

      private:
        Column column_;
    };

    struct selector_rule
    {
        std::string key{};
        // 延迟规则必须自己拥有状态，不能保存 std::function_ref。
        std::move_only_function<void(void *, const rule_context &)> apply{};
        std::size_t hits{};
    };

    struct cache_entry
    {
        row_ref row{};
        std::size_t column{};
        std::uint32_t component_id{};
        const void *layer{};
        const layer_ops *ops{};
    };

    struct plan_batch
    {
        std::uint32_t batch_key{};
        std::size_t begin{};
        std::size_t count{};
    };

    struct prepare_stats
    {
        std::size_t visible_rows{};
        std::size_t cells{};
        std::size_t cache_entries{};
        std::size_t batches{};
        std::size_t selector_map_calls{};
        std::size_t id_to_component_calls{};
        std::size_t selector_applied{};
        std::vector<std::size_t> rule_hits{};
    };

    inline constexpr bool glob_match(std::string_view pattern,
                                     std::string_view text) noexcept
    {
        std::size_t p = 0;
        std::size_t t = 0;
        std::size_t star = std::string_view::npos;
        std::size_t retry = 0;
        while (t < text.size())
        {
            if (p < pattern.size() &&
                (pattern[p] == '?' || pattern[p] == text[t]))
            {
                ++p;
                ++t;
            }
            else if (p < pattern.size() && pattern[p] == '*')
            {
                star = p++;
                retry = t;
            }
            else if (star != std::string_view::npos)
            {
                p = star + 1;
                t = ++retry;
            }
            else
            {
                return false;
            }
        }
        while (p < pattern.size() && pattern[p] == '*')
            ++p;
        return p == pattern.size();
    }

    struct selector_key
    {
        std::array<std::string_view, 4> parts{};
        bool valid{};
    };

    inline constexpr selector_key parse_selector_key(
        std::string_view key) noexcept
    {
        selector_key out{};
        std::size_t start = 0;
        std::size_t count = 0;
        for (std::size_t i = 0; i <= key.size(); ++i)
        {
            if (i != key.size() && key[i] != ':')
                continue;
            if (count >= out.parts.size() || i == start)
                return {};
            out.parts[count++] = key.substr(start, i - start);
            start = i + 1;
        }
        out.valid = count == out.parts.size();
        return out;
    }

    inline bool cell_key_matches(std::string_view pattern,
                                 row_key key,
                                 std::size_t visible_row,
                                 bool selected)
    {
        if (selected && glob_match(pattern, "selected"))
            return true;
        if ((visible_row & 1U) != 0U)
        {
            if (glob_match(pattern, "odd"))
                return true;
        }
        else if (glob_match(pattern, "even"))
        {
            return true;
        }
        return glob_match(pattern, std::format("#{}", key));
    }

    // 表提交流水线：row_type/layout 编译期显式，view 结果、列、延迟规则与
    // 组件层运行期擦除。模板参数只承担主干输入概念，不承担定制对象种类。
    template <class Source, class Layout>
    requires RowSource<Source> && TableLayout<Layout> &&
             std::move_constructible<Source> &&
             std::move_constructible<Layout>
    class submit_pipeline
    {
      public:
        using row_type = typename Source::row_type;
        using source_type = Source;
        using layout_type = Layout;

        submit_pipeline(Source source, Layout layout,
                        std::string_view table_name = "table")
            : source_(std::make_unique<Source>(std::move(source))),
              layout_(std::move(layout)),
              table_name_(table_name)
        {
        }

        submit_pipeline(const submit_pipeline &) = delete;
        submit_pipeline &operator=(const submit_pipeline &) = delete;
        submit_pipeline(submit_pipeline &&) = default;
        submit_pipeline &operator=(submit_pipeline &&) = default;

        template <class Rule>
        requires ViewRule<Rule, Source>
        void set_view_rule(Rule &&rule)
        {
            using rule_type = std::remove_cvref_t<Rule>;
            using view_type = std::remove_cvref_t<
                std::invoke_result_t<const rule_type &, const Source &>>;
            static_assert(RowView<view_type>);
            auto view = std::forward<Rule>(rule)(*source_);
            view_ = std::make_unique<row_view_model<view_type>>(
                std::move(view));
            prepared_ = false;
        }

        // 已经由宿主算好的 row view（例如 table 的可见窗口）可以直接注入。
        // 结果类型仍在边界处擦除，主干只需要 size/key。
        template <class View>
        requires RowView<std::remove_cvref_t<View>>
        void set_view(View &&view)
        {
            using view_type = std::remove_cvref_t<View>;
            view_ = std::make_unique<row_view_model<view_type>>(
                std::forward<View>(view));
            prepared_ = false;
        }

        void set_layout(Layout layout)
        requires std::assignable_from<Layout &, Layout>
        {
            layout_ = std::move(layout);
            prepared_ = false;
        }

        template <class Column>
        requires ColumnModel<std::remove_cvref_t<Column>, row_type, Layout> &&
                 std::constructible_from<std::remove_cvref_t<Column>, Column>
        void add_column(Column &&column)
        {
            using column_type = std::remove_cvref_t<Column>;
            auto adapter =
                std::make_unique<column_adapter<column_type, row_type, Layout>>(
                    std::forward<Column>(column));
            adapter->setColumnIndex(columns_.size());
            columns_.push_back(std::move(adapter));
            prepared_ = false;
        }

        template <class Callback>
        requires std::invocable<Callback &, void *, const rule_context &>
        void add_rule(std::string_view key, Callback &&callback)
        {
            if (!parse_selector_key(key).valid)
                throw std::invalid_argument(
                    "submit_pipeline: selector must have four segments");
            selector_rule rule;
            rule.key = std::string{key};
            rule.apply =
                std::move_only_function<void(void *, const rule_context &)>(
                    std::forward<Callback>(callback));
            rules_.push_back(std::move(rule));
            prepared_ = false;
        }

        [[nodiscard]] std::size_t view_size() const noexcept
        {
            return view_ ? view_->size() : 0U;
        }

        [[nodiscard]] row_key view_key(std::size_t visible_row) const
        {
            if (!view_)
                throw std::logic_error("submit_pipeline: no view");
            return view_->key(visible_row);
        }

        [[nodiscard]] std::size_t column_count() const noexcept
        {
            return columns_.size();
        }

        [[nodiscard]] std::size_t rule_count() const noexcept
        {
            return rules_.size();
        }

        [[nodiscard]] std::string_view table_name() const noexcept
        {
            return table_name_;
        }

        [[nodiscard]] bool prepared() const noexcept
        {
            return prepared_;
        }

        void prepare()
        {
            if (!view_)
                throw std::logic_error(
                    "submit_pipeline: view rule is not set");
            stats_ = prepare_stats{};
            for (selector_rule &rule : rules_)
                rule.hits = 0;
            build_cells();
            validate_cells();
            apply_rules();
            build_cache();
            build_plan();
            const std::size_t visible_rows = view_->size();
            stats_.visible_rows = visible_rows;
            stats_.cells = visible_rows * columns_.size();
            stats_.cache_entries = cache_.size();
            stats_.batches = plan_batches_.size();
            stats_.rule_hits.resize(rules_.size());
            for (std::size_t i = 0; i < rules_.size(); ++i)
                stats_.rule_hits[i] = rules_[i].hits;
            prepared_ = true;
        }

        void submit(layer_sink &sink)
        {
            if (!prepared_)
                prepare();
            for (const std::size_t index : plan_order_)
            {
                const cache_entry &entry = cache_[index];
                entry.ops->submit(entry.layer, sink);
            }
        }

        void submit(command::record_builder &builder)
        {
            record_builder_layer_sink sink{builder};
            submit(static_cast<layer_sink &>(sink));
        }

        [[nodiscard]] std::span<const cache_entry> cache() const noexcept
        {
            return {cache_.data(), cache_.size()};
        }

        [[nodiscard]] std::span<const plan_batch> batches() const noexcept
        {
            return {plan_batches_.data(), plan_batches_.size()};
        }

        [[nodiscard]] std::span<const std::size_t> order() const noexcept
        {
            return {plan_order_.data(), plan_order_.size()};
        }

        [[nodiscard]] const prepare_stats &stats() const noexcept
        {
            return stats_;
        }

      private:
        void build_cells()
        {
            for (std::size_t row = 0; row < view_->size(); ++row)
            {
                const row_key key = view_->key(row);
                const row_type &record = source_->row(key);
                for (std::size_t column = 0; column < columns_.size();
                     ++column)
                {
                    cell_slot slot{};
                    slot.row.key = key;
                    slot.row.visible_row = row;
                    slot.column = column;
                    slot.rect = layout_.cell(row, column);
                    columns_[column]->buildCell(record, slot, layout_);
                }
            }
        }

        void apply_rules()
        {
            for (selector_rule &rule : rules_)
            {
                const selector_key parsed = parse_selector_key(rule.key);
                if (!parsed.valid ||
                    !glob_match(parsed.parts[0], table_name_))
                    continue;

                for (std::size_t row = 0; row < view_->size(); ++row)
                {
                    const row_key key = view_->key(row);
                    for (std::size_t column = 0; column < columns_.size();
                         ++column)
                    {
                        column_base<row_type, Layout> &current =
                            *columns_[column];
                        if (!glob_match(parsed.parts[1], current.name()))
                            continue;
                        const bool selected = current.cellSelected(key);
                        if (!cell_key_matches(parsed.parts[2], key, row,
                                              selected))
                            continue;

                        const cell_slot slot{
                            row_ref{key, row},
                            column,
                            layout_.cell(row, column),
                        };
                        const std::span<const selector_entry> entries =
                            current.selectorEntries();
                        for (const selector_entry &entry : entries)
                        {
                            if (!glob_match(parsed.parts[3],
                                            entry.name.view()))
                                continue;
                            ++stats_.selector_map_calls;
                            const component_id component =
                                current.selectorMap(entry.name);
                            if (!component.valid())
                                throw std::runtime_error(
                                    "submit_pipeline: selectorMap failed");
                            void *layer =
                                component.id_to_component(row, column);
                            ++stats_.id_to_component_calls;
                            if (layer == nullptr)
                                throw std::runtime_error(
                                    "submit_pipeline: id_to_component failed");
                            const rule_context context{
                                .row = {key, row},
                                .column = column,
                                .rect = slot.rect,
                                .column_name = current.name(),
                                .component_id = entry.id,
                                .component_name = entry.name.view(),
                            };
                            rule.apply(layer, context);
                            ++stats_.selector_applied;
                            ++rule.hits;
                        }
                    }
                }
            }
        }

        // 组件 id 只在单个 cell 内有意义。若同一 cell 内出现重复 id，
        // id_to_component 将产生歧义；在规则应用前拒绝，而不是让 cache /
        // 规则命中路径去猜。
        void validate_cells()
        {
            std::vector<std::uint32_t> seen;
            for (std::size_t row = 0; row < view_->size(); ++row)
            {
                for (std::size_t column = 0; column < columns_.size();
                     ++column)
                {
                    seen.clear();
                    auto visitor = [&](component_view component) {
                        if (component.id == invalid_component)
                            throw std::runtime_error(
                                "submit_pipeline: invalid component id in cell");
                        if (std::find(seen.begin(), seen.end(),
                                      component.id) != seen.end())
                            throw std::runtime_error(
                                "submit_pipeline: duplicate component id in cell");
                        seen.push_back(component.id);
                    };
                    const std::function_ref<void(component_view)> callback =
                        visitor;
                    columns_[column]->visitComponents(row, callback);
                }
            }
        }

        void build_cache()
        {
            cache_.clear();
            for (std::size_t row = 0; row < view_->size(); ++row)
            {
                const row_key key = view_->key(row);
                for (std::size_t column = 0; column < columns_.size();
                     ++column)
                {
                    auto visitor = [&](component_view component) {
                        if (component.layer == nullptr ||
                            component.ops == nullptr)
                            return;
                        cache_.push_back(cache_entry{
                            .row = {key, row},
                            .column = column,
                            .component_id = component.id,
                            .layer = component.layer,
                            .ops = component.ops,
                        });
                    };
                    const std::function_ref<void(component_view)> callback =
                        visitor;
                    columns_[column]->visitComponents(row, callback);
                }
            }
        }

        void build_plan()
        {
            plan_order_.resize(cache_.size());
            for (std::size_t i = 0; i < cache_.size(); ++i)
                plan_order_[i] = i;
            std::stable_sort(
                plan_order_.begin(), plan_order_.end(),
                [&](std::size_t lhs, std::size_t rhs) {
                    return cache_[lhs].ops->batch_key <
                           cache_[rhs].ops->batch_key;
                });
            plan_batches_.clear();
            for (std::size_t begin = 0; begin < plan_order_.size();)
            {
                const std::uint32_t batch_key =
                    cache_[plan_order_[begin]].ops->batch_key;
                std::size_t end = begin + 1;
                while (end < plan_order_.size() &&
                       cache_[plan_order_[end]].ops->batch_key == batch_key)
                    ++end;
                plan_batches_.push_back(
                    {batch_key, begin, end - begin});
                begin = end;
            }
        }

        std::unique_ptr<Source> source_;
        Layout layout_;
        std::string table_name_;
        std::unique_ptr<any_row_view> view_;
        std::vector<std::unique_ptr<column_base<row_type, Layout>>>
            columns_;
        std::vector<selector_rule> rules_;
        std::vector<cache_entry> cache_;
        std::vector<std::size_t> plan_order_;
        std::vector<plan_batch> plan_batches_;
        prepare_stats stats_{};
        bool prepared_{};
    };

    // ── shader_instance 层的模型适配器（仅模型侧知道具体层类型） ─────────
    template <>
    struct layer_adapter<shader_instance::ShapeLayers>
    {
        static constexpr std::uint32_t batch_key = 0;
        static void submit(const shader_instance::ShapeLayers &layer,
                           layer_sink &sink)
        {
            sink.submit(shader_instance::assemble(layer));
        }
    };

    template <>
    struct layer_adapter<shader_instance::TexQuadLayers>
    {
        static constexpr std::uint32_t batch_key = 1;
        static void submit(const shader_instance::TexQuadLayers &layer,
                           layer_sink &sink)
        {
            sink.submit(shader_instance::assemble(layer));
        }
    };

    template <>
    struct layer_adapter<shader_instance::PathStrokeLayers>
    {
        static constexpr std::uint32_t batch_key = 2;
        static void submit(
            const shader_instance::PathStrokeLayers &layer,
            layer_sink &sink)
        {
            sink.submit(shader_instance::assemble(layer));
        }
    };
} // namespace submit_framework

// ── 模型工具：与具体业务无关的 row_store / view / layout / 层工厂 ───────
namespace submit_models
{
    using row_key = submit_framework::row_key;
    using cell_rect = submit_framework::cell_rect;
    using cell_slot = submit_framework::cell_slot;
    using shape_layer = shader_instance::ShapeLayers;
    using tex_layer = shader_instance::TexQuadLayers;
    using path_layer = shader_instance::PathStrokeLayers;
    using static_string = mcs::vulkan::meta::static_string;

    template <class Row>
    class row_store
    {
      public:
        using row_type = Row;

        row_store() = default;
        explicit row_store(std::vector<Row> rows)
            : rows_(std::move(rows))
        {
        }

        [[nodiscard]] std::size_t size() const noexcept
        {
            return rows_.size();
        }

        [[nodiscard]] const Row &row(row_key key) const noexcept
        {
            return rows_[key];
        }

        [[nodiscard]] const std::vector<Row> &rows() const noexcept
        {
            return rows_;
        }

      private:
        std::vector<Row> rows_;
    };

    template <class Row>
    struct key_view
    {
        using row_type = Row;
        std::vector<row_key> keys{};

        [[nodiscard]] std::size_t size() const noexcept
        {
            return keys.size();
        }

        [[nodiscard]] row_key key(std::size_t i) const noexcept
        {
            return keys[i];
        }
    };

    template <class BaseView>
    struct window_view
    {
        using row_type = typename BaseView::row_type;
        BaseView base{};
        std::size_t first{};
        std::size_t count{};

        [[nodiscard]] std::size_t size() const noexcept
        {
            return count;
        }

        [[nodiscard]] row_key key(std::size_t i) const noexcept
        {
            return base.key(first + i);
        }
    };

    struct grid_layout
    {
        cell_rect widget_frame{40.0F, 30.0F, 620.0F, 500.0F};
        float pixel_w{800.0F};
        float pixel_h{600.0F};
        std::vector<float> column_widths{300.0F, 240.0F};
        float header_h{36.0F};
        float pad_x{12.0F};
        float pad_y{10.0F};
        float row_h{96.0F};
        float row_gap{10.0F};
        float column_gap{12.0F};
        float corner_radius{12.0F};
        float inset_x{10.0F};

        [[nodiscard]] cell_rect cell(std::size_t visible_row,
                                     std::size_t column) const noexcept
        {
            float x = widget_frame.x + pad_x;
            for (std::size_t c = 0; c < column; ++c)
                x += column_widths[c] + column_gap;
            const float y =
                widget_frame.y + header_h + pad_y +
                static_cast<float>(visible_row) * (row_h + row_gap);
            return {x, y, column_widths[column], row_h};
        }

        [[nodiscard]] glm::mat4 model_for(const cell_rect &r) const noexcept
        {
            const glm::vec2 center{
                r.x / pixel_w * 2.0F - 1.0F + r.w / pixel_w,
                r.y / pixel_h * 2.0F - 1.0F + r.h / pixel_h,
            };
            const glm::vec2 scale{
                r.w / pixel_w * 2.0F,
                r.h / pixel_h * 2.0F,
            };
            return glm::translate(
                       glm::mat4{1.0F},
                       glm::vec3{center.x, center.y, 0.0F}) *
                   glm::scale(glm::mat4{1.0F},
                              glm::vec3{scale.x, scale.y, 1.0F});
        }
    };

    inline const glm::vec4 k_text_color{0.95F, 0.97F, 1.0F, 1.0F};
    inline const glm::vec4 k_base_border{1.0F, 1.0F, 1.0F, 0.08F};
    inline const glm::vec4 k_selected_fill{0.16F, 0.45F, 0.90F, 1.0F};
    inline const glm::vec4 k_selected_border{0.98F, 0.85F, 0.20F, 1.0F};
    inline const glm::vec4 k_direct_fill{0.92F, 0.35F, 0.12F, 1.0F};
    inline constexpr float k_base_radius{12.0F};
    inline constexpr float k_selected_radius{18.0F};
    inline constexpr float k_base_path_width{1.5F};

    inline shape_layer make_panel(const grid_layout &layout,
                                  const cell_rect &rect, float radius,
                                  const glm::vec4 &fill,
                                  const glm::vec4 &border)
    {
        shape_layer layer{};
        layer.mvp.model = layout.model_for(rect);
        layer.geometry.px_size = {rect.w, rect.h};
        layer.geometry.radii_px = glm::vec4{radius};
        layer.geometry.border_px = 1.0F;
        layer.geometry.border_soft_px = 0.8F;
        for (auto &color : layer.style.colors)
            color = fill;
        layer.style.border_color = border;
        layer.effect.effects =
            shader_data::FX_FILL | shader_data::FX_BORDER;
        return layer;
    }

    inline tex_layer make_text(const grid_layout &layout,
                               const cell_rect &rect,
                               const glm::vec4 &color,
                               std::uint32_t texture_index)
    {
        tex_layer layer{};
        layer.mvp.model = layout.model_for(rect);
        layer.geometry.px_size = {rect.w, rect.h};
        layer.style.color = color;
        layer.style.opacity = 1.0F;
        layer.texture.textureIndex = texture_index;
        layer.texture.samplerIndex = 0U;
        layer.glyph.glyph_mode = 0U;
        layer.glyph.px_range = 4.0F;
        layer.glyph.glyph_flags = 3U;
        return layer;
    }

    inline path_layer make_path(const grid_layout &layout,
                                const cell_rect &rect, float width,
                                const glm::vec4 &color, float fraction)
    {
        path_layer layer{};
        layer.mvp.model = layout.model_for(rect);
        layer.geometry.px_size = {rect.w, rect.h};
        layer.geometry.width = width;
        layer.geometry.point_count = 3U;
        layer.geometry.points[0] = {0.0F, 0.5F};
        layer.geometry.points[1] = {0.5F, 1.0F - fraction};
        layer.geometry.points[2] = {1.0F, 0.5F};
        layer.style.color = color;
        layer.style.color_b = color;
        layer.effect.aa_width = 1.0F;
        return layer;
    }

    inline std::optional<std::uint32_t> lookup_selector(
        std::span<const submit_framework::selector_entry> entries,
        static_string name) noexcept
    {
        for (const submit_framework::selector_entry &entry : entries)
            if (entry.name.view() == name.view())
                return entry.id;
        return std::nullopt;
    }

    template <class Keys>
    [[nodiscard]] bool contains_key(const Keys &keys, row_key key) noexcept
    {
        for (const row_key item : keys)
            if (item == key)
                return true;
        return false;
    }

    inline void begin_record_builder(command::record_builder &builder)
    {
        builder.begin_rendering(command::rendering_info{});
        const auto pipeline = reinterpret_cast<VkPipeline>(
            static_cast<std::uintptr_t>(0x1000));
        const auto pipeline_layout = reinterpret_cast<VkPipelineLayout>(
            static_cast<std::uintptr_t>(0x2000));
        const auto descriptor_set = reinterpret_cast<VkDescriptorSet>(
            static_cast<std::uintptr_t>(0x3000));
        const VkViewport viewport{
            0.0F, 0.0F, 800.0F, 600.0F, 0.0F, 1.0F};
        const VkRect2D scissor{{0, 0}, {800, 600}};
        builder.setPipeline(pipeline);
        builder.setPipelineLayout(pipeline_layout);
        builder.setDescriptorSet(descriptor_set);
        builder.setViewport(viewport);
        builder.setScissor(scissor);
        builder.setCameraIndex(1);
        builder.setDynamicUI(true);
        builder.setMesh(kQuadMesh);
    }
} // namespace submit_models

// ── 真实 table 对象接入：通过 table_ui 的 render 路径消费 submit_pipeline ──
// 旧 backend_impl 仍保留为兼容/对照；这个 backend 的 body 内容已经不经过
// table_ui 的逐调用提交，而是：
//   table_render → render_context.window/layout → submit_pipeline.prepare
//   → layer plan → DrawSink.submit。
// 它直接读取 table 自己的 SoA storage；view 取自 table 已经算好的 window。
// 当前这一版先接 body 内容提交；header/命中选择仍在表框架旧路径上，
// 下一步可在 prepare 上增加 transient hit context 后再迁移。
namespace table_ui::submit_bridge
{
    using row_key = submit_framework::row_key;
    using cell_rect = submit_framework::cell_rect;
    using selector_entry = submit_framework::selector_entry;
    using static_string = mcs::vulkan::meta::static_string;

    struct bridge_row
    {
        std::int64_t id{};
        std::int64_t value{};
    };

    using bridge_cell = submit_framework::cell_model<
        submit_models::shape_layer, submit_models::tex_layer,
        submit_models::path_layer>;

    inline const glm::vec4 id_background{0.11F, 0.15F, 0.21F, 1.0F};
    inline const glm::vec4 value_background{0.08F, 0.11F, 0.16F, 1.0F};
    inline const glm::vec4 id_accent{0.35F, 0.85F, 0.65F, 1.0F};
    inline const glm::vec4 value_accent{0.98F, 0.65F, 0.30F, 1.0F};

    struct bridge_source
    {
        using row_type = bridge_row;
        std::shared_ptr<mcs::vulkan::table::soa_table<bridge_row>> storage{};

        [[nodiscard]] std::size_t size() const noexcept
        {
            return storage ? storage->size() : 0U;
        }

        // 读取 table 自己的 SoA 列，按物理 row key 返回普通 row 值。
        // RowSource 只要求可转成 const row_type&；by-value 让这里不需要
        // 额外复制整表或维护第二份 AOS 数据。
        [[nodiscard]] bridge_row row(row_key key) const noexcept
        {
            bridge_row out{};
            if (!storage || key >= storage->size())
                return out;
            out.id = storage->template column<0>()[key];
            out.value = storage->template column<1>()[key];
            return out;
        }
    };

    struct bridge_column
    {
        using row_type = bridge_row;
        using cell_type = bridge_cell;

        bool value_column{};
        std::vector<cell_type> cells_{};
        static constexpr std::array<selector_entry, 0> selectors{};

        [[nodiscard]] std::string_view name() const noexcept
        {
            return value_column ? "value" : "id";
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const noexcept
        {
            return {selectors.data(), selectors.size()};
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string) const noexcept
        {
            return std::nullopt;
        }

        [[nodiscard]] bool cellSelected(row_key) const noexcept
        {
            return false;
        }

        void buildCell(const bridge_row &row,
                       const submit_framework::cell_slot &slot,
                       const submit_models::grid_layout &layout)
        {
            if (cells_.size() <= slot.row.visible_row)
                cells_.resize(slot.row.visible_row + 1);

            const float inset = layout.inset_x;
            const cell_rect label{
                slot.rect.x + inset, slot.rect.y + 8.0F,
                slot.rect.w - inset * 2.0F, 20.0F};
            const cell_rect path_rect{
                slot.rect.x + inset, slot.rect.y + slot.rect.h - 22.0F,
                slot.rect.w - inset * 2.0F, 14.0F};
            const std::int64_t field = value_column ? row.value : row.id;
            const std::uint32_t texture =
                (value_column ? 70U : 50U) +
                static_cast<std::uint32_t>(field % 9);
            const float fraction =
                value_column
                    ? static_cast<float>(row.value % 10) / 10.0F
                    : static_cast<float>(row.id % 5) / 5.0F;

            bridge_cell cell;
            cell.set_layers(
                submit_models::make_panel(
                    layout, slot.rect, layout.corner_radius,
                    value_column ? value_background : id_background,
                    submit_models::k_base_border),
                submit_models::make_text(
                    layout, label,
                    value_column ? value_accent : id_accent, texture),
                submit_models::make_path(
                    layout, path_rect, 2.0F,
                    value_column ? value_accent : id_accent, fraction));
            cell.set_component_ids({0, 1, 2});
            cells_[slot.row.visible_row] = std::move(cell);
        }

        [[nodiscard]] cell_type &cellAt(std::size_t visible_row) noexcept
        {
            return cells_[visible_row];
        }
    };

    template <class Sink>
    class draw_sink final : public submit_framework::layer_sink
    {
      public:
        explicit draw_sink(const table::draw_context<Sink> &draw) noexcept
            : draw_(draw)
        {
        }

        void submit(const shader_data::Shape &instance) override
        {
            draw_.submit(instance);
        }
        void submit(const shader_data::TexQuad &instance) override
        {
            draw_.submit(instance);
        }
        void submit(const shader_data::PathStroke &instance) override
        {
            draw_.submit(instance);
        }

      private:
        const table::draw_context<Sink> &draw_;
    };

    struct bridge_backend
    {
        using row_type = bridge_row;
        using views_type = mcs::vulkan::table::table_views<bridge_row>;
        using style_type = test_backend::style_type;
        using pipeline_type = submit_framework::submit_pipeline<
            bridge_source, submit_models::grid_layout>;

        static constexpr std::size_t column_count = 2;

        std::shared_ptr<mcs::vulkan::table::soa_table<bridge_row>> storage{};
        std::array<table_column_spec, column_count> columns{};
        table_config config{};
        style_type style{};
        std::unique_ptr<pipeline_type> pipeline{};

        static table::tick_result<column_count> apply_tick(
            bridge_backend &) noexcept
        {
            return {};
        }

        static views_type build_view(bridge_backend &self)
        {
            return views_type{*self.storage};
        }

        template <class Sink>
        static submit_models::grid_layout bridge_layout(
            const bridge_backend &self,
            const table::render_context<views_type, column_count, Sink> &ctx)
        {
            submit_models::grid_layout layout{};
            layout.widget_frame = {
                ctx.layout.table.x, ctx.layout.table.y,
                ctx.layout.table.w, ctx.layout.table.h};
            layout.pixel_w = ctx.draw.pixels.w;
            layout.pixel_h = ctx.draw.pixels.h;
            layout.column_widths = {ctx.columns.w[0], ctx.columns.w[1]};
            layout.header_h = ctx.body_y - ctx.layout.table.y;
            layout.pad_x = ctx.columns.x[0] - ctx.layout.table.x;
            layout.pad_y = 0.0F;
            layout.row_h = self.config.layout.row_h;
            layout.row_gap = 0.0F;
            layout.column_gap = ctx.columns.x[1] -
                                 (ctx.columns.x[0] + ctx.columns.w[0]);
            layout.corner_radius = 6.0F;
            layout.inset_x = 10.0F;
            return layout;
        }

        template <class Sink>
        static void apply_render(
            bridge_backend &self,
            const table::render_context<views_type, column_count, Sink> &ctx,
            table::render_phase phase)
        {
            if (phase != table::render_phase::body)
                return;

            if (!self.pipeline)
            {
                self.pipeline = std::make_unique<pipeline_type>(
                    bridge_source{self.storage},
                    submit_models::grid_layout{}, "bridge");
                self.pipeline->add_column(bridge_column{false});
                self.pipeline->add_column(bridge_column{true});
            }

            submit_models::key_view<bridge_row> view;
            view.keys.reserve(ctx.window.size());
            for (std::size_t i = 0; i < ctx.window.size(); ++i)
                view.keys.push_back(ctx.window.key(i));

            self.pipeline->set_view(std::move(view));
            self.pipeline->set_layout(bridge_layout(self, ctx));
            self.pipeline->prepare();
            draw_sink<Sink> sink{ctx.draw};
            self.pipeline->submit(sink);
        }

        template <class Target, class Event>
        static void on_click(bridge_backend &, const Target &,
                             const Event &) noexcept
        {
        }
        template <class Target, class Event>
        static void on_right_click(bridge_backend &, const Target &,
                                  const Event &) noexcept
        {
        }
        template <class Target, class Event>
        static void on_double_click(bridge_backend &, const Target &,
                                    const Event &) noexcept
        {
        }
        template <class Target, class Event>
        static void on_triple_click(bridge_backend &, const Target &,
                                    const Event &) noexcept
        {
        }
        static void on_key(
            bridge_backend &,
            const table::event_context<views_type, column_count> &,
            const input::key_payload &) noexcept
        {
        }
        static void on_char(bridge_backend &,
                            const input::char_payload &) noexcept
        {
        }
    };

    inline bridge_backend make_bridge_backend()
    {
        bridge_backend impl{};
        impl.storage =
            std::make_shared<mcs::vulkan::table::soa_table<bridge_row>>();
        impl.storage->reserve(3);
        impl.storage->push_back(bridge_row{1, 120});
        impl.storage->push_back(bridge_row{2, 45});
        impl.storage->push_back(bridge_row{3, 80});

        impl.columns[0] = {"id", 260.0F, false};
        impl.columns[1] = {"value", 160.0F, false};

        impl.config.layout.row_h = 56.0F;
        impl.config.layout.header_h = 32.0F;
        impl.config.layout.margin = 24.0F;
        impl.config.layout.bar = 6.0F;
        impl.config.layout.corner = 6.0F;
        impl.config.layout.thumb_min = 20.0F;
        impl.config.layout.default_w = 700.0F;
        impl.config.layout.default_h = 280.0F;
        impl.config.layout.table_radius = 8.0F;
        impl.config.layout.border_width = 1.0F;

        impl.style.theme.background = {0.06F, 0.08F, 0.12F, 1.0F};
        impl.style.theme.border = {1.0F, 1.0F, 1.0F, 0.08F};
        impl.style.theme.cell_hover = {0.16F, 0.45F, 0.90F, 0.35F};
        impl.style.theme.cell_active = {0.16F, 0.45F, 0.90F, 0.70F};
        impl.style.theme.bar_track = {1.0F, 1.0F, 1.0F, 0.06F};
        impl.style.theme.bar_track_hover = {1.0F, 1.0F, 1.0F, 0.10F};
        impl.style.theme.bar_thumb = {0.60F, 0.70F, 0.80F, 0.50F};
        impl.style.theme.bar_thumb_hover = {0.70F, 0.80F, 0.90F, 0.70F};
        impl.style.theme.bar_thumb_active = {0.80F, 0.90F, 1.0F, 0.90F};
        impl.style.theme.grip = {1.0F, 1.0F, 1.0F, 0.20F};
        impl.style.theme.grip_hover = {1.0F, 1.0F, 1.0F, 0.35F};
        impl.style.theme.grip_active = {1.0F, 1.0F, 1.0F, 0.50F};
        impl.style.theme.grip_dot = {1.0F, 1.0F, 1.0F, 0.40F};
        return impl;
    }
} // namespace table_ui::submit_bridge

// ── 表 A：复用既有 backend_impl::row；view 是 window_view<key_view<...>> ──
namespace submit_files
{
    using files_row = table_ui::backend_impl::row;
    using files_source = submit_models::row_store<files_row>;
    using files_cell = submit_framework::cell_model<
        submit_models::shape_layer, submit_models::tex_layer,
        submit_models::tex_layer, submit_models::path_layer>;
    using static_string = mcs::vulkan::meta::static_string;
    using selector_entry = submit_framework::selector_entry;
    using row_key = submit_framework::row_key;
    using cell_rect = submit_framework::cell_rect;

    inline const glm::vec4 process_background{
        0.105F, 0.130F, 0.175F, 1.0F};
    inline const glm::vec4 resources_background{
        0.078F, 0.092F, 0.125F, 1.0F};
    inline const glm::vec4 process_accent{0.32F, 0.82F, 0.52F, 1.0F};
    inline const glm::vec4 resources_accent{0.98F, 0.68F, 0.28F, 1.0F};
    inline const glm::vec4 label_override{0.95F, 0.80F, 0.25F, 1.0F};
    inline const glm::vec4 resource_path_override{
        0.90F, 0.25F, 0.75F, 1.0F};
    inline constexpr std::uint32_t process_label_texture{7};
    inline constexpr std::uint32_t resources_label_texture{3};
    inline constexpr float process_path_width{2.25F};
    inline constexpr float resource_path_width{3.0F};

    struct component_rects
    {
        cell_rect background{};
        cell_rect label{};
        cell_rect value{};
        cell_rect path{};
    };

    [[nodiscard]] inline component_rects component_rects_for(
        const cell_rect &cell,
        const submit_models::grid_layout &layout) noexcept
    {
        const float inner_w = cell.w - layout.inset_x * 2.0F;
        return {
            cell,
            {cell.x + layout.inset_x, cell.y + 10.0F, inner_w, 18.0F},
            {cell.x + layout.inset_x, cell.y + 32.0F, inner_w, 24.0F},
            {cell.x + layout.inset_x, cell.y + 62.0F, inner_w, 22.0F},
        };
    }

    [[nodiscard]] inline files_cell make_files_cell(
        const files_row &row, const submit_framework::cell_slot &slot,
        const submit_models::grid_layout &layout,
        const glm::vec4 &background_color, const glm::vec4 &accent_color,
        std::uint32_t label_texture,
        std::array<std::uint32_t, 4> component_ids)
    {
        const component_rects parts =
            component_rects_for(slot.rect, layout);
        const float v =
            static_cast<float>((row.size_bytes / 1000) % 12) / 11.0F;
        files_cell result;
        result.set_layers(
            submit_models::make_panel(layout, parts.background,
                                      layout.corner_radius, background_color,
                                      submit_models::k_base_border),
            submit_models::make_text(layout, parts.label,
                                     submit_models::k_text_color,
                                     label_texture),
            submit_models::make_text(layout, parts.value, accent_color, 0U),
            submit_models::make_path(layout, parts.path,
                                     submit_models::k_base_path_width,
                                     accent_color, v));
        result.set_component_ids(component_ids);
        return result;
    }

    struct process_column
    {
        using row_type = files_row;
        using cell_type = files_cell;

        static constexpr std::array<selector_entry, 4> selectors{{
            {static_string{"background"}, 0},
            {static_string{"label"}, 1},
            {static_string{"value"}, 2},
            {static_string{"path"}, 3},
        }};
        static constexpr std::array<row_key, 2> selected_keys{{4, 8}};
        std::vector<cell_type> cells_{};

        [[nodiscard]] std::string_view name() const noexcept
        {
            return "process";
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const noexcept
        {
            return {selectors.data(), selectors.size()};
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string name) const noexcept
        {
            return submit_models::lookup_selector(selectorEntries(), name);
        }

        [[nodiscard]] bool cellSelected(row_key key) const noexcept
        {
            return submit_models::contains_key(selected_keys, key);
        }

        void buildCell(const files_row &row,
                       const submit_framework::cell_slot &slot,
                       const submit_models::grid_layout &layout)
        {
            if (cells_.size() <= slot.row.visible_row)
                cells_.resize(slot.row.visible_row + 1);
            cells_[slot.row.visible_row] = make_files_cell(
                row, slot, layout, process_background, process_accent,
                process_label_texture, {0, 1, 2, 3});
        }

        [[nodiscard]] cell_type &cellAt(std::size_t visible_row) noexcept
        {
            return cells_[visible_row];
        }
    };

    struct resources_column
    {
        using row_type = files_row;
        using cell_type = files_cell;

        static constexpr std::array<selector_entry, 4> selectors{{
            {static_string{"background"}, 4},
            {static_string{"label"}, 5},
            {static_string{"value"}, 6},
            {static_string{"sparkline"}, 7},
        }};
        static constexpr std::array<row_key, 1> selected_keys{{6}};
        std::vector<cell_type> cells_{};

        [[nodiscard]] std::string_view name() const noexcept
        {
            return "resources";
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const noexcept
        {
            return {selectors.data(), selectors.size()};
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string name) const noexcept
        {
            return submit_models::lookup_selector(selectorEntries(), name);
        }

        [[nodiscard]] bool cellSelected(row_key key) const noexcept
        {
            return submit_models::contains_key(selected_keys, key);
        }

        void buildCell(const files_row &row,
                       const submit_framework::cell_slot &slot,
                       const submit_models::grid_layout &layout)
        {
            if (cells_.size() <= slot.row.visible_row)
                cells_.resize(slot.row.visible_row + 1);
            cells_[slot.row.visible_row] = make_files_cell(
                row, slot, layout, resources_background, resources_accent,
                resources_label_texture, {4, 5, 6, 7});
        }

        [[nodiscard]] cell_type &cellAt(std::size_t visible_row) noexcept
        {
            return cells_[visible_row];
        }
    };

    using files_view = submit_models::window_view<
        submit_models::key_view<files_row>>;

    struct view_rule
    {
        [[nodiscard]] files_view operator()(const files_source &source) const
        {
            std::vector<row_key> keys;
            for (std::size_t i = 0; i < source.size(); ++i)
            {
                const row_key key = static_cast<row_key>(i);
                if (source.row(key).status ==
                    table_ui::backend_impl::Status::ready)
                    keys.push_back(key);
            }
            std::sort(keys.begin(), keys.end(),
                      [&](row_key lhs, row_key rhs) {
                          return source.row(lhs).size_bytes >
                                 source.row(rhs).size_bytes;
                      });
            if (keys.size() > 4)
                keys.resize(4);
            const std::size_t count = keys.size();
            submit_models::key_view<files_row> base{std::move(keys)};
            return files_view{std::move(base), 0U, count};
        }
    };
} // namespace submit_files

// ── 表 B：新 row_type；view 是 key_view，不是 window_view ────────────────
namespace submit_downloads
{
    enum class download_state : std::int32_t
    {
        queued,
        active,
        done
    };

    struct download_row
    {
        std::int64_t id{};
        std::string name{};
        download_state state{download_state::queued};
        int priority{};
        std::int64_t bytes{};
        std::int64_t total_bytes{};
        int owner_id{};
    };

    using download_source = submit_models::row_store<download_row>;
    using task_cell = submit_framework::cell_model<
        submit_models::shape_layer, submit_models::tex_layer,
        submit_models::path_layer>;
    using owner_cell = submit_framework::cell_model<
        submit_models::shape_layer, submit_models::tex_layer,
        submit_models::tex_layer>;
    using static_string = mcs::vulkan::meta::static_string;
    using selector_entry = submit_framework::selector_entry;
    using row_key = submit_framework::row_key;
    using cell_rect = submit_framework::cell_rect;

    inline const glm::vec4 task_background{
        0.10F, 0.12F, 0.16F, 1.0F};
    inline const glm::vec4 owner_background{
        0.07F, 0.09F, 0.12F, 1.0F};
    inline const glm::vec4 task_accent{0.30F, 0.75F, 0.95F, 1.0F};
    inline const glm::vec4 owner_accent{0.95F, 0.65F, 0.30F, 1.0F};
    inline const glm::vec4 title_override{0.98F, 0.82F, 0.25F, 1.0F};
    inline const glm::vec4 owner_override{0.55F, 0.75F, 0.95F, 1.0F};
    inline const glm::vec4 progress_color{0.35F, 0.90F, 0.60F, 1.0F};
    inline constexpr std::uint32_t title_texture{21};
    inline constexpr std::uint32_t owner_texture_base{30};
    inline constexpr std::uint32_t count_texture{0};
    inline constexpr float progress_width{2.5F};

    struct task_rects
    {
        cell_rect background{};
        cell_rect title{};
        cell_rect progress{};
    };
    struct owner_rects
    {
        cell_rect background{};
        cell_rect owner{};
        cell_rect count{};
    };

    [[nodiscard]] inline task_rects task_rects_for(
        const cell_rect &cell,
        const submit_models::grid_layout &layout) noexcept
    {
        const float inner_w = cell.w - layout.inset_x * 2.0F;
        return {
            cell,
            {cell.x + layout.inset_x, cell.y + 8.0F, inner_w, 20.0F},
            {cell.x + layout.inset_x, cell.y + 52.0F, inner_w, 18.0F},
        };
    }

    [[nodiscard]] inline owner_rects owner_rects_for(
        const cell_rect &cell,
        const submit_models::grid_layout &layout) noexcept
    {
        const float inner_w = cell.w - layout.inset_x * 2.0F;
        return {
            cell,
            {cell.x + layout.inset_x, cell.y + 8.0F, inner_w, 18.0F},
            {cell.x + layout.inset_x, cell.y + 34.0F, inner_w, 24.0F},
        };
    }

    [[nodiscard]] inline task_cell make_task_cell(
        const download_row &row, const submit_framework::cell_slot &slot,
        const submit_models::grid_layout &layout)
    {
        const task_rects parts = task_rects_for(slot.rect, layout);
        const float fraction =
            row.total_bytes > 0
                ? static_cast<float>(row.bytes) /
                      static_cast<float>(row.total_bytes)
                : 0.0F;
        task_cell result;
        result.set_layers(
            submit_models::make_panel(layout, parts.background,
                                      layout.corner_radius, task_background,
                                      submit_models::k_base_border),
            submit_models::make_text(layout, parts.title,
                                     submit_models::k_text_color,
                                     title_texture),
            submit_models::make_path(layout, parts.progress,
                                     submit_models::k_base_path_width,
                                     task_accent, fraction));
        result.set_component_ids({0, 1, 2});
        return result;
    }

    [[nodiscard]] inline owner_cell make_owner_cell(
        const download_row &row, const submit_framework::cell_slot &slot,
        const submit_models::grid_layout &layout)
    {
        const owner_rects parts = owner_rects_for(slot.rect, layout);
        owner_cell result;
        result.set_layers(
            submit_models::make_panel(layout, parts.background,
                                      layout.corner_radius, owner_background,
                                      submit_models::k_base_border),
            submit_models::make_text(
                layout, parts.owner, owner_accent,
                owner_texture_base +
                    static_cast<std::uint32_t>(row.owner_id)),
            submit_models::make_text(layout, parts.count,
                                     submit_models::k_text_color,
                                     count_texture));
        result.set_component_ids({10, 11, 12});
        return result;
    }

    struct task_column
    {
        using row_type = download_row;
        using cell_type = task_cell;

        static constexpr std::array<selector_entry, 3> selectors{{
            {static_string{"background"}, 0},
            {static_string{"title"}, 1},
            {static_string{"progress"}, 2},
        }};
        static constexpr std::array<row_key, 2> selected_keys{{0, 6}};
        std::vector<cell_type> cells_{};

        [[nodiscard]] std::string_view name() const noexcept
        {
            return "task";
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const noexcept
        {
            return {selectors.data(), selectors.size()};
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string name) const noexcept
        {
            return submit_models::lookup_selector(selectorEntries(), name);
        }

        [[nodiscard]] bool cellSelected(row_key key) const noexcept
        {
            return submit_models::contains_key(selected_keys, key);
        }

        void buildCell(const download_row &row,
                       const submit_framework::cell_slot &slot,
                       const submit_models::grid_layout &layout)
        {
            if (cells_.size() <= slot.row.visible_row)
                cells_.resize(slot.row.visible_row + 1);
            cells_[slot.row.visible_row] =
                make_task_cell(row, slot, layout);
        }

        [[nodiscard]] cell_type &cellAt(std::size_t visible_row) noexcept
        {
            return cells_[visible_row];
        }
    };

    struct owner_column
    {
        using row_type = download_row;
        using cell_type = owner_cell;

        static constexpr std::array<selector_entry, 3> selectors{{
            {static_string{"background"}, 10},
            {static_string{"owner"}, 11},
            {static_string{"count"}, 12},
        }};
        static constexpr std::array<row_key, 1> selected_keys{{3}};
        std::vector<cell_type> cells_{};

        [[nodiscard]] std::string_view name() const noexcept
        {
            return "owner";
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const noexcept
        {
            return {selectors.data(), selectors.size()};
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string name) const noexcept
        {
            return submit_models::lookup_selector(selectorEntries(), name);
        }

        [[nodiscard]] bool cellSelected(row_key key) const noexcept
        {
            return submit_models::contains_key(selected_keys, key);
        }

        void buildCell(const download_row &row,
                       const submit_framework::cell_slot &slot,
                       const submit_models::grid_layout &layout)
        {
            if (cells_.size() <= slot.row.visible_row)
                cells_.resize(slot.row.visible_row + 1);
            cells_[slot.row.visible_row] =
                make_owner_cell(row, slot, layout);
        }

        [[nodiscard]] cell_type &cellAt(std::size_t visible_row) noexcept
        {
            return cells_[visible_row];
        }
    };

    using downloads_view =
        submit_models::key_view<download_row>;

    struct view_rule
    {
        [[nodiscard]] downloads_view operator()(
            const download_source &source) const
        {
            std::vector<row_key> keys;
            for (std::size_t i = 0; i < source.size(); ++i)
            {
                const row_key key = static_cast<row_key>(i);
                if (source.row(key).state == download_state::active)
                    keys.push_back(key);
            }
            std::sort(keys.begin(), keys.end(),
                      [&](row_key lhs, row_key rhs) {
                          return source.row(lhs).priority >
                                 source.row(rhs).priority;
                      });
            if (keys.size() > 3)
                keys.resize(3);
            return downloads_view{std::move(keys)};
        }
    };
} // namespace submit_downloads

// ── 表 C：单列、无规则、非默认 batch_key（含重复/交叉）────
// 这一表故意不使用 cell_model/layer_adapter 的默认映射：Shape 被放到 key 1，
// TexQuad 被放到 key 0，且每个 cell 有两个 TexQuad。它验证 plan 由
// layer_ops.batch_key 驱动，并按稳定顺序聚合同 key 项，而不是按类型或 cache 顺序。
namespace submit_badges
{
    using row_key = submit_framework::row_key;
    using selector_entry = submit_framework::selector_entry;
    using cell_rect = submit_framework::cell_rect;
    using static_string = mcs::vulkan::meta::static_string;

    struct badge_row
    {
        std::int64_t id{};
        int level{};
        std::string label{};
    };

    using badge_source = submit_models::row_store<badge_row>;
    using badge_view = submit_models::key_view<badge_row>;

    inline const glm::vec4 badge_panel_fill{
        0.12F, 0.16F, 0.22F, 1.0F};
    inline const glm::vec4 badge_label_a_color{
        0.95F, 0.55F, 0.25F, 1.0F};
    inline const glm::vec4 badge_label_b_color{
        0.35F, 0.85F, 0.95F, 1.0F};
    inline const glm::vec4 badge_path_color{
        0.85F, 0.35F, 0.75F, 1.0F};

    inline constexpr submit_framework::layer_ops badge_tex_ops{
        0,
        +[](const void *raw, submit_framework::layer_sink &sink) {
            sink.submit(shader_instance::assemble(
                *static_cast<const submit_models::tex_layer *>(raw)));
        },
    };
    inline constexpr submit_framework::layer_ops badge_shape_ops{
        1,
        +[](const void *raw, submit_framework::layer_sink &sink) {
            sink.submit(shader_instance::assemble(
                *static_cast<const submit_models::shape_layer *>(raw)));
        },
    };
    inline constexpr submit_framework::layer_ops badge_path_ops{
        2,
        +[](const void *raw, submit_framework::layer_sink &sink) {
            sink.submit(shader_instance::assemble(
                *static_cast<const submit_models::path_layer *>(raw)));
        },
    };

    struct badge_cell
    {
        submit_models::tex_layer label_a{};
        submit_models::shape_layer shape{};
        submit_models::tex_layer label_b{};
        submit_models::path_layer path{};

        [[nodiscard]] void *component(std::uint32_t id) noexcept
        {
            switch (id)
            {
            case 10:
                return &label_a;
            case 11:
                return &shape;
            case 12:
                return &label_b;
            case 13:
                return &path;
            default:
                return nullptr;
            }
        }

        void visitComponents(
            std::function_ref<void(submit_framework::component_view)> visit)
        {
            visit({10, &label_a, &badge_tex_ops});
            visit({11, &shape, &badge_shape_ops});
            visit({12, &label_b, &badge_tex_ops});
            visit({13, &path, &badge_path_ops});
        }
    };

    struct badge_column
    {
        using row_type = badge_row;
        using cell_type = badge_cell;

        static constexpr std::array<selector_entry, 0> selectors{};
        std::vector<cell_type> cells_{};

        [[nodiscard]] std::string_view name() const noexcept
        {
            return "badge";
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const noexcept
        {
            return {selectors.data(), selectors.size()};
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string) const noexcept
        {
            return std::nullopt;
        }

        [[nodiscard]] bool cellSelected(row_key) const noexcept
        {
            return false;
        }

        void buildCell(const badge_row &row,
                       const submit_framework::cell_slot &slot,
                       const submit_models::grid_layout &layout)
        {
            if (cells_.size() <= slot.row.visible_row)
                cells_.resize(slot.row.visible_row + 1);

            const float inner_w =
                slot.rect.w - layout.inset_x * 2.0F;
            const float half = (inner_w - 8.0F) * 0.5F;
            const cell_rect a{
                slot.rect.x + layout.inset_x, slot.rect.y + 8.0F,
                half, 18.0F};
            const cell_rect b{
                a.x + half + 8.0F, a.y, half, 18.0F};
            const cell_rect path_rect{
                slot.rect.x + layout.inset_x, slot.rect.y + 34.0F,
                inner_w, 18.0F};

            badge_cell cell;
            cell.label_a = submit_models::make_text(
                layout, a, badge_label_a_color,
                20U + static_cast<std::uint32_t>(row.level));
            cell.shape = submit_models::make_panel(
                layout, slot.rect, layout.corner_radius,
                badge_panel_fill, submit_models::k_base_border);
            cell.label_b = submit_models::make_text(
                layout, b, badge_label_b_color,
                30U + static_cast<std::uint32_t>(row.level));
            cell.path = submit_models::make_path(
                layout, path_rect, 2.0F, badge_path_color,
                static_cast<float>(row.level % 5) / 5.0F);
            cells_[slot.row.visible_row] = std::move(cell);
        }

        [[nodiscard]] cell_type &cellAt(std::size_t visible_row) noexcept
        {
            return cells_[visible_row];
        }
    };

    struct view_rule
    {
        [[nodiscard]] badge_view operator()(
            const badge_source &source) const
        {
            std::vector<row_key> keys;
            for (std::size_t i = 0; i < source.size(); ++i)
            {
                const row_key key = static_cast<row_key>(i);
                if (source.row(key).level >= 2)
                    keys.push_back(key);
            }
            std::sort(keys.begin(), keys.end(),
                      [&](row_key lhs, row_key rhs) {
                          return source.row(lhs).level >
                                 source.row(rhs).level;
                      });
            if (keys.size() > 2)
                keys.resize(2);
            badge_view out;
            out.keys = std::move(keys);
            return out;
        }
    };
} // namespace submit_badges

// 负例/契约测试用小模型。它们故意破坏一条契约，供 prepare() 的验证点命中。
namespace submit_contract
{
    using row_key = submit_framework::row_key;
    using selector_entry = submit_framework::selector_entry;
    using static_string = mcs::vulkan::meta::static_string;

    struct test_row
    {
        std::int64_t id{};
    };

    using test_source = submit_models::row_store<test_row>;

    struct duplicate_cell
    {
        submit_models::shape_layer first{};
        submit_models::shape_layer second{};

        [[nodiscard]] void *component(std::uint32_t id) noexcept
        {
            return id == 1 ? &first : nullptr;
        }

        void visitComponents(
            std::function_ref<void(submit_framework::component_view)> visit)
        {
            visit({1, &first,
                   &submit_framework::layer_ops_for<
                       submit_models::shape_layer>});
            visit({1, &second,
                   &submit_framework::layer_ops_for<
                       submit_models::shape_layer>});
        }
    };

    struct single_cell
    {
        submit_models::shape_layer background{};

        [[nodiscard]] void *component(std::uint32_t id) noexcept
        {
            return id == 0 ? &background : nullptr;
        }

        void visitComponents(
            std::function_ref<void(submit_framework::component_view)> visit)
        {
            visit({0, &background,
                   &submit_framework::layer_ops_for<
                       submit_models::shape_layer>});
        }
    };

    struct duplicate_column
    {
        using row_type = test_row;
        using cell_type = duplicate_cell;

        static constexpr std::array<selector_entry, 0> selectors{};
        std::vector<cell_type> cells_{};

        [[nodiscard]] std::string_view name() const noexcept
        {
            return "duplicate";
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const noexcept
        {
            return {selectors.data(), selectors.size()};
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string) const noexcept
        {
            return std::nullopt;
        }

        [[nodiscard]] bool cellSelected(row_key) const noexcept
        {
            return false;
        }

        void buildCell(const test_row &,
                       const submit_framework::cell_slot &slot,
                       const submit_models::grid_layout &)
        {
            if (cells_.size() <= slot.row.visible_row)
                cells_.resize(slot.row.visible_row + 1);
            cells_[slot.row.visible_row] = duplicate_cell{};
        }

        [[nodiscard]] cell_type &cellAt(std::size_t visible_row) noexcept
        {
            return cells_[visible_row];
        }
    };

    struct missing_column
    {
        using row_type = test_row;
        using cell_type = single_cell;

        static constexpr std::array<selector_entry, 1> selectors{{
            {static_string{"ghost"}, 99},
        }};
        std::vector<cell_type> cells_{};

        [[nodiscard]] std::string_view name() const noexcept
        {
            return "missing";
        }

        [[nodiscard]] std::span<const selector_entry>
        selectorEntries() const noexcept
        {
            return {selectors.data(), selectors.size()};
        }

        [[nodiscard]] std::optional<std::uint32_t> selectorId(
            static_string name) const noexcept
        {
            return submit_models::lookup_selector(selectorEntries(), name);
        }

        [[nodiscard]] bool cellSelected(row_key) const noexcept
        {
            return true;
        }

        void buildCell(const test_row &,
                       const submit_framework::cell_slot &slot,
                       const submit_models::grid_layout &)
        {
            if (cells_.size() <= slot.row.visible_row)
                cells_.resize(slot.row.visible_row + 1);
            cells_[slot.row.visible_row] = single_cell{};
        }

        [[nodiscard]] cell_type &cellAt(std::size_t visible_row) noexcept
        {
            return cells_[visible_row];
        }
    };
} // namespace submit_contract

// 编译期检查：主干输入概念、模型实现、以及既有 range_window 也能作为 RowView。
static_assert(submit_framework::RowView<
    table_ui::range_window<
        mcs::vulkan::table::table_views<table_ui::backend_impl::row>>>);
static_assert(submit_framework::TableLayout<submit_models::grid_layout>);
static_assert(submit_framework::RowSource<submit_files::files_source>);
static_assert(submit_framework::RowSource<submit_downloads::download_source>);
static_assert(submit_framework::ViewRule<
    submit_files::view_rule, submit_files::files_source>);
static_assert(submit_framework::ViewRule<
    submit_downloads::view_rule, submit_downloads::download_source>);
static_assert(submit_framework::CellModel<submit_files::files_cell>);
static_assert(submit_framework::CellModel<submit_downloads::task_cell>);
static_assert(submit_framework::CellModel<submit_downloads::owner_cell>);
static_assert(submit_framework::ColumnModel<
    submit_files::process_column, submit_files::files_row,
    submit_models::grid_layout>);
static_assert(submit_framework::ColumnModel<
    submit_files::resources_column, submit_files::files_row,
    submit_models::grid_layout>);
static_assert(submit_framework::ColumnModel<
    submit_downloads::task_column, submit_downloads::download_row,
    submit_models::grid_layout>);
static_assert(submit_framework::ColumnModel<
    submit_downloads::owner_column, submit_downloads::download_row,
    submit_models::grid_layout>);
static_assert(submit_framework::RowSource<submit_badges::badge_source>);
static_assert(submit_framework::ViewRule<
    submit_badges::view_rule, submit_badges::badge_source>);
static_assert(submit_framework::CellModel<submit_badges::badge_cell>);
static_assert(submit_framework::ColumnModel<
    submit_badges::badge_column, submit_badges::badge_row,
    submit_models::grid_layout>);
static_assert(submit_framework::CellModel<
    submit_contract::duplicate_cell>);
static_assert(submit_framework::ColumnModel<
    submit_contract::duplicate_column, submit_contract::test_row,
    submit_models::grid_layout>);
static_assert(submit_framework::ColumnModel<
    submit_contract::missing_column, submit_contract::test_row,
    submit_models::grid_layout>);
static_assert(submit_framework::RowSource<
    table_ui::submit_bridge::bridge_source>);
static_assert(submit_framework::ColumnModel<
    table_ui::submit_bridge::bridge_column,
    table_ui::submit_bridge::bridge_row, submit_models::grid_layout>);
static_assert(table_ui::table::impl::Input<
    table_ui::submit_bridge::bridge_backend>);

static int submit_files_table_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    namespace sf = submit_framework;
    namespace sm = submit_models;
    namespace files = submit_files;

    std::vector<files::files_row> rows;
    rows.reserve(12);
    for (std::size_t i = 0; i < 12; ++i)
    {
        files::files_row row{};
        row.id = static_cast<std::int64_t>(i);
        row.name = std::format("row-{:02}", i);
        row.status = (i % 2 == 0) ? table_ui::backend_impl::Status::ready
                                  : table_ui::backend_impl::Status::busy;
        row.size_bytes = static_cast<std::int64_t>(i) * 1000;
        row.modified_at = "2026-12-19T00:00:00Z";
        row.kind = (i % 2 == 1) ? table_ui::backend_impl::Kind::png
                                 : table_ui::backend_impl::Kind::gltf;
        row.path = std::format("/row/{:02}", i);
        rows.push_back(std::move(row));
    }
    files::files_source source{std::move(rows)};
    check("files: raw RowSource has 12 rows", source.size() == 12);

    const files::files_view view = files::view_rule{}(source);
    check("files: view rule filters ready, sorts size desc, limits 4",
          view.size() == 4 && view.key(0) == 10 && view.key(1) == 8 &&
              view.key(2) == 6 && view.key(3) == 4);

    sm::grid_layout layout{};
    using pipeline_type =
        sf::submit_pipeline<files::files_source, sm::grid_layout>;
    pipeline_type pipeline{std::move(source), layout, "files"};
    pipeline.set_view_rule(files::view_rule{});
    check("files: erased view exposes keys {10,8,6,4}",
          pipeline.view_size() == 4 && pipeline.view_key(0) == 10 &&
              pipeline.view_key(1) == 8 && pipeline.view_key(2) == 6 &&
              pipeline.view_key(3) == 4);

    pipeline.add_column(files::process_column{});
    pipeline.add_column(files::resources_column{});
    check("files: two heterogeneous columns are type-erased",
          pipeline.column_count() == 2);

    const auto apply_selected_background =
        [](void *layer, const sf::rule_context &) {
            auto &shape = *static_cast<sm::shape_layer *>(layer);
            for (auto &color : shape.style.colors)
                color = sm::k_selected_fill;
            shape.style.border_color = sm::k_selected_border;
            shape.geometry.radii_px = glm::vec4{sm::k_selected_radius};
        };
    const auto apply_direct_fill =
        [](void *layer, const sf::rule_context &) {
            auto &shape = *static_cast<sm::shape_layer *>(layer);
            for (auto &color : shape.style.colors)
                color = sm::k_direct_fill;
        };
    const auto apply_label_color =
        [](void *layer, const sf::rule_context &) {
            auto &label = *static_cast<sm::tex_layer *>(layer);
            label.style.color = files::label_override;
        };
    const auto apply_resource_sparkline =
        [](void *layer, const sf::rule_context &) {
            auto &path = *static_cast<sm::path_layer *>(layer);
            path.geometry.width = files::resource_path_width;
            path.style.color = files::resource_path_override;
            path.style.color_b = files::resource_path_override;
        };
    const auto apply_process_path =
        [](void *layer, const sf::rule_context &) {
            auto &path = *static_cast<sm::path_layer *>(layer);
            path.geometry.width = files::process_path_width;
            path.style.color = files::process_accent;
            path.style.color_b = files::process_accent;
        };

    pipeline.add_rule("files:*:selected:background",
                      apply_selected_background);
    pipeline.add_rule("files:process:#4:background",
                      apply_direct_fill);
    pipeline.add_rule("files:*:*:la*", apply_label_color);
    pipeline.add_rule("files:resources:*:spark*",
                      apply_resource_sparkline);
    pipeline.add_rule("files:process:*:path", apply_process_path);
    check("files: five owning selector rules registered, not applied yet",
          pipeline.rule_count() == 5 && !pipeline.prepared());

    pipeline.prepare();
    const auto &stats = pipeline.stats();
    check("files: prepare built four visible rows / eight cells / 32 cache",
          pipeline.prepared() && stats.visible_rows == 4 &&
              stats.cells == 8 && stats.cache_entries == 32);
    check("files: selector engine resolved 20 column-local targets",
          stats.selector_map_calls == 20 &&
              stats.id_to_component_calls == 20 &&
              stats.selector_applied == 20);
    check("files: rule hits are selected(3), #4(1), label(8), "
          "resource spark(4), process path(4)",
          stats.rule_hits ==
              std::vector<std::size_t>{3, 1, 8, 4, 4});

    const auto batches = pipeline.batches();
    check("files: cache plan is Shape/TexQuad/PathStroke 8/16/8",
          pipeline.order().size() == 32 && batches.size() == 3 &&
              batches[0].batch_key == 0 && batches[0].begin == 0 &&
              batches[0].count == 8 && batches[1].batch_key == 1 &&
              batches[1].begin == 8 && batches[1].count == 16 &&
              batches[2].batch_key == 2 && batches[2].begin == 24 &&
              batches[2].count == 8);

    command::record_builder unbatched{};
    sm::begin_record_builder(unbatched);
    sf::record_builder_layer_sink unbatched_sink{unbatched};
    for (const sf::cache_entry &entry : pipeline.cache())
        entry.ops->submit(entry.layer, unbatched_sink);
    unbatched.active_inter().trySubmit();
    unbatched.end_rendering();
    const auto unbatched_scopes = unbatched.scopes_view();
    std::size_t unbatched_commands = 0;
    if (unbatched_scopes.size() == 1)
        unbatched_commands =
            unbatched.inters[unbatched_scopes[0].inter].commands.size();
    check("files: unbatched cell-order cache would issue 24 commands",
          unbatched_scopes.size() == 1 && unbatched_commands == 24);

    command::record_builder planned{};
    sm::begin_record_builder(planned);
    pipeline.submit(planned);
    planned.active_inter().trySubmit();
    planned.end_rendering();
    const auto scopes = planned.scopes_view();
    std::size_t planned_commands = 0;
    check("files: planned submit has one rendering scope",
          scopes.size() == 1);
    if (!scopes.empty())
    {
        const auto &rec = planned.inters[scopes[0].inter];
        planned_commands = rec.commands.size();
        check("files: plan emits three commands/constants",
              rec.commands.size() == 3 && rec.constants.size() == 3);
        if (rec.commands.size() == 3 && rec.constants.size() == 3)
        {
            check("files: command batch counts follow plan 8/16/8",
                  rec.commands[0].instanceCount == 8U &&
                      rec.commands[1].instanceCount == 16U &&
                      rec.commands[2].instanceCount == 8U);
            check("files: program order is Shape, TexQuad, PathStroke",
                  rec.constants[0].program ==
                          shader_data::program_value<shader_data::Shape>() &&
                      rec.constants[1].program ==
                          shader_data::program_value<
                              shader_data::TexQuad>() &&
                      rec.constants[2].program ==
                          shader_data::program_value<
                              shader_data::PathStroke>());
            check("files: heap offsets follow plan batch order",
                  rec.constants[0].address_offset == 0 &&
                      rec.constants[1].address_offset ==
                          8 * sizeof(shader_data::Shape) &&
                      rec.constants[2].address_offset ==
                          8 * sizeof(shader_data::Shape) +
                              16 * sizeof(shader_data::TexQuad));
            check("files: every indirect command uses the quad mesh",
                  rec.commands[0].indexCount == kQuadMesh.indexCount &&
                      rec.commands[1].indexCount == kQuadMesh.indexCount &&
                      rec.commands[2].indexCount == kQuadMesh.indexCount);
        }
        check("files: command data is committed",
              rec.pendingData.empty() && rec.begin_info.has_value());
        check("files: one draw item carries three indirect commands",
              rec.draws.size() == 1 &&
                  rec.draws[0].data_ranges.draw_count() == 3);
        if (rec.draws.size() == 1)
            check("files: fixed draw state is attached",
                  rec.draws[0].draw_state.valid() &&
                      rec.draws[0].draw_state.cameraIndex == 1 &&
                      rec.draws[0].draw_state.dynamic_ui);

        constexpr std::size_t shape_count = 8;
        constexpr std::size_t tex_count = 16;
        constexpr std::size_t path_count = 8;
        constexpr std::size_t shape_bytes =
            shape_count * sizeof(shader_data::Shape);
        constexpr std::size_t tex_bytes =
            tex_count * sizeof(shader_data::TexQuad);
        constexpr std::size_t path_bytes =
            path_count * sizeof(shader_data::PathStroke);
        check("files: heap bytes equal planned cache layer data",
              planned.heap.size() ==
                  shape_bytes + tex_bytes + path_bytes);

        if (planned.heap.size() ==
            shape_bytes + tex_bytes + path_bytes)
        {
            const auto read_shape = [&](std::size_t index) {
                return planned.heap.read<shader_data::Shape>(
                    index * sizeof(shader_data::Shape));
            };
            const auto read_tex = [&](std::size_t index) {
                return planned.heap.read<shader_data::TexQuad>(
                    shape_bytes +
                    index * sizeof(shader_data::TexQuad));
            };
            const auto read_path = [&](std::size_t index) {
                return planned.heap.read<shader_data::PathStroke>(
                    shape_bytes + tex_bytes +
                    index * sizeof(shader_data::PathStroke));
            };

            const auto s0 = read_shape(0);
            const auto s1 = read_shape(1);
            const auto s2 = read_shape(2);
            const auto s5 = read_shape(5);
            const auto s6 = read_shape(6);
            check("files: final backgrounds follow selected/direct rules",
                  s0.colors[0] == files::process_background &&
                      s1.colors[0] == files::resources_background &&
                      s2.colors[0] == sm::k_selected_fill &&
                      s5.colors[0] == sm::k_selected_fill &&
                      s6.colors[0] == sm::k_direct_fill);
            check("files: direct rule overrides fill only; radius/border stay "
                  "selected",
                  s0.radii_px == glm::vec4{sm::k_base_radius} &&
                      s0.border_color == sm::k_base_border &&
                      s2.radii_px == glm::vec4{sm::k_selected_radius} &&
                      s2.border_color == sm::k_selected_border &&
                      s6.radii_px == glm::vec4{sm::k_selected_radius} &&
                      s6.border_color == sm::k_selected_border);

            const sf::cell_rect cell0 = layout.cell(0, 0);
            const sf::cell_rect cell1 = layout.cell(0, 1);
            const glm::mat4 model0 = layout.model_for(cell0);
            const glm::mat4 model1 = layout.model_for(cell1);
            const auto approx = [](float a, float b) {
                return std::abs(a - b) <= 1.0e-6F;
            };
            check("files: final shape px_size follows table layout",
                  s0.px_size == glm::vec2{cell0.w, cell0.h} &&
                      s1.px_size == glm::vec2{cell1.w, cell1.h});
            check("files: final shape translation follows widget+table layout",
                  approx(s0.model[3][0], model0[3][0]) &&
                      approx(s0.model[3][1], model0[3][1]) &&
                      approx(s1.model[3][0], model1[3][0]) &&
                      approx(s1.model[3][1], model1[3][1]));

            const auto t0 = read_tex(0);
            const auto t1 = read_tex(1);
            const auto t2 = read_tex(2);
            const auto t3 = read_tex(3);
            const auto t4 = read_tex(4);
            check("files: label wildcard changes labels, values stay untouched",
                  t0.color == files::label_override &&
                      t2.color == files::label_override &&
                      t4.color == files::label_override &&
                      t1.color == files::process_accent &&
                      t3.color == files::resources_accent);
            check("files: label textures come from per-column metadata",
                  t0.textureIndex == files::process_label_texture &&
                      t2.textureIndex == files::resources_label_texture &&
                      t1.textureIndex == 0 && t3.textureIndex == 0);
            const sf::cell_rect label0_rect =
                files::component_rects_for(cell0, layout).label;
            const glm::mat4 label0_model = layout.model_for(label0_rect);
            check("files: final label px_size/model follow table layout",
                  t0.px_size ==
                          glm::vec2{label0_rect.w, label0_rect.h} &&
                      approx(t0.model[3][0], label0_model[3][0]) &&
                      approx(t0.model[3][1], label0_model[3][1]));

            const auto p0 = read_path(0);
            const auto p1 = read_path(1);
            const auto p2 = read_path(2);
            check("files: final path rules respect column-owned names",
                  p0.width == files::process_path_width &&
                      p0.color == files::process_accent &&
                      p1.width == files::resource_path_width &&
                      p1.color == files::resource_path_override &&
                      p2.width == files::process_path_width);
            constexpr float raw_v = 10.0F / 11.0F;
            check("files: final path points consume raw row data",
                  p0.point_count == 3U &&
                      approx(p0.points[1].y, 1.0F - raw_v));
            const sf::cell_rect path0_rect =
                files::component_rects_for(cell0, layout).path;
            check("files: final path px_size follows table layout",
                  p0.px_size ==
                      glm::vec2{path0_rect.w, path0_rect.h});
        }
    }

    std::println(
        "[submit-framework] files: raw=12 view={} columns={} cache={} "
        "batches={} (8/16/8) | rules={} targets={} | unbatched={} planned={}",
        pipeline.view_size(), pipeline.column_count(), stats.cache_entries,
        stats.batches, pipeline.rule_count(), stats.selector_applied,
        unbatched_commands, planned_commands);

    if (fails != 0)
        std::println("[selftest] submit framework files: {} failed", fails);
    else
        std::println("[selftest] submit framework files: all passed");
    return fails;
}

static int submit_downloads_table_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    namespace sf = submit_framework;
    namespace sm = submit_models;
    namespace downloads = submit_downloads;

    std::vector<downloads::download_row> rows;
    rows.reserve(10);
    for (std::size_t i = 0; i < 10; ++i)
    {
        downloads::download_row row{};
        row.id = static_cast<std::int64_t>(i);
        row.name = std::format("asset-{:02}", i);
        row.state = (i % 3 == 0)
                        ? downloads::download_state::active
                        : downloads::download_state::queued;
        row.priority = 100 - static_cast<int>(i) * 10;
        row.bytes = static_cast<std::int64_t>(i + 1) * 1000;
        row.total_bytes = 10000;
        row.owner_id = static_cast<int>(i % 4);
        rows.push_back(std::move(row));
    }
    downloads::download_source source{std::move(rows)};
    check("downloads: raw RowSource has 10 rows", source.size() == 10);

    const downloads::downloads_view view =
        downloads::view_rule{}(source);
    check("downloads: key_view rule filters active, sorts priority, limits 3",
          view.size() == 3 && view.key(0) == 0 && view.key(1) == 3 &&
              view.key(2) == 6);

    sm::grid_layout layout{};
    layout.widget_frame = {60.0F, 20.0F, 560.0F, 430.0F};
    layout.column_widths = {270.0F, 200.0F};
    layout.header_h = 34.0F;
    layout.pad_x = 10.0F;
    layout.pad_y = 8.0F;
    layout.row_h = 84.0F;
    layout.row_gap = 8.0F;
    layout.column_gap = 10.0F;
    layout.corner_radius = 10.0F;
    layout.inset_x = 12.0F;

    using pipeline_type =
        sf::submit_pipeline<downloads::download_source, sm::grid_layout>;
    pipeline_type pipeline{std::move(source), layout, "downloads"};
    pipeline.set_view_rule(downloads::view_rule{});
    check("downloads: erased view exposes keys {0,3,6}",
          pipeline.view_size() == 3 && pipeline.view_key(0) == 0 &&
              pipeline.view_key(1) == 3 && pipeline.view_key(2) == 6);

    pipeline.add_column(downloads::task_column{});
    pipeline.add_column(downloads::owner_column{});
    check("downloads: task/owner columns have different cell types",
          pipeline.column_count() == 2);

    const auto apply_selected_background =
        [](void *layer, const sf::rule_context &) {
            auto &shape = *static_cast<sm::shape_layer *>(layer);
            for (auto &color : shape.style.colors)
                color = sm::k_selected_fill;
            shape.style.border_color = sm::k_selected_border;
            shape.geometry.radii_px = glm::vec4{sm::k_selected_radius};
        };
    const auto apply_direct_fill =
        [](void *layer, const sf::rule_context &) {
            auto &shape = *static_cast<sm::shape_layer *>(layer);
            for (auto &color : shape.style.colors)
                color = sm::k_direct_fill;
        };
    const auto apply_title_color =
        [](void *layer, const sf::rule_context &) {
            auto &label = *static_cast<sm::tex_layer *>(layer);
            label.style.color = downloads::title_override;
        };
    const auto apply_owner_color =
        [](void *layer, const sf::rule_context &) {
            auto &label = *static_cast<sm::tex_layer *>(layer);
            label.style.color = downloads::owner_override;
        };
    const auto apply_progress_style =
        [](void *layer, const sf::rule_context &) {
            auto &path = *static_cast<sm::path_layer *>(layer);
            path.geometry.width = downloads::progress_width;
            path.style.color = downloads::progress_color;
            path.style.color_b = downloads::progress_color;
        };

    pipeline.add_rule("downloads:*:selected:background",
                      apply_selected_background);
    pipeline.add_rule("downloads:task:#0:background",
                      apply_direct_fill);
    pipeline.add_rule("downloads:task:*:ti*", apply_title_color);
    pipeline.add_rule("downloads:owner:*:owner", apply_owner_color);
    pipeline.add_rule("downloads:task:*:pr*", apply_progress_style);
    check("downloads: five rules target a second row_type/column schema",
          pipeline.rule_count() == 5 && !pipeline.prepared());

    pipeline.prepare();
    const auto &stats = pipeline.stats();
    check("downloads: prepare built three visible rows / six cells / 18 cache",
          pipeline.prepared() && stats.visible_rows == 3 &&
              stats.cells == 6 && stats.cache_entries == 18);
    check("downloads: selector engine resolved 13 column-local targets",
          stats.selector_map_calls == 13 &&
              stats.id_to_component_calls == 13 &&
              stats.selector_applied == 13);
    check("downloads: rule hits are selected(3), #0(1), title(3), "
          "owner(3), progress(3)",
          stats.rule_hits ==
              std::vector<std::size_t>{3, 1, 3, 3, 3});

    const auto batches = pipeline.batches();
    check("downloads: plan batches are Shape/TexQuad/PathStroke 6/9/3",
          pipeline.order().size() == 18 && batches.size() == 3 &&
              batches[0].batch_key == 0 && batches[0].begin == 0 &&
              batches[0].count == 6 && batches[1].batch_key == 1 &&
              batches[1].begin == 6 && batches[1].count == 9 &&
              batches[2].batch_key == 2 && batches[2].begin == 15 &&
              batches[2].count == 3);

    command::record_builder unbatched{};
    sm::begin_record_builder(unbatched);
    sf::record_builder_layer_sink unbatched_sink{unbatched};
    for (const sf::cache_entry &entry : pipeline.cache())
        entry.ops->submit(entry.layer, unbatched_sink);
    unbatched.active_inter().trySubmit();
    unbatched.end_rendering();
    const auto unbatched_scopes = unbatched.scopes_view();
    std::size_t unbatched_commands = 0;
    if (unbatched_scopes.size() == 1)
        unbatched_commands =
            unbatched.inters[unbatched_scopes[0].inter].commands.size();
    check("downloads: unbatched cell-order cache would issue 15 commands",
          unbatched_scopes.size() == 1 && unbatched_commands == 15);

    command::record_builder planned{};
    sm::begin_record_builder(planned);
    pipeline.submit(planned);
    planned.active_inter().trySubmit();
    planned.end_rendering();
    const auto scopes = planned.scopes_view();
    std::size_t planned_commands = 0;
    check("downloads: planned submit has one rendering scope",
          scopes.size() == 1);
    if (!scopes.empty())
    {
        const auto &rec = planned.inters[scopes[0].inter];
        planned_commands = rec.commands.size();
        check("downloads: plan emits three commands/constants",
              rec.commands.size() == 3 && rec.constants.size() == 3);
        if (rec.commands.size() == 3 && rec.constants.size() == 3)
        {
            check("downloads: command batch counts follow plan 6/9/3",
                  rec.commands[0].instanceCount == 6U &&
                      rec.commands[1].instanceCount == 9U &&
                      rec.commands[2].instanceCount == 3U);
            check("downloads: program order is Shape, TexQuad, PathStroke",
                  rec.constants[0].program ==
                          shader_data::program_value<shader_data::Shape>() &&
                      rec.constants[1].program ==
                          shader_data::program_value<
                              shader_data::TexQuad>() &&
                      rec.constants[2].program ==
                          shader_data::program_value<
                              shader_data::PathStroke>());
            check("downloads: heap offsets follow plan batch order",
                  rec.constants[0].address_offset == 0 &&
                      rec.constants[1].address_offset ==
                          6 * sizeof(shader_data::Shape) &&
                      rec.constants[2].address_offset ==
                          6 * sizeof(shader_data::Shape) +
                              9 * sizeof(shader_data::TexQuad));
        }
        check("downloads: command data is committed",
              rec.pendingData.empty() && rec.begin_info.has_value());
        check("downloads: one draw item carries three indirect commands",
              rec.draws.size() == 1 &&
                  rec.draws[0].data_ranges.draw_count() == 3);
        if (rec.draws.size() == 1)
            check("downloads: fixed draw state is attached",
                  rec.draws[0].draw_state.valid() &&
                      rec.draws[0].draw_state.cameraIndex == 1 &&
                      rec.draws[0].draw_state.dynamic_ui);

        constexpr std::size_t shape_count = 6;
        constexpr std::size_t tex_count = 9;
        constexpr std::size_t path_count = 3;
        constexpr std::size_t shape_bytes =
            shape_count * sizeof(shader_data::Shape);
        constexpr std::size_t tex_bytes =
            tex_count * sizeof(shader_data::TexQuad);
        constexpr std::size_t path_bytes =
            path_count * sizeof(shader_data::PathStroke);
        check("downloads: heap bytes equal planned cache layer data",
              planned.heap.size() ==
                  shape_bytes + tex_bytes + path_bytes);

        if (planned.heap.size() ==
            shape_bytes + tex_bytes + path_bytes)
        {
            const auto read_shape = [&](std::size_t index) {
                return planned.heap.read<shader_data::Shape>(
                    index * sizeof(shader_data::Shape));
            };
            const auto read_tex = [&](std::size_t index) {
                return planned.heap.read<shader_data::TexQuad>(
                    shape_bytes +
                    index * sizeof(shader_data::TexQuad));
            };
            const auto read_path = [&](std::size_t index) {
                return planned.heap.read<shader_data::PathStroke>(
                    shape_bytes + tex_bytes +
                    index * sizeof(shader_data::PathStroke));
            };

            const auto s0 = read_shape(0);
            const auto s1 = read_shape(1);
            const auto s2 = read_shape(2);
            const auto s3 = read_shape(3);
            const auto s4 = read_shape(4);
            const auto s5 = read_shape(5);
            check("downloads: final shape colors follow selected/direct rules",
                  s0.colors[0] == sm::k_direct_fill &&
                      s1.colors[0] == downloads::owner_background &&
                      s2.colors[0] == downloads::task_background &&
                      s3.colors[0] == sm::k_selected_fill &&
                      s4.colors[0] == sm::k_selected_fill &&
                      s5.colors[0] == downloads::owner_background);
            check("downloads: direct task #0 keeps selected radius/border",
                  s0.radii_px == glm::vec4{sm::k_selected_radius} &&
                      s0.border_color == sm::k_selected_border &&
                      s2.radii_px == glm::vec4{layout.corner_radius} &&
                      s2.border_color == sm::k_base_border &&
                      s3.radii_px == glm::vec4{sm::k_selected_radius} &&
                      s3.border_color == sm::k_selected_border &&
                      s4.radii_px == glm::vec4{sm::k_selected_radius});

            const sf::cell_rect task_cell0 = layout.cell(0, 0);
            const sf::cell_rect owner_cell0 = layout.cell(0, 1);
            const glm::mat4 task_model0 = layout.model_for(task_cell0);
            const glm::mat4 owner_model0 = layout.model_for(owner_cell0);
            const auto approx = [](float a, float b) {
                return std::abs(a - b) <= 1.0e-6F;
            };
            check("downloads: final shape px_size follows different cell widths",
                  s0.px_size ==
                          glm::vec2{task_cell0.w, task_cell0.h} &&
                      s1.px_size ==
                          glm::vec2{owner_cell0.w, owner_cell0.h});
            check("downloads: final shape translation follows second layout",
                  approx(s0.model[3][0], task_model0[3][0]) &&
                      approx(s0.model[3][1], task_model0[3][1]) &&
                      approx(s1.model[3][0], owner_model0[3][0]) &&
                      approx(s1.model[3][1], owner_model0[3][1]));

            const auto t0 = read_tex(0);
            const auto t1 = read_tex(1);
            const auto t2 = read_tex(2);
            const auto t3 = read_tex(3);
            const auto t4 = read_tex(4);
            const auto t5 = read_tex(5);
            check("downloads: title/owner component rules leave count untouched",
                  t0.color == downloads::title_override &&
                      t1.color == downloads::owner_override &&
                      t2.color == sm::k_text_color &&
                      t3.color == downloads::title_override &&
                      t4.color == downloads::owner_override &&
                      t5.color == sm::k_text_color);
            check("downloads: title/owner/count textures are cell-local",
                  t0.textureIndex == downloads::title_texture &&
                      t1.textureIndex ==
                          downloads::owner_texture_base + 0U &&
                      t2.textureIndex == downloads::count_texture &&
                      t3.textureIndex == downloads::title_texture &&
                      t4.textureIndex ==
                          downloads::owner_texture_base + 3U &&
                      t5.textureIndex == downloads::count_texture);
            const sf::cell_rect title_rect =
                downloads::task_rects_for(task_cell0, layout).title;
            const glm::mat4 title_model = layout.model_for(title_rect);
            check("downloads: final title px_size/model follow table layout",
                  t0.px_size ==
                          glm::vec2{title_rect.w, title_rect.h} &&
                      approx(t0.model[3][0], title_model[3][0]) &&
                      approx(t0.model[3][1], title_model[3][1]));

            const auto p0 = read_path(0);
            const auto p1 = read_path(1);
            const auto p2 = read_path(2);
            check("downloads: progress rule reaches only task progress layers",
                  p0.width == downloads::progress_width &&
                      p0.color == downloads::progress_color &&
                      p1.width == downloads::progress_width &&
                      p1.color == downloads::progress_color &&
                      p2.width == downloads::progress_width &&
                      p2.color == downloads::progress_color);
            check("downloads: progress points consume bytes/total_bytes",
                  p0.point_count == 3U &&
                      approx(p0.points[1].y, 1.0F - 0.1F));
            const sf::cell_rect progress_rect =
                downloads::task_rects_for(task_cell0, layout).progress;
            check("downloads: final progress px_size follows table layout",
                  p0.px_size ==
                      glm::vec2{progress_rect.w, progress_rect.h});
        }
    }

    std::println(
        "[submit-framework] downloads: raw=10 view={} columns={} cache={} "
        "batches={} (6/9/3) | rules={} targets={} | unbatched={} planned={}",
        pipeline.view_size(), pipeline.column_count(), stats.cache_entries,
        stats.batches, pipeline.rule_count(), stats.selector_applied,
        unbatched_commands, planned_commands);

    if (fails != 0)
        std::println("[selftest] submit framework downloads: {} failed",
                     fails);
    else
        std::println("[selftest] submit framework downloads: all passed");
    return fails;
}

static int submit_badges_table_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    namespace sf = submit_framework;
    namespace sm = submit_models;
    namespace badges = submit_badges;

    std::vector<badges::badge_row> rows;
    rows.push_back({0, 3, "alpha"});
    rows.push_back({1, 1, "beta"});
    rows.push_back({2, 2, "gamma"});
    badges::badge_source source{std::move(rows)};
    check("badges: raw RowSource has 3 rows", source.size() == 3);

    const badges::badge_view view = badges::view_rule{}(source);
    check("badges: view filters level>=2, sorts desc, limits 2",
          view.size() == 2 && view.key(0) == 0 && view.key(1) == 2);

    sm::grid_layout layout{};
    layout.widget_frame = {80.0F, 40.0F, 360.0F, 260.0F};
    layout.column_widths = {280.0F};
    layout.header_h = 28.0F;
    layout.pad_x = 10.0F;
    layout.pad_y = 8.0F;
    layout.row_h = 70.0F;
    layout.row_gap = 8.0F;
    layout.column_gap = 6.0F;
    layout.corner_radius = 8.0F;
    layout.inset_x = 14.0F;

    using pipeline_type =
        sf::submit_pipeline<badges::badge_source, sm::grid_layout>;
    pipeline_type pipeline{std::move(source), layout, "badges"};
    pipeline.set_view_rule(badges::view_rule{});
    pipeline.add_column(badges::badge_column{});
    check("badges: single column / zero rules",
          pipeline.view_size() == 2 && pipeline.column_count() == 1 &&
              pipeline.rule_count() == 0);

    pipeline.prepare();
    const auto &stats = pipeline.stats();
    check("badges: prepare built 2 rows / 2 cells / 8 cache entries",
          pipeline.prepared() && stats.visible_rows == 2 &&
              stats.cells == 2 && stats.cache_entries == 8);
    check("badges: no rules means no selector traffic",
          stats.selector_map_calls == 0 &&
              stats.id_to_component_calls == 0 &&
              stats.selector_applied == 0 && stats.rule_hits.empty());

    const auto batches = pipeline.batches();
    check("badges: plan groups duplicate/crossed keys stably as 4/2/2",
          pipeline.order().size() == 8 && batches.size() == 3 &&
              batches[0].batch_key == 0 && batches[0].begin == 0 &&
              batches[0].count == 4 && batches[1].batch_key == 1 &&
              batches[1].begin == 4 && batches[1].count == 2 &&
              batches[2].batch_key == 2 && batches[2].begin == 6 &&
              batches[2].count == 2);

    command::record_builder unbatched{};
    sm::begin_record_builder(unbatched);
    sf::record_builder_layer_sink unbatched_sink{unbatched};
    for (const sf::cache_entry &entry : pipeline.cache())
        entry.ops->submit(entry.layer, unbatched_sink);
    unbatched.active_inter().trySubmit();
    unbatched.end_rendering();
    const auto unbatched_scopes = unbatched.scopes_view();
    std::size_t unbatched_commands = 0;
    if (unbatched_scopes.size() == 1)
        unbatched_commands =
            unbatched.inters[unbatched_scopes[0].inter].commands.size();
    check("badges: cell-order custom keys would issue 8 commands",
          unbatched_scopes.size() == 1 && unbatched_commands == 8);

    command::record_builder planned{};
    sm::begin_record_builder(planned);
    pipeline.submit(planned);
    planned.active_inter().trySubmit();
    planned.end_rendering();
    const auto scopes = planned.scopes_view();
    std::size_t planned_commands = 0;
    check("badges: planned submit has one rendering scope",
          scopes.size() == 1);
    if (!scopes.empty())
    {
        const auto &rec = planned.inters[scopes[0].inter];
        planned_commands = rec.commands.size();
        check("badges: plan emits three commands/constants",
              rec.commands.size() == 3 && rec.constants.size() == 3);
        if (rec.commands.size() == 3 && rec.constants.size() == 3)
        {
            check("badges: batch counts follow custom keys 4/2/2",
                  rec.commands[0].instanceCount == 4U &&
                      rec.commands[1].instanceCount == 2U &&
                      rec.commands[2].instanceCount == 2U);
            check("badges: program order follows plan keys, not layer type",
                  rec.constants[0].program ==
                          shader_data::program_value<
                              shader_data::TexQuad>() &&
                      rec.constants[1].program ==
                          shader_data::program_value<
                              shader_data::Shape>() &&
                      rec.constants[2].program ==
                          shader_data::program_value<
                              shader_data::PathStroke>());
            check("badges: heap offsets follow custom plan order",
                  rec.constants[0].address_offset == 0 &&
                      rec.constants[1].address_offset ==
                          4 * sizeof(shader_data::TexQuad) &&
                      rec.constants[2].address_offset ==
                          4 * sizeof(shader_data::TexQuad) +
                              2 * sizeof(shader_data::Shape));
        }
        check("badges: command data is committed",
              rec.pendingData.empty() && rec.begin_info.has_value());
        check("badges: one draw item carries three indirect commands",
              rec.draws.size() == 1 &&
                  rec.draws[0].data_ranges.draw_count() == 3);
    }

    constexpr std::size_t tex_count = 4;
    constexpr std::size_t shape_count = 2;
    constexpr std::size_t path_count = 2;
    constexpr std::size_t tex_bytes =
        tex_count * sizeof(shader_data::TexQuad);
    constexpr std::size_t shape_bytes =
        shape_count * sizeof(shader_data::Shape);
    constexpr std::size_t path_bytes =
        path_count * sizeof(shader_data::PathStroke);
    check("badges: heap bytes equal custom plan data",
          planned.heap.size() == tex_bytes + shape_bytes + path_bytes);
    if (planned.heap.size() == tex_bytes + shape_bytes + path_bytes)
    {
        const auto read_tex = [&](std::size_t index) {
            return planned.heap.read<shader_data::TexQuad>(
                index * sizeof(shader_data::TexQuad));
        };
        const auto read_shape = [&](std::size_t index) {
            return planned.heap.read<shader_data::Shape>(
                tex_bytes +
                index * sizeof(shader_data::Shape));
        };
        const auto read_path = [&](std::size_t index) {
            return planned.heap.read<shader_data::PathStroke>(
                tex_bytes + shape_bytes +
                index * sizeof(shader_data::PathStroke));
        };

        const auto t0 = read_tex(0);
        const auto t1 = read_tex(1);
        const auto t2 = read_tex(2);
        const auto t3 = read_tex(3);
        const auto s0 = read_shape(0);
        const auto s1 = read_shape(1);
        const auto p0 = read_path(0);
        const auto p1 = read_path(1);
        check("badges: duplicate-key TexQuad sequence is stable",
              t0.color == badges::badge_label_a_color &&
                  t1.color == badges::badge_label_b_color &&
                  t2.color == badges::badge_label_a_color &&
                  t3.color == badges::badge_label_b_color);
        check("badges: row data reaches label textures",
              t0.textureIndex == 23U && t1.textureIndex == 33U &&
                  t2.textureIndex == 22U && t3.textureIndex == 32U);
        const sf::cell_rect cell0 = layout.cell(0, 0);
        const sf::cell_rect cell1 = layout.cell(1, 0);
        check("badges: shapes still follow the table layout",
              s0.px_size == glm::vec2{cell0.w, cell0.h} &&
                  s1.px_size == glm::vec2{cell1.w, cell1.h});
        const float inner_w = cell0.w - layout.inset_x * 2.0F;
        const float half = (inner_w - 8.0F) * 0.5F;
        const sf::cell_rect label_a_rect{
            cell0.x + layout.inset_x, cell0.y + 8.0F, half, 18.0F};
        check("badges: TexQuad geometry still comes from the column",
              t0.px_size ==
                  glm::vec2{label_a_rect.w, label_a_rect.h});
        check("badges: path layer keeps its custom key and row fraction",
              p0.width == 2.0F && p0.color == badges::badge_path_color &&
                  p1.width == 2.0F && p0.point_count == 3U);
        check("badges: path points consume badge_row level",
              std::abs(p0.points[1].y - 0.4F) <= 1.0e-6F &&
                  std::abs(p1.points[1].y - 0.6F) <= 1.0e-6F);
    }

    std::println(
        "[submit-framework] badges: raw=3 view={} columns={} cache={} "
        "batches={} (4/2/2) | rules={} targets={} | unbatched={} planned={}",
        pipeline.view_size(), pipeline.column_count(), stats.cache_entries,
        stats.batches, pipeline.rule_count(), stats.selector_applied,
        unbatched_commands, planned_commands);

    if (fails != 0)
        std::println("[selftest] submit framework badges: {} failed", fails);
    else
        std::println("[selftest] submit framework badges: all passed");
    return fails;
}

static int submit_framework_contract_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    namespace sf = submit_framework;
    namespace sm = submit_models;
    namespace files = submit_files;
    namespace contract = submit_contract;

    const auto noop = [](void *, const sf::rule_context &) {};
    const auto expect_throw = [&](std::string_view what, auto &&fn,
                                  std::string_view needle) {
        bool threw = false;
        bool matched = false;
        try
        {
            fn();
        }
        catch (const std::exception &error)
        {
            threw = true;
            matched =
                std::string_view{error.what()}.find(needle) !=
                std::string_view::npos;
        }
        catch (...)
        {
            threw = true;
        }
        check(what, threw && matched);
    };

    const sm::grid_layout layout{};

    {
        contract::test_source source{
            std::vector<contract::test_row>{contract::test_row{1}}};
        sf::submit_pipeline<contract::test_source, sm::grid_layout> pipeline{
            std::move(source), layout, "contract"};
        sm::key_view<contract::test_row> view;
        view.keys = {0U};
        pipeline.set_view(view);
        pipeline.add_column(contract::missing_column{});

        expect_throw(
            "contract: malformed selector key rejected at add_rule",
            [&] {
                pipeline.add_rule("contract:missing:selected", noop);
            },
            "four segments");

        pipeline.add_rule("contract:missing:selected:other", noop);
        pipeline.add_rule("other:missing:selected:ghost", noop);
        pipeline.add_rule("contract:nope:selected:ghost", noop);
        pipeline.prepare();
        check("contract: unmatched table/column/component targets are inert",
              pipeline.prepared() &&
                  pipeline.stats().rule_hits ==
                      std::vector<std::size_t>{0, 0, 0} &&
                  pipeline.stats().selector_map_calls == 0);

        pipeline.add_rule("contract:missing:selected:ghost", noop);
        expect_throw(
            "contract: selector pointing at a missing component fails prepare",
            [&] { pipeline.prepare(); }, "id_to_component failed");
        check("contract: failed prepare restores unprepared state",
              !pipeline.prepared());
    }

    {
        contract::test_source source{
            std::vector<contract::test_row>{contract::test_row{1}}};
        sf::submit_pipeline<contract::test_source, sm::grid_layout> pipeline{
            std::move(source), layout, "duplicate"};
        sm::key_view<contract::test_row> view;
        view.keys = {0U};
        pipeline.set_view(view);
        pipeline.add_column(contract::duplicate_column{});
        expect_throw(
            "contract: duplicate component ids rejected at prepare",
            [&] { pipeline.prepare(); }, "duplicate component id");
        check("contract: duplicate-id failure is observable",
              !pipeline.prepared() && pipeline.cache().empty());
    }

    {
        std::vector<files::files_row> rows;
        rows.reserve(4);
        for (std::size_t i = 0; i < 4; ++i)
        {
            files::files_row row{};
            row.id = static_cast<std::int64_t>(i);
            row.name = std::format("row-{}", i);
            row.status = table_ui::backend_impl::Status::ready;
            row.size_bytes =
                static_cast<std::int64_t>(i + 1) * 1000;
            row.modified_at = "";
            row.kind = table_ui::backend_impl::Kind::gltf;
            row.path = std::format("/row/{}", i);
            rows.push_back(std::move(row));
        }
        files::files_source source{std::move(rows)};

        using pipeline_type =
            sf::submit_pipeline<files::files_source, sm::grid_layout>;
        pipeline_type pipeline{std::move(source), layout, "files"};
        sm::key_view<files::files_row> view;
        view.keys = {0U, 2U};
        pipeline.set_view(view);
        pipeline.add_column(files::process_column{});
        pipeline.add_column(files::resources_column{});
        pipeline.add_rule("files:*:*:ba*", noop);
        pipeline.prepare();

        struct pipeline_summary
        {
            std::size_t commands{};
            std::size_t constants{};
            std::size_t heap_bytes{};
            bool first_is_shape{};
            float first_shape_w{};
            float first_shape_h{};
        };
        const auto summarize = [&](auto &target) {
            pipeline_summary out{};
            command::record_builder builder{};
            sm::begin_record_builder(builder);
            target.submit(builder);
            builder.active_inter().trySubmit();
            builder.end_rendering();
            const auto scopes = builder.scopes_view();
            if (scopes.size() != 1)
                return out;
            const auto &rec = builder.inters[scopes[0].inter];
            out.commands = rec.commands.size();
            out.constants = rec.constants.size();
            out.heap_bytes = builder.heap.size();
            if (!rec.constants.empty() && !rec.commands.empty())
            {
                out.first_is_shape =
                    rec.constants[0].program ==
                    shader_data::program_value<shader_data::Shape>();
            }
            if (out.first_is_shape)
            {
                const auto &shape =
                    builder.heap.read<shader_data::Shape>(
                        rec.constants[0].address_offset);
                out.first_shape_w = shape.px_size.x;
                out.first_shape_h = shape.px_size.y;
            }
            return out;
        };

        constexpr std::size_t initial_heap_bytes =
            4 * sizeof(shader_data::Shape) +
            8 * sizeof(shader_data::TexQuad) +
            4 * sizeof(shader_data::PathStroke);
        const auto &initial_stats = pipeline.stats();
        const std::size_t initial_cache_entries =
            initial_stats.cache_entries;
        check("contract: initial lifecycle view builds 2 rows / 4 cells",
              pipeline.prepared() &&
                  initial_stats.visible_rows == 2 &&
                  initial_stats.cells == 4 &&
                  initial_stats.cache_entries == 16 &&
                  initial_stats.batches == 3);
        check("contract: rule matching is recomputed from the visible view",
              initial_stats.rule_hits ==
                      std::vector<std::size_t>{4} &&
                  initial_stats.selector_map_calls == 4 &&
                  initial_stats.id_to_component_calls == 4 &&
                  initial_stats.selector_applied == 4);
        const auto initial_submit = summarize(pipeline);
        check("contract: initial submit emits planned commands and bits",
              initial_submit.commands == 3 &&
                  initial_submit.constants == 3 &&
                  initial_submit.heap_bytes == initial_heap_bytes &&
                  initial_submit.first_is_shape);

        pipeline.prepare();
        const auto &repeated_stats = pipeline.stats();
        check("contract: repeated prepare resets and rebuilds cache/rules",
              pipeline.prepared() &&
                  repeated_stats.visible_rows == 2 &&
                  repeated_stats.cells == 4 &&
                  repeated_stats.cache_entries == 16 &&
                  repeated_stats.batches == 3 &&
                  repeated_stats.rule_hits ==
                      std::vector<std::size_t>{4} &&
                  repeated_stats.selector_map_calls == 4);
        const auto repeated_submit = summarize(pipeline);
        check("contract: repeated prepare produces the same submit",
              repeated_submit.commands == 3 &&
                  repeated_submit.heap_bytes == initial_heap_bytes &&
                  repeated_submit.first_shape_w ==
                      initial_submit.first_shape_w);

        const auto twice_a = summarize(pipeline);
        const auto twice_b = summarize(pipeline);
        check("contract: repeated submit does not mutate the planned cache",
              twice_a.commands == 3 && twice_b.commands == 3 &&
                  twice_a.heap_bytes == twice_b.heap_bytes);

        auto moved = std::move(pipeline);
        check("contract: moved prepared pipeline keeps its cache",
              moved.prepared() &&
                  moved.cache().size() == initial_cache_entries);
        const auto moved_submit = summarize(moved);
        check("contract: type-erased layers remain valid after pipeline move",
              moved_submit.commands == 3 &&
                  moved_submit.heap_bytes == initial_heap_bytes);

        moved.set_view(sm::key_view<files::files_row>{});
        check("contract: changing the view invalidates prepared state",
              !moved.prepared());
        moved.prepare();
        const auto &empty_stats = moved.stats();
        check("contract: empty view prepares to zero rows/cells/cache/batches",
              moved.prepared() && empty_stats.visible_rows == 0 &&
                  empty_stats.cells == 0 &&
                  empty_stats.cache_entries == 0 &&
                  empty_stats.batches == 0 &&
                  empty_stats.rule_hits ==
                      std::vector<std::size_t>{0} &&
                  moved.cache().empty() && moved.batches().empty() &&
                  moved.order().empty());
        const auto empty_submit = summarize(moved);
        check("contract: submitting an empty view emits no layers",
              empty_submit.commands == 0 && empty_submit.heap_bytes == 0);

        sm::key_view<files::files_row> changed;
        changed.keys = {1U, 3U};
        moved.set_view(changed);
        moved.prepare();
        const auto &changed_stats = moved.stats();
        check("contract: a new view changes keys, cells and rule hits",
              moved.view_key(0) == 1 && moved.view_key(1) == 3 &&
                  changed_stats.visible_rows == 2 &&
                  changed_stats.cells == 4 &&
                  changed_stats.cache_entries == 16 &&
                  changed_stats.rule_hits ==
                      std::vector<std::size_t>{4});
        const auto changed_submit = summarize(moved);
        check("contract: view change re-prepares a complete submit",
              changed_submit.commands == 3 &&
                  changed_submit.heap_bytes == initial_heap_bytes);

        sm::grid_layout wider = layout;
        wider.column_widths = {360.0F, 280.0F};
        moved.set_layout(wider);
        check("contract: set_layout invalidates prepared state",
              !moved.prepared());
        moved.prepare();
        const auto wider_submit = summarize(moved);
        check("contract: layout change is reflected in the next prepare",
              moved.prepared() &&
                  wider_submit.heap_bytes == initial_heap_bytes &&
                  wider_submit.first_is_shape &&
                  std::abs(wider_submit.first_shape_w -
                           wider.cell(0, 0).w) <= 1.0e-6F &&
                  std::abs(wider_submit.first_shape_h -
                           wider.cell(0, 0).h) <= 1.0e-6F);
    }

    std::println(
        "[submit-framework] contract: empty view, invalid keys, missing "
        "targets/components, duplicate ids, repeated prepare/submit, "
        "view/layout invalidation, prepared move, layer ownership");

    if (fails != 0)
        std::println("[selftest] submit framework contract: {} failed",
                     fails);
    else
        std::println("[selftest] submit framework contract: all passed");
    return fails;
}

static int submit_bridge_table_selftest()
{
    int fails = 0;
    const auto check = [&](std::string_view what, bool ok) {
        std::println("  {} {}", ok ? "PASS" : "FAIL", what);
        if (!ok)
            ++fails;
    };

    namespace sf = submit_framework;
    namespace sm = submit_models;
    namespace br = table_ui::submit_bridge;

    auto widget = render::asRenderObject(
        table_ui::make_table_object<br::bridge_backend>(
            br::make_bridge_backend()));
    auto &bridge_table = widget->agg;

    auto root = ui_new::Container("submit_bridge_root");
    root.width(800.0).height(600.0).renderObject(std::move(widget));
    std::unique_ptr<ui_new::Widget> root_widget =
        static_cast<std::unique_ptr<ui_new::Widget>>(std::move(root));
    ui_new::ScreenWidget screen{ui_new::Size{800.0, 600.0},
                                std::move(root_widget)};
    screen.layout();
    ::render_context tick_ctx{
        .cmdBuilder = nullptr,
        .input = nullptr,
        .clock = nullptr,
        .fontSelect = nullptr,
        .fb_w = 800.0F,
        .fb_h = 600.0F,
    };
    screen.tick(tick_ctx);

    check("bridge: table tick produced a valid frame",
          bridge_table.table.frame.valid);
    const std::size_t visible =
        bridge_table.table.frame.window.size();
    check("bridge: table window has visible rows", visible > 0);

    struct capture_sink
    {
        std::size_t shapes{};
        std::size_t tex{};
        std::size_t paths{};
        std::size_t meshes{};
        std::vector<shader_data::TexQuad> tex_samples{};
        std::vector<shader_data::PathStroke> path_samples{};

        void set_scissor(VkRect2D) {}
        void set_pipeline(VkPipeline) {}
        void set_pipeline_layout(VkPipelineLayout) {}
        void set_descriptor_set(VkDescriptorSet) {}
        void set_viewport(VkViewport) {}
        void set_camera_index(std::uint32_t) {}
        void set_mesh(mesh_data) {}
        void set_stencil_ref(std::optional<std::uint32_t>) {}
        void set_dynamic_ui(bool) {}
        void set_blend_state(
            std::array<VkBool32, 2>,
            std::array<VkColorBlendEquationEXT, 2>,
            std::array<VkColorComponentFlags, 2>)
        {
        }
        void set_alpha_to_coverage(VkBool32) {}
        void set_stencil_test(VkBool32) {}
        void set_stencil_op(VkStencilOpState) {}

        void submit(const shader_data::Shape &)
        {
            ++shapes;
        }
        void submit(const shader_data::TexQuad &instance)
        {
            ++tex;
            if (tex_samples.size() < 4)
                tex_samples.push_back(instance);
        }
        void submit(const shader_data::PathStroke &instance)
        {
            ++paths;
            if (path_samples.size() < 4)
                path_samples.push_back(instance);
        }
        void submit(const shader_data::MeshQuad &)
        {
            ++meshes;
        }
    };

    capture_sink sink{};
    table_ui::table_render(bridge_table, &screen, sink);

    const std::size_t cells = visible * 2U;
    const auto &pipeline = bridge_table.table.impl.pipeline;
    check("bridge: table backend owns a prepared submit pipeline",
          pipeline != nullptr && pipeline->prepared());
    check("bridge: pipeline view mirrors the table window",
          pipeline != nullptr && pipeline->view_size() == visible);
    check("bridge: pipeline cache covers every visible table cell",
          pipeline != nullptr && pipeline->stats().cells == cells);
    check("bridge: pipeline emits one TexQuad per visible cell",
          sink.tex == cells);
    check("bridge: pipeline emits one PathStroke per visible cell",
          sink.paths == cells);
    check("bridge: table chrome plus pipeline Shapes are submitted",
          sink.shapes >= cells + 2U);

    if (visible > 0 && sink.path_samples.size() >= 2 &&
        sink.tex_samples.size() >= 2)
    {
        const sf::row_key first_key = static_cast<sf::row_key>(
            bridge_table.table.frame.window.key(0));
        const auto &ids =
            bridge_table.table.impl.storage->template column<0>();
        const auto &values =
            bridge_table.table.impl.storage->template column<1>();
        const std::int64_t first_id = ids[first_key];
        const std::int64_t first_value = values[first_key];

        const auto &p0 = sink.path_samples[0];
        const auto &p1 = sink.path_samples[1];
        const float id_fraction =
            static_cast<float>(first_id % 5) / 5.0F;
        const float value_fraction =
            static_cast<float>(first_value % 10) / 10.0F;
        check("bridge: first-row path fractions come from table storage",
              std::abs(p0.points[1].y - (1.0F - id_fraction)) <=
                      1.0e-6F &&
                  std::abs(p1.points[1].y - (1.0F - value_fraction)) <=
                      1.0e-6F);
        check("bridge: first-row path colors come from column policies",
              p0.color == br::id_accent &&
                  p1.color == br::value_accent);

        const auto &t0 = sink.tex_samples[0];
        const auto &t1 = sink.tex_samples[1];
        check("bridge: first-row label textures come from table storage",
              t0.textureIndex ==
                      50U + static_cast<std::uint32_t>(first_id % 9) &&
                  t1.textureIndex ==
                      70U + static_cast<std::uint32_t>(first_value % 9));
    }

    // 同一对象根走真正的 render 方法：table_render → command_draw_sink →
    // record_builder。这里看到 TexQuad/PathStroke 命令，说明新框架确实
    // 占据了真实表对象的内容提交链，而不是只跑了一个测试专用出口。
    std::size_t command_tex_count = 0;
    std::size_t command_path_count = 0;
    {
        command::record_builder builder{};
        sm::begin_record_builder(builder);
        ::render_context ui_ctx = tick_ctx;
        ui_ctx.cmdBuilder = &builder;
        bridge_table.template invoke<"render">(&screen, nullptr, ui_ctx);
        builder.active_inter().trySubmit();
        builder.end_rendering();
        const auto scopes = builder.scopes_view();
        check("bridge: table render reaches command::record_builder",
              scopes.size() == 1);
        if (!scopes.empty())
        {
            const auto &rec = builder.inters[scopes[0].inter];
            bool has_shape = false;
            bool has_tex = false;
            bool has_path = false;
            const std::size_t count =
                std::min(rec.constants.size(), rec.commands.size());
            for (std::size_t i = 0; i < count; ++i)
            {
                if (rec.constants[i].program ==
                    shader_data::program_value<shader_data::Shape>())
                    has_shape = true;
                else if (rec.constants[i].program ==
                         shader_data::program_value<
                             shader_data::TexQuad>())
                {
                    has_tex = true;
                    command_tex_count =
                        rec.commands[i].instanceCount;
                }
                else if (rec.constants[i].program ==
                         shader_data::program_value<
                             shader_data::PathStroke>())
                {
                    has_path = true;
                    command_path_count =
                        rec.commands[i].instanceCount;
                }
            }
            check("bridge: command stream contains Shape/TexQuad/PathStroke",
                  has_shape && has_tex && has_path);
            check("bridge: TexQuad command batch equals table cells",
                  command_tex_count == cells);
            check("bridge: PathStroke command batch equals table cells",
                  command_path_count == cells);
            check("bridge: command data is committed",
                  rec.pendingData.empty() && rec.begin_info.has_value());
        }
    }

    const std::size_t pipeline_cells =
        pipeline ? pipeline->stats().cells : 0U;
    std::println(
        "[submit-bridge] table path: visible={} columns=2 cells={} | "
        "shapes={} tex={} paths={} | pipeline cells={} prepared={} | "
        "commands tex/path={}/{}",
        visible, cells, sink.shapes, sink.tex, sink.paths, pipeline_cells,
        pipeline != nullptr && pipeline->prepared(), command_tex_count,
        command_path_count);

    if (fails != 0)
        std::println("[selftest] submit framework table bridge: {} failed",
                     fails);
    else
        std::println("[selftest] submit framework table bridge: all passed");
    return fails;
}

static int submit_framework_selftest()
{
    std::println(
        "[submit-framework] concept checks: ViewRule/Rows/Columns/Cells "
        "and existing range_window<RowView> satisfied at compile time");
    int failed = 0;
    failed += submit_files_table_selftest();
    failed += submit_downloads_table_selftest();
    failed += submit_badges_table_selftest();
    failed += submit_framework_contract_selftest();
    failed += submit_bridge_table_selftest();
    if (failed != 0)
        std::println("[selftest] submit framework: {} failed", failed);
    else
        std::println("[selftest] submit framework: all passed");
    return failed;
}

int main(int argc, char **argv)
try
{
    if (argc > 1 && std::string_view{argv[1]} == "--selftest")
    {
        int failed = table_ui::selftest() + shader_instance::selftest();
        failed += layer_span_selftest();
        failed += view_plan_selftest();
        failed += layer_selector_selftest();
        failed += layer_selector_map_selftest();
        failed += layer_submit_pipeline_selftest();
        failed += submit_framework_selftest();
        return failed;
    }

#ifdef VERT_SHADER_PATH
    std::cout << "VERT_SHADER_PATH: " << VERT_SHADER_PATH << '\n';
#endif
#ifdef FRAG_SHADER_PATH
    std::cout << "FRAG_SHADER_PATH: " << FRAG_SHADER_PATH << '\n';
#endif

    auto hardwareCtx = init();
    auto &window = *hardwareCtx.window.get();
    auto &physical_device = *hardwareCtx.physicalDevice.get();
    auto &surface = *hardwareCtx.surface.get();
    auto &device = *hardwareCtx.device.get();
    auto &GRAPHICS_AND_PRESENT = *hardwareCtx.queue.get();
    auto &commandPool = *hardwareCtx.commandPool.get();
    auto &commandBuffers = *hardwareCtx.commandBuffers.get();

    auto &swapchainBuild = hardwareCtx.swapchainBuild;
    auto &swapchain = hardwareCtx.swapchain;
    auto &frameContext = hardwareCtx.frameContext;

    auto descriptorCtx = descriptorInit(hardwareCtx);
    auto &descriptorSetLayout = *descriptorCtx.descriptorSetLayout.get();
    auto &descriptorPool = *descriptorCtx.descriptorPool.get();
    auto &descriptorSets = *descriptorCtx.descriptorSets.get();
    auto &uniformBuffers = *descriptorCtx.uniformBuffers.get();
    auto &textureManager = *descriptorCtx.textureManager.get();
    auto &samplerManager = *descriptorCtx.samplerManager.get();

    auto &descriptorSetManager = descriptorCtx.descriptorSetManager;

    static uint32_t UITextureIndex =
        textureManager.find_slot_by_name(texture_ui_key).value();

    auto fontCtx = initFont(hardwareCtx, descriptorCtx);
    auto &fontFactory = *fontCtx.fontFactory.get();
    auto &fontSelect = fontCtx.fontSelect;
    using FontContext = std::remove_cvref_t<decltype(fontFactory)>::font_context_type;

    descriptorSetManager.update_uniform_buffer();
    descriptorSetManager.update_texture(textureManager.view_used_indexes());
    descriptorSetManager.update_sampler(samplerManager.view_used_indexes());

    auto inputDataCtx = inputInit(swapchain.refImageExtent().width /
                                  static_cast<float>(swapchain.refImageExtent().height));
    auto inputCtx = InputCtx(inputDataCtx);
    using input_type = InputCtx;

    //diff: [test_dod12] end

    auto meshManager = initMeshManager();
    auto &[allVertices, allIndices, meshMap] = meshManager;
    uiMeshes().cube = meshMap.at("cube");
    uiMeshes().sphere = meshMap.at("sphere");

    // ============================================================
    // 简单 Glyph 测试：只 shape 一个字符 "A"，生成 1 个 Glyph 实例。
    // 目标：验证迁移后的着色器配置（test_dod19.vert/frag，Glyph-only，
    //       移植自 test_sdf）能从实例堆读取 Glyph 并正确渲染 MSDF 字形。
    // ============================================================
    auto textResult = run_text_pipeline(fontSelect, u8"A", "zh-CN");
    const auto &shapeResult = textResult.shape_result;
    using ShapeResult = std::remove_cvref_t<decltype(shapeResult)>;
    // ── 文本 Unicode：真实 shape 结果驱动的多语言行 ──────────────────────
    auto shapeLine = [&](const char *utf8) {
        text_line line;
        auto res = run_text_pipeline(fontSelect, utf8, "zh-CN");
        for (const auto &run : res.shape_result)
        {
            for (const auto &g : run)
            {
                text_glyph tg{};
                tg.uv = {static_cast<float>(g.uv_bounds.left),
                         static_cast<float>(g.uv_bounds.top),
                         static_cast<float>(g.uv_bounds.right),
                         static_cast<float>(g.uv_bounds.bottom)};
                tg.plane = {static_cast<float>(g.plane_bounds.left),
                            static_cast<float>(g.plane_bounds.top),
                            static_cast<float>(g.plane_bounds.right),
                            static_cast<float>(g.plane_bounds.bottom)};
                tg.advance = static_cast<float>(g.advance_x);
                tg.tex = g.font_ctx->bind.texture_index;
                tg.samp = g.font_ctx->bind.sampler_index;
                tg.yDown = (g.font_ctx->font.atlas.yOrigin == "top");
                tg.pxRange = static_cast<float>(
                    g.font_ctx->font.atlas.distanceRange.value_or(0.0));
                // FontType 决定着色器走距离场还是位图采样
                using FT = mcs::vulkan::font::FontType;
                const FT ftype = g.font_ctx->type;
                switch (ftype)
                {
                case FT::eSDF:
                    tg.shaderFont = 2;
                    break;
                case FT::ePSDF:
                    tg.shaderFont = 3;
                    break;
                case FT::eMSDF:
                    tg.shaderFont = 4;
                    break;
                case FT::eMTSDF:
                    tg.shaderFont = 5;
                    break;
                default:
                    tg.shaderFont = 6; // bitmap
                    break;
                }
                line.glyphs.push_back(tg);
            }
        }
        return line;
    };
    // ASCII 字形表：一次 shape 全部可打印字符，之后所有标签都走这张表
    //   配对用 HarfBuzz 的 logical_idx（连字也不会错位）
    {
        auto &glyphs = uiAsciiGlyphs();
        const char *corpus = " !\"#$%&'()*+,-./"
                             "0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`"
                             "abcdefghijklmnopqrstuvwxyz{|}~";
        auto ascii = shapeLine(corpus);
        for (const auto &g : ascii.glyphs)
        {
            (void)g;
        }
        std::size_t idx = 0;
        for (const auto &run :
             run_text_pipeline(fontSelect, corpus, "zh-CN").shape_result)
        {
            for (const auto &g : run)
            {
                const std::size_t ci = g.logical_idx;
                if (ci >= std::strlen(corpus))
                    continue;
                text_glyph tg{};
                tg.uv = {static_cast<float>(g.uv_bounds.left),
                         static_cast<float>(g.uv_bounds.top),
                         static_cast<float>(g.uv_bounds.right),
                         static_cast<float>(g.uv_bounds.bottom)};
                tg.plane = {static_cast<float>(g.plane_bounds.left),
                            static_cast<float>(g.plane_bounds.top),
                            static_cast<float>(g.plane_bounds.right),
                            static_cast<float>(g.plane_bounds.bottom)};
                tg.advance = static_cast<float>(g.advance_x);
                tg.tex = g.font_ctx->bind.texture_index;
                tg.samp = g.font_ctx->bind.sampler_index;
                // NOTE: 这三项之前漏了 —— yDown 决定字形矩形的上下方向，
                //       shaderFont / pxRange 决定 frag 的 MSDF 分支和抗锯齿范围
                tg.yDown = (g.font_ctx->font.atlas.yOrigin == "top");
                tg.pxRange = static_cast<float>(
                    g.font_ctx->font.atlas.distanceRange.value_or(0.0));
                using FT = mcs::vulkan::font::FontType;
                const FT ftype = g.font_ctx->type;
                switch (ftype)
                {
                case FT::eSDF:
                    tg.shaderFont = 2;
                    break;
                case FT::ePSDF:
                    tg.shaderFont = 3;
                    break;
                case FT::eMSDF:
                    tg.shaderFont = 4;
                    break;
                case FT::eMTSDF:
                    tg.shaderFont = 5;
                    break;
                default:
                    tg.shaderFont = 6; // bitmap
                    break;
                }
                glyphs[static_cast<char32_t>(static_cast<unsigned char>(corpus[ci]))] =
                    tg;
                ++idx;
            }
        }
        std::println("[TEXT] ascii glyph table: {} codepoints", glyphs.size());
    }
    {
        auto &lines = uiUnicodeLines();
        lines[0] = shapeLine("UI ABILITY");
        lines[1] = shapeLine("世界 ABC");
        lines[2] = shapeLine("MSDF 0123");
        lines[3] = shapeLine("😀 OK"); // 😀 在 atlas 里（🙂 不在）
        for (int i = 0; i < 4; ++i)
        {
            const auto &ln = lines[static_cast<std::size_t>(i)];
            std::println("[TEXT] line {}: {} glyphs tex={}", i, ln.glyphs.size(),
                         ln.glyphs.empty() ? 0u : ln.glyphs[0].tex);
        }
    }

    // 离屏层：blur / backdrop / group 的真实渲染目标（每帧 4 张）
    initUiLayers(device, commandPool, GRAPHICS_AND_PRESENT,
                 swapchainBuild.refImageFormat(),
                 static_cast<uint32_t>(
                     samplerManager.find_slot_by_name(font_linear_sampler_key).value()),
                 textureManager, descriptorSetManager);

    // 真实 UI 纹理：九宫格源图 / alpha 遮罩 / 带 mip 链的棋盘
    initUiTextures(device, commandPool, GRAPHICS_AND_PRESENT,
                   static_cast<uint32_t>(
                       samplerManager.find_slot_by_name(ui_clamp_sampler_key).value()),
                   textureManager, descriptorSetManager);

    // 字体图集是在 run_text_pipeline 里懒加载的（槽位 4 起），
    // 必须在这之后再把新槽位写进描述符数组，否则着色器采样到的是未绑定的槽位。
    descriptorSetManager.update_texture(textureManager.view_used_indexes());
    descriptorSetManager.update_sampler(samplerManager.view_used_indexes());

    auto mainPipelineCtx = initPipeline(hardwareCtx, descriptorCtx);
    auto &[pipelineLayout, pipelineOpaque3D, pipelineTransparent3D, pipelineOpaqueUI,
           pipelineTransparentUI, pipelineUILayer, swapchainAttachments,
           pickingAttachments] = mainPipelineCtx;
    auto &[depthResourcesBuild, depthResource, msaaResourcesBuild, msaaResource] =
        swapchainAttachments;
    auto &[pickResourcesBuild, pickResource, resolveResourcesBuild, resolveResource,
           pickingFrames, pickMouse] = pickingAttachments;

    // 每个 frame-in-flight 一套 ShaderBuffers：
    // 第 N 帧用自己的 buffer，上一帧仍可安全读自己的那套；每套仍保留自动扩容。
    constexpr VkDeviceSize kFrameHeapBytes = 64u * 1024u;
    constexpr VkDeviceSize kFrameIndirectBytes = 8u * 1024u;
    constexpr VkDeviceSize kFrameConstantBytes = 4u * 1024u;
    constexpr VkDeviceSize kCorpusVertexBytes = 64u * 1024u;
    constexpr VkDeviceSize kCorpusIndexBytes = 64u * 1024u;
    // 每个 frame-in-flight 一套 ShaderBuffers；扩容只影响自己的那一套。
    std::array<shader_data::ShaderBuffers, MAX_FRAMES_IN_FLIGHT> shaderBuffers;
    for (auto &sb : shaderBuffers)
        sb = shader_data::ShaderBuffers(device, kCorpusVertexBytes, kCorpusIndexBytes,
                                        kFrameHeapBytes, kFrameIndirectBytes,
                                        kFrameConstantBytes);

    // 所有 recorder 程序共用的顶点/索引池：quad + cube（任意 mesh 都从这里切 range）
    {
        const auto vertBytes =
            static_cast<VkDeviceSize>(allVertices.size() * sizeof(Vertex));
        const auto idxBytes =
            static_cast<VkDeviceSize>(allIndices.size() * sizeof(uint32_t));
        for (auto &sb : shaderBuffers)
        {
            sb.globalVertexBuffer.write(0, allVertices.data(), vertBytes);
            sb.globalIndexBuffer.write(0, allIndices.data(), idxBytes);
        }
    }

    auto pickCtx =
        make_aggregate_ref<"pickCtx", "pickResourcesBuild", "pickResource",
                           "resolveResourcesBuild", "resolveResource", "frames", "mouse">(
            pickResourcesBuild, pickResource, resolveResourcesBuild, resolveResource,
            pickingFrames, pickMouse);

    auto globalCtx =
        make_aggregate_ref<"globalCtx", "device", "window", "surface", "swapchainBuild",
                           "swapchain", "frameContext", "commandPool", "commandBuffers",
                           "queue", "meshMap">(
            device, window, surface, swapchainBuild, swapchain, frameContext, commandPool,
            commandBuffers, GRAPHICS_AND_PRESENT, meshMap);

    auto mainCtx =
        make_aggregate_ref<"mainCtx", "pipelineOpaque3D", "pipelineTransparent3D",
                           "pipelineOpaqueUI", "pipelineTransparentUI", "pipelineUILayer",
                           "pipelineLayout", "depthResourcesBuild", "depthResource",
                           "msaaResourcesBuild", "msaaResource", "shaderBuffers">(
            pipelineOpaque3D, pipelineTransparent3D, pipelineOpaqueUI,
            pipelineTransparentUI, pipelineUILayer, pipelineLayout, depthResourcesBuild,
            depthResource, msaaResourcesBuild, msaaResource, shaderBuffers);

    auto mainShaderCtx =
        make_aggregate_ref<"mainShaderCtx", "uniformBuffers", "descriptorSets">(
            uniformBuffers, descriptorSets);

    // 两个 table 并排：左 14/25，右 11/25；占比属于宿主版面。
    auto screen = table_ui::make_screen();
    shader_data::hover_manager hoverManager{};
    // 新的 soaCtx 仅包含 uiRects 和 uiWireRects
    auto soaCtx = make_aggregate_ref<"soaCtx", "screen">(screen);

    // record_info
    auto recordCtx = make_aggregate<"recordCtx", "info">(record_info{});
    auto world =
        make_aggregate_ref<"world", "globalCtx", "mainCtx", "mainShaderCtx", "pickCtx",
                           "recordCtx", "hoverPool", "hoverManager", "fontCtx">(
            globalCtx, mainCtx, mainShaderCtx, pickCtx, recordCtx, hoverPool(),
            hoverManager, fontCtx);
    using world_type = decltype(world);

    using data_type = decltype(soaCtx);

    // diff: [test_dod2] start:  world之后 才能调用 数据API

    // init data

    // 随机生成两个纹理索引和采样器索引

    //diff: [test_dod3] end

    // diff: [test_dod2] end

    static constexpr auto views_matrix_update = [](world_type &world,
                                                   const input_type &inputCtx,
                                                   data_type &soaCtx) {
        const auto &input = inputCtx.input;
        auto &camera = inputCtx.camera; // 类型现在是 GenCamera<...>

        using mcs::vulkan::event::Key;
        const float step = 0.1f;

        // 移动方向由 ViewMatrixObject 的 moveForward/moveRight 等自动处理手系
        if (input.isKeyPressedOrRepeat(Key::eW))
            camera.refView().moveForward(step);
        if (input.isKeyPressedOrRepeat(Key::eS))
            camera.refView().moveForward(-step);
        if (input.isKeyPressedOrRepeat(Key::eA))
            camera.refView().moveRight(-step);
        if (input.isKeyPressedOrRepeat(Key::eD))
            camera.refView().moveRight(step);
        if (input.isKeyPressedOrRepeat(Key::eQ))
            camera.refView().moveUp(-step);
        if (input.isKeyPressedOrRepeat(Key::eE))
            camera.refView().moveUp(step);

        // ========== Ctrl+右键旋转视角 ==========
        {
            static mcs::vulkan::event::position2d_event lastRightPos{};
            static bool isRightDragging = false;
            using mcs::vulkan::event::MouseButtons;

            bool ctrlPressed = input.isKeyPressedOrRepeat(Key::eLEFT_CONTROL) ||
                               input.isKeyPressedOrRepeat(Key::eRIGHT_CONTROL);
            bool curRightPressed =
                input.isMouseButtonPressed(MouseButtons::eMOUSE_BUTTON_RIGHT);

            // clang-format off
            struct DefaultMode {};
            struct PitchOnlyMode {};
            struct YawOnlyMode {};
            struct RollMode {};
            // clang-format on
            using CameraRotateMode =
                std::variant<DefaultMode, PitchOnlyMode, YawOnlyMode, RollMode>;
            constexpr auto getCameraRotateMode =
                [](bool alt, bool shift) noexcept -> CameraRotateMode {
                if (alt && shift)
                    return RollMode{};
                if (alt)
                    return PitchOnlyMode{};
                if (shift)
                    return YawOnlyMode{};
                return DefaultMode{};
            };

            if (curRightPressed && ctrlPressed)
            {
                auto cur = input.cursorPos();
                if (!isRightDragging)
                {
                    lastRightPos = cur;
                    isRightDragging = true;
                }
                else
                {
                    float dx = static_cast<float>(cur.xpos - lastRightPos.xpos);
                    float dy = static_cast<float>(cur.ypos - lastRightPos.ypos);
                    if (dx != 0.0f || dy != 0.0f)
                    {
                        const float sens = 0.005f;
                        auto [rawYaw, rawPitch] =
                            camera::VulkanNDCConfig::ScreenDragToCameraYawPitch(dx, dy,
                                                                                sens);

                        auto &viewObj = camera.refView();
                        glm::vec3 forward = viewObj.getForward();
                        constexpr float maxPitch = glm::radians(89.0f);
                        float curPitch = std::asin(glm::clamp(forward.y, -1.0f, 1.0f));

                        bool altPressed = input.isKeyPressedOrRepeat(Key::eLEFT_ALT) ||
                                          input.isKeyPressedOrRepeat(Key::eRIGHT_ALT);
                        bool shiftPressed =
                            input.isKeyPressedOrRepeat(Key::eLEFT_SHIFT) ||
                            input.isKeyPressedOrRepeat(Key::eRIGHT_SHIFT);

                        glm::quat deltaRot = match(
                            getCameraRotateMode(altPressed, shiftPressed),
                            [&](DefaultMode) noexcept {
                                float pitch =
                                    glm::clamp(curPitch + rawPitch, -maxPitch, maxPitch) -
                                    curPitch;
                                return glm::angleAxis(rawYaw, glm::vec3(0, 1, 0)) *
                                       glm::angleAxis(pitch, viewObj.getRight());
                            },
                            [&](PitchOnlyMode) noexcept {
                                float pitch =
                                    glm::clamp(curPitch + rawPitch, -maxPitch, maxPitch) -
                                    curPitch;
                                return glm::angleAxis(pitch, viewObj.getRight());
                            },
                            [&](YawOnlyMode) noexcept {
                                return glm::angleAxis(rawYaw, glm::vec3(0, 1, 0));
                            },
                            [&](RollMode) noexcept {
                                float rollAngle = rawYaw;
                                return glm::angleAxis(rollAngle, forward);
                            });
                        viewObj.rotateWorld(deltaRot);
                    }
                    lastRightPos = cur;
                }
            }
            else
            {
                isRightDragging = false;
            }
        }
    };

    static constexpr auto views_perspective_update =
        [](world_type &world, const input_type &inputCtx, data_type &soaCtx) {
            const auto &input = inputCtx.input;
            auto &camera = inputCtx.camera;
            using mcs::vulkan::event::Key;

            constexpr float stepDeg = 1.0f; // 度数步长
            constexpr float aspectStep = 0.1f;
            auto &proj = camera.refProjection();

            // FOV 增大（限制不超过 179°）
            if (input.isKeyPressedOrRepeat(Key::eR))
                proj.adjustFovSafe(stepDeg);

            // FOV 减小（必须大于 0°）
            if (input.isKeyPressedOrRepeat(Key::eF))
                proj.adjustFovSafe(-stepDeg);

            // 宽高比增大（无上限，无需保护）
            if (input.isKeyPressedOrRepeat(Key::eT))
                proj.adjustAspect(aspectStep);
            // 宽高比减小（必须大于 0）
            if (input.isKeyPressedOrRepeat(Key::eG))
                proj.adjustAspectSafe(-aspectStep);

            // 近平面减小（必须大于 0）
            if (input.isKeyPressedOrRepeat(Key::eH))
                proj.adjustNearSafe(-stepDeg);
            // 近平面增大（无上限，无需保护）
            if (input.isKeyPressedOrRepeat(Key::eY))
                proj.adjustNearSafe(stepDeg);
            // 远平面增大（无上限，无需保护）
            if (input.isKeyPressedOrRepeat(Key::eU))
                proj.adjustFarSafe(stepDeg);
            // 远平面减小（必须大于 near）
            if (input.isKeyPressedOrRepeat(Key::eJ))
                proj.adjustFarSafe(-stepDeg);

            // 打印当前值
            // std::print("fov: {} deg, aspect: {}, near: {}, far: {}\n", proj.getFov(),
            //            proj.getAspect(), proj.getNear(), proj.getFar());
        };

    // diff: [test_model_matrix3] 小小调整

    static constexpr auto views_ui_camera_update = [](world_type &world,
                                                      const input_type &inputCtx,
                                                      data_type &soaCtx) noexcept {
        const auto &input = inputCtx.input;
        auto &uiCam = inputCtx.uiCamera;
        using mcs::vulkan::event::Key;
        using mcs::vulkan::event::MouseButtons;

        // 窗口尺寸，用于拖拽坐标转换
        auto &swapchain = world.globalCtx.swapchain;
        auto extent = swapchain.refImageExtent();
        float w = static_cast<float>(extent.width);
        float h = static_cast<float>(extent.height);

        // ---------- Alt 修饰键 ----------
        bool alt = input.isKeyPressedOrRepeat(Key::eLEFT_ALT) ||
                   input.isKeyPressedOrRepeat(Key::eRIGHT_ALT);
        if (!alt)
            return;

        // clang-format off
        struct UiTranslateKey { float dx, dy; };
        struct UiDrag { float ndcDx, ndcDy; };
        struct UiZoom { float factor; };
        struct UiRotate { float angle; glm::vec3 axis; };
        struct UiReset {};
        using UiAction = std::variant<UiTranslateKey, UiDrag, UiZoom, UiRotate, UiReset>;
        // clang-format on

        // 统一的执行器（每次直接 match）
        auto exec = [&](const UiAction &action) noexcept {
            match(
                action,
                [&](const UiTranslateKey &t) noexcept {
                    uiCam.refView().moveRight(t.dx);
                    uiCam.refView().moveUp(t.dy);
                },
                [&](const UiDrag &d) noexcept {
                    uiCam.refView().moveRight(d.ndcDx);
                    uiCam.refView().moveUp(d.ndcDy);
                },
                [&](const UiZoom &z) noexcept {
                    uiCam.refProjection().scaleOrthoView(z.factor);
                },
                [&](const UiRotate &r) noexcept {
                    uiCam.refView().rotateWorld(
                        glm::angleAxis(r.angle, glm::normalize(r.axis)));
                },
                [&](const UiReset &) noexcept {
                    uiCam.refView().setPosition(glm::vec3(0.0f));
                    uiCam.refView().setOrientation(glm::identity<glm::quat>());
                    uiCam.refProjection().setOrthoBounds(-1.0f, 1.0f, -1.0f, 1.0f);
                });
        };

        // ---------- 按键平移（Alt + WASD） ----------
        constexpr float keyStep = 0.02f;
        if (input.isKeyPressedOrRepeat(Key::eW))
            exec(UiTranslateKey{0.0f, keyStep}); // 向上
        if (input.isKeyPressedOrRepeat(Key::eS))
            exec(UiTranslateKey{0.0f, -keyStep}); // 向下
        if (input.isKeyPressedOrRepeat(Key::eA))
            exec(UiTranslateKey{-keyStep, 0.0f}); // 向左
        if (input.isKeyPressedOrRepeat(Key::eD))
            exec(UiTranslateKey{keyStep, 0.0f}); // 向右

        // ---------- 缩放（Alt + E/Q） ----------
        constexpr float zoomFactor = 1.05f;
        if (input.isKeyPressedOrRepeat(Key::eE))
            exec(UiZoom{1.0f / zoomFactor}); // 放大
        if (input.isKeyPressedOrRepeat(Key::eQ))
            exec(UiZoom{zoomFactor}); // 缩小

        // ---------- 旋转 ----------
        // 旋转（Alt + R/F 绕 Z，Alt + T/G 绕 Y，Alt + Y/H 绕 X）
        constexpr float rotAngle = glm::radians(10.0f);
        if (input.isKeyPressedOrRepeat(Key::eR))
            exec(UiRotate{rotAngle, glm::vec3(0, 0, 1)});
        if (input.isKeyPressedOrRepeat(Key::eF))
            exec(UiRotate{-rotAngle, glm::vec3(0, 0, 1)});

        if (input.isKeyPressedOrRepeat(Key::eT))
            exec(UiRotate{rotAngle, glm::vec3(0, 1, 0)});
        if (input.isKeyPressedOrRepeat(Key::eG))
            exec(UiRotate{-rotAngle, glm::vec3(0, 1, 0)});
        if (input.isKeyPressedOrRepeat(Key::eY))
            exec(UiRotate{rotAngle, glm::vec3(1, 0, 0)});
        if (input.isKeyPressedOrRepeat(Key::eH))
            exec(UiRotate{-rotAngle, glm::vec3(1, 0, 0)});

        // ---------- 拖拽平移（Alt + 左键） ----------
        {
            static bool wasDragging = false;
            static glm::dvec2 lastCursor{0.0, 0.0};
            bool leftPressed =
                input.isMouseButtonPressed(MouseButtons::eMOUSE_BUTTON_LEFT);

            if (leftPressed)
            {
                auto cur = input.cursorPos();
                if (!wasDragging)
                {
                    lastCursor = {cur.xpos, cur.ypos};
                    wasDragging = true;
                }
                else
                {
                    float dx = static_cast<float>(cur.xpos - lastCursor.x);
                    float dy = static_cast<float>(cur.ypos - lastCursor.y);
                    float ndcDx = (dx / w) * 2.0f;
                    float ndcDy = (dy / h) * 2.0f;
                    // 注意：拖拽鼠标向上（dy<0） => UI 整体上移 => 相机需下移
                    // 相机需要反向移动才能让 UI 跟随鼠标
                    exec(UiDrag{-ndcDx, -ndcDy}); // 之前只有 y 取负，现已修正 x 也取负
                    lastCursor = {cur.xpos, cur.ypos};
                }
            }
            else
            {
                wasDragging = false;
            }
        }

        // ---------- 重置（Alt + Z） ----------
        if (input.isKeyPressedOrRepeat(Key::eZ))
            exec(UiReset{});
    };

    // diff: [test_model_matrix2] end
    static constexpr auto updateVertexData = [](world_type &world, input_type &inputCtx,
                                                data_type &soaCtx,
                                                uint32_t currentFrame) noexcept {

    };

    // diff: [test_indirectdraw] start prepareBatch：动态分配合批资源并填充数据 // NOLINTNEXTLINE
    static constexpr auto prepareBatch = [](world_type &world, input_type &inputCtx,
                                            data_type &soaCtx, uint32_t currentFrame) {
        auto &globalCtx = world.globalCtx;
        auto &mainShaderCtx = world.mainShaderCtx;

        auto &meshMap = globalCtx.meshMap;
    };

    // diff: [test_indirectdraw] end
    // diff: [test_dod5] start

    // ──────────────────────────────────────────────────────────────────────
    // 填全局资源表：名字 -> 对象指针（表本身在 main 外部，见 named_resource）
    //
    //   一、init 后不变：只写这一次；
    //   二、recreateSwapChain 要重新取的项：现在记下初始对象，之后按第二层
    //       的依赖（extent/format/imageCount）决定要不要换。
    // ──────────────────────────────────────────────────────────────────────
    {
        auto &r = named_resource::resources();
        auto &fs = named_resource::frameState();

        // 一、init 后不变
        r.device = &device;
        r.surface = &surface;
        r.queue = &GRAPHICS_AND_PRESENT;
        r.commandPool = &commandPool;
        r.commandBuffers = &commandBuffers;
        r.pipelineLayout = &pipelineLayout;
        r.descriptorSetLayout = &descriptorSetLayout;
        r.descriptorPool = &descriptorPool;
        r.descriptorSets = &descriptorSets;
        r.uniformBuffers = &uniformBuffers;
        r.pickingFrames = &pickingFrames;
        r.shaderBuffers = &shaderBuffers;

        // 宿主侧：每帧状态 / 窗口 / 建造配置
        fs.window = &window;
        fs.frameInfo = &recordCtx.info;
        fs.pickMouse = &pickMouse;
        fs.depthResourcesBuild = &depthResourcesBuild;
        fs.msaaResourcesBuild = &msaaResourcesBuild;
        fs.pickResourcesBuild = &pickResourcesBuild;
        fs.resolveResourcesBuild = &resolveResourcesBuild;

        // 二、recreateSwapChain 必须处理
        r.swapchain = &swapchain;
        r.depthResource = &depthResource;
        r.msaaResource = &msaaResource;
        r.pickResource = &pickResource;
        r.resolveResource = &resolveResource;
        r.pipelines = {{static_string{"pipelineOpaque3D"}, &pipelineOpaque3D},
                       {static_string{"pipelineTransparent3D"}, &pipelineTransparent3D},
                       {static_string{"pipelineOpaqueUI"}, &pipelineOpaqueUI},
                       {static_string{"pipelineTransparentUI"}, &pipelineTransparentUI},
                       {static_string{"pipelineUILayer"}, &pipelineUILayer}};
        r.frameContext = &frameContext;
    }

    static constexpr auto mainPipeline = make_aggregate<"mainPipeline">(
        // NOTE: 布局转换 / 开始渲染 / 管线状态 / 结束渲染 都并进 draw 了
        method<"transitionImageLayout">([](world_type &, input_type &, data_type &) {}),
        method<"beginRendering">([](world_type &, input_type &, data_type &) {}),
        method<"setPipelineState">([](world_type &, input_type &, data_type &) {}),
        method<"draw">([](world_type &world, input_type &inputCtx, data_type &soaCtx) {
            (void)world;
            // 资源从 resources() 取，宿主状态（每帧序号/UI 场景）从 frameState() 取
            auto &r = named_resource::resources();
            auto &fs = named_resource::frameState();

            auto &swapchain = *r.swapchain;
            auto &commandBuffers = *r.commandBuffers;
            auto &pipelineLayout = *r.pipelineLayout;
            auto &descriptorSets = *r.descriptorSets;
            auto &uniformBuffers = *r.uniformBuffers;
            auto &pickingFrames = *r.pickingFrames;
            auto &depthResource = *r.depthResource;
            auto &msaaResource = *r.msaaResource;
            auto &pickResource = *r.pickResource;
            auto &resolveResource = *r.resolveResource;
            auto &depthResourcesBuild = *fs.depthResourcesBuild;

            auto &pipelineTransparentUI = *named_resource::find(
                r.pipelines, static_string{"pipelineTransparentUI"}.view());
            auto &pipelineOpaque3D = *named_resource::find(
                r.pipelines, static_string{"pipelineOpaque3D"}.view());

            // 一个 VkCommandBuffer；绘制录入交给 command_recorder。
            const auto &[currentFrame, imageIndex] = *fs.frameInfo;
            const auto &commandBuffer = commandBuffers[currentFrame];

            const VkDescriptorSet descriptorSet = descriptorSets[currentFrame];

            const VkExtent2D extent = swapchain.refImageExtent();
            const float W = static_cast<float>(extent.width);
            const float H = static_cast<float>(extent.height);

            const VkImage image = swapchain.image(imageIndex);
            const VkImage depthImage = depthResource.image();
            const VkImage msaaImage = msaaResource.image();
            const VkImage pickingImage = pickResource.image();
            const VkImage resolveImage = resolveResource.image();

            const ui_dao::view view{W, H};

            // 帧级：record_builder 代理一切；段由 begin/end 自动开闭。
            command::record_builder frame;
            frame.resources = &r;
            // UBO：当帧一份；UI 相机（槽 1）用单位矩阵
            UniformBufferObject ubo{};
            ubo.cameraInfo[0].view = glm::mat4(1.0F);
            ubo.cameraInfo[0].proj = glm::mat4(1.0F);
            ubo.cameraInfo[1].view = glm::mat4(1.0F);
            ubo.cameraInfo[1].proj = glm::mat4(1.0F);
            std::memcpy(uniformBuffers[currentFrame].mapPtr(), &ubo, sizeof(ubo));

            // 1) 图像转换：交换链 / MSAA / 拾取 / resolve → COLOR，深度 → DEPTH
            const bool hasStencil = depthResourcesBuild.hasStencilComponent();
            const VkImageAspectFlags depthAspect =
                hasStencil ? (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)
                           : VK_IMAGE_ASPECT_DEPTH_BIT;
            const auto to_color = [](VkImage img) {
                return my_render::image_info{
                    .image = img,
                    .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
                    .src = {.layout = VK_IMAGE_LAYOUT_UNDEFINED,
                            .access_mask = VK_ACCESS_2_NONE,
                            .stage_mask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT},
                    .dst = {.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                            .access_mask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                            .stage_mask =
                                VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT}};
            };
            const my_render::image_info depth_transition{
                .image = depthImage,
                .aspect_mask = depthAspect,
                .src = {.layout = VK_IMAGE_LAYOUT_UNDEFINED,
                        .access_mask = VK_ACCESS_2_NONE,
                        .stage_mask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT},
                .dst = {.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                        .access_mask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                        .stage_mask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
                                      VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT}};
            frame.add_transition(to_color(image), to_color(msaaImage),
                                 to_color(pickingImage), to_color(resolveImage),
                                 depth_transition);

            // 2) 开始渲染：MSAA → swapchain resolve，拾取附件，深度附件
            VkRenderingAttachmentInfo color0_clear{
                .sType = sType<VkRenderingAttachmentInfo>(),
                .imageView = msaaResource.imageView(),
                .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT,
                .resolveImageView = swapchain.imageView(imageIndex),
                .resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = {.color = {.float32 = {0.0F, 0.0F, 0.0F, 1.0F}}}};
            VkRenderingAttachmentInfo color1_clear{
                .sType = sType<VkRenderingAttachmentInfo>(),
                .imageView = pickResource.imageView(),
                .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .resolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT,
                .resolveImageView = resolveResource.imageView(),
                .resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = {
                    .color = {.uint32 = {shader_data::hover_invalid,
                                         shader_data::hover_invalid,
                                         shader_data::hover_invalid,
                                         shader_data::hover_invalid}}}}; // ABI v19
            VkRenderingAttachmentInfo depth_clear{
                .sType = sType<VkRenderingAttachmentInfo>(),
                .imageView = depthResource.imageView(),
                .imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = {.depthStencil = {.depth = 1.0F}}};
            if (hasStencil)
                depth_clear.imageLayout =
                    VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

            const auto to_attach = [](const VkRenderingAttachmentInfo &a) {
                command::rendering_info::rendering_attachment r;
                r.imageView = a.imageView;
                r.imageLayout = a.imageLayout;
                r.resolveMode = a.resolveMode;
                r.resolveImageView = a.resolveImageView;
                r.resolveImageLayout = a.resolveImageLayout;
                r.loadOp = a.loadOp;
                r.storeOp = a.storeOp;
                r.clearValue = a.clearValue;
                return r;
            };

            command::rendering_info info;
            info.renderArea = {.offset = {.x = 0, .y = 0}, .extent = extent};
            info.layerCount = 1;
            info.viewMask = 0;
            info.colorAttachments.emplace_back(to_attach(color0_clear));
            info.colorAttachments.emplace_back(to_attach(color1_clear));
            info.depthAttachment = to_attach(depth_clear);
            if (hasStencil)
                info.stencilAttachment = to_attach(depth_clear);
            frame.begin_rendering(std::move(info));

            // 3) 固定状态：pipeline / layout / descriptor / 视口 / 剪裁
            const VkViewport full_vp{0.0F, 0.0F, W, H, 0.0F, 1.0F};
            const VkRect2D full_scissor{{0, 0}, extent};
            frame.setPipeline(*pipelineTransparentUI);
            frame.setPipelineLayout(*pipelineLayout);
            frame.setDescriptorSet(descriptorSet);
            frame.setViewport(full_vp);
            frame.setScissor(full_scissor);
            frame.setCameraIndex(1);
            frame.setDynamicUI(true);
            // recorder 的索引几何来自 meshMap["quad"]（全屏 6 个顶点）
            frame.setMesh(world.globalCtx.meshMap["quad"]);

            // 4) 画一个矩形（位置与尺寸都在 draw 里）
            {

                auto &fontCtx = world.fontCtx;
                render_context context{.cmdBuilder = &frame,
                                       .input = &inputCtx.input,
                                       .clock = &inputCtx.clock,
                                       .fontSelect = &fontCtx.fontSelect,
                                       .fb_w = static_cast<float>(extent.width),
                                       .fb_h = static_cast<float>(extent.height)};
                auto &screen = soaCtx.screen;
                screen.makeRenderDirty(
                    currentFrame); //TODO: frame 不缓存；screen 缓存；兼容性零时解决
                // 先 tick 生成 frame，再录 render；render 不再派生 layout。
                screen.tick(context);
                screen.recorderCmd(currentFrame, context);
            }

            // 5) 结束：resolve 回读 → 交换链交付
            auto &pickMouse = *fs.pickMouse;
            frame.add_transition(my_render::image_info{
                .image = resolveImage,
                .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
                .src = {.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        .access_mask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        .stage_mask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT},
                .dst = {.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                        .access_mask = VK_ACCESS_2_TRANSFER_READ_BIT,
                        .stage_mask = VK_PIPELINE_STAGE_2_TRANSFER_BIT}});
            const std::int32_t px = std::clamp(
                pickMouse.pos.x, 0, static_cast<std::int32_t>(extent.width) - 1);
            const std::int32_t py = std::clamp(
                pickMouse.pos.y, 0, static_cast<std::int32_t>(extent.height) - 1);
            const VkBufferImageCopy region{
                .bufferOffset = 0,
                .bufferRowLength = 0,
                .bufferImageHeight = 0,
                .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                .imageOffset = {px, py, 0},
                .imageExtent = {1, 1, 1}};
            frame.add_copy_image_to_buffer(
                resolveImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                pickingFrames[currentFrame].buffer(), std::span{&region, 1});
            frame.add_transition(my_render::image_info{
                .image = resolveImage,
                .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
                .src = {.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                        .access_mask = VK_ACCESS_2_TRANSFER_READ_BIT,
                        .stage_mask = VK_PIPELINE_STAGE_2_TRANSFER_BIT},
                .dst = {.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        .access_mask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        .stage_mask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT}});
            frame.add_transition(my_render::image_info{
                .image = image,
                .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
                .src = {.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                        .access_mask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        .stage_mask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT},
                .dst = {.layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                        .access_mask = VK_ACCESS_2_NONE,
                        .stage_mask = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT}});

            const std::uint32_t renderVersion = 0;
            frame.replay(commandBuffer, currentFrame, renderVersion);
        }),
        method<"endRendering">([](world_type &, input_type &, data_type &) {}));

    // NOLINTNEXTLINE
    static constexpr auto recordCommandBuffer =
        [](world_type &world, input_type &inputCtx, data_type &soaCtx) {
            auto &globalCtx = world.globalCtx;
            auto &recordCtx = world.recordCtx;
            auto &commandBuffers = globalCtx.commandBuffers;

            auto [currentFrame, imageIndex] = recordCtx.info;
            const auto &commandBuffer = commandBuffers[currentFrame];

            commandBuffer.begin({.sType = sType<VkCommandBufferBeginInfo>()});
            mainPipeline.draw(world, inputCtx, soaCtx); // 全部 vkCmd* 都在 draw 里
            commandBuffer.end();
        };
    // diff: [test_dod5] end

    // NOLINTNEXTLINE
    static constexpr auto recreateSwapChain = [](world_type &world, input_type &inputCtx,
                                                 data_type &soaCtx) constexpr {
        auto &globalCtx = world.globalCtx;
        auto &pickCtx = world.pickCtx;
        auto &mainCtx = world.mainCtx;

        auto &device = globalCtx.device;
        auto &surface = globalCtx.surface;
        auto &swapchainBuild = globalCtx.swapchainBuild;
        auto &swapchain = globalCtx.swapchain;
        auto &camera = inputCtx.camera;
        auto &frameContext = globalCtx.frameContext;

        auto &msaaResourcesBuild = mainCtx.msaaResourcesBuild;
        auto &depthResource = mainCtx.depthResource;
        auto &depthResourcesBuild = mainCtx.depthResourcesBuild;
        auto &msaaResource = mainCtx.msaaResource;

        auto &pickResourcesBuild = pickCtx.pickResourcesBuild;
        auto &pickResource = pickCtx.pickResource;
        auto &resolveResourcesBuild = pickCtx.resolveResourcesBuild;
        auto &resolveResource = pickCtx.resolveResource;
        auto &pickMouse = pickCtx.mouse;

        auto &screen = soaCtx.screen;

        surface.waitGoodFramebufferSize();
        device.waitIdle();

        swapchain = swapchainBuild.rebuild(device, surface);
        auto newExtent = swapchain.refImageExtent();
        VkExtent3D imageExtent = {
            .width = newExtent.width, .height = newExtent.height, .depth = 1};

        screen.updateSize(newExtent.width, newExtent.height);

        msaaResource = msaaResourcesBuild.setCreateInfoExtent(imageExtent).build(device);
        depthResource =
            depthResourcesBuild.setCreateInfoExtent(imageExtent).build(device);
        camera.refProjection().setAspect(newExtent.width /
                                         static_cast<float>(newExtent.height));

        pickResource = pickResourcesBuild.setCreateInfoExtent(imageExtent).build(device);
        resolveResource =
            resolveResourcesBuild.setCreateInfoExtent(imageExtent).build(device);

        pickMouse.valid = false;
        frameContext =
            std::decay_t<decltype(frameContext)>(device, swapchain.imagesSize());
    };
    // diff: [test_dod5] start

    static constexpr auto limit_frame_rate = [](input_type &inputCtx,
                                                float targetFPS) noexcept {
        auto &clk = inputCtx.clock;
        using namespace std::chrono;
        using Clock = FrameClock::Clock;
        using FloatSeconds = duration<float>;

        const auto targetFrameDuration = FloatSeconds(1.0f / targetFPS);
        auto now = Clock::now();

        // 计算下一帧的理想开始时间（基于上一帧结束时间）
        auto nextFrameTime =
            clk.lastTime + duration_cast<Clock::duration>(targetFrameDuration);

        // 如果当前时间已经晚于理想时间，说明上一帧超时，不等待
        if (now < nextFrameTime)
        {
            std::this_thread::sleep_until(nextFrameTime);
            // sleep 后重新获取精确时间，更新 lastTime，避免累积误差
            clk.lastTime = Clock::now();
        }
        else
        {
            // 已经超时，直接更新 lastTime 为当前时间
            clk.lastTime = now;
        }
    };
    static constexpr auto tickClock = [](input_type &inputCtx) noexcept {
        auto &clk = inputCtx.clock;
        auto now = FrameClock::Clock::now();
        if (clk.lastTime.time_since_epoch().count() != 0)
        {
            float raw = std::chrono::duration<float>(now - clk.lastTime).count();
            clk.deltaTime = glm::clamp(raw, 0.001f, 0.1f);
        }
        clk.lastTime = now;
    };
    static constexpr auto FrameRateMonitor = [](world_type &world, input_type &inputCtx,
                                                data_type &soaCtx) {
        auto &clk = inputCtx.clock;
        static auto lastPrint =
            FrameClock::Clock::now(); // 这里的 static 只用于打印间隔，无伤大雅
        static int frames = 0;
        ++frames;
        auto now = FrameClock::Clock::now();
        float elapsed = std::chrono::duration<float>(now - lastPrint).count();
        if (elapsed >= 1.0f)
        {
            float fps = frames / elapsed;
            std::println("[FPS] {:5.1f} (avg frame: {:.3f} ms)", fps, 1000.0f / fps);
            frames = 0;
            lastPrint = now;
        }
    };
    // diff: [test_dod5] end
    static constexpr auto InputController = [](world_type &world, input_type &inputCtx,
                                               data_type &soaCtx) {
        auto &pickCtx = world.pickCtx;
        auto &globalCtx = world.globalCtx;

        auto &input = inputCtx.input;
        auto &pickMouse = pickCtx.mouse;
        auto &swapchain = globalCtx.swapchain;

        Window::pollEvents();

        auto cur = input.cursorPos();
        auto ext = swapchain.refImageExtent();
        if (cur.xpos >= 0 && cur.xpos < static_cast<int>(ext.width) && cur.ypos >= 0 &&
            cur.ypos < static_cast<int>(ext.height))
        {
            pickMouse.pos = {cur.xpos, cur.ypos};
            pickMouse.valid = true;
        }
        else
        {
            pickMouse.valid = false;
        }

        // 无 UI 组件，无需额外输入控制
        // inputController(world, inputCtx, soaCtx); // 已空
    };

    //NOTE: 下面的内联做的更好，编译期的数据更利于优化
    constexpr auto marking_function = ^^decltype([](auto &&...) noexcept {});
    static constexpr auto task_graph = make_task<
        init_task<
            {.name = "input_start", .function = marking_function},
            {.name = "input_end", .function = marking_function},
            {.name = "after_waitForfences_start", .function = marking_function},
            {.name = "after_waitForfences_end", .function = marking_function},
            {.name = "before_recordCommandBuffer_start", .function = marking_function},
            {.name = "before_recordCommandBuffer_end", .function = marking_function}>,
        [] {
            return schedulable_task{
                .task = {.name = "input_handle",
                         .function =
                             ^^decltype([](world_type &world, input_type &inputCtx,
                                           data_type &soaCtx) {
                                 tickClock(inputCtx); // ① 唯一的时间推进
                                 limit_frame_rate(inputCtx,
                                                  60.0f); // ② 帧率限制（可选）
                                 InputController(world, inputCtx, soaCtx);
                                 views_matrix_update(world, inputCtx, soaCtx);
                                 views_perspective_update(world, inputCtx, soaCtx);
                                 views_ui_camera_update(world, inputCtx, soaCtx);
                                 // model_update 已空，可删除此行
                                 FrameRateMonitor(world, inputCtx,
                                                  soaCtx); // ③ 纯监控
                                 // 表只用 glfw_input_translation 的事件；这里清掉旧快照
                                 inputCtx.input.scroll() = {};
                             })},
                .befores = {"input_start"},
                .afters = {"input_end"}};
        },
        [] {
            return schedulable_task{
                .task =
                    {.name = "waitforfences_post_processing",
                     .function = ^^decltype([](world_type &world, input_type &inputCtx,
                                               data_type &soaCtx) {
                         auto &globalCtx = world.globalCtx;
                         auto &pickCtx = world.pickCtx;

                         auto &frameContext = globalCtx.frameContext;

                         auto &pickMouse = pickCtx.mouse;
                         auto &pickingFrames = pickCtx.frames;

                         auto &currentFrame = frameContext.currentFrame;

                         // 等待栅栏后，正式获取图像前
                         // currentFrame == 0 时拾取回读未就绪，不当作"离开"
                         if (currentFrame > 0)
                         {
                             uint32_t readIdx =
                                 (currentFrame - 1 + MAX_FRAMES_IN_FLIGHT) %
                                 MAX_FRAMES_IN_FLIGHT;
                             //diff: [test_dod19] start
                             // ABI v19：回读到的就是 CPU 写进去的 hover_data，不再解码拼装。
                             auto *data = static_cast<shader_data::hover_data *>(
                                 pickingFrames[readIdx].mapPtr());
                             shader_data::hover_data r = *data;
                             if (!pickMouse.valid)
                                 r = shader_data::hover_none; // 光标不在窗口 = 无命中

                             // [PICKDBG] 定位用：每帧打印 GPU 回读原始值（可删）
                             std::println(
                                 "[PICKDBG] frame={} valid={} hover=({:#x}, {}, {}, {})",
                                 currentFrame, pickMouse.valid, r.x, r.y, r.z, r.w);

                             // object 只负责转发：旧对象先收 leave，新对象再收 enter。
                             // 之前只在 r != none 时调用当前对象，光标移走后旧表
                             // 永远收不到 leave，pointer_state.hover 会一直停在旧 cell，
                             // 下一个 raw click 就会按旧 hover 落到错误的表上。
                             auto &hm = world.hoverManager;
                             auto &pool = object_pool();
                             const auto notify =
                                 [&](std::uint32_t object,
                                     const shader_data::hover_data &value) {
                                     if (object == shader_data::hover_invalid)
                                         return;
                                     if (!pool.contains(object))
                                         return;
                                     auto [obj, fn] = pool[object];
                                     if (fn != nullptr && obj != nullptr)
                                         (fn)(value, inputCtx, &soaCtx.screen, obj);
                                 };

                             if (hm.cur.w != r.w)
                             {
                                 notify(hm.cur.w, shader_data::hover_none);
                                 hm.cur = r;
                                 notify(r.w, r);
                             }
                             else if (r.w != shader_data::hover_none.w)
                             {
                                 // 同一对象，cell/element 变了。
                                 notify(r.w, r);
                             }
                             //diff: [test_dod19] end
                         }
                     })},
                .befores = {"after_waitForfences_start"},
                .afters = {"after_waitForfences_end"},
            };
        },
        [] {
            return schedulable_task{
                .task = {.name = "update_upload_data",
                         .function =
                             ^^decltype([](world_type &world, input_type &inputCtx,
                                           data_type &soaCtx) {
                                 auto &globalCtx = world.globalCtx;
                                 auto &mainShaderCtx = world.mainShaderCtx;

                                 auto &frameContext = globalCtx.frameContext;
                                 auto &camera = inputCtx.camera;

                                 auto &currentFrame = frameContext.currentFrame;

                                 auto &uniformBuffers = mainShaderCtx.uniformBuffers;

                                 //diff: [test_dod3] start
                                 // update 已空，删除
                                 // updateVertexData 已空，删除
                                 prepareBatch(world, inputCtx, soaCtx, currentFrame);
                                 //diff: [test_dod3] end
                             })},
                .befores = {"before_recordCommandBuffer_start"},
                .afters = {"before_recordCommandBuffer_end"}};
        }>{};
    std::cout << "task_graph: [begin]\n"
              << task_graph.task_sequence_string_detail() << "\ntask_graph: [end]\n";

    // NOLINTNEXTLINE
    static constexpr auto drawFrame = [](world_type &world, input_type &inputCtx,
                                         data_type &soaCtx) constexpr {
        auto &globalCtx = world.globalCtx;
        auto &pickCtx = world.pickCtx;
        auto &recordCtx = world.recordCtx;

        auto &device = globalCtx.device;

        auto &swapchain = globalCtx.swapchain;
        auto &frameContext = globalCtx.frameContext;
        auto &window = globalCtx.window;
        auto &commandBuffers = globalCtx.commandBuffers;
        const auto &GRAPHICS_AND_PRESENT = globalCtx.queue;

        auto &pickingFrames = pickCtx.frames;
        auto &pickMouse = pickCtx.mouse;

        auto &inFlightFences = frameContext.inFlightFences;
        auto &currentFrame = frameContext.currentFrame;
        auto &presentCompleteSemaphore = frameContext.presentCompleteSemaphore;
        auto &semaphoreIndex = frameContext.semaphoreIndex;
        auto &renderFinishedSemaphore = frameContext.renderFinishedSemaphore;

        while (device.waitForFences(1, inFlightFences[currentFrame], VK_TRUE,
                                    UINT64_MAX) == VK_TIMEOUT)
            ;
        task_graph.invoke_ranges<"after_waitForfences_start", "after_waitForfences_end">(
            world, inputCtx, soaCtx);

        auto [result, imageIndex] = swapchain.acquireNextImage(
            UINT64_MAX, presentCompleteSemaphore[semaphoreIndex], nullptr);
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
        {
            recreateSwapChain(world, inputCtx, soaCtx);
            return;
        }
        if (result != VK_SUCCESS)
            throw std::runtime_error("failed to acquire swap chain image!");
        device.resetFences(1, inFlightFences[currentFrame]);

        task_graph.invoke_ranges<"before_recordCommandBuffer_start",
                                 "before_recordCommandBuffer_end">(world, inputCtx,
                                                                   soaCtx);

        const auto &commandBuffer = commandBuffers[currentFrame];
        commandBuffer.reset({});
        recordCtx.info = {.current_frame = currentFrame, .image_index = imageIndex};
        recordCommandBuffer(world, inputCtx, soaCtx);

        // NOLINTNEXTLINE
        VkPipelineStageFlags waitDestinationStageMask[] = {
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
        GRAPHICS_AND_PRESENT.submit(
            1,
            {.sType = sType<VkSubmitInfo>(),
             .waitSemaphoreCount = 1,
             .pWaitSemaphores = &presentCompleteSemaphore[semaphoreIndex],
             .pWaitDstStageMask = waitDestinationStageMask,
             .commandBufferCount = 1,
             .pCommandBuffers = &*commandBuffer,
             .signalSemaphoreCount = 1,
             .pSignalSemaphores = &renderFinishedSemaphore[imageIndex]},
            inFlightFences[currentFrame]);

        result = GRAPHICS_AND_PRESENT.presentKHR(
            {.sType = sType<VkPresentInfoKHR>(),
             .waitSemaphoreCount = 1,
             .pWaitSemaphores = &renderFinishedSemaphore[imageIndex],
             .swapchainCount = 1,
             .pSwapchains = &(*swapchain),
             .pImageIndices = &imageIndex});
        if (auto &framebufferResized = window.refFramebufferResized();
            result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR ||
            framebufferResized)
        {
            framebufferResized = false;
            recreateSwapChain(world, inputCtx, soaCtx);
        }
        semaphoreIndex = (semaphoreIndex + 1) % presentCompleteSemaphore.size();
        currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
    };
    uint32_t autoExitFrames = 0;
    while (globalCtx.window.shouldClose() == 0)
    {
        task_graph.invoke_ranges<"input_start", "input_end">(world, inputCtx, soaCtx);
        drawFrame(world, inputCtx, soaCtx);
    }
    device.waitIdle();

    // 必须在 device 销毁前清掉静态管线：函数内 static 的析构晚于 device，
    // 否则退出时每条管线都会报 "VkPipeline ... has not been destroyed"
    uiPipelines().reset();

    std::cout << "main done\n";
    return 0;
}
catch (std::exception &e)
{
    std::println("main catch exception: {}", e.what());
}
