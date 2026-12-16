#pragma once

// Shared by C++ scene builders and CUDA. All coordinates and distances are
// metres, +Y up, +X east, -Z north. Angles in radians except Camera::vfov.
#include <cmath>
#include <cstdint>

#if defined(__CUDACC__)
#define HD __host__ __device__ inline
#else
#define HD inline
#endif

namespace polis {

constexpr float PI = 3.14159265358979323846f;
constexpr float TAU = 2.0f * PI;
constexpr uint32_t NONE = ~0u;

struct V3 {
    float x, y, z;
    HD constexpr V3() : x(0), y(0), z(0) {}
    HD constexpr explicit V3(float s) : x(s), y(s), z(s) {}
    HD constexpr V3(float x, float y, float z) : x(x), y(y), z(z) {}
    HD float operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
    HD float& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; }
};

HD constexpr V3 operator+(V3 a, V3 b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
HD constexpr V3 operator-(V3 a, V3 b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
HD constexpr V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
HD constexpr V3 operator*(V3 a, V3 b) { return {a.x*b.x, a.y*b.y, a.z*b.z}; }
HD constexpr V3 operator*(V3 a, float s) { return {a.x*s, a.y*s, a.z*s}; }
HD constexpr V3 operator*(float s, V3 a) { return a*s; }
HD constexpr V3 operator/(V3 a, float s) { return a*(1.0f/s); }
HD constexpr V3 operator/(V3 a, V3 b) { return {a.x/b.x, a.y/b.y, a.z/b.z}; }
HD V3& operator+=(V3& a, V3 b) { return a = a+b; }
HD V3& operator-=(V3& a, V3 b) { return a = a-b; }
HD V3& operator*=(V3& a, V3 b) { return a = a*b; }
HD V3& operator*=(V3& a, float s) { return a = a*s; }
HD V3& operator/=(V3& a, float s) { return a = a/s; }
HD constexpr float dot(V3 a, V3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
HD constexpr V3 cross(V3 a, V3 b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
HD constexpr float length2(V3 a) { return dot(a,a); }
HD float length(V3 a) { return sqrtf(length2(a)); }
HD V3 normalize(V3 a) { float l2 = length2(a); return l2 > 0 ? a/sqrtf(l2) : V3{}; }
HD V3 minv(V3 a, V3 b) { return {fminf(a.x,b.x), fminf(a.y,b.y), fminf(a.z,b.z)}; }
HD V3 maxv(V3 a, V3 b) { return {fmaxf(a.x,b.x), fmaxf(a.y,b.y), fmaxf(a.z,b.z)}; }
HD V3 absv(V3 a) { return {fabsf(a.x), fabsf(a.y), fabsf(a.z)}; }
HD float maxcomp(V3 a) { return fmaxf(a.x, fmaxf(a.y,a.z)); }
HD float mincomp(V3 a) { return fminf(a.x, fminf(a.y,a.z)); }
HD float clamp(float x, float a, float b) { return fminf(b,fmaxf(a,x)); }
HD float saturate(float x) { return clamp(x,0,1); }
HD V3 clamp(V3 x, float a, float b) { return minv(V3(b),maxv(V3(a),x)); }
HD constexpr V3 mix(V3 a, V3 b, float t) { return a + (b-a)*t; }
HD constexpr float mix(float a, float b, float t) { return a + (b-a)*t; }
HD constexpr float radians(float degrees) { return degrees * (PI/180); }

// Matrix columns and translation. A * B applies B first.
struct Affine {
    V3 x{1,0,0}, y{0,1,0}, z{0,0,1}, p{};
};
HD V3 vector(const Affine& a, V3 v) { return a.x*v.x + a.y*v.y + a.z*v.z; }
HD V3 point(const Affine& a, V3 p) { return vector(a,p) + a.p; }
HD V3 normal(const Affine& inv, V3 n) {
    return normalize({dot(inv.x,n), dot(inv.y,n), dot(inv.z,n)});
}
HD Affine operator*(const Affine& a, const Affine& b) {
    return {vector(a,b.x), vector(a,b.y), vector(a,b.z), point(a,b.p)};
}
HD Affine translate(V3 t) { Affine a; a.p=t; return a; }
HD Affine scale(V3 s) { return {{s.x,0,0}, {0,s.y,0}, {0,0,s.z}, {}}; }
HD Affine scale(float s) { return scale(V3(s)); }
HD Affine rotX(float a) {
    float c=cosf(a), s=sinf(a); return {{1,0,0}, {0,c,s}, {0,-s,c}, {}};
}
HD Affine rotY(float a) {
    float c=cosf(a), s=sinf(a); return {{c,0,-s}, {0,1,0}, {s,0,c}, {}};
}
HD Affine rotZ(float a) {
    float c=cosf(a), s=sinf(a); return {{c,s,0}, {-s,c,0}, {0,0,1}, {}};
}
HD Affine rotate(V3 axis, float a) {
    V3 k = normalize(axis);
    float c=cosf(a), s=sinf(a);
    V3 t = k*(1-c);
    return {k*t.x + V3{c,k.z*s,-k.y*s},
            k*t.y + V3{-k.z*s,c,k.x*s},
            k*t.z + V3{k.y*s,-k.x*s,c}, {}};
}
HD float determinant(const Affine& a) { return dot(a.x,cross(a.y,a.z)); }
HD Affine inverse(const Affine& a) {
    V3 u=cross(a.y,a.z), v=cross(a.z,a.x), w=cross(a.x,a.y);
    float r=1.0f / dot(a.x,u);
    return {V3{u.x,v.x,w.x}*r, V3{u.y,v.y,w.y}*r, V3{u.z,v.z,w.z}*r,
            V3{dot(a.p,u),dot(a.p,v),dot(a.p,w)}*(-r)};
}

enum Mat : uint32_t {
    NEUTRAL, SOIL, SAND, SCRUB, LIMESTONE, CRAG, WET_ROCK, MARBLE,
    PLASTER, OCHRE, MUD_BRICK, TERRACOTTA, CERAMIC, WOOD, DARK_WOOD, BARK,
    BRONZE, IRON, GOLD, RED_PAINT, BLUE_PAINT, PIGMENT, SKIN, HAIR, FUR,
    LEATHER, FABRIC, ROPE, SAIL, LEAF, GRASS, SEA, WATER, EMITTER, FLAT, DRY_CLAY,
    RIND, BULB, PEEL, MAT_COUNT, INHERIT = NONE
};

// 0xRRGGBB in LINEAR space, multiplied by the material and instance tint.
using Tint = uint32_t;
constexpr Tint WHITE = 0xffffffu;
HD Tint tint(V3 rgb) {
    V3 c = clamp(rgb,0,1)*255 + V3(0.5f);
    return (uint32_t(c.x)<<16) | (uint32_t(c.y)<<8) | uint32_t(c.z);
}
HD V3 untint(Tint t) {
    return V3{float((t>>16)&255),float((t>>8)&255),float(t&255)}*(1.0f/255);
}

// Octahedral encoding of a unit vector, 16 bits per component.
HD float signNZ(float x) { return x >= 0 ? 1.f : -1.f; }
HD uint32_t packNormal(V3 n) {
    n /= fabsf(n.x)+fabsf(n.y)+fabsf(n.z);
    float x=n.x, y=n.y;
    if (n.z < 0) {
        x = (1-fabsf(n.y))*signNZ(n.x);
        y = (1-fabsf(n.x))*signNZ(n.y);
    }
    return uint32_t(x*32767.5f+32768) | (uint32_t(y*32767.5f+32768)<<16);
}
HD V3 unpackNormal(uint32_t v) {
    float x = float(v&65535)*(2.0f/65535)-1, y = float(v>>16)*(2.0f/65535)-1;
    float z = 1-fabsf(x)-fabsf(y);
    if (z < 0) return normalize({(1-fabsf(y))*signNZ(x),(1-fabsf(x))*signNZ(y),z});
    return normalize({x,y,z});
}

struct Smooth { uint32_t a,b,c; };
struct alignas(16) Tri {
    V3 a;  Mat mat;   // Vertices a, a+e1, a+e2
    V3 e1; Tint tint;
    V3 e2; uint32_t smooth; // NONE = flat, otherwise index into Scene::smooth
};

// Root is tlas[0] (unless empty), then blas[instance.root]. All indices
// absolute. Internal count=0, children [first,first+1]. Leaf count>0,
// contiguous range [first, first+count) in instances (TLAS) or tris (BLAS).
constexpr int BLAS_DEPTH = 36, TLAS_DEPTH = 32; // max edges; stack depth + 1 suffices
struct alignas(16) Node {
    V3 lo; uint32_t first;
    V3 hi; uint32_t count;
};

struct alignas(16) Instance {
    Affine inv;  // world to mesh at frame centre
    V3 velocity; // world m/s. Local ray: point(inv, origin-dt*velocity),
                 // vector(inv,dir) without renormalising. dt in [-shutter/2,+shutter/2].
    uint32_t root;
    Mat mat;     // INHERIT uses Tri::mat
    Tint tint;
    uint32_t id; // stable placement index across TLAS rebuilds
    uint32_t flags;
};
static_assert(sizeof(Node)==32 && sizeof(Tri)==48 && sizeof(Instance)==80 && sizeof(Smooth)==12);

struct Camera {
    V3 eye{}, target{0,0,-1}, up{0,1,0};
    float vfov=40, aperture=0, focus=0; // vertical degrees, lens radius m, focus m (0 = target)
    V3 velocity{}, targetVelocity{};   // m/s during shutter only
    int lighting=1;                    // lighting preset by shot number
};
struct alignas(16) Lamp {
    V3 pos; float radius=0.08f;
    V3 intensity; float pad=0; // RGB radiant intensity, W/sr
};
struct Plume {
    V3 base; float height=6;
    V3 drift; float radius=0.18f; // total wind displacement at the top, base radius m
    float density=0.2f, phase=0;
};
struct Wake {
    V3 stern; float width; // stern centre at time zero and full beam, metres
    V3 velocity; float length; // vessel velocity m/s and visible wake length m
};

} // namespace polis
