#pragma once
#include "core.hpp"

namespace polis::temple {
// Each gable frame starts at the centre of the flat sill. Local X is
// viewer-right, +Y up, +Z outward. The blue ground is at -depth/2,
// the start of the sill's front bevel at +depth/2. Both clear triangles
// have a straight soffit and no projecting ornament inside this volume.
inline constexpr V3 centre{73,84,-91};
inline constexpr float halfSpan=10.16f, rise=3.048f, depth=1.24f;
inline constexpr float sill=13.10f, recess=23.42f;
inline constexpr float soffit(float x) { return rise-.30f*(x<0?-x:x); }
inline Affine pediment(bool east) {
    float d=east?1.f:-1.f;
    return {{0,0,-d},{0,1,0},{d,0,0},centre+V3{d*(recess+depth/2),sill,0}};
}
} // namespace polis::temple
