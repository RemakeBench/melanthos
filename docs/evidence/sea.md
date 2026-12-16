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
