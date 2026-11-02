#pragma once
#include <array>
#include <cstddef>
#include <vector>
#include <string>

// 模型空间：保留浮点精度，供后续坐标变换使用。
struct Vec3 {
    double x, y, z;
};

// 当前光栅器的输入：x/y 已取整为像素坐标，z 保留浮点精度。
struct ScreenPoint {
    int x, y;
    double z;
};

using Face = std::array<std::size_t, 3>;

struct Model {
    std::vector<Vec3> positions;
    std::vector<Face> faces;
};

struct ScreenModel {
    std::vector<ScreenPoint> positions;
    std::vector<Face> faces;
};

Model load_obj(const std::string& filename);
ScreenModel to_screen(const Model& model, int width, int height);
