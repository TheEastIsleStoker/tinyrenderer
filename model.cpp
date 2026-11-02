#include "model.h"

#include <algorithm>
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

                std::string position_index =
                    item.substr(0, item.find('/'));

                int index = std::stoi(position_index);

                if (index <= 0 ||
                    index > static_cast<int>(model.positions.size())) {
                    throw std::runtime_error("不支持的索引或索引越界");
                    }

                face[i] = index - 1;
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

Model to_screen(Model& model,int width, int height)
{
    Model newmodel1=model;
    double maxX=0;
    double maxY=0;
    double minX=0;
    double minY=0;
    for (int i = 0; i < model.positions.size(); ++i)
    {
        maxX=std::max(model.positions[i].x,maxX);
        maxY=std::max(model.positions[i].y,maxY);
        minX=std::min(model.positions[i].x,minX);
        minY=std::min(model.positions[i].y,minY);
    }
    int x=maxX-minX;
    int y=maxY-minY;
    for (int i = 0; i < model.positions.size(); ++i)
    {
        newmodel1.positions[i].x=(model.positions[i].x - minX) / (maxX - minX) * (width - 1);
        newmodel1.positions[i].y=(model.positions[i].y-minX) / (maxX - minX) * (height - 1);
    }
    return newmodel1;
}


