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

## Round 2 · Trading across the square

The [assembled reference study](../../out/scratch/market-r2/comparison.png) compares ref3 at left with the new market at right. The twelve original stalls and all twenty standing positions remain. Six smaller unroofed tables fill three spaces in front of the porticoes and serve three groups already in the square. Their locations in metres are (−21.52,31.81), (−0.30,31.84), (−40.86,47.129), (−26.88,51.29), (−18.09,37.69) and (9.539,50.979). They publish no extra people. A back counter under each large shade carries heavier stock.

* The left rail rises diagonally over the corner, extending north with a second bracing timber, a loosened patch in the weave and the broken red warp below. Long frayed ends now fall beside the tied screen. The other shades each have eight movable sections of unequal width beneath a double header. The sections turn on a common sloping seam at staggered phases. A hem and its own fringe travel together. Binding over the top hides the small rotation at the join. There is no continuous cloth simulation. Five side screens gather back toward the poles. Post sockets use driven wedges and buried chips, with the pack concentrated on one side.
* A shorter return carries another line of lidded and open pottery. Two domestic amphora profiles stand on ring feet. The lid has a locating flange. Narrow painted bands, a climbing vine, wheel chatter and patches of rubbed slip cross the fired shoulders. The same stoppered jars with pointed toes in reed stands still arrive in the cart. The new cloth stacks turn back through eight layers. Inside each kit case they begin 51 mm above the floor datum, clear of the handhold stoppers. The deeper hanging grip on the pottery seller’s case is the [kit's second rope profile](props.md).
* Three batches of bread vary in shape, oven colour, scoring and seed density, with loose crumbs on the boards. The small loaf carries crossing slashes and the longer one has three cuts. Cured olives have a dimple at one end, a slightly crooked tip, short longitudinal wrinkles and, on some, remnants of the stem. The bronze weights have broad flat seats, rounded shoulders, a raised turtle inside a ring and finger notches on the edge.
* Each shaft rests between two jaws of a separate braced stand. Pull the keeper and ring pin at each side to lift the shafts out. The cart stays chocked and stationary. Three new rope runs take their upper contour from cuts through the actual cargo triangles. A taut line follows the upper convex hull between two metal eyes, so the ridges of the cloth and the gathered necks of the sacks determine where it bends. Separate snubbing loops below the jar handles take the load back to the stakes.

### Reproduction and cameras

Run within a regular GPU slot on the development pod. The build uses the seed and renderer defaults from round 1, including 42 for the renderer, 0x9a601d0 for the stalls, two indirect bounces, the default denoiser and a centred 1/60 s shutter. Use one copy of the executable and reload the same scene in both passes. The [inventory](../../out/scratch/market-r2/labels.tsv) and [camera list](../../out/scratch/market-r2/views.tsv) cover the occupied assembly. The city outside this view omits walls, potters, ships, galleys, harbour, cloth and effects.

```sh
B=build/market-r2
O=out/scratch/market-r2
mkdir -p "$B"/{clay,colour} "$O"/{clay,colour}
flock build/build.lock cmake --build build -j10
cp build/render "$B/inspection"
cp build/market_check "$B/probe"
"$B/inspection" --only terrain,acropolis,temple,sculpture,theatre,agora,houses,market,vegetation,understory,animals,life \
  --cache "$B/scene.bin" --inventory "$O/labels.tsv" --list-cameras "$O/views.tsv"
"$B/probe" "$B/scene.bin" >"$O/checks.txt"
```

Sheets 1–9 use 896 × 504 sources at time zero. Read across then down. Append `-face`, `-oblique`, `-join`, `-detail` to each camera stem in that order. Clay uses 10 samples and −0.64 EV. Colour uses 15 samples and 0 EV. The numbered context for every label in this round is 3, supplemented by four timed poses. The inspections use morning lighting. The four film poses use the noon preset in colour.

| Matched sheets | A–D | E–H | I–L |
| --- | --- | --- | --- |
| [Clay 1](../../out/scratch/market-r2/clay/1.png) · [Colour 1](../../out/scratch/market-r2/colour/1.png) | `market-gate` | `market-madder` | `market-lash` |
| [Clay 2](../../out/scratch/market-r2/clay/2.png) · [Colour 2](../../out/scratch/market-r2/colour/2.png) | `market-curtain` | `market-stripes` | `market-shade` |
| [Clay 3](../../out/scratch/market-r2/clay/3.png) · [Colour 3](../../out/scratch/market-r2/colour/3.png) | `market-fruit` | `market-basket` | `market-jars` |
| [Clay 4](../../out/scratch/market-r2/clay/4.png) · [Colour 4](../../out/scratch/market-r2/colour/4.png) | `market-trestle` | `market-stores` | `market-folds` |
| [Clay 5](../../out/scratch/market-r2/clay/5.png) · [Colour 5](../../out/scratch/market-r2/colour/5.png) | `market-bread` | `market-balance` | `market-weights` |
| [Clay 6](../../out/scratch/market-r2/clay/6.png) · [Colour 6](../../out/scratch/market-r2/colour/6.png) | `market-pits` | `market-yard` | `market-end` |
| [Clay 7](../../out/scratch/market-r2/clay/7.png) · [Colour 7](../../out/scratch/market-r2/colour/7.png) | `market-west` | `market-north` | `market-stock` |
| [Clay 8](../../out/scratch/market-r2/clay/8.png) · [Colour 8](../../out/scratch/market-r2/colour/8.png) | `market-cart` | `market-fork` | `market-shaft` |
| [Clay 9](../../out/scratch/market-r2/clay/9.png) · [Colour 9](../../out/scratch/market-r2/colour/9.png) | `market-cargo` | `market-restraint` | `market-freight` |

[Clay 10](../../out/scratch/market-r2/clay/10.png) and [colour 10](../../out/scratch/market-r2/colour/10.png) have four columns for 576, 612, 648 and 719 at 19.2, 20.4, 21.6 and 23.96666667 s. A–D show `market-film-576`, `market-film-612`, `market-film-648` and `market-film-719`. E–H show `market-madder-join` and I–L show `market-stripes-detail`. Each batch uses the same time for the scene and the lens, with a 1088 × 612 source per view. Check the red thread ends against the post and the gap between the two sections of striped cloth.

[Clay 11](../../out/scratch/market-r2/clay/11.png) and [colour 11](../../out/scratch/market-r2/colour/11.png) give the full context with three contacts at 1376 × 774, time zero. A is camera `3`. B–D are `market-pottery-oblique`, `market-linen-join` and `market-wheel-oblique` respectively. The [comparison](../../out/scratch/market-r2/comparison.png) uses the same shot 3 with the reference at left.

Use one comma list per batch at each resolution and time. The first row of sheet 1 and first column of sheet 10 give the pattern. Omit `--clay --exposure -0.64` for colour and replace `--spp 10` with `--spp 15`. Repeat the time option for each film pose. Substitute the matching output directories when making the colour sheets.

```sh
"$B/inspection" --load "$B/scene.bin" --clay --exposure -0.64 --w 896 --spp 10 \
  --shot market-gate-face,market-gate-oblique,market-gate-join,market-gate-detail --out "$B/clay"
"$B/inspection" --load "$B/scene.bin" --clay --exposure -0.64 --w 1088 --spp 10 \
  --time 19.2 --shot market-film-576,market-madder-join,market-stripes-detail --out "$B/clay/f576"
"$B/inspection" --load "$B/scene.bin" --clay --exposure -0.64 --w 1376 --spp 10 \
  --shot 3,market-pottery-oblique,market-linen-join,market-wheel-oblique --out "$B/clay"
./build/analyze sheet "$O/clay/1.png" 4 396 \
  "$B"/clay/shotmarket-{gate,madder,lash}-{face,oblique,join,detail}.png
./build/analyze sheet "$O/clay/10.png" 4 448 \
  "$B"/clay/f{576,612,648,719}/shotmarket-film-*.png \
  "$B"/clay/f{576,612,648,719}/shotmarket-madder-join.png \
  "$B"/clay/f{576,612,648,719}/shotmarket-stripes-detail.png
./build/analyze sheet "$O/clay/11.png" 2 550 \
  "$B"/clay/shot{3,market-pottery-oblique,market-linen-join,market-wheel-oblique}.png
./build/analyze sheet "$O/comparison.png" 2 960 refs/ref3.png "$B/colour/shot3.png"
./build/analyze stats refs/ref3.png "$B/colour/shot3.png" >"$O/stats.txt"
```

### Panel guide for the revised assembly

Every entry uses both passes of the listed panels. Reference 3 and camera 3 in panel 11A provide the common context. The preceding round retains the reverse angles on unchanged hardware, the isolated axle and the bench before people were placed.

| Inventory label | Construction, contact or action | Matched panels |
| --- | --- | --- |
| `market.poles` | Supported diagonal over entrance, wedges and banked chips at socket | 1A–F, 1K, 2I–L |
| `market.lashing` | Turns over crossing rails, loop around curtain and loose cord ends | 1I–L, 2B–D |
| `market.madder` | High woven corner over fruit, thinning and broken threads, moving lower edge | 1E–H, 1L, 10A–C, 10E–H |
| `market.curtain` | Gathered side screen tied to the upright behind the baskets | 2A–D, 11B |
| `market.trestles` | Worn board edges, pegged knees, ground contact and return table | 3I–K, 4A–D, 6F–I |
| `market.figs` | Full basket on the counter beside the runner, fruit and stems | 3A–D |
| `market.onions` | Papery necks in a wicker basket on the folded runner | 3A–C, 3G–H, 11B–C |
| `market.linen` | Runner over the counter and folded stock bearing inside the cases | 3A–C, 4I–L, 9E–G, 11C |
| `market.jugs` | Small pouring pots beside the larger lidded vessels | 3I–L, 7D, 9I, 11B |
| `market.bowls` | Open footed dishes on table ends, beside the balance | 3I–K, 5E–F, 7D |
| `market.hydria` | Water pot with pouring and carrying grips, behind the open basket | 7I–L, 2C |
| `market.jars` | Open jar behind the folded cloth and pair of small pots on the low bench | 3I, 9I–J |
| `market.sacks` | Tied gather and compressed bag against cargo lines | 4E, 6H, 9A–B, 9F |
| `market.pomegranates` | Crowned fruit and grip at the near end of the first counter | 3A–B, 3E–F |
| `market.baskets` | Unloaded carrier with woven floor, bound lip and lifting loops | 3E, 7D, 7I–L |
| `market.amphorae` | Domestic feet, slip and lid, freight cradles, plugs and rope at neck | 3I–L, 9A–D, 9I–L, 11B |
| `market.stripe` | Roof, tied header and independently lifting panels on the right | 1D, 2E–H, 10I–L |
| `market.crates` | Case runners on earth, rope grip in bore, folded cloth below and above rim | 4E–G, 4I–L, 6H–I |
| `market.bales` | Soft parcels compressed by crossing ties under stacked goods | 4E–H, 6H, 9E–F |
| `market.shades` | Stoa-side covers with staggered pitch, separate end screens and stalls in use | 2I–L, 6I–L, 7A–C, 7E–G |
| `market.balance` | Bronze beam on fork and pin, three cords to each pan | 5E–H |
| `market.weights` | Graduated bronze pieces with struck relief, largest in pan | 5F, 5I–L |
| `market.olives` | Tipped fruit, wrinkles, pits and stems above the curved pan | 5F, 5H, 6A–D |
| `market.bread` | Three batches, opened scores, embedded seeds, loose crumbs at flat base | 5A–D, 7G–H |
| `market.wheels` | Spokes, shoes and hub pin with tread against the chock | 8A–C, 11D |
| `market.cart` | Cleated timber box on runners, braced end and chocks | 8A–D, 8J, 11D |
| `market.shafts` | Forked stand, cross braces, pull ring, draw poles and leather grips | 8A, 8E–L, 11D |
| `market.cargo` | Ropes over textile stack, sack and jar shoulders, eyes on the sides | 9A–H |

### Checks on the assembled scene

The final city subset on the RTX A4500 contained 23,417 meshes, 37,534,991 unique triangles, 1,671,756 instances and 216 people. The [probe](../../tests/market.cpp) took 31.246 s to load and check it. The [output](../../out/scratch/market-r2/checks.txt) records both lines from the shot 3 eye to (85,90,−80) and (85,95,−80). Both pass the market without intersections. The probe checks every market triangle at time zero, then re-evaluates every market transform and checks every changed triangle at every frame centre from 576 to 719. It reads the current pose without rebuilding the other modules' acceleration structures. It requires 1 moving red placement, 8 striped and 80 elsewhere, and all 28 market labels.

* **Passage.** The first display trial put a lidded vessel 78 mm into the lane. Moving the low return inward left X −11.509852 to −8.367126 open, a width of 3.142726 m. The closest market vertex to the diagonal is 2.008373 m from its centre. The minimum vertex distance to the rectangular group reserve X −19.6…−0.98, Z 62…68.3 is 4.826279 m. The closest instance box to the ten hand targets excluding the counter is 246.536 mm away. The counter is 240 mm below. Individual garment and hand contacts are outside the scope of this probe.
* **Cart.** The wheels sit 2.357 and 1.810 mm into the surface of `agora.earth`. The two lowest points of the stand sit 8.343 and 6.765 mm below it. Across the parked load X ranges from −7.764982 to −3.063344, Z from 73.126282 to 75.395699.
* **Fruit.** For each loaded basket the probe transforms the individual fruit vertices into basket coordinates. Up to Y = 230 mm it compares radial distance with the wicker profile in `props.cpp` plus its 19 mm outer weft. Five baskets carry 482 figs, eight carry 444 onions, ten carry 300 pomegranates. The smallest respective margins to that outer envelope are 18.587, 13.954 and 23.607 mm. The test fails on any missing or empty basket, fruit below the base or a vertex projecting through the outer profile. It does not test individual reed contacts, interior pressure or fruit-to-fruit collisions.

### Findings against ref3

The [measurements](../../out/scratch/market-r2/stats.txt) compare the 1672 × 941 original with the source-resolution 1376 × 774 render. Mean display luma is 110.98 against 119.44 in ref3. Mean saturation is 40.10% against 43.84%, R−B is 14.55 against 34.52. This assembly still has more sky, a shorter red overhang and lower apparent placement of the stoa. The open weave reaches about one third across shot 3. The reference has nearer half the width in red. At the current morning sun angle the left table and ground are more exposed than in the reference, while the cart side and pottery on the right are darker. No local exposure correction was applied to the numbered comparison.

The first assembled inspection showed an exposed pole through the cloth, ropes entering the jar shoulders and repeated round loaves. In the final clay pass 2L has the rail end tucked under the bound edge and 9D shows two separate lines climbing to the neck lashing between the grips. In 5B the elongated loaf lies in front of the three shorter loaves. In 10D the madder mantle clears both displays. The cart wheel and the corner of the fruit table stay in frame at the cut. Sheet 10 samples movement at four instants only. The lower fringe flexes in sections and some of its strands still travel together. The close-up vine band in 11B has visible stepped edges.

Geometry and probe revision `0109f5d`. All 28 market labels in the inventory appear in the guide above. For sheets 1–9 the 108 inspections took 42.524 s in clay and 80.044 s in colour on the shared device. The complete evidence directory occupies 31 MiB.

## Round 3 · Wind, work surfaces and loads

This pass addresses the nine construction notes and two movement notes in [review 53](../LOG.md#53--the-market-and-the-passing-crowd). All twelve stall anchors, ten exchanges and the cart frame use the previous positions. `market.jars` now includes the two household profiles with fitted lids. The packed long-distance vessels in wicker remain `market.amphorae`. See the [previous panel guide](#round-2--trading-across-the-square) for the unchanged work.

### Paired inspections

Read across, then down. In sheets 1–4 each row gives four cameras in the order `-face`, `-oblique`, `-join`, `-detail`. Add those endings to the stems in the table. The two-module build leaves a visible edge on the paving in distant backgrounds. Use sheets 5–6 for the assembled city.

| Paired panels | A–D | E–H | I–L |
| --- | --- | --- | --- |
| [Clay 1](../../out/scratch/market-r3/clay/1.png) · [Colour 1](../../out/scratch/market-r3/colour/1.png) | `market-madder` | `market-stripes` | `market-socket` |
| [Clay 2](../../out/scratch/market-r3/clay/2.png) · [Colour 2](../../out/scratch/market-r3/colour/2.png) | `market-onion` | `market-linen` | `market-jars` |
| [Clay 3](../../out/scratch/market-r3/clay/3.png) · [Colour 3](../../out/scratch/market-r3/colour/3.png) | `market-packet` | `market-folds` | `market-restraint` |
| [Clay 4](../../out/scratch/market-r3/clay/4.png) · [Colour 4](../../out/scratch/market-r3/colour/4.png) | `market-pits` | `market-weights` | `market-freight` |

[Clay 5](../../out/scratch/market-r3/clay/5.png) and [colour 5](../../out/scratch/market-r3/colour/5.png) use two columns. A–D are `3`, `market-shade-face`, `market-balance-face` and `market-pottery-oblique`. The [shot 3 comparison](../../out/scratch/market-r3/comparison.png) puts the reference on the left.

[Clay 6](../../out/scratch/market-r3/clay/6.png) and [colour 6](../../out/scratch/market-r3/colour/6.png) use four columns at frames 576, 612, 648 and 719. A–D are `market-film-576`, `market-film-612`, `market-film-648` and `market-film-719`. E–H hold `market-madder-join` fixed, I–L hold `market-stripes-detail` fixed. The scene clock in each column is 19.2, 20.4, 21.6 and 23.96666667 seconds respectively.

| Inventory label | Object and contact | Camera stems after `market-` | Clay and colour | Numbered context |
| --- | --- | --- | --- | --- |
| `market.poles` | Staked uprights, buried 322 mm, with three wooden cheeks, five turns of rope, packing wedges and stones | socket, shade | 1I–L, 5B | 3 |
| `market.madder` | Fixed overlapping laps over the high rail, variable warp and weft spacing with secondary yarns thinning over the sun screen, broken ends below | madder | 1A–D, 6A–C, 6E–H | 3 |
| `market.stripe` | Eight hemmed widths gathered over a brace, each with a separately bending lower fold | stripes | 1E–H, 6A–C, 6I–L | 3 |
| `market.onions` | Five profiles of red and gold onions with fine dry roots, peeling shoulders and a hollow cut end inside a basket | onion, linen | 2A–F | 3 |
| `market.linen` | Runner bears under wicker and falls over the board. A continuous length turns back seven times to form eight layers. The highest cloth indents under two restraints. | linen, folds, restraint | 2E–H, 3E–F, 3H–K | 3 |
| `market.jars` | Fitted lids, handled necks and a foot ring. The trailed vine and leaves follow the thrown shoulder. Chips remove clay at lip and base. | jars, freight, pottery | 2I–L, 4I–L, 5D | 3 |
| `market.bales` | Three bindings sit in compressed channels around two variants of folded goods with a stitched end seam | packet, folds, restraint | 3A–F, 3I–J | 3 |
| `market.cargo` | Cart restraint follows the top of the folded cloth and returns to the rail pegs | restraint | 3I–L | 3 |
| `market.olives` | Dimpled and partly stemmed fruit with hairline scars in a suspended bronze pan | pits, balance | 4A–E, 5C | 3 |
| `market.weights` | Turtle punch in pan, smaller leaf and fraction marks on four differently worn castings beside the scale | weights, balance | 4E–H, 5C | 3 |

### Build and exposure

The dev build froze `build/market-r3/orbit` for both caches. The [market inventory](../../out/scratch/market-r3/stalls-labels.tsv) and [market cameras](../../out/scratch/market-r3/stalls.tsv) describe sheets 1–4. The [city inventory](../../out/scratch/market-r3/labels.tsv) and [city cameras](../../out/scratch/market-r3/views.tsv) describe sheets 5–6. The complete assembly has 63,168,743 unique triangles and 2,106,038 instances. It built in 114.020 s. To repeat the build and measurements on dev, run the following in a CPU-only `ops/remote --noslot` call.

```sh
B=build/market-r3
O=out/scratch/market-r3
mkdir -p "$B"/{clay,colour} "$O"/{clay,colour}
flock build/build.lock cmake --build build -j10
cp build/render "$B/orbit"
cp build/market_check "$B/probe2"
"$B/orbit" --only agora,market --cache "$B/test.bin" \
    --inventory "$O/stalls-labels.tsv" --list-cameras "$O/stalls.tsv"
"$B/orbit" --cache "$B/scene.bin" --inventory "$O/labels.tsv" --list-cameras "$O/views.tsv"
"$B/probe2" "$B/test.bin" >"$O/contacts.txt"
"$B/probe2" "$B/scene.bin" >"$O/checks.txt"
```

The market construction seed is `0x9a601d0`. The renderer uses seed 42, two indirect bounces, denoising and a 1/60 s shutter. Clay uses 10 samples and −0.64 EV throughout. Colour uses 17 samples on 1–4, 15 on 5–6 and 0 EV throughout. At time zero the detail sources are 896 × 504 and context sources 1216 × 684. All timed sources are 960 × 540. Cameras use their registered lighting. The first four sheets took 12.875 s in clay and 22.808 s in colour for 48 shots per pass.

Use slotted `ops/remote` calls with the same B and O directories. The example below gives the first row, the context and the second column of the timed sheet. For the complete batch, concatenate all 48 inspection names in row order into the first comma list. Repeat the last render at the other three times with the corresponding film name and frame directory. Substitute `colour` for `clay` in both directory names, omit `--clay --exposure -0.64` and use the sample counts above for the matched pass.

```sh
T=$B/clay
E=$O/clay
"$B/orbit" --load "$B/test.bin" --w 896 --spp 10 --clay --exposure -0.64 \
    --shot market-madder-face,market-madder-oblique,market-madder-join,market-madder-detail --out "$T"
"$B/orbit" --load "$B/scene.bin" --w 1216 --spp 10 --clay --exposure -0.64 \
    --shot 3,market-shade-face,market-balance-face,market-pottery-oblique --out "$T"
"$B/orbit" --load "$B/scene.bin" --w 960 --spp 10 --clay --exposure -0.64 --time 20.4 \
    --shot market-film-612,market-madder-join,market-stripes-detail --out "$T/f612"
./build/analyze sheet "$E/1.png" 4 396 \
    "$T"/shotmarket-{madder,stripes,socket}-{face,oblique,join,detail}.png
./build/analyze sheet "$E/5.png" 2 585 \
    "$T"/shot{3,market-shade-face,market-balance-face,market-pottery-oblique}.png
./build/analyze sheet "$E/6.png" 4 432 \
    "$T"/f{576,612,648,719}/shotmarket-film-*.png \
    "$T"/f{576,612,648,719}/shotmarket-madder-join.png \
    "$T"/f{576,612,648,719}/shotmarket-stripes-detail.png
./build/analyze sheet "$O/comparison.png" 2 688 refs/ref3.png "$B/colour/shot3.png"
./build/analyze stats refs/ref3.png "$B/colour/shot3.png" >"$O/stats.txt"
```

### Passage, movement and seating

Both the [market check](../../out/scratch/market-r3/contacts.txt) and [city check](../../out/scratch/market-r3/checks.txt) exited successfully. The full probe took 38.921 s. It inspects every market triangle at time zero and retests every changed placement at each frame centre from 576 through 719. At all centres the two rays from the shot 3 eye to (85, 95, −80) and (85, 90, −80) avoid the market. The entrance is clear from X −11.508302 to −8.367126. The nearest vertices remain 2.008 m from the diagonal and 4.826 m from the crowd reserve. Static hand targets retain 246.536 mm clearance above the tables, excluding the table itself.

The extra contact test evaluates frame centres and both shutter limits for 432 samples. In local coordinates of the moving red web the largest displacement of the 84 independently keyed thread roots from their first sample is 0.078 mm. For the eight pairs of striped folds the two ends of the common hinge axis diverge by at most 0.571 mm. The smallest measured angular excursion relative to the carrying cloth is 0.438 radians on the red and 0.421 on the stripes. The probe rejects a gap over 2 mm or an excursion below 0.13 radians. This measures the sampled transforms. It does not measure collisions between adjacent pieces of cloth, visibility through the weave or the position of individual fibres during the renderer's shutter interpolation.

The eight loaded baskets now hold 616 onions. The smallest margin to the outer weave below 230 mm is 35.425 mm. The lowest onion vertex is 3.680 mm above the basket origin. The five fig loads and ten pomegranate loads retain their previous margins, as do the ground contacts at the two tyres and two stand feet. The basket envelope cannot establish contact with individual reeds or exclude small overlaps among fruit.

### Comparison and limits

The trial at 612 showed regular ridges across the ends of the parcels, a line riding high over the folded goods, flat facets around the onion shoulders and long pale marks running down the jar handles. The revised packet gathers into shorter folds close to the ties in 3B–D. The cart lines in 3K now follow the convex envelope of the compressed stack more closely. A taut cord still spans small hollows. The shoulders in 2D now curve into the dry crowns and the patches of bare clay are shorter in 2L. From the counter in 5D the shoulder band reads as individual leaves on a winding stem.

In 6F the fixed doubled cloth still covers the upper rail over the thinned area. The diagonal brace can be seen through the open yarns beneath it. The torn ends on the right shift against the hill from 6F to 6G. A group of threads still swings together at each individual attachment. The left corner of the stripe lifts in 6K and curls outward again in 6L. Its join near the blue band can look sharply creased. In 6D the nearest wheel and table edge remain visible on either side of the crossing.

In the [direct comparison](../../out/scratch/market-r3/comparison.png) the right image leaves more sky around the upper-left canopy and less shaded ground below than ref3. The stoa sits lower and the temple is smaller. The market pottery is darker and more highly decorated than the plain stock in refs 4 and 6. [Source measurements](../../out/scratch/market-r3/stats.txt) give mean display luma 120.31 against 119.44 for ref3, saturation 40.88% against 43.84%, and R−B 24.38 against 34.52. No local exposure correction was used. For sheets 5–6 the five renderer runs per pass took 49.263 s in clay and 44.935 s in colour including image output and repeated scene loading on the shared device.

## Round 4 · A travelling fold and a loaded cart

Revision `2c913fc` addresses [review 77](../LOG.md#77--under-the-awnings) with the camera and casting from the later assembly. The previous movement test measured rotation at the fringe. The fixed view in round 3 showed little change in the main cloth. This round measures the body of each woven panel as well as its attachment.

The red edge now has six folded laps over the sloping rail with doubled stitching and cord passing around the support. Adjacent pieces meet along sewn widths. Each column of cloth follows a moving bend from the fixed top to the free edge. The angle changes first at the upper part of a fold, then at the edge, with a different delay across its width. The length of warp between each pair of points remains fixed. A sideways gust therefore raises the bottom edge. Both sides of the material follow the same moving grid, with individual twists for groups of loose ends. The first trial showed light between neighbouring edges and timber through the red cloth at frame 612. The revision increases the number of motion samples, adds an allowance along the edges, softens the turn of each fold and limits the inward deflection over the centre brace.

### Sheet and camera map

See [inventory](../../out/scratch/market-r4/labels.tsv), [cameras](../../out/scratch/market-r4/views.tsv) and [checks](../../out/scratch/market-r4/checks.txt). Read each sheet across four columns, then down. In the first eight rows below, append `-face`, `-oblique`, `-join` and `-detail` to the listed camera in order. The last row of sheet 3 has four separate names.

| Sheet | Panels | Camera | Construction or contact |
| --- | --- | --- | --- |
| [Clay 1](../../out/scratch/market-r4/clay/1.png) · [Colour 1](../../out/scratch/market-r4/colour/1.png) | A–D | `market-madder` | `market.madder` over the fruit, diagonal binding, seam and loose fibre |
| 1 | E–H | `market-stripes` | `market.stripe` on the pottery side, joined bands over the inboard brace |
| 1 | I–L | `market-header` | `market.madder` gathered under three cord turns at the doubled upper edge |
| [Clay 2](../../out/scratch/market-r4/clay/2.png) · [Colour 2](../../out/scratch/market-r4/colour/2.png) | A–D | `market-socket` | `market.poles` with driven and chipped stake heads, packing stones, crossed and frayed bindings |
| 2 | E–H | `market-packet` | `market.bales` with rounded folds beside the crushed tie channels and a stitched end |
| 2 | I–L | `market-folds` | `market.linen` folded inside a handled chest, four combinations of width, sag and selvage |
| [Clay 3](../../out/scratch/market-r4/clay/3.png) · [Colour 3](../../out/scratch/market-r4/colour/3.png) | A–D | `market-restraint` | `market.cargo`, `market.linen` and `market.bales` from both sides of the loaded cart to the pegs |
| 3 | E–H | `market-fasten` | `market.cargo` and `market.linen` along the tie channels, raised edges and reverse lock over the iron pegs |
| 3 | I–L | `market-cart-oblique`, `market-shade-face`, `market-linen-face`, `market-stores-oblique` | Cart, sale at the staked canopy, unchanged counter runner, packed end of the pottery stall |

[Clay 4](../../out/scratch/market-r4/clay/4.png) and [colour 4](../../out/scratch/market-r4/colour/4.png) use four fixed times. Each column uses the same scene clock across all four rows. The numbered context for all the revised labels is camera `3`. The moving lens uses the same scene times as the fixed lens.

| Panels | 576 at 19.2 s | 612 at 20.4 s | 648 at 21.6 s | 719 at 23.96666667 s |
| --- | --- | --- | --- | --- |
| 4A–D | `3` | `3` | `3` | `3` |
| 4E–H | `market-madder-join` | `market-madder-join` | `market-madder-join` | `market-madder-join` |
| 4I–L | `market-stripes-detail` | `market-stripes-detail` | `market-stripes-detail` | `market-stripes-detail` |
| 4M–P | `market-film-576` | `market-film-612` | `market-film-648` | `market-film-719` |

The striped cloth completes a cycle in about 73 frames, so three columns on sheet 4 show similar states. [Clay 5](../../out/scratch/market-r4/clay/5.png) and [colour 5](../../out/scratch/market-r4/colour/5.png) add intermediate angles at frames 594, 627 and 681, or 19.8, 20.9 and 22.7 s, in three columns. A–C use `market-madder-join` and D–F use `market-stripes-detail`.

### What the measurements cover

On the studio A40 the seven-module assembly built in 75.272 s. The frozen scene contains 33,728 meshes, 27,746,301 unique triangles and 929,972 placements, including 140 people. It omits housing, plantings, harbour and atmospheric effects among other modules. In 1B, 1F and 4A–D the clear ground and water beyond the stalls are a consequence of this selection. Compare [the earlier occupied square](../../out/scratch/assembly111/pair-3.png) for surrounding roofs and planting.

The probe exited successfully in 35.410 s. At time zero and at all 144 frame centres from 576 through 719 both rays from camera 3 to (85, 90, −80) and (85, 95, −80) clear the market meshes. The left fabric reaches X −11.5634 and the right reaches −7.3596. The full market keeps a passage from X −11.5083 to −8.3671. The hand targets retain 246.536 mm clearance from other static objects excluding the counter. The previous fruit, wheel and cart stand measurements hold. This checks the market around the exchange, without assessing finger motion or contact with moving garments.

For each canopy the test reconstructs each common point from the first three vertices of its local coordinate frame. The red grid has 192 intervals by 18, the striped one 168 by 16. Each has 160 motion keys. The probe samples the frame centres and both shutter limits from 576 through 719, for 432 timed samples plus time zero. It compares the fixed points with their initial positions, the corners of neighbouring triangles with one another and each fringe pivot with the centre of its hem segment. Values below are in millimetres. The X and Y ranges are means over the width.

| Cloth | Maximum rail drift | Maximum corner difference | Maximum fringe drift | X / Y ranges two thirds down | X / Y ranges at hem |
| --- | ---: | ---: | ---: | ---: | ---: |
| Madder | 0.040 | 1.210 | 0.045 | 398 / 114 | 515 / 145 |
| Stripe | 0.039 | 1.419 | 0.051 | 234 / 93 | 305 / 108 |

The corner comparison measures common centre points before the edge allowance. It does not prove a continuously watertight surface throughout an exposure or test collisions with individual yarns. Motion is periodic and kinematic. In particular, the main panel carries a moving fold while the top stays bound. The method does not simulate cloth-to-cloth contact.

### Findings against the references

Against the fixed sky in 4A–D the red edge rises above the central tie and sweeps back down the left of the frame. In 4E–H and 5A–C the same seam bends under the stationary cord. In 4J and 5F the blue hem lifts far enough to show the return above the diagonal brace. The dyed bands stay together at the former moving overlap. The red cloth looks heavier and transmits less light than the torn cloth in ref3. Some steep bends still show shallow facets in the fixed camera. In 4P the cart and the end of the counter remain on opposite sides of the travellers, with the red garment in the crossing.

In 2F–H the cloth compresses around the crossing cords and rolls back toward the stitched end, similar to the deck packets in ref6. The folded stock has four outlines in the chest and two narrow channels under the cart lines. In 3E–G the lines bear on the topmost cloth at its turned edge. The cords span the space to the side of the cart and turn twice around each peg in 3D and 3H. The loose rope ends appear angular at this magnification. Small gaps between individual folds remain visible in the chest and the exposed timber is cleaner than the posts in refs 4 and 6. The folded goods and cart were checked visually from these angles. The probe measures ground and basket clearances and cannot establish pressure at every individual tie.

### Replay

The construction seed is `0x9a601d0`. Use a CPU-only `POD=studio ops/remote --noslot` call for the build and the probe. All cache and source image paths below are on the pod.

```sh
B=build/market-r4
O=out/scratch/market-r4
mkdir -p "$B"/{clay,colour} "$O"/{clay,colour}
flock build/build.lock cmake --build build -j10
cp build/render "$B/orbit"
cp build/analyze "$B/analyze"
cp build/market_check "$B/probe"
"$B/orbit" --only terrain,acropolis,temple,agora,market,animals,life \
  --cache "$B/city.bin" --inventory "$O/labels.tsv" --list-cameras "$O/views.tsv"
"$B/probe" "$B/city.bin" >"$O/checks.txt"
```

Use a slotted `POD=studio ops/remote` call with the same B and O for each pass. Both use renderer seed 42, the registered camera lighting, two indirect bounces, denoising and 1/60 s shutter. Clay uses 10 samples at −0.61 EV. Colour uses 16 at 0 EV. Sheets 1–3 use 832 × 468 at time zero in one batch of 36 views. Sheet 4 uses 896 × 504 and sheet 5 uses 736 × 414. The commands show the first row and first time column in each group. For the full batch substitute all 36 comma-separated names from the map and repeat each timed render for the indicated columns, changing both the film frame and scene time. For colour, substitute `colour` for both directory names, use `--spp 16` and omit `--clay --exposure -0.61`.

```sh
T=$B/clay
E=$O/clay
"$B/orbit" --load "$B/city.bin" --w 832 --clay --spp 10 --exposure -0.61 \
  --shot market-madder-face,market-madder-oblique,market-madder-join,market-madder-detail --out "$T"
"$B/orbit" --load "$B/city.bin" --w 896 --clay --spp 10 --exposure -0.61 --time 19.2 \
  --shot 3,market-madder-join,market-stripes-detail,market-film-576 --out "$T/f576"
"$B/orbit" --load "$B/city.bin" --w 736 --clay --spp 10 --exposure -0.61 --time 19.8 \
  --shot market-madder-join,market-stripes-detail --out "$T/f594"
"$B/analyze" sheet "$E/1.png" 4 346 "$T"/shotmarket-{madder,stripes,header}-{face,oblique,join,detail}.png
"$B/analyze" sheet "$E/2.png" 4 346 "$T"/shotmarket-{socket,packet,folds}-{face,oblique,join,detail}.png
"$B/analyze" sheet "$E/3.png" 4 346 "$T"/shotmarket-{restraint,fasten}-{face,oblique,join,detail}.png \
  "$T"/shotmarket-{cart-oblique,shade-face,linen-face,stores-oblique}.png
"$B/analyze" sheet "$E/4.png" 4 382 "$T"/f{576,612,648,719}/shot3.png \
  "$T"/f{576,612,648,719}/shotmarket-madder-join.png \
  "$T"/f{576,612,648,719}/shotmarket-stripes-detail.png \
  "$T"/f{576,612,648,719}/shotmarket-film-*.png
"$B/analyze" sheet "$E/5.png" 3 282 "$T"/f{594,627,681}/shotmarket-madder-join.png \
  "$T"/f{594,627,681}/shotmarket-stripes-detail.png
```

The 58 source images per pass took 34.546 s in clay and 44.026 s in colour including repeated scene loads and PNG output. The paired evidence, inventory, test output and view list occupy 9.8 MiB.
