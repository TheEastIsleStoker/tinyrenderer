#pragma once
#include <array>
#include <vector>
#include <string>

struct Vec3 {
    double x, y, z;
};

struct Model {
    std::vector<Vec3> positions;
    std::vector<std::array<int, 3>> faces;
};

Model load_obj(const std::string& filename);
Model to_screen(Model& model,int width, int height);