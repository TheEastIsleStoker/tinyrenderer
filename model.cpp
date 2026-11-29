#include "model.h"

#include <algorithm>
#include <cmath>
#include <array>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <charconv>


FaceCorner parse_face_corner(
    const std::string& token,
    std::size_t position_count,
    std::size_t uv_count,
    std::size_t normal_count
)
{
    const auto first_slash = token.find('/');
    if (first_slash == std::string::npos) {
        throw std::runtime_error("缺少 UV 索引: " + token);
    }

    const auto uv_start = first_slash + 1;
    const auto second_slash = token.find('/', uv_start);
    if (second_slash != std::string::npos &&
        token.find('/', second_slash + 1) != std::string::npos) {
        throw std::runtime_error("面角格式错误: " + token);
    }
    const auto uv_end = second_slash == std::string::npos
        ? token.size()
        : second_slash;

    const auto parse_index = [&](std::size_t start, std::size_t end,
                                 std::size_t count, const std::string& name) {
        if (start == end) {
            throw std::runtime_error("缺少" + name + "索引: " + token);
        }

        const char* first = token.data() + start;
        const char* last = token.data() + end;
        std::size_t index = 0;
        const auto [ptr, ec] = std::from_chars(first, last, index);

        if (ec != std::errc{} || ptr != last || index == 0) {
            throw std::runtime_error(name + "索引必须是有效的正整数: " + token);
        }
        if (index > count) {
            throw std::runtime_error(name + "索引越界: " + token);
        }

        return index - 1;
    };

    const auto position_index = parse_index(0, first_slash, position_count, "位置");
    const auto uv_index = parse_index(uv_start, uv_end, uv_count, "UV");
    std::optional<std::size_t> normal_index = std::nullopt;
    if (second_slash != std::string::npos) {
        normal_index = parse_index(second_slash + 1, token.size(), normal_count, "法线");
    }
    return FaceCorner{position_index, uv_index, normal_index};
}

Model load_obj(const std::string& filename)
{
    std::ifstream file(filename);
    if (!file) {
        throw std::runtime_error("无法打开 OBJ: " + filename);
    }

    Model model;
    std::string line;

    while (std::getline(file, line)) {
        std::istringstream row(line);
        std::string type;
        row >> type;

        if (type == "v") {
            Vec3 position;

            if (!(row >> position.x >> position.y >> position.z)) {
                throw std::runtime_error("顶点位置格式错误");
            }

            model.positions.push_back(position);
        }
        else if (type == "vt") {
            Vec2 uv{};
            if (!(row >> uv.x >> uv.y)) {
                throw std::runtime_error("纹理坐标格式错误: " + line);
            }
            model.uvs.push_back(uv);
        }
        else if (type == "vn")
        {
            Vec3 normal{};

            if (!(row >> normal.x >> normal.y >> normal.z)) {
                throw std::runtime_error("法线格式错误: " + line);
            }

            if (!std::isfinite(normal.x) ||
                !std::isfinite(normal.y) ||
                !std::isfinite(normal.z)) {
                throw std::runtime_error("法线分量必须是有限数值: " + line);
                }

            const double len = std::sqrt(
                normal.x * normal.x +
                normal.y * normal.y +
                normal.z * normal.z
            );

            if (!std::isfinite(len) || len <= 1e-8) {
                throw std::runtime_error("法线长度无效: " + line);
            }

            model.normals.push_back(normal);
        }
        else if (type == "f") {
            Face face;
            for (std::size_t i = 0; i < face.size(); ++i) {
                std::string item;
                if (!(row >> item) || item.front() == '#') {
                    throw std::runtime_error("面的顶点不足三个: " + line);
                }
                face[i] = parse_face_corner(
                    item, model.positions.size(), model.uvs.size(), model.normals.size()
                );
            }

            std::string extra;
            if (row >> extra && extra[0] != '#') {
                throw std::runtime_error("这一版只支持三角面");
            }

            model.faces.push_back(face);
        }
    }

    return model;
}

ScreenModel to_screen(const Model& model, int width, int height)
{
    if (width <= 0 || height <= 0)
        throw std::invalid_argument("屏幕宽高必须为正数");

    ScreenModel screen;
    screen.faces = model.faces;
    if (model.positions.empty()) return screen;

    double minX = model.positions.front().x;
    double maxX = minX;
    double minY = model.positions.front().y;
    double maxY = minY;
    for (const Vec3& position : model.positions) {
        if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z))
            throw std::invalid_argument("顶点坐标必须是有限数值");
        minX = std::min(minX, position.x);
        maxX = std::max(maxX, position.x);
        minY = std::min(minY, position.y);
        maxY = std::max(maxY, position.y);
    }

    // 映射在 double 中计算，仅在输出 ScreenPoint 时取整一次。
    const double spanX = maxX - minX;
    const double spanY = maxY - minY;
    screen.positions.reserve(model.positions.size());
    for (const Vec3& position : model.positions) {
        const double x = spanX == 0.0 ? (width - 1) / 2.0
            : (position.x - minX) / spanX * (width - 1);
        const double y = spanY == 0.0 ? (height - 1) / 2.0
            : (position.y - minY) / spanY * (height - 1);
        screen.positions.push_back({
            static_cast<int>(std::round(x)),
            static_cast<int>(std::round(y)),
            position.z
        });
    }
    return screen;
}
