// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <cmath>
#include <cstdint>

namespace QuestPointer {
struct Point { float x, y, z; };
struct Vertex { float x, y, z; std::uint32_t color; };
static_assert(sizeof(Vertex) == 16, "XYZ/diffuse vertex layout");
struct Mesh {
    std::array<Vertex, 36> vertices{};
    float length = 0;
    float width = 0;
    bool valid = false;
};
inline Point subtract(Point a, Point b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Point cross(Point a, Point b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline float magnitude(Point a) { return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z); }
inline Point multiply(Point a, float scale) { return {a.x*scale,a.y*scale,a.z*scale}; }
inline bool finite(Point a) { return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z); }

// GeneralsX @bugfix Codex 21/10/2026 Rebuild world-space feedback vertices from endpoints, never rescale old geometry.
inline Mesh build(Point start, Point end, float width, std::uint32_t color) {
    Mesh result;
    if (!finite(start)||!finite(end)||!std::isfinite(width)||width<=0) return result;
    const auto delta = subtract(end,start);
    result.length = magnitude(delta);
    result.width = width;
    if (!std::isfinite(result.length)||result.length<0.000001f) return result;
    const auto direction = multiply(delta,1.0f/result.length);
    const Point reference = std::fabs(direction.z)<0.9f?Point{0,0,1}:Point{0,1,0};
    auto side = cross(direction,reference);
    const float sideLength = magnitude(side);
    if (!std::isfinite(sideLength)||sideLength<0.000001f) return result;
    side = multiply(side,0.5f*width/sideLength);
    const auto up = multiply(cross(direction,side),1.0f);
    std::array<Point,8> corners{};
    for (unsigned i=0;i<8;++i) {
        const auto base = i<4?start:end;
        const float s=(i&1)?1.0f:-1.0f,t=(i&2)?1.0f:-1.0f;
        corners[i]={base.x+s*side.x+t*up.x,base.y+s*side.y+t*up.y,base.z+s*side.z+t*up.z};
        if (!finite(corners[i])) return result;
    }
    constexpr unsigned indices[36]={0,1,2,1,3,2,4,6,5,5,6,7,0,4,1,1,4,5,2,3,6,3,7,6,0,2,4,2,6,4,1,5,3,3,5,7};
    for (unsigned i=0;i<36;++i) {
        const auto p=corners[indices[i]];
        result.vertices[i]={p.x,p.y,p.z,color};
    }
    result.valid=true;
    return result;
}
}
