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
