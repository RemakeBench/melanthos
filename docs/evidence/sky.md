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

## Round 4 · the painted order, potters’ stair and western wall

The lighting snapshot is `508275e`. The [registered lenses](../../src/world/cameras.cpp) at `9f99b2e` include Stage D1 and Hill E9. Every morning frame, including views 1–6, now uses the same [direction](../../src/gpu/daylight.hpp), normalised (0.884, 1, 0.334). This is about 47° above the horizon and 21° south of east. The sunrise, noon and evening samples use the other [sky presets](../../src/gpu/sky.cuh). The [grade](../../src/gpu/grade.cuh) adjusts exposure, contrast and white balance by setup. It uses linear radiance, with the same curve for the entire image. Clay always uses morning illumination and the neutral response. The sun spans about 0.53°.

### Light choices and compromises

All sheets here are in [sky-r4](../../out/scratch/sky-r4/). The trial assembly uses the [round 3 planting cache](../../out/scratch/vegetation-r3/survey.txt) with both revised lenses supplied explicitly. Start with [baseline clay](../../out/scratch/sky-r4/base-c.png) and [colour](../../out/scratch/sky-r4/base.png). Read [the camera records](../../out/scratch/sky-r4/base.log) for the order in each pass. A 960 × 540 colour trial uses seven samples and zero added exposure. The clay baseline uses 832 × 468 at four samples and −0.8 EV.

- [Low](../../out/scratch/sky-r4/low.png) threw long shadows across the stalls and opened the temple corner but made the near bow too yellow. [West](../../out/scratch/sky-r4/west.png) put sunlight on more of the red wall and a reflection to the left of the stage. It also brought the sun close to the temple viewing axis and flattened the flutes. Turning the evening sun far enough west to hit the outer wall directly lost the bright water on the return.
- [Middle](../../out/scratch/sky-r4/middle.png), [angled](../../out/scratch/sky-r4/angled.png), [east](../../out/scratch/sky-r4/east.png) and [tack](../../out/scratch/sky-r4/tack.png) bracket the fall of the shadow across the quay and market. [Spar](../../out/scratch/sky-r4/spar.png) and [flax](../../out/scratch/sky-r4/flax.png) use the same warm evening. Flax brings the stair closer to neutral and increases separation in the hull and blue hour. [Spar](../../out/scratch/sky-r4/spar-shade.txt) gave 25,632 transitions between the tree and the sun in the stair survey, [flax](../../out/scratch/sky-r4/flax-shade.txt) gave 26,953. Both use the same old cache. The [coarse survey](../../out/scratch/sky-r4/sweep.txt) sampled sun directions (X, 1, Z) and counted intersections every 60 mm at 0.24 s.
- For the final evening the solar centre is (−0.412, 0.398, 0.911), normalised. A broad amber contribution from the western sky reaches the outward faces of the tower. It is diffuse fill. The direct beam still comes from one direction and strikes the nearby roofs. The water and air both see that sun. The added return from submerged light in secondary rays is an approximation to green and blue scatter. No change to the wave geometry, lamps or smoke here.
- Daylight cloud depth increased to 356 m. Denser cells, the three solar extinction samples and a stronger height gradient give the lit tufts brighter edges and darker bases. The previous twilight cloud depth of 142 m and its low sun response remain. The sky model still omits moving shadows from clouds on the ground.

### Transmission

Compare the [neutral cards](../../out/scratch/sky-r4/card-c.png), then the [colour cards](../../out/scratch/sky-r4/card-day.png). The upper panel looks through the material towards the light. From left to right it shows olive leaf material, madder canopy, pale linen and sail. The lower panel faces the lit sides in reverse order. The two main rows in each panel swap which face of the sheet was modelled first. Each card has three blockers, from the top a second sheet within the same placement, one in another placement and a wood strip. The bottom row of short 90 mm slabs tests the thickness limit.

| Backlit material | Single layer | Same placement | Separate placement | Wood |
| --- | ---: | ---: | ---: | ---: |
| Leaf | 95.90 | 46.41 | 46.36 | 46.09 |
| Madder | 35.05 | 22.60 | 22.55 | 22.64 |
| Linen | 164.13 | 86.90 | 86.40 | 86.96 |
| Sail | 146.14 | 80.00 | 79.96 | 80.95 |

[Readings](../../out/scratch/sky-r4/cells.txt) are mean display luma over 80 × 8 pixels centred at X 149, 396, 643, 890 and Y 71, 113, 150, 202 in the 1040 × 585 backlight render. These isolated cards use 16 samples and zero indirect bounces. The renderer still accounts for the ambient sky at the end of the path. The [one-layer approximation](../../src/gpu/lighting.cuh) gives pale cloth more diffuse transmission at the expense of reflection. Rays passing through cloth or leaves sample a shorter absorption path. A second sheet blocks the direct solar contribution, as does wood. Additional sheets can scatter light in indirect paths with bounces enabled.

Reproduce with the round 2 card source and commands above, replacing `sky-r2` by `sky-r4` and using `--spp 16`. Add `--exposure -.8` for clay. Include `"gpu/daylight.hpp"` and change the indicated four statements in the source.

```cpp
V3 n=normalize(morningSun()*V3(1,0,1));
geo::sheet(mesh,2,2,{a,b,c,d},gauge,m,m==FABRIC&&x>0?0x63070b:WHITE);
std::array<Mat,4> mats={SAIL,FABRIC,FABRIC,LEAF};
float gauges[]={.0042f,.014f,.003f,.0014f};
```

The [assembled clay](../../out/scratch/sky-r4/witness-c.png), [colour](../../out/scratch/sky-r4/witness.png) and [poses](../../out/scratch/sky-r4/witness.log) show the effect with three indirect bounces on the full city, 944 × 531, five samples for clay, thirteen in colour. Read across each row.

| Row | Left | Centre | Right |
| --- | --- | --- | --- |
| 1 | market-madder-join | market-madder-detail | market-stripes-join |
| 2 | cloth-stair-wind | cloth-stair-oblique | cloth-stair-hem |
| 3 | vegetation-lead | vegetation-potter-detail | vegetation-step-shade |
| 4 | temple-order-oblique | ships-berth-face | ships-canvas-face |

Look for the shadow crossing the pale stripes from under the stall, the dark double hem on the lifting linen and the patches of sun through the olive. Most of the temple’s long wall sits in the shade of the roof. There is an oblique wedge through the corner and hard shadows under the capitals. Extending that wedge down the entire wall conflicts with the flank direction and the market light. The stage sees blue water with limited glitter from this angle. Its door recesses are deliberately below the brightness of the orchestra.

### Isolated edit frames

[Clay](../../out/scratch/sky-r4/cuts-c.png) at 912 × 513 and four samples precedes [colour](../../out/scratch/sky-r4/cuts.png) at 1056 × 594 and eleven. See [poses and times](../../out/scratch/sky-r4/cuts.log) and [display measurements](../../out/scratch/sky-r4/cuts.txt). The scene is the trial assembly with flax light. Each sample uses the director's moving lens and the city evaluated at frame/30 seconds. These are individual stills. The checks do not establish temporal smoothness between them.

| Row | Frames from left | Inspection |
| --- | --- | --- |
| 1 | 0, 215, 216, 310 | Flax against the sunrise water, cut to the berth, then the rowers |
| 2 | 431, 432, 504, 575 | Sunlit packed jars into the workshop shade, olive and treads |
| 3 | 576, 648, 719, 720 | High light on awnings, cart, steps and gestures, then the chorus |
| 4 | 864, 1008, 1152, 1295 | Orchestra and tiers, stone flights, painted order, bronze hand and lip |
| 5 | 1296, 1583, 1584, 1799 | Stage rim, harbour return, dark yard, lights and reflections |

Frames 431 and 432 change mean luma from 125.21 to 93.67 in shade. Their mean R−B changes from 54.03 to 57.19. At 719 and 720 the camera turns from the square to the tiers under the same noon light. Mean luma rises from 121.71 to 131.41 and the 99th percentile stays near 200. From the bronze to the theatre at 1295 and 1296 luma goes from 120.66 to 118.77, R−B from 65.04 to 66.74. The 99th percentile rises from 211 to 247 with the opening onto the water.

### Detail at native resolution

Compare [clay](../../out/scratch/sky-r4/native-c.png) at three samples with [colour](../../out/scratch/sky-r4/native.png) at fourteen. Each panel is an 848 × 424 crop with its top left below, copied at pixel size from a 3840 × 2160 frame. The [camera log](../../out/scratch/sky-r4/native.log), [whole frames](../../out/scratch/sky-r4/native.txt), [crops](../../out/scratch/sky-r4/nativecrop.txt) and [timings](../../out/scratch/sky-r4/native-time.log) use flax and the same trial assembly.

| Row | Left | Right |
| --- | --- | --- |
| 1 | 2 · flutes, bronze and red wall at 1328, 1216 | 6 · raking light and caulking at 656, 1136 |
| 2 | 648 · cloud crown and shaded base at 984, 368 | 648 · wheel, axle and spokes at 2656, 1504 |
| 3 | 1295 · bronze lip at 1560, 756 | 1296 · stage and tiers at 1680, 848 |
| 4 | 1296 · marine glare and ridge at 2992, 0 | 1584 · bindings on the yard at 1480, 1024 |

The lip is optically soft and grain is visible at this sample count. Its mean luma and R−B are 127.15 and 79.46. The corresponding stage and tier crop reads 125.83 and 79.30. For frame 1296 the 99th percentile is 245 in the full image and 250 in the glare crop. All three channels reach 252 together in 0.000% of pixels to the reported precision. The water still has a rippled texture. The blue hour yard has a 5th percentile of 22, and the low light on the lashings is easier to see at pixel size.

### Numbered views with the framing olive

Read [clay](../../out/scratch/sky-r4/day-c.png) first, then [colour](../../out/scratch/sky-r4/day.png), in pairs from 1 to 8. The [first four comparisons](../../out/scratch/sky-r4/pairs-a.png) and [last four](../../out/scratch/sky-r4/pairs-b.png) put each original on the left. The [camera and exposure log](../../out/scratch/sky-r4/day.log) covers the [new planting](../../out/scratch/vegetation-r4/labels.tsv) in the [full city](../../out/scratch/vegetation-r4/survey.txt) with 53,579,560 triangles, 2,029,596 placements and 84 lamps. All stills here use 1664 × 936 at time zero with six samples in clay followed by eighteen in colour. The renderer retained from the flax study reads the new scene, including its additional branches. These results include the planting changes in `2370af8` and the terrain under development during assembly. Later terrain revisions can change the comparisons.

The [reference table](../ART_BIBLE.md), [baseline report](../../out/scratch/sky-r4/base.txt) and [current report](../../out/scratch/sky-r4/day.txt) give full-frame display luma, its standard deviation and HSV saturation. Percentiles below are for the current render. The share of pixels with all channels at or above 252 is 0.000% in each numbered view to the reported precision.

| View | Reference mean ± SD | Baseline mean ± SD | Current mean ± SD | p05 / p50 / p95 | S % ref / current | Current R−B |
| --- | ---: | ---: | ---: | --- | --- | ---: |
| 1 | 100.28 ± 47.12 | 98.55 ± 42.55 | 99.20 ± 45.46 | 49 / 84 / 194 | 40.60 / 41.00 | −20.93 |
| 2 | 134.91 ± 54.62 | 137.48 ± 48.46 | 135.62 ± 50.27 | 41 / 145 / 199 | 42.85 / 41.84 | +17.89 |
| 3 | 119.44 ± 60.45 | 111.44 ± 53.47 | 119.53 ± 55.63 | 37 / 123 / 194 | 43.84 / 41.17 | +25.14 |
| 4 | 119.07 ± 53.37 | 105.94 ± 57.25 | 114.27 ± 51.10 | 34 / 111 / 209 | 36.25 / 36.32 | +34.39 |
| 5 | 134.93 ± 52.71 | 140.39 ± 53.70 | 136.54 ± 45.98 | 57 / 147 / 201 | 30.86 / 33.94 | +20.25 |
| 6 | 128.78 ± 61.25 | 123.46 ± 54.77 | 129.50 ± 53.70 | 46 / 136 / 203 | 33.16 / 35.24 | −12.89 |
| 7 | 112.00 ± 53.61 | 105.86 ± 65.30 | 112.80 ± 52.33 | 40 / 108 / 213 | 40.11 / 39.96 | +42.47 |
| 8 | 73.60 ± 39.09 | 76.62 ± 32.71 | 74.85 ± 36.36 | 26 / 62 / 136 | 31.69 / 35.10 | −16.17 |

The matching crops use the full reference images and the 1664 px renders. Each box gives X Y width height in pixels. The [original samples](../../out/scratch/sky-r4/refcrop.txt), [baseline](../../out/scratch/sky-r4/basecrop.txt) and [current samples](../../out/scratch/sky-r4/daycrop.txt) include RGB, luma, linear Y, saturation, R−B and histograms. Baseline crop coordinates and dimensions scale by 960/1664, rounding each to the nearest pixel. Different silhouettes admit different proportions of sky, shade and material. Read these together with the comparisons.

| Sample | Ref box | Render box | Ref mean ± SD | Baseline mean | Current mean ± SD |
| --- | --- | --- | ---: | ---: | ---: |
| 1 bay | 1184 751 364 173 | 1288 754 292 128 | 82.28 ± 28.46 | 66.55 | 63.83 ± 18.20 |
| 1 town | 544 209 491 163 | 534 270 499 172 | 111.79 ± 46.53 | 114.42 | 114.92 ± 42.77 |
| 1 sail | 377 637 175 90 | 372 675 146 66 | 132.53 ± 28.54 | 153.55 | 164.94 ± 29.72 |
| 2 sky | 430 24 288 110 | 423 34 234 128 | 154.45 ± 3.64 | 150.61 | 145.82 ± 5.19 |
| 2 flank | 274 436 213 172 | 382 346 262 279 | 92.12 ± 54.78 | 132.20 | 128.64 ± 55.94 |
| 2 front | 952 355 203 212 | 1003 425 213 218 | 114.83 ± 72.02 | 126.97 | 128.80 ± 65.84 |
| 2 paving | 312 746 462 86 | 693 780 254 73 | 173.86 ± 28.80 | 171.97 | 169.76 ± 23.33 |
| 3 cart | 1280 589 220 157 | 1158 666 217 141 | 65.73 ± 34.04 | 63.79 | 63.74 ± 35.11 |
| 3 crag | 1033 148 197 133 | 968 214 172 158 | 134.17 ± 47.73 | 82.25 | 92.35 ± 33.09 |
| 3 ground | 582 599 324 168 | 601 746 301 137 | 179.45 ± 23.78 | 173.25 | 183.64 ± 10.67 |
| 3 canopy | 308 3 184 83 | 51 18 209 86 | 44.66 ± 26.10 | 57.98 | 66.49 ± 26.16 |
| 4 linen | 919 375 50 70 | 917 155 41 85 | 188.51 ± 21.50 | 138.04 | 144.22 ± 3.48 |
| 4 pots | 11 545 178 191 | 24 702 239 169 | 115.46 ± 35.47 | 97.85 | 109.96 ± 25.48 |
| 4 shop | 179 223 109 198 | 18 263 186 287 | 27.91 ± 6.70 | 26.16 | 33.98 ± 7.50 |
| 4 stair | 794 754 520 178 | 869 707 520 178 | 126.45 ± 36.95 | 127.29 | 133.64 ± 25.08 |
| 5 sea | 1326 132 140 80 | 942 183 260 42 | 133.71 ± 16.63 | 119.51 | 114.03 ± 4.61 |
| 5 stage | 999 367 347 125 | 876 317 410 87 | 66.58 ± 23.94 | 45.95 | 59.62 ± 17.23 |
| 5 seats | 152 418 235 188 | 113 416 169 216 | 166.36 ± 31.66 | 123.59 | 120.16 ± 47.59 |
| 6 hull | 328 514 312 93 | 335 514 322 96 | 73.20 ± 37.39 | 59.92 | 71.07 ± 26.08 |
| 6 quay | 1048 545 131 85 | 1092 580 88 62 | 173.69 ± 33.85 | 150.02 | 157.29 ± 45.53 |
| 7 water | 601 141 287 88 | 546 128 405 112 | 137.01 ± 21.86 | 145.15 | 135.77 ± 10.51 |
| 7 light | 1436 168 86 112 | 1425 194 110 75 | 175.71 ± 38.79 | 217.20 | 190.13 ± 9.93 |
| 7 wall | 174 604 244 82 | 102 794 257 56 | 83.46 ± 39.14 | 45.94 | 73.18 ± 12.32 |
| 7 tower base | 782 517 127 166 | 539 765 58 60 | 85.64 ± 32.87 | 42.05 | 71.22 ± 13.47 |
| 8 waterfront | 456 397 483 132 | 320 323 713 165 | 66.44 ± 30.96 | 72.30 | 70.49 ± 30.21 |
| 8 sky | 612 28 237 112 | 673 42 278 124 | 121.69 ± 4.62 | 123.06 | 127.64 ± 2.96 |
| 7 tower face | 782 517 127 166 | 548 728 53 58 | 85.64 ± 32.87 | 46.00 | 75.50 ± 11.93 |
| 7 glint | 1436 168 86 112 | 1476 187 124 60 | 175.71 ± 38.79 | 229.87 | 200.07 ± 7.29 |

The [stair detail](../../out/scratch/sky-r4/stair.png) reads reference, clay, colour. Under the stronger sun the olive casts a broken shadow on the worn treads. The crop is brighter, warmer and lower in contrast than the original. The bright edges of individual stones merge more. The pots lighten by twelve levels while the shelf remains dark. The [updated shade survey](../../out/scratch/sky-r4/shade.txt) uses a 20 mm grid at X 100.08–103.90, Z 11.51–19.49. At 0.24 s, 32,456 rays see direct sun. The tree is first on 15,698 rays, 11,854 through Z 15.49 and another 3,844 from Z 15.51. Across the five intervals there are 26,953 changes between sunshine and this tree’s shadow, down from 34,922 under the previous sun. A point can change several times. The new sun gives the same counts at each sample with either planting cache. The probe measures the solar centre. In the render the finite solar disc softens the moving edges.

In view 6 the planks approach the reference mean and match its median at 64. The shadow near the keel stays deep and the lighter red band survives above it. View 7 has a clear reflection under the branch at about 92% across. The two boxes for the reflection and the two for the tower use the same respective reference areas. The facing wall is still darker and flatter than the original, though warmer and about 30 levels brighter than its baseline. The strongest local discrepancies elsewhere include the dark open water and pale sail in view 1, light temple flank, dark crag behind the market, shaded laundry, and shade over the left seating in view 5. At twilight the hull and rigging separate against blue and violet sky. The sea has lower contrast between the lamp reflections.

### Repeat the measurements

Create `build/sky-r4/check.cpp` on the development pod with the following C++20 helper. Names 5 and 7 use the precise trial lens overrides throughout so the camera stays fixed across both caches. The log stores output name, shot, time, width, samples, clay flag, EV, registered lighting preset, eye, target, both velocities, vertical field of view, focus and aperture. The neutral pass forces morning internally. The defaults are seed 42, denoising enabled, three indirect bounces, a 1/60 s shutter and zero EV for colour. All the paired clay here uses −0.8 EV.

```cpp
#include "render.hpp"
#include "image.hpp"
#include "cameras.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
using namespace polis;
int main(int argc,char** argv) {
    Scene city=Scene::load(argv[1]);
    city.update(0,FILM_SHUTTER);
    Renderer renderer(city);
    RenderOptions o;
    o.bounces=3;
    std::string dir, arg, row;
    while(std::cin>>dir>>arg>>row>>o.w>>o.spp>>o.clay>>o.exposure) {
        if(arg!="--shot") return 2;
        std::istringstream s(row);
        o.h=o.w*9/16;
        std::string name;
        while(std::getline(s,name,char(44))) {
            bool moving=name.starts_with("f")&&name.size()>1&&name[1]>=48&&name[1]<=57;
            int frame=moving?std::stoi(name.substr(1)):0;
            float t=float(frame)/FILM_FPS;
            if(city.time!=t) {
                city.update(t,FILM_SHUTTER);
                renderer.update(city);
            }
            const Camera* c=city.findCamera(name);
            if(!moving && !c) { std::cerr<<"Unknown camera "<<name<<"\n"; return 1; }
            Camera v=moving?sampleFilm(frame):*c;
            if(name=="5") {
                v.eye={-135.4f,44.45f,-72.25f}; v.target={-120.7f,33.7f,-38};
                v.vfov=44; v.focus=13; v.aperture=.001139f;
            }
            if(name=="7") {
                v.eye={-235.77f,105.6f,-160.19f}; v.target={-124,-10,96};
                v.vfov=50; v.focus=80; v.aperture=.000987f;
            }
            std::string path=dir+"/"+name+".png";
            std::cout<<std::setprecision(9)<<path<<" "<<name<<" "<<t<<" "<<o.w<<" "<<o.spp<<" "<<o.clay<<" "<<o.exposure<<" "<<v.lighting<<" ";
            for(auto p:{v.eye,v.target,v.velocity,v.targetVelocity}) std::cout<<p.x<<","<<p.y<<","<<p.z<<" ";
            std::cout<<v.vfov<<" "<<v.focus<<" "<<v.aperture<<std::endl;
            writePNG(path,Image{o.w,o.h,renderer.render(v,o)});
        }
    }
}
```

Build and run on dev through `ops/remote` with the complete city cache in the path shown. For the trial assembly substitute `build/vegetation-r3/scene.bin` or rebuild its scene before sampling. Store the individual PNGs in the temporary build directories.

```sh
flock build/build.lock cmake --build build -j10
flock build/build.lock g++ -O2 -std=c++20 -Isrc build/sky-r4/check.cpp build/libpipeline.a build/libscene.a build/libimages.a -L/usr/local/cuda/lib64 -lcudart -o build/sky-r4/exe-flax
mkdir -p build/sky-r4/day-c build/sky-r4/day
build/sky-r4/exe-flax build/vegetation-r4/scene.bin <<"EOF"
build/sky-r4/day-c --shot 1,2,3,4,5,6,7,8 1664 6 1 -0.8
build/sky-r4/day --shot 1,2,3,4,5,6,7,8 1664 18 0 0
EOF
./build/analyze stats build/sky-r4/day/*.png
./build/analyze sheet build/sky-r4/check.png 2 552 build/sky-r4/day/*.png
./build/analyze crop build/sky-r4/day/4.png build/sky-r4/step.png 869 707 520 178
```

The corresponding input for the moving lens check uses these two lines after creating the output directories.

```text
build/sky-r4/cuts-c --shot f0,f215,f216,f310,f431,f432,f504,f575,f576,f648,f719,f720,f864,f1008,f1152,f1295,f1296,f1583,f1584,f1799 912 4 1 -0.8
build/sky-r4/cuts --shot f0,f215,f216,f310,f431,f432,f504,f575,f576,f648,f719,f720,f864,f1008,f1152,f1295,f1296,f1583,f1584,f1799 1056 11 0 0
```

For the [stair ray test](../../tests/vegetation_shade.cpp) run the following on dev through `ops/remote --noslot`. It calls the shared sun direction and uses the loaded scene at the centre of each exposure.

```sh
flock build/build.lock g++ -O3 -std=c++20 -Isrc tests/vegetation_shade.cpp build/libscene.a -o build/sky-r4/shade
build/sky-r4/shade build/vegetation-r4/scene.bin
```

## R5 · light through leaves, stone and the waterline

The matched tests use a single saved city on the light pod, `build/lighting100/city.bin`, the 75 million triangle assembly from the start of this round. All cameras and moving placements come from that snapshot and the lens sampler. The control uses the pipeline from f8b541d. Between that build and bb95f3b there were no source changes. C is the final lighting code added to that baseline. No change to the solar direction, named lenses, cloud density calculation, cloth, film, smoke or wave code. Use [the original eight references](../../refs/) and [the reference meters](../ART_BIBLE.md) for comparison.

### Review order

Inspect the [neutral city](../../out/scratch/sky-r5/model-L.png), [connections](../../out/scratch/sky-r5/parts-c-L.png), [scheduled light](../../out/scratch/sky-r5/hour-L.png) and [native clay details](../../out/scratch/sky-r5/cases-clay.png) before opening any colour files. Follow with [the city in colour](../../out/scratch/sky-r5/day-L.png), [colour connections](../../out/scratch/sky-r5/parts-L.png) and [native colour pairs](../../out/scratch/sky-r5/cases-colour.png). The pairs compare the control on the left with C on the right. Each panel is an unscaled 184 × 99 crop. Coordinates below give the top left pixel in its source frame.

| Row | Pose and feature | x, y |
|---|---|---|
| 1 | 3, upper stair returns and coping | 656, 57 |
| 2 | 4, small breaks in the foliage shadow on the treads | 545, 424 |
| 3 | 5, seat edges and figures in the aisle | 66, 213 |
| 4 | 6, hull seam and water contact below the oar | 191, 352 |
| 5 | 7, thin sunlight on the tower return | 303, 394 |
| 6 | 8, source above the quay and broken reflection | 349, 264 |
| 7 | 8, upper stair among dark rock faces | 738, 92 |
| 8 | +bvegetation-potter-detail, silver olive underside next to fruit | 318, 125 |
| 9 | +avegetation-wild-detail, broad leaf crossing its neighbour | 257, 114 |
| 10 | life-haul-sole, sole and deck | 97, 262 |
| 11 | ships-plank-join, gangway end and sleeper | 231, 218 |
| 12 | effects-quay-face, light below the quay | 266, 217 |

### Ray audit

* All six morning meters use the same normalized (0.884, 1, 0.334) sun. The direct ray samples a radius 0.00465 disc with `rng.pair(2)`. Sky return toward the open eastern water uses an angular lobe with its centre at (0.836, 0.52, 0.17), applied to sky radiance. The air column grows through the middle distance from 170 to 581 m. The revised curve for each meter depends on exposed scene luminance. There are no image-space object masks.
* For the back of a leaf, `leafLight` measures the sun path through the first matching exit in the same instance. Transmission attenuates red, green and blue at 1230, 815 and 1520 inverse metres over that path plus 90 μm, capped at 3.2 mm. A second leaf within 61 cm can pass a smaller green fraction through its own exit. All remaining blockers still cast shadows. The cap and absorption coefficients are artistic choices. Thin-sheet fallback applies where no paired exit can be measured. Secondary paths keep the same green pigment and use single-sheet transmission.
* For an opaque, non-metal support with upward geometric normal component above .55, at depth zero in cast sun shadow, sample a cosine direction from the geometric normal using `rng.pair(24)`. Query `OPAQUE_ONLY` to a distance of .025 + .21 × `rng.pair(25).x` metres. If obstructed, retain .27 of the diffuse colour for indirect scatter. This deliberately biases indirect light to retain small contact shadows through the filter. It leaves the primary direct beam, albedo guide and water interface alone. Water contact changes with sky radiance and grade. Evening firelight is evaluated separately.
* Lamp spill on dry surfaces gains 21% at dusk. For lights with radius above .12 m, the sea receives .198 to .379 of the finite lamp power over the existing distance falloff, previously .328 to .599. The 33 × 30 source region at (405,288) goes from luma 82.84 to 87.03. The 33 × 40 region immediately below at (405,324) goes from 88.48 to 82.85. These windows include masonry, waves and gaps in the light.

### Matched measurements

The [meters](../../out/scratch/sky-r5/meters.txt) are display Rec.709 code values. In the table, the last two columns give HSV saturation in percent and red minus blue for C. The eight colour frames use 1008 × 567, 11 spp and three indirect bounces. Each shows 0.000% with all channels at least 252 to the reported precision.

| Lens | Reference mean ± SD | Control | C | S | R−B |
|---|---|---|---|---|---|
| 1 | 100.28 ± 47.12 | 99.17 ± 42.46 | 98.99 ± 42.85 | 40.84 | −22.23 |
| 2 | 134.91 ± 54.62 | 135.67 ± 50.37 | 136.52 ± 52.21 | 42.37 | 17.71 |
| 3 | 119.44 ± 60.45 | 117.47 ± 54.37 | 118.16 ± 56.92 | 43.59 | 32.68 |
| 4 | 119.07 ± 53.37 | 115.05 ± 51.51 | 118.17 ± 55.06 | 38.21 | 38.01 |
| 5 | 134.93 ± 52.71 | 132.88 ± 45.59 | 134.34 ± 51.43 | 34.55 | 30.60 |
| 6 | 128.78 ± 61.25 | 130.63 ± 52.57 | 128.01 ± 59.54 | 34.59 | −12.91 |
| 7 | 112.00 ± 53.61 | 109.92 ± 48.95 | 111.55 ± 52.18 | 38.42 | 42.35 |
| 8 | 73.60 ± 39.09 | 73.28 ± 36.71 | 72.53 ± 37.67 | 35.04 | −11.83 |

The seat patch (82,210,172,138) changes from 104.92 ± 40.33 to 101.93 ± 45.97. The gear patch (736,452,131,51) in 6 changes from 110.88 ± 49.91 to 105.83 ± 54.13. The shielded hull at (203,311,195,58) drops from 69.93 to 62.11. The shaded stair in 4 at (526,428,315,108) grows warmer, R−B 28.32 to 35.65. The coping in 8 at (784,86,84,92) gains separation from 19.86 to 21.35 SD and remains a dark detail. View 1 still has less contrast than its reference. Small leaves and narrow ridges show sample noise in these tests.

At 720 × 405, 17 spp the potter reverse at (458,148,29,18) changes from RGB 85.6 / 77.9 / 82.2 to 67.8 / 79.7 / 36.9. The darker fold at (420,193,10,14) changes from 75.5 / 71.9 / 78.1 to 57.8 / 69.1 / 37.7. The wild leaf at (328,198,38,14) and its shaded neighbour at (383,169,34,18) finish at 55.0 / 78.0 / 31.3 and 36.6 / 54.5 / 28.1. The visible overlaps are projections through live branches. These are image samples, with no claim of an exact leaf count on every sun ray.

[Trace log](../../out/scratch/sky-r5/trace.txt) on the RTX 4090, sm_89. For the eight numbered views, sum of trace seconds was 2.204 in the control, 2.415 in B and 2.268 in C. The repeat control was 2.202. C limits the two-leaf path to the first sun hit and narrows the support normal test from .28 to .55. The largest remaining cost is 7, .482 seconds against .449. Logs contain four blocks in order of control, B, C and repeat control. Compare lines 34–41, 72–79, 129–136 and 180–187. This was a shared pod at inspection resolution. The times exclude loading, scene updates and PNG output.

### Full panels and times

Use the files with the `-L` suffix. They contain C, three columns at 338 pixels per panel. The smaller files without this suffix contain the B preview. Its mean and standard deviation differ from C by at most .06 and .02 in the numbered views. The older six-panel hour preview has a different layout and exposure. The independent [pose log](../../out/scratch/sky-r5/viewpoints.tsv) gives path, mode, width, spp, EV offset, camera light ID, scene seconds, eye, target, vertical field of view, focus and aperture. Each row describes its source render.

| First read | Then compare | Panels, left to right by row |
|---|---|---|
| [Neutral clay](../../out/scratch/sky-r5/model-L.png) | [Colour](../../out/scratch/sky-r5/day-L.png) | 1, 2, 3 / 4, 5, 6 / 7, 8, f0 / f1296, f1584, f1799 |
| [Connections in clay](../../out/scratch/sky-r5/parts-c-L.png) | [Connections in colour](../../out/scratch/sky-r5/parts-L.png) | Potter olive in use, backlit fruit, wild overlap / sacred olive cluster, stair canopy shadow, loaded wicker / sole on deck, hauler, deployed gangway / gangway landing, bow and shallows, lit quay |
| [Scheduled clay](../../out/scratch/sky-r5/hour-L.png) | [Time measurements](../../out/scratch/sky-r5/detail.txt) | f0, 4, 6 / f648, 7, f1296 / 8, f1584, f1799 |
| [Clay crops](../../out/scratch/sky-r5/cases-clay.png) | [Control and C](../../out/scratch/sky-r5/cases-colour.png) | Twelve rows as listed above |

Compare [the schedule](../../out/scratch/sky-r5/scheduled.txt) against a neutral survey with identical seed, lenses, animation, shutter and exposure. In gray, 4 and 6 match to two decimals. The initial sail in dawn light changes from mean 157.31 to 136.20 and its cast shadow extends toward the left. At f648 the noon figure and canopy study changes from 127.06 to 130.86. Late sun changes 7 from 128.86 to 139.59. Dusk changes 8 from 147.16 to 103.32. This survey changes the sky preset in a separate executable. It keeps clay's opaque water and grey materials, with no visible flame emission or smoke. The night light sampler can still illuminate nearby surfaces. Production clay continues to use the common neutral survey. The lower right of the potter reverse still contains a small pale return. The tower catches a thin edge of sunlight and the stair is still subtle against the blue cliff.

### Reproduce the samples

All compilation and rendering took place on `POD=light ops/remote` in the project. Use a normal GPU slot and the shared build lock. The runner below lives in `build/sky-r5/probe.cpp` on the pod. For independent replay, save these two blocks under the same build directory. The second block is `clockC.cu`. It includes the renderer once, replacing just the selection of the sky for this inspection binary. No CMake or production command-line changes are required.

```cpp
#include "render.hpp"
#include "image.hpp"
#include "cameras.hpp"
#include "gpu/daylight.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
using namespace polis;
int main(int argc, char** argv){
    Scene s=Scene::load(argv[1]);
    s.update(0,FILM_SHUTTER);
    Renderer r(s);
    RenderOptions o;
    o.bounces=3;
    std::string dir,row;
    int mode;
    while(std::cin>>dir>>mode>>o.w>>o.spp>>o.exposure>>row) {
        o.h=o.w*9/16;
        o.clay=mode!=0;
        std::istringstream line(row);
        std::string id;
        while(std::getline(line,id,char(44))){
            bool moving=id.size()>1 && id[0]==102 && id[1]>=48 && id[1]<=57;
            int frame=moving?std::stoi(id.substr(1)):0;
            float t=frame/float(FILM_FPS);
            if(t!=s.time){s.update(t,FILM_SHUTTER);r.update(s);}
            bool leaf=id[0]==43;
            std::string target=leaf?id.substr(2):id;
            auto p=s.findCamera(target);
            if(!moving&&!p) {std::cerr<<id<<" missing\n";continue;}
            Camera c=moving?sampleFilm(frame):*p;
            if(leaf){
                float radius=id[1]==97?.135f:(id[1]==98?.062f:.36f);
                V3 aim=normalize(morningSun()+V3(-.168f,.126f,.079f));
                c.eye=c.target-radius*aim;
                c.vfov=id[1]==98?33:41;
                c.aperture=0;c.focus=radius;
            }
            if(id.starts_with("life-haul")||id.starts_with("ships-")||id.starts_with("harbour-"))
                c.lighting=6;
            std::string path=dir+"/"+id+".png";
            std::cout<<std::setprecision(9)<<path<<" "<<mode<<" "<<o.w<<" "<<o.spp<<" "<<o.exposure<<" "<<c.lighting<<" "<<t<<" ";
            for(auto q:{c.eye,c.target}) std::cout<<q.x<<","<<q.y<<","<<q.z<<" ";
            std::cout<<c.vfov<<" "<<c.focus<<" "<<c.aperture<<std::endl;
            writePNG(path,Image{o.w,o.h,r.render(c,o)});
        }
    }
}
```

```cpp
#include "gpu/sea.cuh"
#define skyPreset(id,table,t) skyPreset(camera.lighting,table,t)
#include "render.cu"
#undef skyPreset
```

Use the saved scene or rebuild the same 19-module assembly from the snapshot before later scene revisions. The executable named `pre` used the control pipeline, linked with the same command as `c` before changing the three GPU headers. Supply the three mode blocks to their listed binaries. Each binary reads its rows in order. Mode 2 is reserved for the separate clock wrapper. Both clay surveys precede their respective colour comparisons. The main and connection samples use the default seed 42 and denoiser, and the runner makes no aperture changes except in the three reverse leaf tests.

```sh
d=build/sky-r5
scene=build/lighting100/city.bin
mkdir -p "$d"/{c-model,c-parts-c,c-main,c-extra,day-c,hour-c,rgb-c}
flock build/build.lock cmake --build build -j10
flock build/build.lock g++ -std=c++20 -O2 -Isrc $d/probe.cpp build/libpipeline.a build/libscene.a build/libimages.a -L/usr/local/cuda/lib64 -lcudart -o $d/c
flock build/build.lock /usr/local/cuda/bin/nvcc -std=c++20 -O3 -DNDEBUG -arch=sm_89 --use_fast_math -lineinfo -Isrc -c $d/clockC.cu -o $d/clockC.o
flock build/build.lock g++ -std=c++20 -O2 -Isrc $d/probe.cpp $d/clockC.o build/libpipeline.a build/libscene.a build/libimages.a -L/usr/local/cuda/lib64 -lcudart -o $d/dateC
$d/c "$scene" <<EOF
$d/c-model 1 1008 6 -0.75 1,2,3,4,5,6,7,8,f0,f1296,f1584,f1799
$d/c-parts-c 1 720 7 -0.75 vegetation-potter-detail,+bvegetation-potter-detail,+avegetation-wild-detail,+avegetation-sacred-detail,vegetation-step-shade,harbour-freight-low,life-haul-sole,life-haul-oblique,ships-plank-face,ships-plank-join,ships-quarter-berth,effects-quay-face
$d/c-main 0 1008 11 0 1,2,3,4,5,6,7,8,f0,f1296,f1584,f1799
$d/c-extra 0 720 17 0 vegetation-potter-detail,+bvegetation-potter-detail,+avegetation-wild-detail,+avegetation-sacred-detail,vegetation-step-shade,harbour-freight-low,life-haul-sole,life-haul-oblique,ships-plank-face,ships-plank-join,ships-quarter-berth,effects-quay-face
EOF
$d/c "$scene" <<EOF
$d/day-c 1 768 5 -0.75 f0,4,6,f648,7,f1296,8,f1584,f1799
EOF
$d/dateC "$scene" <<EOF
$d/hour-c 2 768 5 -0.75 f0,4,6,f648,7,f1296,8,f1584,f1799
EOF
$d/c "$scene" <<EOF
$d/rgb-c 0 768 8 0 f0,4,6,f648,7,f1296,8,f1584,f1799
EOF
./build/analyze stats $d/c-main/*.png
./build/analyze crop $d/c-main/5.png $d/seat.png 82 210 172 138
./build/analyze stats $d/seat.png
```

All measurements use the PNG before sheet reduction. `build/analyze sheet` takes the destination, column count, panel width and the sources in the panel order above. The unscaled detail sheets use one or two columns and a width of 184. Caution when reading the earlier material in this document, as lens registrations have moved since R4.
