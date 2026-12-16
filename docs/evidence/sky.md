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

## Round 3 · lighting across the full city

The [clay inspection](../../out/scratch/sky-r3/clay.png) and [colour sheet](../../out/scratch/sky-r3/day.png) use the same eight cameras, read across in pairs. Compare [views 1–4](../../out/scratch/sky-r3/day-pairs-a.png) and [views 5–8](../../out/scratch/sky-r3/day-pairs-b.png) with the corresponding references on the left. I used the effects cache `build/effects-r1/city2.bin` on the development RTX A4500, with [19 modules](../../out/scratch/effects-r1/build.log), [labels](../../out/scratch/effects-r1/labels.tsv), lights, smoke and moving actors. The probe below takes the current lens definitions from the director's source, so lens edits work independently of the scene cache. [Clay camera log](../../out/scratch/sky-r3/clay.log) and [colour camera log](../../out/scratch/sky-r3/day.log) record the inputs. These are 1440 × 810, 6 samples for clay at −0.8 EV, then 14 in colour at 0 EV. Both use three indirect bounces. The final comparison used one frozen executable including the geometric wave work then in progress.

### Panel map and source state

The final lighting, grade and secondary-sea code are in `0635dfb`. Each study uses the same 19-module effects cache at time zero except the individual camera-clock samples. All use the default denoiser, seed 42, three bounces, centred 1/60 s shutter, 0 EV in colour and −0.8 EV in clay except the explicit meter trial. File stems below are under `out/scratch/sky-r3`. Camera logs have the same stem as their source panel. Crops and paired sheets inherit the render settings of the source.

| Panel stems | Width × height, samples | Lighting and camera | Water |
| --- | --- | --- | --- |
| neutral, initial | 1024 × 576, 4 clay then 1088 × 612, 9 colour | Round 2 sky with effects from `b0253b2`, first registration | Round 2 flat surface with optical waves |
| se, east, meter and their zooms | 1088 × 612, 9 | Southeast trials before the framing changes to 1 and 7 | Round 2 optical waves |
| east-cut | 880 × 495, 9 | Earlier edit positions | Round 2 optical waves |
| bank, flat, refl, hull, prow, time0, time1 | 1088 × 612, 9 | Updated margins on 1 and 7, denser dusk cloud. Reflected bounce enabled for refl and time0 | Round 2 optical waves |
| high, high-zoom, high-pairs, slope | 1088 × 612, 9 or 1328 × 747, 6 clay for terrain | Higher sun, before the two EV trims | First round 3 geometric swell with bow and stern ridges |
| mask, maskcompare, shift, ev | 1328 × 747, 6 clay for mask. 1088 × 612, 9 for shift | Terrain attenuation trial and separate exposure trims | Geometric swell during blade-contact changes. The exposure comparison also spans water builds |
| ridge, ridge-zoom, ridge-pairs, ridge-cut | 1088 × 612, 9 or 880 × 495, 9 at the cuts | Inland haze trial | Round 3 push with geometric blade lips |
| clay, clay-cut, day, day-pairs-a, day-pairs-b, cuts, cuts-zoom, native and all native crops | 1440 × 810 stills or 1024 × 576 edit samples, 6 clay and 14 colour. 3840 × 2160 native, 16 colour | Final lighting `0635dfb`, registered lenses, time and pose as logged | Round 3 push with geometric blade lips, before subsequent shortwave curl, filament and shoal-light changes |

The final five sets use `build/sky-r3/locked`, linked at 05:56:26 Pacific on 16 December. The source commit records the lighting work independently of the concurrent wave experiments. Use the sea artist's later comparison for the subsequent wave changes.

### Lighting studies

- [Inspection](../../out/scratch/sky-r3/neutral.png) and [first colour](../../out/scratch/sky-r3/initial.png) showed the lane deep in shade and the crag tinted blue. [Turning the sun south](../../out/scratch/sky-r3/se.png) gave the cliff and lane more light but left the sky above the clothesline pale. [Lowering the sun](../../out/scratch/sky-r3/east.png) and [metering the shade](../../out/scratch/sky-r3/meter.png) restored some blue. The [higher sun](../../out/scratch/sky-r3/high.png) kept the stronger shadow across the workshop and brought the market pavement up in value. In the [exposure pair](../../out/scratch/sky-r3/ev.png) the second column tests −0.16 EV at the marble court and +0.06 EV at the quay. The final [ridge study](../../out/scratch/sky-r3/ridge-pairs.png) separates the near houses from more humid air in the hills. I then extended the same optical length adjustment to the unresolved sea to soften the distant dark band in view 5.
- Views 1–6 use a single normalised sun direction (0.712, 0.945, 0.342), about 50° above the horizon, with common direct and diffuse radiance. The [grade](../../src/gpu/grade.cuh) uses the two meter trims above and opens the shaded range by up to 0.25 EV for the market and 1.18 EV for the workshop. The additional exposure falls to half its value at metered linear luma 0.384, then tapers towards zero on sunlit surfaces. All six share the same toe and shoulder. Clay remains a neutral morning inspection.
- Golden hour now uses direction (−0.325, 0.285, 0.95) with a narrower forward scattering peak. Blue hour has no direct sun. The warm horizon, wider southwest return from high cloud, cooler medium over the hills and reflected lamps are separate contributors. In the [cloud and air model](../../src/gpu/sky.cuh) the lower deck has a sharper base and a more broken edge with a finer erosion octave. The twilight layer is denser and 142 m thick. Both primary rays and sea reflections see a varying boundary layer with the same drift.
- A [terrain trial](../../out/scratch/sky-r3/maskcompare.png) attenuated direct sun using the projected geometric normal divided by the smooth cosine and a cubic easing function. This exposed extra facets in the lower panel, especially on the right side. I retained the upper panel's shader and the full geometric shadow test. Some triangle edges remain at grazing light. [Four views before](../../out/scratch/sky-r3/slope.png) and [after](../../out/scratch/sky-r3/mask.png) use 1328 × 747 clay with six samples.

### Secondary reflection test

A secondary path that reaches the sea now mixes underwater scatter and reflected sky using the geometric wave normal and dielectric Fresnel weight. The primary path still handles sun, foam and fine waves. The [hull](../../out/scratch/sky-r3/hull.png) and [bow](../../out/scratch/sky-r3/prow.png) compare the constant subsurface return with the added sky. Against [the earlier response](../../out/scratch/sky-r3/flat.txt), [the change](../../out/scratch/sky-r3/refl.txt) adds 0.63, 0.08, 0.60, 0.31 and 0.65 display luma to views 1, 5, 6, 7 and 8. At 1088 × 612, nine samples and three bounces, summed GPU frame time for those five views went from [4.758 s](../../out/scratch/sky-r3/time1-time.log) to [4.770 s](../../out/scratch/sky-r3/time0-time.log) on a repeat. This comparison preceded geometric waves. It measures the cost of the bounce alone on that build.

### Frame and surface readings

Mean and median luma are display values on 0–255. Saturation is mean HSV S in percent. Reports for the [earlier assembly](../../out/scratch/sky-r3/initial.txt) and [final lighting study](../../out/scratch/sky-r3/day.txt) include the histograms. The earlier renders use 1088 × 612 at nine samples, 0 EV and slightly different framing in 1 and 7. The comparison also includes changes in wave geometry. Each final colour frame reports 0.000% of pixels with all channels at least 252.

| View | Reference luma | Earlier luma | Current luma ± sd | Median ref / current | Saturation ref / current |
| --- | --- | --- | --- | --- | --- |
| 1 | 100.28 | 91.25 | 99.20 ± 43.14 | 91 / 86 | 40.60 / 40.71 |
| 2 | 134.91 | 142.14 | 136.75 ± 50.08 | 148 / 151 | 42.85 / 39.28 |
| 3 | 119.44 | 97.25 | 117.75 ± 56.71 | 118 / 122 | 43.84 / 41.39 |
| 4 | 119.07 | 83.25 | 122.56 ± 60.77 | 117 / 120 | 36.25 / 44.87 |
| 5 | 134.93 | 129.33 | 139.49 ± 54.15 | 144 / 159 | 30.86 / 33.81 |
| 6 | 128.78 | 128.05 | 127.01 ± 59.70 | 140 / 142 | 33.16 / 38.53 |
| 7 | 112.00 | 102.66 | 109.80 ± 63.26 | 104 / 94 | 40.11 / 27.88 |
| 8 | 73.60 | 65.98 | 77.21 ± 33.99 | 67 / 69 | 31.69 / 36.30 |

The table below gives approximate subject matches in mean RGB, rounded. Reference boxes are at 1672 × 941. Render boxes use 1088 × 612 coordinates. For 1440 × 810 multiply each component by 1440/1088 and round to the nearest integer. Each box lists left, top, width, height. See the full [reference](../../out/scratch/sky-r3/refcrop.txt), [earlier](../../out/scratch/sky-r3/initialcrop.txt) and [current](../../out/scratch/sky-r3/daycrop.txt) reports.

| Area | Ref box | Render box | Ref RGB | Earlier RGB | Current RGB |
| --- | --- | --- | --- | --- | --- |
| 1 crag | 1190 105 224 143 | 803 65 133 81 | 116/105/94 | 68/81/101 | 99/93/101 |
| 1 town | 544 209 491 163 | 349 174 327 120 | 123/110/100 | 122/105/111 | 136/106/95 |
| 2 sky | 430 24 288 110 | 283 20 166 84 | 111/160/227 | 123/172/226 | 106/156/218 |
| 2 flank | 274 436 213 172 | 236 228 194 185 | 124/85/65 | 149/117/110 | 165/125/109 |
| 3 sky | 920 10 102 77 | 314 36 204 114 | 120/170/240 | 99/144/209 | 120/160/218 |
| 3 cliff | 1033 148 197 133 | 624 127 148 116 | 149/132/114 | 59/61/72 | 96/83/81 |
| 4 sail | 1220 362 68 41 | 777 193 36 39 | 197/180/169 | 123/115/126 | 166/160/167 |
| 4 jars | 11 545 178 191 | 27 454 169 104 | 148/109/89 | 80/53/46 | 148/107/79 |
| 4 shop | 179 223 109 198 | 29 167 123 188 | 36/26/17 | 16/13/17 | 37/18/13 |
| 5 stands | 152 418 235 188 | 103 358 192 125 | 190/162/141 | 149/128/116 | 176/150/125 |
| 6 hull | 200 513 217 144 | 216 331 145 116 | 67/57/52 | 59/44/44 | 50/43/48 |
| 6 quay | 1048 545 131 85 | 698 328 112 61 | 185/171/163 | 163/141/135 | 172/151/139 |
| 7 water | 601 141 287 88 | 419 100 274 70 | 132/137/153 | 118/138/164 | 160/158/171 |
| 7 wall | 672 584 248 119 | 329 410 179 90 | 96/77/60 | 123/89/65 | 104/77/63 |
| 8 waterfront | 456 397 483 132 | 205 214 473 109 | 75/64/65 | 49/49/65 | 78/69/75 |
| 8 sky | 612 28 237 112 | 465 28 176 84 | 104/121/177 | 109/122/174 | 109/122/173 |
| 8 bow | 33 738 165 93 | 42 480 134 91 | 43/32/31 | 23/23/30 | 38/30/31 |

Areas differ in geometry and coverage. More sun strikes the temple flank than in the reference, and more shadow falls on the cliff behind the market. The underside of the hull remains dark. A larger fraction of the golden hour view is pale water, reducing the whole frame's saturation. The red and ochre surfaces of the lane remain stronger than the reference. I kept a common sun direction across these morning views.

### Lighting at the cuts

Read the [clay sheet](../../out/scratch/sky-r3/clay-cut.png) and [colour sheet](../../out/scratch/sky-r3/cuts.png) across four at a time. The [camera log](../../out/scratch/sky-r3/cuts.log) identifies all 22 individual stills sampled from the tracks at 1024 × 576. The [frame readings](../../out/scratch/sky-r3/cuts.txt) show no three-channel highlight clipping at the reported precision. Keep the external exposure at zero for these tracks.

| Samples | Light | Inspection |
| --- | --- | --- |
| 0, 215 | 9 dawn | Warmer eastern ridges and gold transmission through the merchant sail |
| 216, 310, 431 | 6 morning | Cool berth shadows, rowers on the water, sunlit cargo |
| 432, 503, 504, 575 | 4 morning | Interior jar lip, handles, plank and orange wall, then a blue sky above the laundry |
| 576, 648, 719, 864, 1042, 1295 | 10 high noon | Cloth shadow, bright square, seats, marble steps and bronze bowl |
| 1296, 1583 | 7 gold | Raking light on walls and glints on the right |
| 1584, 1655, 1656, 1728, 1799 | 8 twilight | Backlit rigging, peach low clouds and reflected lamps below the ridge |

[Closer views of two edits](../../out/scratch/sky-r3/cuts-zoom.png) show 431 to 432 above and 1655 to 1656 below. Mean luma drops from 117.67 to 91.14 at the potter's shop and remains 91.33 by 503. The mast silhouetted against open sky at 1655 measures 152.86 across the frame. The cut down to the water measures 77.64, then holds within 0.3 luma to 1799.

### 4K light checks

These [eight frames](../../out/scratch/sky-r3/native.png) used 3840 × 2160, 16 samples per pixel, three bounces and 0 EV. The [camera log](../../out/scratch/sky-r3/native.log), [frame measurements](../../out/scratch/sky-r3/native.txt), [crop measurements](../../out/scratch/sky-r3/nativecrop.txt) and [timings](../../out/scratch/sky-r3/native-time.log) refer to the frozen build with SHA-256 `91ab2b8ac2f5dffe8a8de9731a5e53f4810fd4ef94194600c07511b5e41a93bd`. The GPU was shared, so times include scheduling variability. Each full frame and crop reports 0.000% at the three-channel highlight threshold. Each row links to native, unscaled pixels.

| View | Crop | Left, top, width, height | Whole frame luma | GPU frame seconds |
| --- | --- | --- | --- | --- |
| 1 | [Morning land layers](../../out/scratch/sky-r3/native-ridge.png) | 792 0 1380 384 | 98.41 | 26.646 |
| 2 | [Gable shade and paint](../../out/scratch/sky-r3/native-gable.png) | 1686 12 1314 612 | 136.13 | 16.422 |
| 3 | [Two cloud levels and crag](../../out/scratch/sky-r3/native-cloud.png) | 1032 12 1536 744 | 117.12 | 23.050 |
| 4 | [Both sails and smoke](../../out/scratch/sky-r3/native-sails.png) | 2260 456 1030 504 | 121.88 | 19.389 |
| 5 | [Island against the horizon](../../out/scratch/sky-r3/native-island.png) | 2060 24 1380 446 | 138.99 | 21.911 |
| 6 | [Hull seams and waterline](../../out/scratch/sky-r3/native-hull.png) | 104 910 1420 910 | 126.67 | 10.281 |
| 7 | [Sun glints and leaves](../../out/scratch/sky-r3/native-gold.png) | 2300 144 1480 894 | 109.06 | 33.777 |
| 8 | [Cloud bank over the ridge](../../out/scratch/sky-r3/native-sky.png) and [lamps along the quay](../../out/scratch/sky-r3/native-quay.png) | 286 0 1460 670 and 1520 716 1310 644 | 76.90 | 28.717 |

[Smaller boxes](../../out/scratch/sky-r3/extras.txt) exclude the surrounding water from the sail readings. At native resolution the closer sail in 4 measures RGB 187/162/152 at 2813 712 70 80, the farther sail 184/165/170 at 2723 567 48 36. The reference sail reads 197/180/169. The right glints in 7 reach 229/209/176 at 3458 810 125 140. In the 1024 × 576 sample at 432, the small rim area 475 239 52 9 spans luma 106–160 between the 5th and 75th percentiles. In the native hull crop, the angular teal marks just above the waterline come from the algae geometry in [ships.cpp](../../src/world/ships.cpp).

### Reproducing camera tests

This C++20 probe takes one output row per still from standard input. It loads the city once and does a full scene time update for each isolated film sample. The last input column selects an optional lighting override. Zero keeps the registered preset. The renderer uses the default seed 42, denoiser and film shutter. A camera log records the preset before clay forces morning light.

```cpp
#include "render.hpp"
#include "image.hpp"
#include "cameras.hpp"
#include <iostream>
#include <iomanip>
using namespace polis;
int main(int argc,char** argv) {
    Scene city=Scene::load(argv[1]), shots;
    addCameras(shots);
    city.update(0,FILM_SHUTTER);
    Renderer renderer(city);
    std::string path,name;
    RenderOptions o;
    o.bounces=3;
    int light;
    while(std::cin>>path>>name>>o.w>>o.spp>>o.clay>>o.exposure>>light) {
        o.h=o.w*9/16;
        bool moving=name.starts_with("f");
        int frame=moving?std::stoi(name.substr(1)):0;
        float t=float(frame)/FILM_FPS;
        if(city.time!=t) {
            city.update(t,FILM_SHUTTER);
            renderer.update(city);
        }
        const Camera* c=shots.findCamera(name);
        if(!c) c=city.findCamera(name);
        if(!moving && !c) return 1;
        Camera v=moving?sampleFilm(frame):*c;
        if(light) v.lighting=light;
        std::cout<<std::setprecision(9)<<path<<" "<<name<<" "<<t<<" "<<o.w<<" "<<o.spp<<" "<<o.clay<<" "<<o.exposure<<" "<<v.lighting<<" ";
        for(auto p:{v.eye,v.target,v.velocity,v.targetVelocity}) std::cout<<p.x<<","<<p.y<<","<<p.z<<" ";
        std::cout<<v.vfov<<" "<<v.focus<<" "<<v.aperture<<std::endl;
        writePNG(path,Image{o.w,o.h,renderer.render(v,o)});
    }
}
```

Save it as `build/sky-r3/check.cpp` on the development pod. Run the following with `ops/remote` in one slot. The examples give one numbered light study, the first clay camera and the two sides of the jar edit.

```sh
flock build/build.lock cmake --build build -j10
flock build/build.lock g++ -O2 -std=c++20 -Isrc build/sky-r3/check.cpp build/libpipeline.a build/libscene.a build/libimages.a -L/usr/local/cuda/lib64 -lcudart -o build/sky-r3/locked
mkdir -p build/sky-r3/recheck
build/sky-r3/locked build/effects-r1/city2.bin <<"EOF"
build/sky-r3/recheck/clay1.png 1 1440 6 1 -0.8 0
build/sky-r3/recheck/day1.png 1 1440 14 0 0 0
build/sky-r3/recheck/f431.png f431 1024 14 0 0 0
build/sky-r3/recheck/f432.png f432 1024 14 0 0 0
EOF
./build/analyze stats build/sky-r3/recheck/*.png
```

Use names 1 to 8 or a single frame number prefixed with `f` as shown. For native checks use width 3840 and 16 samples. The final lens logs include eye, target, both velocities, vertical angle of view, focus distance and aperture. Newer changes to geometry, wave simulation or lens paths can change the measurements.
