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

# Surface trials · round 3

The [material evaluator](../../src/gpu/materials.cuh) changes colour, roughness, sheet transmission and shading normals. Geometry, cameras, placement labels, lighting, motion and the colour transform are held fixed within each comparison. The material pass owns no placement labels. Review the visible material on the assemblies below. The individual builders cover their entire inventories and load paths.

### Paired stills

Read across then down, A–D on each sheet. View the [city clay](../../out/scratch/surfaces-r3/clay/), [revised ship clay](../../out/scratch/surfaces-r3/deck-grey/) and [clay time samples](../../out/scratch/surfaces-r3/time/) before the corresponding [city colour](../../out/scratch/surfaces-r3/colour/), [revised ship colour](../../out/scratch/surfaces-r3/deck-colour/) and colour time samples. Within each set the names match. For time samples exchange the prefix `clay-` for `colour-`. Compare the [eight originals](../../refs/) with both context sheets. Use the earlier trials and [native triples](../../out/scratch/surfaces-r3/native/) after those pairs.

The [city inventory](../../out/scratch/surfaces-r3/labels.tsv) and [cameras](../../out/scratch/surfaces-r3/views.tsv) come from the nineteen-module assembly in `build/terrain-r5/scene.bin`. Its 27,825 meshes hold 37,702,038 unique triangles for 1,688,307 placements and 84 lights. The [updated ship inventory](../../out/scratch/surfaces-r3/ship-labels.tsv) and [cameras](../../out/scratch/surfaces-r3/ship-views.tsv) use the separate `terrain,harbour,ships,life` assembly frozen from `build/ships-r2/scene.bin` into `build/surfaces-r3/ship.bin`. Its 18,849 meshes hold 15,612,721 triangles for 480,685 placements with no lamps. The two assemblies differ in ship construction. Refer to [ships](ships.md) for details of its later fittings. Compare changes in surface response within an assembly.

| Sheet | A | B | C | D |
| --- | --- | --- | --- | --- |
| survey1 | ships-berth-face | ships-berth-oblique | ships-berth-join | ships-berth-detail |
| survey2 | ships-work-face | ships-work-detail | ships-rudders-join | ships-furl-detail |
| survey3 | houses-food-face | houses-food-join | market-trestle-oblique | walls-hatch-join |
| survey4 | theatre-benches-face | theatre-benches-rim | theatre-benches-join | theatre-benches-detail |
| survey5 | harbour-quay-oblique | harbour-quay-detail | potters-stairs-detail | acropolis-court-detail |
| survey6 | temple-order-face | temple-order-oblique | temple-order-join | temple-order-detail |
| survey7 | harbour-freight-oblique | ships-film-431 | potters-jars-face | potters-board-face |
| survey8 | cloth-mantle-face | cloth-mantle-detail | cloth-chiton-face | cloth-chiton-oblique |
| survey9 | cloth-stair-wind | cloth-stair-reverse | market-madder-face | market-linen-detail |
| survey10 | life-helmsman-face | life-helmsman-detail | life-porter-oblique | life-amphora-detail |
| survey11 | animals-donkey-oblique | animals-pack-join | animals-goat-oblique | animals-horn-detail |
| context1 | 1 | 2 | 3 | 4 |
| context2 | 5 | 6 | 7 | 8 |
| port1 | 6 | ships-quarter-berth | ships-berth-detail | ships-berth-join |
| port2 | ships-work-face | ships-work-detail | ships-furl-detail | ships-quarter-inbound |
| port3 | ships-film-431 | ships-coils-detail | life-helmsman-face | life-helmsman-detail |

### Where to inspect each surface

Numbers followed by letters below identify panels in the survey. The last column identifies the wider setting. Distant and occluded parts require the inspection camera in the previous table.

| Placement | Use and contact | Panels | Setting |
| --- | --- | --- | --- |
| `ships.berth` | Rubbed rail at boarding point, iron-red and pale bands below the painted eye | 1A–D, port1A–D | 6 |
| `ships.inbound` | Bow paint and wet band in direct light on the arriving hull | port2D | 1 |
| `ships.work` | Seat bearing against frame, sweep crossing the seat | 2A–B, port2A–B | 6 |
| `ships.rudders` | Lashing carried around a timber block | 2C | 6 |
| `ships.furl` | Bunched sail around its ties | 2D, port2C | 6, 8 |
| `ships.coils` | Surface strands catching light in a turn | port3B | 6 |
| `ships.freight` | Jars at the boarded landing and in the hold | 1C, port1D | 6 |
| `houses.bench` | Working edge below the basket, end grain on a cut | 3A–B | 1, 7 |
| `market.trestles` | Boards bearing bowls and overhanging linen | 3C | 3 |
| `walls.hatch` | Rubbed rail at the hinge and ladder stiles | 3D | 1 |
| `theatre.benches` | Chalky fronts, pits and dirt in the recess under the next step | 4A–D | 5 |
| `harbour.quay` | Chipped face over wet courses and standing surface near the jars | 5A–B, 7A | 6 |
| `potters.flight` | Timber step and stringer bearing | 5C | 4, 7 |
| `acropolis.court` | Stone edges turning into dark joints | 5D | 2 |
| `temple.order` | Mineral seams around flutes, joins between drums and the capital | 6A–D | 2 |
| `harbour.freight` | Fired jars with lashings, handles and woven stands | 7A–B, port3A | 6 |
| `potters.amphora` | Fired jar on its fibre ring in shade | 7C | 4 |
| `potters.unfired` | Throwing lines on pale drying ware, unchanged comparison | 7D | 4 |
| `potters.trestle` | Bearing under the drying board | 7D | 4 |
| `cloth.mantle` | Mended panel and doubled hem close to the wall | 8A–B, 9A–B | 4 |
| `cloth.chiton` | Light across folds hanging from the shoulders | 8C–D, 9A–B | 4 |
| `market.madder` | Backlit edge and hanging fringe | 9C | 3 |
| `market.linen` | Threads over the table edge and loose ends | 9D | 3 |
| `life.helmsman` | Hand on the tiller, motion blur in 10B, stationary shutter in port3D | 10B, port3D | 1 |
| `life.porter` | Tunic folds and exposed limbs under load | 10C | 6 |
| `life.amphora` | Skin against a fired handle and rope | 10D | 6 |
| `animals.donkey` | Hide under the basket straps | 11A–B | 3 |
| `animals.goat` | Short coat on muzzle and longer hairs at neck | 11C–D | inland road |

The two cameras named `life-helmsman-face` look into the forward timber at this time. Inspect the hand using the detail camera. The stair laundry and the painted bow have additional [four-moment samples](../../out/scratch/surfaces-r3/time/) from the occupied city. In each sheet the camera is named in the filename and the four times are 0, 0.47, 1.17 and 2.08 seconds. The abrasion keeps its position relative to the eye as the hull moves. The folds and hem move in front of the stairs. The samples leave intervening motion and possible shimmer unresolved.

### Method and revisions

All runs used the development pod's A4500 and the shared release build. Save a copy of `build/render` before each change. The original instance lookup and its fitted axes stay intact. The frozen executables in `build/surfaces-r3` are `old`, `try1`, `try2` and `candidate`. Load the cache for each set, retain the default denoiser and pass the camera names to `--shot` separated by commas. Use `--seed 42 --time 0 --bounces 3` except for the stated time samples. The name `ships-film-431` supplies a lens and pose, with the world held at zero. Clay uses six samples per pixel, morning illumination and −0.65 EV. Colour uses 0 EV and each registered lighting number. Inspection presets are 1 except for `ships-film-431` at 6. All shutters are centred.

| Set | Resolution | Colour spp | Shutter | Sheet columns × panel width |
| --- | --- | ---: | --- | --- |
| survey | 1280 × 720 | 14 | 1/60 s | 2 × 456 |
| context | 1664 × 936 | 18 | 1/60 s | 2 × 580 |
| port | 1280 × 720 | 14 | zero | 2 × 450 |
| time | 1280 × 720 | 14 | 1/60 s | 2 × 458 |
| native | 3840 × 2160 | 14 | same as its assembly | 3 × 720 |

The [original city trials](../../out/scratch/surfaces-r3/baseline/) and [original ship trials](../../out/scratch/surfaces-r3/deck-before/) preserve the same cameras. The latter uses the port order. On the former, trial1 shows 6, 1C, 1D and 2B. Trial2 shows 6B, 4B, 5B and 5D. Trial3 shows 7B, 7C, 8A and 8D. Trial4 shows 10B, 11C, 11D and 9C. Here 6 by itself denotes numbered shot 6 at the context settings. For the [first](../../out/scratch/surfaces-r3/first/) and [second](../../out/scratch/surfaces-r3/second/) experiments even shot 6 uses the survey settings. Trial panels use 486 px.

- The [first surface test](../../out/scratch/surfaces-r3/first/trial1.png) cut conspicuous light streaks into the thwarts. The [second](../../out/scratch/surfaces-r3/second/trial1.png) limits the polished area to parts of the bearing face and breaks up the scores. Shell wear follows the plank rise in the builder's coordinate system. The scale and spacing of the fastening stations drive traces of runoff. Old discolouration stays in local space. The fresh wet film reacts to world height and lowers roughness near sea level.
- The [first stone pass](../../out/scratch/surfaces-r3/first/trial2.png) gave sound flags as many dark pits as the broken edges. The [next](../../out/scratch/surfaces-r3/second/trial2.png) reduced the count and made the deepest losses prefer rounded edges and recessed surfaces. Irregular mineral boundaries split into fine veins around the marble drums. Darkening in the final stone pass depends on shelter and the builder's bedding tints.
- The [second jar pass](../../out/scratch/surfaces-r3/second/trial3.png) traded large white patches for conspicuous horizontal bands. In the final pass a varied throwing pitch, broken slip and fine directional deposits share the surface. Firing variation comes from the instance tint. The final weave follows multiple projections, with fewer broad stains and more transmission in light linen. The [skin and hide trial](../../out/scratch/surfaces-r3/second/trial4.png) added relief to both. The final skin pass softens it at the hand.

### Native crops, target checks and performance

Each [native comparison](../../out/scratch/surfaces-r3/native/) contains three unscaled 720 × 520 crops, from left to right clay, original colour and revised colour. Origins are upper left on the 3840 × 2160 images. The [crop statistics](../../out/scratch/surfaces-r3/native-stats.txt) use `neutral`, `previous`, `refined` for the inspections and `cost-neutral`, `cost-0`, `cost-1` for the numbered lenses. Both additional crops reuse the indicated source frame.

| Comparison | Panel | X, Y | Detail |
| --- | --- | --- | --- |
| [city-4](../../out/scratch/surfaces-r3/native/city-4.png) | context1 D | 1710, 139 | Patch, hems and thinner cloth against the sky |
| [city-5](../../out/scratch/surfaces-r3/native/city-5.png) | context2 A | 163, 1615 | Worn seats, flecks of grit and bright edges |
| [city-6](../../out/scratch/surfaces-r3/native/city-6.png) | context2 B | 825, 1137 | Quayside shadow and wet patches on older hull |
| [ships-berth-detail](../../out/scratch/surfaces-r3/native/ships-berth-detail.png) | port1 C | 1245, 1160 | Eye fastener and painted edge |
| [paint](../../out/scratch/surfaces-r3/native/paint.png) | port1 C | 2360, 1410 | Two coats worn through to wood |
| [ships-film-431](../../out/scratch/surfaces-r3/native/ships-film-431.png) | port3 A | 1460, 956 | Mineral residue below the lashing |
| [ships-work-detail](../../out/scratch/surfaces-r3/native/ships-work-detail.png) | port2 B | 1588, 915 | Seat, worn fibres and cut edge |
| [life-helmsman-detail](../../out/scratch/surfaces-r3/native/life-helmsman-detail.png) | port3 D | 1645, 490 | Exposed skin over the knuckle |
| [theatre-benches-rim](../../out/scratch/surfaces-r3/native/theatre-benches-rim.png) | 4B | 920, 932 | Broad bearing surface |
| [lip](../../out/scratch/surfaces-r3/native/lip.png) | 4B | 632, 1443 | End of a worn stone and the joint below it |
| [temple-order-oblique](../../out/scratch/surfaces-r3/native/temple-order-oblique.png) | 6B | 1515, 602 | Branching veins between two drum joints |
| [cloth-mantle-detail](../../out/scratch/surfaces-r3/native/cloth-mantle-detail.png) | 8B | 1368, 861 | Interlocked threads continuing over a fold |

The C++ analyser measured [six patches](../../out/scratch/surfaces-r3/measure.txt) using the unscaled reference images and 1664 × 936 contexts. Each linked strip reads reference, original, revised. Figures are display luma mean ± SD, then mean HSV saturation in percent. Coordinates are X, Y, width, height. Patches cover similar materials in different images. Geometry, shadow and nearby objects affect the numbers.

| Patch | Reference rectangle | City rectangle | Reference | Original | Revised |
| --- | --- | --- | --- | --- | --- |
| [2 flags](../../out/scratch/surfaces-r3/meter/stone.png) | 312 746 462 86 | 693 780 254 73 | 173.9 ± 28.8, 30.4 | 174.6 ± 15.7, 31.9 | 171.5 ± 21.8, 28.9 |
| [4 linen](../../out/scratch/surfaces-r3/meter/tunic.png) | 919 375 50 70 | 917 155 41 85 | 188.5 ± 21.5, 20.1 | 146.7 ± 8.2, 30.0 | 153.0 ± 7.1, 22.6 |
| [5 seats](../../out/scratch/surfaces-r3/meter/seats.png) | 41 700 542 189 | 19 687 539 151 | 149.0 ± 36.3, 26.8 | 172.6 ± 24.6, 29.2 | 162.4 ± 30.6, 26.3 |
| [6 hull](../../out/scratch/surfaces-r3/meter/ship.png) | 328 514 312 93 | 335 514 322 96 | 73.2 ± 37.4, 28.3 | 44.2 ± 23.9, 27.1 | 50.9 ± 23.4, 24.7 |
| [6 cargo](../../out/scratch/surfaces-r3/meter/jars.png) | 1478 550 97 91 | 1256 671 67 54 | 162.2 ± 32.0, 38.3 | 143.7 ± 21.7, 46.6 | 150.3 ± 22.4, 45.1 |
| [6 quay](../../out/scratch/surfaces-r3/meter/quay.png) | 1048 545 131 85 | 1092 580 88 62 | 173.7 ± 33.9, 12.7 | 184.3 ± 17.0, 17.7 | 178.2 ± 23.6, 16.9 |

The [4K city pair](../../out/scratch/surfaces-r3/pair.log) ran with 1 MiB of GPU memory occupied before each colour batch. For 6, 5 and 4 in order the original frames took 7.575, 11.173 and 10.007 s including PNG. Revised times were 7.759, 11.326 and 10.111 s. The three frames together went from 28.755 to 29.196 s. The [short alternating test](../../out/scratch/surfaces-r3/abba.log) covered 6, 2, 5 and 4 at 1280 × 720, 10 spp and three bounces, twice per executable. Summed frame times including PNG were 3.562, 3.571, 3.559 and 3.542 s in original, revised, revised, original order. The [other 4K batches](../../out/scratch/surfaces-r3/native.log) overlap unrelated pod activity and an occupied-city batch. Their 6.369–21.260 s frame times include contention. These runs measure stills on the shared development card.

Raw logs cover [city clay](../../out/scratch/surfaces-r3/clay.log), [original city](../../out/scratch/surfaces-r3/baseline.log), [revised city](../../out/scratch/surfaces-r3/colour.log), [ship clay](../../out/scratch/surfaces-r3/deck-grey.log), [original ship](../../out/scratch/surfaces-r3/deck-before.log), [revised ship](../../out/scratch/surfaces-r3/deck-colour.log) and [time samples](../../out/scratch/surfaces-r3/time.log).

### Remaining limits

The sun catches the incoming ship in port2D, while the visible side of the moored hull in 6 stays darker and less varied than in the original reference. The earlier hull has angular islands of exposed wood. The later paint still shows a step between adjoining sections in the native crop. Wetting uses mean sea level with local variation, so it cannot follow an individual splash. The shell approximation assumes the near-water, longitudinal meshes of this assembly. Narrow paint strips and differently oriented parts can miss it. Fixed stone keeps a world projection. Cut edges remain as straight as the geometry allows. Some seat faces have broad dark patches. Stone lips, the doubled hem and the hand still show angular silhouettes. The laundry is less saturated but remains darker than in 4. Identical jar meshes with identical instance tint can repeat. The cargo shoulders remain pinker and less varied than in 6. See the [column](../../out/scratch/surfaces-r3/details/marble-ref.png), [seat](../../out/scratch/surfaces-r3/details/seats-ref.png), [hull](../../out/scratch/surfaces-r3/details/ship-ref.png) and [jar](../../out/scratch/surfaces-r3/details/jars-ref.png) reference details for comparison.

# Surface trials · round 4

The [shared material change](../../src/gpu/materials.cuh) in `4604a00` uses existing meshes, transforms, lighting, sea and cameras. Compare [reference 1](../../refs/ref1.png) for the harbour approach, [6](../../refs/ref6.png) for unloading and [8](../../refs/ref8.png) for the two moored boats. The crop checks use the original reference 6. I also checked the eight paired studies in [assembly37](../../out/scratch/assembly37/) and the [rough sequence](../../out/scratch/rough/). The [earlier galley](../../out/scratch/galleys-r2/colour/), [merchant assembly](../../out/scratch/ships-r2/check-colour.png) and [water study](../../out/scratch/sea-r4/colour/live.png) identify the contacts.

### Panel key

Use the [clay directory](../../out/scratch/surfaces-r4/clay/) first, including its [nine detail panels](../../out/scratch/surfaces-r4/clay/native.png). Then open the equally named [colour sheets](../../out/scratch/surfaces-r4/colour/). Read left to right, then down. A–D mark the four positions on a two-by-two sheet. Every sheet in the table is a PNG. The [before directory](../../out/scratch/surfaces-r4/before/) holds previous-material controls for galley1–4, city1–7, feet, film and stroke. The [native comparisons](../../out/scratch/surfaces-r4/native/) include both material passes.

| Sheet | Labels by position | Registered views in panel order |
| --- | --- | --- |
| galley1 | A `galleys.hull`, B–D `galleys.steering` and C–D `life.helm` | galleys-hull-stern, galleys-steering-detail, galleys-steering-grip, life-helm-detail |
| galley2 | `galleys.rowers`, `galleys.banks`, `galleys.oars` and `galleys.hull` upper decking | galleys-rowers-face, oblique, join, detail |
| galley3 | A–B `galleys.hull`, C `galleys.banks` and `galleys.oars`, D `galleys.hauled` | galleys-hull-oblique, galleys-hull-detail, galleys-banks-detail, galleys-hauled-frames |
| galley4 | `galleys.oars`, `galleys.banks`, `terrain.sea` | galleys-oars-oblique, detail, blades, water |
| below | A `galleys.hauled`, B `galleys.banks`, C `galleys.oars`, D `galleys.hull` | galleys-hauled-frames, galleys-banks-detail, galleys-oars-water, galleys-hull-keel at raised exposure |
| feet | `galleys.rowers` and `galleys.banks` at the footrests | galleys-bottom-6, galleys-feet-6 at 1.8 s |
| stroke | `galleys.oars` and `terrain.sea` | galleys-oars-cycle fixed at 9.6, 10.2, 10.5, 10.8, 11.4, 11.96666667 s |
| film | `galleys.hull`, `galleys.steering`, `galleys.rowers`, `galleys.oars`, `terrain.sea` | galleys-film-288, 306, 324, 342, 359 at their frame times in seconds (frame / 30), then galley3 A at 0 s |
| contact | Rows 1–4 `galleys.hull` bow, `galleys.steering` starboard, port, `ships.berth` loading gate and lower strakes. All meet `terrain.sea` | Paired time samples below |
| city1 | A `ships.berth`, `ships.rudders`, `harbour.freight`. B–D `ships.berth` including the painted eye, rack and deck | 6, ships-quarter-berth, ships-berth-detail, ships-berth-join |
| city2 | `ships.inbound`, `ships.roads`, `ships.east`, `ships.west`, each with `ships.rudders` | ships-quarter-inbound, roads, east, west |
| city3 | A–B `ships.rudders` and `ships.berth`, C–D `ships.work` exterior, seat and stowed sweeps | ships-rudders-face, ships-rudders-detail, ships-work-face, ships-work-detail |
| city4 | `harbour.freight` jar group, opposite side, toe against packing, handles under lash | harbour-freight-face, oblique, join, detail |
| city5 | A–B `ships.freight`, C `life.amphora`, D `harbour.freight` | ships-rack-oblique, ships-freight-detail, life-amphora-detail, ships-film-431 at 0 s. The 4K detail uses 14.36666667 s |
| city6 | A–B `market.amphorae`, C–D `potters.amphora` | market-freight-face, market-freight-detail, potters-jars-face, potters-jars-detail |
| city7 | Harbour, market, workshop, dusk boats at the registered city lenses | 1, 3, 4, 8 |
| follow1 | `ships.stair`, `ships.offing`, `ships.left`, `ships.right` | ships-quarter-stair, ships-quarter-offing, ships-left-face, ships-right-face |
| follow2 | `ships.fishing`, `ships.work`, `galleys.hauled`, `galleys.hull` | ships-fishing-face, ships-work-oblique, galleys-hauled-face, galleys-hull-join |

For contact, override position, target and vertical field of view below with zero aperture. Each tracking pair advances X by 1.08 m in 0.9 s, moving both the camera and its aim with the galley. The final pair stays on the quay. The galley views use the [sea study](sea.md) coordinates, with the extra tracking sample at the bow.

| Row | Lighting | First eye | First aim | Vertical | Right sample |
| --- | --- | --- | --- | --- | --- |
| Bow | 1 | −66.8, .88, 213.82 | −69.5, .06, 210 | 30° | .9 s, tracking |
| Starboard | 1 | −104.4, 1.08, 214 | −102.35, .06, 212.35 | 29° | .9 s, tracking |
| Port | 1 | −104.41, 1.19, 205.96 | −102.36, 0, 207.67 | 29° | .9 s, tracking |
| Trader | 6 | 129.5, 1.20, 170.3 | 126.56, .69, 174.1 | 30° | 1.8 s, fixed |

### Source and settings

Two frozen caches on the development pod keep the camera and geometry identical within each comparison.

- G uses `build/galleys-r2/harbour.bin`, the [inventory](../../out/scratch/surfaces-r4/galley.tsv) and [cameras](../../out/scratch/surfaces-r4/galley-views.tsv) for terrain, harbour, ships, galleys and life. 18,963 meshes, 16,935,803 unique triangles and 484,312 instances. As in the sea study, this grip predates the additional geometry at the upper steering hand.
- C uses `build/surfaces-r4/city.bin`, a copy of the updated `build/harbour-r2/city.bin`. The full [inventory](../../out/scratch/surfaces-r4/city.tsv) and [cameras](../../out/scratch/surfaces-r4/city-views.tsv) cover the nineteen modules, with 28,110 meshes, 40,921,018 unique triangles, 1,727,250 instances and 84 lamps. Ships use their round 2 geometry.

Frozen renderers under `build/surfaces-r4/` are `old` and `checked`, with [checksums](../../out/scratch/surfaces-r4/shaders.txt). The sea already includes the galley floor and blade work of `06272f0` in both. Seed 42, three indirect bounces, default denoiser. Times are 0 s unless specified above. In paired columns the first value is clay and the second is colour. Previous colour uses the same settings as revised colour. Clay bypasses the shared material response.

| Sheet | Cache | Resolution | Samples | Exposure EV | Shutter s |
| --- | --- | --- | --- | --- | --- |
| galley1–4 | G | 1280 × 720 | 6 / 16 | −.45 / +.25 | 0 |
| city1–7 | C | 1280 × 720 | 6 / 16 | −.65 / 0 | 1/60 |
| stroke, film A–E | G | 1152 × 648 | 6 / 15 | −.55 / 0 | 0 |
| feet | G | 1152 × 648 | 6 / 15 | +.85 / +2.02 | 0 |
| below | G | 1088 × 612 | 9 / 20 | +2.84 / +4.03 | 0 |
| contact | G | 1136 × 639 | 6 / 16 | −.56 / +.25 | 1/60 |
| follow1–2 | C | 1088 × 612 | 6 / 13 | −.56 / 0 | 1/60 |
| native | G for galley, C for city | 3840 × 2160 | 5 / 14 | −.55 / 0 | 0 for G, 1/60 for C |

Raw logs in the [evidence directory](../../out/scratch/surfaces-r4/) use `clay`, `before`, `colour` for the first two groups and `-time` for stroke, film and feet. The two `-contact` logs also cover follow1–2. See `below.log` for raised exposure. The registered keel view was obscured. Panel D uses [the replacement view](../../out/scratch/surfaces-r4/bilge.log) from (−95, −1.22, 211.5) towards (−98, −.62, 210) at 41° vertical and aperture zero. The other settings are unchanged.

### 4K comparisons

Read the [standalone clay sheet](../../out/scratch/surfaces-r4/clay/native.png) in this order. Each linked comparison contains three unscaled samples, clay at left, original colour in the centre and revised colour at right. Origins are in pixels from top left, followed by width and height. See [clay timings](../../out/scratch/surfaces-r4/native-clay.log), [previous timings](../../out/scratch/surfaces-r4/native-before.log), [revised timings](../../out/scratch/surfaces-r4/native-colour.log) and the [crop statistics](../../out/scratch/surfaces-r4/crops.txt). The revised samples are labelled `new` in those files.

| Panel | Camera and time | Rectangle | Surface |
| --- | --- | --- | --- |
| [A · bow](../../out/scratch/surfaces-r4/native/bow.png) | galley3 B, 0 s | 580 208 624 382 | Peg through the rail and the strip below |
| [B · deck](../../out/scratch/surfaces-r4/native/deck.png) | galley2 B, 0 s | 330 609 624 382 | Joint on the upper gangway and the rail beyond |
| [C · lift](../../out/scratch/surfaces-r4/native/lift.png) | stroke C, 10.5 s | 1204 1136 624 382 | Sun on the recovering blade and the water below |
| [D · side](../../out/scratch/surfaces-r4/native/side.png) | city1 A, 0 s | 870 1192 680 400 | Rubbing piece, pins, paint and plank seams |
| [E · quay](../../out/scratch/surfaces-r4/native/quay.png) | city1 A, 0 s | 2756 1192 680 488 | Jar group under stoppers and packing cord |
| [F · eye](../../out/scratch/surfaces-r4/native/eye.png) | city1 C, 0 s | 1200 1088 680 400 | Raised eye and pitch bedding |
| [G · paint](../../out/scratch/surfaces-r4/native/paint.png) | city1 C, 0 s | 2360 1440 680 400 | Red coat, broken margin and exposed timber |
| [H · neck](../../out/scratch/surfaces-r4/native/neck.png) | ships-film-431, 14.36666667 s | 1150 928 667 510 | Rubbed handle against vessel behind |
| [I · wheel](../../out/scratch/surfaces-r4/native/wheel.png) | ships-film-431, 14.36666667 s | 1456 1247 624 400 | Throwing lines and mineral grains on the shoulder |

### Material checks

- In the old pass, the galley’s downward local X axis let the submerged colour reach the upper boards. The corrected height comes from the sign of the stock’s vertical axis, including the mirrored side. The shader checks shell dimensions and extent, separates the decking and checks outward faces. Samples A and B show the change. The previous blue-green patches disappear from the upper rail and gangway.
- I toned down broad amber marks from the first test on the galley and warmed the merchant’s shaded planks. I then found a mark crossing the inset eye and excluded the setting from the seam treatment. Paint loss follows the rise of the strakes. Frame positions, joints and overlaps collect broken deposits. Weed and crust applied as part of the livery travel in the ship’s frame. Only the fresh film follows the external water level. The contact sheet shows the lower hull and both quarter rudders during the passage.
- The moving blades darken below the wetted shoulder. As the toe rises, the gloss recedes in narrow trails, with a rougher edge and scattered beads. The first pass caught a broad uninterrupted glint. The later pass breaks the highlights along the grain. Compare the [previous stroke](../../out/scratch/surfaces-r4/before/stroke.png) with the [revised stroke](../../out/scratch/surfaces-r4/colour/stroke.png) and [the working banks](../../out/scratch/surfaces-r4/colour/film.png).
- The .71 m transit jars use their own treatment. Firing and use vary independently from two hashes of the placement tint. The first pass broke up the repeat but left large pale patches. The later pass adds fine crystals with distance filtering. Salt gathers in patches on the shoulder and where packing abrades the belly. The grip takes a darker polish, with traces of wear near its roots. Samples E, H and I show the range across jars and the separation of the strap from the throwing lines. The separate `CERAMIC` lips, dry ware, roof tiles and produce retain their earlier treatment.

### Reference and cost checks

The C++ analyser [measured two patches](../../out/scratch/surfaces-r4/measure.txt) from reference 6 and the numbered 4K city view. Each strip runs reference, original, revised. Figures give display luma mean ± SD and mean HSV saturation in percent. The patches have different perspective, illumination and coverage by cord, pins, handles and the steering shaft.

| Patch | Reference rectangle | City rectangle | Reference | Original | Revised |
| --- | --- | --- | --- | --- | --- |
| [Hull](../../out/scratch/surfaces-r4/measure/hull.png) | 328 514 312 93 | 773 1186 743 222 | 73.2 ± 37.4, 28.3 | 52.9 ± 20.1, 22.6 | 59.3 ± 22.1, 28.2 |
| [Front jar](../../out/scratch/surfaces-r4/measure/cargo.png) | 1478 550 97 91 | 2898 1548 155 125 | 162.2 ± 32.0, 38.3 | 151.4 ± 23.6, 44.6 | 145.3 ± 25.1, 45.9 |

The [alternating timing test](../../out/scratch/surfaces-r4/abba.log) used C at 10.5 s, 1280 × 720, nine samples, three indirect bounces and the default shutter. Each batch ran 6, ships-berth-detail, galleys-oars-cycle and ships-film-431. The RTX A4500 reported 1 MiB in use before, between and after the four batches. Summed frame times including PNG encoding were 3.242, 3.257, 3.253 and 3.220 s in original, revised, revised, original order. Over eight frames per executable, trace time went from 6.198 to 6.217 s and time including PNG went from 6.462 to 6.510 s. The separate revised 4K frames ranged from 5.627 to 11.144 s including PNG on the shared pod. These are still timings.

### Remaining limits

The visible side of the berthed ship in 6 still has less light and contrast than the [target crop](../../out/scratch/surfaces-r3/details/ship-ref.png). The stepped paint margin and long angular cuts in G follow the applied geometry. The [jar target](../../out/scratch/surfaces-r3/details/jars-ref.png) is brighter and less saturated than this particular front jar. The group now includes paler jars alongside that darker one. Identical placement tints can still repeat. The shell and blade tests depend on the present stock dimensions and transforms. The film responds to mean water level and blade pose, without fluid history. Fine droplets, drainage between stills and contact at every intermediate time remain unverified. The raised-exposure views are for placement inspection. They brighten the underwater sky and oar collars considerably.
