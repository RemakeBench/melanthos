# Shared pottery, freight and produce · trial 2

## Placement

Create one `polis::props::Kit kit(w.s)` per module. The kit builds meshes on first use and registers no world module. The [header](../../src/props.hpp) gives local grip coordinates and measured dimensions. The origin is the centre of the support surface. Local +Z faces the viewer and +Y points up.

```cpp
props::Kit kit(w.s);
kit.place(props::Item::Freight,translate(p)*rotY(yaw),"harbour.freight",seed,motion);
```

The last two arguments are optional. The seed selects the firing batch, slip treatment, tint and produce layout. Use the caller’s label for the whole load. A rotating or translating load carries every part with it, including individual fruit. `Freight` includes the stand. `Amphora` and `OpenAmphora` need support. In the [fixture](../../tests/props.cpp) their toes are 4.5 mm above the nominal floor origin before a backward tilt of 0.280 or 0.285 rad toward a wall 312 mm away. After rotation the lowest surface and the shoulder meet their supports within 0.29 mm. The inventory encloses rotated boxes, so the lowest bound falls below the toe.

## Trial sheets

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

## Reproduction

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

## Observations

The [first cargo sheet](../../out/scratch/props-r1/cargo-colour.png) showed repeated triangular flecks over the fired clay. The revised jars carry small irregular pits near contact bands, with a few marks at the rolled lip. The point rests on woven packing as in the [quay reference](../../refs/ref6.png). The [first market close-up](../../out/scratch/props-r1/fruit-colour.png) showed flat sides on the figs. The second pass doubles the section sampling and uses more reed turns and fuller piles of fruit to approach the [market reference](../../refs/ref3.png). The [first drying pots](../../out/scratch/props-r1/clay-colour.png) inherited holes from plaster. The second pass uses the dedicated dry clay material. Fired pots still show more dark mottling than the [workshop reference](../../refs/ref4.png). Crate planks carry grain along each of the four board directions, with less edge damage than the quay boards. The fixture shows construction and contact under direct light. Final colour and use require the city placements and their shadows.
