# Shared pottery, freight and produce

## Placement

Create one `polis::props::Kit kit(w.s)` per module. The kit builds meshes on first use and registers no world module. The [header](../../src/props.hpp) gives local grip coordinates and measured dimensions. The origin is the centre of the support surface. Local +Z faces the viewer and +Y points up.

```cpp
props::Kit kit(w.s);
kit.place(props::Item::Freight,translate(p)*rotY(yaw),"harbour.freight",seed,motion);
```

The last two arguments are optional. The seed selects the firing batch, slip treatment, tint and produce layout. Use the caller’s label for the whole load. A rotating or translating load carries every part with it, including individual fruit. `Freight` includes the stand. `Amphora` and `OpenAmphora` need support. In the [fixture](../../tests/props.cpp) their toes are 4.5 mm above the nominal floor origin before a backward tilt of 0.280 or 0.285 rad toward a wall 312 mm away. After rotation the lowest surface and the shoulder meet their supports within 0.29 mm. The inventory encloses rotated boxes, so the lowest bound falls below the toe.

## Trial 3 · matched clay and colour views

The [inventory](../../out/scratch/props-r3/labels.tsv) lists 17 kit labels and one temporary support stage. The [camera table](../../out/scratch/props-r3/views.tsv) records all 44 views of the [fixture](../../tests/props.cpp). Panels a and b run across the top, c and d across the bottom. Both passes use the same placements, shutter and cameras. The nine trial 2 groups retain their panel assignments in the label table below. Harvest and Finish add eight close views.

| Group | Clay | Colour | a | b | c | d |
| --- | --- | --- | --- | --- | --- | --- |
| Cargo | [Clay](../../out/scratch/props-r3/clay/cargo.png) | [Colour](../../out/scratch/props-r3/colour/cargo.png) | cargo-a-face | cargo-b-above | cargo-c-binding | cargo-d-lip |
| Rims | [Clay](../../out/scratch/props-r3/clay/rims.png) | [Colour](../../out/scratch/props-r3/colour/rims.png) | rims-a-face | rims-b-above | rims-c-bearing | rims-d-mouth |
| Water | [Clay](../../out/scratch/props-r3/clay/water.png) | [Colour](../../out/scratch/props-r3/colour/water.png) | water-a-face | water-b-above | water-c-handle | water-d-grip |
| Pottery | [Clay](../../out/scratch/props-r3/clay/clay.png) | [Colour](../../out/scratch/props-r3/colour/clay.png) | clay-a-face | clay-b-above | clay-c-handle | clay-d-foot |
| Slip | [Clay](../../out/scratch/props-r3/clay/slip.png) | [Colour](../../out/scratch/props-r3/colour/slip.png) | slip-a-face | slip-b-above | slip-c-grip | slip-d-wave |
| Figs | [Clay](../../out/scratch/props-r3/clay/fruit.png) | [Colour](../../out/scratch/props-r3/colour/fruit.png) | fruit-a-face | fruit-b-above | fruit-c-wrap | fruit-d-stem |
| Produce | [Clay](../../out/scratch/props-r3/clay/food.png) | [Colour](../../out/scratch/props-r3/colour/food.png) | food-a-face | food-b-above | food-c-bulb | food-d-rind |
| Harvest | [Clay](../../out/scratch/props-r3/clay/harvest.png) | [Colour](../../out/scratch/props-r3/colour/harvest.png) | harvest-a-fig | harvest-b-bulb | harvest-c-calyx | harvest-d-skin |
| Crate | [Clay](../../out/scratch/props-r3/clay/case.png) | [Colour](../../out/scratch/props-r3/colour/case.png) | case-a-face | case-b-above | case-c-join | case-d-cord |
| Linen | [Clay](../../out/scratch/props-r3/clay/linen.png) | [Colour](../../out/scratch/props-r3/colour/linen.png) | linen-a-face | linen-b-above | linen-c-knot | linen-d-fold |
| Finish | [Clay](../../out/scratch/props-r3/clay/finish.png) | [Colour](../../out/scratch/props-r3/colour/finish.png) | finish-a-toe | finish-b-edge | finish-c-tow | finish-d-pressure |

| Label | Trial 3 panels | Detail |
| --- | --- | --- |
| `props.freight` | Cargo a–d | Packing ties, twisted crossings, stopper and trailing cord |
| `props.amphora` | Cargo a–b, Rims a–b, Finish a | Toe touching the floor, wear at the packing height |
| `props.open` | Rims a–d | Wall contact at the shoulder and return inside the mouth |
| `props.hydria` | Water a–d | Lifting handles, pouring grip, plain and dark slip |
| `props.jar` | Pottery a–b, Slip a–b and d | Worn painted wave |
| `props.jug` | Pottery a–b, Slip a–c | Pouring lip and pulled handle |
| `props.bowl` | Pottery a–b and d, Slip a–b | Recessed foot and bands inside |
| `props.dryJar` | Pottery a–c, Slip a–b, Finish b | Wheel marks, thickness and undulation around the lip |
| `props.dryJug` | Pottery a–c | Unfired clay at neck and joins |
| `props.dryBowl` | Pottery a–b and d | Open fired and unfired sections side by side |
| `props.basket` | Figs a–c | Empty weave, base and loop |
| `props.figs` | Figs a–b and d, Harvest a | Exposed eyes, skin splits and bent stalks |
| `props.onions` | Produce a–c, Harvest b | Lifted tunics, split tops and tapering roots |
| `props.pomegranates` | Produce a–b and d, Harvest c–d | Unequal cheeks, curved sepals and stamens |
| `props.crate` | Crate a–d | Pegs, bracing and rope grips |
| `props.sack` | Linen a–c, Finish c | Hem stitching, gathered cloth and frayed tie |
| `props.bale` | Linen a–b and d, Finish d | Compression under the bindings, loose tow |
| `fixture.stage` | Cargo a–b, Rims a–d, Finish a | Floor and support wall |

### Trial 3 reproduction

Run the checker with no arguments to exercise all variants. A filename argument writes the fixed scene for inspection.

```sh
ops/remote --noslot 'mkdir -p build/props-r3 out/scratch/props-r3/{clay,colour} &&
  flock build/build.lock cmake --build build -j10 &&
  flock build/build.lock g++ -Wall -Wextra -std=c++20 -O2 -Isrc tests/props.cpp \
    build/CMakeFiles/render.dir/src/world/{geom,props}.cpp.o build/libscene.a -o build/props-r3/check &&
  build/props-r3/check && build/props-r3/check build/props-r3/kit.bin &&
  build/render --load build/props-r3/kit.bin --list-cameras out/scratch/props-r3/views.tsv \
    --inventory out/scratch/props-r3/labels.tsv'
```

Substitute each row's four camera names and filename prefix in this example. The colour pass omits `--clay` and writes to the corresponding `colour` directories.

```sh
ops/remote 'build/render --load build/props-r3/kit.bin --quality preview --w 1152 --spp 16 \
  --shot cargo-a-face,cargo-b-above,cargo-c-binding,cargo-d-lip --clay --out build/props-r3/clay &&
  build/analyze sheet out/scratch/props-r3/clay/cargo.png 2 608 build/props-r3/clay/shotcargo*.png'
```

### Trial 3 measurements

Both passes use 1152 × 648, 16 samples per pixel, two indirect bounces, lighting 1, seed 42, time 0 s and a centred 1/60 s shutter. The final batch on the shared RTX A4500 took **10.648 s in clay and 12.510 s in colour** for 44 views each, including PNG encoding. The mean was 242 ms and 284 ms per frame respectively. These timings cover the fixture alone. The pod charges all active work together.

The construction test placed each label with seeds 0–23. It counted **40 shared meshes, 473,008 unique triangles and 4,984 placements**. Seeds 2–23 required no additional mesh storage after the first two seeds. The 44-camera scene used 40 meshes, 467,168 unique triangles and 223 placements, including the stage. The inventory counts triangles once per instance, so a basket holding 102 figs has a much higher entry than its cost in unique triangles.

| Mesh family, all variants | Additional unique triangles |
| --- | ---: |
| Transport jars, collars and closures | 70,224 |
| Hydria | 30,470 |
| Pitchers, fired and dry | 30,626 |
| Storage jars, fired and dry | 36,294 |
| Bowls, fired and dry | 19,108 |
| Basket shared by all loads | 59,844 |
| Figs | 52,076 |
| Onions | 35,960 |
| Pomegranates | 82,170 |
| Crate | 16,504 |
| Sack | 17,904 |
| Bale | 21,828 |

The tests checked triangle area, shading normal direction, label count, reuse, floor contact and rigid motion of the contents at 0 and 0.25 s. The highest loaded bounds across the 24 seeds were 344.2 mm for figs, 353.0 mm for onions and 352.5 mm for pomegranates, all under the 360 mm clearance. The two leaning jars reached the floor within 0.18 mm and the wall within 0.29 mm.

### Trial 3 observations

- In the [initial study](../../out/scratch/props-r3-studies/study.png), the produce repeated the same upright forms. Each crop now has six profiles with varying height, side pressure, stalk bend and orientation. The placement routine estimates the support height of tilted fruit on a tapered basket. Small stalks and tips can still overlap in the packed interior.
- Harvest a shows exposed fig eyes, ripe dark skins, greener necks and short splits. The [early onion peel](../../out/scratch/props-r3-studies/pile.png) picked up a cloth pattern. Harvest b shows the revised 0.14 mm lifted skins, with six twisted leaf ends and a tuft of roots per bulb. Some roots disappear in shadow. Harvest c–d show five to seven curved sepals and fine stamens. Sampling pigment in space removed the spokes around the crown that were visible in the first close views. The full baskets and their shadows are visible together in Produce a–b for comparison with the [market](../../refs/ref3.png).
- The current clay finish separates matt, wheel-marked drying pots from the reflective dark slip in Pottery a–d and Slip d. Finish a–b show abrasion at the toe, the neck and the rolled edge. The fired transport jars retain a broader mottled finish than the [workshop vessels](../../refs/ref4.png).
- The [quay](../../refs/ref6.png) calls for tied loads. Cargo c–d show crossing and retaining turns with loose fibre ends. In Finish c–d, stitches follow the gathering and the bindings press into the bale. The weave reads most clearly on the sunlit shoulders. City placements will determine how much remains visible in shade.

## Trial 2 sheets

The [inventory](../../out/scratch/props-r2/labels.tsv) and [camera table](../../out/scratch/props-r2/views.tsv) describe a standalone fixture. The numbered references in the last column indicate where the props belong. The builders placing these parts in the city supply their own labels and context renders.

Both passes use 960 × 540, 12 samples per pixel, two indirect bounces, lighting 1, renderer seed 42, time 0 s and a centred 1/60 s shutter. The fixture specifies each placement seed. Each sheet reads left to right, top row then bottom row, in camera order a, b, c, d. The two columns of links show identical views. The label table below gives the visible panels for each part.

| Group | Clay | Colour | a | b | c | d |
| --- | --- | --- | --- | --- | --- | --- |
| Cargo | [Clay](../../out/scratch/props-r2/cargo-clay.png) | [Colour](../../out/scratch/props-r2/cargo-colour.png) | cargo-a-face | cargo-b-above | cargo-c-binding | cargo-d-lip |
| Rims | [Clay](../../out/scratch/props-r2/rims-clay.png) | [Colour](../../out/scratch/props-r2/rims-colour.png) | rims-a-face | rims-b-above | rims-c-bearing | rims-d-mouth |
| Water | [Clay](../../out/scratch/props-r2/water-clay.png) | [Colour](../../out/scratch/props-r2/water-colour.png) | water-a-face | water-b-above | water-c-handle | water-d-grip |
| Pottery | [Clay](../../out/scratch/props-r2/clay-clay.png) | [Colour](../../out/scratch/props-r2/clay-colour.png) | clay-a-face | clay-b-above | clay-c-handle | clay-d-foot |
| Slip | [Clay](../../out/scratch/props-r2/slip-clay.png) | [Colour](../../out/scratch/props-r2/slip-colour.png) | slip-a-face | slip-b-above | slip-c-grip | slip-d-wave |
| Figs | [Clay](../../out/scratch/props-r2/fruit-clay.png) | [Colour](../../out/scratch/props-r2/fruit-colour.png) | fruit-a-face | fruit-b-above | fruit-c-wrap | fruit-d-stem |
| Produce | [Clay](../../out/scratch/props-r2/food-clay.png) | [Colour](../../out/scratch/props-r2/food-colour.png) | food-a-face | food-b-above | food-c-bulb | food-d-rind |
| Crate | [Clay](../../out/scratch/props-r2/case-clay.png) | [Colour](../../out/scratch/props-r2/case-colour.png) | case-a-face | case-b-above | case-c-join | case-d-cord |
| Linen | [Clay](../../out/scratch/props-r2/linen-clay.png) | [Colour](../../out/scratch/props-r2/linen-colour.png) | linen-a-face | linen-b-above | linen-c-knot | linen-d-fold |

| Label | Use and construction to inspect | Panels | Reference |
| --- | --- | --- | --- |
| `props.freight` | Upright transport jar. Checker-woven base, stakes, bound top, packing coils, plug and retaining turns. | Cargo a–d | 3, 6 |
| `props.amphora` | Sealed transport jar off its stand, backed against the wall. | Cargo a–b, Rims a–b | 4, 6 |
| `props.open` | Empty pointed jar. Shoulder contact and toe, rolled lip and inside return. | Rims a–d | 4 |
| `props.hydria` | Water jar. Two lifting grips across the belly and one upright pouring grip at the back. | Water a–d | 3 |
| `props.jar` | Footed stores. Compare the two grips, wear at the rim, painted line and wave. | Pottery a–b, Slip a–b and d | 3, 4 |
| `props.jug` | Fired pitcher. Single pulled handle facing away from the pouring lip. | Pottery a–b, Slip a–c | 3 |
| `props.bowl` | Serving bowl. Recessed foot, rolled edge and inner rings of slip. | Pottery a–b and d, Slip a | 3, 4 |
| `props.dryJar` | Unfired footed storage jar, right of the fired pair. | Pottery a–c, Slip a–b | 4 |
| `props.dryJug` | Unfired pitchers turned to show the neck, lip and handle joins. | Pottery a–c | 4 |
| `props.dryBowl` | Unfired broad bowl beside the black bowl. | Pottery a–b and d | 4 |
| `props.basket` | Empty basket. Interlaced base, alternating side turns, bound border and lifting loops. | Figs a–c | 3, 6 |
| `props.figs` | Two ripeness colours, ribs and short stalks in the same weave. | Figs a–b and d | 3 |
| `props.onions` | Bulbs with leaf tips and roots, heaped below and above the rim. | Produce a–c | 3 |
| `props.pomegranates` | Rounded fruit with a flared crown and differently ripened sides. | Produce a–b and d | 3 |
| `props.crate` | Slatted cargo case. Floor, skids, cleats, corner uprights, diagonal brace, through pegs and knotted three-strand grips. | Crate a–d | 6 |
| `props.sack` | Standing sack. Gathered neck with three and a half cord turns, edge seam and open hem. | Linen a–c | 3, 6 |
| `props.bale` | Freight bundle. Pressure under crossed bindings and stitching at both folded ends. | Linen a–b and d | 6 |
| `fixture.stage` | Temporary plane and bearing wall. The wall holds the two pointed jars. | Cargo a–b, Rims a–d | Fixture only |

## Trial 2 reproduction

On a configured pod, build the standalone checker and save the camera fixture.

```sh
ops/remote --noslot 'mkdir -p build/props-r2 out/scratch/props-r2 &&
  flock build/build.lock cmake --build build -j8 --target render analyze &&
  flock build/build.lock g++ -Wall -Wextra -std=c++20 -O2 -Isrc tests/props.cpp \
    build/CMakeFiles/render.dir/src/world/{geom,props}.cpp.o build/libscene.a -o build/props-test &&
  build/props-test && build/props-test build/props-r2/kit.bin &&
  build/render --load build/props-r2/kit.bin --inventory out/scratch/props-r2/labels.tsv \
    --list-cameras out/scratch/props-r2/views.tsv'
```

Run this pair for each row of the sheet table, substituting its four camera names and group prefix. Repeat without `--clay` and change the output paths from `clay` to `colour` for the colour pass.

```sh
ops/remote 'build/render --load build/props-r2/kit.bin --quality preview --spp 12 --w 960 \
  --shot cargo-a-face,cargo-b-above,cargo-c-binding,cargo-d-lip --clay --out build/props-r2/clay &&
  build/analyze sheet out/scratch/props-r2/cargo-clay.png 2 512 build/props-r2/clay/shotcargo*.png'
```

The no-argument check places all 17 items with seeds 0–23, validates triangle and shading normals, checks mesh reuse and floor bounds, and compares child transforms against a rigid parent at 0 and 0.25 s. It used **29 meshes, 321,544 unique triangles and 4,047 placements**. The separate 36-camera fixture used 29 meshes, 315,592 unique triangles and 186 placements. Sharing the basket and seven fruit shapes requires 81,200 unique triangles for the entire produce range. The two transport jar profiles, packing and closure together require 70,024.

## Trial 2 observations

The [first cargo sheet](../../out/scratch/props-r1/cargo-colour.png) showed repeated triangular flecks over the fired clay. The revised jars carry small irregular pits near contact bands, with a few marks at the rolled lip. The point rests on woven packing as in the [quay reference](../../refs/ref6.png). The [first market close-up](../../out/scratch/props-r1/fruit-colour.png) showed flat sides on the figs. The second pass doubles the section sampling and uses more reed turns and fuller piles of fruit to approach the [market reference](../../refs/ref3.png). The [first drying pots](../../out/scratch/props-r1/clay-colour.png) inherited holes from plaster. The second pass uses the dedicated dry clay material. Fired pots still show more dark mottling than the [workshop reference](../../refs/ref4.png). Crate planks carry grain along each of the four board directions, with less edge damage than the quay boards. The fixture shows construction and contact under direct light. Final colour and use require the city placements and their shadows.

## Trial 4 · market fruit and transport cases

[Round 08](../LOG.md#08--fitted-timber-and-market-goods) led to four changes to the shared kit. Pottery, baskets, packing, cloth and placement anchors are unchanged. Compare the previous [clay](../../out/scratch/props-r3/clay/) and [colour](../../out/scratch/props-r3/colour/) views with the matching frames below. The [market](../../refs/ref3.png) sets the target for shape and finish. The [quay](../../refs/ref6.png) shows the board widths, joints and wear.

### Construction and checks

- The fig neck carries shallow ribs into the upper cheek. The lower cheek flattens on the side under pressure. Bloom, rubbing and short forked splits break up the dark skin. The earliest probe showed visible squares where the material changed between patches. Each fruit now has a single surface roughness with a gradual change in bloom and colour over its cheeks.
- The onion tunics overlap in pairs. Their torn edges fold away from the shoulder. Narrow scrolls roll back far enough to show the underside of the membrane. The torn sheets are 0.12 mm thick and the returning scrolls 0.11 mm. Six leaf ends curve independently from the neck. The contact tests caught inverted normals at the first, tighter bends. Carrying the cross section around the bend kept the two surfaces in order.
- Each pomegranate has a compressed flank, shallow chambers, cork scars, irregular patches of bloom and a darker side under the crown. Two of the six variants have a more diffuse rind. The others retain a small highlight.
- The transport case uses upright boards between two ledges on one face and unequal horizontal boards under battens on the other. The end rails bear on corner posts. The boards have dressed, missing and tapered edges. Pins cross into the supporting timbers, with wedge cuts in some heads. The handles pass through bored, worn holes. Serving protects the three strands against the timber. Each stopper knot sits on the inner face, with loose tow on its tail. The two case orientations expose different boards.

The complete construction check passed for seeds 0–23, with 40 meshes, **491,688 unique triangles** and 4,984 placements against a 500,000 triangle limit. The changed families require 43,222 triangles for figs, 62,360 for onions, 66,436 for pomegranates and 33,372 for the case. The shared basket adds 59,844 once. The focused fixture has 24 meshes, 265,278 unique triangles and 201 placements. Its [inventory](../../out/scratch/props-r4/labels.tsv) counts every placement. The [camera table](../../out/scratch/props-r4/views.tsv) records 20 views.

Loaded heights over the 24 seeds reached 344.4 mm for figs, 350.3 mm for onions and 352.4 mm for pomegranates, within the 360 mm allowance. An early pin split rose above the upper ledge. Its direction now follows the available timber. The case spans 740.5 mm across the grips, 459.5 mm in height and 507.6 mm in depth. The new envelope check runs alongside the normal, contact, reuse, motion and tilted jar tests.

### Trial 4 panels

Read a and b across the top row, then c and d below. The numbered context occupies a single row. Every clay panel shares the colour panel's lens, placement seeds and time.

| Sheet | Clay | Colour | a | b | c | d |
| --- | --- | --- | --- | --- | --- | --- |
| Fruit | [Clay](../../out/scratch/props-r4/clay/fruit.png) | [Colour](../../out/scratch/props-r4/colour/fruit.png) | fruit-a-face | fruit-b-above | fruit-c-wrap | fruit-d-stem |
| Food | [Clay](../../out/scratch/props-r4/clay/food.png) | [Colour](../../out/scratch/props-r4/colour/food.png) | food-a-face | food-b-above | food-c-bulb | food-d-rind |
| Harvest | [Clay](../../out/scratch/props-r4/clay/harvest.png) | [Colour](../../out/scratch/props-r4/colour/harvest.png) | harvest-a-fig | harvest-b-bulb | harvest-c-calyx | harvest-d-skin |
| Case | [Clay](../../out/scratch/props-r4/clay/case.png) | [Colour](../../out/scratch/props-r4/colour/case.png) | case-a-face | case-b-above | case-c-join | case-d-cord |
| Joints | [Clay](../../out/scratch/props-r4/clay/joints.png) | [Colour](../../out/scratch/props-r4/colour/joints.png) | joints-a-corner | joints-b-bore | joints-c-knot | joints-d-skid |
| Market | [Clay](../../out/scratch/props-r4/clay/market.png) | [Colour](../../out/scratch/props-r4/colour/market.png) | market-fruit-face | market-fruit-detail | market-basket-face | market-basket-detail |
| Handling | [Clay](../../out/scratch/props-r4/clay/handling.png) | [Colour](../../out/scratch/props-r4/colour/handling.png) | market-fruit-join | houses-food-join | houses-food-detail | market-stores-face |
| Landing | [Clay](../../out/scratch/props-r4/clay/landing.png) | [Colour](../../out/scratch/props-r4/colour/landing.png) | harbour-crates-face | harbour-crates-join | ships-crates-face | ships-crates-join |
| Context | [Clay](../../out/scratch/props-r4/clay/context.png) | [Colour](../../out/scratch/props-r4/colour/context.png) | 3 | 6 | | |

The last four sheets use the [full city inventory](../../out/scratch/props-r4/city-labels.tsv) and [registered city views](../../out/scratch/props-r4/city-views.tsv) from one frozen build. The labels below include every use of the four changed items and the two fixture supports. The other labels belong to the corresponding city modules.

| Label | Visible panels | Inspect | Numbered context |
| --- | --- | --- | --- |
| `props.figs` | Fruit a, b, d and Harvest a | Heavy cheeks, eye, bent stem, etched skin | 3 |
| `props.onions` | Food a–c and Harvest b | Two overlapping layers, tears, free curls, leaves and root bundle | 3 |
| `props.pomegranates` | Food a, b, d and Harvest c–d | Crown, loss of bloom, rind scars and pressure | 3 |
| `props.crate` | Case a–d and Joints a–d | Uprights, rail ends, bore and serving, inside knot, foot | 6 |
| `props.basket` | Fruit a–c | Empty weave beside the loaded one | 3 |
| `fixture.stage` | Fruit a, Food a, Case a and Joints d | Support plane | Fixture only |
| `market.figs` | Market a–c | Centre basket on the plank, detail up the neck | 3 |
| `market.onions` | Market a and d, Handling a | Right basket on the striped runner | 3 |
| `market.pomegranates` | Market a and c | Smaller basket just left of the figs | 3 |
| `market.crates` | Handling d | Store case on the apron between the parcel and the post | 3 |
| `houses.figs` | Handling b–c | Worktable under the basket and fruit in shade | 1, 7 |
| `harbour.crates` | Landing a–b | Grip heights and runners across the jointed paving | 6 |
| `ships.crates` | Landing c–d | Bracing beside the deck load and skid resting on planks | 6 |

### Trial 4 settings and reproduction

A single copy of the renderer served both the focused fixture and the full city. On the RTX A4500, building the 19-module city took 54.051 s. It contained 27,306 meshes, 36,185,594 triangles, 1,590,482 placements and 84 lamps at time zero. All four batches used renderer seed 42, time 0, a centred 1/60 s exposure, preview quality, two indirect bounces and the standard denoiser. Inspection cameras used lighting 1. The two numbered views retained lighting 3 and 6. Times include PNG encoding and reflect the load on the shared pod.

| Batch | Size | Samples per pixel | Views | Clay | Colour |
| --- | --- | ---: | ---: | ---: | ---: |
| Focused fixture | 1280 × 720 | 16 | 20 | 8.704 s | 9.734 s |
| Full city | 1088 × 612 | 10 | 14 | 10.296 s | 11.142 s |

```sh
ops/remote --noslot 'mkdir -p build/props-r4 out/scratch/props-r4/{clay,colour} &&
  flock build/build.lock cmake --build build -j10 &&
  cp build/{render,props_test,analyze} build/props-r4 &&
  ctest --test-dir build -R "^props$" --output-on-failure &&
  build/props-r4/props_test build/props-r4/kit.bin --goods &&
  build/props-r4/render --load build/props-r4/kit.bin \
    --inventory out/scratch/props-r4/labels.tsv --list-cameras out/scratch/props-r4/views.tsv'
ops/remote 'build/props-r4/render --cache build/props-r4/city.bin \
    --inventory out/scratch/props-r4/city-labels.tsv --list-cameras out/scratch/props-r4/city-views.tsv'
```

For each row of the panel table, pass its camera names in that order. Names can be concatenated with commas for one batch per cache and pass. For the city, substitute `city.bin`, `--w 1088 --spp 10`, `town` for `families` and a panel width of 608. Keep the panel order explicit on the city sheets. Repeat both batches without `--clay` and with `colour` as the output directory.

```sh
ops/remote 'build/props-r4/render --load build/props-r4/kit.bin --quality preview --w 1280 --spp 16 \
    --shot joints-a-corner,joints-b-bore,joints-c-knot,joints-d-skid --clay \
    --out build/props-r4/families/clay &&
  build/props-r4/analyze sheet out/scratch/props-r4/clay/joints.png 2 704 \
    build/props-r4/families/clay/shotjoints-*.png'
```

### In the city

The foreground table in Context a still leaves the middle lane clear and the summit visible above the right awning. The left, centre and right baskets in Market a separate the pomegranates, figs and onions. Market d shows raised flakes casting shadows across the smooth bulb. Green stems and pale tears read more clearly in direct light than on the shaded worktable in Handling c. The sharpest close views still show some steps in the green-to-purple transition. Stems and free peel tips can overlap deeper in the heap.

The quay cases sit behind the jars in Context b, more obscured there than in the target. Landing a–b show the group on the stones. Repeated grip spacing remains visible side by side. The floor runners and the deck joint are clearer in Landing d. Joints a–c separate the wedged pin heads, the polished rope holes and the return of the grip through to its stopper knot. These stills show rest contacts. The construction test checks parent motion, including the rotation of a carried case, at 0 and 0.25 s.

## Trial 5 · Fruit skins and carrying hardware

[Round 33](../LOG.md#33--produce-and-the-new-carrying-case) requested light through onion skins, more variation in the rind and crown, and a continuous rope through a round bore. The [market](../../refs/ref3.png) and [quay](../../refs/ref6.png) are the composition references. Compare with the [earlier city](../../out/scratch/vegetation-r2/colour/town.png), its [coast](../../out/scratch/vegetation-r2/colour/coast.png) and the preceding [clay](../../out/scratch/props-r4/clay/) and [colour](../../out/scratch/props-r4/colour/) trials.

### Construction and revisions

* Each onion has a pinched neck with four inner folds and six curling outer leaves. Two overlapping pairs of torn membranes lift from the bulb. Their front and rear surfaces share smooth tangents across the tears. The main films measure 0.185 mm through the normal. Thin edges, gathered stalks, shoulder curls and fibrous heels remain geometry in clay.
* The new BULB and PEEL materials sample the veins in the fruit's local frame. In colour, diffuse light and a narrower forward component pass through the dry outer film. Direct sunlight reaches a bulb through up to two additional overlapping membranes, with an amber attenuation for each. The ray crosses one film's exit surface at a time, checking both the material and the instance. Clay retains solid shadows.
* Pomegranates have five to seven sepals. The six shapes vary the opening angle, curling direction, broken tips, ripening colours and the number and placement of stamens. The RIND material puts coarse changes of blush and bloom over finer russet flecks, dry spots and pores. The first trial had conspicuous pale patches on the red cheeks. The second reduced their area and contrast and broke up the broad stripes on the onions. The same seeded figs, baskets and packing positions remain.
* Each peg has a tapered body, irregular facets, one sheared edge and an angled end. The new heads have no cuts across them. The carrying plank has round bores faced on both sides, with more wear at the lower exit. Three strands turn together through each grip, both bores and both overhand stoppers to the loose ends. Six turns of serving cover the high-wear portion near each bore.
* The first stopper tail reversed some shading normals. A broader return curve fixed the bend. A later clearance check against the ship's packed wool led to flattening the knot against the end board. The new check measures a centred clear width of 426.555 mm between the grip fibres. The six-roll load has outer cores at ±142 mm and allowances of 71 mm for each radius including the tie. The [ship trial](../LOG.md#36--deck-cargo-and-the-dusk-boats) covers the packing itself.

### Panel key

Open the [clay sheets](../../out/scratch/props-r5/clay/) before the [colour sheets](../../out/scratch/props-r5/colour/). All pairs use the same framing. Read each sheet left to right, top row first. The [fixture inventory](../../out/scratch/props-r5/labels.tsv) and [camera table](../../out/scratch/props-r5/views.tsv) cover the first six sheets. The [city inventory](../../out/scratch/props-r5/city-labels.tsv) and [registered cameras](../../out/scratch/props-r5/city-views.tsv) cover the assembled views.

| Sheet | A | B | C | D |
| --- | --- | --- | --- | --- |
| food | food-a-face | food-b-above | food-c-bulb | food-d-rind |
| harvest | harvest-a-film | harvest-b-bulb | harvest-c-calyx | harvest-d-skin |
| film | film-a-fold | film-b-tip | film-c-crown | film-d-cheek |
| case | case-a-face | case-b-above | case-c-join | case-d-cord |
| joints | joints-a-corner | joints-b-bore | joints-c-knot | joints-d-skid |
| detail | detail-a-pin | detail-b-rim | detail-c-loop | detail-d-turn |
| market | market-fruit-face | market-fruit-join | market-basket-face | market-basket-detail |
| stores | market-stores-face | market-stores-oblique | market-stores-join | market-stores-detail |
| landing | harbour-crates-face | harbour-crates-oblique | harbour-crates-join | harbour-crates-detail |
| deck | ships-crates-face | ships-crates-oblique | ships-crates-join | ships-crates-detail |
| cargo | ships-case-face | ships-case-oblique | ships-case-join | ships-case-detail |
| context | 3 | 6 | | |
| loaded | Outer grip at the open ship case | Inner stopper beside red wool | | |

| Label | Panels | Contact or surface to inspect |
| --- | --- | --- |
| props.onions | food A–C, harvest A–B, film A–B | Woven rim, root fibres, overlap at the shoulder and outer peel against sky |
| props.pomegranates | food A–B and D, harvest C–D, film C–D | Faces next to the rim, stems, crown, pores, cork and rub marks |
| props.crate | case A–D, joints A–D, detail A–D | Pegs and rails, serving and bore, return strands, stopper, runner |
| fixture.stage | food A, case A, joints D | Basket bases and case feet on the floor |
| market.onions | market A, B and D | Woven base over striped cloth on the trestle, peel and stems above |
| market.pomegranates | market A and C | Low basket on the board beside the figs |
| market.crates | stores A–D | Feet on the apron beside the bale, handle and inner knots |
| harbour.crates | landing A–D | Grips, board ends and runners on jointed flags |
| ships.crates | deck A–D, cargo A–D, loaded A–B | Pegs and grip, wool and lid, crosspieces and restraint at the deck |
| market.figs | market A and C | Unchanged neighbour between the two revised baskets |

Context A shows the stall against the market lane. In Context B jars fill the foreground and the quay cases are hard to distinguish. Use Landing to check their supports. The market and harbour still show open cases in this assembly. Their owners handle the new shore loads separately. The ship already carries open and closed packed cases.

### Construction checks and cost

The complete kit reuses 40 meshes with 497,416 unique triangles across 4,984 placements for seeds 0 through 23. After basket creation, the six bulbs add 63,072 triangles and the six pomegranates add 56,442. The case adds 48,382 across four grain orientations. For comparison the preceding trial used 491,688 triangles for all 17 families. The revised grip spans 740.552 mm. Overall case height is 459.504 mm and depth is 507.013 mm.

The props and BVH tests passed. Besides reuse, the host checks cover shading normals, floor contact, basket clearance, the freight envelope, motion inherited from the parent and the new space for the rolls. The previous vegetation cache also loaded into the frozen renderer in 1.841 s with 27,898 meshes, 38,950,254 triangles and 1,689,667 placements. The additional palette entries follow DRY_CLAY. The reader accepts older v2 and v3 cache counts without changing the meanings of their existing materials.

The focused cache contains 18 meshes, 227,784 triangles and 97 placements with no lamps. The city took 61.189 s to build on the development pod. It contains 27,944 meshes, 39,620,170 triangles, 1,690,570 placements and 84 lamps. A copy of the same executable handled both caches. All panels use the RTX A4500, seed 42, preview quality, two indirect bounces and the standard denoiser. The shutter spans 1/60 s centred on time zero. Inspection views use light 1. The numbered cameras retain lights 3 and 6.

To reproduce, build under the shared lock, freeze the binaries, run the host tests and generate each cache once.

```sh
ops/remote --noslot 'mkdir -p build/props-r5 out/scratch/props-r5/{clay,colour} &&
  flock build/build.lock cmake --build build -j10 &&
  cp build/{render,props_test,analyze} build/props-r5 &&
  ctest --test-dir build -R "bvh|props" --output-on-failure &&
  build/props-r5/props_test &&
  build/props-r5/props_test build/props-r5/kit.bin --cargo &&
  build/props-r5/render --load build/props-r5/kit.bin \
    --inventory out/scratch/props-r5/labels.tsv --list-cameras out/scratch/props-r5/views.tsv'
ops/remote 'build/props-r5/render --cache build/props-r5/city.bin \
    --inventory out/scratch/props-r5/city-labels.tsv --list-cameras out/scratch/props-r5/city-views.tsv'
```

Pass the camera names from the panel table as a comma-separated list per cache. Use this pattern for the fixture. For the city substitute `city.bin`, `--w 1152 --spp 12`, `town` in place of `kit` in the output path and 640 for the panel width. Give the city sheet inputs in table order. Repeat for colour without `--clay` and use `colour` as the output directory.

```sh
ops/remote 'build/props-r5/render --load build/props-r5/kit.bin --quality preview --w 1280 --spp 20 \
    --shot detail-a-pin,detail-b-rim,detail-c-loop,detail-d-turn --clay \
    --out build/props-r5/kit/clay &&
  build/props-r5/analyze sheet out/scratch/props-r5/clay/detail.png 2 704 \
    build/props-r5/kit/clay/shotdetail-*.png'
```

The renderer reported these batch times on the shared pod. They include image encoding. The two additional loaded-case views use separate processes and include repeated device setup.

| Batch | Image size | Samples per pixel | Views | Clay | Colour |
| --- | --- | ---: | ---: | ---: | ---: |
| Focused cache | 1280 × 720 | 20 | 24 | 17.151 s | 27.037 s |
| Registered city views | 1152 × 648 | 12 | 22 | 24.214 s | 26.184 s |
| Loaded case | 1152 × 648 | 12 | 2 | 7.897 s | 7.829 s |

For the [loaded clay pair](../../out/scratch/props-r5/clay/loaded.png) and [matching colour pair](../../out/scratch/props-r5/colour/loaded.png), use the city commands with these two overrides. The first looks into the two bores. The second looks down between the wall and the end roll.

```sh
--shot ships-crates-detail --pos 123.076,1.826,178.166 --target 122.97,1.702,177.85 --vfov 31
--shot ships-crates-detail --pos 122.951,1.947,177.79 --target 122.866,1.698,177.791 --vfov 25
```

### Observations

Film A shows a darker fold through an illuminated flap, with a narrow warm rim against the sky. In Film B some tips remain angular and darker layers overlap in the heap. The bulbs show lengthwise veins most strongly near the specular highlights. Film C and D show the pore pattern, dry flecks, splitting cork, stamens and shadows cast by the sepals. The market view at the scale of camera 3 mostly resolves the colours and the outlines of the baskets.

Joints B and C show the opening above each hanging grip, the turns of the serving and the loose ends on the inner wall. In Loaded B a narrow dark gap separates the overhand knot from the red roll and its tie. At this magnification the strands show some facets along the sharpest bends. Deck C and Cargo C show the lashing outside the case and its bearing on the chock. The restraint and case are static relative to one another in these views. This trial does not model a new load being packed or a grip under lifting tension.

## Trial 6 · Alternate drop for the carrying grip

[Round 40](../LOG.md#40--carrying-knots-onion-skins-and-crowns) found the same grip curvature across the quay. Use `props::Item::SlungCrate` for a deeper hanging loop. `Crate` retains its original shape. Seed parity controls orientation for both. The four timber meshes are shared. Each variant adds one mesh for the two grips, so one case now has five placements. The second grip shape adds 33,136 unique triangles. The full kit with both options uses 42 meshes and 530,552 unique triangles, including 497,416 in the preceding set. The test retains the preceding 500,000 limit and allows up to 35,000 additional triangles for the grip variant.

First inspect [clay](../../out/scratch/props-r6/clay/grips.png), then [colour](../../out/scratch/props-r6/colour/grips.png). See the [inventory](../../out/scratch/props-r6/labels.tsv) and [cameras](../../out/scratch/props-r6/views.tsv). Both cases use seed 4 to isolate the change. Assembled, loaded cases are covered by the harbour review.

| Panel | Camera | Labels and contact |
| --- | --- | --- |
| A | grip-a-face | `props.crate` left and `props.slung` right. Compare each loop against the two plank joints. Both sets of runners sit on `fixture.stage`. |
| B | grip-b-above | Both cases. Matching floor, rim, posts and inner knots. |
| C | grip-c-fall | `props.slung` outer strands, binding, bores and low point. |
| D | grip-d-stop | `props.slung` inside the opposite end. The strands turn around the standing part and end in loose fibres. |

The first construction trial rotated some facets of the far stopper as the rope turned. The revised grip bends all three laid strands together beyond the serving. The test compares the sorted vertex positions inside the case and through the bores exactly. It also checks the drop, outer reach, normal directions, shared meshes and inherited motion. Both grips leave 426.555 mm between the stoppers. The lower edge moves from 266.21 mm above the floor to 232.27 mm. The second case spans 738.952 mm, with the same 459.504 mm height and 507.013 mm depth. This shows an unloaded hanging grip.

The frozen development renderer on the RTX A4500 used 1152 × 648, 12 samples per pixel, two indirect bounces and light 1. Time zero and a centred 1/60 s shutter match Trial 5. The four views took 0.803 s in clay and 0.757 s in colour. Repeat the second command without `--clay` and use `colour` as both output directories.

```sh
ops/remote --noslot 'mkdir -p build/props-r6 out/scratch/props-r6/{clay,colour} &&
  flock build/build.lock cmake --build build -j10 &&
  cp build/{render,props_test,analyze} build/props-r6 &&
  build/props-r6/props_test &&
  build/props-r6/props_test build/props-r6/kit.bin --grips &&
  build/props-r6/render --load build/props-r6/kit.bin \
    --inventory out/scratch/props-r6/labels.tsv --list-cameras out/scratch/props-r6/views.tsv'
ops/remote 'build/props-r6/render --load build/props-r6/kit.bin --quality preview --w 1152 --spp 12 \
    --shot grip-a-face,grip-b-above,grip-c-fall,grip-d-stop --clay --out build/props-r6/clay &&
  build/props-r6/analyze sheet out/scratch/props-r6/clay/grips.png 2 640 build/props-r6/clay/shotgrip-*.png'
```

## Trial 7 · The jar cut on the quay

The shared transport kit covers the quay, the merchant's rack and the carried amphora. The separate open water jars in the small boats belong to the ships module. [Round 97](../LOG.md#97--depth-behind-the-cork-and-at-the-bowl) isolated the cork and binding at full focus. [Round 108](../LOG.md#108--the-occupied-harbour-and-the-ascent), [round 121](../LOG.md#121--high-water-at-the-eight-boats) and [the rehearsal](../LOG.md#122--the-second-rehearsal-in-the-landscape) motivated another look at the shoulder joints and wear against [reference 6](../../refs/ref6.png). The [earlier cut](../../out/scratch/rehearsal/colour-rims.png) shows similar pale patches and handle profiles across the quay jars.

### Joints and binding

The two pulled handle profiles differ through the outward bow, span of the crown and angle into the neck. Both retain the old hand centres. Each starts as a broad patch following the actual radius of the shoulder, narrows around the grip and widens again into the curve of the neck. The shoulder and neck attachments are part of the strap mesh. The carried body and stopper still share a single local frame and two placement IDs. The open jar is a single placement.

Two pared wooden plugs retain a pad of fibre under their flanges. Their different cord spacings, compression channels, retaining turns and trailing ends are visible from above. The cord now rises continuously in a spiral under the lip. In the stand the paired turns ease inward at each stake. Two or three extra bindings follow the upper crossings at different posts. The first trial of those bindings had a sharp reversal at the last turn. Leading the tail around the outside of the turn fixed the inverted normals. The final stand has the original orientation, keeping the reported rack envelope tight.

The number of actual small recesses in the fired body was reduced at the shoulder and lip. The transport branch in the pottery material still follows the local throwing ridges, damp side and contact lines. Lighter deposits have less contrast and cover less of the handled areas. Firing variation and the local-frame projection remain in place.

### Panel map

Read each sheet across and then down, [clay first](../../out/scratch/props-r7/clay/) and [colour second](../../out/scratch/props-r7/colour/). The fixture uses the same placements as Trial 4. The four-module study includes terrain, harbour, ships and life. Its background excludes the other districts. Separate pottery evidence covers frame 432 and the next push.

| Sheet | Panel | Subject | Camera or frame |
| --- | --- | --- | --- |
| joints | A, B | `props.freight`, `props.amphora`, `props.open` against the `fixture.stage` supports | cargo-a-face, cargo-b-above |
| joints | C, D | `props.freight` upper wicker binding, shoulder, neck and stopper | cargo-c-binding, cargo-d-lip |
| contacts | A, B | `harbour.freight` from above and below | harbour-freight-detail, harbour-freight-low |
| contacts | C, D | `ships.freight` with the ship's battens and retaining cords | ships-freight-detail, ships-rack-oblique |
| contacts | E, F | `life.amphora` at the carrier's hand | life-amphora-palm, life-amphora-detail |
| route | A, B | `harbour.freight` at the start and middle of the push | 360 at 12.000 s, 396 at 13.200 s |
| route | C, D | `harbour.freight` at the change of focus | 427 at 14.233 s, 431 at 14.367 s |
| f431 | Single crop | `harbour.freight` at native sampling | 431, x 1460, y 510, width 864, height 558 |

### Checks and costs

On the studio A40, the props construction test passed in 1.45 s. Both ear styles span the hand anchors. The moving assembly retains the stopper transform. Across seeds 0–23 the packed kit fits inside 424.177 × 750.905 × 423.900 mm. The tilted sealed and open jars still meet floor and wall to within 0.3 mm at the two fixture placements. The slung case test still measures 426.555 mm between its stopper knots.

The new freight group uses 82,674 unique triangles for both forms, up 12,450. The full kit reuses 44 meshes and 543,002 unique triangles across 5,188 placements. The test keeps the earlier budgets for the other items and allows 35,000 more triangles for the freight family. The partial assembly took 69.241 s, with 20,544 meshes, 22,233,269 unique triangles and 911,162 placements. The inventory includes 1,354 `harbour.freight`, 577 `ships.freight` and 174 `life.amphora` placements, including the individual parts of each assembly.

The fixture and registered contacts are at time zero. The route uses the edit camera, its moving focus, a 1/60 s shutter and frame times at 30 fps. All pairs use seed 42, two indirect bounces and the standard denoiser. The fixture uses 1152 × 648 at 10 samples per pixel. The contacts use 1216 × 684 at 12. The route uses 1920 × 1080 at 20, with a separate 3840 × 2160 still at 24 for the native crop.

The ship inspection shows a line passing through the open handle in C and along the group in D. The inner turns of the lower stand remain partly hidden. In E and F the hand wraps around the grip between the two broadened roots. The crown profile and height of the binding vary among the quay jars. The nearest dark jar retains pale spots on the rubbed shoulder. At native scale the rim retains a few facets under the lip and the rear cord shows some grain against the defocused background. These are sampled frames, with no claim of continuous contact during every movement.

### Reproduction on studio

Run the fixture separately to check the tilted vessels. Keep the renderer, camera sampler, test executable and analyser from the same build. Include the inventory option during the CPU cache build. The two film commands below generate inspection stills. No video encoder is involved. Render clay first, then repeat the GPU commands without `--clay` and change `clay` to `colour` in the output paths.

```sh
POD=studio ops/remote --noslot 'mkdir -p build/props-r7 out/scratch/props-r7/{clay,colour} &&
  flock build/build.lock cmake --build build -j10 &&
  cp build/{render,film,props_test,analyze} build/props-r7 &&
  ctest --test-dir build -R "^props$" --output-on-failure &&
  build/props-r7/props_test build/props-r7/kit.bin &&
  build/props-r7/render --only terrain,harbour,ships,life --cache build/props-r7/scene.bin \
    --inventory build/props-r7/labels.tsv --list-cameras build/props-r7/views.tsv'
POD=studio ops/remote 'cd build/props-r7 &&
  ./render --load kit.bin --w 1152 --spp 10 --clay --out clay/kit \
    --shot cargo-a-face,cargo-b-above,cargo-c-binding,cargo-d-lip &&
  ./analyze sheet ../../out/scratch/props-r7/clay/joints.png 2 448 clay/kit/shotcargo-*.png &&
  ./render --load scene.bin --w 1216 --spp 12 --clay --out clay \
    --shot harbour-freight-detail,harbour-freight-low,ships-freight-detail,ships-rack-oblique,life-amphora-palm,life-amphora-detail &&
  ./analyze sheet ../../out/scratch/props-r7/clay/contacts.png 2 432 \
    clay/shot{harbour-freight-detail,harbour-freight-low,ships-freight-detail,ships-rack-oblique,life-amphora-palm,life-amphora-detail}.png &&
  ./film --load scene.bin --frames 360,396,427,431 --w 1920 --spp 20 --clay --out clay/film &&
  ./analyze sheet ../../out/scratch/props-r7/clay/route.png 2 576 clay/film/0*.png &&
  ./film --load scene.bin --frames 431 --w 3840 --spp 24 --clay --out clay/native &&
  ./analyze crop clay/native/0431.png ../../out/scratch/props-r7/clay/f431.png 1460 510 864 558'
```
