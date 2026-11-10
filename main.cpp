#include <cmath>
#include <algorithm>
#include <limits>
#include <array>
#include <cstddef>
#include <numbers>
#include <vector>

#include "tgaimage.h"
#include "model.h"
#include "geometry.h"

struct Vertex {
    ScreenPoint position;
    TGAColor color;
};

using Triangle = std::array<Vertex, 3>;
using DepthBuffer = std::vector<std::vector<double>>;

// TGAColor 使用 BGRA 顺序。
constexpr TGAColor white  = {255, 255, 255, 255};
constexpr TGAColor green  = {  0, 255,   0, 255};
constexpr TGAColor red    = {  0,   0, 255, 255};
constexpr TGAColor blue   = {255, 128,  64, 255};
constexpr TGAColor yellow = {  0, 200, 255, 255};

void line(const Vertex& a, const Vertex& b, TGAImage& framebuffer)
{
    int ax = a.position.x;
    int ay = a.position.y;
    int bx = b.position.x;
    int by = b.position.y;

    bool steep = std::abs(ax - bx) < std::abs(ay - by);
    if (steep) {
        std::swap(ax, ay);
        std::swap(bx, by);
    }

    const Vertex* first = &a;
    const Vertex* last = &b;

    if (ax > bx) {
        std::swap(ax, bx);
        std::swap(ay, by);
        std::swap(first, last);
    }

    for (int x = ax; x <= bx; ++x) {
        double t = ax == bx
            ? 0.0
            : static_cast<double>(x - ax) / (bx - ax);

        int y = static_cast<int>(std::round(ay + (by - ay) * t));

        TGAColor color;
        for (int channel = 0; channel < 4; ++channel) {
            color[channel] = static_cast<unsigned char>(
                (1 - t) * first->color[channel] + t * last->color[channel]
            );
        }

        if (steep) {
            framebuffer.set(y, x, color);
        } else {
            framebuffer.set(x, y, color);
        }
    }
}

double triangle_area(
    const ScreenPoint& a,
    const ScreenPoint& b,
    const ScreenPoint& c
)
{
    return 0.5 * (
        (static_cast<double>(c.x) - a.x) *
        (static_cast<double>(b.y) - a.y)
        -
        (static_cast<double>(b.x) - a.x) *
        (static_cast<double>(c.y) - a.y)
    );
}

void triangle(
    const Triangle& tri,
    TGAImage& framebuffer,
    DepthBuffer& z_buffer
)
{
    const ScreenPoint& p0 = tri[0].position;
    const ScreenPoint& p1 = tri[1].position;
    const ScreenPoint& p2 = tri[2].position;

    const int leftX = std::max(0, std::min({p0.x, p1.x, p2.x}));
    const int leftY = std::max(0, std::min({p0.y, p1.y, p2.y}));
    const int rightX = std::min(
        framebuffer.width() - 1,
        std::max({p0.x, p1.x, p2.x})
    );
    const int rightY = std::min(
        framebuffer.height() - 1,
        std::max({p0.y, p1.y, p2.y})
    );

    const double total_area = triangle_area(p0, p1, p2);
    if (total_area == 0.0) return;

    for (int y = leftY; y <= rightY; ++y) {
        for (int x = leftX; x <= rightX; ++x) {
            const ScreenPoint sample{x, y, 0.0};

            const double a = triangle_area(p1, p2, sample) / total_area;
            const double b = triangle_area(p2, p0, sample) / total_area;
            const double c = triangle_area(p0, p1, sample) / total_area;

            if (a < 0 || b < 0 || c < 0) continue;

            const double z =
                a * tri[0].position.z +
                b * tri[1].position.z +
                c * tri[2].position.z;

            double& stored_z =
                z_buffer[static_cast<std::size_t>(x)]
                        [static_cast<std::size_t>(y)];

            // NDC 深度越小越近；深度相等时保留先绘制的像素。
            if (z >= stored_z) continue;

            stored_z = z;

            TGAColor color = {
                static_cast<unsigned char>(
                    a * tri[0].color[0] +
                    b * tri[1].color[0] +
                    c * tri[2].color[0]
                ),
                static_cast<unsigned char>(
                    a * tri[0].color[1] +
                    b * tri[1].color[1] +
                    c * tri[2].color[1]
                ),
                static_cast<unsigned char>(
                    a * tri[0].color[2] +
                    b * tri[1].color[2] +
                    c * tri[2].color[2]
                ),
                static_cast<unsigned char>(
                    a * tri[0].color[3] +
                    b * tri[1].color[3] +
                    c * tri[2].color[3]
                )
            };

            framebuffer.set(x, y, color);
        }
    }
}

Triangle project_triangle(
    const std::array<Vec3, 3>& positions,
    const std::array<TGAColor, 3>& colors,
    const Matrix4& model_matrix,
    const Matrix4& view_matrix,
    const Matrix4& projection_matrix,
    int width,
    int height
)
{
    Triangle projected{};
    for (std::size_t i = 0; i < positions.size(); ++i) {
        const Vec3& position = positions[i];
        const Vec4 world_position =
            model_matrix * Vec4{position.x, position.y, position.z, 1.0};
        const Vec4 view_position = view_matrix * world_position;
        const Vec4 clip_position = projection_matrix * view_position;

        // 测试顶点均在视锥内，clip_position.w 为正。
        const Vec3 ndc{
            clip_position.x / clip_position.w,
            clip_position.y / clip_position.w,
            clip_position.z / clip_position.w
        };

        const ScreenPoint screen_position{
            static_cast<int>(std::round((ndc.x + 1.0) * 0.5 * (width - 1))),
            static_cast<int>(std::round((ndc.y + 1.0) * 0.5 * (height - 1))),
            ndc.z
        };
        projected[i] = Vertex{screen_position, colors[i]};
    }
    return projected;
}

TGAImage make_depth_image(const DepthBuffer& z_buffer, int width, int height)
{
    double nearest_z = std::numeric_limits<double>::infinity();
    double farthest_z = -std::numeric_limits<double>::infinity();
    for (const std::vector<double>& column : z_buffer) {
        for (const double z : column) {
            if (!std::isfinite(z)) continue;
            nearest_z = std::min(nearest_z, z);
            farthest_z = std::max(farthest_z, z);
        }
    }

    // 按已绘制像素的深度范围拉伸灰度，便于观察较小的深度变化。
    const double depth_range = farthest_z - nearest_z;
    TGAImage depth_image(width, height, TGAImage::GRAYSCALE);
    for (int x = 0; x < width; ++x) {
        const std::vector<double>& column = z_buffer[static_cast<std::size_t>(x)];
        for (int y = 0; y < height; ++y) {
            const double z = column[static_cast<std::size_t>(y)];
            if (!std::isfinite(z)) continue;  // 未绘制的像素保留黑色。

            const double brightness = depth_range > 0.0
                ? (farthest_z - z) / depth_range
                : 1.0;
            const unsigned char gray =
                static_cast<unsigned char>(std::round(255.0 * brightness));
            depth_image.set(x, y, TGAColor{{gray, gray, gray, 255}, 1});
        }
    }
    return depth_image;
}

int main()
{
    constexpr int width = 1024;
    constexpr int height = 1024;

    TGAImage framebuffer(width, height, TGAImage::RGB);

    DepthBuffer z_buffer(
        width,
        std::vector<double>(
            height,
            std::numeric_limits<double>::infinity()
        )
    );

    const std::array<Vec3, 3> triangle_a_positions{{
        {-0.8, -0.65,  0.5},
        { 0.8, -0.65, -0.5},
        { 0.0,  0.80,  0.0}
    }};

    const std::array<Vec3, 3> triangle_b_positions{{
        {-0.8,  0.5, -0.5},
        { 0.8,  0.5,  0.5},
        { 0.0, -0.8,  0.0}
    }};

    // 模型矩阵：这里先使用单位矩阵。
    const Matrix4 model_matrix = Matrix4::newOne();

    // 相机位于 (0, 0, 3)，看向原点。
    const Matrix4 view_matrix = look_at(
        {0.0, 0.0, 3.0},
        {0.0, 0.0, 0.0},
        {0.0, 1.0, 0.0}
    );

    const Matrix4 projection_matrix = perspective(
        std::numbers::pi / 2.0,
        static_cast<double>(width) / height,
        0.1,
        10.0
    );

    const Triangle triangle_a = project_triangle(
        triangle_a_positions,
        {red, red, red},
        model_matrix, view_matrix, projection_matrix,
        width, height
    );

    const Triangle triangle_b = project_triangle(
        triangle_b_positions,
        {green, green, green},
        model_matrix, view_matrix, projection_matrix,
        width, height
    );

    triangle(triangle_a, framebuffer, z_buffer);
    triangle(triangle_b, framebuffer, z_buffer);
    
    if (!framebuffer.write_tga_file("framebuffer.tga", true, false)) return 1;

    const TGAImage depth_image = make_depth_image(z_buffer, width, height);
    return depth_image.write_tga_file("depth.tga", true, false) ? 0 : 1;
}
