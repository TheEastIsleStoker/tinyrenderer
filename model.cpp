#include "model.h"

#include <algorithm>
#include <cmath>
#include <array>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>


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
        else if (type == "f") {
            Face face;

            for (std::size_t i = 0; i < face.size(); ++i) {
                std::string item;

                if (!(row >> item)) {
                    throw std::runtime_error("面的顶点不足三个");
                }

                std::string position_index =
                    item.substr(0, item.find('/'));

                int index = std::stoi(position_index);

                if (index <= 0 ||
                    static_cast<std::size_t>(index) > model.positions.size()) {
                    throw std::runtime_error("不支持的索引或索引越界");
                    }

                face[i] = static_cast<std::size_t>(index - 1);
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
