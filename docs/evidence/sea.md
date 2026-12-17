# Sea shading · development and inspection

## Round 1

[The 4K comparison](../../out/scratch/sea-r1/compare.png) pairs the references on the left with the terrain-only frames on the right. Rows run 1, 6, 7 and 8. The [four-frame sheet](../../out/scratch/sea-r1/4k.png) uses the same order, two per row. Inspect the open sea, the sea floor at the berth, the island horizon and the dusk reflections. No ships, harbour structures, buildings, planting or lamps appear in these frames.

The [water shader](../../src/gpu/sea.cuh) works on the terrain builder's closed sea volume. A 64-component spectrum combines waves entering the mouth with crossed trains and shorter wind ripples. Wavelength controls phase speed. The long swell weakens inside the arms. Wave slopes affect reflection and refraction, and the unresolved part of their variance broadens the solar highlight and reflected ray. A downward ray samples the actual submerged rock or sand within 1.45 m. Return ripples and broken foam follow this depth and the slope of the bed. Steep exposed crests can also break away from shore. The surface is optically perturbed, with a fixed geometric waterline. The foam does not physically run up the rocks.

Direct light bends at the surface on the way to the floor. Both segments are tested for occlusion. A thin-lens estimate of where the transmitted bundle converges adds a moving network of caustics. Spectral attenuation acts over both underwater legs, leaving blue-green scattering as depth increases. The caustics are an approximation using a shorter wave spectrum. The separate `WATER` material for small basins has a much gentler surface, with sea foam and wakes disabled.

### Changes visible in the tests

- [Earlier native crop](../../out/scratch/coord-sea-r0/native.png) and [current native crop](../../out/scratch/sea-r1/native.png). The previous shader redirected downward reflections along one grazing angle. The current shader compresses those directions into the visible hemisphere and attenuates masked facets. The [integrator](../../src/render.cu) accounts for air on the return path and filters the incoming reflected radiance with the water normal and Fresnel weight as guides. Refraction, foam, solar glints and explicit lamp highlights remain in direct light. Warm reflections of the opposite slope remain visible.
- The [first spectrum test](../../out/scratch/sea-r1/spectrum.png) left bright horizontal bands in shot 8. [Disabling the filter](../../out/scratch/sea-r1/filter8.png) on the top panel showed the bands before filtering. Both panels use 1152 × 648 at 8 spp. Accounting for wave tilt in the projected footprint kept more short ripples at grazing angles. Bounding the depth guide gradient let the filter include adjacent image rows. Check the [revised dusk crop](../../out/scratch/sea-r1/native8.png).
- The [first wake](../../out/scratch/sea-r1/wake-a.png) had wide, unbroken white arms. The [revision](../../out/scratch/sea-r1/wake-b.png) includes narrower diverging wave crests, transverse waves behind the stern, uneven foam and a fading middle trail. These are two diagnostic crops from the isolated probe described below.

### Scene and panel map

The renderer adds no placement labels. The [inventory](../../out/scratch/terrain-r2/labels.tsv) and [cameras](../../out/scratch/terrain-r2/views.tsv) belong to `--only terrain`, geometry seed `0x48c2cb56`. The shared cache on the development pod is `build/terrain-r2/final.bin`. All views use seed 42, two indirect bounces, a centred 1/60 s shutter and time zero unless marked. The terrain round 2 clay sheets use 1280 × 720, 8 spp and −0.85 EV. The refreshed colour sheets use 12 spp and 0 EV. The dry section uses the original 8 spp pair and `build/terrain-r2/dry.bin`. It omits the sea volume to expose the [bed geometry](../../out/scratch/terrain-r2/dry.tsv). In ordinary clay the surface is opaque.

| Inventory label | What to look for | Cameras from left to right | Separate passes | Context |
| --- | --- | --- | --- | --- |
| `terrain.sea` | Swell, lee, ramps and foaming rock contact | terrain-sea-face, terrain-sea-oblique, terrain-sea-join, terrain-sea-detail | [Clay](../../out/scratch/terrain-r2/clay/sea.png) · [Colour](../../out/review/terrain-r2/colour/sea.png) | 1, 6, 7, 8 |
| `terrain.seabed` | Sand and depth through refraction | terrain-seabed-face, terrain-seabed-oblique, terrain-seabed-join, terrain-seabed-detail | [Clay](../../out/scratch/terrain-r2/clay/seabed.png) · [Colour](../../out/review/terrain-r2/colour/seabed.png) | 1, 6 |
| `terrain.seabed.rubble` | Stones against the apron and submerged under the berth | Same seabed cameras, especially panels 3 and 4 | [Dry clay](../../out/scratch/terrain-r2/clay/dry.png) · [Dry colour](../../out/review/terrain-r2/colour/dry.png) | 6 |
| `terrain.headlands` | Coastal shelf and shoaling | terrain-headlands-face, terrain-headlands-oblique, terrain-headlands-join, terrain-headlands-detail | [Clay](../../out/scratch/terrain-r2/clay/headlands.png) · [Colour](../../out/review/terrain-r2/colour/headlands.png) | 6, 7 |
| `terrain.headlands.beds` | Small return waves against broken ledges | Same headlands cameras, especially panels 3 and 4 | [Clay](../../out/scratch/terrain-r2/clay/headlands.png) · [Colour](../../out/review/terrain-r2/colour/headlands.png) | 6, 7 |

The [numbered clay](../../out/scratch/terrain-r2/clay/context.png) and [colour](../../out/review/terrain-r2/colour/context.png) sheets place shots 1, 3 and 5 above 6, 7 and 8. Use the second row for the berth and both evening views.

### Native inspection and time

On the development pod, use `./build/render --load build/terrain-r2/final.bin --shot 1,6,7,8 --quality final --out build/sea-r1/final` in a slotted `ops/remote` call. All four frames use 3840 × 2160, 16 spp and 0 EV. The [timing log](../../out/scratch/sea-r1/4k.log) records an RTX A4500, scene load 0.367 s, batch 10.863 s. The numbers below cover terrain alone.

| Native 1536 × 640 crop | Upper-left X, Y | Trace s | With post and download s | Including PNG s |
| --- | --- | --- | --- | --- |
| [1](../../out/scratch/sea-r1/native.png) | 1152, 1520 | 3.404 | 3.428 | 3.727 |
| [6](../../out/scratch/sea-r1/native6.png) | 0, 1520 | 1.020 | 1.039 | 1.337 |
| [7](../../out/scratch/sea-r1/native7.png) | 1000, 200 | 2.327 | 2.349 | 2.596 |
| [8](../../out/scratch/sea-r1/native8.png) | 540, 1300 | 2.258 | 2.269 | 2.509 |

The [whole-frame statistics](../../out/scratch/sea-r1/4k-stats.txt) include bare land. For [water patches](../../out/scratch/sea-r1/patch-stats.txt), `build/analyze crop` used X, Y, width and height in pixels. In shot 1 the reference patch (932, 710, 350, 220) measures RGB 35/70/106 against 65/95/138 in the render (2140, 1630, 804, 505). The morning sea is brighter and has less contrast. Display luma is 91.6 ± 13.1 against 65.3 ± 19.7 in the reference. Glints are sparse with the sun behind the camera. The shot 8 patch (515, 713, 530, 211) measures 46/58/83 against 50/64/98 in the render (1183, 1637, 1217, 484). Repeat after sky and grade changes, with real architecture and moving vessels in the reflections.

## Isolated wake and light probe

The terrain cache has no ships, lamps or wakes. For an isolated shader test only, build this C++20 probe with the shared build lock on the pod and run it there. It adds one moving stern wake and three area lights to a **separate** cache without changing any mesh or placement. No probe enters the city, judged scenes or stills. The test has no hull, lamp fixtures, flame meshes or occluders above the bare quay. Recheck contact and shadowing with the actual ship and lighting modules.

```cpp
#include "scene.hpp"
using namespace polis;
int main() {
    Scene s=Scene::load("build/terrain-r2/final.bin");
    s.wakes.push_back({{-34.7f,0,358.586f},5.7f,{.45f,0,-1.43f},49});
    for(float x : {-24.f,0.f,32.f})
        s.lamps.push_back({{x,3.05f,150.3f},.14f,{4.4f,1.54f,.24f}});
    s.save("build/sea-r1/probe.bin");
}
```

The pod compiler command is `flock build/build.lock g++ -std=c++20 -O2 -Isrc -x c++ - -x none build/libscene.a -o build/sea-r1/probe` with the block above on standard input. Run `build/sea-r1/probe` once, then use the ordinary slotted renderer with `--load build/sea-r1/probe.bin --w 1728 --spp 16`. Use the [probe overview](../../out/scratch/sea-r1/probe-b.png) only to check effects. The rows show 1 and 6, 7 and 8, then terrain-sea-detail and terrain-seabed-detail.

The two time sheets have four rows at 0, 1/30, 2/30 and 20/30 s. Each cell is an unscaled 816 × 292 crop from a 1728 × 972 still. A second render at zero produced byte-identical PNGs for all four cameras using `cmp`. The adjacent stills show the separate highlights moving on the same paths and the shore foam changing in place. This samples short intervals only.

| Effects without placement labels | Left camera and crop origin | Right camera and crop origin |
| --- | --- | --- |
| [Wake and reflected lamps](../../out/scratch/sea-r1/time-probe.png) | 1 at (0, 680) | 8 at (365, 520) |
| [Rock wash and bottom caustics](../../out/scratch/sea-r1/time-contact.png) | terrain-sea-detail at (540, 544) | terrain-seabed-detail at (230, 181) |

### Integration notes

- For the inbound merchant, publish one `Wake` at the actual time-zero stern waterline. The probe uses a 9 m aft offset from (−32, 0, 350), a 5.7 m full beam, a 49 m fading trail and the prescribed velocity (0.45, 0, −1.43) m/s. Use the built hull's dimensions. The shader advances the stern at absolute shutter time, so adding the vessel displacement to the scene record each frame would double its motion. Check the outer arms against the quarters of the hull. Moored boats need no translating stern wake.
- For the dusk quay, a practical starting point per bright source is radius 0.14 m and RGB intensity (4.4, 1.54, 0.24) in the renderer's units. Match each to physical flame geometry and lift the centre clear of its support. The probe uses three separated lights at Y 3.05 near the quay edge. Keep dark intervals, and test visibility from water level with the real quay, vessels and holders. The shared lamp sampler considers points within 64 m of a source.

## Round 2 · assembled harbour and freshwater

The [inventory](../../out/scratch/coord-city-a/labels.tsv) and [camera list](../../out/scratch/coord-city-a/views.tsv) are from the thirteen-module city on the development pod, `build/coord-city-a/city.bin`. It has 23,608 meshes, 23,872,119 unique triangles and 1,044,225 placements. It precedes the trees and quay lamps. These studies use the frozen renderer `build/sea-r2/render` and the default morning, golden hour and dusk skies at the time of the test. All examples use render seed 42 and the same geometry as that cache. There are no additional water assets or placement labels. The [shader](../../src/gpu/sea.cuh) uses fixed integer hashes of frequency index and spatial cell. Time drives the phase, the ship displacement and the prescribed oar motion. All examples use time zero, full shutter 1/60 s, two indirect bounces, clay −0.76 EV and colour 0 EV except where specified. Sheet order runs along each row before moving down.

### What changed

- The [path tracer](../../src/render.cu) now uses the same `waves()` slope for primary clay hits and for colour. Clay is still opaque and achromatic, so look for wave relief and occlusion there. Refraction, caustics, white bubbles and mirror paths appear in colour. Displacement of the sea and its waterline remains optical. The fountain has actual curved jets, drops, dimpled pool and double-sided spill geometry.
- Groups of long waves drift out of phase. Local changes in packet strength, wind chop and the fetch inside the moles break up regular crossings. A minority of facets at the lip of a steepening crest catch sunlight on a second, narrower lobe. Direct glints depend on the eye, light, slope and a shadow ray. For the bed, a deformed field of moving lenslets supplies continuous fold lines. Local lens curvature varies their intensity. The finite sun and projected pixel broaden them. This is an approximation of refracted irradiance. The camera ray and both portions of the shadow ray under each vessel still intersect the scene.
- Four merchants and a galley publish a stern, full beam, velocity and trail length. The moving origin is the published stern plus velocity times absolute shutter time. There is no wake from the tied ships. Merchant shoulder pressure follows the moulded forebody in [Lines::at](../../src/world/ships.cpp), scaled by beam. The diverging and transverse waves begin at the aftermost keel intersection. These contours follow the mean waterline and do not resolve every small heave or plank. The slow stair boat has only 2.54 m of stern trail.
- The sole 3.016 m beam, 27.2 m trail record identifies the moving galley. A change to that record or to the [oar rig](galleys.md#blade-contact-lower-to-upper) needs a matching shader update. Each bank has 27, 27 and 31 pins. Within the two blade lanes the shader solves only the nearby rows. It uses the 0.858 m spacing, tier offsets, heights, outboard lengths, individual phase offsets and 2.4 s cycle from [the rig](../../src/world/galleys.cpp). Positive plunge presses a lip against the still-water intersection and over the buried toe. Catch and release also deposit travelling rings. These stay behind in world space as the ship advances. During recovery the old disturbances subside and the raised blades create no fresh foam. The shader evaluates continuous angles while mesh animation interpolates keys. Blade splash has no detached sea spray geometry.
- Freshwater is a separate dielectric. Rays follow capped streams, droplets, the pool boundary, the falling sheet and the linings. The first glossy image uses a deterministic branch with a hemispherical closure at the reflected surface. Later boundaries use sampled Fresnel and allow total internal reflection. Overlapping water surfaces count as a single medium. Sixteen crossings bound paths trapped in very small drops. Attenuation and single scattering use the distance travelled under water, a short visibility test, and more entrained air in the falling columns and at impact. The solar path to submerged stone bends through the surface and tests the surrounding masonry. Travelling ripple normals follow the free jet and overflow impacts on top of the fixed pool geometry.

### Iteration and colour checks

- A used 960 × 540. [Clay](../../out/scratch/sea-r2/a/clay/oars.png) and [colour](../../out/scratch/sea-r2/a/colour/oars.png) show blades, bank oblique, stern wake and inbound face at 6/10 spp. The strip of fresh foam was too broad between blades. In the [clay](../../out/scratch/sea-r2/a/clay/fresh.png) and [colour](../../out/scratch/sea-r2/a/colour/fresh.png) freshwater panels the first transmission pass removed the solid blue from [the earlier jet](../../out/scratch/agora-r1/colour/14.png). The lining was very dark. These rows show flow join and face, drain oblique and basin detail, house cistern detail and potters well oblique. Three bounces, 9/24 spp, +2.04 EV both passes.
- B added suspended scattering and shortened the wake footprint around the submerged blade. [Clay](../../out/scratch/sea-r2/b/clay/fresh.png) and [colour](../../out/scratch/sea-r2/b/colour/fresh.png) use the same six freshwater cameras at 944 × 531, three bounces, 12/24 spp and +3.41/+2.31 EV. The water looked cloudy around the jet. The first lenslet [clay](../../out/scratch/sea-r2/b/clay/berth.png) and [colour](../../out/scratch/sea-r2/b/colour/berth.png) crops show torn lines on the bed, from 1280 × 720 at 6/14 spp.
- C split the glossy path and reduced the entrained air. Compare the four fountain views in [clay](../../out/scratch/sea-r2/c/clay/fresh.png) and [colour](../../out/scratch/sea-r2/c/colour/fresh.png) at 944 × 531, three bounces, 24/40 spp and +3.04/+2.61 EV. In the [clay](../../out/scratch/sea-r2/c/clay/crops.png) and [colour](../../out/scratch/sea-r2/c/colour/crops.png) bay crops the caustics connected, but the short waves were too subdued towards the middle of the harbour. The final pass varies shelter by distance from the quay, keeps more short waves and narrows the caustics. The C and final crops use the same settings.
- Final [reference comparison](../../out/scratch/sea-r2/reference.png) has the reference on the left in order 1, 5, 6, 7, 8. Foreground and land cover differ between views. Check the contrast across the bay, the light on the sea beyond the theatre, the sea bed beside the rudder, the warmest part of the horizon and the colour of the unlit harbour at dusk.

[Patch statistics](../../out/scratch/sea-r2/colour/stats.txt) use the 1440 × 810 registered views. The first four crops follow the [sky tests](sky.md#matched-areas). Dusk follows the round 1 patch. Values are display RGB, rounded. The same pixel bounds can include different boats, stones and shadow.

| Water area | X, Y, W, H | Reference | Earlier sky tests | This pass |
| --- | --- | --- | --- | --- |
| 1 offshore | 803, 611, 300, 188 | 35/70/106 | 37/69/105 | 40/70/104 |
| 5 beyond theatre | 840, 167, 106, 43 | 104/137/185 | 91/132/182 | 109/147/196 |
| 6 port side | 15, 540, 104, 174 | 82/130/172 | 58/123/153 | 85/130/167 |
| 6 under rudder | 373, 698, 314, 87 | 39/86/84 | 25/80/83 | 44/76/82 |
| 8 between boats | 444, 614, 455, 182 | 46/58/83 | — | 38/59/85 |

The offshore patch has luma 65.82 ± 11.64 against reference 65.3 ± 19.7. The sun flashes reach across a larger area with less concentration at the right. The shallow patch in 6 still has darker green and a more regular caustic cell size. Some long, near-horizontal ripples remain at low camera height. The golden track in 7 falls outside the picture with this sky. The oblique sun test below shows how the waves respond in the direction of the sun.

### Sea and contact panel map

Use the named cameras in the inventory unless an override follows. For four views of the same name the order is face, oblique, join, detail. The two sample counts always give clay before colour.

| Placement or effect | Clay | Colour | Panel order and settings |
| --- | --- | --- | --- |
| `terrain.sea`, glints, waves and shadows | [Bay](../../out/scratch/sea-r2/clay/bay.png) | [Bay](../../out/scratch/sea-r2/colour/bay.png) | 1, 5, 6, 7, 8, galleys-oars-blades. 1440 × 810, 8/16 spp. |
| `terrain.sea`, `terrain.seabed`, `terrain.seabed.rubble`, reflections | [Crops](../../out/scratch/sea-r2/clay/crops.png) | [Crops](../../out/scratch/sea-r2/colour/crops.png) | 768 × 288 from the bay frames. 1 at (672,522), 6 at (0,512) and 8 at (380,522). |
| `terrain.sea`, `terrain.headlands`, `terrain.headlands.beds`, return swash | [Coast](../../out/scratch/sea-r2/clay/shore.png) | [Coast](../../out/scratch/sea-r2/colour/shore.png) | terrain-sea quartet, terrain-headlands join and detail. 1088 × 612, 12/16 spp. |
| `terrain.seabed`, `terrain.seabed.rubble`, contact and depth | [Bed](../../out/scratch/sea-r2/clay/bed.png) | [Bed](../../out/scratch/sea-r2/colour/bed.png) | terrain-seabed quartet in the occupied harbour, 1088 × 612, 12/16 spp. The berthed ship covers the original fourth camera. Move that eye to (108,2.15,185) aiming at (110,−3.5,184), with the same 45° field of view. Use the round 1 dry inspection for exposed substrate. |
| Morning and sunset directions | [Solar](../../out/scratch/sea-r2/clay/sun.png) | [Solar](../../out/scratch/sea-r2/colour/sun.png) | Preferred 1, 6, 7 and an offshore solar alignment check. 1152 × 648, 8/16 spp. |
| **Isolated lamp probe**, no city | [Probe](../../out/scratch/sea-r2/clay/lamp-probe.png) | [Probe](../../out/scratch/sea-r2/colour/lamp-probe.png) | Only this pair uses `build/sea-r1/probe.bin` as documented above. Shot 8 at 0 and 0.20 s, 1280 × 720, 8/16 spp, crop (268,380,728,332). |
| Stern, shoulder and bow pressure at `ships.inbound`, `ships.stair`, `ships.roads`, `ships.offing` | [Four ships](../../out/scratch/sea-r2/clay/ships.png) | [Four ships](../../out/scratch/sea-r2/colour/ships.png) | Same row order, stern left and bow right. 1152 × 648, 10/14 spp. |
| `ships.stair` slow approach | [Close](../../out/scratch/sea-r2/clay/stair.png) | [Close](../../out/scratch/sea-r2/colour/stair.png) | Bow left, stern right at 0 and 4 s. 1088 × 612, 12/16 spp. |
| `galleys.hull` wake and `galleys.oars` both banks | [Galley](../../out/scratch/sea-r2/clay/gal.png) | [Galley](../../out/scratch/sea-r2/colour/gal.png) | galleys-oars-oblique, galleys-hull-wake, stern and opposite bank overrides, galleys-oars-cycle and galleys-oars-blades. 1152 × 648, 8/14 spp. |
| Galley movement at distance | [Wide](../../out/scratch/sea-r2/clay/film.png) | [Wide](../../out/scratch/sea-r2/colour/film.png) | galleys-film-288, 306, 324, 342 at 9.6, 10.2, 10.8, 11.4 s. Drive, release, feather, catch. 1152 × 648, 8/14 spp. |
| Blade contact at the same four times | [Contact](../../out/scratch/sea-r2/clay/cycle.png) | [Contact](../../out/scratch/sea-r2/colour/cycle.png) | galleys-oars-cycle left and galleys-oars-blades right, one row per time. 1152 × 648, 8/14 spp. |
| Blade contact just after release and catch | [Stopped](../../out/scratch/sea-r2/clay/oar-stop.png) | [Stopped](../../out/scratch/sea-r2/colour/oar-stop.png) | Same two cameras at 10.32 and 11.52 s, zero shutter, 1088 × 612, 12/16 spp. |

### Camera overrides

The sea overrides use zero aperture. The first four views use lights 1, 6, 7 and 7. All remaining overrides use lighting 1. The alternate solar check is out at sea, looking in the direction of the sun with a moving merchant at lower left. The standard view 7 and the preferred hillside angle remain separate from this diagnostic.

| Panel | Eye in metres | Target in metres | Vertical FOV |
| --- | --- | --- | ---: |
| Solar 1 | (12,46,466) | (−42,−29,0) | 32.7° |
| Solar 2 | (137.7,3.17,168.8) | (113,1.84,174.32) | 39.9° |
| Solar 3 | (−262,126.5,−166) | (−139,25,68) | 52° |
| Solar 4 | (0,47,512) | (−128,0,579.54) | 29° |
| Inbound stern | (−31,9.4,373.5) | (−35.2,0,360) | 36° |
| Inbound bow | (−21.4,6.5,336.9) | (−28.3,0.15,342.9) | 36° |
| Stair stern | (110.2,4.8,231.4) | (103.5,0,227.2) | 29° |
| Stair bow | (105.4,5.5,202.6) | (101.4,0,211.1) | 29° |
| Roads stern | (−78.7,8.9,635.3) | (−83.6,0,623.8) | 36° |
| Roads bow | (−74.8,5.9,600.2) | (−79.4,0,607.6) | 36° |
| Offing stern | (133.6,9.6,596.6) | (124,0,586.5) | 36° |
| Offing bow | (122.4,5.8,559.7) | (118,0,568) | 36° |
| Stair closer bow | (105.6,1.9,211.2) | (101.7,0,211.3) | 31° |
| Stair closer stern | (108.4,2.4,228.9) | (103.9,0.15,226.8) | 28° |
| Galley stern | (−108.4,3.6,214.23) | (−102.8,0.04,210) | 35° |
| Galley port bank | (−83.25,1.6,202.593) | (−84.959,0,205.295) | 30° |
| House draw-ring | (−70.148,19.04,43.07) | (−70.0602,18.356,43) | 34° |
| Potter draw-ring | (93.32,18.72,57.71) | (93.23,17.75,57.68) | 38° |
| Potter outlet | (93.39,18.58,58.10) | (93.23,17.75,58) | 39° |

### Freshwater panel map

These panels use three indirect bounces. Face, oblique, join and detail apply within each quartet. There are separate surfaces inside the house and potter cisterns. The nearby hydria labelled `houses.water` is ceramic. See the [house evidence](houses.md) for its lifting handles.

| Placement and effect | Clay | Colour | Cameras and settings |
| --- | --- | --- | --- |
| `agora.water`, pool over `agora.basin`, feed to hydria, reflection at the jar plinth | [Basin](../../out/scratch/sea-r2/clay/basin.png) | [Basin](../../out/scratch/sea-r2/colour/basin.png) | agora-basin quartet, agora-jars-face and detail, agora-spout-face and join. 1056 × 594, 18/32 spp, +3.05/+2.61 EV. |
| `agora.water`, active feed, droplets and overflow down `agora.drain` | [Flow](../../out/scratch/sea-r2/clay/flow.png) | [Flow](../../out/scratch/sea-r2/colour/flow.png) | agora-flow quartet followed by agora-drain quartet. 1056 × 594, 18/32 spp, +3.05/+2.61 EV. |
| `agora.water` and stone below the pool | [Underwater](../../out/scratch/sea-r2/clay/lining.png) | [Underwater](../../out/scratch/sea-r2/colour/lining.png) | agora-lining quartet. 960 × 540, 18/32 spp, +4.44/+4.15 EV. |
| `houses.cistern` and `potters.cistern` in context | [Wells](../../out/scratch/sea-r2/clay/wells.png) | [Wells](../../out/scratch/sea-r2/colour/wells.png) | houses-cistern quartet followed by potters-well quartet. 1056 × 594, 18/32 spp, 0 EV in both passes. The rim conceals the surface from the lowest views. |
| Depth, sky reflection and small water movement in both cisterns | [Openings](../../out/scratch/sea-r2/clay/well-close.png) | [Openings](../../out/scratch/sea-r2/colour/well-close.png) | The final three overrides above in order. Left 0 s, right 0.24 s. 992 × 558, 14/28 spp, +1.36/+2.18 EV. |

### Repeatability and changes over time

Both sets use the same fixed camera and the same sample sequence at each absolute time, zero shutter and seed 42. The rows show 0, 0.0333333, 0.0666667 and 0.20 s. These are independent stills.

- [Sea clay](../../out/scratch/sea-r2/clay/time.png) and [sea colour](../../out/scratch/sea-r2/colour/time.png) at 960 × 540, 8/14 spp. Each crop is 360 × 165. Columns show 1 from (65,370), galleys-oars-blades from (308,210), terrain-sea-detail from (304,304) and 6 from (118,375).
- [Freshwater clay](../../out/scratch/sea-r2/clay/pulses.png) and [freshwater colour](../../out/scratch/sea-r2/colour/pulses.png) use agora-flow-oblique, agora-flow-detail and agora-drain-oblique, 864 × 486, 16/28 spp, three bounces and +3.05/+2.61 EV.
- A second independent render of the seven time-zero views gave byte-identical PNGs using `cmp` in [clay](../../out/scratch/sea-r2/clay/repeat.txt) and [colour](../../out/scratch/sea-r2/colour/repeat.txt). This tests deterministic sampling. It does not measure flicker over a full camera move.

### Native detail and cost

These are unscaled 1216 × 492 crops from 3840 × 2160 on the RTX A4500 with the thirteen-module cache. The [clay timing log](../../out/scratch/sea-r2/clay/native.log) uses 6 spp and the [colour timing log](../../out/scratch/sea-r2/colour/native.log) uses 16 spp, both with two indirect bounces. The fountain uses 8/20 spp, three bounces, +3.05/+2.61 EV. The times below include PNG encoding, excluding scene load and timber indexing. The shared device can be busy with other jobs.

| Water study | Clay | Colour | Crop origins and colour seconds per full frame |
| --- | --- | --- | --- |
| Inbound ship, open-sea sparkle and submerged rudder | [Native 1](../../out/scratch/sea-r2/clay/native1.png) | [Native 1](../../out/scratch/sea-r2/colour/native1.png) | 1 at (522,1470) and (2476,1570), 7.995 s. 6 at (418,1668), 5.888 s. |
| Sunset and blue hour | [Native 2](../../out/scratch/sea-r2/clay/native2.png) | [Native 2](../../out/scratch/sea-r2/colour/native2.png) | 7 at (2472,112), 4.572 s. 8 at (1160,1530), 5.138 s. |
| Drive and splash | [Native 3](../../out/scratch/sea-r2/clay/native3.png) | [Native 3](../../out/scratch/sea-r2/colour/native3.png) | galleys-oars-blades at (1330,835), 7.925 s. agora-flow-join at (1190,653), 19.785 s. |

The [stopped fountain in clay](../../out/scratch/sea-r2/clay/stop.png) and [colour](../../out/scratch/sea-r2/colour/stop.png) compares a lower 1216 × 550 crop at (1340,980) of the same 4K splash with a zero-shutter inspection at 10/32 spp underneath. [Clay](../../out/scratch/sea-r2/clay/stop.log) and [colour](../../out/scratch/sea-r2/colour/stop.log) timing includes 30.330 s for the stopped colour frame. The fast droplets show sampling grain during the exposure. The static inspection resolves their reflected edges. The junction of the stream with the pool still shows a small angular seam at this magnification. The pool ripple normals travel across a fixed depression and the cistern openings show a subtle wobble in skylight.

### Reproduction and assembly notes

The late correction to the pressure ridge below 0.65 m/s affects only the stair boat. The focused stair bow panels in both sheets, the second potter close view, the shifted bed detail and the stopped droplet inspection use the updated `build/sea-r2/landing` executable. The other studies and native timing use `build/sea-r2/render`, saved just before that local change. Rebuild the current renderer with `flock build/build.lock cmake --build build -j10` on the development pod. For example, run these camera batches inside a slotted `ops/remote` call with the existing cache.

```sh
b=build/sea-r2
city=build/coord-city-a/city.bin
$b/landing --load "$city" --shot 1,5,6,7,8,galleys-oars-blades --seed 42 \
    --w 1440 --bounces 2 --spp 8 --clay --exposure -.76 --out "$b/recheck/clay"
$b/landing --load "$city" --shot 1,5,6,7,8,galleys-oars-blades --seed 42 \
    --w 1440 --bounces 2 --spp 16 --out "$b/recheck/colour"
```

For the working quay, keep the R1 lamp radius and powers as a starting point and check the reservoir against the number of visible flames. The three probe lights leave dark intervals and produce short moving strokes. The actual lamp count, height, support and location will affect their reach. Recheck the occupied water at dusk and the right edge of view 7 when those light sources and the new solar direction are available.

## Round 3 · Moving sea surface and shore contact

Start with the [cape in clay](../../out/scratch/sea-r3/clay/swash-face.png), then [the same four moments in colour](../../out/scratch/sea-r3/colour/swash-face.png). Follow the small overhanging slab at lower left. A trough uncovers the cavity in panels 2 and 3. The next crest covers the lip in panel 4. The camera, tide datum, substrate and lighting stay fixed. The waves advance in absolute time from 0 to 0.9, 1.8 and 2.7 seconds. Each exposure lasts 1/60 s.

### What the tracer intersects

- The twelve triangles of `terrain.sea` remain in the [terrain inventory](../../out/scratch/terrain-r4/labels.tsv). Their bounds identify the footprint of the ocean. The [renderer](../../src/render.cu) retains the placement ID across animation updates and checks for changes to instance order. Two indices in the GPU world identify the proxy. This adds eight bytes of fields and no new mesh, per-frame elevation map or cache format.
- [Ray traversal](../../src/gpu/trace.cuh) skips the proxy faces. It clips the ray to the ocean footprint, the closest solid and a vertical excursion of ±0.57 m. The [surface solver](../../src/gpu/swell.cuh) steps along the ray using the height residual, local tilt and an estimate of curvature. Once it brackets a crossing it refines the hit using Newton steps and bisection. The hit carries two slope components and the original placement and material identities. These change the depth, silhouette, occlusion and geometric normal of the water in both passes.
- Ten crossing gravity waves have wavelengths of about 1.05 to 18 m. The nonlinear term sharpens crests. The two arms shelter the harbour, where the long swell falls to about one quarter of its open-water amplitude. A vessel adds pressure ridges tied to its moving waterline, including a diverging pair and shorter transverse train at the stern. The galley adds the two quarter rudders and local rises at immersed blades. A segment test excludes distant wakes before the height search.
- [Short waves and light](../../src/gpu/sea.cuh) retain the higher 52 components of the earlier spectrum. Reflections and refraction ride on the displaced normals. A vertical probe tests the actual sea floor down to 1.45 m from each moving hit. Depth, backwash, slope, incident crest height and aeration control the foam. The glints come from short facets on the lip, sampled against the solar disc and tested for occlusion. The reflection filter now measures height vertically, so inclining the sea does not rotate the grazing-angle depth guide.
- In shallow water the two principal stretches of a refracted wave bundle control the caustic folds. A near-zero stretch concentrates light into arcs. The other stretch sets the intensity along them. Direct rays to the bed test the submerged and above-water paths separately. Submerged stone and sand retain fine relief at close range. Upward facets collect pale sediment under the splash zone. The freshwater shader and its separate `WATER` meshes are unchanged in this round.

### Terrain and moving contact

For these sheets use the [terrain-r4 views](../../out/scratch/terrain-r4/views.tsv) and `build/terrain-r4/final.bin` on the development pod. The two dry pairs alone use `build/terrain-r4/section.bin` and its [dry inventory](../../out/scratch/terrain-r4/dry.tsv). Both passes use 1280 × 720, 12 samples per pixel, two indirect bounces, seed 42 and a centred 1/60 s shutter. Clay uses −0.70 EV and opaque water. Colour uses 0 EV. Time is zero unless a row lists four moments. Each quartet reads from upper left to lower right. The unqualified camera order is face, oblique, join and detail with the stated prefix.

| Surface or contact | Cameras | Clay | Colour |
| --- | --- | --- | --- |
| `terrain.sea`, open water through the mouth to the cape | `terrain-sea` | [Sea](../../out/scratch/sea-r3/clay/sea.png) | [Sea](../../out/scratch/sea-r3/colour/sea.png) |
| Incoming swell, two island lips and sheltered sand | `terrain-shelf` | [Shelf](../../out/scratch/sea-r3/clay/shelf.png) | [Shelf](../../out/scratch/sea-r3/colour/shelf.png) |
| `terrain.headlands` and `terrain.headlands.beds` | `terrain-headlands` | [Cape](../../out/scratch/sea-r3/clay/headlands.png) | [Cape](../../out/scratch/sea-r3/colour/headlands.png) |
| Enlarged joint and waterline | `terrain-headlands-detail`, full preview | [Bluff](../../out/scratch/sea-r3/clay/bluff.png) | [Bluff](../../out/scratch/sea-r3/colour/bluff.png) |
| `terrain.west-island` and `terrain.west-island.beds` | `terrain-west` | [West](../../out/scratch/sea-r3/clay/west.png) | [West](../../out/scratch/sea-r3/colour/west.png) |
| `terrain.east-island` and `terrain.east-island.beds` | `terrain-east` | [East](../../out/scratch/sea-r3/clay/east.png) | [East](../../out/scratch/sea-r3/colour/east.png) |
| `terrain.seabed` and `terrain.seabed.rubble` below water | `terrain-seabed` | [Bed](../../out/scratch/sea-r3/clay/seabed.png) | [Bed](../../out/scratch/sea-r3/colour/seabed.png) |
| Same substrate exposed | `terrain-seabed`, dry | [Section](../../out/scratch/sea-r3/clay/dry.png) | [Section](../../out/scratch/sea-r3/colour/dry.png) |
| Eastern berth, local relief and focusing | `terrain-shoal` | [Shoal](../../out/scratch/sea-r3/clay/shoal.png) | [Shoal](../../out/scratch/sea-r3/colour/shoal.png) |
| Same berth exposed | `terrain-shoal`, dry | [Ballast](../../out/scratch/sea-r3/clay/dry-shoal.png) | [Ballast](../../out/scratch/sea-r3/colour/dry-shoal.png) |
| Cape, four moments as above | `terrain-shelf-face` | [Overhang](../../out/scratch/sea-r3/clay/swash-face.png) | [Overhang](../../out/scratch/sea-r3/colour/swash-face.png) |
| West island, four moments | `terrain-shelf-oblique` | [Wave front](../../out/scratch/sea-r3/clay/swash-oblique.png) | [Wave front](../../out/scratch/sea-r3/colour/swash-oblique.png) |
| East island, four moments | `terrain-shelf-join` | [Low ledge](../../out/scratch/sea-r3/clay/swash-join.png) | [Low ledge](../../out/scratch/sea-r3/colour/swash-join.png) |
| More sheltered slip entrance, four moments | `terrain-shelf-detail` | [Sand](../../out/scratch/sea-r3/clay/swash-detail.png) | [Sand](../../out/scratch/sea-r3/colour/swash-detail.png) |

### Occupied harbour and ships

Use `build/director-r2/registered.bin` with the [camera list](../../out/scratch/director-r2/registered-views.tsv) and [placement inventory](../../out/scratch/director-r2/registered-labels.tsv). It holds 19 modules, 84 lamps and five wake records. The fixed views use 1280 × 720, 9 samples per pixel in clay and 14 in colour. Keep the seed, shutter, exposures and two indirect bounces from the terrain run. Compare [1, 5, 6](../../out/scratch/sea-r3/compare-a.png) and [7, 8](../../out/scratch/sea-r3/compare-b.png) to the reference at left in each row.

| Contact | Panel order | Clay | Colour |
| --- | --- | --- | --- |
| `terrain.sea`, `harbour.moles`, berth, sunset and practical reflections between `ships.left` and `ships.right` | 1, 5, 6, 7, 8, harbour-moles-face | [Bay](../../out/scratch/sea-r3/clay/bay.png) | [Bay](../../out/scratch/sea-r3/colour/bay.png) |
| `harbour.armour` on both sides of the passage, `harbour.steps` | harbour-armour-face, harbour-armour-detail and harbour-steps-detail. Left 0 s, right 0.9 s | [Arms](../../out/scratch/sea-r3/clay/arms.png) | [Arms](../../out/scratch/sea-r3/colour/arms.png) |
| `harbour.slip` and `harbour.quay` | harbour-slip-detail, harbour-slip-sleeper, harbour-quay-detail. Same times | [Ramp](../../out/scratch/sea-r3/clay/ramp.png) | [Ramp](../../out/scratch/sea-r3/colour/ramp.png) |
| `galleys.hull`, `galleys.steering`, `galleys.oars` | galleys-oars-oblique, galleys-hull-wake, galleys-oars-cycle and galleys-oars-blades | [Galley](../../out/scratch/sea-r3/clay/galley.png) | [Galley](../../out/scratch/sea-r3/colour/galley.png) |
| Oar immersion and pressure lips | galleys-oars-cycle left and galleys-oars-blades right. Drive, release, feather and catch at 9.6, 10.2, 10.8 and 11.4 s | [Stroke](../../out/scratch/sea-r3/clay/stroke.png) | [Stroke](../../out/scratch/sea-r3/colour/stroke.png) |
| `ships.inbound`, `ships.stair`, `ships.roads`, `ships.offing` and `ships.rudders` | One vessel per row in that order. Stern left, bow right | [Four ships](../../out/scratch/sea-r3/clay/ships.png) | [Four ships](../../out/scratch/sea-r3/colour/ships.png) |
| Steering blade contacts and the slower stair boat | Galley stern and port bank, then stair stern and bow at 0 and 4 s | [Steering](../../out/scratch/sea-r3/clay/steering.png) | [Steering](../../out/scratch/sea-r3/colour/steering.png) |
| Low views beside the keel line of `ships.inbound` and `ships.berth` | Top row looks along the moving ship, bottom row along the berthed one. Left 0 s, right 0.9 s | [Hull](../../out/scratch/sea-r3/clay/keel.png) | [Hull](../../out/scratch/sea-r3/colour/keel.png) |

The last three pairs use 1088 × 612 at the same sample counts, light 1 and zero aperture. Use the [round 2 overrides](#camera-overrides) for all the merchant bows, sterns and galley views, choosing the **closer** stair cameras throughout. For the low moving hull use eye (−28.2,0.66,352), target (−29.7,0.16,347.6), 37°. For the berth use eye (136.4,0.62,172.18), target (128,0.14,173.9), 32°.

The blade solver follows the three fulcrum heights, the 0.858 m rowing pitch, the individual offsets and the 2.4 s stroke of [the galley](galleys.md). The pressure rise follows the local intersection of the immersed blade with the incident swell. The smaller turbulence, foam and returning rings use the same cycle. Rings released at the nominal catch and extraction stay in the water as the hull moves east. The water has a single height at each plan position. The foam and the narrow wash behind a released blade are optical, with no ballistic spray. The approximation omits overturning waves, a retained wet trail on the rocks and dynamical feedback into the scripted motion of the vessels.

### Cache and motion checks

The [synthetic calibration in clay](../../out/scratch/sea-r3/clay/fixture.png) and [colour](../../out/scratch/sea-r3/colour/fixture.png) use `--benchmark` with the fixed-view settings. This checks the small rectangular SEA fixture. The dry terrain sections above check a cache with no ocean.

The separate [clay log](../../out/scratch/sea-r3/clay/film.log) and [colour log](../../out/scratch/sea-r3/colour/film.log) show twelve independent sample frames per pass, using the original `build/effects-r1/city2.bin`, animated camera tracks and the same renderer through repeated refits and uploads. The frames use 1152 × 648, 7/12 spp, seed 42, two bounces, a 1/60 s shutter at 30 fps and the same exposure settings. The [clay sequence](../../out/scratch/sea-r3/clay/film.png) and [colour sequence](../../out/scratch/sea-r3/colour/film.png) show 0, 108, 215, 252, 1350, 1500, 1755 and 1799. The [wide stroke in clay](../../out/scratch/sea-r3/clay/drive.png) and [colour](../../out/scratch/sea-r3/colour/drive.png) shows 288, 306, 324 and 342. These are spot checks. They leave flicker between samples unmeasured.

### Native inspection

These are unscaled 1240 × 546 crops from 3840 × 2160, two indirect bounces, seed 42, time zero and 1/60 s shutter, using the registered city, including the cape camera. The [clay timing log](../../out/scratch/sea-r3/clay/native.log) uses 6 spp at −0.70 EV and the [colour timing log](../../out/scratch/sea-r3/colour/native.log) uses 16 spp at 0 EV. Other jobs can share the development GPU.

| Crops from top to bottom with upper-left pixel coordinates | Clay | Colour |
| --- | --- | --- |
| 1, stern and starboard glints at (280,1580) and (2560,1580) | [Approach](../../out/scratch/sea-r3/clay/native-entry.png) | [Approach](../../out/scratch/sea-r3/colour/native-entry.png) |
| 6 at (0,1614), terrain-shelf-face at (1080,1320) | [Bed and ledge](../../out/scratch/sea-r3/clay/native-bed.png) | [Bed and ledge](../../out/scratch/sea-r3/colour/native-bed.png) |
| 7 at (2520,590), 8 at (1110,1170) | [Evening](../../out/scratch/sea-r3/clay/native-dusk.png) | [Evening](../../out/scratch/sea-r3/colour/native-dusk.png) |
| galleys-oars-blades at (920,385) | [Drive](../../out/scratch/sea-r3/clay/native-blades.png) | [Drive](../../out/scratch/sea-r3/colour/native-blades.png) |

The [clay overview](../../out/scratch/sea-r3/clay/overview.png) and [colour overview](../../out/scratch/sea-r3/colour/overview.png) give the six native views in render order, 1, 6, 7, 8, galley blades and shelf. The colour renders took 46.466, 8.871, 32.809, 17.520, 11.903 and 10.040 seconds including PNG encoding on an RTX A4500, with overlapping work during the first view. The approach sparkles are smaller and more evenly distributed than those in reference 1. The pools of lamplight in 8 reflect the actual quay lamps. Detail behind the oars is limited by refraction, moving blades and the exposure duration.

### Throughput and earlier trials

The [preceding renderer](../../out/scratch/sea-r3/test-before.log) and [round 3 renderer](../../out/scratch/sea-r3/test-final.log) ran back to back on the same RTX A4500. The GPU process list was empty before, between and after the two jobs. Both used the registered city at 1280 × 720, 8 spp, two indirect bounces, centred 1/60 s shutter, default camera lighting, seed 42 and time 0. These are full renderer builds, including the lighting changes made during the round. The numbered views together took 4.781 and 4.942 seconds to trace, a 3.4% increase. Adding the two close views gave 5.945 and 6.315 seconds, a 6.2% increase.

| Registered camera | Earlier trace, s | Round 3 trace, s |
| --- | ---: | ---: |
| 1 | 1.189 | 1.211 |
| 6 | 0.539 | 0.563 |
| 7 | 2.049 | 2.089 |
| 8 | 1.004 | 1.079 |
| galleys-oars-blades | 0.579 | 0.733 |
| terrain-shelf-face | 0.585 | 0.640 |

The two retained executables are `build/sea-r3/before` and `build/sea-r3/final`. Use the following commands inside a slotted development-pod call to repeat the comparison.

```sh
for version in before final; do
  build/sea-r3/$version --load build/director-r2/registered.bin --seed 42 \
      --w 1280 --spp 8 --bounces 2 --shot 1,6,7,8,galleys-oars-blades,terrain-shelf-face \
      --out build/sea-r3/test-$version
done
```

The remaining images in the [inspection folder](../../out/scratch/sea-r3/) are development comparisons. The final pairs are the ones linked in the preceding tables. The earlier `first` pair shows the shelf quartet at 0 and 0.9 s before revising the caustics. The `caustic` pair shows 6, shoal detail, galley blades and cape. The `probe` pair shows 1, 6, 7, 8, both armour views, sleeper and stair after introducing the blade pressure. The `turn` pair shows 1, 6, 7, 8, blades, stern, shoal detail and join before the final glint adjustment. Three additional colour diagnostics show the first before/after comparison in `base`, earlier 1 and 7 crops in `glint` and 1, 6 and 7 in `turn-crops`. The separate `before.log` and `first.log` came from shared inspection runs on the older camera cache. Use the paired test logs above for cost.

## Round 4 · Water against moving hulls

The [galley floor comparison](../../out/scratch/sea-r4/colour/sole.png) isolates the problem from round 38 of the log. At 1.8 s the old wave surface crossed the floor to the right of the footrest and behind both sandals. The second panel shows the same floor, light, feet and camera with the water stopped inside the hull. Pegs and seams remain visible on both sides.

The [wave intersection](../../src/gpu/swell.cuh) now checks the point of convergence against the six plank edges, narrowing ends and keel rise of the [revised hull](galleys.md#round-2-inspection-map). For an eastbound galley the origin is 16.446 m ahead of the stern wake, positive X is forward and positive Z is starboard. Advance the origin by 1.2 m/s at the ray time. Inside the 54 mm planking, the cut ends 19 mm short of the outer face after the taper. It begins at Y .026 m and extends into the raised ends to 25 mm below the sloping sole. A rejected crossing preserves the original solid intersection. The exterior swell continues through the same interval. The five wake records, proxy volume and cache format stay unchanged.

The four travelling merchants use the published [velocity, beam and stern](ships.md#motion-and-timing). Forward follows velocity. The roll is ±.021 radians at .157 Hz with ±46 mm heave at unit scale. The waterline fits the narrowing section at the working draft and rounds the post. Each boat pushes up a low crest even at manoeuvring speed. Cross waves vary its height and position along the shoulder. The narrower galley has a separate entry based on the rising shoe. The trailing crests, transverse waves and pressure behind each quarter blade move the actual interface in both passes. The [colour pass](../../src/gpu/sea.cuh) stretches broken foam along the flow. Thin bubble edges lose contrast below one pixel. The brighter part dies away sooner at lower speeds while the reflecting slopes continue downstream.

Both galley steering blades follow the stock from (−14.12,3.211,±1.526) to (−16.19,−.772,±2.385). At mean water their centres lie .657 m forward of the wake origin at ±2.219 m. Each sheds a separate curling disturbance. The 170 moving oars use the three [blade paths](galleys.md#blade-contact-lower-to-upper) and the same time offset as the rowers, in radians. The period is 2.4 s, or 72 frames. With station index i, zero-based tier k and bank d = ±1, the angle is 2πt/2.4 + .0017i + .007d + .029 sin(3.1i + 5.2k + 1.33d). Pressure follows the submerged edge. Short wakes persist after the blade leaves the water. Three impulses per stroke at −1.27, .22 and 1.41 radians model entry, pull and lift. The last fades over 2.05 s. This is an analytic approximation with drifting rings, without a stored flow history. The actual oar keys interpolate between the 72 stored positions.

### Panel guide

All pairs below show `terrain.sea`. It is the only inventory label for this surface. Displacement, pressure, steering eddies and foam are evaluated at render time. The adjacent labels identify the moving contacts. Read left to right, then down. For the merchant sheets the order is `ships.inbound`, `ships.stair`, `ships.roads`, `ships.offing`. The first three also use `ships.rudders`.

| Subject | Order or camera | Matched passes |
| --- | --- | --- |
| Four speeds and trailing wake lengths | Four above-water views in merchant order, time zero | [Wide clay](../../out/scratch/sea-r4/clay/wide.png) · [colour](../../out/scratch/sea-r4/colour/wide.png) |
| Stern pressure and bow shoulders | One merchant per row, stern left and bow right at zero | [Ships clay](../../out/scratch/sea-r4/clay/ships.png) · [colour](../../out/scratch/sea-r4/colour/ships.png) |
| Steering oar joins and water rising against the stems | Same order at .9 s except stair at 4 s | [Details clay](../../out/scratch/sea-r4/clay/details.png) · [colour](../../out/scratch/sea-r4/colour/details.png) |
| Low views on the two shaded stems | Stair at 0 and 1.8 s, offing at 0 and 1.5 s | [Stems clay](../../out/scratch/sea-r4/clay/stems.png) · [colour](../../out/scratch/sea-r4/colour/stems.png) |
| `galleys.hull`, `galleys.steering`, `galleys.oars` | galleys-hull-wake and stern oblique, bow from both banks, galleys-oars-face and galleys-oars-oblique, port drive and starboard recovery | [Galley clay](../../out/scratch/sea-r4/clay/galley.png) · [colour](../../out/scratch/sea-r4/colour/galley.png) |
| `galleys.steering` downstream rolls | Both blades, starboard close, port close. Left 0 s, right .9 s with the eye following the ship | [Rudders clay](../../out/scratch/sea-r4/clay/rudders.png) · [colour](../../out/scratch/sea-r4/colour/rudders.png) |
| `galleys.hull`, `galleys.banks`, `galleys.rowers` at the footrest | galleys-feet-6 at 1.8 s, crop 1088 × 418 from (170,302). Before above, final below | [Sole clay](../../out/scratch/sea-r4/clay/sole.png) · [colour](../../out/scratch/sea-r4/colour/sole.png) |
| Lower floor and rowers over the entire cycle | galleys-feet-0 through 7 then galleys-bottom-0 through 7. Each group starts at 0 s and advances .3 s per panel | [Feet clay](../../out/scratch/sea-r4/clay/feet.png) · [colour](../../out/scratch/sea-r4/colour/feet.png) |
| `galleys.oars` close, then `galleys.rowers` at the same times | galleys-blades-0 through 7 and galleys-backs-0 through 7. Same .3 s intervals | [Blades clay](../../out/scratch/sea-r4/clay/blades.png) · [colour](../../out/scratch/sea-r4/colour/blades.png) and [backs clay](../../out/scratch/sea-r4/clay/backs.png) · [colour](../../out/scratch/sea-r4/colour/backs.png) |
| Blade wash through the film stroke, fixed eye | galleys-oars-cycle at 9.6, 10.2, 10.5, 10.8, 11.4 and 11.96666667 s. Follow the water left by the previous blade during recovery | [Close clay](../../out/scratch/sea-r4/clay/live.png) · [colour](../../out/scratch/sea-r4/colour/live.png) |
| Assembled city and merchant at approach | galleys-film-288, 306, 324, 342, 359 at frame/30 s, followed by numbered shot 1 at 0 s | [Context clay](../../out/scratch/sea-r4/clay/film.png) · [colour](../../out/scratch/sea-r4/colour/film.png) |
| Native stern and wake | Shot 1 at 0 s, 1216 × 610 from (344,1550) | [Native clay](../../out/scratch/sea-r4/clay/native.png) · [colour](../../out/scratch/sea-r4/colour/native.png) |
| Other visible soles and decks | ships-manifest-inbound, stair, roads and offing at zero. Then ships-left-detail, ships-right-detail, ships-fishing-detail, ships-work-detail, ships-seats-face, ships-seats-join, ships-tender-join and ships-hitch-face at 1.8 s | [Decks clay](../../out/scratch/sea-r4/clay/decks.png) · [colour](../../out/scratch/sea-r4/colour/decks.png) |

### Capture and reproduction

The [harbour inventory](../../out/scratch/galleys-r2/harbour.tsv) and [named views](../../out/scratch/galleys-r2/hviews.tsv) correspond to `build/galleys-r2/harbour.bin`, containing terrain, harbour, ships, galleys and life. For the context and native views use `build/galleys-r2/city.bin` with the [city inventory](../../out/scratch/galleys-r2/labels.tsv) and [cameras](../../out/scratch/galleys-r2/views.tsv). These are the same scene files as the original leak test. Both precede the small upper steering grip adjustment described in the galley evidence. The stock and blades are identical.

On the development pod, `build/sea-r4/fine` is the final renderer, SHA-256 `0bbf99ca1cb62e9db9a073579f7fe185572341474862be2673c270ba8435d417`. The earlier executables in that directory are `before` for the original sole, `cut` for the isolated floor correction and `render` for the eight stationary oar positions before refining the stern foam. Use `fine` for the final matched views, including the second sole panel, the live stroke and assembled shots. The floor series used `cut` and the stationary blades and backs used `render`. The final colour change affects the hull and rudder foam. The oar pressure and release calculations are identical to those in the stationary blade series.

Each pair uses seed 42, two indirect bounces, the default denoiser and clay first. Exposure is −.70 EV in clay and 0 EV in colour except the high exposure inside the hull. The shutter is centred, 1/60 s or zero for stationary checks. Use the registered optics unless the table below gives a custom lens. The [photograph comparison](../../out/scratch/sea-r4/ref.png) places reference 1 at left and the assembled shot at right.

| Sheets | Source resolution | Samples per pixel, clay / colour | Shutter |
| --- | --- | --- | --- |
| Wide, ships, details, stems, galley, rudders | 1088 × 612 | 9 / 14 | 1/60 |
| Sole and feet | 1280 × 720 | 9 / 15 at +.95 / +2.02 EV | 0 |
| Blades and backs | 1152 × 648 | 9 / 15 | 0 |
| Decks | 928 × 522 | 9 / 14 | 0 |
| Live | 1152 × 648 | 9 / 15 | 1/60 |
| Film | 1440 × 810 | 9 / 15 | 1/60 |
| Native | 3840 × 2160 | 9 / 16 | 1/60 |

For each override use shot 1 lighting and zero aperture. Columns after the name are `--pos`, `--target`, `--vfov` and `--time`. The names follow the panel order in each group. All coordinates are metres. For galley and rudders only the custom cameras are listed, with the remaining registered views given in the panel guide.

```text
Wide
in   -30,24,387       -37,2.4,360        43 0
st   116,10,230       102,2,220.5        48 0
rd   -74,23,649       -84,2.1,623        43 0
of   140,25,612       123,2.27,585.4     43 0
Ships
is   -31,9.4,373.5    -35.2,0,360        36 0
ib   -21.4,6.5,336.9  -28.3,.15,342.9    36 0
ss   108.4,2.4,228.9  103.9,.15,226.8    28 0
sb   105.6,1.9,211.2  101.7,0,211.3      31 0
rs   -78.7,8.9,635.3  -83.6,0,623.8      36 0
rb   -74.8,5.9,600.2  -79.4,0,607.6      36 0
os   133.6,9.6,596.6  124,0,586.5        36 0
ob   122.4,5.8,559.7  118,0,568          36 0
Details
idt  -31,2.4,363      -34,.08,358.8      38 .9
ibd  -24.4,.85,339.1  -28.3,.056,340.45  28 .9
sdt  108.1,2,227.8    104,.07,226.5      35 4
sbd  104.4,.64,208.1  100.67,.09,209.77  26 4
rdt  -80.5,2.61,625.8 -82.6,.09,622      34 .9
rbd  -76,.77,604      -80.08,.12,605.58  27 .9
odt  126,2.68,588     123,.12,585.1      38 .9
obd  120.4,.87,564.5  116.96,.08,566.37  29 .9
Stems
sa   102.37,.48,206.44 100.69,.08,210    22 0
sah  102.37,.48,206.44 100.69,.08,210    22 1.8
oa   118.87,.65,562.84 116.8,.09,566.4   24 0
oah  118.24,.65,560.995 116.17,.09,564.555 24 1.5
Galley
gs  -108.4,3.6,214.23 -102.8,.04,210     35 0
gb  -66.8,.88,213.82  -69.5,.06,210      30 0
gbo -72.22,1.21,205.64 -69.42,.08,209.28 31 .9
gp  -83.25,1.6,202.593 -84.959,0,205.295 30 0
go  -82.97,1.5,217.4  -84.65,.09,214.7   28 1.2
Rudders
ga  -109,4.17,209.7   -103.9,.06,210     37 0
gad -107.92,4.17,209.7 -102.82,.06,210   37 .9
gr  -104.4,1.08,214   -102.35,.06,212.35 29 0
grd -103.32,1.08,214  -101.27,.06,212.35 29 .9
gl  -104.41,1.19,205.96 -102.36,0,207.67 29 0
gld -103.33,1.19,205.96 -101.28,0,207.67 29 .9
```

### Cost and limits

The [previous](../../out/scratch/sea-r4/before.log) and [current](../../out/scratch/sea-r4/fine.log) builds traced the same city on the RTX A4500 at 1280 × 720, 8 samples, seed 42, two indirect bounces and time 0. The GPU process list was empty before, between and after the runs. The four views together took 2.994 and 3.042 seconds to trace, a 1.6% increase in this pair. The [native clay](../../out/scratch/sea-r4/clay/native.log) and [native colour](../../out/scratch/sea-r4/colour/native.log) runs of shot 1 took 6.657 and 22.267 seconds including PNG encoding.

| View | Previous trace, s | Final trace, s |
| --- | ---: | ---: |
| 1 | 1.183 | 1.202 |
| 6 | .548 | .553 |
| galleys-hull-wake | .389 | .403 |
| galleys-blades-0 | .874 | .884 |

In the first pass the three faster stern trails had broad pale patches. The final native crop shows thinner, torn strands separated by dark water. At the smaller film inspection size those lines blend together sooner. The slow stair stem stays mostly in sail shadow. The pressure rise is easiest to see in silhouette in the first row of stems. The stationary and film checks sample the stroke at selected instants and cannot establish flicker between samples. The visible decks and open tender boards stay dry in the checks. Beneath the sealed merchant decks the sea still intersects the hidden bilges, as noted in the [ship construction checks](ships.md). The low galley sole is the only interior cut in this pass.

## Round 5 · The bow wave and the recovery stroke

### What moves

The eastbound galley advances along +X at 1.2 m/s. At zero seconds the red bow post between the two painted eyes is near X −69 and the two steering blades flank the stern near X −102. Port lies on the lower Z side. The [displaced surface](../../src/gpu/swell.cuh) now separates the shoulder running along the planks from the wave spreading out from the bow. The second crest grows behind the stem, travels with the hull and curls differently on the two sides as each meets the cross sea. This is strongest at the narrow galley entry and also appears at the two merchant bows travelling with the prevailing swell, stair and offing. The slow stair boat and the galley each leave a curved train of transverse crests and hollows between their quarter blades. A separate roll peels off the port steering blade and the two low speed merchant blades. The [lighter strands](../../src/gpu/sea.cuh) break along those crests.

There are still 170 working oars with the 2.4 second stroke and station phases given in round 4. Each blade pushes up its own lip at the intersection with the swell. Variation in pressure depends on tier, station, bank and the passing waves. The release wave expands at .311 to .415 m/s, drifts astern relative to the hull and fades by 2.28 s. Adjacent release waves overlap in the recovery. The oars and their paths belong to [galleys](galleys.md). No changes to the rowing keys or hull motion were required.

Water drains from three points on each blade as the edge turns out of the water. A thread narrows into separate drops. Launch velocity follows the turning edge plus a small downward and lateral slip. The subsequent fall uses 9.81 m/s². Each particle is a stretched ellipsoid with separate entrance and exit intersections. [Trace](../../src/gpu/trace.cuh) stores an octahedral normal and the interface side. The [water shader](../../src/render.cu) handles reflection, refraction and transmission into the sea. A ray visiting the sea after crossing a drop can still see through the wave to the bed. Both clay and colour trace the same moving shapes. No host mesh, camera overlay, extra instances or cache changes.

### Reading the panels

Use the [inventory](../../out/scratch/vegetation-r4/labels.tsv) and [registered cameras](../../out/scratch/vegetation-r4/views.tsv) from the assembled city used here. The water label is `terrain.sea` in every panel, including the procedurally intersected drops. Read across then down. Open clay first, then the same views in colour.

| Contacts | Panel order | Paired proof |
| --- | --- | --- |
| Galley bow, `galleys.hull` | Entire hull from ahead and the painted eyes, high at 0 and 1.16 s, both sides low, then fixed at the waterline looking straight at the approaching stem | [Clay](../../out/scratch/sea-r5/clay/bow.png) · [Colour](../../out/scratch/sea-r5/colour/bow.png) |
| Galley stern and port blade, `galleys.hull` and `galleys.steering` | Overall wake and port bearing, centre between the two blades, shaded blade from above then low. Rows 2–4 follow the boat at 0 and .9 s | [Clay](../../out/scratch/sea-r5/clay/stern.png) · [Colour](../../out/scratch/sea-r5/colour/stern.png) |
| Sheltered bow and stern, `ships.stair` and `ships.rudders` | Bow and stern in context, then the bow, the paired rudders and the wave at the lower edge of the afterpost. Fixed close pairs at 0 and 1.45 s | [Clay](../../out/scratch/sea-r5/clay/stair.png) · [Colour](../../out/scratch/sea-r5/colour/stair.png) |
| Outer bow, `ships.offing` | Both shoulders from above, then two low tracking pairs at 0 and 1.5 s | [Clay](../../out/scratch/sea-r5/clay/offing.png) · [Colour](../../out/scratch/sea-r5/colour/offing.png) |
| Recovery, `galleys.oars` | Fixed close starboard view at .71, .76, .81, .86, .92 and 1.03 s. Stop the shutter here to resolve the draining edge, breakup, shadows and last drops | [Clay](../../out/scratch/sea-r5/clay/drain.png) · [Colour](../../out/scratch/sea-r5/colour/drain.png) |
| Stroke, `galleys.oars` | `galleys-oars-cycle` at frames 288, 306, 314, 324, 342, 359. Mid-drive, release, drainage, feather, catch, end of bar | [Clay](../../out/scratch/sea-r5/clay/stroke.png) · [Colour](../../out/scratch/sea-r5/colour/stroke.png) |
| Adjacent impulses, `galleys.oars` | `galleys-oars-blades` at the same six times, also stationary | [Clay](../../out/scratch/sea-r5/clay/blades.png) · [Colour](../../out/scratch/sea-r5/colour/blades.png) |
| Assembled city, `galleys.hull`, `galleys.oars`, `galleys.banks` and `galleys.rowers` | `galleys-film-` at 288, 306, 324, 342, 359. Then `galleys-oars-face` and numbered views 1 and 6 at the drainage instant, frame 314 | [Clay](../../out/scratch/sea-r5/clay/film.png) · [Colour](../../out/scratch/sea-r5/colour/film.png) |

### Reproduction

Use `--load build/vegetation-r4/scene.bin --seed 42 --bounces 2`. This is a 19-module assembly, 53,579,560 triangles and 2,029,596 instances, including the previous galley and harbour builds. All film checks are individual stills at the stated frame divided by 30 seconds. Default shutter 1/60 s. The [two numbered views](../../out/scratch/sea-r5/ref.png) have the corresponding references on the left.

- Bow, stern, stair and offing use 1088 × 612. The clay pass uses 8 samples at −.49 EV and colour 15 at +.42 EV. The registered wide shots in the first panels are `galleys-hull-oblique` and `galleys-hull-wake`.
- Drain uses 1248 × 702 with 8 and 17 samples at the same exposures, `--shutter 0`.
- Stroke, blades and film use 1088 × 612, 8 samples at −.70 EV for clay and 12 at 0 EV for colour with the registered light and lens.
- For other cameras use `--shot 1 --aperture 0` and the following arguments. In each row with two times the eye and target stay fixed. Commas separate world coordinates.

```
panel           --pos                --target               --vfov  --time
bow 1R          -65.41,2.67,215.21   -70.71,1.13,210.35     34       0
bow 2L          -62.72,6.8,211.28    -71.08,.06,210         33       0
bow 2R          -62.72,6.8,211.28    -69.658,.06,210        33       1.16
bow 3L          -67.13,.48,214.66    -69.93,.175,210.33     29       0
bow 3R          -65.24,.51,205.36    -68.26,.14,209.52      28       1.16
bow 4           -65.19,.336,210.33   -69.5,.13,210          19       0 1.16
stern 1R        -105.5,2.78,202.62   -101.41,1.57,208.19    36       0
stern 2L        -109.47,2.02,212     -103.3,.07,210         32       0
stern 2R        -108.39,2.02,212     -102.22,.07,210        32       .9
stern 3L        -105.01,1.94,205.59  -102.47,.08,207.5      30       0
stern 3R        -103.93,1.94,205.59  -101.39,.08,207.5      30       .9
stern 4L        -104.27,.483,208.23  -101.68,.13,207.59     27       0
stern 4R        -103.19,.483,208.23  -100.6,.13,207.59      27       .9
stair 1L         108.6,3.62,204.89    101.8,.8,212          37       0
stair 1R         108.66,2.66,231.64   103.64,.87,225.04     33       0
stair 2          102.48,.66,207.16    100.62,.06,210.5      27       0 1.45
stair 3          101.34,1.98,231.23   103.46,.08,226.69     31       0 1.45
stair 4          105.49,.312,228.98   103.5,.034,226.57     20       0 1.45
offing 1L        124.03,4.95,557.31   117.56,.88,569.69     33       0
offing 1R        110.61,5.65,561.71   117.44,.69,567.66     31       1.5
offing 2L        112.8,.77,565.04     116.46,.1,567.68      29       0
offing 2R        112.17,.77,563.195   115.83,.1,565.835     29       1.5
offing 3L        120.02,.53,562.25    116.98,.14,566.96     22       0
offing 3R        119.39,.53,560.405   116.35,.14,565.115    22       1.5
drain           -83.69,.44,216.9     -84.38,.149,215.08     19.6     see above
```

### Performance and limits

The first version including the falling drops used 177 registers in the primary CUDA kernel, up from 165. The [unbounded build](../../out/scratch/sea-r5/rise.log) took 1.783 s to trace view 1. Even [outside the release phase](../../out/scratch/sea-r5/zero-rise.log) this was 1.773 s, compared with [1.269 s](../../out/scratch/sea-r5/zero-before.log) in the previous renderer. A 16 × 8 block now has a compiler target of three resident blocks, giving 168 registers and 1248 bytes of stack per thread on the RTX A4500. The kernel keeps the existing launch dimensions.

Below are trace seconds on the A4500 for the [previous build](../../out/scratch/sea-r5/bench-before.log) and [bounded build](../../out/scratch/sea-r5/bench-final.log) at .85 s, 1280 × 720, 8 samples, 2 bounces. The device showed no other active GPU jobs before, between or after these two runs. Small differences on the five numbered views are within the variability of a single pair. Close views with the draining bank filling the frame remain more expensive.

| View | Previous | Bounded |
| --- | ---: | ---: |
| 1 | 1.270 | 1.256 |
| 6 | .577 | .574 |
| 8 | 1.156 | 1.146 |
| 2 | .677 | .673 |
| 4 | .807 | .805 |
| galleys-oars-cycle | .691 | 1.038 |
| galleys-hull-oblique | .993 | 1.039 |

A short dark line in the first high and low clay views came from clipping the raised pressure wave ahead of the post. The last revision extends the galley reach from 35 to 37.62 m to let the envelope decay. The high view now shows uninterrupted water ahead of the bow. The cost pair, stern, offing, stair rows 1–3, bow row 1 and bow 3L used the bounded build before that adjustment (`build/sea-r5/final`, SHA-256 prefix `8015862b4623c429`). The remaining views use `build/sea-r5/front` (`3a54e82ff8065eb0`), also at 168 registers. Only the latter build includes the increased reach.

At the fixed cameras the last blades pass the lens between frames 342 and 359. Waves are still spreading into the free water behind them. The narrow pressure rise at the shaded steering blade reads best in stern row 4, while the slow coastwise boat leaves a much smaller wave between its blades. The unblurred drainage views resolve streams and individual drops. The same details become difficult to separate at the frame distance and normal shutter. Pressure, entrainment and drop release are analytic approximations. Individual drops disappear beneath the first visible wave and do not drive a second simulation of spray at impact. The close views sample specific instants and cannot establish continuity between all frames.

The reference approach has broader broken water and more concentrated light to the right. The reference berth has stronger yellow-green transmitted light and finer caustics. Those wider sea, bed and quay interactions and the stationary craft remain separate work.

## Round 6 · Shoaling, moving shorelines and underwater light

### Inspection order

Open all clay sheets first, followed by the colour sheets in the same order. Panels run across, then down. The [assembled inventory](../../out/scratch/effects-r2/labels.tsv) and [lenses](../../out/scratch/effects-r2/views.tsv) are shared with the effects pass. Every wet view uses `terrain.sea`. Prefix the named terrain cameras with `terrain-`.

| Subject and labels | Camera order and time in seconds | Panels |
| --- | --- | --- |
| Dry section through `terrain.seabed` and `terrain.seabed.rubble` | Row 1 seabed-face, oblique, join. Row 2 shoal-face, join, detail | [Clay](../../out/scratch/sea-r6/clay/dry.png) · [Colour](../../out/scratch/sea-r6/colour/dry.png) |
| The same bed seen through the assembled water, including the berth `ships.berth` | Same six cameras. The wet clay shows opaque relief. Compare the lower right group of stones in dry and wet colour | [Clay](../../out/scratch/sea-r6/clay/wet.png) · [Colour](../../out/scratch/sea-r6/colour/wet.png) |
| Exposed and sheltered water | Low stationary lenses outside the mole, then inside the bay, at 0 and 1.36 | [Clay](../../out/scratch/sea-r6/clay/eye.png) · [Colour](../../out/scratch/sea-r6/colour/eye.png) |
| Approach, mouth and coast | Row 1 sea-face, oblique, detail. Row 2 headlands-detail, east-join, west-join. Island shelf and cape labels below | [Clay](../../out/scratch/sea-r6/clay/landfall.png) · [Colour](../../out/scratch/sea-r6/colour/landfall.png) |
| Run-up at `terrain.east-island`, `terrain.west-island`, `terrain.headlands`, their respective `.beds`, and the basin end of `harbour.slip` | One subject per row. Lip-face, shelf-oblique, lip-detail, shelf-detail. Each fixed row at 0, .94 and 1.83 | [Clay](../../out/scratch/sea-r6/clay/wash.png) · [Colour](../../out/scratch/sea-r6/colour/wash.png) |
| Side views of the east island, west island and cape | Lip-oblique, lip-join and shelf-face. Fixed pairs at 0 and 1.42 | [Clay](../../out/scratch/sea-r6/clay/across.png) · [Colour](../../out/scratch/sea-r6/colour/across.png) |
| Steps, armour and distortion over the rails, `harbour.moles`, `harbour.armour` and `harbour.slip` | Harbour cameras `harbour-moles-stair`, `harbour-armour-foot` and `harbour-slip-sleeper`. Fixed pairs at 0 and 1.42. The slip here is fully submerged | [Clay](../../out/scratch/sea-r6/clay/through.png) · [Colour](../../out/scratch/sea-r6/colour/through.png) |
| Refraction over rubble, moving light and shadow | Shoal-detail, then seabed-join. Each fixed row at 0, .94 and 1.83 | [Clay](../../out/scratch/sea-r6/clay/light.png) · [Colour](../../out/scratch/sea-r6/colour/light.png) |
| Assembled city | Views 1, 4, 5, 6, 7 and 8 in order. Inspect outer water to mouth, distant cobalt, island horizon, berth and steering blade, low sun and lamp paths | [Clay](../../out/scratch/sea-r6/clay/sky.png) · [Colour](../../out/scratch/sea-r6/colour/sky.png) |
| Outer glints and dusk ripples | Unscaled 818 × 178 crops from the same 960-wide numbered views 1 and 8 at (100,326) and (70,317) | [Clay](../../out/scratch/sea-r6/clay/near.png) · [Colour](../../out/scratch/sea-r6/colour/near.png) |

The film scene here is `build/effects-r2/scene.bin` with 62,309,485 unique triangles, 2,034,179 instances and 87 lamps. The frozen renderer `build/sea-r6/locked` has SHA-256 prefix `6812885c54024879`. The earlier terrain-only section uses `POLIS_DRY_BED=1`, `--only terrain`, `build/sea-r6/section` and `build/sea-r6/dry.bin`. Its [inventory](../../out/scratch/sea-r6/dry.tsv) and [camera table](../../out/scratch/sea-r6/dry-views.tsv) exclude the port and ships. It isolates the submerged geometry, so expect different occlusion from buildings and vessels in wet views.

All sheets use 960 × 540 sources at seed 42 with two indirect bounces, a centred 1/60 s shutter and time zero unless specified above. Clay uses 8 samples at −.70 EV. Colour uses 13 samples at 0 EV, or 12 in the exposed section. The two custom eyes use `--shot 1 --aperture 0` with

```
--pos 8,1.68,365 --target -13,.26,341 --vfov 16.7
--pos -48,.76,193 --target -29,.055,166 --vfov 16.2
```

### Construction

A static depth survey now runs once on the GPU when the city loads. Vertical rays pick out rock, sand and masonry from the actual assembly. A two-scale filter turns the upper 5.17 m of the bed into a smooth field around ledges. Three 1536 × 768 grids cover the main approach and the islands. A quadratic spline supplies both the field and its derivative at every water crossing. The survey survives camera changes and moving instance refits. Dry sections and the small test tank skip this allocation.

The two longest waves cross at wavelengths of about 35 and 27 m. Three shorter trains slow, turn and steepen towards the rapid rise in bed height. Their derivatives contribute to geometric normals and intersections, including in clay. A returning train comes back across the incoming wave above the shallows. Inside the arms less long swell survives, with a short wind sea still running. The same pressure trains, rowing and drainage functions from round 5 ride the new surface. The existing safety limit on the height field remains ±.57 m.

At the waterline a second ray checks the individual stone under the surface. The local tilt towards the shelf, the level and the rock normal drive the wash. The leading foam, the lacy return and the deeper breaking patches follow different parts of the wave. They move and break up over exposed shelves. The solver approximates shoaling and return waves analytically. It does not carry a volume of air or track individual bubbles over time.

The camera ray now bends through the incident facet before the correction used for grazing reflections. The sun ray bends separately, using an estimate of the long wave at the point where it crosses the surface. On its way from the floor it tests the submerged segment and then the sunward segment above the surface. Fine folds of light vary in strength with the local packet, optical depth and footprint. A short visibility ray into the upper hemisphere darkens crevices under rubble. The suspended sediment term fades toward the deep channel and in low light. These are local estimates of scattering and optical concentration. The solar crossing uses four dominant modes and does not solve an exact path through the entire spectrum.

### Timing

The [effects build](../../out/scratch/sea-r6/bench-night.log) and [water revision](../../out/scratch/sea-r6/bench-locked.log) ran on an RTX A4500, with an empty GPU process list before, between and after. The tests used the same full cache at .85 s with 1248 × 702 output, 8 samples, two bounces and seed 42. Times are trace seconds. This single pair includes three views concentrating on the oars and wake and cannot predict the total film time.

| View | Effects build | Water revision |
| --- | ---: | ---: |
| 1 | 1.142 | 1.139 |
| 7 | 1.802 | 1.813 |
| 6 | .540 | .563 |
| 8 | 1.105 | 1.116 |
| terrain-sea-face | .167 | .175 |
| terrain-shelf-oblique | .577 | .609 |
| galleys-oars-cycle | 1.011 | 1.044 |
| galleys-hull-oblique | .944 | .983 |
| galleys-hull-wake | .418 | .513 |
| Total | 7.706 | 7.955 |

The increase across the nine views was 3.2%. The most expensive change was the close wake. The primary kernel used 168 registers in both binaries, with the per-thread stack changing from 1248 to 1256 bytes. Survey and filtering took .020 s at startup, with 13.5 MiB retained and another 13.5 MiB used temporarily.

### What to check in motion

In the first side pair the foam crosses the ledge at left and recedes, exposing its face. In the third row a crest curls past the lower corner of the foreground stone. In the three-time cape row of the wash sheet the wet pocket below the large rock opens to the right. The stationary rail ends distort differently at each instant. The moving dark line across the berth rubble is much narrower than the shade under the hull. Small light fragments remain on the sunlit sand and disappear under the hull. The previous bright loops were especially visible over the sand at this angle.

Compare the left panels of the original [approach](../../out/scratch/assembly60/pair-1.png), [berth](../../out/scratch/assembly60/pair-6.png) and [dusk](../../out/scratch/assembly60/pair-8.png) pairs with the new sky and near sheets. The distinction between the deep foreground and the lighter entrance is clearer. The target still has a stronger concentration of glints on the right and a broader, whiter stern trail. At dusk the lamp marks stay visible through the shorter ripples, though the middle of the foreground is softer and less sharply patterned than the target. The steering blade still has a hard edge from the berth angle. These stills sample specific wave phases. They cannot establish uninterrupted foam or glint motion between samples.

## Round 7 · Harbour contacts and reflections

### Inspection key

The water is `terrain.sea` throughout. The following are its contacts, optical effects and uses. Read across then down, all [clay sheets](../../out/scratch/sea-r7/clay/) before their [colour pairs](../../out/scratch/sea-r7/colour/). The [inventory](../../out/scratch/harbour-r4/labels.tsv) and [camera table](../../out/scratch/harbour-r4/views.tsv) are the full harbour round 4 assembly. The clay water is opaque. In colour the bottom, reflections and the portion of the steering sweep under the surface become visible.

| Subjects | Panels and cameras | Images |
| --- | --- | --- |
| `harbour.steps`, `harbour.armour`, `harbour.moles` | Repeat the previous water sheet. Columns are `harbour-steps-shore`, `harbour-armour-wash`, `harbour-armour-foot`. Rows at 0 and 1.47 s. Compare the third column with [the previous assembly](../../out/scratch/harbour-r4/colour/water.png) | [Clay](../../out/scratch/sea-r7/clay/arm.png) · [Colour](../../out/scratch/sea-r7/colour/arm.png) |
| `harbour.slip`, `harbour.quay`, `terrain.seabed.rubble` | Fixed pairs at 0 and 1.47 s. Rows are `harbour-slip-detail` at the waterline, `harbour-slip-sleeper` from above the flooded rails, then `terrain-seabed-join` against the blocks | [Clay](../../out/scratch/sea-r7/clay/slip.png) · [Colour](../../out/scratch/sea-r7/colour/slip.png) |
| `ships.berth`, `ships.rudders`, `harbour.berth` | View 6 and `terrain-shoal-face`, then `ships-scarf-face` at the blade and `ships-wear-join` under the planks. Lower rows at 0 and 1.47 s | [Clay](../../out/scratch/sea-r7/clay/berth.png) · [Colour](../../out/scratch/sea-r7/colour/berth.png) |
| `ships.rudders` on the stationary merchant | A fixed eye close to the waterline at .26 and .93 s. Compare the paint stripe above and below the change of medium | [Clay](../../out/scratch/sea-r7/clay/blade.png) · [Colour](../../out/scratch/sea-r7/colour/blade.png) |
| Hull image and quay light | `ships-wear-oblique` at the berth, then along the strakes in its shadow. The blue stripe of `ships.west` in the sun, then `harbour.quay` beneath its lamps. The three custom eyes are below | [Clay](../../out/scratch/sea-r7/clay/mirror.png) · [Colour](../../out/scratch/sea-r7/colour/mirror.png) |
| `ships.west`, `ships.east`, `ships.work`, `ships.fishing` and the four moving traders | Prefix `ships-`. Row 1 quarter-west, quarter-east, work-face. Row 2 fishing-face, quay11-face and quay14-face. Row 3 quay12-face, quay13-face and quarter-stair. Row 4 quarter-inbound, quarter-roads, quarter-offing. The last four are `ships.stair`, `ships.inbound`, `ships.roads`, `ships.offing` with their `ships.rudders` | [Clay](../../out/scratch/sea-r7/clay/fleet.png) · [Colour](../../out/scratch/sea-r7/colour/fleet.png) |
| `ships.left`, `ships.right` and `ships.net` beside the landing | Above at 0 s in morning light with `ships-left-oblique`, `ships-right-oblique`. Below at 58.8 s in evening light with the two low custom eyes | [Clay](../../out/scratch/sea-r7/clay/tenders.png) · [Colour](../../out/scratch/sea-r7/colour/tenders.png) |
| Sky image, daylight glitter, low sun and lamp paths | Rows 1–2 show numbered views 1, 5, 7, 8. Row 3 uses `effects-town-water` at 0 and 1.47 s | [Clay](../../out/scratch/sea-r7/clay/path.png) · [Colour](../../out/scratch/sea-r7/colour/path.png) |
| Foreground and horizon detail at native resolution | Row 1 views 1 and 5. Row 2 views 6 and 7. Row 3 two distances along the lamp paths in view 8 | [Clay](../../out/scratch/sea-r7/clay/native.png) · [Colour](../../out/scratch/sea-r7/colour/native.png) |
| `ships.rudders` at the native waterline | View 6 immediately below the binding in native row 2. The stripe bends under the water and small eddies mark the contact | [Clay](../../out/scratch/sea-r7/clay/immersion.png) · [Colour](../../out/scratch/sea-r7/colour/immersion.png) |

### Test conditions

The frozen renderer is `build/sea-r7/locked` with SHA-256 prefix `d2f7dc7f032bb45c`. The shared cache `build/harbour-r4/city.bin` has 67,665,394 unique triangles, 2,263,252 placements and 87 lamps. Geometry seed `0x57a7e005`, ray seed 42, two indirect bounces, centred 1/60 s shutter. Full frames use 976 × 549 sources at 7 samples and −.68 EV in clay, 14 samples and 0 EV in colour. Time is 0 unless specified.

For the custom eyes set `--aperture 0` with the following world coordinates.

```
sheet      panel    --shot  --pos                 --target             --vfov  --time
blade      1–2      6       130.31,.316,174.29    129.725,.018,174.87  39      .26 .93
mirror     2        6       130.56,.34,171.86     126.4,.12,174.72     25      0
mirror     3        1       -29,1.14,167          -38,.41,155.8        22      0
mirror     4        8       29,1.13,182           26,.67,150           15      58.8
tenders    3        8       49.27,.88,229         43,.29,233.65        27      58.8
tenders    4        8       50.1,.76,233          55,.26,230.22        27      58.8
```

The [clay](../../out/scratch/sea-r7/clay/native.log) and [colour](../../out/scratch/sea-r7/colour/native.log) native tests use 3840 × 2160 at 5 and 10 samples respectively. The six crops on Native are 320 × 145. Read top left coordinates in order as (2923,1590), (1230,368), (642,1653), (3387,418), (1425,1279), (2219,1708). Immersion is 250 × 187 at (627,1803) on frame 6.

### What changed

The one-time shelf survey now includes a separate harbour grid at 21.875 cm spacing, using static masonry, rock, sand and the submerged runners. Two returning wave trains follow its local gradients. They add actual displaced relief over shallow rails and beside landing stones. The bed probe gates the aerated front at each opening in the armour. Wind and local turbulence tear the front, while slower flecks persist behind the pressure peak. The third column of Arm shows the front breaking at the dark recess either side of the individual stones.

Short horizontal rays near the moorings test the actual rolling hulls at ray time. Their distance to timber drives small local returns, a narrow meniscus and an intermittent edge of bubbles. The static survey excludes their planking. The model uses opposing probes across the rows of boats. Their restricted reach and direction can miss a nearly tangent stem. The vertical bed probe still acts on submerged timbers, including those outside the moorings.

The surface slopes now include oppositely facing short crests under the prevailing wind. A shallow return face can glint while the longer crest still faces the incoming light. I reduced the angular spread in the lee and the correction that lifted low mirror rays away from the shore. The reflected rays retain more of the colour of the nearby hulls. At blue hour the apparent width of the lamp highlight diminishes with distance from the flame. The extended tail tapers along the ripples. On the floor the strongest light concentrates at narrow folds, with a lower halo around them. Light scattered just below immersed timber softens the transition across the blade. This is an approximation to small entrained bubbles.

### Comparison on the development card

The [previous build](../../out/scratch/sea-r7/bench-render.log) and [water revision](../../out/scratch/sea-r7/bench-locked.log) ran at .85 s on the same cache, 1248 × 702, 8 samples and two bounces. The RTX A4500 showed no other compute processes before, between or after the two runs. Values are trace seconds.

| View | Harbour round 4 | Water round 7 |
| --- | ---: | ---: |
| 1 | 1.141 | 1.185 |
| 5 | .753 | .752 |
| 6 | .566 | .581 |
| 7 | 1.722 | 1.718 |
| 8 | 1.126 | 1.155 |
| harbour-armour-foot | .526 | .532 |
| ships-scarf-face | .515 | .540 |
| harbour-slip-sleeper | .704 | .721 |
| galleys-hull-wake | .510 | .550 |
| Total | 7.563 | 7.734 |

The five numbered frames together rose from 5.308 to 5.391 seconds. The close wake was the largest relative increase at 7.8%. The nine shots together rose by 2.3%. Both versions used 168 registers and 1256 bytes of stack per thread in the primary kernel. The survey grew from 13.5 to 18 MiB with the additional basin detail, plus the same amount temporarily. Startup survey time in this test rose from .020 to .023 s.

### Reading the results

The five full 4K sources took 26.432 seconds in clay and 76.846 seconds in colour including loading and output. These passes shared the card. In the six native [sample boxes](../../out/scratch/sea-r7/native-stats.txt), the 99th-percentile display luma rises from 116 in the approach to 164 behind the theatre and 218 on the golden water. None of the six had a pixel with all three channels at or above 252. This only measures the chosen boxes.

Compare the left panels of the [approach](../../out/scratch/assembly85/pair-1.png), [theatre](../../out/scratch/assembly85/pair-5.png), [berth](../../out/scratch/assembly85/pair-6.png), [sunset](../../out/scratch/assembly85/pair-7.png) and [dusk](../../out/scratch/assembly85/pair-8.png) pairs. The entrance highlights cluster to the right, and small daylight glints now show behind the stage. The theatre target has a wider glittering patch. Through the berth water the light shifts across the gravel and breaks around the hull shadow. In the wide view the blade still looks sharp. The closer pair and Immersion resolve the change of direction of its stripe. Berth row 3 sees only a sliver of water beneath the strake. The wider angles in Mirror show how the hull interrupts the bright reflected sky.

The lamp strokes are strongest near the quay and taper towards the eye. More grain is visible along their margins at 10 samples. In the two low tender views the coloured paint survives above the water while the reflection below the planking is dark and broken. The target has stronger vertical images of the dark hulls between the lamps. The matched pairs show discrete changes of level, foam and lighting. Travel between those instants is unverified.

## Round 8 · Submerged bearings and broken reflections

### Inspection order

Use the full [lighting 91 inventory](../../out/scratch/lighting91/labels.tsv) and [camera table](../../out/scratch/lighting91/views.tsv). All rows below concern `terrain.sea`. Read panels A onward across then down in each sheet. Start with **all [clay](../../out/scratch/sea-r8/clay/)**. Dry and Ebb expose the bearings. Wet and Return show the actual opaque surface at the same frame times and from exactly the same eyes. Then compare all four in [colour](../../out/scratch/sea-r8/colour/). The separate small pilot sheets in the parent folder are earlier trials and excluded from this inspection.

| Time and state | Clay | Colour |
| --- | --- | --- |
| 0 s, sea removed | [Dry](../../out/scratch/sea-r8/clay/dry.png) | [Dry](../../out/scratch/sea-r8/colour/dry.png) |
| 0 s, normal surface | [Wet](../../out/scratch/sea-r8/clay/wet.png) | [Wet](../../out/scratch/sea-r8/colour/wet.png) |
| 1.47 s, sea removed | [Ebb](../../out/scratch/sea-r8/clay/ebb.png) | [Ebb](../../out/scratch/sea-r8/colour/ebb.png) |
| 1.47 s, normal surface | [Return](../../out/scratch/sea-r8/clay/return.png) | [Return](../../out/scratch/sea-r8/colour/return.png) |

| Contact | Dry and Wet at 0 s | Ebb and Return at 1.47 s |
| --- | --- | --- |
| `harbour.slip` launch rails | A `harbour-slip-detail` where the rail meets the water | A |
| `harbour.slip` submerged sleepers | B crosspiece, C pin from the opposite side, D `harbour-slip-sleeper` looking along the submerged runners, E from above | B repeats D |
| `harbour.quay` with `terrain.seabed.rubble` | F `terrain-seabed-join` at the block courses, G rake from the opposite side, H looking down at spalls on the sand | C repeats F |
| Berth shoal, `terrain.seabed` and `terrain.seabed.rubble` below `ships.berth` | I `terrain-shoal-face` beneath the rope and hull, J `terrain-shoal-join` below the sweep, K reverse, L `terrain-shoal-detail` overhead | D repeats I |

| Contact or effect | Panels | Paired sheets |
| --- | --- | --- |
| `ships.berth` planking and `ships.rudders` | A–B `ships-wear-join`, C–D `ships-scarf-face` at 0 and 1.47 s. E–F at the blade at .26 and .93 s | [Clay Plank](../../out/scratch/sea-r8/clay/plank.png) · [Colour Plank](../../out/scratch/sea-r8/colour/plank.png) |
| Hull, tender and quay reflections | A–B at the red strakes of `ships.berth`, C–D at the blue `ships.west`, E–F `ships.left` and `ships.right` beneath `ships.net` at dusk, G near the steering stock in `ships-wear-oblique`, H `harbour.quay` in lamplight | [Clay Mirror](../../out/scratch/sea-r8/clay/mirror.png) · [Colour Mirror](../../out/scratch/sea-r8/colour/mirror.png) |
| Sky, glints, sunset and lamp paths | A–D numbered 1, 5, 7, 8 at 0 s. E–F `effects-town-water` at 0 and 1.47 s | [Clay Path](../../out/scratch/sea-r8/clay/path.png) · [Colour Path](../../out/scratch/sea-r8/colour/path.png) |
| Glint detail and frame 6 context | A–D original 176 × 99 pixel windows of Path A–D at (723,425), (303,64), (824,45), (327,335). E view 6, F window at (124,404) in 6. The [measurements](../../out/scratch/sea-r8/window.log) concern these 1008-wide sources | [Clay Window](../../out/scratch/sea-r8/clay/window.png) · [Colour Window](../../out/scratch/sea-r8/colour/window.png) |

### Camera and rendering conditions

All tests used the same `build/city.bin` on light with 73,235,522 unique triangles, 2,272,343 placements, 87 lamps, ray seed 42, two indirect bounces and the centred 1/60 s shutter. Bed views used 832 × 468 sources at 7 samples in clay, 14 in colour. Plank, Mirror and Path used 1008 × 567 at 7 and 18 respectively. Clay exposure −.69 EV, colour 0 EV. Registered lenses use the cached values. Custom lenses have `--aperture 0`.

```
sheet      panel   --shot  --pos                 --target             --vfov   --time
Dry/Wet    B       1       -117.53,.47,155.2     -118.79,-.835,155.90 29       0
           C       1       -120.22,.42,156.84    -119.08,-.787,155.9  32       0
           E       1       -118.66,2.042,156.12  -118.88,-.68,155.77  48       0
           G       1       29.3,1.57,152.52      32.1,-1.81,150.98    37       0
           H       1       32,2.42,151.95        32,-1.91,150.93      31       0
           K       6       132.9,1.28,174.92     132,-2.44,172.7      29       0
Plank      E–F     6       130.31,.316,174.29    129.725,.018,174.87  39       .26 .93
Mirror     A       6       132,.32,172           121,-.42,174.92      19       0
           B       6       130.56,.20,171.86     126.4,-.3,174.72     34       0
           C       1       -34,.185,167.7        -40,-.38,158.66      22       0
           D       1       -30,.34,167           -39.2,-.58,158.24    21       1.47
           E       8       51,.49,225            43,-.22,233.65       20       58.8
           F       8       48,.46,232            56,-.17,230.22       24       58.8
           H       8       25,.42,173            28,-.2,150           17       58.8
```

The dry views used a private diagnostic binary `build/sea-r8/section` (SHA-256 prefix `6b57840b31c2c59a`) with `POLIS_DRY_BED=1`. This cleared the GPU sea triangle index when loading the renderer. It skipped the survey and displacement test while leaving the proxy instance excluded from triangle traversal. The cache, lighting, materials and placement transforms were left intact. The diagnostic was removed from source before compiling the wet version. Production rendering of a loaded cache has no such switch. With the switch disabled, all nine control PNGs in the [section run](../../out/scratch/sea-r8/bench-section.log) matched the [original](../../out/scratch/sea-r8/bench-reference.log) byte for byte.

At 0 and 1.47 s the exposed rails have the same mean display luma to two decimals. The small change at the berth includes the rocking ship and its shadow. See the [clay](../../out/scratch/sea-r8/dry-clay.log) and [colour](../../out/scratch/sea-r8/dry-colour.log) dry measurements. The dry repeat images are separate renders. The clay water remains opaque throughout the wet passes.

### Water changes

The harbour now attenuates the last three short gravity waves as the available wind fetch decreases. The analytic slopes include the derivative of this attenuation. Moving calm patches reduce both the slope and the unresolved spread of capillary waves. Local returns off masonry and timber, incoming swells and ship wakes remain separate. A shallower return over the launch runners entrains less air, exposing the transverse timber through the film. The wet contact uses the actual traced material and bed depth.

At the fixed berth sweep a 2–7 mm displaced wave travels out from the blade, with phase speed set by its wavenumber and the source advancing along the stock as the water rises. Its origin approximates the mean bearing and roll of the moored merchant in `Fleet::plans`. Side probes at the actual posed timber drive the finest wrinkles and meniscus. Suspended air close to the planking changes transmission on the submerged side. This small return is specific to the present berth placement and would need moving with the berth if the fleet layout changes.

The water still traces the reflected scene. Grazing rays retain more of their Fresnel response, with smaller dispersion in sheltered patches. The solar reflection has a tighter lobe for low sun and the windward lips contribute more brief highlights. A broad secondary lobe around the lamp image varies with the roughness of its crest and distance from the light. Both lobes use the same visibility test and flicker.

### What the sections show

Read Dry A–E first. The bearing blocks stand clear of the floor on the runners. B and C show a pegged stop from either side, with the shade of the crossing timber just behind it. Wet B–C keep the stops in view under the moving sheen. In Wet A the water covers almost the entire top of the rail. At 1.47 s the upper face is exposed in Return A. The long white strokes that obscured the connection in the [previous slip study](../../out/scratch/sea-r7/colour/slip.png) have receded. Display luma at the 99th percentile in this pair is 113 and 118. See the [wet clay](../../out/scratch/sea-r8/wet-clay.log) and [wet colour](../../out/scratch/sea-r8/wet-colour.log) measurements.

Dry F–H show the smaller chips nestled below the broken stones at the quay foot. Wet G–H show the light bending across the tops and into gaps, with a darker band along the foot of the masonry. The sediment and rubble at I–L are easier to separate in Dry. In Wet the shadow of the rope wanders across the floor, and highlights on the shoal can obscure the smallest individual stones. These tests sample two instants. They do not test continuity through the interval.

Plank A–B show the thin dark contact under the strake, with more of the reflected side in Mirror A–B. The red hull still reads chiefly as a dark silhouette at this angle. Plank C–F show the light strip on the sweep following the ripples immediately below the crossing. Compare the [earlier sweep](../../out/scratch/sea-r7/colour/blade.png). In Mirror C–D the warmer strakes and darker painted bands show beneath the blue hull. E–F show the two dark tenders and broken reflections of their gear. In H look below the lamp for the quay posts and wall caught between the returning ripples.

Compare Path A–D with the left panels of [1](../../out/scratch/assembly85/pair-1.png), [5](../../out/scratch/assembly85/pair-5.png), [7](../../out/scratch/assembly85/pair-7.png) and [8](../../out/scratch/assembly85/pair-8.png). The revised 7 uses the lower camera in the lighting 91 cache. The sunset sheen still spans more of the right side and appears less bright than the reference. Daylight sparkles behind the theatre are small. In Path E–F the warm strokes spread and narrow as the surface changes. The reference has more long strokes reaching towards the foreground.

### Cost on light

The baseline is `build/sea-r8/reference` with SHA-256 prefix `a73e483c2595b763`. All wet evidence uses `build/sea-r8/locked` with prefix `d489cace573d1e78`. The primary integrator stayed at 168 registers per thread. Its stack rose from 1256 to 1264 bytes. The shelf stayed at 18 MiB and took .015 s in each first run. Compare [before](../../out/scratch/sea-r8/bench-reference.log) and [after](../../out/scratch/sea-r8/bench-locked.log) at .85 s on the RTX 4090. The nine 1248 × 702 views used 8 samples each. Times below are trace seconds.

| Views | Original | Round 8 |
| --- | ---: | ---: |
| 1, 5, 6, 7 | .333, .215, .170, .448 | .337, .213, .171, .447 |
| 8, effects-town-water | .332, .382 | .372, .425 |
| harbour-slip-sleeper, ships-scarf-face | .198, .165 | .196, .169 |
| galleys-hull-wake | .169 | .111 |
| Total | 2.412 | 2.441 |

The [revised](../../out/scratch/sea-r8/repeat-locked.log) and [original](../../out/scratch/sea-r8/repeat-reference.log) versions repeated in reverse order to within .001 s per view. All repeat images matched the first run of their respective version byte for byte. The nine views together cost 1.2% more, the five numbered views 2.8% more. View 8 alone rose by 12%. The close galley wake was faster in both runs. These samples measure the two builds on this cache. No film timing is inferred from the wake improvement.

## Round 9 · Moving contacts and trailing water

### Inspection order

Read the eight [clay](../../out/scratch/sea-r9/clay/) sheets in the table first and then all eight [colour](../../out/scratch/sea-r9/colour/) counterparts. The water is `terrain.sea` throughout. The vessel names identify its contacts in the [assembly](../../out/scratch/lighting91/labels.tsv). Letters count from the top left across each row. The small pilot images at the root and the earlier unpaired clay `helm.png` are development records. Use **Port** for the corrected steering study.

| Subject | Panels | Evidence |
| --- | --- | --- |
| `galleys.steering` and `galleys.oars`, dry | A port blade at rest in its bearing, B working bank. Both at 0 s without the sea. Compare with A in Port and Drive respectively | [Clay Exposed](../../out/scratch/sea-r9/clay/exposed.png) · [Colour Exposed](../../out/scratch/sea-r9/colour/exposed.png) |
| `galleys.hull` and `ships.stair` bow contacts | A–C fixed ahead of the approaching red stem, D from the sunny side. E–G fixed low across the slow merchant, H looking back across the opposite side | [Clay Bows](../../out/scratch/sea-r9/clay/bows.png) · [Colour Bows](../../out/scratch/sea-r9/colour/bows.png) |
| `galleys.steering` port | A–C fixed low along the shaft, D high from the opposite side of the blade | [Clay Port](../../out/scratch/sea-r9/clay/port.png) · [Colour Port](../../out/scratch/sea-r9/colour/port.png) |
| `galleys.oars` pressure and recovery | `galleys-oars-blades` at 0, .35, .67, .93, 1.81 and 2.09 s. Drive, last pull, release, lift, catch, next pull | [Clay Drive](../../out/scratch/sea-r9/clay/drive.png) · [Colour Drive](../../out/scratch/sea-r9/colour/drive.png) |
| `galleys.oars` second angle | `galleys-oars-cycle` at .35, .67, .93 and 2.09 s from the final build. Crop y=87, height 342 | [Clay Stroke](../../out/scratch/sea-r9/clay/stroke.png) · [Colour Stroke](../../out/scratch/sea-r9/colour/stroke.png) |
| `galleys.oars` film, drips and return ripples | Six fixed samples during extraction on the upper bank. Watch the lower hem of the blade and then the short waves directly underneath | [Clay Lift](../../out/scratch/sea-r9/clay/lift.png) · [Colour Lift](../../out/scratch/sea-r9/colour/lift.png) |
| `ships.inbound`, `ships.roads`, `ships.offing` | One vessel per row in that order. A, C, E look low from the quarter in `ships-quarter-inbound`, `ships-quarter-roads`, `ships-quarter-offing`. B, D, F show the two branches from above. All at 0 s | [Clay Fork](../../out/scratch/sea-r9/clay/fork.png) · [Colour Fork](../../out/scratch/sea-r9/colour/fork.png) |
| Use in water | A numbered view 1, B `galleys-hull-oblique` at 0 s. Compare the inbound merchant with Fork A–B and the working bank with Drive A | [Clay City](../../out/scratch/sea-r9/clay/city.png) · [Colour City](../../out/scratch/sea-r9/colour/city.png) |

### Reproduction

All eyes are above sea level. `build/city.bin` on light has 73,235,522 unique triangles, 2,272,343 instances and 87 lamps. Use `--seed 42 --bounces 2`, the [registered cameras](../../out/scratch/lighting91/views.tsv) or the table below with `--shot 1 --aperture 0`. All times are seconds. Metal pins, blade shapes, steering bearings, hull motion and the 170 individual oar poses are unchanged. Exposed uses the separate dry binary from [round 8](#camera-and-rendering-conditions) at 0 s, the same cache, lenses, exposures, shutter and seed as the corresponding wet views. The normal executables initialise fittings at time zero before advancing to the requested instant.

```
sheet     panels  --pos                 --target               --vfov  --time
Bows      A–C     -65.19,.336,210.33    -69.5,.13,210          19      0 .34 .68
          D       -67.13,.48,214.66     -69.93,.175,210.33     29      .34
          E–G      102.48,.66,207.16     100.62,.06,210.5      27      0 .44 .88
          H         99.31,1.13,207.24    101.03,.23,210.55     32      .44
Port      A–C    -104.27,.483,208.23   -101.66,.13,207.59     27      0 .34 .68
          D      -105.01,1.94,205.59   -102.47,.08,207.5      30      .34
Lift      A–F     -83.69,.396,216.9     -84.38,.114,215.08    12.1    .725 .792 .85 .92 1.015 1.09
Fork      B       -15,31,391            -34,.3,366            45      0
          D       -67,24,648            -82,.3,628            42      0
          F       140,27,606            125,.3,588            43      0
```

City uses complete 1280 × 720 frames at 7 samples and −.65 EV in clay, 15 and 0 EV in colour. Other views use 864 × 486 at 7 samples and −.49 EV in clay, 14 and +.31 EV in colour except 13 colour samples in Exposed. The close panels keep the full source width. They show 353 rows starting at y=88 except Lift at y=72 and Fork, which uses 373 rows starting at y=107 for low eyes and y=90 for high. Lift uses a stopped shutter to separate transparent droplets. The other views use the centred 1/60 s exposure.

### Changes

The galley and slow sheltered merchant split a travelling packet at their bows. It remains continuous across the stem and each flank has its own rising pressure shoulder, steeper lip and hollow. The finer points of the lip rise above the main crest and carry flecks of air. This is a displaced height field with foam varying at the edge. It cannot form overhangs or throw detached bow spray. Compare [the previous galley](../../out/scratch/sea-r5/colour/bow.png) and [sheltered merchant](../../out/scratch/sea-r5/colour/stair.png). In Bows A–C the high point moves off the middle of the post. E–G show the smaller crest rolling below the planks as the slow merchant meets each swell.

At the port steering blade a second pulse sheds on the opposite side of the groove. The location of the boil depends on the surrounding wave height and the returning eddy. The preliminary low view showed black patches where a sharply curled profile turned its normal back towards the hollow. Port uses the slope of the combined height at 2 mm spacing in this small area.

Blade pressure now depends on velocity at the water crossing, including forward travel of the hull, entry speed, feather and the depth of the lower edge. The direction reverses as the blade slides through the water. The recovery train grows at different rates by seat and the disturbances from neighbouring oars add together. The original 2.4 s period and small individual offsets are retained.

A narrow film clings to the moving edge between releases. A deterministic sequence keyed by bank, tier, station and cycle picks one to three draining regions. Short parcels stretch along the lower edge as well as downwards, thin and part. Their initial velocity comes from the turning blade with a small amount of slip. Both crossings of each triaxial ellipsoid transmit and reflect light. A returning pulse follows the launch of the first fold. Its flight time uses 9.81 m/s² and an estimate of the receiving surface, so the impulse can lead or trail an individual droplet as another crest crosses. Smaller drops share that response.

The three faster merchants leave wider diverging groups and a second broken strip behind each quarter. The inner and outer rolls grow at different rates. Draught, speed and cross-sea direction change how long the pale water lasts. The offing bow and the sheltered merchant stern retain their previous profiles.

Fork B shows the broadest pale wake. In City A the lower frame edge clips most of its length, as in [reference 1](../../refs/ref1.png). The bright groups are still coarser than in the reference. Lift A–C resolve the film breaking at the leading edge. Some attached sections look rounded in clay. At the wider scale of Drive the returning rings merge into surrounding turbulence, so a specific impact is hard to track.

### Cost and versions

The bow studies and overhead merchant views used `build/sea-r9/wash` (SHA-256 prefix `b832df0f2af7dd23`). The final build `build/sea-r9/fixed` (`5cb79b109d3c4f7b`) supplied Port, Lift, Drive, the low merchant views and City. Between these builds the changing port groove received a more stable slope, the draining hem stayed attached longer and the release ripples acquired a varying expansion rate. The bow and merchant wake profiles are identical across these builds.

The two primary kernels keep `__launch_bounds__(128,3)` and 168 registers per thread. The ordinary and diagnostic stacks rose from 1264 and 1296 to 1312 and 1344 bytes respectively. No additional persistent GPU allocation. The RTX 4090 tests traced at .85 s, 1248 × 702 with 8 samples and two indirect bounces. Trace times are seconds in [the original](../../out/scratch/sea-r9/bench-before.log) (`0aaaff760c6acedc`), [the intermediate](../../out/scratch/sea-r9/bench-wash.log) and [the final](../../out/scratch/sea-r9/bench-fixed.log).

| Views | Original | Final |
| --- | ---: | ---: |
| 1, 6, 7, 8 | .336, .171, .446, .371 | .337, .173, .449, .374 |
| galleys-hull-wake, galleys-hull-oblique | .111, .293 | .120, .286 |
| galleys-oars-cycle, galleys-oars-blades | .334, .319 | .372, .395 |
| ships-quarter-inbound, roads, offing | .252, .180, .161 | .260, .183, .164 |
| Total | 2.974 | 3.113 |

The four numbered views rose by .68% combined. The largest increase was in the close view of the lifting blades, 24% at the tested instant. These single frames cannot establish performance throughout the stroke or prove continuity between samples.

## Round 10 · Crossing seas, sheltered water and blade release

Compare each matching PNG in [clay](../../out/scratch/sea-r10/clay) first and [colour](../../out/scratch/sea-r10/colour) second. Read left to right, top to bottom. Clay is opaque. The dry comparisons omit the water interface to expose its supports.

| Sheet | Subject and camera order |
| --- | --- |
| passage | Complete views 1 and 7. Follow the channel between the arms in 1 and the narrow sun path at right in 7. |
| land | Centre of 5 and 6 as landmarks. |
| channel | terrain-throat-face dry, then wet. terrain-throat-oblique at right. |
| shores | Eastern island terrain-lip-oblique, western island terrain-lip-join, cape terrain-lip-detail. Each row shows dry, wet at 0, wet at 1.42 s. |
| shoal | terrain-shoal-detail in the same sequence. Seabed rubble and berth caustics. |
| dusk | C12 effects-quay-face with its source and the spreading return at 0 and 1.42 s. |
| lift | 0.758, 0.845 and 0.937 s. A draining edge, separated drops and the return to disturbed water. |
| steer | Head on, along the bow, port steering blade and the trailing hollow from above. |
| cross | Looking aft across the quarters of Inbound, Roads and Offing. |

The first five studies and Dusk use the new R12 terrain assembly in `build/sea-r10/city.bin` on light. The scene contains 76,291,336 triangles and 2,294,908 instances. The build predates a later change on the high western cape. Wet studies use `build/sea-r10/final` (SHA-256 prefix `1958b4bccde79fb2`). The dry controls use the R8 private section executable with POLIS_DRY_BED=1 on the same cache. Renderer, film output and cache formats require no diagnostic changes.

Lift, Steer and Cross use the earlier `build/lighting100/city.bin` with the new wake geometry in `build/sea-r10/locked` (`63c878dc25a3ce87`). The final version also accounts for gust and exposure derivatives, damps wind ripples under sheltered strakes and samples transverse facets for reflected lamps. The profiles of the wakes and droplets are unchanged.

All source views use 848 × 477, two indirect bounces, seed 42, 7 clay and 15 colour samples. Registered views use −.55 and 0 EV. Custom views use −.49 and +.25 EV, zero aperture and shot 1 unless specified. Shutter is 1/60 s centred except for the stopped Lift sequence.

```
Sheet    Eye                     Aim                   VFOV  Time
Lift     -83.69,.396,216.9      -84.38,.10,215.08     12.1  .758 .845 .937
Steer    -65.19,.336,210.33     -69.5,.13,210         19    .34
         -67.13,.48,214.66      -69.93,.175,210.33    29    .68
         -104.27,.483,208.23    -101.66,.13,207.59    27    .34
         -105.01,1.94,205.59    -102.47,.08,207.5     30    .68
Cross    -15,31,391             -34,.3,366            45    0
         -67,24,648             -82,.3,628            42    0
         140,27,606             125,.3,588            43    0
Eye      -355.4,.53,239         -353.5,.16,233.2      17    0 1.42
         8,.60,365              -13,.21,341           12.7  0
Lamp     5,.19,165              0,1.02,149            26    0 1.42  shot 8
Paint    130,.16,192            122,-.23,178          17    0
         130.2,.63,183.1        121.5,-.136,178.5     23    .45     shot 6
```

Edges continues Land at the top of 5 and the bottom of 6. In 5 only a sliver of open water shows past the theatre. Eye looks across the advancing shelf towards the cape and back into the harbour over the exposed waves. Lamp shows C12 from a lower angle with the same origin for both times. Paint follows the red strake from the side, then from the end. The brightest part of its image is concentrated tight against the hull. Clear turquoise and the bottom dominate farther out.

A slow varying horizontal current bends and stretches the incoming wave groups. Smaller crossing waves ride the long rollers. The deformation and its amplitude fade out within 12 m of z=425 to retain the spectrum sampled for the gull landing in animals.cpp. The surveyed ledges lift an incoming short wave and return a weaker one. Slow pockets of entrained air can stay over the shelf after the crest recedes. At the berth, two additional short waves and the unresolved angular spread bend the illumination crossing the interface, softening the transmitted shadow on the bottom. Only the submerged path uses this modification. The visible silhouette of a hull stays solid. The calmer strip just beside a hull is located by actual ray hits.

A cross current now shifts one merchant wake arm inward and the other outward, changing both their width and how quickly white water disperses. The galley stem throws less water straight upward. The steering blade leaves a narrower pressure ridge and a second trailing hollow. The attached film and separated strands are thinner. Two short ballistic drops now rise from the estimated landing point of the first strand. Their launch uses mean height while the expanding impact ring samples local wave height. These can separate under a steep crest. In Lift the secondary drops are small enough to disappear against the reflected light. The galley bow is still a height field, and cannot overturn onto itself.

### Throughput

Both primary kernels retain 168 registers and the 128 × 3 launch bound. Stack sizes rose from 1312 and 1344 bytes to 1480 and 1512 bytes. No new persistent device allocation. The [initial timings](../../out/scratch/sea-r10/bench-before.log) and [final timings](../../out/scratch/sea-r10/bench-final.log) use the same lighting100 full cache at .85 s on the RTX 4090, 1248 × 702, 8 colour samples, two bounces and no second GPU process. These are single trace measurements in seconds.

| View | Before | Final |
| --- | ---: | ---: |
| 1, 5, 6 | .351, .223, .176 | .358, .225, .180 |
| 7, 8 | .441, .372 | .445, .369 |
| galleys-hull-oblique, galleys-oars-cycle | .293, .374 | .302, .367 |
| terrain-sea-face, terrain-lip-join | .065, .151 | .070, .153 |
| effects-quay-face | .342 | .346 |

### C12 at grazing incidence

Read [Skim in grey](../../out/scratch/sea-r10/clay/skim.png) beside [Skim in colour](../../out/scratch/sea-r10/colour/skim.png), then Lamp and Dusk to locate the quay light above the first return. Ordinary clay always uses lighting 1. The separate diagnostic executable `build/sea-r10/rake` (`911877dc88a8be75`) changes only the clay sky preset from 1 to 9 for light across the relief. The opaque material and actual displaced intersection are unchanged. The diagnostic uses 14 samples, −.22 EV and no denoising. Colour uses the final production executable, 15 samples and 0 EV, with the indicated lights. No change to the production clay switch.

| View | Eye | Aim | VFOV | Time | Colour light |
| --- | --- | --- | ---: | ---: | ---: |
| Across the return to C12 | 3,.053,161.8 | 0,.039,149 | 6.2 | 0 | 8 |
| Along the same quay | −.8,.062,158.83 | 2.2,.025,159.38 | 7 | .68 | 9 |
| Exposed water | −1,.39,337 | 7,.27,338.48 | 8 | .34 | 9 |

The first grey panel is shaded and the wave that rises across the joint is subtle. The second shows low rounded undulations in the sheltered water. The last shows the crest silhouettes against the bright horizon. Both eastward colour views deliberately look almost straight into the dawn return, which washes out some highlights.

## Round 11 · Harbour shallows and the open reach

Use the final [clay](../../out/scratch/sea-r11/review/clay) before the matching [colour](../../out/scratch/sea-r11/review/colour). Read left to right within a row. The first trial on the earlier R12 terrain cache had clear but over-bright connected caustics in [these details](../../out/scratch/sea-r11/try.png) and little variation in [the sunset return](../../out/scratch/sea-r11/tryB.png). The intermediate studio [clay](../../out/scratch/sea-r11/clay) and [colour](../../out/scratch/sea-r11/colour) include a full-frame context sheet for 5, 6 and 7. The final camera and lighting studies are in the review subfolder.

| Sheet | Contact and order |
| --- | --- |
| theatre | The water visible beyond the stage roof in 5. |
| land | Narrower view from the seat of 5. Same reach of open water at a low eye on the right. |
| glint | Offshore groups and the right-hand solar return in 7. |
| berth | Steering blade, transmitted shadow of the hull and the sunlit strip in 6. |
| shoal | Rows terrain-shoal-face, terrain-shoal-join and terrain-shoal-detail. Each row shows the exposed bed at 0, then the water at 0 and 1.42 s. |
| edge | Grazing views over the shoal from the paving and beside the red hull. 0 and 1.42 s for each. |
| beach | Western island, terrain-lip-join, in the same order as Shoal. Second row shows both breakwater heads in terrain-throat-face, then the western and eastern toes. |
| rock | Unfiltered western shore at 0. Rows terrain-lip-join and terrain-shelf-oblique. Each shows the bed dry, then wet. |
| source | effects-quay-face above C12, then a lower eye at the same lamp and a look along the lowest course. Each at 0 and 1.42 s. |
| paint | Two angles at the red hull. |
| pressure | Galley bow at .34 and .90 s, then broadside at .68 s. Below are Inbound, Roads and Offing looking down on the stern and diverging waves. |
| skim | Along the quay, in the offing, then across the foot of the landing. |

### Changes

The short crests inside the arms originally crossed three regular returning trains. The intermediate lamp and shoal controls revealed a repeating pattern. Five returning trains now pass through opposing currents, with changing amplitude and direction. The displacement and its derivatives supply the surface for clay, transmission and reflection. Each breakwater head diffracts the incoming waves into the lee. Two wavelengths fan out, shifting with the local shelf. Their amplitude decays to zero 31 m from the end. Outside the arms a stronger transverse flow bends the incident groups and the shallower of the returning waves. The undisturbed strip at the gull landing and original 2.4 s oar cycle remain.

The new shoal test separates the coherent crossing of the solar rays from the angular integration of their penumbra. Previously, averaging the visibility rays also spread the narrow caustics over the bed. The final pass preserves narrow light folds over sunlit sand and rubble and lets them disperse with depth. The tint of the brightest folds on the pale bed is an approximation. The glint from a raised lip scales with its projected area. The sun needs a clear ray to the actual facet. The lamp uses more of the transverse spread in gusts than in sheltered troughs.

At the galley the tallest part of the pressure ridge moves back and out along the quarters. The transverse peak is lower. On the three faster merchants a slower travelling group varies the strength and spacing of the inner roll and the rate at which the broken white water disperses on either side.

### Camera and comparison settings

The final fixed studies use 848 × 477 px, two indirect bounces, seed 42 and a centred 1/60 s shutter. Clay uses 10 samples at −.2 EV and colour uses 17 at 0 EV. A private diagnostic substitutes lighting 9 for the usual clay preset 1 to bring light across the surface at grazing incidence. Colour uses normal production lighting. The custom eyes below have zero aperture. Times are absolute seconds. The standard render command accepts the eye as `--pos`, aim as `--target`, FOV as `--vfov`, time as `--time` and light number as `--shot`.

```
Sheet     Eye                     Aim                     VFOV    Time         Light
Land      -142,44.2,-69           -117,41.3,-38            5.3    0            5
          162,.57,445             180,.1,466               9.3    0            5
Edge      132.5,.14,171.12        128.17,.021,172.65      11.1    0 1.42       6
          128.87,.141,171.13      125.1,.015,171.58       11.2    0 1.42       6
Source B  2.5,.22,164.3           0,1.14,149              25      0 1.42       8
Source C  -.81,.102,158.9         1.61,.12,151.5          10.9    0 1.42       8
Paint     122.1,.308,190          116,-.04,178            17.5    0            1
          131,.21,181.85          119,-.066,178.9         18.7    .48          6
Beach B   -26.6,1.25,274.6        -37.5,.13,267.2         17      0            1
          31.8,1.01,255           43,.05,250              16.8    .34          1
Pressure  -65.19,.336,210.33      -69.5,.13,210           19      .34 .90      1
          -67.13,.48,214.66       -69.93,.175,210.33      29      .68          1
          -15,31,391              -34,.3,366              45      0            1
          -67,24,648              -82,.3,628              42      0            1
          140,27,606              125,.3,588              43      0            1
Skim      -.8,.062,158.83         2.2,.025,159.38          7      .68          1
          -1,.39,337              -4,.29,345.48            8      .34          7
          3,.081,161.8            0,.045,149               7.1    .25          8
```

### Versions, timing and limits

All final tests used the shared studio assembly `build/resume111/city.bin` with 82,923,520 unique triangles, 2,344,572 instances and 87 lamps. In `build/sea-r11/`, the frozen production executable is `final` (SHA-256 prefix `27e6298907f771fd`). The camera driver `lowSun` (`fb3519d1a733392a`) initialises the renderer at zero and updates the scene and renderer on each time change. Its only change to the GPU source is the diagnostic clay light. At 1.42 s the production and camera driver colour PNGs for 6 matched byte for byte (`c3b858d9d817c786`). The dry tests use `section` for colour and `dry9` for grey. These disable the seaCrossing call in a private copy of trace.cuh. Proxy exclusion, scene contents and lighting within each dry and wet pair stay fixed. No diagnostic changes affect film rendering.

Rock uses 1232 × 693 at 20 samples with denoising disabled. Theatre, Berth and Glint are crops of registered frames at 3840 × 2160. The diagnostic [grey](../../out/scratch/sea-r11/review/gray.log) used 7 samples and production [colour](../../out/scratch/sea-r11/review/day.log) used 13. The shared NVIDIA A40 traced 5, 6 and 7 in 14.242, 7.883 and 16.365 seconds respectively in colour. Concurrent GPU work can vary those times. Both kernels use 168 registers with 1512 and 1544 byte stacks. The earlier studio controls used `locked` at 9 samples and −.82 EV for normal clay, 18 samples and 0 EV for colour in the small views.

The shoal and C12 now show more irregular crossings at a low eye height. The vertical clay view over the shaded part of the shoal still has low contrast. A fine diagonal interference pattern remains across the western shelf in raking clay, including in the unfiltered Rock control. Denoising alone cannot account for that pattern. The red reflection breaks into short muted patches. The morning glints cover more of the distant water than in reference 5. The right of 7 has a softer and less intense return than the reference, and some bands remain offshore. The bow ridge now falls away along the planking. The two arms of the faster traders break at different distances but still show some repeated scallops. These discrete times leave continuous stability unverified.
