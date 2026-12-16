# Surface trials · round 1

The [material evaluator](../../src/gpu/materials.cuh) owns no placements. These are colour comparisons of existing assemblies. The [architecture](architecture.md), [props](props.md) and [terrain](terrain.md) builders supply construction views, clay and inventories for review. The comparisons below freeze the fixtures at the time of the shader trial, including the first version of the post foot. Later geometry changes belong to the builder's evidence.

## Same-camera comparisons

Read each row left to right, earlier pass then revised pass. Frames use 1280 × 720, six samples per pixel, two indirect bounces, seed 42, time 0 s, full shutter 1/60 s, denoising on, no exposure adjustment. Lighting 1 throughout except the golden-hour hill detail with lighting 7. The sheets use two 396-pixel columns.

| Sheet | Rows in order | Earlier pass and change to inspect |
| --- | --- | --- |
| [Coastal terrain](../../out/scratch/surfaces-r1/hills.png) | `1`, `terrain-ridges-face`, `terrain-hills-face`, `terrain-headlands-oblique`, `terrain-hills-detail` | First scrub pass left white flecks like snow and smooth ground close to the camera. The revision exposes less limestone, warms the bare soil, darkens the inland ranges before haze and adds fine gravel. Compare refs 1 and 7. |
| [Rock and earth](../../out/scratch/surfaces-r1/rock.png) | `terrain-spur-face`, `terrain-spur-detail`, `terrain-terraces-detail` | The earlier grid of dark pits gave way to oblique mineral beds, intermittent fissures, grain and irregular grit. Compare the coarse spur with the wall stones in refs 1, 5 and 7. |
| [Construction](../../out/scratch/surfaces-r1/construction.png) | `c-eave`, `d-course`, `f-shutter`, `k-foot`, `h-grip`, `r-scarf` | Original wood and wall shaders at left. Check end cuts against the hewn length, white salts on tile shoulders, loss of limewash, limestone bedding and the patinated disc behind the iron pull. Compare refs 2, 4, 5 and 6. A [native preview crop](../../out/scratch/surfaces-r1/end.png) from the second wood trial shows the radial splits at (275,12), 710 × 520. |
| [Goods](../../out/scratch/surfaces-r1/goods.png) | `cargo-a-face`, `water-a-face`, `clay-a-face`, `linen-a-face`, `linen-c-knot`, `case-d-cord` | Earlier fixture already includes the new timber but retains the older ceramic shader and uniform dry clay. The revision separates iron-rich freight jars, burnished slip and powdery throwing lines. Check alternating threads, staining and the strand surfaces on the crate grip against refs 3, 4 and 6. |

The [road and seabed sheet](../../out/scratch/surfaces-r1/verge.png) uses the same settings and a later terrain build. All six panels show the revision. Read across each row then down. The first three are `terrain-road-oblique`, `terrain-road-join`, `terrain-road-detail`. The worn track follows the shared `farmRoadZ` cut, blending into scrub through the drain. The last three are `terrain-seabed-detail`, `terrain-seabed-face`, `terrain-headlands-detail`. The refracted sand carries continuous growth patches and cross ripples, and the irregular splash line darkens the rock. The low road detail sees the lip of the crown. The join shows the full transition.

## Reproduction

Use the locked build in [the contract](../CONTRACT.md). The following caches were selected with `--load` on the development pod. For a fresh pod regenerate them via the listed builders. Rebuild fixtures that predate the appended `DRY_CLAY` material, as the scene header checks the material count.

| Selection | Geometry and saved camera record | Placement inventory |
| --- | --- | --- |
| `build/surfaces-r1/terrain.bin` | `--only terrain`, 6,508,573 triangles, [views](../../out/scratch/surfaces-r1/terrain.tsv) | [189,129 placements](../../out/scratch/surfaces-r1/terrain-labels.tsv) |
| `build/terrain-r2/inc.bin` | `--only terrain`, 6,999,047 triangles, [views](../../out/scratch/surfaces-r1/inc.tsv) | [188,041 placements](../../out/scratch/surfaces-r1/inc-labels.tsv) |
| `build/surfaces-r1/kit.bin` | `tests/architecture.cpp` round 1, 69,932 triangles, [views](../../out/scratch/surfaces-r1/kit.tsv) | [406 placements](../../out/scratch/surfaces-r1/kit-labels.tsv) |
| `build/surfaces-r1/fixture.bin` | `tests/props.cpp` round 2, 317,860 triangles, [views](../../out/scratch/surfaces-r1/props.tsv) | [184 placements](../../out/scratch/surfaces-r1/props-labels.tsv) |

For each fixture use `--quality preview --spp 6 --shot` with the corresponding comma-separated names. Assemble with `build/analyze sheet OUTPUT.png 2 396` and the two images of each named view in the order above. The initial construction cache, `kit-old.bin`, used the old material count with the same assembly and cameras. All larger source frames stay under `build/surfaces-r1/`.

## Native 4K and cost

The RTX A4500 rendered the following isolated views with `--quality final` at 3840 × 2160, 16 samples per pixel and two indirect bounces. Times are seconds per image. The last time includes postprocessing, download and PNG output, excluding startup. A complete city needs its own timing.

| View | Trace | PNG | Frame with PNG | Mean display luma ± SD |
| --- | ---: | ---: | ---: | ---: |
| `k-foot` original | 1.195 | 0.249 | 1.459 | 136.03 ± 45.01 |
| `k-foot` revised | 1.211 | 0.244 | 1.479 | 134.67 ± 47.98 |
| `linen-c-knot` revised | 0.988 | 0.294 | 1.299 | 183.37 ± 21.34 |

The [post crops](../../out/scratch/surfaces-r1/post-4k.png) are (1760,484), 624 × 472, original then revised. Display luma changes from 126.35 ± 18.33 to 99.77 ± 23.20. The [linen crop](../../out/scratch/surfaces-r1/linen-4k.png) is (1540,793), 721 × 496. All three frames measured 0.000% of pixels with all channels at or above 252. [Full statistics](../../out/scratch/surfaces-r1/stats.txt) include preview ridges, shutter and pots. The first 4K trial revealed soft fibres at this magnification. The reported rerun includes a filtered sub-millimetre layer.

Timber uses mesh-local +Y grain. Reused meshes take their variation from placement tint, so a change to placement indices cannot reseed the pattern. The instance transform carries model-space slopes into lighting space. A batch of identical meshes with identical tints can still repeat. Cloth weave and rope fibres are solid projections. They have no per-thread or per-knot UV coordinates. The close-ups use static fixture geometry. Sail motion, sculptural bronze and polished marble still need inspection in their consuming scenes.

# Surface trials · round 2

The [timber lookup](../../src/timber.hpp), [renderer upload](../../src/render.cu) and [materials](../../src/gpu/materials.cuh) at `b24bfce` change surface shading on existing assemblies. Review the [clay sheets](../../out/scratch/surfaces-r2/clay/) first, then the corresponding [colour sheets](../../out/scratch/surfaces-r2/colour/). The [paired crops](../../out/scratch/surfaces-r2/paired/) also put clay first. Cameras and geometry are identical within each pair. Use the two source label tables below for inventory counts. This pass adds no geometry.

## How to read the sheets

Read A–D across the top row then the lower row. The common settings were an RTX A4500 on the development pod, seed 42, three indirect bounces, a centred 1/60 s shutter and time zero except the two rim studies. The 1280 × 720 fixtures use morning lighting and 0 EV, shown at 441 pixels per panel. See [clay settings](../../out/scratch/surfaces-r2/clay-time.log) and [colour settings](../../out/scratch/surfaces-r2/colour-time.log). The logs also include the two discarded clay tests `houses-room-join` and `ships-below-join`. Two concurrent batches interleave at `zn-fillet` and `market-pottery-face` in the colour log. Use the path on the PNG line to identify the frame.

**Construction fixture** · `build/architecture-r3/kit.bin`, 129 meshes, 174,387 triangles and 740 instances. [Labels](../../out/scratch/surfaces-r2/labels.tsv) and [poses](../../out/scratch/surfaces-r2/views.tsv). Eight clay and twenty colour samples per pixel. The order matches the [construction review](architecture.md#round-3-evidence).

| Sheet | A | B | C | D | Main labels |
| --- | --- | --- | --- | --- | --- |
| kit1 | a-face | b-oblique | c-eave | d-course | test.gable, test.open, test.shutter |
| kit2 | e-door | h-grip | zf-sill | f-shutter | test.open, test.shutter |
| kit3 | n-closed | zc-reverse | zd-shoe | ze-bolt | test.closed |
| kit4 | g-pivot | m-arm | zh-pivot | zi-shutter | test.closed, test.shutter |
| kit5 | i-porch | j-brace | k-foot | zj-knee | test.post, test.lean |
| kit6 | l-ridge | o-end | p-tiles | y-side | test.gable, test.lean |
| kit7 | z-seat | zg-plate | za-apron | zb-closure | test.lean |
| kit8 | q-bay | s-ties | t-purlin | v-ridge | test.bay, test.post |
| kit9 | r-scarf | u-foot | w-tenon | x-heel | test.bay |
| kit10 | zk-bearing | zl-housing | zm-track | zn-fillet | test.post, test.open, test.lean |

`test.support` supplies the fixture's ground, cut walls and supports, visible on kit1A, kit5A–B, kit6D, kit7A and kit8A.

**Thirteen-module city** · `build/coord-city-a/city.bin`, 23,608 meshes, 23,872,119 triangles and 1,044,225 placements. [Labels](../../out/scratch/surfaces-r2/city-labels.tsv) and [poses](../../out/scratch/surfaces-r2/city.tsv). Six clay and fourteen colour samples per pixel. Labels identify the subjects of these material checks. Adjacent pieces can overlap.

| Sheet | A | B | C | D | Main labels |
| --- | --- | --- | --- | --- | --- |
| city1 | market-pottery-face | market-trestle-oblique | potters-board-face | potters-jars-face | market.hydria, market.jars, market.trestles, potters.trestle, potters.unfired, potters.amphora |
| city2 | houses-door-oblique | houses-window-face | houses-floor-face | potters-shutter-face | houses.entry, houses.shutter, houses.loft, houses.gallery, potters.shutters |
| city3 | theatre-platform-oblique | theatre-benches-rim | theatre-roof-oblique | walls-gallery-join | theatre.platform, theatre.benches, theatre.roof, walls.gallery |
| city4 | ships-left-join | ships-plank-oblique | harbour-freight-oblique | harbour-quay-detail | ships.left, ships.plank, harbour.freight, harbour.quay |
| city5 | houses-food-face | houses-food-oblique | houses-food-join | houses-food-detail | houses.bench, houses.meal, houses.jars |
| city6 | walls-hatch-join | theatre-platform-detail | ships-berth-detail | ships-work-detail | walls.hatch, theatre.platform, ships.berth, ships.work |

**Numbered views** · num1 covers 1–4, num2 covers 5–8. Source size 1536 × 864, six samples at −0.6 EV in clay, sixteen at default exposure in colour. Use the registered shots including their light presets. Keep 3, 4 and 8 unchanged. Override the following lenses for the [integration studies](../HANDOVER.md#thirteen-modules-and-the-cut-from-cargo-to-clay).

| Shot | Eye | Aim | Vertical field |
| --- | --- | --- | ---: |
| 1 | 12,46,466 | −42,−29,0 | 32.7° |
| 2 | 123,88.1,−57 | 96,90.4,−80 | 32.2° |
| 5 | −141,48,−75.5 | −121,35.5,−41 | 41.5° |
| 6 | 138,3.17,168.9 | 113,1.84,175.6 | 40.5° |
| 7 | −262,126.5,−166 | −139,25,68 | 52° |

The [rim study in clay](../../out/scratch/surfaces-r2/clay/rim.png) and [in colour](../../out/scratch/surfaces-r2/colour/rim.png) shows harbour.freight on the left and potters.unfired on the right. Use the two refined poses, fields of view, focus and aperture in the handover, shot 6 at 431/30 s, shot 4 at 432/30 s. These separate stills use 1152 × 648, six samples at −0.6 EV in clay and 24 samples at 0 EV in colour.

## Changes visible in the comparisons

- The [first grip](../../out/scratch/surfaces-r2/trials/first-ring.png) showed an overly broad pale mark around the handle. In kit2B the wear now falls towards the lower arc of the ring. In kit4C–D follow the grain up the leaf, across the battens and along the jamb. In kit8C and kit9C compare the end of the peg with the packing beneath it. In city5C and city6D the broad faces of the bench rail and ship seat now show grain along their length.
- The [first limestone pass](../../out/scratch/surfaces-r2/trials/paving.png) lost too much warmth in the seats. The final block tints retain lighter calcite on worn lips, less pink across the rows and stronger bleaching close to the water. The marble branch keeps its earlier palette and vein strength. The material does not change the physical depth of the joints.
- Compare the [original rim study](../../out/scratch/surfaces-r2/before/rim.png), [intermediate firing](../../out/scratch/surfaces-r2/trials/fired.png) and [last pass](../../out/scratch/surfaces-r2/colour/rim.png). Dry clay retains the wheel marks in the mesh and a finer thrown surface with paler lips. A tall fired body has mineral bloom at packing height and extra salt near sea level. Low courses use the tile batch and irregular runoff patches. This shape test is approximate. A squat jar or tall architectural terracotta can select the other treatment.
- [Earlier and revised crops](../../out/scratch/surfaces-r2/detail/) are left and right at source resolution. Use the matching file in [paired](../../out/scratch/surfaces-r2/paired/) for clay and revised colour. The numbers below are left, top, width and height in pixels. All use the same camera and sample settings as their source sheet. The city evidence spans separate work on water by the sea owner. Exclude water and reflections when judging the material changes.

| Camera | Crop | Camera | Crop |
| --- | --- | --- | --- |
| zh-pivot | 170 91 532 424 | zi-shutter | 86 306 583 344 |
| zk-bearing | 407 0 572 319 | p-tiles | 498 138 738 463 |
| theatre-benches-rim | 116 79 622 442 | harbour-freight-oblique | 231 52 617 435 |
| potters-board-face | 286 73 694 508 | walls-hatch-join | 134 119 639 408 |

## Patch checks

Use `build/analyze crop INPUT.png OUTPUT.png X Y WIDTH HEIGHT`, then `build/analyze stats`. The values below are mean HSV saturation in percent from the [1672 × 941 originals](../../out/scratch/surfaces-r2/target.txt), [baseline city](../../out/scratch/surfaces-r2/before.txt) and [revised city](../../out/scratch/surfaces-r2/colour.txt). The two rendered columns use the same 1536 × 864 regions. The references have different geometry, light and framing, so several patches include neighbouring surfaces or shadow.

| Subject | Reference crop | City crop | Reference | Before | Revised |
| --- | --- | --- | ---: | ---: | ---: |
| 1 shed roofs | 281 391 220 32 | 304 341 169 26 | 31.6 | 46.9 | 42.2 |
| 2 temple flags | 312 746 462 86 | 308 716 408 86 | 30.4 | 30.9 | 28.6 |
| 3 portico roof | 416 373 682 18 | 320 476 558 14 | 53.1 | 58.0 | 49.7 |
| 3 freight | 1503 613 148 175 | 1377 578 144 179 | 59.5 | 55.0 | 48.1 |
| 4 jamb | 335 216 51 432 | 284 211 33 327 | 48.4 | 44.8 | 43.5 |
| 4 drying pots | 11 591 194 118 | 37 675 216 135 | 42.7 | 56.6 | 44.9 |
| 4 fired jars | 521 515 116 185 | 408 526 125 121 | 52.6 | 62.6 | 57.9 |
| 5 benches | 41 700 542 189 | 19 687 539 151 | 26.8 | 26.4 | 27.3 |
| 5 stage roof | 862 287 691 34 | 794 279 563 31 | 43.0 | 51.8 | 44.9 |
| 6 hull and gear | 294 459 309 61 | 279 435 265 46 | 29.5 | 36.6 | 35.2 |
| 6 cargo jars | 1478 550 97 91 | 1154 607 138 52 | 38.3 | 65.9 | 45.2 |
| 6 quay flags | 1048 545 131 85 | 1003 505 111 78 | 12.7 | 36.1 | 22.2 |
| 7 roofs | 520 431 146 22 | 473 489 74 20 | 60.2 | 61.2 | 57.5 |
| 8 near vessel | 230 752 108 97 | 263 653 78 144 | 30.8 | 40.3 | 40.2 |

The cargo patch in 6 moved from display RGB 185/100/63 to 198/139/110 against 205/153/128. The quay patch contains high-chroma debris and shadows. Its revised median saturation is 14%, near the reference median of 11%. The shared morning light leaves the shop and ships much darker than their references. In 4 the shaded drying pots average 78/51/43 against 157/114/93. The cart in 3 loses saturation, and coloured variation in the theatre seats is still narrower than the target. The material tests keep the lighting and grade fixed.

## Native grain and load cost

The [4K log](../../out/scratch/surfaces-r2/native.log) covers the clay, earlier colour and revised colour batches in that order. The [crop statistics](../../out/scratch/surfaces-r2/native.txt) are measured on the unscaled source rectangles. Use `--w 3840 --spp 16 --bounces 3` for colour, `--clay --spp 6` for clay. The dim interior of `houses-food-join` has an additional +1.5 EV in all three 4K renders. Its main city sheet stays at 0 EV. All four comparisons used the shared slotted A4500. Other jobs were also running, so these times include contention. They describe the trials and cannot isolate the shader's execution cost.

| Camera | Crop | Before / revised seconds with PNG | Crop display luma mean ± SD, before → revised |
| --- | --- | ---: | ---: |
| [h-grip](../../out/scratch/surfaces-r2/native/h-grip.png) | 1956 840 667 769 | 4.749 / 5.094 | 29.02 ± 10.70 → 44.44 ± 21.05 |
| [w-tenon](../../out/scratch/surfaces-r2/native/w-tenon.png) | 1564 1035 753 524 | 3.627 / 4.457 | 105.14 ± 31.97 → 110.83 ± 27.74 |
| [ships-work-detail](../../out/scratch/surfaces-r2/native/ships-work-detail.png) | 1518 993 746 450 | 14.112 / 10.176 | 71.00 ± 25.90 → 85.28 ± 32.58 |
| [houses-food-join](../../out/scratch/surfaces-r2/native/houses-food-join.png) | 1748 1061 692 466 | 13.137 / 13.464 | 38.90 ± 9.01 → 40.92 ± 7.95 |

At renderer construction, the host groups connected timber within each mesh by corners on a 0.1 mm grid. The leading direction of the vertex covariance gives each cut its own longitudinal grain. The shader transforms this frame to metres under the instance scale. It uses the member ends and edges for local wear and the physical position of the nearby ring for polish on the panel. Placement identifiers only index fittings. Local dimensions, centre and placement tint vary the grain, which travels with the object. The sea evaluator can still use the local Y fallback without a lookup. Static analysis and upload do not repeat on frame updates.

The fixture gave 223 pieces and six matched panels for six pulls, using 0.2 MiB. The thirteen-module cache gave 20,000 pieces and 5,228 matched panels for 5,228 pulls, using 27.3 MiB. Preparation and upload took 0.497–0.591 s in the 4K city trials. The scene cache format is unchanged.

Pieces that share an exact corner can join, and a curved strake still gets one overall direction. Strongly changing the relative pose of a pull and panel after construction would leave the abrasion at its initial place on the panel. The very close iron arc and wooden pegs retain soft shading and visible low-sided geometry. Identical instances with identical local dimensions and tint can repeat. The numbered survey uses an earlier city cache without the later trees or lighting additions.
