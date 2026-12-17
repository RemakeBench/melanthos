# Agora · round 1

## Position and use

The [precinct](../../src/world/agora.cpp) covers X −60…34, Z 14…82. A 94 by 68 m terrace at Y 15 receives the approach from the harbour. A low threshold at Z 81.48…82 meets the last flight, including the full opening at X −14.5…−5.5. The ground has a compacted crust, two irregular wheel impressions and three intersecting trails of hoof and foot marks. Four clusters of salvaged limestone setts patch the crust. The northeast apron runs from X 31.61 to 34 at Z 40…44 and ends on the first paving joint of the sacred way. All these joins have a single top face. The later housing module supplies the rise south of the threshold.

The north order has 18 bays at 3.6 m and the west order 14 at 3.4 m. The marks of the individual drums cross the channels of the tapered shafts. Each of the 16 rear rooms takes two bays. Each inner row supports the timber bearing below the roof ties. Walk in either end and cross the first row to wait outside an office or enter it. The edge of the east return on the north stoa is at X 22.114, leaving nearly 12 m before the edge of the precinct.

The west-facing council porch leads through open doors to three stepped banks, a speaker's step and a clerk's table with a hinged pair of wax tablets and a bowl of voting stones. Cross sections support the chamber roof on four posts, leaving a central bay 8.90 m across. The location and the use of this furniture are reconstruction choices. The [period notes](../PERIOD.md) describe the comparanda.

The fountain collects water beneath a north-facing portico. Socketed clay risers on the back wall carry two bronze elbows. The left jet enters a jar standing above the water on a submerged stone seat. The right jet hits the free surface. Water reaches a notch in the right rim and drops into a sloping return below a pinned grid. The two other three-handled hydriae stand on the bench for collection. The below-ground aqueduct and final route of the drain are outside the visible model.

## Connections

The market uses the `stall` points in this order. The coordinates below give X and Z, all at Y 15. Facing follows local +Z.

| Sites | Centres | Facing | Clearances |
| --- | --- | --- | --- |
| 1–2 | (−12.75,78.5), (−6.2,78.5) | +X, −X | Respect the asymmetric roof, post and frieze clearances in [composition](../COMPOSITION.md). Cart space X −8.5…−3 at Z 70…76. |
| 3–6 | X −41 at Z 36, 43, 51, 58 | +X | 5 m along the frontage, 3.2 m deep and 1 m clear in front and behind. Steps stop at X −45.616. |
| 7–12 | Z 32 at X −34, −26, −14, −5, 5, 14 | +Z | Same reservation. The back edge of the vendor space is Z 29.4 and the step ends at Z 28.284. |

- Follow the `lane` at X −10 from Z 82 to 69, then turn to (30,42) and (34,42). The lane is 3 m wide. Keep the camera path free. The first conversation ahead is near (−15.07,56.62). The pair at (8.35,52.46) stands on the north side of the diagonal. Standing anchors use the actual floor or landing, and `seat` points mark the polished bench tops. Use a subset of the published spots to stage people.
- The `donkey` point (−4,15,58), yaw 1.7, reserves X −6.25…−1.75 and Z 56.5…59.5. The animal builder can choose a handler position on either side, allowing room for the gait and lead. The reserved rectangle is outside the diagonal even at the nearest corner.
- `tree` points are (−51,73), (−23,74), (4,75), (27,22), (30,51) and (−34,63) at grade. Keep the tree near the east passage clear of the stair and the high market sightline. `lamp` points stand on real floors in the two stoas, council porch and fountain. The final market, people, planting, animal and light placements belong to their consuming modules.

## Repeat the inspection

The build used the dev RTX A4500 through `ops/remote`. Inside the remote call use `flock build/build.lock cmake --build build -j10`. The isolated agora has 408 meshes, 1,695,950 unique triangles and 55,410 placements. The module's root seed is `0xa60aa421`. Rebuild the five-module cache after geometry or camera changes.

```sh
B=build/agora-r1
O=out/scratch/agora-r1
mkdir -p "$B" "$O"
./build/render --only terrain,acropolis,temple,sculpture,agora \
  --cache "$B/scene.bin" --inventory "$O/labels.tsv" --list-cameras "$O/views.tsv"
```

The [inventory](../../out/scratch/agora-r1/labels.tsv) covers every integrated placement. The [camera list](../../out/scratch/agora-r1/views.tsv) includes all inspection subjects and three exact film samples. Load the cache with `--load build/agora-r1/scene.bin` and use `--clay` for the first pass. Both passes share seed 42, two indirect bounces, centred 1/60 s shutter, time zero unless specified and the default denoiser. Lighting is morning on inspections, per numbered view for context and midday on the film track. Clay uses the renderer's morning override.

Sheets 1–14 use 1024 × 576 source frames. Most views use 16 samples per pixel. Panels 7E–H, 9A–H, 10A–D and 12E–H use 36 samples per pixel. Positive exposure offsets are for checking fittings in deep shade. The numbered frames and film checks retain the production exposure. Sheet paths in the table link to matching clay and colour PNGs under `out/scratch/agora-r1`. Read A–D left to right on the first row and E–H on the second. To obtain each exact camera name append `-face`, `-oblique`, `-join`, `-detail` in that order to the indicated stem. For example 3G is `agora-west-join`. All panels are uncropped. The assembly command is `./build/analyze sheet OUTPUT.png 4 576 INPUTS...` with inputs in this order.

| Sheets | A–D | E–H | EV by row |
| --- | --- | --- | --- |
| [Clay 1](../../out/scratch/agora-r1/clay/1.png) · [Colour 1](../../out/scratch/agora-r1/colour/1.png) | `agora-square` | `agora-walk` | 0 / 0 |
| [Clay 2](../../out/scratch/agora-r1/clay/2.png) · [Colour 2](../../out/scratch/agora-r1/colour/2.png) | `agora-repairs` | `agora-order` | 0 / 0 |
| [Clay 3](../../out/scratch/agora-r1/clay/3.png) · [Colour 3](../../out/scratch/agora-r1/colour/3.png) | `agora-north` | `agora-west` | 0 / 0 |
| [Clay 4](../../out/scratch/agora-r1/clay/4.png) · [Colour 4](../../out/scratch/agora-r1/colour/4.png) | `agora-north-walk` | `agora-west-walk` | 0.75 / 0.75 |
| [Clay 5](../../out/scratch/agora-r1/clay/5.png) · [Colour 5](../../out/scratch/agora-r1/colour/5.png) | `agora-north-room` | `agora-west-room` | 2.04 / 2.04 |
| [Clay 6](../../out/scratch/agora-r1/clay/6.png) · [Colour 6](../../out/scratch/agora-r1/colour/6.png) | `agora-north-roof` | `agora-west-roof` | 0 / 0 |
| [Clay 7](../../out/scratch/agora-r1/clay/7.png) · [Colour 7](../../out/scratch/agora-r1/colour/7.png) | `agora-waiting` | `agora-chamber` | 2.04 / 4.21 |
| [Clay 8](../../out/scratch/agora-r1/clay/8.png) · [Colour 8](../../out/scratch/agora-r1/colour/8.png) | `agora-council` | `agora-shutters` | 0.75 / 0 |
| [Clay 9](../../out/scratch/agora-r1/clay/9.png) · [Colour 9](../../out/scratch/agora-r1/colour/9.png) | `agora-hall` | `agora-assembly` | 4.21 / 4.21 |
| [Clay 10](../../out/scratch/agora-r1/clay/10.png) · [Colour 10](../../out/scratch/agora-r1/colour/10.png) | `agora-clerk` | `agora-fountain` | 4.21 / 0 |
| [Clay 11](../../out/scratch/agora-r1/clay/11.png) · [Colour 11](../../out/scratch/agora-r1/colour/11.png) | `agora-supply` | `agora-spout` | 0 / 2.04 |
| [Clay 12](../../out/scratch/agora-r1/clay/12.png) · [Colour 12](../../out/scratch/agora-r1/colour/12.png) | `agora-basin` | `agora-lining` | 2.04 / 4.65 |
| [Clay 13](../../out/scratch/agora-r1/clay/13.png) · [Colour 13](../../out/scratch/agora-r1/colour/13.png) | `agora-jars` | `agora-drain` | 2.04 / 2.04 |
| [Clay 14](../../out/scratch/agora-r1/clay/14.png) · [Colour 14](../../out/scratch/agora-r1/colour/14.png) | `agora-flow` | — | 2.04 |

[Clay 15](../../out/scratch/agora-r1/clay/15.png) and [colour 15](../../out/scratch/agora-r1/colour/15.png) use three columns of 752 × 423 from 1280 × 720 source frames with two indirect bounces. The first row holds shots `1`, `3` and `7` at zero. The second holds `agora-film-576`, `agora-film-648`, `agora-film-719` at 19.2, 21.6 and 23.96667 seconds. These are [sampleFilm](../../src/cameras.hpp) poses with the camera velocities. They test the market threshold, crossing and reveal at the scale of the edited composition.

[Clay 16](../../out/scratch/agora-r1/clay/16.png) and [colour 16](../../out/scratch/agora-r1/colour/16.png) use four columns of 576 × 324 at +2.04 EV. Columns show time 0, 0.06667, 0.13333 and 0.2 seconds in parallel for `agora-flow-oblique` and `agora-flow-detail`. The first column repeats 14B and 14D. The later columns have 1280 × 720 sources with two indirect bounces. Jets trace a parabola with forward speed 0.744 m/s, initial descent 0.32 m/s and acceleration 9.81 m/s². Eleven pulses per stream contract into the continuous strand for the return portion of each 52-key cycle. Fifty-four impact droplets leave the free surface on shorter arcs and return below it. The pool uses the renderer's `WATER` material and clock. The overflow geometry represents steady flow. The lining cameras are inside the pool under the interface, which stays in place in both passes.

## Inventory to panel map

References below apply to both passes of the linked sheets. Shot 3 directly shows the crossing and north order. The other structures appear at small scale in the distant views. For their plan relationship see 1A–B from inside this same build.

| Inventory label | Use and construction check | Camera stems in sheet order | Panels | Numbered context at 0 s |
| --- | --- | --- | --- | --- |
| `agora.earth` | Footing, traffic cuts and grains in the beaten earth | `agora-square`, `agora-walk` | 1A–H | 3 |
| `agora.aprons` | Flush stone handoff at the sacred way, harbour threshold and patched setts | `agora-square`, `agora-walk`, `agora-repairs` | 1C–D, 1G, 2A–D | 3 |
| `agora.north` | North range with column drums, abacus, pigmented bands, inner post housings, rear rooms, doors and tile roof | `agora-order`, `agora-north`, `agora-north-walk`, `agora-north-room`, `agora-north-roof`, `agora-chamber` | 2E–H, 3A–D, 4A–D, 5A–D, 6A–D, 7E–H | 1, 3, 7 |
| `agora.west` | West range, second support line, worn threshold, roof end and tile laps | `agora-west`, `agora-west-walk`, `agora-west-room`, `agora-west-roof` | 3E–H, 4E–H, 5E–H, 6E–H | 1, 3, 7 |
| `agora.benches` | Waiting seats over inset braces, capstones and rounded rims, also supporting two jars | `agora-waiting`, `agora-chamber`, `agora-jars` | 7A–E, 13B | 3 |
| `agora.council` | Entrance, exterior shutters and timber frame bearing on the four inner posts | `agora-council`, `agora-shutters`, `agora-hall` | 8A–H, 9A–D | 1, 7 |
| `agora.assembly` | Three seating banks with stepped corner aisles, speaking platform, trestle table, tablets and vote bowl | `agora-assembly`, `agora-clerk` | 9E–H, 10A–D | 1, 7 |
| `agora.fountain` | Sheltered collecting place, front supports and bored backing under the painted band | `agora-fountain`, `agora-basin` | 10E–H, 12A–B | 1, 7 |
| `agora.feeds` | Rear pipes, cast elbows, clamp pins and wall corbels | `agora-supply` | 11A–D | 7 |
| `agora.spouts` | Paired lion heads with hollow mouths and drinking-water outlets | `agora-spout`, `agora-basin` | 11E–H, 12A–B | 1 |
| `agora.basin` | Continuous lining, jar seat, lip and notched end | `agora-basin`, `agora-lining`, `agora-drain` | 12A–H, 13G | 1 |
| `agora.hydriae` | Three hollow water jars with rear handles and side grips, one filling and two awaiting use | `agora-jars`, `agora-basin` | 13A–D, 12C | 1 |
| `agora.drain` | Sloping wet channel and pinned grid below the notch | `agora-drain` | 13E–H | 7 |
| `agora.water` | Paired streams from the bronze mouths, pool, pulse, impact, overflow and outlet film | `agora-basin`, `agora-jars`, `agora-drain`, `agora-flow` | 12A–D, 13A, 13C–H, 14A–D, 16A–H | 1 |

## Visible checks

The [shot 3 comparison](../../out/scratch/agora-r1/market.png) pairs ref3 at left with the five-module scene at right. The north walk spans most of the opening. The nearer west range appears on the far left. The two lines of posts, east passage and diagonal remain clear in panels 15D–F. The upper stair obscures much of the temple from this angle. A narrow strip of its long frieze remains visible to the right of the stair. The north roof appears lower in frame and darker than in ref3. The fixed approach, camera and stair profiles govern the framing.

The [statistics](../../out/scratch/agora-r1/stats.txt) use native-size images. For the sunlit ground, `build/analyze crop` samples (690,576) at 260 × 132 in ref3 and (530,493) at 180 × 90 in shot 3, with origins measured from the upper left. In the initial colour test the dust averaged 163.89 luma units. The revised ground averages 178.79 with standard deviation 17.41, against 181.68 and 17.52 for ref3. The mean red minus blue is 67.23 for that patch against 68.94. The complete shot averages 130.84 luma and −4.09 red minus blue against 119.44 and 34.52. Blue sky and unoccupied ground cover a much larger area in this test. Recheck after adding the market awnings, people, planting and houses. The 0.12 m bare bed below the harbour threshold in 1G receives the rise from the housing module.

The first clay tests led to moving the council supports off the speaker's sightline, closing a seam behind the fountain and cutting back the plinth under the exposed stair noses. The later tests show the recut lion faces and smoother traffic marks. Some grain persists in deep shadow at the high inspection exposures. The water material renders the jets and spillway very pale and opaque, particularly in 11H, 13G and 14A. The small moving droplets blur at the film shutter. Review the shared water material at these same views after any change. The lining views make the support of the filling jar visible from below while 13C shows contact from above.

# Agora · round 2

## What changed

The revised [geometry](../../src/world/agora.cpp) takes up [reviews 15](../LOG.md#15--market-square-and-civic-buildings), [21](../LOG.md#21--hull-wake-blade-and-fountain), [30](../LOG.md#30--sunlight-from-first-arrival-through-twilight), [39](../LOG.md#39--one-city-from-eight-positions), [44](../LOG.md#44--the-open-end-of-the-theatre) and [47](../LOG.md#47--wheel-marks-and-the-lane-bed). The [first set of panels](#inventory-to-panel-map) still covers the council house, chamber fittings and unchanged lion heads. This inspection adds the occupied market, the crossing at the cut to the chorus, and the revised supplies, seats and drainage.

- **South walk.** A pair of 1.414 m gauge wagon grooves runs inland from the housing flight. Curving tracks from the chocked market cart cross both grooves on a wider 1.568 m gauge. Look for old round pot seats under the wing, shallower strokes from the heels of people turning, and overlapping hoof and sandal impressions. More angular inclusions collect along the loose shoulders of the compacted walk and around the skirt of each stoa. The stone patches sit lower, with grit in the gaps. Fine packed dust laps onto the paving edges. The sacred way and housing finish against a single edge at the original heights.
- **Crossing.** The raised and indented ground and the shared `packedEarth` shader use the same axle course and a local origin at Y 15. The shader sets the colour and roughness of the hard tracks. The mesh gives them their profile. Under the two crossing parties at Z 61.4…68.2, the ground model reduces the depth of old tracks to 11.2% at the centre of the lane. The chocks, loaded donkey, main stands and vendor stations sit in flattened areas. All twelve stalls keep their original centres and angles. The other conversation, seating, donkey and lamp anchors keep their original positions and order. A paired test on the development pod compared the full anchor lists for the original and revised ground and stoa builds to five decimals. All positions and yaws matched.
- **Walks.** The warm lime on the fluted shafts wears through around the base. Openings vary by wood, upper repair course, threshold debris and angle of the leaves. The waiting benches differ in length while retaining the hip positions. On each range two high counters with pinned legs and underbraces carry vessels, including the pointed transport jars in their fitted stands. Two low cribs carry bound bales clear of dust. The weighted sacks lie alongside. These small consignments extend the trade of the covered stalls into the shade.
- **Supply.** Hand-formed ceramic sockets, compressed joints, cord and bronze straps tie the risers into stepped masonry cheeks. A tapered bronze key with a turned tail passes through the eye on each band end. A broad pad behind the strap bears against the side block. One line has four fired sections and the other five. A hollow bend from each line fits over the tail of the bronze spout. Each spout penetrates a bored backing stone. There is a lime seal around the exterior mouth of the bore. The supply from below the square remains underground.
- **Basin.** Shaped braces support worn copings where jars are lifted out. At the left, the submerged jar support has a broad bed sealed to the floor, a narrowing shaft, a shallow dished stop and a seat for the jar foot. At the right, water passes over a shaped stone saddle, falls onto the sloping channel and runs through the grate and a lintelled opening. The last curtain falls clear of both steps into a gravel soakaway. The pier, jar seat and soakaway are functional reconstruction choices.
- **Water.** The jet exits at 0.744 m/s forward and 0.32 m/s down. Its section decreases with increasing speed. Eighteen small lobes per jet move downstream along the free-fall trajectory. Both jets now meet water, one in the full hydria with two narrow overflows from its lip, one in the pool. At each impact an irregular moving crown surrounds the stream. Airborne drops turn with their velocity over 24 active keys under 9.81 m/s² and return beneath the interface over the remaining eight. The larger ripple depression and folds of the spill sheets have fixed geometry. Smaller waves and reflected highlights move with the [freshwater shader](../../src/gpu/sea.cuh). The rendering uses prescribed flow and animated splashes. It does not solve the hydraulic head or measure filling time.

## Repeat the round 2 inspection

The isolated build has 520 meshes, 2,864,010 unique triangles and 35,185 placements. The assembled test on the development RTX A4500 has 33,716,485 unique triangles, 1,653,625 placements and 216 people. It uses one frozen renderer and one cache. It includes the market, people, animals, planting, housing, theatre and sanctuary. Long views outside the precinct omit parts of the harbour and the outer neighbourhoods.

Run the build through `ops/remote` in a GPU slot. The [label inventory](../../out/scratch/agora-r2/labels.tsv) and [camera table](../../out/scratch/agora-r2/views.tsv) record this assembly. The root seed is `0xa60aa421`, the render seed 42.

```sh
B=build/agora-r2
O=out/scratch/agora-r2
mkdir -p "$B" "$O"
flock build/build.lock cmake --build build -j10
cp build/render "$B/render"
"$B/render" --only terrain,acropolis,temple,sculpture,theatre,agora,houses,market,vegetation,understory,animals,life \
  --cache "$B/scene.bin" --inventory "$O/labels.tsv" --list-cameras "$O/views.tsv"
```

All exposures use the default denoiser, two indirect bounces and a centred 1/60 s shutter. Time is zero except for the film and flow series. Inspections have morning light. The static context follows numbered lighting. The sampled cut uses the noon setting. Clay forces neutral morning light. Changes in exposure show joints in the deep shade beneath the roof and water. They do not change the numbered colour views.

| Subjects | Width × height | Samples per pixel, clay / colour | EV, clay / colour |
| --- | --- | --- | --- |
| Square, walk, repairs, verge, skid, turn, north, west, order, pottery, fountain (E, F, H), supply (A, C), shoe (E, G, H), business (A–B) | 1024 × 576 | 10 / 14 | −0.77 / 0 |
| North and west walks, counter, bundle, fountain (G), outfall (A, B, D), supply (B), shoe (F) | 1024 × 576 | 14 / 18 | +1.11 / +1.76 |
| Basin, curb, flow, fill, drain, spill, north and west rooms, business (C–D), supply (D) | 1024 × 576 | 18 / 24 | +2.85 / +2.68 |
| Seat, lining, outfall (C) | 1024 × 576 | 24 / 32 | +4.91 / +4.78 |
| 1, 3, 7 | 1440 × 810 | 10 / 16 | −0.77 / 0 |
| Film and crossing | 1280 × 720 | 10 / 16 | −0.77 / 0 |

Use the camera names in each row in one comma-separated `--shot` list for shots with the same settings. For example, run the following two inspections in clay, followed by their colour counterparts.

```sh
"$B/render" --load "$B/scene.bin" --w 1024 --bounces 2 --spp 18 --exposure 2.85 \
  --clay --time 0.06666667 --shot agora-flow-detail,agora-spill-join --out "$B/check-clay"
"$B/render" --load "$B/scene.bin" --w 1024 --bounces 2 --spp 24 --exposure 2.68 \
  --time 0.06666667 --shot agora-flow-detail,agora-spill-join --out "$B/check-colour"
```

## Round 2 sheets

Read left to right, then top to bottom. In sheets 1–15 each cell below gives a camera stem. Append `-face`, `-oblique`, `-join`, `-detail` in that order. Each pair uses `./build/analyze sheet OUTPUT.png 4 480 INPUTS...`, with the same input order in both passes.

In panel 7E the rear of a canopy crossed the upper third of the default view. Both passes use `--shot agora-order-face --pos 9.684,17.92,34.233 --target 9.684,17.96,26.9 --vfov 49` in a separate invocation to see between awnings. Other panels use the registered camera values.

| Sheet | A–D | E–H |
| --- | --- | --- |
| [Clay 1](../../out/scratch/agora-r2/clay/1.png) · [Colour 1](../../out/scratch/agora-r2/colour/1.png) | `agora-square` | `agora-walk` |
| [Clay 2](../../out/scratch/agora-r2/clay/2.png) · [Colour 2](../../out/scratch/agora-r2/colour/2.png) | `agora-repairs` | `agora-verge` |
| [Clay 3](../../out/scratch/agora-r2/clay/3.png) · [Colour 3](../../out/scratch/agora-r2/colour/3.png) | `agora-skid` | `agora-turn` |
| [Clay 4](../../out/scratch/agora-r2/clay/4.png) · [Colour 4](../../out/scratch/agora-r2/colour/4.png) | `agora-north` | `agora-west` |
| [Clay 5](../../out/scratch/agora-r2/clay/5.png) · [Colour 5](../../out/scratch/agora-r2/colour/5.png) | `agora-north-walk` | `agora-west-walk` |
| [Clay 6](../../out/scratch/agora-r2/clay/6.png) · [Colour 6](../../out/scratch/agora-r2/colour/6.png) | `agora-north-room` | `agora-west-room` |
| [Clay 7](../../out/scratch/agora-r2/clay/7.png) · [Colour 7](../../out/scratch/agora-r2/colour/7.png) | `agora-business` | `agora-order` |
| [Clay 8](../../out/scratch/agora-r2/clay/8.png) · [Colour 8](../../out/scratch/agora-r2/colour/8.png) | `agora-counter` | `agora-bundle` |
| [Clay 9](../../out/scratch/agora-r2/clay/9.png) · [Colour 9](../../out/scratch/agora-r2/colour/9.png) | `agora-pottery` | `agora-fountain` |
| [Clay 10](../../out/scratch/agora-r2/clay/10.png) · [Colour 10](../../out/scratch/agora-r2/colour/10.png) | `agora-supply` | `agora-shoe` |
| [Clay 11](../../out/scratch/agora-r2/clay/11.png) · [Colour 11](../../out/scratch/agora-r2/colour/11.png) | `agora-basin` | `agora-curb` |
| [Clay 12](../../out/scratch/agora-r2/clay/12.png) · [Colour 12](../../out/scratch/agora-r2/colour/12.png) | `agora-seat` | `agora-lining` |
| [Clay 13](../../out/scratch/agora-r2/clay/13.png) · [Colour 13](../../out/scratch/agora-r2/colour/13.png) | `agora-fill` | `agora-flow` |
| [Clay 14](../../out/scratch/agora-r2/clay/14.png) · [Colour 14](../../out/scratch/agora-r2/colour/14.png) | `agora-drain` | `agora-spill` |
| [Clay 15](../../out/scratch/agora-r2/clay/15.png) · [Colour 15](../../out/scratch/agora-r2/colour/15.png) | `agora-outfall` | — |

- [Clay 16](../../out/scratch/agora-r2/clay/16.png) and [colour 16](../../out/scratch/agora-r2/colour/16.png) use three columns at 688 pixels per panel. A–C are 1, 3, 7 at zero. D–F use `agora-film-576`, `agora-film-648` and `agora-film-719`. These and the following film panels use the original `sampleFilm` camera and velocities at the stated frame / 30 seconds.
- [Clay 17](../../out/scratch/agora-r2/clay/17.png) and [colour 17](../../out/scratch/agora-r2/colour/17.png) use two columns at 672 pixels. A–B show the cut from `agora-film-719` to `agora-film-720`. C–F use `agora-cross-face`, `agora-cross-oblique`, `agora-cross-join` and `agora-cross-detail` at frame 719.
- [Clay 18](../../out/scratch/agora-r2/clay/18.png) and [colour 18](../../out/scratch/agora-r2/colour/18.png) use four columns at 512 pixels. Columns show times 0, 0.03333333, 0.06666667 and 0.1 s, all at the film shutter. Rows A–D, E–H and I–L use `agora-flow-detail`, `agora-spill-join` and `agora-fill-oblique`, respectively. The first column repeats 13H, 14G and 13B.

## Round 2 inventory map

These panels refer to both passes. In the numbered views the fountain, channel, cargo and individual chips are located by the surrounding ranges and crossing. Use the inspections to identify their construction. The high oblique in 1B shows the relationship of the fountain, two wings and occupied walking surface in this assembly.

| Label | Function and contact | Panels | Numbered context at 0 s |
| --- | --- | --- | --- |
| `agora.earth` | Compacted ground, cross traffic, wheel turn, sheltered banks and feet in motion | 1A–B, E–H, 2E–H, 3A–H, 16B, D–F, 17A, C–F | 3 |
| `agora.aprons` | Dust carried over the threshold joints, stone and grit bed, level sacred way handoff | 1C–D, G, 2A–D | 3 |
| `agora.north` | Chalk on shafts, bays in use, exposed post bearing and threshold | 4A–D, 5A–D, 6A–D, 7A–H, 8A–H | 1, 3, 7 |
| `agora.west` | Western walk, light on worn flutes and angled doors, rear rooms | 4E–H, 5E–H, 6E–H, 9A–D | 1, 3, 7 |
| `agora.benches` | Waiting slabs of varying span against the rear wall | 5A–B, E–F, 6A–B, E–F, 7C–D, 8E, plus round 1 sheet 7A–D | 3 |
| `agora.counters` | Braces, bearing surfaces, board joints and keys on high counters and low cribs | 8A–H, 9A–D | 3 |
| `agora.goods` | Jar in its reed support, footed jug and bowls, sacks and tied bales, pottery and floor jar | 8A–B, D–F, H, 9A–D | 3 |
| `agora.fountain` | Shelter, bored stone backing and opening cut through right wall | 9E–H, 10A–C, 11A–B, 15A–C | 1, 7 |
| `agora.feeds` | Rise from pavement to clamps, wrapped sockets, bend and rear bore | 10A–H | 7 |
| `agora.basin` | Strengthened front, recessed coping, curved overflow bed, lined interior and jar support | 11A–H, 12A–H, 14G–H | 1, 7 |
| `agora.drain` | Sill and drop, channel, removable grate, wall penetration, terminal soakaway | 14A–H, 15A–D | 7 |
| `agora.water` | Parabolic flow, full hydria, moving crowns, wet channel and secondary fall | 11A–D, 12E, 13A–H, 14A–H, 15A–D, 18A–L | 1, 7 |
| `agora.spouts` | Unchanged bronze mouths in use | 11A–B, 13A, E–F, round 1 sheet 11E–H | 1 |
| `agora.hydriae` | Unchanged vessels with water now reaching the lip | 11C, 12D, 13A–D, round 1 sheet 13A–D | 1 |
| `agora.council` | Unchanged assembly entrance and frame | 1A–B, round 1 sheets 8A–H and 9A–D | 1, 7 |
| `agora.assembly` | Unchanged seating, steps, speaker and clerk | Round 1 sheets 9E–H and 10A–D | 1, 7 |

### Native details

The [clay](../../out/scratch/agora-r2/clay/native.png) and [colour](../../out/scratch/agora-r2/colour/native.png) details are 512 × 288 crops at source resolution. The table gives the upper left pixel. The sheet uses `./build/analyze sheet OUTPUT.png 3 512 INPUTS...`.

| Panel | Source | Origin X, Y | What to inspect |
| --- | --- | --- | --- |
| A | 16B, `3` | 461, 521 | Market tracks across the approach |
| B | 3G, `agora-turn-join` | 237, 202 | Rim against chocks and compacted ground |
| C | 17E, `agora-cross-join` | 345, 377 | Sandal shadow over gravel at the crossing |
| D | 10D, `agora-supply-detail` | 460, 188 | Bronze eye, key and pressure pad |
| E | 13H, `agora-flow-detail` | 270, 119 | Torn collar at impact and motion of fine spray at the shutter |
| F | 14D, `agora-drain-detail` | 258, 124 | Pins retaining the grate |

The [stopped clay](../../out/scratch/agora-r2/clay/stopped.png) and [stopped colour](../../out/scratch/agora-r2/colour/stopped.png) panels give a supplementary view of small drops in the pool, outflow and jar. Use `--shot agora-flow-detail,agora-spill-join,agora-fill-oblique --shutter 0 --time 0.06666667 --spp 40 --w 640` with the same EV as sheet 18. Each 640 × 360 panel shows the instant at the centre of its film exposure. Compare with 18C, G and K.

### Comparison and remaining limits

[The market pair](../../out/scratch/agora-r2/market.png) places ref3 at left and numbered 3 at right. Both awnings frame the crossing, wheel and north range. The sequence in 16D–F keeps the cart out of the central lane. The upper temple frieze remains visible to the right of the high switchback. The stair and crag occupy much more of the sky than in ref3. The nearest stalls occupy less of the frame, the north range sits lower and there is less shade on the approach. The walk opens out between the regular line of stalls and the chalky colonnade in 7B and F.

The [statistics](../../out/scratch/agora-r2/stats.txt) use the native 1672 × 941 reference and 1440 × 810 colour frame. On the approach, the reference crop at (690,576) measures 260 × 132, mean luma 181.68, standard deviation 17.52 and mean red minus blue 68.94. The shot 3 crop at (594,605) measures 213 × 104, mean 169.76, deviation 22.08 and red minus blue 72.72. The latter includes foot shadows at its upper edge. Over the full frame the means are 119.44 and 113.19 respectively. The high, blue sky contributes to the remaining red minus blue difference of 34.52 versus 13.51.

Notice the wheel turn across the older grooves in 3A–B and E, the chocks in 3F–G and the rust mantle and lifted hand at 17A–B. Individual chips and shadows read under feet in 17D–F. In colour some of the shallow foot marks merge with the warm mottling. Small bright grains remain on the sheltered paths. The threshold joints at 2C–D are filled with dust, but the exposed edges still catch a pale rim of light. These tests sample the crossing at the film shutter. They cannot establish foot sliding between poses.

In pilot views, pale radial seams on the rear blocks of the fountain traced the boundaries between wedges. The revised backing has a continuous bored face with no visible radiating seams in 10C. The shallow basin camera looks along the floor to the whole bed of the jar support in 12E. Tracing the drain from 14B to 15C requires a large exposure change, which clips the sunlit exit in 15C. The secondary drop clears the wall and both steps in 15A. The shared freshwater response leaves a milky highlight on the full jar and faceted reflections over the brown bed of the flume. Spray blurs at the film shutter in 18A–H. No changes to the shader were made in this round.

# Agora · round 3

The scope of [review 49](../LOG.md#49--market-traffic-and-the-working-fountain) here is the aprons, feeds, water and the gravel they wet. The other twelve [inventory rows](../../out/scratch/agora-r3/labels.tsv) have the same counts and bounds as [round 2](../../out/scratch/agora-r2/labels.tsv). The [previous contact map](#round-2-inventory-map) still identifies them.

The [new work](../../src/world/agora.cpp) follows the two repaired walks and the collection of water.

- Each short repair uses different lengths, row widths, gaps, tipped stones and broken corners. The thick beds of these fragments disappear under packed soil, with grains in the low joints. Broad dragged marks cross their margins. The paving at both ends of the square has the same kind of worn edge. Fine gravel strays up to 9 mm across the join to the sacred way.
- A fired bend returns over the bronze sleeve. Its 72-sided hollow section follows 56 curved intervals round the elbow. A single continuous lime collar spreads over the stone. It seals the sleeve and extends a little further down the wall. The dressed stone cheeks taper near the front, under the bands. The keys and bearing plates retain their previous positions.
- At the pool, jar, drain and gravel pit, sheets rise from the disturbed surface. Each tongue stretches towards a flying drop. The two reach the same tip at separation. A drop continues along the arc under 9.81 m/s² while the supporting sheet retracts. Independent secondary drops follow their own launches. Moving droplets leave the rolled jar rim, overflow and projecting outlet. Smooth normals follow the channel surface and the full jar. The outlet meets a shallow, irregular surface among rounded, dark, wet stones.
- The first [paving and bend trial](../../out/scratch/agora-r3/start-clay.png) and [colour match](../../out/scratch/agora-r3/start-colour.png) showed a regular soil pattern. I broke up the deposited earth and added loose chips at its edges. The first [outlet trial](../../out/scratch/agora-r3/drops-clay.png) and [colour match](../../out/scratch/agora-r3/drops-colour.png) at 0.42 s showed three straight tails. The final curtain varies in width and carries more drops. Use the assembled sheets below for review.

## Round 3 setup

On the light pod, GeForce RTX 4090, the isolated precinct built in 4.17 s with 538 meshes, 3,595,632 triangles and 37,220 placements. The seven-module test built in 61.29 s with 24,329 meshes, 30,539,187 triangles, 1,322,596 placements and 196 people. This brings in the adjacent sacred way, the housing flight, the covered stalls and the shadow cast by the houses behind the fountain.

Use `POD=light ops/remote --noslot` for the shared build and cache with inventory. The two linked TSV files select the rows beginning with `agora.` for objects and `agora-` for lenses, and the numbered camera 3. The [lens table](../../out/scratch/agora-r3/views.tsv) gives the exact poses. The module seed is `0xa60aa421`.

```sh
B=build/agora-r3
mkdir -p "$B"
flock build/build.lock cmake --build build -j10
cp build/render "$B/render"
"$B/render" --only terrain,acropolis,temple,agora,houses,market,life \
    --cache "$B/scene.bin" --inventory "$B/base.tsv" --list-cameras "$B/lenses.tsv"
```

The render calls use a GPU slot with `POD=light ops/remote`, the frozen binary, seed 42, 640 × 360 sources, two indirect bounces and the default denoiser. The static sheets show the centred 1/60 s shutter at 0 s. Each time column has zero shutter to show the breakup of the streams. Use one comma-separated `--shot` list per setting in the table, with `--clay` for the first pass only. For instance, the second time column in colour uses

```sh
"$B/render" --load "$B/scene.bin" --w 640 --spp 28 --bounces 2 --time .0333 \
    --shutter 0 --exposure 2.73 --out "$B/colour-1" \
    --shot agora-flow-detail,agora-fill-oblique,agora-spill-join,agora-spray-join
```

| Panels | Samples, clay / colour | EV, clay / colour |
| --- | --- | --- |
| Street A–H, risers A, C, E, F, H | 12 / 18 | −0.64 / 0 |
| Risers G, water F–H | 14 / 20 | +0.97 / +1.69 |
| Water A–E | 20 / 28 | +2.70 / +2.93 |
| Risers B, D | 28 / 28 | −0.57 / +0.43 |
| Time 1–3 | 28 / 28 | +3.68 / +2.73 |
| Time 4 | 20 / 28 | +2.44 / +2.73 |
| Low A | 28 / 28 | −0.91 / 0 |

## Round 3 panel map

Read across, then down. The static sheets use `build/analyze sheet OUTPUT.png 4 240 INPUTS...`. Prefix each name below with `agora-` except for 3. Each sheet matches in both passes.

| Sheet | A–D | E–H |
| --- | --- | --- |
| Street [clay](../../out/scratch/agora-r3/clay/street.png) · [colour](../../out/scratch/agora-r3/colour/street.png) | 3, square-join, square-detail, walk-join | repairs-face, repairs-oblique, repairs-join, repairs-detail |
| Risers [clay](../../out/scratch/agora-r3/clay/risers.png) · [colour](../../out/scratch/agora-r3/colour/risers.png) | supply-face, supply-oblique, supply-join, supply-detail | sleeve-face, sleeve-oblique, shoe-join, shoe-detail |
| Water [clay](../../out/scratch/agora-r3/clay/water.png) · [colour](../../out/scratch/agora-r3/colour/water.png) | basin-oblique, flow-oblique, fill-face, drain-oblique | spill-face, outfall-face, outfall-detail, spray-oblique |

The [low clay view](../../out/scratch/agora-r3/clay/low.png) and [colour view](../../out/scratch/agora-r3/colour/low.png) use two columns at 304 pixels. A uses `--shot agora-repairs-face --pos -24.737,15.243,43.614 --target -23.354,15.004,43.164 --vfov 19`. B repeats street H at a larger size.

The [time series in clay](../../out/scratch/agora-r3/clay/time.png) and [time series in colour](../../out/scratch/agora-r3/colour/time.png) have five columns at 208 pixels. A–E are 0, 0.0333, 0.1, 0.42 and 1.2 s. Rows 1–4 are `agora-flow-detail`, `agora-fill-oblique`, `agora-spill-join` and `agora-spray-join`.

| Label | What to trace | Panels in both passes |
| --- | --- | --- |
| `agora.aprons` | Paving to sacred way and harbour flight, tipped repair and accumulated sediment | Street B–H, low A–B |
| `agora.feeds` | Both lines, ceramic throats, lime collars on backing stone, pressure pad, bearing and restraints | Risers A–H |
| `agora.water` | Jet departure, splash, rim spill, upper fall and wetting at outlet | Water A–H, time 1A–4E |
| `agora.drain` | Gravel under the outlet, in context of the original grate, channel and falling sheet | Water D–H, time 3A–4E |


## Round 3 observations

The original eight static and timed render batches per pass took 26.36 s in clay and 35.27 s in colour, including loading the cache for each batch. The underlying scene, lens and time match across the two passes. A later pass reduced the exposure of risers B and D and increased it for the first three rows of time in clay. The low view is a separate inspection. The time measurements above exclude these extra checks.

Street A should be read alongside the [assembled market comparison](../../out/scratch/assembly85/pair-3.png), original at left. The new paving lies mostly outside the numbered field of view. The same open lane and sheltered flanks remain. The full assembly has more trees, animals and smoke. The reference has more shade in front, less exposed sky and more contrast between small scuffs on the ground. See [round 2](#round-2-sheets) for the footprint, wheel and wide context of the fountain at shots 1 and 7.

The varied jet crowns in time 1 and gravel in time 4 show where the moving water breaks up. The smaller drops over the jar are harder to see. The emitter surfaces, flowing particles and reflections are procedural. The main sheets have fixed mean shapes, the underground source is beyond the exposed plumbing and the shallow wet gravel does not model percolation. The five instants show contact at those times only.

In low A the grazing view reveals how little of each edge stands proud. Some of the shallow soil deposits are nearly invisible from above in clay. The key still shows a few planar facets in risers D. The meniscus on the full jar catches a broad, milky highlight.
