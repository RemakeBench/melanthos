#pragma once

#include "scene.hpp"

namespace polis::arch {

// Centre of the supporting rectangle, Y=0 on the two eave walls. Length
// runs along the ridge (+X), depth across it (+Z), outside face to face.
// Pitch = rise / horizontal run. A lean-to drains towards +Z and needs
// the back (-Z) support raised by depth*pitch. Plates bear on the first
// 0.20 m inside each face. Kits include timberwork above the supports.
struct Roof {
    float length=8, depth=5, pitch=.32f, overhang=.32f;
    bool lean=false;
    Mat gable=PLASTER;                // INHERIT leaves end framing open
    float verge=-1, back=-1;          // -1 uses overhang; back for lean-to
    uint32_t seed=1;
    Tint tile=WHITE, timber=WHITE, wall=WHITE;
};

// Cut the full width x height hole. Origin at its bottom centre on the
// exterior face. +Z faces outside, wall extends to -depth. Includes sill
// and lintel. Left/right from outside, 0 closed through PI/2 fully open.
// Doors open inward, shutters outward. For single leaves use left only.
struct Opening {
    float width=1.20f, height=2.30f, depth=.35f;
    float left=0, right=0;
    bool single=false;
    uint32_t seed=1;
    Tint timber=WHITE;
};

// Foot to the underside of a beam along X. Brace reach measured from
// post axis; zero suppresses the corresponding knee at an end post.
struct Post {
    float height=2.8f, width=.18f, left=.62f, right=.62f;
    uint32_t seed=1;
    Tint timber=WHITE;
};

// Make one Kit per module, outside any loops. All parts of an assembly
// use the exact inventory label supplied by its caller.
class Kit {
    Scene& s;
    std::unordered_map<uint64_t,MeshId> parts;
    template<class Build> MeshId mesh(uint64_t key,Build build);
    void beam(const Affine&,std::string_view,V3 a,V3 b,float width,float height,Tint);
    void fit(const Affine&,std::string_view,const Opening&,bool shutter);
public:
    explicit Kit(Scene& scene) : s(scene) {}
    void roof(const Affine&,std::string_view,const Roof& = {});
    void door(const Affine&,std::string_view,const Opening& = {});
    void window(const Affine&,std::string_view,const Opening& = {.width=.78f,.height=1.05f});
    void post(const Affine&,std::string_view,const Post& = {});
};

} // namespace polis::arch
