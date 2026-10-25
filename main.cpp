#include <cmath>
#include <filesystem>

#include "tgaimage.h"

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

float cross(double ax, double ay, double bx, double by, int x, int y) {
    return (bx-ax) * (y-ay) - (by-ay) * (x-ax);
}

bool inTrangle(int ax, int ay, int bx, int by,int cx, int cy,int x,int y)
{
    float a =cross(ax,ay,bx,by,x,y);
    float b =cross(bx,by,cx,cy,x,y);
    float c =cross(cx,cy,ax,ay,x,y);
    if (a>0)
    {
        if (b>0&&c>0) return true;
        else return false;
    }
    else
    {
        if (b<0&&c<0) return true;
        else return false;
    }
}

void triangle(int ax, int ay, int bx, int by,int cx,int cy, TGAImage &framebuffer, TGAColor c)
{
    int leftX, leftY, rightX, rightY;
    leftX =std::min(std::min(ax,bx),cx);
    leftY =std::min(std::min(ay,by),cy);
    rightX =std::max(std::max(ax,bx),cx);
    rightY =std::max(std::max(ay,by),cy);
    for (int y=leftY; y<=rightY; y++)
    {
        for (int x=leftX; x<=rightX; x++)
        {
            if (inTrangle(ax,ay,bx,by,cx,cy,x,y)) framebuffer.set(x,y,c);
        }
    }
}

int main(int argc, char** argv) {
    constexpr int width  = 64;
    constexpr int height = 64;
    TGAImage framebuffer(width, height, TGAImage::RGB);

    int ax =  7, ay =  3;
    int bx = 12, by = 37;
    int cx = 62, cy = 53;

    line(ax, ay, bx, by, framebuffer, white);
    line(bx, by, cx, cy,  framebuffer, white);
    line(cx, cy, ax, ay,  framebuffer, white);

    framebuffer.set(ax, ay, white);
    framebuffer.set(bx, by, white);
    framebuffer.set(cx, cy, white);

    triangle(ax, ay, bx, by, cx, cy,  framebuffer, white);

    framebuffer.write_tga_file("framebuffer.tga");
    return 0;
}

