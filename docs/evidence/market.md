# Market · round 1

## People and passage

Use `--only agora,market,life` for these points. Only the ten west and north stalls publish `vendor` and `buyer` anchors. The two stalls framing the lens at Z 78.5 and the parked cart have no people. Leave X −11.5…−8.5 clear from Z 82 to Z 69. The cart remains within X −8.5…−3, Z 70…76. The crossing pair and donkey at Z 58 are clear.

Coordinates in the table are metres. Add the local offsets to each `stall` through its yaw, with +Z facing its aisle. Vendor feet are (u + 0.135, 0, 0.18), facing the aisle. Buyer feet are (u − 0.135, 0, 1.51), facing back. Table top Y is 15.86, local Z 0.485…1.205. The hand target above clear wood is local (u, 1.10, 0.845), 0.665 m ahead of each person, for the right palms to offer and receive payment or a small parcel. Let life own any moving payment. The two arms need not meet at all times. Some stalls may be browsing or waiting.

| Pair index from zero | Stall X, Z | Local u | World hand target X, Y, Z |
| --- | --- | --- | --- |
| 0 | −41, 36 | −.33 | −40.155, 16.10, 36.33 |
| 1 | −41, 43 | .28 | −40.155, 16.10, 42.72 |
| 2 | −41, 51 | −.37 | −40.155, 16.10, 51.37 |
| 3 | −41, 58 | .14 | −40.155, 16.10, 57.86 |
| 4 | −34, 32 | .32 | −33.68, 16.10, 32.845 |
| 5 | −26, 32 | −.35 | −26.35, 16.10, 32.845 |
| 6 | −14, 32 | .12 | −13.88, 16.10, 32.845 |
| 7 | −5, 32 | −.28 | −5.28, 16.10, 32.845 |
| 8 | 5, 32 | .33 | 5.33, 16.10, 32.845 |
| 9 | 14, 32 | −.16 | 13.84, 16.10, 32.845 |

## Construction and layout

The two stalls at the entrance sell fruit, tableware and transport jars. The north and west stalls also offer loaves and olives. The [market builder](../../src/world/market.cpp) uses the twelve `stall` anchors in [the agora's order](agora.md#connections). Vendor and buyer tags alternate beginning with the first west stall. The parked two-wheeled handcart has its own footprint in front of the pottery seller. The separate donkey stands 15 m farther north and has no mechanical connection to it.

The canopy stands on tapering poles sunk in a collar of packing stones. Crossed and served turns take the rails and knees. Joined loom widths sag between the supports. Under the madder roof the side curtain gathers onto a lower pole. Its outer screen has 471 warp bundles and 35 horizontal courses with alternating crossings, worn sections and irregular loose ends. The knotted corner, poles and side curtain stay put. Each free canopy edge swings about its upper seam on a 32-sample cycle, 0.44 to 0.551 Hz. Drift follows the common breeze. The moving parts approximate cloth by a pinned strip with a shaped edge. The weave moves together in the wind.

The scales sit on three counters. Each beam pivots visually between the two eyes of a fork. Three fine lines support each pan. One side carries olives, the other a pierced weight, with four smaller sizes laid out within reach. No mechanical motion is applied to the beam. Below the cart, the runners bear on a squared axle with round journals. Each wheel has six felloes, twelve shouldered spokes, staggered iron shoes, a bored hub and a removable pin. Shaped chocks and two braced legs keep the load stationary. The two stepped draught shafts have wrapped grips. Cargo uses the shared [vessel and freight kit](props.md), including the toe packing and plugs.

## Measurements

The [contact probe](../../tests/market.cpp) reads the cached `agora,market` scene. It visits actual tyre vertices and tests the low points against the tessellated ground. The inventory reports larger bounds because the axis-aligned boxes include the corners of rotated wheels. The probe tests every market triangle against the shot 3 ray from (−10,16.65,81.5) to (85,95,−80) at t = 0. At each frame centre from 576 through 719 it compares all placement transforms to their previous values. It retests each changed placement in full. One madder edge, one striped edge and all ten edges along the stoas moved. These counts and the presence of all 28 market labels are required for the test to pass. An agora-only cache returned failure and listed all 28 absences. The useful test took 14.1 s on the host. It checks vendor hand clearance against conservative instance boxes at rest. It does not test life, animals or the rest of the city.

The [probe output](../../out/scratch/market-r1/checks.txt) records no market intersections with the frieze ray. The aisle extends at least from X −11.50985 to −8.36653. The moving camera lies inside the convex hull of its four Bézier controls, X −10.2…−9.8 and Z 70…81.5. This leaves more than 1.30 m on either side. The diagonal towards the stair starts at Z 69 and runs east between the rear stalls and the cart, away from the donkey reservation. The moving red and striped fabrics stay within X −13.86434…−11.54974 and −7.37408…−5.12966. The cart spans X −7.76724…−3.06334 and Z 73.12628…75.39570. Its tyres bed 0.67 and 5.44 mm into the soil. Merchandise clears the ten exchange points by at least 245.9 mm. The counter is 240 mm below each point.

At the [first colour study](../../out/scratch/market-r1/study-colour.png) the nearer post split the fig basket and the blue-striped corner covered the lower stair porch. The [first clay study](../../out/scratch/market-r1/study-clay.png) also showed empty space behind the tables. The revised left pole stands behind the fruit and the striped corner ends sooner. The red edge has different depths and broken runs of warp. Reseating the curtain and removing two unnecessary intermediate cross ties cleared the roof sag. The handcart cloth now falls over the bale, past the rail to the fringe. The initial measurement showed a 28 mm intrusion at the left boundary and a 5 mm overlap with the limit on the right textile. Moving the left display back 38 mm and the right rail back 31 mm produced the clearances above.

## Reproduction

Use the default development pod with `ops/remote`. All render calls use GPU slots. The development device is an NVIDIA RTX A4500. The source seed is `0x9a601d0`, with independent sequences for each stall. Against the 1,695,950 triangles and 55,410 instances in standalone agora, adding the market yields 3,315,978 triangles and 57,532 instances. The six-module context scene has 16,317 meshes, 14,806,285 unique triangles and 432,100 instances.

Run within a slotted remote call.

```sh
B=build/market-r1
O=out/scratch/market-r1
mkdir -p "$B" "$O"/{clay,colour}
flock build/build.lock cmake --build build -j10
flock build/build.lock g++ -Wall -Wextra -std=c++20 -O3 -Isrc tests/market.cpp \
  build/libscene.a -o "$B/market_check"
./build/render --only agora,market --cache "$B/study.bin" \
  --inventory "$B/labels.tsv" --list-cameras "$B/views.tsv"
"$B/market_check" "$B/study.bin" >"$O/checks.txt"
./build/render --only agora --cache "$B/empty.bin" --inventory "$B/empty.tsv"
if "$B/market_check" "$B/empty.bin" 2>"$B/no-market.log"; then exit 1; fi
wc -l "$B/no-market.log"
./build/render --only terrain,acropolis,temple,sculpture,agora,market \
  --cache "$B/scene.bin" --inventory "$O/labels.tsv" --list-cameras "$O/views.tsv"
```

The [inventory](../../out/scratch/market-r1/labels.tsv) and [camera table](../../out/scratch/market-r1/views.tsv) cover the six-module build. Both passes use renderer seed 42, 16 samples per pixel, two indirect bounces and the default denoiser. The centred shutter is 1/60 s. Unless indicated, time is 0 s with morning lighting, exposure 0 EV. Clay uses the morning override throughout. The module performs no grading.

Sheets 1–8 use 1024 × 576 source images. Read A–D across the first row, E–H the second and I–L the last. In each row append `-face`, `-oblique`, `-join`, `-detail` to the given stem in that order. For example 2G is `market-lash-join`. Sheets 7 and 8 use +0.85 EV in both passes to resolve the shadows under the cart. The other sheets use 0 EV.

| Matched sheets | A–D | E–H | I–L |
| --- | --- | --- | --- |
| [Clay 1](../../out/scratch/market-r1/clay/1.png) · [Colour 1](../../out/scratch/market-r1/colour/1.png) | `market-gate` | `market-madder` | `market-stripes` |
| [Clay 2](../../out/scratch/market-r1/clay/2.png) · [Colour 2](../../out/scratch/market-r1/colour/2.png) | `market-curtain` | `market-lash` | `market-trestle` |
| [Clay 3](../../out/scratch/market-r1/clay/3.png) · [Colour 3](../../out/scratch/market-r1/colour/3.png) | `market-fruit` | `market-linen` | `market-pottery` |
| [Clay 4](../../out/scratch/market-r1/clay/4.png) · [Colour 4](../../out/scratch/market-r1/colour/4.png) | `market-freight` | `market-basket` | `market-stores` |
| [Clay 5](../../out/scratch/market-r1/clay/5.png) · [Colour 5](../../out/scratch/market-r1/colour/5.png) | `market-west` | `market-north` | `market-shade` |
| [Clay 6](../../out/scratch/market-r1/clay/6.png) · [Colour 6](../../out/scratch/market-r1/colour/6.png) | `market-bread` | `market-balance` | `market-weights` |
| [Clay 7](../../out/scratch/market-r1/clay/7.png) · [Colour 7](../../out/scratch/market-r1/colour/7.png) | `market-cart` | `market-wheel` | `market-shaft` |
| [Clay 8](../../out/scratch/market-r1/clay/8.png) · [Colour 8](../../out/scratch/market-r1/colour/8.png) | `market-cargo` | `market-axle` | `market-stock` |

Example for the first row. Substitute the other stems and append both remaining rows in the stated order. The colour pass omits `--clay` and changes the output directories to `colour`.

```sh
./build/render --load "$B/scene.bin" --quality preview --clay --w 1024 --spp 16 \
  --shot market-gate-face,market-gate-oblique,market-gate-join,market-gate-detail \
  --out "$B/clay"
./build/analyze sheet "$O/clay/1.png" 4 576 \
  "$B"/clay/shotmarket-{gate,madder,stripes}-{face,oblique,join,detail}.png
```

[Clay 9](../../out/scratch/market-r1/clay/9.png) and [colour 9](../../out/scratch/market-r1/colour/9.png) use three columns 736 pixels wide. The source frames are 1280 × 720. A–C show shots `1`, `3`, `7` at time zero. D–F show `market-film-576`, `market-film-594`, `market-film-612` at 19.2, 19.8, 20.4 s. G–I show `market-film-648`, `market-film-684`, `market-film-719` at 21.6, 22.8, 23.9666667 s. All six use the [film camera](../../src/world/cameras.cpp) with its velocities and midday lighting in colour. These are individual stills. The frame timings use `--time` with the listed values.

[Clay 10](../../out/scratch/market-r1/clay/10.png) and [colour 10](../../out/scratch/market-r1/colour/10.png) use four columns 600 pixels wide. A–D show `market-madder-join` and E–H show `market-stripes-detail`. Both rows sample 0, 0.35, 0.83 and 1.37 s in that order. Source frames are 1280 × 720. Read the thin changing silhouette of the broken weft against the sky and the moving cloth against the stationary corner brace.

## Label to panel map

Every panel reference applies to the clay and colour paths in the corresponding row above. The names below omit the common `market-` prefix and use that row's suffixes. Shot 3 at time zero is the numbered market context in 9B. The north row is visible at a distance there. The west row is partly hidden by the madder stall and is shown separately in 5A–D.

| Inventory label | Use and contact to inspect | Camera stems | Panels | Context |
| --- | --- | --- | --- | --- |
| `market.poles` | Packed foot, branch scars, paired rails and knee | gate, lash, shade | 1A–D, 2E–H, 5I–K | 3 |
| `market.lashing` | Crossed, served and cinched turns at the timber crossings | stripes, curtain, lash | 1K, 2C–G | 3 |
| `market.madder` | Sloping panel seams, open weave and broken warp | madder | 1E–H, 10A–D | 3 |
| `market.curtain` | Side shade secured to the low rail and gathered at the pole | curtain | 2A–D | 3 |
| `market.stripe` | Dyed bands across the blue-striped awning, overlap and free threads | stripes | 1I–L, 10E–H | 3 |
| `market.shades` | Ten stall covers, four different elevations and textile treatments | west, north, shade | 5A–C, 5E–G, 5I–J, 5L | 3 |
| `market.trestles` | Board edges, diagonal stiffeners, pins and keyed cross tie | trestle | 2I–L | 3 |
| `market.linen` | Striped runner caught under onion basket and falling past counter | linen | 3E–H | 3 |
| `market.figs` | Packed fruit, short stems and eyes in a handled basket | fruit | 3A–D | 3 |
| `market.onions` | Papery bulbs and root ends over the runner | fruit, basket | 3A–C, 4G–H | 3 |
| `market.pomegranates` | Crowned fruits, the leftmost loaded basket | fruit, basket | 3A–B, 4E–F | 3 |
| `market.baskets` | Empty reed basket, carrying loops and interleaved floor | west, stock | 5C–D, 8I–L | 3 |
| `market.hydria` | Two lifting handles below the third pouring grip | pottery, stock | 3I–K, 8I–K | 3 |
| `market.jars` | Two-handled footed storage jars with dark shoulders | pottery, freight | 3I–J, 4A–B | 3 |
| `market.jugs` | Smaller pitchers near the bowls and on the right display | fruit, linen, freight | 3A–B, 3E–F, 4A–B | 3 |
| `market.bowls` | Ring feet, turned rims and fired interiors | trestle, pottery | 2J, 2L, 3L | 3 |
| `market.amphorae` | Pointed jars in stands, binding around stoppers | freight, cargo | 4A–D, 8A–B, 8D | 3 |
| `market.crates` | Empty stock case behind the counter, brace, grips and skids | stores | 4I–K | 3 |
| `market.bales` | Compressed folds under ties, stacked below the cart cloth | stores, cargo | 4I–L, 8A–C | 3 |
| `market.sacks` | Cinched tops and contents bearing on the deck | cargo, fruit | 8A–C, 3A | 3 |
| `market.bread` | Scored seeded crusts resting on the grain of the counter | north, bread | 5G–H, 6A–D | 3 |
| `market.balance` | Pivot between two eyes, suspended pans on three lines | balance, weights | 6E–K | 3 |
| `market.weights` | Pierced and marked bronze weights, one on the pan | weights | 6I–L | 3 |
| `market.olives` | Fruit loaded on the opposite pan | balance | 6E–F, 6H | 3 |
| `market.cart` | Stock bed, slatted sides, applied cleats and chocks | cart, axle | 7A–D, 8E–H | 3 |
| `market.wheels` | Joined rims, pegs, spokes, stepped hub, pin, axle and straps | wheel, axle | 7E–H, 8E–H | 3 |
| `market.shafts` | Grips with bindings, legs and shaft attachment at the runners | shaft, axle | 7I–L, 8E | 3 |
| `market.cargo` | Cords around the stakes and the cloth tucked over freight | cargo | 8A–C | 3 |

## Observations and handoff

The [shot 3 comparison](../../out/scratch/market-r1/comparison.png) puts the 1672 × 941 reference at left and a 1280 × 720 six-module render at right, resized to 1064 pixels each. The red cloth reaches about 28% across the frame from the left. The reference covers nearly half. Its wider projected shadow would require extending beyond the agreed 3 m passage or farther down the square. In 9B the cart wheel, separate baskets, horizontal stoa, stair porch and narrow band of the temple are visible together. In 9D–F the lens clears the two front poles, passes the cloth and moves alongside the parked cart. In 9G–I the stoa and its six displays fill the lower third.

The [measurements](../../out/scratch/market-r1/stats.txt) at source resolution give display luma 104.45 versus 119.44, mean saturation 42.00% versus 43.84% and mean R−B 4.21 versus 34.52. The near cart side and the shaded pottery remain darker than the photograph. This build also has a larger patch of uninterrupted blue sky and bare terraces. Houses, planting, people, animals and the rest of the harbour are absent from the six-module checks. Review the full city with the same cameras, hand targets and exposures before any change to scene lighting. At close range 2H shows the open weave throwing a pattern on the post, and 10A–D shows the gap at the tear changing as the screen moves. The enlarged crust in 6D still shows some angular colour transitions. Individual fabric strands at the rim share the motion of their hem.

The 96 clay inspection views took 93.67 s in two batches on the shared pod. The 1280 × 720 shot 3 in colour took 1.877 s including PNG for this subset. These are preview measurements. They do not estimate the cost of a 4K city frame.

```sh
./build/analyze stats refs/ref3.png "$B/colour/shot3.png" >"$O/stats.txt"
./build/analyze sheet "$O/comparison.png" 2 1064 refs/ref3.png "$B/colour/shot3.png"
```
