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
