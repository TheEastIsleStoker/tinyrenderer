#include <cmath>
#include <algorithm>
#include <limits>
#include <array>
#include "tgaimage.h"
#include "model.h"

struct Vertex {
    ScreenPoint position;
    TGAColor color;
};

using Triangle = std::array<Vertex, 3>;

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

void line(const Vertex& a, const Vertex& b, TGAImage &framebuffer)
{
    int ax = a.position.x;
    int ay = a.position.y;
    int bx = b.position.x;
    int by = b.position.y;
    bool steep = std::abs(ax-bx) < std::abs(ay-by);
    if (steep) {
        std::swap(ax, ay);
        std::swap(bx, by);
    }
    const Vertex* first = &a;
    const Vertex* last = &b;
    if (ax > bx) {
        std::swap(ax, bx);
        std::swap(ay, by);
        std::swap(first, last);
    }
    for (int x = ax; x <= bx; ++x) {
        double t = ax == bx ? 0.0 : static_cast<double>(x-ax) / (bx-ax);
        int y = static_cast<int>(std::round(ay + (by-ay)*t));
        TGAColor color;
        for (int channel = 0; channel < 4; ++channel)
            color[channel] = static_cast<unsigned char>((1-t)*first->color[channel] + t*last->color[channel]);
        if (steep) framebuffer.set(y, x, color);
        else framebuffer.set(x, y, color);
    }
}

double triangle_area(const ScreenPoint& a, const ScreenPoint& b, const ScreenPoint& c)
{
    return 0.5 * ((static_cast<double>(c.x)-a.x) * (static_cast<double>(b.y)-a.y)
                - (static_cast<double>(b.x)-a.x) * (static_cast<double>(c.y)-a.y));
}

void triangle(const Triangle& tri,TGAImage &framebuffer,std::vector<std::vector<double>>& z_buffer)
{
    const ScreenPoint& p0 = tri[0].position;
    const ScreenPoint& p1 = tri[1].position;
    const ScreenPoint& p2 = tri[2].position;
    const int leftX = std::max(0, std::min({p0.x, p1.x, p2.x}));
    const int leftY = std::max(0, std::min({p0.y, p1.y, p2.y}));
    const int rightX = std::min(framebuffer.width()-1, std::max({p0.x, p1.x, p2.x}));
    const int rightY = std::min(framebuffer.height()-1, std::max({p0.y, p1.y, p2.y}));
    const double total_area = triangle_area(p0, p1, p2);
    if (total_area == 0.0) return;

    for (int y = leftY; y <= rightY; ++y) {
        for (int x = leftX; x <= rightX; ++x) {
            const ScreenPoint sample{x, y, 0.0};
            const double a = triangle_area(p1, p2, sample) / total_area;
            const double b = triangle_area(p2, p0, sample) / total_area;
            const double c = triangle_area(p0, p1, sample) / total_area;
            if (a<0||b<0||c<0) continue;
            double z=a*tri[0].position.z+b*tri[1].position.z+c*tri[2].position.z;
            double& stored_z = z_buffer[static_cast<std::size_t>(x)][static_cast<std::size_t>(y)];
            if (stored_z > z) continue;
            stored_z = z;
            TGAColor color = {static_cast<unsigned char>(a*tri[0].color[0]+b*tri[1].color[0]+c*tri[2].color[0]),
                static_cast<unsigned char>(a*tri[0].color[1]+b*tri[1].color[1]+c*tri[2].color[1]),
            static_cast<unsigned char>(a*tri[0].color[2]+b*tri[1].color[2]+c*tri[2].color[2]),
            static_cast<unsigned char>(a*tri[0].color[3]+b*tri[1].color[3]+c*tri[2].color[3])};
            framebuffer.set(x,y,color);
        }
    }
}

int main() {
    constexpr int width  = 1024;
    constexpr int height = 1024;
    TGAImage framebuffer(width, height, TGAImage::RGB);
    std::vector<std::vector<double>> z_buffer(
    width, std::vector<double>(height, -std::numeric_limits<double>::infinity())
);

    const Model model = load_obj("obj/african_head/african_head.obj");
    const ScreenModel screen_model = to_screen(model, width, height);

    for (const Face& face : screen_model.faces) {
        const Triangle tri{{
            {screen_model.positions[face[0]], white},
            {screen_model.positions[face[1]], white},
            {screen_model.positions[face[2]], white}
        }};
        triangle(tri, framebuffer, z_buffer);
        // 线框使用相同顶点：line(tri[0], tri[1], framebuffer);
    }

    return framebuffer.write_tga_file("framebuffer.tga") ? 0 : 1;
}
