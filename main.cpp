#include <cmath>
#include <algorithm>
#include <limits>
#include <array>
#include <cstddef>
#include <format>
#include <iostream>
#include <math.h>
#include <numbers>
#include <vector>

#include "tgaimage.h"
#include "model.h"
#include "geometry.h"

struct ClipVertex
{
    Vec4 position;
    Vec2 uv;
    Vec3 normal;
    Vec3 world_position;
};

struct Vertex {
    ScreenPoint position;
    Vec2 uv;
    double inv_w;
    Vec3 normal;//法线向量
    Vec3 world_position;
};

using Triangle = std::array<Vertex, 3>;
using DepthBuffer = std::vector<std::vector<double>>;

enum class ShadingMode
{
    LitTexture,
    Texture,
    Normal,
    Lambert
};

void line(const Vertex& a,const Vertex& b,TGAImage& framebuffer,const TGAColor& color)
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

    if (ax > bx) {
        std::swap(ax, bx);
        std::swap(ay, by);
    }

    for (int x = ax; x <= bx; ++x) {
        double t = ax == bx
            ? 0.0
            : static_cast<double>(x - ax) / (bx - ax);

        int y = static_cast<int>(std::round(ay + (by - ay) * t));

        if (steep) {
            framebuffer.set(y, x, color);
        } else {
            framebuffer.set(x, y, color);
        }
    }
}

double triangle_area(const ScreenPoint& a,const ScreenPoint& b,const ScreenPoint& c)
{
    return 0.5 * (
        (static_cast<double>(b.x) - a.x) *
        (static_cast<double>(c.y) - a.y)
        -
        (static_cast<double>(b.y) - a.y) *
        (static_cast<double>(c.x) - a.x)
    );
}
//Blinn–Phong高光函数
inline double blinn_phong_intensity(
    const Vec3& normal,
    const Vec3& light_direction,
    const Vec3& view_direction,
    double shininess
)
{
    if (dot(normal,light_direction)<=0.0||dot(normal,view_direction)<=0) return 0.0;
    Vec3 H = light_direction+view_direction;//半程向量
    if (length(H)<1e-8||!isfinite(length(H))) return 0.0;
    H = normalize(H);
    double d=std::clamp(normal.x * H.x + normal.y * H.y + normal.z * H.z,0.0,1.0);
    return std::pow(d,shininess);

}

//顶点变到裁剪空间
ClipVertex to_clip_vertex(
    const Vec3& position,
    const Vec2& uv,
    const Vec3& world_normal,
    const Vec3 world_position,
    const Matrix4& mvp
)
{
    const Vec4 clip_position =
        mvp * Vec4{position.x, position.y, position.z, 1.0};

    return ClipVertex{clip_position, uv, world_normal,world_position};
}

std::vector<ClipVertex> clip_against_near(const std::array<ClipVertex, 3>& vertices)
{
    std::vector<ClipVertex> result;
    result.reserve(4);
    for (std::size_t i = 0; i < vertices.size(); ++i)
    {
        const ClipVertex& a=vertices[i];
        const ClipVertex& b=vertices[(i + 1) % vertices.size()];

        const double da =a.position.z + a.position.w;
        const double db =b.position.z + b.position.w;
        if (da >= 0.0) result.push_back(a);

        if ((da>0.0&&db<0.0)||(da<0.0&&db>0.0))
        {
            const double t = da / (da - db);

            const auto interpolate = [t](const Vec4& from, const Vec4& to) {
                return Vec4{
                    std::lerp(from.x, to.x, t),
                    std::lerp(from.y, to.y, t),
                    std::lerp(from.z, to.z, t),
                    std::lerp(from.w, to.w, t)
                };
            };

            const auto interpolate2 = [t](const Vec2& from, const Vec2& to)
            {
                return Vec2{
                    std::lerp(from.x, to.x, t),
                    std::lerp(from.y, to.y, t),
                };
            };
            result.push_back(ClipVertex{
                interpolate(a.position, b.position),
                interpolate2(a.uv, b.uv),
                Vec3{
                    std::lerp(a.normal.x, b.normal.x, t),
                    std::lerp(a.normal.y, b.normal.y, t),
                    std::lerp(a.normal.z, b.normal.z, t)
                },
                Vec3{
                    std::lerp(a.world_position.x, b.world_position.x, t),
                    std::lerp(a.world_position.y, b.world_position.y, t),
                    std::lerp(a.world_position.z, b.world_position.z, t)}
            });
        }
    }
    return result;
}


//算出屏幕像素坐标和深度
Vertex clip_to_screen(const ClipVertex& vertex,int width,int height)
{
    const Vec4& p = vertex.position;
    const Vec3 ndc{p.x / p.w, p.y / p.w, p.z / p.w};

    const ScreenPoint screen_position{
        static_cast<int>(std::round((ndc.x + 1.0) * 0.5 * (width - 1))),
        static_cast<int>(std::round((ndc.y + 1.0) * 0.5 * (height - 1))),
        ndc.z
    };

    return Vertex{screen_position, vertex.uv,1.0/p.w, vertex.normal,vertex.world_position};
}


std::vector<Triangle> project_triangle(
    const std::array<Vec3, 3>& positions,
    const std::array<Vec2, 3>& uvs,
    const std::array<Vec3, 3>& world_normals,
    const std::array<Vec3, 3>& world_position,
    const Matrix4& model_matrix,
    const Matrix4& view_matrix,
    const Matrix4& projection_matrix,
    int width,
    int height
)
{
    const Matrix4 mvp = projection_matrix * view_matrix * model_matrix;

    std::array<ClipVertex, 3> clip_vertices{};
    for (std::size_t i = 0; i < clip_vertices.size(); ++i) {
        clip_vertices[i] = to_clip_vertex(positions[i], uvs[i], world_normals[i],world_position[i], mvp);
    }

    const auto polygon = clip_against_near(clip_vertices);
    if (polygon.size() < 3) return {};

    std::vector<Vertex> screen_vertices;
    for (const ClipVertex& vertex : polygon) {
        const double w = vertex.position.w;
        if (!std::isfinite(w) || w <= 1e-8) return {};

        screen_vertices.push_back(clip_to_screen(vertex, width, height));
    }

    std::vector<Triangle> triangles;
    for (std::size_t i = 1; i + 1 < screen_vertices.size(); ++i) {
        triangles.push_back(Triangle{
            screen_vertices[0], screen_vertices[i], screen_vertices[i + 1]
        });
    }
    return triangles;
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


    const double depth_range = farthest_z - nearest_z;
    TGAImage depth_image(width, height, TGAImage::GRAYSCALE);
    for (int x = 0; x < width; ++x) {
        const std::vector<double>& column = z_buffer[static_cast<std::size_t>(x)];
        for (int y = 0; y < height; ++y) {
            const double z = column[static_cast<std::size_t>(y)];
            if (!std::isfinite(z)) continue;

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

TGAImage load_texture(const std::string& filename)
{
    TGAImage texture;
    if (!texture.read_tga_file(filename)) {
        throw std::runtime_error("无法读取纹理: " + filename);
    }

    if (texture.width() <= 0 || texture.height() <= 0) {
        throw std::runtime_error("纹理尺寸无效: " + filename);
    }

    const TGAColor pixel = texture.get(0, 0);
    if (pixel.bytespp != TGAImage::RGB && pixel.bytespp != TGAImage::RGBA) {
        throw std::runtime_error("纹理必须是 RGB 或 RGBA: " + filename);
    }

    return texture;
}

TGAColor sample_nearest(const TGAImage& texture,const Vec2& uv)
{
    if (texture.width() <= 0 || texture.height() <= 0) throw std::runtime_error("纹理宽高必须大于零");
    if (!std::isfinite(uv.x)||!std::isfinite(uv.y)) throw std::runtime_error("U、V 必须是有限数值");

    const double u = std::clamp(uv.x, 0.0, 1.0);
    const double v = std::clamp(uv.y, 0.0, 1.0);

    const int x = static_cast<int>(std::round(u * (texture.width() - 1)));
    const int y = static_cast<int>(std::round((1.0 - v) * (texture.height() - 1)));

    return texture.get(x, y);
}

TGAColor normal_to_color(const Vec3& normal)
{
    double blue=std::clamp((normal.z*0.5+0.5),0.0,1.0)*255.0;
    double green=std::clamp((normal.y*0.5+0.5),0.0,1.0)*255.0;
    double red=std::clamp((normal.x*0.5+0.5),0.0,1.0)*255.0;
    return{
        {
            static_cast<std::uint8_t>(std::round(blue)),
            static_cast<std::uint8_t>(std::round(green)),
            static_cast<std::uint8_t>(std::round(red)),
                    255
        },
        4
    };
}
TGAColor intensity_to_color(double intensity)
{
    intensity = std::clamp(intensity,0.0,1.0);
    const std::uint8_t gry=static_cast<std::uint8_t>(std::round(intensity*255.0));
    return TGAColor{{gry,gry,gry,255},4};
}
std::optional<Vec3> interpolate_normal(
    const Triangle& tri,
    double a,
    double b,
    double c
)
{
    const double q =
        a * tri[0].inv_w +
        b * tri[1].inv_w +
        c * tri[2].inv_w;

    if (!std::isfinite(q) || q <= 0.0) {
        return std::nullopt;
    }

    const Vec3 normal{
        (a * tri[0].normal.x * tri[0].inv_w +
         b * tri[1].normal.x * tri[1].inv_w +
         c * tri[2].normal.x * tri[2].inv_w) / q,

        (a * tri[0].normal.y * tri[0].inv_w +
         b * tri[1].normal.y * tri[1].inv_w +
         c * tri[2].normal.y * tri[2].inv_w) / q,

        (a * tri[0].normal.z * tri[0].inv_w +
         b * tri[1].normal.z * tri[1].inv_w +
         c * tri[2].normal.z * tri[2].inv_w) / q
    };

    const double len = length(normal);
    if (!std::isfinite(len) || len <= 1e-8) {
        return std::nullopt;
    }

    return normalize(normal);
}

std::optional<Vec3> interpolate_world_position(
    const Triangle& tri,
    double a,
    double b,
    double c
)
{
    const double q =
        a * tri[0].inv_w +
        b * tri[1].inv_w +
        c * tri[2].inv_w;

    if (!std::isfinite(q) || q <= 0.0) {
        return std::nullopt;
    }

    const Vec3 world_position{
        (a * tri[0].world_position.x * tri[0].inv_w +
         b * tri[1].world_position.x * tri[1].inv_w +
         c * tri[2].world_position.x * tri[2].inv_w) / q,

        (a * tri[0].world_position.y * tri[0].inv_w +
         b * tri[1].world_position.y * tri[1].inv_w +
         c * tri[2].world_position.y * tri[2].inv_w) / q,

        (a * tri[0].world_position.z * tri[0].inv_w +
         b * tri[1].world_position.z * tri[1].inv_w +
         c * tri[2].world_position.z * tri[2].inv_w) / q
    };

    if (!std::isfinite(world_position.x) ||
        !std::isfinite(world_position.y) ||
        !std::isfinite(world_position.z)) {
        return std::nullopt;
    }

    return world_position;
}

TGAColor apply_lighting(
    const TGAColor& texel,
    double diffuse_intensity,
    double ambient_strength,
    double diffuse_strength,
    double specular_intensity,
    double specular_strength
)
{
    double light=ambient_strength + diffuse_strength * diffuse_intensity;
    double highlight = 255.0 * specular_strength * specular_intensity;
    double blue=std::round(std::clamp(static_cast<double>(texel.bgra[0])*light+highlight,0.0,255.0));
    double green=std::round(std::clamp(static_cast<double>(texel.bgra[1])*light+highlight,0.0,255.0));
    double red=std::round(std::clamp(static_cast<double>(texel.bgra[2])*light+highlight,0.0,255.0));
    return{
        {
            static_cast<std::uint8_t>(blue),
            static_cast<std::uint8_t>(green),
            static_cast<std::uint8_t>(red),
            255
        },
    4};
}
struct RenderSettings {
    bool cull_back_faces = true;
    bool perspective_correct = true;
    bool smooth_shading = true;
    bool ambient_enabled=false;
    double ambient_strength=0.1;
    double diffuse_strength=0.9;
    double specular_strength = 0.3;
    double shininess = 32.0;
    ShadingMode mode = ShadingMode::LitTexture;
    Vec3 light_direction = normalize(Vec3{1.0, 1.0, 1.0});
    Vec3 camera_position;
};
void triangle(
    const Triangle& tri,
    TGAImage& framebuffer,
    DepthBuffer& z_buffer,
    const TGAImage& texture,
    const RenderSettings& settings
)
{
    // 单色验证时改为 false；仅影响 LitTexture 模式。
    constexpr bool use_texture = true;
    const TGAColor base_color{{128, 128, 128, 255}, 4};

    if (settings.mode == ShadingMode::LitTexture &&
        (!std::isfinite(settings.specular_strength) || settings.specular_strength < 0.0 ||
         !std::isfinite(settings.shininess) || settings.shininess <= 0.0)) {
        throw std::invalid_argument("高光强度必须有限且非负，高光指数必须有限且大于零");
    }

    const ScreenPoint& p0 = tri[0].position;
    const ScreenPoint& p1 = tri[1].position;
    const ScreenPoint& p2 = tri[2].position;

    const double total_area = triangle_area(p0, p1, p2);
    if (total_area == 0.0) return;
    if (total_area < 0&&settings.cull_back_faces) return;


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

            if (settings.mode ==ShadingMode::Normal||settings.mode ==ShadingMode::Lambert)
            {
                Vec3 normal = tri[0].normal;
                if (settings.smooth_shading) {
                    const auto interpolated = interpolate_normal(tri, a, b, c);
                    if (!interpolated.has_value()) continue;
                    normal = interpolated.value();
                }

                const TGAColor color = settings.mode == ShadingMode::Normal
                    ? normal_to_color(normal)
                    : intensity_to_color(lambert_intensity(normal, settings.light_direction));
                stored_z = z;
                framebuffer.set(x, y, color);
                continue;
            }
            TGAColor color = base_color;
            if (settings.mode != ShadingMode::LitTexture || use_texture) {
                Vec2 uv{};

                if (!settings.perspective_correct)
                {
                    uv.x=a*tri[0].uv.x+b*tri[1].uv.x+c*tri[2].uv.x;
                    uv.y=a*tri[0].uv.y+b*tri[1].uv.y+c*tri[2].uv.y;
                }
                else
                {
                    const double q =
                        a * tri[0].inv_w + b * tri[1].inv_w + c * tri[2].inv_w;
                    if (!std::isfinite(q) || q <= 0.0) continue;

                    uv.x = (
                        a * tri[0].uv.x * tri[0].inv_w +
                        b * tri[1].uv.x * tri[1].inv_w +
                        c * tri[2].uv.x * tri[2].inv_w
                    ) / q;
                    uv.y = (
                        a * tri[0].uv.y * tri[0].inv_w +
                        b * tri[1].uv.y * tri[1].inv_w +
                        c * tri[2].uv.y * tri[2].inv_w
                    ) / q;
                }
                color = sample_nearest(texture, uv);
            }
            if (settings.mode == ShadingMode::LitTexture)
            {
                Vec3 normal = tri[0].normal;
                if (settings.smooth_shading)
                {
                    const auto interpolated = interpolate_normal(tri, a, b, c);
                    if (!interpolated.has_value()) continue;
                    normal = interpolated.value();
                }

                const double intensity = lambert_intensity(normal, settings.light_direction);
                const double ambient = settings.ambient_enabled ? settings.ambient_strength : 0.0;
                double specular = 0.0;
                if (settings.specular_strength > 0.0) {
                    const auto world_position = interpolate_world_position(tri, a, b, c);
                    if (!world_position.has_value()) continue;

                    const Vec3 to_camera = settings.camera_position - world_position.value();
                    const double view_length = length(to_camera);
                    if (std::isfinite(view_length) && view_length > 1e-8) {
                        const Vec3 view_direction = normalize(to_camera);
                        specular = blinn_phong_intensity(
                            normal, settings.light_direction, view_direction, settings.shininess
                        );
                    }
                }
                color = apply_lighting(
                    color, intensity, ambient, settings.diffuse_strength,
                    specular, settings.specular_strength
                );
            }
            stored_z = z;
            framebuffer.set(x, y, color);
        }
    }
}

int main()
{
    constexpr int width = 1024;
    constexpr int height = 1024;

    const Vec3 eye={2.0, 0.5, 3.0};
    const Vec3 target={0.0, 0.0, 0.0};
    const Vec3 up={0.0, 1.0, 0.0};

    RenderSettings settings{};
    settings.camera_position = eye;

    Model model=load_obj("obj/african_head/african_head.obj");
    const TGAImage diffuse = load_texture("obj/african_head/african_head_diffuse.tga");

    const Matrix4 model_matrix = Matrix4::newOne();

    const Matrix4 normal_matrix = make_normal_matrix(model_matrix);//把法线从模型空间转换到世界空间的变换矩阵

    const Matrix4 view_matrix = look_at(eye,target,up);

    const Matrix4 projection_matrix = perspective(
        std::numbers::pi / 2.0,
        static_cast<double>(width) / height,
        0.1,
        10.0
    );

    TGAImage framebuffer(width, height, TGAImage::RGB);
    DepthBuffer z_buffer(width, std::vector<double>(height, std::numeric_limits<double>::infinity()));

    for (const Face& face : model.faces) {
        const std::array<Vec3, 3> pos{
            model.positions[face[0].position_index],
            model.positions[face[1].position_index],
            model.positions[face[2].position_index],
        };
        const std::array<Vec2, 3> uvs{
            model.uvs[face[0].uv_index],
            model.uvs[face[1].uv_index],
            model.uvs[face[2].uv_index]
        };
        std::array<Vec3, 3> world_positions{};
        for (std::size_t i = 0; i < pos.size(); ++i) {
            const Vec4 world_position = model_matrix * Vec4{pos[i].x, pos[i].y, pos[i].z, 1.0};
            world_positions[i] = Vec3{world_position.x, world_position.y, world_position.z};
        }

        const std::optional<Vec3> normal = face_normal(world_positions);
        if (!normal.has_value()) continue;
        std::array<Vec3, 3> world_normals{normal.value(),normal.value(),normal.value()};
        if (settings.smooth_shading&&face[0].normal_index.has_value()&&face[1].normal_index.has_value()&&face[2].normal_index.has_value())
        {
            for (int i = 0; i < 3; ++i)
            {
                std::size_t index=face[i].normal_index.value();
                world_normals[i]=transform_normal(model.normals[index],normal_matrix);
            }
        }
        const auto triangles = project_triangle(
            pos, uvs, world_normals, world_positions,
            model_matrix, view_matrix, projection_matrix, width, height
        );

        for (const Triangle& tri : triangles) {
            triangle(
                tri, framebuffer, z_buffer, diffuse, settings
            );
        }
    }
    return framebuffer.write_tga_file("framebuffer.tga", true, false) ? 0 : 1;
}
