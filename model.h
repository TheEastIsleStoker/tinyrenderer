#pragma once
#include <array>
#include <cstddef>
#include <vector>
#include <string>
#include <optional>

// 规定为列向量
struct Vec3 {
    double x, y, z;
};

struct Vec2
{
    double x, y;
};

// 光栅器输入：x/y 为整数像素坐标，z 为 NDC 深度（[-1, 1]，越小越近）。
struct ScreenPoint {
    int x, y;
    double z;
};

struct FaceCorner
{
    std::size_t position_index, uv_index;
    std::optional<std::size_t> normal_index;
};

using Face = std::array<FaceCorner, 3>;

struct Model {
    std::vector<Vec3> positions;
    std::vector<Vec2> uvs;
    std::vector<Face> faces;
    std::vector<Vec3> normals;
};

Model load_obj(const std::string& filename);
