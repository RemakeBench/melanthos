#pragma once
#include "core.hpp"

namespace polis {

// South face of the recessed court, shared by the underlying spur,
// retaining masonry, paving and their clearances.
inline constexpr float summitRecess = -69.25f;

// Shared by the earthen cut, wheel grooves and the weathered verge.
HD float farmRoadZ(float x) {
    float s=-201.134f-x;
    float a=saturate((s-2)/58),b=saturate((s-227)/343);
    return 48+a*a*(3-2*a)*(11*sinf(s*.038f)+.056f*s-2.5f*sinf(s*.074f))
             -b*b*(3-2*b)*94;
}

// Height on the actual triangles of bare earth, in metres. Available even
// without --only terrain. Excludes loose rocks, terrace facing and gravel.
// Sample foundations at both ends. Use the receiver's finished surface for
// feet, thresholds, furniture, bollards and gangways.
//
// Central inhabited slope, nominal profile before site cuts. Open soil
// between these contours includes shallow gullies. Use ground() under
// each house pad, wall pier and roadside object. Fixed public supports
// keep the grades listed below.
//   z     -155   -90   -45    0    14     48     82   124   136   150
//   y       56    45    34   24    20   17.5     15     4   1.5   1.5
// Potters' stair X=100..104 Z=4..124 uses this section minus 0.12.
// Market rise X=-14.5..-5.5 Z=82..136 uses 14.88 - 0.25*(z-82).
// Agora 14.88, court 83.88, quay 1.38. The stair and apron profile is in
// refs/README.md. Pay particular attention to the deep transverse cuts.
// Theatre floor and stage bed 33.88. North seating core rises from radius
// 14 to 42 at y=47.4, tapering to floor level at the two lateral entrances.
// Six slip channels share one cut. Local (s,t) from (-130,150) in plan
// along (cos15,-sin15),(sin15,cos15) with s=0..37.2 and t=-42..15.
// Maximum bed elevation under ramps is -0.65 - 0.085*t (or lower where
// the sea floor drops away). Merchant berth at (120,176) is at least 2.8 m
// deep. Keep the bole of the west framing olive clear of (-264,123.3,-170).
float ground(float x,float z);

// When the terrain module is selected it appends the following paths.
// Each "olive-row" and "vine-row" runs east across a worked terrace with
// samples at most 1.2 m apart along X. Place olive centres ~6 m apart,
// canopy radius about 2.55 m. Low vines can be ~1.7 m apart, half-width
// .66 m. Requery ground() for roots. The ends already allow room to turn
// and a path passes between stone coping and the first row. Leave the
// "farm-road" clear for 1.6 m to each side of the sampled centre line.
// The separate framing olive at shot 7 has no row. Its bole goes west of
// the eye, with natural scrub and grass in the stony foreground.

} // namespace polis
