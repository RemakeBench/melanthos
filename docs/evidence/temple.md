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

# East temple · Round 2

[Clay](../../out/scratch/temple-r2/clay/) · [Colour](../../out/scratch/temple-r2/colour/) · [Placement labels](../../out/scratch/temple-r2/labels.tsv) · [Still camera coordinates](../../out/scratch/temple-r2/views.tsv)

This round addresses the chamber and metopes. The positions of all 34 peristyle columns and four porch columns, the two door leaves and the roof remain fixed. The intact [temple module](../../src/world/temple.cpp) has 93 meshes, 1,570,952 unique triangles and 8,634 placements. The placement counts include 70 for `temple.naos` and 68 for `temple.relief`. The other eight temple labels retain their Round 1 proof index. Sculpture supplies both pediments and the court figures. Effects supplies the saucers, lamps, wicks and light at the same three positions.

### What changed

* **West wall.** A round dedication for a safe crossing faces the doorway. Visible bronze straps and stepped marble brackets retain the rim. Inside the gilded leaves a sail billows above the oared hull. The painted eye looks towards the raised stem. The wall has patches of sunburnt red lime wash and narrow losses above the stone base.
* **Offerings.** The stone bench holds six two-handled jars. Traces of spilled oil run over the lamp ledge. The wooden table has turned legs, pinned rails and metal collars. A fringed wool runner passes below a bossed libation bowl. A ring on the wood records the jug's former position. The opened pomegranate lies beside spilled seeds. Six laurel wreaths hang by their twisted stems behind bronze peg heads.
* **Metopes.** Three versions of nine scenes vary the pose, colour and relief. The horse at a walk bears on staggered hooves. The two trotting versions lift opposite diagonal pairs. A projecting shoulder, elbow, knee and cannon descend to a fetlock and pitched pastern. The hind leg returns from stifle to hock. The rider holds a curved rein to the bit. A clasp pins a streaming mantle. The dancers, runners and celebrants use different hems, gathers and stances. Two shoulder brooches support the folded peplos.

### Panel index

Use the same panel in each pass. Read across each row, then down. For every named still below, prefix the camera name with `temple-`. Numbered camera names and frame numbers need no prefix.

| Label and subject | Sheet | First row A–D | Second row E–H |
| --- | --- | --- | --- |
| `temple.naos` · wall dedication and lamps | 1 | naos-seats, ship-face, ship-oblique, ship-join | ship-seat, ship-detail, naos-ledge, naos-oil |
| `temple.naos` · table and hanging offerings | 2 | table-face, table-oblique, table-join, table-detail | table-fruit, votive, votive-peg, naos-inner |
| `temple.relief` · horses, rider and rein | 3 | relief-horses, horse-step, frieze-rider, relief-detail | horse-hoof, horse-chest, horse-bit, relief-join |
| `temple.relief` · foot race, award, wrestling, dancing, procession and libation | 4 | relief-face, relief-oblique, relief-dancers, relief-dance | relief-race, relief-procession, relief-folds, relief-gift |
| Both labels · intact elevations, red wash and light through door | 5 | east, east-metopes, west, west-metopes | naos-axis, naos-sun, west-wall, naos-oblique |

### Complete assembly

These matched views use `build/life-r3/full.bin`, frozen with the life and sculpture revisions on the dev pod. [Full inventory](../../out/scratch/life-r3/labels.tsv) · [Full still cameras](../../out/scratch/life-r3/views.tsv). The city has 55,784,200 unique triangles, 2,054,915 placements and 84 lamps. Frame numbers refer to the fixed 30 fps edit.

| Context | Sheet | First row | Second row |
| --- | --- | --- | --- |
| Both labels · numbered and built context | 6 | 1, 2, 3 | naos-face, east, west |
| Court, offering bowl and theatre rim | 7 | 1152, 1206, 1259 | 1260, 1295, 1296 |
| `temple.naos` · through the open leaves to the three lamps | 8 | naos-axis, naos-seats | naos-ledge, naos-oil |

### Reproduction

Use the Round 1 build command and seed 42, shutter 1/60 s, time 0 s for stills. Each pass uses the same eyes, positions and geometry, with `--clay` first. The clay shader and colour sky respond differently to the deep shade. The table gives the exposure in EV for **clay / colour** and the requested lighting number. All native images are 16:9.

| Sheet or panels | Native width | Samples | Bounces | Lighting | Exposure | Sheet panel width |
| --- | ---: | ---: | ---: | --- | --- | ---: |
| 1–2 | 1024 | 18 | 3 | 7 | −0.25 / +1.30 | 496 |
| 3–4, 5C–D, 5G | 1024 | 16 | 3 | 7 | +1.69 / −0.95 | 512 |
| 5A–B | 1024 | 16 | 3 | 1 | 0 / 0 | 512 |
| 5E–F | 1024 | 26 | 4 | 1 | +3.65 / +2.80 | 512 |
| 5H | 1024 | 20 | 3 | 1 | +1.30 / +1.30 | 512 |
| 6 | 1280 | 12 | 3 | registered | 0 / 0 | 624 |
| 7 | 1120 | 12 | 2 | edit | 0 / 0 | 624 |
| 8 | 896 | 32 | 4 | 1 | +4.05 / +3.05 | 608 |

For sheets 1–2 build the inspection cache with `POLIS_TEMPLE_SECTION=2` and `--only temple,effects`. This lifts the entire timber and tiled roof to leave the interior in clear light. The earlier east boarding cut at setting 1 remains available. Sheets 3–5 use the intact `--only temple,sculpture,effects` cache. Sheets 6–8 use the full intact assembly. The stills use `render --load` with the above camera names in a comma list. For 7 use the frozen `build/life-r3/film --load build/life-r3/full.bin --frames 1152,1206,1259,1260,1295,1296` with the table settings and an output directory for each pass. Native panels remain on the dev pod in `build/temple-r2/`. Assemble with `build/analyze sheet` in the row order above.

On the RTX A4500, assembly view 2 took 0.931 s in clay and 2.276 s in colour including PNG. Colour views 1 and 3 took 4.165 s and 3.120 s. These are inspection costs at 1280 × 720. Scene load and initial upload are separate.

### Findings

In the first chamber cut the rafters cast a lattice across the carving. Lifting the roof for sheets 1–2 exposes the brackets, pins, twisted stems, table rails and split fruit. In the intact assembly the open east portal throws light onto the threshold. The original lamp positions light the shelf and lower wreath. Without their emission the roofed clay view is dark and grainy even with extra exposure. Use sheets 1–2 for the corresponding structural details. The close views prompted changes to knee clearance under the hems, the leg bearing, the mane locks and the tension curve of the reins.

The [native clay court](../../out/scratch/temple-r2/clay/court.png) and [native colour court](../../out/scratch/temple-r2/colour/court.png) enlarge panel 6B. Compared with the [earlier court pair](../../out/scratch/assembly60/pair-2.png), the red side wall now has irregular weathering between the shafts. The angle still hides much of the doorway. Panel 6D looks directly through to the dedication. At 1152–1259 the moving eye picks up the red field between the columns, the offering figure and the step edge. The close cut retains the bowl against the shaft and red field at 1260 and 1295. Colour timing for the six selected frames was 11.988 s including PNG, 17.838 s overall. Their cache digest was `64480f78b0b6a771`.

The [court test](../../out/scratch/temple-r2/acropolis.log) found all 1,200 stair samples within 14 mm of the expected tread height and no blocked rays out of 3,024 from the market over 144 frames. The [theatre cut test](../../out/scratch/temple-r2/sight.log) missed none of the 9,747 rays. The maximum error among 21 registration marks was 0.173 px. The temple rows in the close and assembled inventories and camera lists match.

# East temple · Round 3

[Clay](../../out/scratch/temple-r3/clay/) · [Colour](../../out/scratch/temple-r3/colour/) · [Inventory](../../out/scratch/temple-r3/labels.tsv) · [Inspection cameras](../../out/scratch/temple-r3/views.tsv)

Read the neutral pass first. Use the same panel names for colour. Read left to right, then down. The following camera names take the `temple-` prefix except for numbered shot 2. **Use feet A–B in place of horse G–H** for the revised instep and toes. The wider inspection plates predate the final foot correction.

| Label | Sheet | First row | Second row |
| --- | --- | --- | --- |
| `temple.naos` | offer | table-fruit, seed, tear, crown | votive, votive-wrap, votive-leaves, votive-ribbon |
| `temple.relief` | horse | frieze-rider, horse-chest, horse-hoof, heel | grip, rein, superseded feet pair |
| `temple.relief` | bearing | rear hoof, loaded and raised forelegs | |
| `temple.relief` | feet | toes, race-step | |
| `temple.relief` | people | relief-face, grapple, wreath, relief-gift | relief-dancers, wrist, clasp, sash |
| Both labels in situ | east | 2 | |

The close offering shows lobed fruit, folded dry calyxes and torn peel. Pale pith separates clusters of seeds. The laurel crowns bear on turned pegs behind raised retaining lips. Four bindings clamp the plaited stems. Narrow stalks bend into the leaves. The two ribbons fall from the lower knot.

The horses now have a single surface through the barrel, haunch, shoulder, hock, cannon and fetlock. The raised heel in horse D is cropped at the bottom. Bearing shows the full contact on the ledge. The rider closes four fingers around the standing part of the rein. Its loose end bends over the thumb. The paired gestures place fingers around the partner's wrist or the rim of the wreath. The skirt gathers under the tilted sash. An early clay test revealed evenly spaced fingers and long toes with a ridge across the ankle. The revised wrist has a crossing thumb, bent knuckles and nails. The lower leg continues through the instep to the broad forefoot in one surface.

### Inspection settings

Use the dev pod, preset preview, seed 42, time 0 s and 1/60 s shutter. The stills use three indirect bounces. `build/temple-r3/open.bin` uses `POLIS_TEMPLE_SECTION=2` with `--only temple,effects`. The intact caches use `--only temple,sculpture,effects`. In the east context the court paving and population are omitted. See the full [assembly comparison](../../out/scratch/assembly85/pair-2.png) and [approach](../../out/scratch/union85/colour-b.png) for the light points in the doorway and the camera cut to the bronze bowl. The effects module owns the lights.

| Sheet | Width | Samples | Clay EV | Colour light / EV | Panel width |
| --- | ---: | ---: | ---: | --- | ---: |
| offer | 768 | 16 | −0.28 | 7 / +1.05 | 312 |
| horse, people | 768 | 14 | +1.46 | 7 / −0.94 | 326 |
| bearing | 672 | 16 | +1.47 | 7 / −0.94 | 278 |
| feet | 768 | 16 | +1.46 | 7 / −0.94 | 264 |
| east | 896 | 16 | 0 | 2 / 0 | 372 |

Use camera `temple-heel` for bearing with these world-space overrides.

| Panel | Eye | Target | Vertical field |
| --- | --- | --- | ---: |
| A | 87.383,95.231,−80.803 | 87.301,95.148,−81.132 | 31° |
| B | 87.921,95.300,−80.782 | 87.876,95.215,−81.174 | 43° |

The intact subset took 4.615 s to build. Use `build/temple-r3/release` and `build/temple-r3/final.bin` for current geometry. The earlier `closed.bin` supplies the wider plates. On the RTX A4500 the sixteen horse and paired gesture views took 2.477 s in clay and 2.904 s in colour, including setup and PNG.
