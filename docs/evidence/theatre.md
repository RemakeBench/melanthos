# Before the chorus · theatre round 1

## Inspecting the theatre

The [theatre](../../src/world/theatre.cpp) stands on the [terrain](terrain.md) cut. Both passes use `--only terrain,theatre`. The [inventory](../../out/scratch/theatre-r1/labels.tsv) includes the surrounding terrain for contact and skyline checks. The twelve `theatre.*` rows include all theatre placements, including the components of the [architectural kit](architecture.md). There are no separate theatre effects. The [camera table](../../out/scratch/theatre-r1/views.tsv) gives each eye, target, field and light setting. The full city review adds houses, performers, trees and ships.

The [reference](../../refs/ref5.png) shows a large, curved auditorium with three doors opposite. The [period notes](../PERIOD.md) guided the reduced curvature at the centre, the side entrances and the low, open-ended timber stage. The [plan](../../refs/README.md) governs the section. The result spans 36 rows of cut benches in seven wedges with six stair aisles. The stone rows and the form of this particular stage are conjectural.

### Sheets and panel key

Both directories contain the same camera selection in the same order. Each construction sheet has two rows of four panels. Read columns **A–D** from left to right. The first six sheets put the face, oblique, join and detail in that order on each row. For example, `seating 2C` is the aisle at the crossing. The last two rows on `connections` show additional angles. Use [clay](../../out/scratch/theatre-r1/clay/) first, then [colour](../../out/scratch/theatre-r1/colour/).

| Sheet | Clay | Colour | Top row | Bottom row |
| --- | --- | --- | --- | --- |
| seating | [clay](../../out/scratch/theatre-r1/clay/seating.png) | [colour](../../out/scratch/theatre-r1/colour/seating.png) | Benches | Stairs |
| retaining | [clay](../../out/scratch/theatre-r1/clay/retaining.png) | [colour](../../out/scratch/theatre-r1/colour/retaining.png) | Side and rear walls | Dance floor |
| access | [clay](../../out/scratch/theatre-r1/clay/access.png) | [colour](../../out/scratch/theatre-r1/colour/access.png) | Drain | Side entrances |
| stage | [clay](../../out/scratch/theatre-r1/clay/stage.png) | [colour](../../out/scratch/theatre-r1/colour/stage.png) | Stage floor and support | Central flight |
| building | [clay](../../out/scratch/theatre-r1/clay/building.png) | [colour](../../out/scratch/theatre-r1/colour/building.png) | Changing room | Doors |
| roof | [clay](../../out/scratch/theatre-r1/clay/roof.png) | [colour](../../out/scratch/theatre-r1/colour/roof.png) | Porch | Tiled roof |
| connections | [clay](../../out/scratch/theatre-r1/clay/connections.png) | [colour](../../out/scratch/theatre-r1/colour/connections.png) | Rear walk, outer bed, air vents, silt trap | Pivot, bar, truss, ridge |

| Inventory label | Use and construction | Exact cameras in panel order | Panels in both passes | Numbered context at 0 s |
| --- | --- | --- | --- | --- |
| `theatre.benches` | Dressed arcs bedded on compacted fill, rounded lips and lower foot rests, grit and shoots in worn joints | theatre-benches-face, theatre-benches-oblique, theatre-benches-join, theatre-benches-detail, theatre-benches-rim | seating 1A–D, [rim clay](../../out/scratch/theatre-r1/clay/rim.png) and [rim colour](../../out/scratch/theatre-r1/colour/rim.png) | 1, 5, 7 |
| `theatre.aisles` | Seventy-two shorter treads per flight, fan widening towards the rear, dished walking line | theatre-aisles-face, theatre-aisles-oblique, theatre-aisles-join, theatre-aisles-detail | seating 2A–D | 5, 7 |
| `theatre.revetment` | Side courses step back with the seating, dressed capstones, retaining wall and protected upper path | theatre-revetment-face, theatre-revetment-oblique, theatre-revetment-join, theatre-revetment-detail, theatre-revetment-walk, theatre-revetment-bed | retaining 1A–D, connections 1A–B | 1, 5, 7 |
| `theatre.orchestra` | Compacted earth with heel marks, stone fragments near the edge, open lateral approaches | theatre-orchestra-face, theatre-orchestra-oblique, theatre-orchestra-join, theatre-orchestra-detail | retaining 2A–D | 5 |
| `theatre.drain` | Trough falls towards gravel pockets at both ends. Recessed shoulders carry crossings under each stair | theatre-drain-face, theatre-drain-oblique, theatre-drain-join, theatre-drain-detail, theatre-drain-trap | access 1A–D, connections 1D | 5 |
| `theatre.parodoi` | Open passages at the two ends of the stage with flagging, low returns and a step up to the side posts | theatre-parodoi-face, theatre-parodoi-oblique, theatre-parodoi-join, theatre-parodoi-detail | access 2A–D | 5, 7 |
| `theatre.platform` | Stone base and sleepers support joists. Floorboards break over joists with pegs at each end | theatre-platform-face, theatre-platform-oblique, theatre-platform-join, theatre-platform-detail | stage 1A–D | 5 |
| `theatre.stair` | Five paired-board treads plus deck landing on three notched stringers, limestone shoes and timber head | theatre-stair-face, theatre-stair-oblique, theatre-stair-join, theatre-stair-detail | stage 2A–D | 5 |
| `theatre.skene` | Timber frame and plastered earthen infill. Shaded rear vent under the roof beam | theatre-skene-face, theatre-skene-oblique, theatre-skene-join, theatre-skene-detail, theatre-skene-vent | building 1A–D, connections 1C | 5 |
| `theatre.doors` | Three double doors. Eastern pair partly open. Inspect the ring grips, bottom pivot and removable inside bar | theatre-doors-face, theatre-doors-oblique, theatre-doors-join, theatre-doors-detail, theatre-doors-pivot, theatre-doors-bar | building 2A–D, connections 2A–B | 5 |
| `theatre.porch` | Stepped stone feet, posts and pinned knees supporting the joined front beam | theatre-porch-face, theatre-porch-oblique, theatre-porch-join, theatre-porch-detail | roof 1A–D | 5 |
| `theatre.roof` | Open gable, framed ties seated at the plates, rafters, lapped pans, covers, ridge caps and end plaque | theatre-roof-face, theatre-roof-oblique, theatre-roof-join, theatre-roof-detail, theatre-roof-framing, theatre-roof-ridge | roof 2A–D, connections 2C–D | 1, 5, 7 |

### Context

On [clay context](../../out/scratch/theatre-r1/clay/context.png) and [colour context](../../out/scratch/theatre-r1/colour/context.png) the first row is shots 1, 5, 7. The second row is `theatre-f720`, `theatre-f792`, `theatre-f863`. The third is `theatre-f864`, `theatre-f936`, `theatre-f1007`. These are six individual [sampleFilm](../../src/world/cameras.cpp) poses with analytic lens motion, focus, aperture and the world clock set to frame / 30 s. The film lighting is preset 10. The continuous track has a build-time clearance check at shutter open, centre and close for every frame from 720 through 1007. It uses an upper bound on the seating profile with 1.45 m of clearance and a separate check over the outer wall. This checks the lens against the theatre section. People and nearby planting require an integrated check.

For shot 5 the [native clay](../../out/scratch/theatre-r1/clay/5.png), [native colour](../../out/scratch/theatre-r1/colour/5.png) and [reference comparison](../../out/scratch/theatre-r1/colour/comparison.png) show the narrow descending flight, sunlit bench tops, two lateral openings, shaded doors and tiled roof. During the clay checks an early triangular fan gave the soil a dark mark at the very centre. The revised mesh adds samples with each longer arc. The exterior faces of the retaining stones now have continuous normals across split surfaces. The stringers have horizontal cut seats below the treads.

The isolated view still has deep shade behind the front beam. The camera sees a large expanse of blue water where rooftops and planting will rise. Check the combined sky, sea and occupied town in the integrated view before adjusting the grade. The following whole-frame figures come from `./build/analyze stats refs/ref5.png out/scratch/theatre-r1/colour/5.png` on the pod.

| Frame | Mean display RGB | Luma mean ± SD | Luma p05, p50, p95 | Saturation |
| --- | --- | --- | --- | --- |
| Reference 5 | 149.92, 131.97, 120.09 | 134.93 ± 52.71 | 42, 144, 209 | 30.86% |
| Terrain and theatre | 152.86, 145.59, 147.89 | 147.30 ± 53.28 | 47, 162, 222 | 30.11% |

## Placement and handoffs

- The protected footprint runs X = −173…−81, Z = −91…−18. The lower lateral approaches meet the east and west edges of the stage cut near X = −104 and −150, Z = −41…−37. The interior surface is nominally Y = 34 m. The packed edges ease down to the bare cut, about 0.12 m lower. Leave the approaches and both side passages open.
- The six aisles begin at nominal radius 13.5 m and end at 40.5 m. Each has a 375 mm going and about a 208 mm rise along its nominal ray. The upper walk reaches a parapet about 0.90 m above the Y = 49 m landing. The back of the central segment is shallower than a semicircle, so the path widens behind it.
- The `chorus` anchors stand on the earth at Y = 34. Index 0 is the leader in the western group, at (−131,34,−43.32), facing roughly north. One raised arm can cue the group at indices 1–6. The five people at indices 7–11 form the second group to the east. The earth is level around their feet. Each anchor is checked against the surface triangles. Avoid placing other people along either northwest camera path.
- Five `seat` anchors face the orchestra in the eastern wedge, with hip heights queried on individual seat triangles. Two `person` anchors on the stage at Y = 35 stand at (−118.14,35,−32.30) and (−128.38,35,−33.31). Both leave a route out of the doors. The actor at the centre can look towards the western leader.
- The eight `tree` anchors are on bare ground. The boles at (−94.72,−44.43), (−99.83,−38.8), (−84.88,−63.75) and (−87.45,−70.08) sit on the east flank. The other four are at (−159.16,−42.74), (−154.53,−36.2), (−148.92,−28.97) and (−106.38,−31.27). Low broad crowns suit the side approaches. Leave the two ends of the stage roof in view.

## Reproduction

The module seed is `0x494b524941` with separate streams for the construction tasks. Roof seed 6602. The isolated `--only theatre` build used 182 meshes, 1,347,662 unique triangles and 37,565 placements on the RTX A4500 pod. This includes the reusable parts from `arch::Kit`. The final `terrain,theatre` cache contained 10,149,389 unique triangles and 355,761 placements. The last revision recessed the packed heart of the side walls below the coping. The auditorium, drain and context views were repeated after that change. The stage and interior retain the earlier matched pair. The build command follows the shared [contract](../CONTRACT.md).

```sh
ops/remote --noslot 'flock build/build.lock cmake --build build -j10'
ops/remote 'mkdir -p build/theatre-r1 out/scratch/theatre-r1 &&
  ./build/render --only terrain,theatre --cache build/theatre-r1/scene.bin \
    --inventory out/scratch/theatre-r1/labels.tsv --list-cameras out/scratch/theatre-r1/views.tsv'
```

Use `ops/remote` for each GPU pass. Load that cache with `./build/render --load build/theatre-r1/scene.bin --w 1280 --spp 16 --bounces 3 --seed 42`, supplying the panel names to `--shot` as comma-separated lists. The default height is 720 pixels. Time zero, centred shutter 1/60 s and inspection lighting 1 throughout, except for the film times and the numbered lighting presets in the context sheet. The renderer uses morning light for clay. Use `--clay --out build/theatre-r1/clay` first, then `--out build/theatre-r1/colour`. Keep the default denoiser enabled. Apply these inspection exposure settings identically to both passes.

| Exposure and samples | Panels |
| --- | --- |
| +3 EV, 36 spp | building 2C, connections 2A–B |
| +1.25 EV, 16 spp | access 2D, stage 1C–D and 2C, building 1C–D and 2A–B and 2D, roof 1C–D, connections 2C |
| 0 EV, 16 spp | All other panels including the numbered views and film samples |

Each construction sheet uses `./build/analyze sheet OUTPUT.png 4 576` followed by the eight uncropped input paths in row order. The context sheets use `3 640` and the nine views in the order listed above. The native rim and numbered images retain their original pixels.

Wood and bronze behind the doors are very dark at +3 EV. Extra [clay](../../out/scratch/theatre-r1/clay/interior.png) and [colour](../../out/scratch/theatre-r1/colour/interior.png) sheets show `theatre.doors` with `theatre-doors-join`, `theatre-doors-bar` and `theatre-doors-pivot` from left to right. Both use 112 spp, four indirect bounces and the same three cameras as building 2C and connections 2B, 2A. Use +4.2 EV in clay and +7.3 EV in colour, then `analyze sheet OUTPUT.png 3 688`. The normal exposure of view 5 remains unchanged. The `drafts` directory contains superseded work and should be omitted from the review.
