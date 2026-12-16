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
