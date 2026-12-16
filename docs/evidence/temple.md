# East temple · Round 1

The [building](../../src/world/temple.cpp) sits at (73, 84, −91). Three limestone and marble steps cover 50 × 22 m, with the top at Y 85.06. The front has six columns, the flanks thirteen including the corner shafts. The [inventory](../../out/scratch/temple-r1/labels.tsv) counts 34 exterior supports and four smaller columns between the projecting ends of the chamber walls. The nine drums of each exterior shaft rise 8 m from a 1.516 m diameter. Each outside bay contracts by 0.35 m to accommodate the corner triglyph. The roof ridge reaches Y 100.90. The two ends and four corners carry palmettes.

The [gable interface](../../src/temple.hpp) gives the sill centres at (97.04, 97.10, −91) and (48.96, 97.10, −91). At local X the clear height is 3.048 − 0.30 × |X| above the 1.24 m deep ledge. Both grounds remain visible for these checks. The sculpture module places the figure groups. The chamber lamp ledge provides three `lamp` anchors at X 58.55, Y 86.62, Z −91.56, −91 and −90.44. There are three `person` anchors and one `steps` path. Paving, worshippers, lamps, court dedications and pediment figures belong to the integrated views.

## Inspection index

[Camera coordinates](../../out/scratch/temple-r1/views.tsv) · [Clay sheets](../../out/scratch/temple-r1/clay/) · [Colour sheets](../../out/scratch/temple-r1/colour/)

Every numbered sheet contains four uncropped 512 × 288 panels per row. Read A–D from left to right across the first row and E–H across the second. In both directories use the sheet number as the PNG filename. In each row below the **camera stem** takes the four exact endings `-face`, `-oblique`, `-join`, `-detail` in that order. Sheet 5 and panels 3A–D have individually named cameras below.

| Inventory label | Construction and use | Camera stem | Clay and colour panels | Numbered context at 0 s |
| --- | --- | --- | --- | --- |
| `temple.platform` | Alternating corner returns, foot contact, worn tread lips and inset beds | `temple-platform` | 1A–D | 2 |
| `temple.order` | Peristyle and porch columns, broad abacus over echinus and neck mouldings, twenty flutes across each drum joint | `temple-order` | 1E–H | 1, 2, 3, 8 |
| `temple.naos` | Axial porch, surrounding aisle, anta capital, wall base, interior bench and offering shelf | `temple-naos` | 2A–D, 3A–D | 2 |
| `temple.door` | Inward-opening panelled leaves on bronze pivots, lower strap, threshold cup and suspended ring | `temple-door` | 2E–H, 3C–D | 2 |
| `temple.frame` | Rafter and boarding section, long purlins, braced posts, ties across the wall heads and metal fixings | `temple-frame` | 3E–H | 2, under roof |
| `temple.frieze` | Architrave and frieze bearing, corner return, regula with six guttae, mutule with three rows of six | `temple-frieze` | 4A–D, 5G–H | 1, 2, 3 |
| `temple.relief` | Sixty-eight red metopes, raised marble reliefs and ground contact under feet and hooves | `temple-relief` | 4E–H, 5A–F | 2 |
| `temple.gable` | Blue ashlar ground, inclined return over sill, rosettes and seams | `temple-gable` | 6A–D | 2 |
| `temple.palmette` | Painted ridge and corner acroteria, seats, hollowed petals and spiral stems | `temple-palmette` | 6E–H | 2 |
| `temple.tiles` | Eighteen courses per slope, raised pan edges under cover tiles, overlapping ridge caps | `temple-tiles` | 7A–D | 1, 2 |

| Panel | Exact inspection camera | Subject |
| --- | --- | --- |
| 3A | `temple-naos-inner` | West end of chamber |
| 3B | `temple-naos-ledge` | Lamp shelf on the stepped bench |
| 3C | `temple-naos-doorway` | Through two ranks of columns |
| 3D | `temple-naos-shade` | Dark chamber seen with roof intact |
| 5A | `temple-relief-horses` | Rider at a walk and garlanded horse |
| 5B | `temple-relief-procession` | Garland bearers and offering |
| 5C | `temple-relief-race` | Runners |
| 5D | `temple-relief-dancers` | Dancers |
| 5E | `temple-frieze-rider` | Mounted rider in motion |
| 5F | `temple-frieze-libation` | Offering bowl and return at corner |
| 5G | `temple-frieze-wear` | Chipped pigment on triglyph arrises |
| 5H | `temple-frieze-leaf` | Leaf moulding on the cyma |

The [clay context](../../out/scratch/temple-r1/clay/context.png) and [colour context](../../out/scratch/temple-r1/colour/context.png) show 1, 2 above 3, 8 in 784 × 441 panels. Larger [clay 2](../../out/scratch/temple-r1/clay/east.png) and [colour 2](../../out/scratch/temple-r1/colour/east.png) are 1280 × 720.

## Build and camera settings

On the dev GPU pod, build with `flock build/build.lock cmake --build build -j10` through `ops/remote`. The intact temple has 61 meshes, 869,148 unique triangles and 8,572 placements. The geometry uses independent fixed seed streams in each assembly. The stills use seed 42, time 0 s, centred 1/60 s shutter, 14 samples per pixel, three indirect bounces, native 1024 × 576 for inspection and 1600 × 900 for numbered views. Use `--quality preview --w 1024 --spp 14 --bounces 3`, changing width to 1600 for numbered views. Run `--clay` first and repeat in colour. Retain the camera lighting presets in the TSV.

| Selection | Panels | Exposure |
| --- | --- | --- |
| `--only terrain,temple` | Numbered views, 1A–H, 2A–D, 3C–D | 0 EV |
| `--only temple` | Sheets 4, 5, 6 and 7 | 0 EV |
| `POLIS_TEMPLE_SECTION=1 ./build/render --only temple` | 2E–H, 3A–B, 3E–H | +1.05 EV |

The inspection switch removes the eastern half of the tiles and boarding. The parts below stay in their normal positions. It is unset for all intact views. Scene caches and full panels are under `build/temple-r1/` on the pod. Assemble each matching pass with `build/analyze sheet OUTPUT.png 4 512` followed by the camera PNGs in panel order.

## Changes after inspection

The [column comparison](../../out/scratch/temple-r1/compare.png) places the first version at left and the narrower version at right. The slimmer shafts reveal more of the red wall and eastern opening. The 1.905 m abaci carry both leaves of the 1.50 m deep architrave. [Angle trials](../../out/scratch/temple-r1/angles.png) compare the registered camera, two more easterly views and reference 2. Both trial positions put more stone across the opening. The final inspection uses the registered camera.

The initial tile covers left daylight below the lips. The revised edges follow the pan rims and the ridge bedding closes the space below the caps. The roof extends into the raking cornice. The last corner relief initially lost part of its painted ground to the return of the backing course. The return now ends behind that ground.

All ten inventory labels map to panels. The 52 named inspection cameras in the TSV match the panel list. There are 6,193,412 effective triangles across the 8,572 placements. The final terrain and temple probe on RTX A4500 took 0.491 s for view 2 at 1600 × 900 and 14 samples per pixel, including PNG output. This is a partial scene measurement.

The isolated temple and terrain still leave much more open sky and bare court than [reference 2](../../refs/ref2.png). Measured whole-frame mean saturation is 23.99% against 42.85% in the reference. The rock masks much of the lower order in view 3. Check the gateway, lamps, sculpture and altar together in the integrated views before deciding on colour or framing changes.
