# Sky, air and exposure · round 1

The [comparison](../../out/scratch/sky-r1/pairs.png) puts the references on the left and the court study on the right. Rows show 1, 2, 7 and 8. This is an isolated light test. The town, boats, trees, lamps and smoke are absent. The result still needs a check with those sources, reflectors and occluders in place.

## What changed

- The [earliest light](../../out/scratch/sky-r1/baseline.png) left both sides of the temple nearly the same value. A [lower easterly sun](../../out/scratch/sky-r1/sun-b.png) revealed the figures and cut wedges of shade along the flank, but made the sea too dark. [Adding skylight](../../out/scratch/sky-r1/sun-c.png) brought back the blue horizon. [A more easterly trial](../../out/scratch/sky-r1/sun-d-check.png) left little sun on the south face of the crag.
- The [current morning](../../out/scratch/sky-r1/day-check.png) uses one direction, normalised (0.92, 0.709, 0.207), and one exposure for 1–6. The [sky](../../src/gpu/sky.cuh) integrates molecular and aerosol scattering through a spherical atmosphere. The additional marine layer uses exponential density with height. Reflections and primary rays see the same changing sky. Beyond the resolved waves, the eye height and curvature set the dip of the sea horizon. The [evening views](../../out/scratch/sky-r1/day-low.png) show the transition behind the islands, and the western afterglow over the hills and water.
- Five samples through a wind-sheared cloud layer at 1,850 m estimate optical depth and sun-facing edges. Secondary paths take a single sample near its middle. The illumination of individual clouds is approximate. They do not project moving shadows on land. The sun stays in clear sky. Dusk uses an analytic twilight gradient with no direct solar component.
- The [film response](../../src/gpu/grade.cuh) keeps strong colours within the display gamut by limiting the distance from neutral. A soft shoulder protects pale sunlit stone. The same curve serves all five lighting conditions. Exposure multipliers in temporal order are 2.08 at dawn, 0.93 in the morning, 0.86 at noon, 1.78 at golden hour and 3.33 at twilight. Clay uses morning light and a separate neutral response.

## Test setup and panels

All tests used the RTX A4500 on the development pod through `ops/remote`. For the [clay sheet](../../out/scratch/sky-r1/clay.png) and [colour sheet](../../out/scratch/sky-r1/day.png), the shared `build/acropolis-r1/scene` cache contains terrain, acropolis, temple and sculpture, 9,989,653 unique triangles and 255,011 placements. See its [inventory](../../out/scratch/acropolis-r1/labels.tsv) and [cameras](../../out/scratch/acropolis-r1/views.tsv). Sky, atmosphere and grading add no geometry labels. The first two studies used the earlier 9,241,969-triangle `build/coord-ballast/study.bin` cache with incomplete court and statuary. Compare patches of common surfaces when the geometry differs.

Both sheets run from 1 to 8 across rows, two per row. The colour sheet adds dawn and noon on the last row. Source size is 960 × 540, 16 samples, three indirect bounces, seed 42, 0 EV, centred 1/60 s shutter, time zero. In the slotted renderer, use `./build/render --load build/acropolis-r1/scene --shot all --w 960 --spp 16 --bounces 3 --out build/sky-r1/day` and add `--clay` with a separate output directory for inspection. For dawn use `--shot 1 --lighting 9 --pos -9,20,469 --target -12,14,184 --focus 160 --vfov 27.74 --aperture .0036607`. For noon use `--shot 2 --lighting 10`.

| Effect | Where to inspect |
| --- | --- |
| Aerial perspective and indirect skylight | 1 across the three ridges, 2 behind the flutes, 3 at the stair and shadow of the cliff |
| Directional sky and water response | 4 and 5 looking south, 6 looking west across the berth, 1 over open water |
| Warm airlight and curved sea horizon | 7 through the headlands, dawn from the ship approach |
| Moving cloud cover and dusk reflection | 8 over the western hill and its reflection, plus the time study below |
| Tone curve | 2 and noon on the gable, 8 on the unlit temple and crag |

### Whole images

[Colour statistics](../../out/scratch/sky-r1/day.txt) and [reference measurements](../ART_BIBLE.md#measured-targets) use display luma and HSV saturation. All ten tests reported 0.000% of pixels with all channels at or above 252. The [clay statistics](../../out/scratch/sky-r1/clay.txt) report zero saturation in all eight views.

| View | Luma ± SD | Reference | Saturation % | Reference % |
| --- | --- | --- | --- | --- |
| 1 | 101.04 ± 33.74 | 100.28 ± 47.12 | 44.87 | 40.60 |
| 2 | 146.32 ± 47.13 | 134.91 ± 54.62 | 38.43 | 42.85 |
| 3 | 126.39 ± 39.03 | 119.44 ± 60.45 | 39.40 | 43.84 |
| 4 | 139.99 ± 32.18 | 119.07 ± 53.37 | 41.59 | 36.25 |
| 5 | 133.54 ± 36.73 | 134.93 ± 52.71 | 38.98 | 30.86 |
| 6 | 136.06 ± 35.95 | 128.78 ± 61.25 | 54.76 | 33.16 |
| 7 | 109.04 ± 42.39 | 112.00 ± 53.61 | 35.30 | 40.11 |
| 8 | 81.10 ± 36.67 | 73.60 ± 39.09 | 38.98 | 31.69 |
| Dawn | 123.73 ± 46.42 | — | 25.76 | — |
| Noon | 141.66 ± 45.90 | — | 37.58 | — |

### Matched patches

Use `./build/analyze crop INPUT.png OUTPUT.png X Y WIDTH HEIGHT` at the indicated source sizes, followed by `./build/analyze stats`. The [target and baseline](../../out/scratch/sky-r1/patches-early.txt) and [current patches](../../out/scratch/sky-r1/patches-day.txt) are in display RGB. The previous sky and grade gave 65/95/139 in the open water and 140/186/225 in the upper sky by the temple. Approximate like-for-like patches of architecture can include adjacent surfaces because the projection and column spacing differ.

| Patch | Reference crop at 1672 × 941 | RGB | Test crop at 960 × 540 | RGB |
| --- | --- | --- | --- | --- |
| 1 sea | 932 710 350 220 | 35/70/106 | 535 407 201 126 | 35/68/104 |
| 1 ridge | 740 56 112 52 | 109/147/188 | 248 21 76 34 | 106/140/181 |
| 2 sky | 430 24 288 110 | 111/160/227 | 185 5 180 55 | 109/160/220 |
| 2 side | 274 436 213 172 | 124/85/65 | 208 297 162 105 | 162/124/110 |
| 2 front | 947 371 51 232 | 213/173/137 | 590 264 27 140 | 214/183/155 |
| 2 flags | 322 711 358 94 | 204/171/142 | 181 454 180 49 | 198/166/141 |
| 7 sky | 745 13 169 66 | 225/211/202 | 496 4 160 25 | 229/216/204 |
| 8 upper blue | 612 28 237 112 | 104/121/177 | 418 6 176 77 | 101/120/172 |
| 8 western glow | 120 263 93 38 | 221/154/143 | 8 138 95 40 | 193/138/151 |
| 8 reflected sky | 515 713 530 211 | 46/58/83 | 296 409 304 121 | 36/60/83 |

### Native pixels and movement

Use `--shot 1,2,7,8 --quality final --spp 16 --bounces 3` with the same cache. The [timings](../../out/scratch/sky-r1/native.log) include PNG. The batch took 14.518 s. [Native statistics](../../out/scratch/sky-r1/native.txt) report 0.000% all-channel highlight clipping for these frames.

| View | 3840 × 2160 crop and origin | Time |
| --- | --- | --- |
| 1 | [Bay](../../out/scratch/sky-r1/bay4.png) 804 × 505 at 2140,1630 | 4.035 s |
| 2 | [Gable](../../out/scratch/sky-r1/crest4.png) 1412 × 700 at 1840,70 | 4.135 s |
| 7 | [Island](../../out/scratch/sky-r1/even4.png) 1600 × 449 at 1500,0 | 2.745 s |
| 8 | [Glow](../../out/scratch/sky-r1/glow4.png) 1536 × 716 at 10,246 and [water](../../out/scratch/sky-r1/blue4.png) 1217 × 484 at 1183,1637 | 2.787 s |

The [motion study](../../out/scratch/sky-r1/motion.png) keeps camera 8 fixed. Rows are separate stills at 0, 1/30, 55.2 and 59.96667 s. Each column shows native 556 × 232 crops, left at 34,112 and right at 75,573 from 1536 × 864, 12 samples and three indirect bounces. The cloud shapes move slowly above the much faster reflections. Two renders at 55.2 s [matched byte for byte](../../out/scratch/sky-r1/motion.txt).

### Remaining checks

The 4K morning water patch measures 35.42/67.60/103.14, luma 63.32 ± 10.97 against 65.32 ± 19.72. Glints are sparse because the morning sun lies well outside the sea camera's reflected field. The temple flank remains lighter and less saturated than the target. The west cloud patch is darker and less peach, and the dusk water has less red before lamps are present. Repeat the checks with painted walls, vessels, planting, cloth, people, smoke and actual lamp paths before deciding on any further change.

## Round 2 · harbour and transmission

The team brought the seven-module port together with terrain, acropolis, temple, sculpture, harbour, ships and galleys. [Inventory](../../out/scratch/sky-r2/labels.tsv) and [cameras](../../out/scratch/sky-r2/views.tsv) describe the shared `build/coord-row/port.bin` cache. There are 14,689,861 unique triangles and 429,571 placements. The empty theatre cut, the potters’ plots, the market site, planting and the unlit waterfront are incomplete. All tests below used the default seed 42, time zero, a centred 1/60 s shutter and 0 EV unless specified.

### Cloth and foliage

A shadow ray entering 4.2 mm sailcloth hit its own rear face. The [light code](../../src/gpu/lighting.cuh) now takes the closest intersection along the short internal path. For sail, fabric, leaf or grass only, the ray can cross that face if the placement and material match, the winding points out and the surface opposes the entry normal. The maximum normal thicknesses are 11 mm, 16 mm and 3 mm for vegetation, with a grazing path limit set by a cosine of 0.085. The ordinary visibility test continues beyond that exit. The [integrator](../../src/render.cu) uses the same crossing when a diffuse bounce samples transmission. This approximates scattering in one layer. It does not trace multiple scattering inside the fibres.

Inspect the [clay](../../out/scratch/sky-r2/clay-cloth.png), [earlier colour](../../out/scratch/sky-r2/before-cloth.png) and [transmission change alone](../../out/scratch/sky-r2/layer-cloth.png). The first row shows views 1 and 4. The second shows `ships-canvas-face` and the reverse of the sail by the potters’ stair. Check the visible rope shadows, seams and edging. For the first three use `--shot 1,4,ships-canvas-face` and for the reverse use `--shot 4 --pos 102,10,173 --target 102,8,200 --vfov 30`. Set `--w 1440 --spp 8 --bounces 3` for both. Clay uses `--clay`. The shader contributes no placement labels.

### Reproducible layer test

The [clay probe](../../out/scratch/sky-r2/probe-clay.png), [earlier colour](../../out/scratch/sky-r2/probe-before.png) and [transmission test](../../out/scratch/sky-r2/probe-after.png) show the backlit side above the sunlit side. Read the upper image from right to left and the lower from left to right for sail, fabric, leaf and grass. The two large rows reverse which side the sheet builder generates first. Each card carries three narrow blockers above its sunward surface. From the top these are a second sheet in the same placement, another sheet in a separate placement and an opaque strip of wood. Both sheets have just 1.5 mm of clearance. The short row at the bottom of each image contains 90 mm solids. All three bars stay visible on the backlit side after light enters the unobstructed cloth. The [front image hashes](../../out/scratch/sky-r2/front.txt) matched exactly before any atmospheric or grade revisions.

For this isolated test only, send the C++ below on standard input to `flock build/build.lock g++ -std=c++20 -O2 -Isrc -x c++ - -x none build/CMakeFiles/render.dir/src/world/geom.cpp.o build/libscene.a -o build/sky-r2/probe` through `ops/remote` after building the main target and creating `build/sky-r2`. Run `build/sky-r2/probe` once. Use `./build/render --load build/sky-r2/test.bin --shot back,front --w 1040 --spp 8 --bounces 0 --out build/sky-r2/cards` in a slotted call. For the neutral test, add `--clay` and change the output directory. The probe has 20 placements and 432 triangles, with no connection to the city cache.

```cpp
#include "geom.hpp"
#include <array>
using namespace polis;
int main(){
    Scene s;
    V3 n=normalize(V3(.92f,0,.207f));
    V3 right(n.z,0,-n.x);
    V3 origin(0,5,0);
    auto point=[&](float x,float y,float z){return origin+x*right+V3(0,y,0)+z*n;};
    auto sheet=[&](Mesh& mesh,float x,float y,float z,float w,float h,float gauge,Mat m,int facing){
        auto a=point(x-w*facing,y-h,z), b=point(x+w*facing,y-h,z);
        auto c=point(x-w*facing,y+h,z), d=point(x+w*facing,y+h,z);
        geo::sheet(mesh,2,2,{a,b,c,d},gauge,m);
    };
    std::array<Mat,4> mats={SAIL,FABRIC,LEAF,GRASS};
    float gauges[]={.0042f,.014f,.0014f,.0008f};
    for(int i=0;i<4;++i){
        float x=-3+2*i, t=gauges[i]; Mat m=mats[i];
        for(int side:{1,-1}){
            float y=side*1.03f;
            Mesh carrier, other;
            // Both rest sheets occupy [-t,0]. Swap which face was generated first.
            sheet(carrier,x,y,side==1?0:-t,.9f,.87f,t,m,side);
            sheet(carrier,x,y+.30f,t+.0015f,.78f,.098f,t,m,1);
            sheet(other,x,y,t+.0015f,.78f,.098f,t,m,1);
            sheet(other,x,y-.169f,.26f,.78f,.082f,.02f,WOOD,1);
            s.place(s.addMesh("probe.sheet",std::move(carrier)));
            s.place(s.addMesh("probe.blocker",std::move(other)));
        }
        Mesh thick;
        sheet(thick,x,-2.14f,0,.9f,.12f,.09f,m,1);
        s.place(s.addMesh("probe.thick",std::move(thick)));
    }
    for(int side:{1,-1}){
        Camera c;c.eye=point(0,-.14f,side*8.f); c.target=point(0,-.14f,0);
        c.vfov=33;c.lighting=1;c.focus=8;c.aperture=0;
        s.addCamera(side>0?"front":"back",c);
    }
    s.build(0,1.f/60);
    s.save("build/sky-r2/test.bin");
}
```

### Air, light and film response

The [first port pass](../../out/scratch/sky-r2/before-day.png) kept a hard join between the warm sky and blue haze over the sea. [Adding marine scattering](../../out/scratch/sky-r2/scatter-sky.png) softened that boundary but left dark flat spots under the clouds. The [next pass](../../out/scratch/sky-r2/puff-sky.png) added rounded cells. Smaller fragments still showed the sampling intervals. The [brighter sky trial](../../out/scratch/sky-r2/veil-day.png) gave more light to the berth but also weakened the warm colour of the temple flags, dropping their saturation to 26.41% against 31.36% in the reference.

The revised [atmosphere](../../src/gpu/sky.cuh) confines the extra pale daylight to the lower sky. At sunset, a broad lobe around the west sun warms the distant hills, the clear sky and the water. The horizon uses an effective Earth radius of 7,410 km for refraction and blends the surface into the air along the longest sightlines. Individual waves give way to a gust pattern beyond the resolved mesh detail. Neither the exposure nor the sun direction changed.

The marine cloud base is now 1,720 m. View rays take 32 stratified samples through a 336 m layer in daylight and a shallower 194 m layer at twilight. A low-discrepancy shift per camera sample removes the [earlier horizontal ripples](../../out/scratch/sky-r2/before-strata.png) visible in the [morning tufts](../../out/scratch/sky-r2/native-wisp.png). Turbulence deforms the cells, and three short paths towards the sun estimate extinction at each occupied sample. At twilight the low residual glow colours their western edges. Ice strands cross the sky faster at 7,280 m. This model still approximates indirect illumination. Secondary rays use a single marine density sample and omit the high strands. The cloud banks do not cast ground shadows.

The [grade](../../src/gpu/grade.cuh) rolls off the most saturated colours towards the neutral axis at the same linear luma. It starts when the channel range exceeds 85.5% of the peak channel, with a floor of 0.05 on that denominator. Before the cloud sampling revision I compared the [atmosphere alone](../../out/scratch/sky-r2/aerosolcrop.txt) with the [roll-off trial](../../out/scratch/sky-r2/thickcrop.txt) on all six morning views. Shallow water saturation changed from 77.20% to 69.73%, open bay from 65.92% to 65.28%. The temple front and sky patches were unchanged.

### Integrated checks

Render the neutral pass first and use a separate directory for colour. Both use `--load build/coord-row/port.bin --w 1440 --spp 8 --bounces 3` on the development A4500. The dawn approach and noon temple use the same overrides given for round 1. Pair the reference on the left with the test on the right in [views 1–4](../../out/scratch/sky-r2/final-paired-A.png) and [views 5–8](../../out/scratch/sky-r2/final-paired-B.png). The isolated study uses `--load build/ships-r1/transmit-a.bin` with an earlier sail shape and a different set of buildings, 10,724,311 triangles and 364,803 placements.

| Views, read across rows | Neutral | Colour |
| --- | --- | --- |
| 1–8 | [Clay](../../out/scratch/sky-r2/clay2-day.png) | [Port](../../out/scratch/sky-r2/final-day.png) |
| Dawn, noon | [Clay](../../out/scratch/sky-r2/clay2-hours.png) | [Light studies](../../out/scratch/sky-r2/final-hours.png) |
| 1, 4, canvas, reverse | [Clay](../../out/scratch/sky-r2/clay2-cloth.png) | [Sails](../../out/scratch/sky-r2/final-cloth.png) |
| Same four, earlier vessels | [Clay](../../out/scratch/sky-r2/clay2-isolated.png) | [Isolated sails](../../out/scratch/sky-r2/final-isolated.png) |

The [neutral frames](../../out/scratch/sky-r2/clay2.txt) all report 0.00% saturation. The [current colour frames](../../out/scratch/sky-r2/final.txt) all report 0.000% of pixels with all channels at least 252. The table compares [references](../../out/scratch/sky-r2/ref.txt), the [previous shaders](../../out/scratch/sky-r2/before.txt) and this pass. Each luma value is the average of the display values. S is mean HSV saturation in percent.

| View | Ref luma | Earlier | Current ± SD | Ref S | Earlier | Current |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 100.28 | 101.30 | 104.44 ± 38.42 | 40.60 | 43.03 | 41.39 |
| 2 | 134.91 | 144.29 | 149.16 ± 49.36 | 42.85 | 38.80 | 36.40 |
| 3 | 119.44 | 126.02 | 128.10 ± 40.84 | 43.84 | 38.34 | 37.26 |
| 4 | 119.07 | 137.85 | 144.31 ± 41.19 | 36.25 | 40.70 | 37.51 |
| 5 | 134.93 | 133.31 | 137.11 ± 41.21 | 30.86 | 38.81 | 36.92 |
| 6 | 128.78 | 117.76 | 126.66 ± 63.58 | 33.16 | 48.43 | 43.04 |
| 7 | 112.00 | 109.87 | 113.93 ± 44.37 | 40.11 | 35.79 | 34.24 |
| 8 | 73.60 | 72.73 | 72.23 ± 40.07 | 31.69 | 40.02 | 40.23 |
| Dawn | — | — | 123.83 ± 48.15 | — | — | 25.83 |
| Noon | — | — | 144.56 ± 47.77 | — | — | 35.44 |

### Matched areas

These are mean display RGB values, rounded. The boxes give left, top, width and height in pixels. They match subjects approximately across different projections and extents of foreground occlusion. Full distributions are in the [reference](../../out/scratch/sky-r2/refcrop.txt), [earlier](../../out/scratch/sky-r2/beforecrop.txt) and [current](../../out/scratch/sky-r2/finalcrop.txt) crop reports.

| Area | Ref 1672 × 941 | Port 1440 × 810 | Ref RGB | Earlier RGB | Current RGB |
| --- | --- | --- | --- | --- | --- |
| 1 bay | 932 710 350 220 | 803 611 300 188 | 35/70/106 | 35/68/104 | 37/69/105 |
| 1 ridge | 740 56 112 52 | 372 32 110 51 | 109/147/188 | 110/142/183 | 111/143/183 |
| 1 sail | 386 627 140 83 | 351 514 125 76 | 144/120/102 | 167/142/121 | 171/148/133 |
| 2 sky | 430 24 288 110 | 278 8 270 82 | 111/160/227 | 109/160/220 | 114/162/221 |
| 2 front | 947 371 51 232 | 885 396 40 210 | 213/173/137 | 212/182/153 | 214/184/156 |
| 2 paving | 322 711 358 94 | 271 680 270 74 | 204/171/142 | 194/162/136 | 195/162/137 |
| 3 sky | 920 10 102 77 | 300 31 110 112 | 120/170/240 | 95/141/208 | 95/141/208 |
| 4 sail | 1220 362 68 41 | 1044 262 50 45 | 197/180/169 | 86/78/93 | 145/118/112 |
| 5 water | 1326 132 140 80 | 840 167 106 43 | 104/137/185 | 83/127/176 | 91/132/182 |
| 6 sky | 33 53 180 135 | 20 24 170 151 | 162/200/252 | 118/168/222 | 150/190/233 |
| 6 furl | 536 106 128 47 | 460 101 91 43 | 139/121/108 | 174/148/118 | 177/151/121 |
| 6 hull | 200 513 217 144 | 251 417 140 139 | 67/57/52 | 68/45/43 | 68/46/44 |
| 6 water | 11 551 80 185 | 15 540 104 174 | 82/130/172 | 43/117/148 | 58/123/153 |
| 6 shallows | 341 792 256 92 | 373 698 314 87 | 39/86/84 | 18/81/83 | 25/80/83 |
| 6 quay | 1048 545 131 85 | 1041 450 170 57 | 185/171/163 | 177/143/119 | 178/143/120 |
| 6 jar | 1478 550 97 91 | 1188 567 200 95 | 205/153/128 | 154/89/54 | 154/91/57 |
| 7 sky | 962 22 150 52 | 825 3 145 27 | 233/214/201 | 234/220/204 | 237/222/204 |
| 7 horizon | 1398 98 100 69 | 1287 51 124 38 | 208/180/155 | 175/166/179 | 218/190/172 |
| 8 blue | 612 28 237 112 | 600 13 249 81 | 104/121/177 | 101/119/171 | 101/119/171 |
| 8 water | 515 713 530 211 | 445 612 458 170 | 46/58/83 | 36/61/86 | 36/61/86 |
| 8 west | 120 263 93 38 | 129 271 107 40 | 221/154/143 | 224/167/151 | 224/160/149 |

### Native sampling and motion

I ran `./build/render --load build/coord-row/port.bin --quality final --spp 16 --bounces 3 --shot 1,2,3,4,5,6,7,8 --out build/sky-r2/native`. The [timing log](../../out/scratch/sky-r2/native.log) covers 33.054 s including loading and PNG encoding on this partial city. The [eight 4K frames](../../out/scratch/sky-r2/native.txt) report 0.000% three-channel white clipping. The [native crops](../../out/scratch/sky-r2/nativecrop.txt) below show unscaled pixels.

| View | Area | Left, top, width, height | Frame including PNG |
| --- | --- | --- | --- |
| 1 | [Open bay](../../out/scratch/sky-r2/native-bay.png) | 2140 1630 804 505 | 5.497 s |
| 2 | [High ice and lower cloud deck](../../out/scratch/sky-r2/native-deck.png) | 0 0 1650 660 | 4.647 s |
| 3 | [Ice strands above the lower cloud](../../out/scratch/sky-r2/native-wisp.png) | 860 144 1220 716 | 3.402 s |
| 4 | [Sail through backlight](../../out/scratch/sky-r2/native-sail.png) | 2640 566 468 421 | 2.738 s |
| 5 | [Headland through marine air](../../out/scratch/sky-r2/native-coast.png) | 2200 168 1016 488 | 2.349 s |
| 6 | [Dark hull and shallow water](../../out/scratch/sky-r2/native-jade.png) | 0 1000 1360 850 | 5.994 s |
| 7 | [Horizon and glow](../../out/scratch/sky-r2/native-warm.png) | 2290 0 1550 640 | 3.085 s |
| 8 | [Cloud relief over the ridge](../../out/scratch/sky-r2/native-peach.png) | 280 246 1536 716 | 4.357 s |

The [motion comparison](../../out/scratch/sky-r2/motion.png) uses separate stills from the same cache and fixed camera at `--shot 8 --w 1536 --spp 12 --bounces 3`. Read down the rows for `--time` values 0, 0.03333333, 55.2 and 59.96667 s. Each crop is 650 × 232. The left column begins at 245,103 and the right at 75,573. The water changes faster than the clouds. Repeating 55.2 s [matched exactly](../../out/scratch/sky-r2/motion.txt).

### Limits of this comparison

The gold horizon now gains 46 display levels of red over blue on the right, against 53 in the target. Its water still lacks a bright strip of reflected sun. The open bay remains lower in contrast than the reference. The backlit sail in view 4 is warmer and much brighter than the previous blue shadow but still darker than the target. The temple is too light overall, and the high sky in 3 is darker than in the reference. The berth sky measures 35.72% saturation against 35.53% in the target. The quay and jar patches remain more saturated at 33.69% and 61.79% against 12.69% and 38.25%. Recheck those surfaces, the town shadows and reflected lamp light as the scene fills in.
