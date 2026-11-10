#pragma once
#include <array>
#include <cstddef>
#include <vector>
#include <string>

// 规定为列向量
struct Vec3 {
    double x, y, z;
};

// 光栅器输入：x/y 为整数像素坐标，z 为 NDC 深度（[-1, 1]，越小越近）。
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
// 旧的包围盒映射保留模型空间 z，仅用于无需 NDC 深度的绘制。
ScreenModel to_screen(const Model& model, int width, int height);
