#include "model.h"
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
            std::array<int, 3> face;

            for (int i = 0; i < 3; ++i) {
                std::string item;

                if (!(row >> item)) {
                    throw std::runtime_error("面的顶点不足三个");
                }

                // 例如 "24/1/24"：取第一个斜杠之前的 "24"
                std::string position_index =
                    item.substr(0, item.find('/'));

                int index = std::stoi(position_index);

                // 这一版只接受正索引，并检查是否越界
                if (index <= 0 ||
                    index > static_cast<int>(model.positions.size())) {
                    throw std::runtime_error("不支持的索引或索引越界");
                    }

                face[i] = index - 1; // OBJ 编号转换为数组下标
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


