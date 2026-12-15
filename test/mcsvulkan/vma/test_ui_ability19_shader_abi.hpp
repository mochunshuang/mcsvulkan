// ═══════════════════════════════════════════════════════════════════════
// test_ui_ability19_shader_abi.hpp
//   ABI v19：拾取像素的数据完全由 CPU 定义。
//   与 test_ui_ability7_shader_abi.hpp 的唯一结构差异：
//     实例头部的 (entity_index, hover_fn) 两个 u32 → 一个 hover_data(16B)。
//   实例布局因此整体 +8 字节；所有尺寸/偏移断言已同步。
// ═══════════════════════════════════════════════════════════════════════
#pragma once
#include <cstddef>
#include <cstdint>

#include <glm/glm.hpp>

namespace shader_data
{

    // ═══════════════════════════════════════════════════════════════════════
    // hover_data：拾取像素的完整内容，语义全部由 CPU 定义。
    //   GPU 的职责被压缩到一条约束：把实例里的 hover_data 原样搬进 outPicking。
    //   x / y / z 由 CPU 侧解释；w = 派发用的对象池下标。
    //   全 0xFFFFFFFF = 无命中；0 是合法索引（元素/行/列/对象 0）。
    //   清屏值、shader HOVER_NONE 与 hover_data{} 默认值必须使用同一哨兵。
    // ═══════════════════════════════════════════════════════════════════════
    struct hover_data
    {
        static constexpr std::uint32_t none = 0xFFFFFFFFu;
        std::uint32_t x{none};
        std::uint32_t y{none};
        std::uint32_t z{none};
        std::uint32_t w{none};

        bool operator==(const hover_data &) const = default;
    };
    static_assert(sizeof(hover_data) == 16);
    inline constexpr std::uint32_t hover_invalid = hover_data::none;
    inline constexpr hover_data hover_none{};
    static_assert(hover_none.x == hover_invalid && hover_none.y == hover_invalid &&
                  hover_none.z == hover_invalid && hover_none.w == hover_invalid);
    struct PushData
    {
        std::uint64_t vertexAddress{0};
        std::uint64_t instanceAddress{0}; // GLSL: dataAddress
        std::uint64_t commandConstantsAddress{0};
        std::uint32_t cameraIndex{0};   // 0: 3D, 1: UI
        std::uint32_t renderVersion{0}; // 与 gl_PrimitiveID 打包

        bool operator==(const PushData &) const = default;
        [[nodiscard]] constexpr bool valid() const noexcept
        {
            return vertexAddress != 0 && instanceAddress != 0 &&
                   commandConstantsAddress != 0;
        }
    };
    static_assert(sizeof(PushData) == 32);

    // ── 每帧 UBO：3D/UI 相机 + 灯光（vert/frag 共用同一个块）
    struct CameraInfo
    {
        glm::mat4 view{1.0F};
        glm::mat4 proj{1.0F};
    };
    struct LightInfo
    {
        glm::vec4 pos{0.8F, 0.7F, 1.1F, 1.0F}; // xyz=世界位置, w=强度
        glm::vec4 color{1.0F};
        glm::vec4 ambient{0.0F};
    };
    struct UniformBufferObject
    {
        CameraInfo cameraInfo[2]{};
        LightInfo light{};
    };
    static_assert(sizeof(UniformBufferObject) == 304);
    static_assert(offsetof(UniformBufferObject, light) == 256);

    // ── 协议：7 个机制程序，密集 0..6 ────────────────────────────
    //   shape        SDF coverage：fill / border / shadow 都是它的参数
    //   path_fill    路径谓词 coverage
    //   path_stroke  路径距离 coverage
    //   texture      纹理查表（glyph 是它的 metadata）
    //   blur         邻域卷积
    //   color_matrix 逐点矩阵
    //   noise        程序化
    // 没有 UiRect / Mesh 支撑类型：边框是 shape 的参数，几何始终是 quad。
    enum class Program : std::uint32_t
    {
        Shape = 0,
        PathFill = 1,
        PathStroke = 2,
        Texture = 3,
        Blur = 4,
        ColorMatrix = 5,
        Noise = 6,
        Gradient = 7,
        Filter = 8,
        Mesh = 9,
    };

    inline constexpr std::uint32_t SHAPE_SIZE = 264;
    inline constexpr std::uint32_t PATH_MAX_POINTS = 16;
    inline constexpr std::uint32_t PATH_FILL_SIZE = 392;
    inline constexpr std::uint32_t PATH_STROKE_SIZE = 404;
    inline constexpr std::uint32_t TEX_QUAD_SIZE = 212;
    inline constexpr std::uint32_t BLUR_QUAD_SIZE = 144;
    inline constexpr std::uint32_t COLOR_MATRIX_SIZE = 220;
    inline constexpr std::uint32_t NOISE_QUAD_SIZE = 144;
    inline constexpr std::uint32_t GRADIENT_SIZE = 300;
    inline constexpr std::uint32_t FILTER_SIZE = 184;
    inline constexpr std::uint32_t MESH_QUAD_SIZE = 160;
    inline constexpr std::size_t GRADIENT_MAX_STOPS = 8;
    inline constexpr std::uint32_t COMMAND_CONSTANT_SIZE = 8;

    [[nodiscard]] constexpr std::uint32_t sizeOf(Program program) noexcept
    {
        switch (program)
        {
        case Program::Shape:
            return SHAPE_SIZE;
        case Program::PathFill:
            return PATH_FILL_SIZE;
        case Program::PathStroke:
            return PATH_STROKE_SIZE;
        case Program::Texture:
            return TEX_QUAD_SIZE;
        case Program::Blur:
            return BLUR_QUAD_SIZE;
        case Program::ColorMatrix:
            return COLOR_MATRIX_SIZE;
        case Program::Noise:
            return NOISE_QUAD_SIZE;
        case Program::Gradient:
            return GRADIENT_SIZE;
        case Program::Filter:
            return FILTER_SIZE;
        case Program::Mesh:
            return MESH_QUAD_SIZE;
        }
        return 0;
    }

    // ── 机制 0：Shape（SDF；fill/border/shadow/gradient/四角半径都是参数）
    //     SDF 在像素空间算，border/radius/blur/gradient 都是像素，各向同性。
    struct Shape
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        std::uint32_t effects{0}; // FX_FILL | FX_BORDER | FX_SHADOW
        glm::vec4 colors[4]{};    // fill（四顶点；linear 渐变用）
        glm::vec4 border_color{1.0F};
        glm::mat4 model{1.0F};
        glm::vec2 px_size{1.0F};
        glm::vec4 radii_px{0.0F}; // TL/TR/BR/BL
        float border_px{0.0F};
        float border_soft_px{0.5F};
        glm::vec4 gradient{
            0.0F}; // x=mode(0 per-vertex,1 radial,2 conic), yz=center px, w=radius/repeats
        glm::vec2 shadow_offset_px{0.0F};
        float blur_px{0.0F};
        float spread{1.0F};
        glm::vec4 shadow_color{0.0F};
        glm::vec2 maskParams{8.0F, 8.0F}; // checker 频率
        std::uint32_t maskFlags{0};       // bit0: 程序化 checker alpha mask
        glm::vec2 arc{0.0F}; // 圆弧裁剪（弧度）：x=start, y=end；x==y 不裁剪
    };

    inline constexpr std::uint32_t FX_FILL = 1U;
    inline constexpr std::uint32_t FX_BORDER = 2U;
    inline constexpr std::uint32_t FX_SHADOW = 4U;

    // ── 机制 1：PathFill（type 1；多边形填充，点坐标 [0,1]²）
    struct PathFill
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        glm::vec4 color{1.0F};
        glm::vec4 color_b{1.0F};
        glm::vec2 px_size{1.0F};
        std::uint32_t point_count{0};
        std::uint32_t flags{0}; // bit0: color→color_b 渐变
        float aa_width{1.0F};   // 0 = 硬边（ability2 MODE_PATH_AA 的 off）
        glm::vec2 points[PATH_MAX_POINTS]{};
        std::uint32_t curve_count{0}; // 三次贝塞尔段数（0 = 折线）
        glm::vec2 curve[16]{};        // 每段 4 个控制点：p0,c1,c2,p3
    };

    // ── 机制 2：PathStroke（type 2；折线描边，距离场）
    struct PathStroke
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        glm::vec4 color{1.0F};
        glm::vec4 color_b{1.0F};
        glm::vec2 px_size{1.0F};
        float width{1.0F};
        std::uint32_t point_count{0};
        std::uint32_t cap{1}; // 0=butt, 1=round（join 恒为圆角）
        float aa_width{1.0F}; // 0 = 硬边
        glm::vec2 points[PATH_MAX_POINTS]{};
        glm::vec2 dash{0.0F}; // x=实线长, y=空白长（px）；任一为 0 表示实线
        std::uint32_t curve_count{0}; // 三次贝塞尔段数（0 = 折线）
        glm::vec2 curve[16]{};        // 每段 4 个控制点：p0,c1,c2,p3
    };

    // ── 机制 3：TexQuad（type 3；纹理查表，glyph 是 metadata）
    struct TexQuad
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        UvTransform uvTransform{};
        glm::vec4 color{1.0F};
        glm::vec2 px_size{1.0F};
        glm::vec2 shape{0.0F}; // (圆角px, 边缘px)
        std::uint32_t textureIndex{0};
        std::uint32_t samplerIndex{0};
        float opacity{1.0F};
        std::uint32_t glyph_mode{0};  // FONT_*；仅 glyph_flags bit1 有效
        float px_range{0.0F};         // MSDF 距离场范围
        std::uint32_t glyph_flags{0}; // bit0: modulate；bit1: is-glyph
        UvTransform maskUv{};         // 遮罩纹理 UV 变换（maskFlags bit0）
        std::uint32_t maskTextureIndex{0};
        std::uint32_t maskSamplerIndex{0};
        std::uint32_t maskFlags{0}; // bit0: alpha mask
        float lod{0.0F};            // explicit mipmap lod
        std::uint32_t lodMode{0};   // 0 = implicit, 1 = textureLod
        glm::vec2 src_size{96.0F, 96.0F}; // 九宫格源尺寸（px）
        glm::vec4 border{0.0F}; // 九宫格边框（源 px）：left, top, right, bottom
    };

    // ── 机制 4：Blur（type 4；邻域卷积）
    struct BlurQuad
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        UvTransform uvTransform{};
        glm::vec4 color{1.0F};
        glm::vec2 px_size{1.0F};
        glm::vec2 shape{0.0F};
        std::uint32_t textureIndex{0};
        std::uint32_t samplerIndex{0};
        float radius{8.0F};
        std::uint32_t taps{3};
    };

    // ── 机制 5：ColorMatrix（type 5；逐点矩阵）
    struct ColorMatrix
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        UvTransform uvTransform{};
        glm::vec4 color{1.0F};
        glm::mat4 matrix{1.0F};
        glm::vec4 offset{0.0F};
        glm::vec2 px_size{1.0F};
        std::uint32_t textureIndex{0};
        std::uint32_t samplerIndex{0};
        glm::vec2 shape{0.0F};
        float opacity{1.0F};
    };

    // ── 机制 6：Noise（type 6；程序化）
    struct NoiseQuad
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        glm::vec4 color_a{1.0F};
        glm::vec4 color_b{0.0F, 0.0F, 0.0F, 1.0F};
        glm::vec2 px_size{1.0F};
        glm::vec2 shape{0.0F};
        float frequency{6.0F};
        float seed{0.0F};
        std::uint32_t octaves{4};
        std::uint32_t flags{1}; // bit0: fbm
    };

    // ── 机制 7：Gradient（type 7；多 stop 渐变）
    struct GradientQuad
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        glm::vec2 px_size{1.0F};
        glm::vec2 shape{0.0F}; // (圆角px, 边缘px)
        glm::vec4 color{1.0F};
        std::uint32_t stop_count{2};
        std::uint32_t mode{0}; // 0 linear, 1 radial, 2 conic
        glm::vec2 p0{0.0F};    // 线性起点 / 径向中心 / 圆锥中心
        glm::vec2 p1{1.0F};    // 线性终点 / 径向半径 / 圆锥重复次数
        glm::vec4 stop_color[8]{};
        float stop_pos[8]{};
        float opacity{1.0F};
    };

    // ── 机制 8：Filter（邻域/逐点滤镜；mode 决定算法）
    //   0=dilate 1=erode 2=edge 3=emboss 4=sharpen 5=levels 6=threshold 7=displace
    struct FilterQuad
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        UvTransform uvTransform{};
        glm::vec4 color{1.0F};
        glm::vec2 px_size{1.0F};
        glm::vec2 shape{0.0F};
        std::uint32_t textureIndex{0};
        std::uint32_t samplerIndex{0};
        std::uint32_t texture2{0};   // displacement / 第二输入
        std::uint32_t sampler2{0};
        std::uint32_t mode{0};
        float radius{1.0F};          // 形态学半径 / 位移强度
        glm::vec4 params{0.0F};      // levels: x=black,y=white,z=gamma,w=threshold
        glm::vec4 params2{0.0F};     // 预留
    };

    // ── 机制 9：Mesh（带法线的 3D 实例；Lambert/Blinn）
    struct MeshQuad
    {
        hover_data hover{}; // CPU 定义，GPU 原样搬运
        glm::mat4 model{1.0F};
        UvTransform uvTransform{};
        glm::vec4 color{1.0F};
        glm::vec2 px_size{1.0F};
        glm::vec2 shape{0.0F};
        std::uint32_t textureIndex{0};
        std::uint32_t samplerIndex{0};
        std::uint32_t flags{0}; // bit0: lit
        float specular{0.0F};   // Blinn 高光强度
        glm::vec4 params{0.0F};
    };

    // ── 每条 indirect draw 一条：program + 堆偏移（8 B）
    struct CommandConstant
    {
        std::uint32_t program{0};
        std::uint32_t address_offset{0};
    };
    static_assert(sizeof(CommandConstant) == COMMAND_CONSTANT_SIZE);

    static_assert(sizeof(Shape) == SHAPE_SIZE);
    static_assert(sizeof(PathFill) == PATH_FILL_SIZE);
    static_assert(sizeof(PathStroke) == PATH_STROKE_SIZE);
    static_assert(sizeof(TexQuad) == TEX_QUAD_SIZE);
    static_assert(sizeof(BlurQuad) == BLUR_QUAD_SIZE);
    static_assert(sizeof(ColorMatrix) == COLOR_MATRIX_SIZE);
    static_assert(sizeof(NoiseQuad) == NOISE_QUAD_SIZE);
    static_assert(sizeof(GradientQuad) == GRADIENT_SIZE);
    static_assert(sizeof(FilterQuad) == FILTER_SIZE);
    static_assert(sizeof(MeshQuad) == MESH_QUAD_SIZE);
    static_assert(offsetof(MeshQuad, uvTransform) == 80);
    static_assert(offsetof(MeshQuad, color) == 96);
    static_assert(offsetof(MeshQuad, textureIndex) == 128);
    static_assert(offsetof(MeshQuad, flags) == 136);
    static_assert(offsetof(MeshQuad, specular) == 140);
    static_assert(offsetof(MeshQuad, params) == 144);
    static_assert(offsetof(FilterQuad, uvTransform) == 80);
    static_assert(offsetof(FilterQuad, color) == 96);
    static_assert(offsetof(FilterQuad, px_size) == 112);
    static_assert(offsetof(FilterQuad, textureIndex) == 128);
    static_assert(offsetof(FilterQuad, texture2) == 136);
    static_assert(offsetof(FilterQuad, mode) == 144);
    static_assert(offsetof(FilterQuad, radius) == 148);
    static_assert(offsetof(FilterQuad, params) == 152);
    static_assert(offsetof(FilterQuad, params2) == 168);

    static_assert(offsetof(GradientQuad, px_size) == 80);
    static_assert(offsetof(GradientQuad, shape) == 88);
    static_assert(offsetof(GradientQuad, color) == 96);
    static_assert(offsetof(GradientQuad, stop_count) == 112);
    static_assert(offsetof(GradientQuad, mode) == 116);
    static_assert(offsetof(GradientQuad, p0) == 120);
    static_assert(offsetof(GradientQuad, p1) == 128);
    static_assert(offsetof(GradientQuad, stop_color) == 136);
    static_assert(offsetof(GradientQuad, stop_pos) == 264);
    static_assert(offsetof(GradientQuad, opacity) == 296);

    static_assert(offsetof(Shape, effects) == 16);
    static_assert(offsetof(Shape, colors) == 20);
    static_assert(offsetof(Shape, border_color) == 84);
    static_assert(offsetof(Shape, model) == 100);
    static_assert(offsetof(Shape, px_size) == 164);
    static_assert(offsetof(Shape, radii_px) == 172);
    static_assert(offsetof(Shape, border_px) == 188);
    static_assert(offsetof(Shape, border_soft_px) == 192);
    static_assert(offsetof(Shape, gradient) == 196);
    static_assert(offsetof(Shape, shadow_offset_px) == 212);
    static_assert(offsetof(Shape, blur_px) == 220);
    static_assert(offsetof(Shape, spread) == 224);
    static_assert(offsetof(Shape, shadow_color) == 228);
    static_assert(offsetof(Shape, maskParams) == 244);
    static_assert(offsetof(Shape, maskFlags) == 252);
    static_assert(offsetof(Shape, arc) == 256);

    static_assert(offsetof(PathFill, model) == 16);
    static_assert(offsetof(PathFill, color) == 80);
    static_assert(offsetof(PathFill, color_b) == 96);
    static_assert(offsetof(PathFill, px_size) == 112);
    static_assert(offsetof(PathFill, point_count) == 120);
    static_assert(offsetof(PathFill, flags) == 124);
    static_assert(offsetof(PathFill, aa_width) == 128);
    static_assert(offsetof(PathFill, points) == 132);
    static_assert(offsetof(PathFill, curve_count) == 260);
    static_assert(offsetof(PathFill, curve) == 264);

    static_assert(offsetof(PathStroke, model) == 16);
    static_assert(offsetof(PathStroke, color) == 80);
    static_assert(offsetof(PathStroke, color_b) == 96);
    static_assert(offsetof(PathStroke, px_size) == 112);
    static_assert(offsetof(PathStroke, width) == 120);
    static_assert(offsetof(PathStroke, point_count) == 124);
    static_assert(offsetof(PathStroke, cap) == 128);
    static_assert(offsetof(PathStroke, aa_width) == 132);
    static_assert(offsetof(PathStroke, points) == 136);
    static_assert(offsetof(PathStroke, dash) == 264);
    static_assert(offsetof(PathStroke, curve_count) == 272);
    static_assert(offsetof(PathStroke, curve) == 276);

    static_assert(offsetof(TexQuad, model) == 16);
    static_assert(offsetof(TexQuad, uvTransform) == 80);
    static_assert(offsetof(TexQuad, color) == 96);
    static_assert(offsetof(TexQuad, px_size) == 112);
    static_assert(offsetof(TexQuad, shape) == 120);
    static_assert(offsetof(TexQuad, textureIndex) == 128);
    static_assert(offsetof(TexQuad, samplerIndex) == 132);
    static_assert(offsetof(TexQuad, opacity) == 136);
    static_assert(offsetof(TexQuad, glyph_mode) == 140);
    static_assert(offsetof(TexQuad, px_range) == 144);
    static_assert(offsetof(TexQuad, glyph_flags) == 148);
    static_assert(offsetof(TexQuad, maskUv) == 152);
    static_assert(offsetof(TexQuad, maskTextureIndex) == 168);
    static_assert(offsetof(TexQuad, maskSamplerIndex) == 172);
    static_assert(offsetof(TexQuad, maskFlags) == 176);
    static_assert(offsetof(TexQuad, lod) == 180);
    static_assert(offsetof(TexQuad, lodMode) == 184);
    static_assert(offsetof(TexQuad, src_size) == 188);
    static_assert(offsetof(TexQuad, border) == 196);

    static_assert(offsetof(BlurQuad, model) == 16);
    static_assert(offsetof(BlurQuad, uvTransform) == 80);
    static_assert(offsetof(BlurQuad, color) == 96);
    static_assert(offsetof(BlurQuad, px_size) == 112);
    static_assert(offsetof(BlurQuad, shape) == 120);
    static_assert(offsetof(BlurQuad, textureIndex) == 128);
    static_assert(offsetof(BlurQuad, samplerIndex) == 132);
    static_assert(offsetof(BlurQuad, radius) == 136);
    static_assert(offsetof(BlurQuad, taps) == 140);

    static_assert(offsetof(ColorMatrix, model) == 16);
    static_assert(offsetof(ColorMatrix, uvTransform) == 80);
    static_assert(offsetof(ColorMatrix, color) == 96);
    static_assert(offsetof(ColorMatrix, matrix) == 112);
    static_assert(offsetof(ColorMatrix, offset) == 176);
    static_assert(offsetof(ColorMatrix, px_size) == 192);
    static_assert(offsetof(ColorMatrix, textureIndex) == 200);
    static_assert(offsetof(ColorMatrix, samplerIndex) == 204);
    static_assert(offsetof(ColorMatrix, shape) == 208);
    static_assert(offsetof(ColorMatrix, opacity) == 216);

    static_assert(offsetof(NoiseQuad, model) == 16);
    static_assert(offsetof(NoiseQuad, color_a) == 80);
    static_assert(offsetof(NoiseQuad, color_b) == 96);
    static_assert(offsetof(NoiseQuad, px_size) == 112);
    static_assert(offsetof(NoiseQuad, shape) == 120);
    static_assert(offsetof(NoiseQuad, frequency) == 128);
    static_assert(offsetof(NoiseQuad, seed) == 132);
    static_assert(offsetof(NoiseQuad, octaves) == 136);
    static_assert(offsetof(NoiseQuad, flags) == 140);

    static_assert(static_cast<std::uint32_t>(Program::Shape) == 0);
    static_assert(static_cast<std::uint32_t>(Program::PathFill) == 1);
    static_assert(static_cast<std::uint32_t>(Program::PathStroke) == 2);
    static_assert(static_cast<std::uint32_t>(Program::Texture) == 3);
    static_assert(static_cast<std::uint32_t>(Program::Blur) == 4);
    static_assert(static_cast<std::uint32_t>(Program::ColorMatrix) == 5);
    static_assert(static_cast<std::uint32_t>(Program::Noise) == 6);
    static_assert(static_cast<std::uint32_t>(Program::Gradient) == 7);
    static_assert(static_cast<std::uint32_t>(Program::Filter) == 8);
    static_assert(static_cast<std::uint32_t>(Program::Mesh) == 9);

    /*
  static_assert(sizeof(Shape) == SHAPE_SIZE);
    static_assert(sizeof(PathFill) == PATH_FILL_SIZE);
    static_assert(sizeof(PathStroke) == PATH_STROKE_SIZE);
    static_assert(sizeof(TexQuad) == TEX_QUAD_SIZE);
    static_assert(sizeof(BlurQuad) == BLUR_QUAD_SIZE);
    static_assert(sizeof(ColorMatrix) == COLOR_MATRIX_SIZE);
    static_assert(sizeof(NoiseQuad) == NOISE_QUAD_SIZE);
*/
    template <class T>
    [[nodiscard]] consteval Program program_of() noexcept
    {
        if constexpr (std::is_same_v<Shape, T>)
            return Program::Shape;
        else if constexpr (std::is_same_v<PathFill, T>)
            return Program::PathFill;
        else if constexpr (std::is_same_v<PathStroke, T>)
            return Program::PathStroke;
        else if constexpr (std::is_same_v<TexQuad, T>)
            return Program::Texture;
        else if constexpr (std::is_same_v<BlurQuad, T>)
            return Program::Blur;
        else if constexpr (std::is_same_v<ColorMatrix, T>)
            return Program::ColorMatrix;
        else if constexpr (std::is_same_v<NoiseQuad, T>)
            return Program::Noise;
        else if constexpr (std::is_same_v<GradientQuad, T>)
            return Program::Gradient;
        else if constexpr (std::is_same_v<FilterQuad, T>)
            return Program::Filter;
        else if constexpr (std::is_same_v<MeshQuad, T>)
            return Program::Mesh;
        else
            static_assert(false, "program_of error: none type");
    }
    template <class T>
    [[nodiscard]] consteval std::uint32_t program_value() noexcept
    {
        return static_cast<std::uint32_t>(program_of<T>());
    }

} // namespace shader_data
