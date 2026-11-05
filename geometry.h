//
// Created by TheEast on 2026/11/3.
//

# pragma once
#include <cmath>
#include <stdexcept>
#include <numbers>
#include "model.h"

struct Vec4
{
    double x, y, z, w;
};

struct Matrix4
{
    double m[4][4]{};

    static Matrix4 newOne()
    {
        return {{
            {1,0,0,0},
                {0,1,0,0},
                {0,0,1,0},
                {0,0,0,1}
        }};
    }
};

inline Vec3 operator+(const Vec3& a, const Vec3& b)
{
    return Vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

inline Vec3 operator-(const Vec3& a, const Vec3& b)
{
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline Vec3 operator*(const Vec3& a, const Vec3& b)
{
    return Vec3(a.x * b.x, a.y * b.y, a.z * b.z);
}
inline Vec3 operator/(const Vec3& a, const Vec3& b)
{
    return Vec3(a.x / b.x, a.y / b.y, a.z / b.z);
}
inline double dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x+a.y*b.y+a.z*b.z;
}
inline Vec3 cross(const Vec3& a, const Vec3& b)
{
    return Vec3{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}
inline double length(const Vec3& a,const Vec3& b)
{
    return std::sqrt((b.x-a.x)*(b.x-a.x)+(b.y-a.y)*(b.y-a.y)+(b.z-a.z)*(b.z-a.z));
}
inline double length(const Vec3& a)
{
    return std::sqrt(a.x*a.x + a.y*a.y + a.z*a.z);
}
inline Vec3 normalize(const Vec3& a,const Vec3& b)
{
    double len = length(a,b);
    Vec3 v=b-a;
    if (len == 0) return {0, 0, 0}; // 零向量不能直接除以长度
    return {v.x / len, v.y / len, v.z / len};
}
inline Vec3 normalize(const Vec3& a)
{
    double len = length(a);
    if (len == 0) return {0, 0, 0};
    return {a.x / len, a.y / len, a.z / len};
}
inline  Vec4 operator*(const Matrix4& a, const Vec4& b)
{
    return Vec4{
        a.m[0][0] * b.x + a.m[0][1] * b.y + a.m[0][2] * b.z + a.m[0][3] * b.w,
        a.m[1][0] * b.x + a.m[1][1] * b.y + a.m[1][2] * b.z + a.m[1][3] * b.w,
        a.m[2][0] * b.x + a.m[2][1] * b.y + a.m[2][2] * b.z + a.m[2][3] * b.w,
        a.m[3][0] *b.x + a.m[3][1] * b.y + a.m[3][2] * b.z + a.m[3][3] * b.w
    };
}
inline Matrix4 operator*(const Matrix4& a, const Matrix4& b) {
    Matrix4 result{};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int k = 0; k < 4; ++k) {
                result.m[i][j] += a.m[i][k] * b.m[k][j];
            }
        }
    }

    return result;
}
inline Matrix4 translation(double x, double y, double z)
{
    return Matrix4{
        {
            {1,0,0,x},
            {0,1,0,y},
            {0,0,1,z},
            {0,0,0,1}
        }
    };
}
inline Matrix4 scaling(double x, double y, double z)
{
    return Matrix4{
        {
            {x,0,0,0},
            {0,y,0,0},
            {0,0,z,0},
            {0,0,0,1}
        }};
}
inline Matrix4 rotation_z(double radians)
{
    return Matrix4{
        {
            {std::cos(radians),-std::sin(radians),0,0},
            {std::sin(radians),std::cos(radians),0,0},
            {0,0,1,0},
            {0,0,0,1}
        }};
}
inline Matrix4 look_at(const Vec3& eye, const Vec3& target, const Vec3& up)
{
    constexpr double epsilon = 1e-8;
    Vec3 forward = target - eye;
    if (length(forward) < epsilon) {
        throw std::invalid_argument("eye 和 target 不能重合");
    }
    forward = normalize(forward);
    if (length(up) < epsilon) {
        throw std::invalid_argument("up 不能是零向量");
    }
    Vec3 right = cross(forward,up );
    if (length(right) < epsilon) {
        throw std::invalid_argument("up 不能与视线平行");
    }
    right = normalize(right);
    Vec3 true_up = cross(right,forward);
    return Matrix4{{
            {right.x,right.y,right.z,-dot(right,eye)},
            {true_up.x, true_up.y, true_up.z, -dot(true_up,eye)},
            {-forward.x, -forward.y, -forward.z, dot(forward,eye)},
            {0,0,0,1}
        }};
}
/// 实现透视矩阵
/// @param fov_y 垂直方向的视野角，单位为弧度
/// @param aspect 画布宽高比
/// @param near_plane 近裁剪面到相机的正距离
/// @param far_plane 远裁剪面到相机的正距离
inline Matrix4 perspective(double fov_y, double aspect, double near_plane, double far_plane)
{
    if (fov_y>=std::numbers::pi||fov_y<=0) throw std::invalid_argument("视野角大小<0或大于180");
    if (aspect<=0) throw std::invalid_argument("长宽比小于0");
    if (near_plane<=0||near_plane>=far_plane) throw std::invalid_argument("近裁切面异常");

    double f = 1.0 / std::tan(fov_y / 2.0);//视野角对应的投影缩放系数

    return Matrix4{
        {
            {f/aspect,0,0,0},
            {0,f,0,0},
            {0,0,-(far_plane+near_plane)/(far_plane-near_plane),-(2*far_plane*near_plane)/(far_plane-near_plane)},
            {0,0,-1,0},
        }};
}