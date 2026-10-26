#include <cmath>
#include <filesystem>
#include <array>
#include "tgaimage.h"

struct Vertex {
    int x, y, z;
    TGAColor color;
};

using Triangle = std::array<Vertex, 3>;

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

void line(int ax, int ay, int bx, int by, TGAImage &framebuffer, TGAColor color)
{
    bool steep = std::abs(ax-bx) < std::abs(ay-by);
    if (steep) { // 如果线段很陡，就转置图像
        std::swap(ax, ay);
        std::swap(bx, by);
    }
    if (ax >bx)
    {
        std::swap(ax, bx);
        std::swap(ay, by);
    }
    for (int x=ax; x<=bx; x++) {
        float t = (x-ax) / static_cast<float>(bx-ax);
        int y = std::round( ay + (by-ay)*t );
        if (steep) // 如果转置过，就转置回来
            framebuffer.set(y, x, color);
        else
            framebuffer.set(x, y, color);
    }
}

double triangle_area(int ax, int ay, int bx, int by, int cx, int cy)
{
    return 0.5*((cx-ax)*(by-ay)-(bx-ax)*(cy-ay));
}

void triangle(Triangle& tri,TGAImage &framebuffer,std::vector<std::vector<double>>& z_buffer)
{
    int leftX, leftY, rightX, rightY;
    leftX =std::min(std::min(tri[0].x,tri[1].x),tri[2].x);
    leftY =std::min(std::min(tri[0].y,tri[1].y),tri[2].y);
    rightX =std::max(std::max(tri[0].x,tri[1].x),tri[2].x);
    rightY =std::max(std::max(tri[0].y,tri[1].y),tri[2].y);

    double total_area = triangle_area(tri[0].x, tri[0].y, tri[1].x, tri[1].y, tri[2].x, tri[2].y);

//#pragma omp parallel for
    for (int y=leftY; y<rightY; y++)
    {
        for (int x=leftX; x<rightX; x++)
        {
            double a = triangle_area(tri[1].x, tri[1].y, tri[2].x, tri[2].y, x, y) / total_area;
            double b = triangle_area(tri[2].x, tri[2].y, tri[0].x, tri[0].y, x, y) / total_area;
            double c = triangle_area(tri[0].x, tri[0].y, tri[1].x, tri[1].y, x, y) / total_area;
            if (a<0||b<0||c<0) continue;
            double z=a*tri[0].z+b*tri[1].z+c*tri[2].z;
            if (z_buffer[x][y]>z) continue;
            z_buffer[x][y] = z;
            TGAColor color = {static_cast<unsigned char>(a*tri[0].color[0]+b*tri[1].color[0]+c*tri[2].color[0]),
                static_cast<unsigned char>(a*tri[0].color[1]+b*tri[1].color[1]+c*tri[2].color[1]),
            static_cast<unsigned char>(a*tri[0].color[2]+b*tri[1].color[2]+c*tri[2].color[2]),
            static_cast<unsigned char>(a*tri[0].color[3]+b*tri[1].color[3]+c*tri[2].color[3])};
            framebuffer.set(x,y,color);
        }
    }
}

int main(int argc, char** argv) {
    constexpr int width  = 128;
    constexpr int height = 128;
    TGAImage framebuffer(width, height, TGAImage::RGB);
    std::vector<std::vector<double>> z_buffer(
    width, std::vector<double>(height, -1000)
);

    Triangle tri1{{
        {17,  4, -1, {  0,   0, 255, 255}},
        {90, 39, -5, {  0, 255,   0, 255}},
        {23, 90, -7, {255, 128,  64, 255}}
    }};

    Triangle tri2{{
        { 5,  8, -4, {255, 0, 0, 255}},
        {65, 22, -4, {255, 0, 0, 255}},
        {36, 76, -4, {255, 0, 0, 255}}
    }};

    triangle(tri1, framebuffer, z_buffer);
    triangle(tri2, framebuffer, z_buffer);
    return framebuffer.write_tga_file("framebuffer.tga");
    return 0;
}

