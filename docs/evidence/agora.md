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
