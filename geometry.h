//
// Created by TheEast on 2026/11/3.
//

# pragma once
#include <cmath>
#include "model.h"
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