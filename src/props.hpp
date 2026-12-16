#pragma once

#include "scene.hpp"

namespace polis::props {

// Set the origin at the support surface. +Y up, +Z front. Approximate
// dimensions in metres before applying the pose, including handles.
enum class Item : uint8_t {
    Freight,      // .424 diameter x .751 high. Packed and sealed in a reed stand.
    Amphora,      // .39 diameter x .73 high. Plugged, pointed toe. Needs support.
    OpenAmphora,  // .39 diameter x .71 high. Open, pointed toe. Needs support.
    Hydria,       // .508 wide x .486 high x .378 deep. Water jar with lifting grips.
    Jug, DryJug,  // .22 wide x .322 high x .224 deep. Rear handle, pouring lip.
    Jar, DryJar,  // .36 wide x .49 high. Footed storage jar, paired grips.
    Bowl, DryBowl,// .28 diameter x .115 high. Dry variants are unfired.
    Basket,       // .50 diameter x .23 rim height, .58 across grips.
    Figs, Onions, Pomegranates, // Loaded baskets. Allow .36 m height.
    Crate,        // .741 wide x .46 high x .508 deep, open with side ropes.
    Sack,         // .432 wide x .62 high x .355 deep, tied at neck.
    Bale,         // .585 wide x .325 high x .42 deep, tied across both axes.
    SlungCrate    // Same case, seed orientation and load space. Grips hang 34 mm lower.
};

// Grip centrelines. Mirror X for the second grip. Side handles on the
// basket and hydria run along Z. The amphora handle runs vertically.
inline constexpr V3 hydriaGrip{.241f,.272f,0};
inline constexpr V3 amphoraGrip{.140f,.610f,0}; // add .020 to Y for Freight
inline constexpr V3 basketGrip{.276f,.268f,0};
inline constexpr V3 jugGrip{0,.248f,-.106f};

// Keep one Kit per module so repeated placements share BLAS. The caller
// supplies the inventory label for the entire assembly. For example,
// props::Kit kit(w.s);
// kit.place(props::Item::Freight,translate(p)*rotY(angle),"harbour.freight",seed);
class Kit {
    Scene& s;
    std::unordered_map<uint32_t,MeshId> parts;
public:
    explicit Kit(Scene& scene) : s(scene) {}
    void place(Item item,const Affine& pose,std::string_view label,
               uint32_t seed=0,const Motion& motion={});
};

} // namespace polis::props
