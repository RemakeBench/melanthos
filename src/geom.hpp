#pragma once

// Host-side geometry in metres, +Y up, counterclockwise from outside.
// Build near a local origin, then place with an Affine. This preserves
// millimetre detail on distant objects and allows reusing the same BLAS.
// Use positive dimensions, at least three sides and distinct consecutive
// samples. Invalid dimensions or collapsed segments throw invalid_argument.
#include "scene.hpp"

#include <initializer_list>
#include <span>

namespace polis::geo {

// SplitMix64. Each module or object should own an independently seeded stream.
class Rng {
    uint64_t state;
public:
    explicit Rng(uint64_t seed) : state(seed) {}
    uint32_t next() {
        uint64_t z=(state+=0x9e3779b97f4a7c15ull);
        z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;
        z=(z^(z>>27))*0x94d049bb133111ebull;
        return uint32_t((z^(z>>31))>>32);
    }
    float unit() { return float(next()>>8)*(1.f/16777216); } // [0,1)
    float range(float lo,float hi) { return mix(lo,hi,unit()); }
    uint32_t index(uint32_t n) { return uint32_t((uint64_t(next())*n)>>32); } // [0,n), n>0
    bool chance(float p) { return unit()<p; }
};

// Sizes are full lengths. Negative bevel selects a proportionate chamfer,
// positive sets the cut in metres, zero leaves square edges for hidden joins.
// Ashlar varies the corner cuts and dressing within the specified envelope.
void block(Mesh& m,V3 centre,V3 size,Mat mat,float bevel=-1,Tint color=WHITE);
void ashlar(Mesh& m,V3 centre,V3 size,Mat mat,uint32_t seed,float bevel=-1,Tint color=WHITE);

// End centres a and b. Height runs along up projected perpendicular to the
// beam. Posts may be pointed at either end. For a crisp rim use bevel=0.
void beam(Mesh& m,V3 a,V3 b,float width,float height,Mat mat,float bevel=-1,
          Tint color=WHITE,V3 up={0,1,0});
void post(Mesh& m,V3 a,V3 b,float r0,float r1,Mat mat,int sides=12,
          float bevel=-1,Tint color=WHITE);

// Convex planar quadrilateral in boundary order, front face at a,b,c,d.
// Thickness extends back along -normalize(cross(b-a,d-a)).
void slab(Mesh& m,V3 a,V3 b,V3 c,V3 d,float thickness,Mat mat,float bevel=-1,Tint color=WHITE);

// An open rectangular grid of vertices in row-major order [row*cols+col].
// Front faces along cross(increasing column,increasing row). The back is
// offset along negative smooth normals. Keep thickness below fold radii.
void sheet(Mesh& m,int cols,int rows,std::span<const V3> grid,float thickness,
           Mat mat,Tint color=WHITE);
inline void sheet(Mesh& m,int cols,int rows,std::initializer_list<V3> grid,float thickness,
                  Mat mat,Tint color=WHITE) {
    sheet(m,cols,rows,std::span<const V3>(grid),thickness,mat,color);
}

struct Ring { float height,radius; };
// Turn a section about +Y through base. Trace up the outside and, for a
// hollow mouth, return down the inside. Each end automatically caps to the
// axis unless both ends have the same height, in which case an annulus
// joins them. Repeat the first ring to specify a fully closed section.
// Smooth around the axis and across gentle changes in profile.
// lathe(m,{},{{0,.17f},{.4f,.22f},{.4f,.19f},{.03f,.145f}},CERAMIC);
void lathe(Mesh& m,V3 base,std::span<const Ring> profile,Mat mat,int sides=24,Tint color=WHITE);
inline void lathe(Mesh& m,V3 base,std::initializer_list<Ring> profile,Mat mat,
                  int sides=24,Tint color=WHITE) {
    lathe(m,base,std::span<const Ring>(profile),mat,sides,color);
}
void ellipsoid(Mesh& m,V3 centre,V3 radii,Mat mat,int sides=16,int stacks=8,Tint color=WHITE);

struct Knot { V3 p; float radius; };
// Rotation-minimizing frames. Path endpoints cap automatically, may taper
// to zero, or repeat the first knot to close a loop. Use enough knots to
// sample bends and keep the radius smaller than the local bend radius.
void tube(Mesh& m,std::span<const Knot> path,Mat mat,int sides=8,Tint color=WHITE);
inline void tube(Mesh& m,std::initializer_list<Knot> path,Mat mat,int sides=8,Tint color=WHITE) {
    tube(m,std::span<const Knot>(path),mat,sides,color);
}
// Sag measures the vertical drop below the chord at its horizontal midpoint.
void rope(Mesh& m,V3 a,V3 b,float radius,float sag,Mat mat=ROPE,int segments=12,
          int sides=6,Tint color=WHITE);

// Bake a static part into a larger mesh. Handles shear, reflection and
// nonuniform scale. Mat replaces the source material, color multiplies tint.
void append(Mesh& dst,const Mesh& src,const Affine& pose={},Mat mat=INHERIT,Tint color=WHITE);

// Batch small fixed repeats (e.g. a row of tiles) into one local mesh.
// Instance the resulting group many times with one shared BLAS. For motion
// or subsequent placements use Scene::place() on the returned MeshId.
struct Copy { Affine pose{}; Mat mat=INHERIT; Tint color=WHITE; };
void batch(Mesh& dst,const Mesh& part,std::span<const Copy> copies);
MeshId instances(Scene& scene,std::string_view label,Mesh group,std::span<const Copy> copies,
                 const Affine& parent={});
inline void batch(Mesh& dst,const Mesh& part,std::initializer_list<Copy> copies) {
    batch(dst,part,std::span<const Copy>(copies));
}
inline MeshId instances(Scene& scene,std::string_view label,Mesh group,
                        std::initializer_list<Copy> copies,const Affine& parent={}) {
    return instances(scene,label,std::move(group),std::span<const Copy>(copies),parent);
}

} // namespace polis::geo
