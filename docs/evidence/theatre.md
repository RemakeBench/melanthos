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

## Round 2 · The worn floor and the two side paths

Use the complete town for this review. Start with [the fixed eye in clay](../../out/scratch/theatre-r2/clay/5.png), then inspect each [clay sheet](../../out/scratch/theatre-r2/clay/) before opening its [colour pair](../../out/scratch/theatre-r2/colour/). Compare [view 5](../../out/scratch/theatre-r2/colour/5.png) against [the original study](../../refs/ref5.png). The separate [angles](../../out/scratch/theatre-r2/colour/angles.png) are inspection views only. Neither changes the edit or a numbered still. The [period decision](../PERIOD.md) still applies. The flatter centre, stepped side walls and low timber stage are conjectural early work.

**Field guide.** Read each row across from A to D. A camera in the table takes the prefix `theatre-` unless it is on the separate `routes` sheet. The [inventory](../../out/scratch/theatre-r2/labels.tsv) includes the whole town. These twelve rows cover the entire theatre including kit placements. There are no separate theatre effects. The [camera table](../../out/scratch/theatre-r2/views.tsv) gives the registered positions. Routes uses [the eight inspection records](../../out/scratch/theatre-r2/routes.in). Panel locations are identical in both passes, with uncropped images throughout.

| Inventory label | Use and contact | Cameras in panel order | Clay and colour | Still |
| --- | --- | --- | --- | --- |
| `theatre.benches` | Shallow steps in the cut. Projecting heels under the following lips, recessed foot shelves, worn noses, grit and sprouts | benches-face, benches-oblique, benches-join, benches-detail · benches-wear, benches-rim · benches-seated · lip, toe | seating 1A–D · passage 2C–D · water 2D · routes 1A–B | 1, 5, 7 |
| `theatre.aisles` | Half steps for access through the seating. Check dished treads and the crossing slabs at the foot | aisles-face, aisles-oblique, aisles-join, aisles-detail | seating 2A–D | 5, 7 |
| `theatre.revetment` | Stone cheeks and fill back the seat ends. Rock fragments and five new olive beds grade the sides into the slope. The upper walk meets the original parapet | revetment-face, revetment-oblique, revetment-join, revetment-detail · revetment-side, revetment-tree, revetment-walk, revetment-bed · bank | bank 1A–D, 2A–D · routes 1C | 1, 5, 7 |
| `theatre.orchestra` | Beaten earth on the cut. Paired tracks, displaced dust, deep heel turns and a level landing beneath the planted sandals | orchestra-face, orchestra-oblique, orchestra-join, orchestra-detail · orchestra-trail, orchestra-heel, orchestra-turn, orchestra-step · boot720, boot784, boot856 | dust 1A–D, 2A–D · routes 2B–D | 5 |
| `theatre.drain` | Runoff crosses beneath the aisle stones, passes under liftable flags, daylights into a split-stone soakaway | drain-face, drain-oblique, drain-join, drain-detail · drain-head, drain-trap, drain-exit | water 1A–D, 2A–C | 5 |
| `theatre.parodoi` | Two routes beside the deck. Worn flags rise in short flights, with level stones under the end posts and a passage across the rear | parodoi-face, parodoi-oblique, parodoi-join, parodoi-detail · parodoi-return, parodoi-bearing · approach, rear | passage 1A–D, 2A–B · routes 1D, 2A | 5, 7 |
| `theatre.platform` | Acting deck. Four extra boards bring the apron into light. Double joists tie under the post feet. Check the cross pins and ventilation space over the stone base | platform-face, platform-oblique, platform-join, platform-detail · platform-head, platform-bed · rear | stage 1A–D · fittings 2A–B · routes 2A | 5 |
| `theatre.stair` | The central stair follows the apron. Paired treads, notched stringers, limestone shoes, pin at the head | stair-face, stair-oblique, stair-join, stair-detail | stage 2A–D | 5 |
| `theatre.skene` | Framed changing room. Mud brick beds on a sill. Two worn coats over the face leave brick joints and edge returns visible beneath the vent | skene-face, skene-oblique, skene-join, skene-detail · skene-return, skene-rear, skene-vent | house 1A–D · fittings 1A–C | 5 |
| `theatre.doors` | Two closed pairs and one opening into the wings. Inspect the worn threshold, leaf pivots, ring pulls, ledges and sliding bar | doors-face, doors-oblique, doors-join, doors-detail · doors-sill · doors-pivot, doors-bar, doors-join | house 2A–D · fittings 1D · interior A–C | 5 |
| `theatre.porch` | Pegged knees under the joined girders, stepped shoes on both the deck and the side pavement | porch-face, porch-oblique, porch-join, porch-detail · parodoi-bearing · platform-head | beam 1A–D · passage 2B · fittings 2A | 5 |
| `theatre.roof` | Open gable frame with rafters, lapped tiles and ridge closures. Check the shaded frame at the open door | roof-face, roof-oblique, roof-join, roof-detail · roof-framing, roof-ridge | beam 2A–D · fittings 2C–D | 1, 5, 7 |

### Screen positions and physical contacts

- **City** shows 1, 5, 7 at zero seconds. **Angles** shows `theatre-study-lower` then `theatre-study-axis`, also at zero. The first moves the eye to (−141.51,46.79,−72.83) and the second to (−136.95,45.08,−71.31). The lower viewpoints enlarge the rehearsal and lose part of the far end of the roof.
- **Rehearsal** shows frames 719, 720, 792 · 800, 812, 818 · 846, 863, 864. **Reverse** continues with 936, 1007, 1295 · 1296, 1314, 1440. Read the [clay rehearsal](../../out/scratch/theatre-r2/clay/rehearsal.png) and [clay reverse](../../out/scratch/theatre-r2/clay/reverse.png), then [colour rehearsal](../../out/scratch/theatre-r2/colour/rehearsal.png) and [colour reverse](../../out/scratch/theatre-r2/colour/reverse.png). The transition from 1295 to 1296 crosses the row break.
- The [lens check](../../out/scratch/theatre-r2/director.txt) covers all 1,800 shutter centres. The closest surfaces at 431, 863 and 864 are respectively the berth at 1.0155 m, the roof at 1.0657 m and the revetment at 0.7587 m after motion and aperture allowance. View 5 has 2.0052 m to the stone. The [sight test](../../out/scratch/theatre-r2/sight.txt) reports 513 first hits on the revetment at each of seven frames between 1296 and 1314. The rim retains its 41.58 m radius and 49.615 m test height. On frame 1296 its test points project to (.3082,.4294), (.5465,.6737) and (.8382,.4926).
- All twelve marks from the [second rehearsal](life.md#round-2--work-and-rehearsal) remain at their original centres. Their facing angles were recorded before resurfacing and separated from the floor generator. The mesh checks earth height against each anchor within 0.5 mm. The five seated figures retain their original support profiles. A separate build check tests all five seat heights within 0.001 mm. The [actor diagnostics](../../out/scratch/theatre-r2/contacts.txt) give a minimum projected hand-to-head disc clearance of .00189033 frame height for performer 9 at 800. The planted sole displacement across the cast is at most 0.000000246 m. That compares pose targets. It does not measure every sole vertex against the earth.
- **Routes** shows the rubbed lip, spectators' sandals, root flare in the bank and side approach, then the path behind the changing room and the same chorus feet at 720, 784 and 856. See [clay](../../out/scratch/theatre-r2/clay/routes.png) and [colour](../../out/scratch/theatre-r2/colour/routes.png). Life owns the figures, vegetation the five additional trees. The shots use the same occupied cache as the numbered views. The stage remains at Y = 35, the new apron at Z ≈ −35.732 and the lowest tread at Z ≈ −37.497. The side travel lanes remain open near X = −150 and −104, Z = −41…−37.

### Surfaces at two distances

The [beaten floor](../../src/world/theatre.cpp) uses `SAND`. Each triangle takes the mean of its three sample tints, calculated as `V3(.993,.955,.968) * clamp(stain,.201,.761)`. The ordinary range is about .46–.56 before multiplying by that vector. Pressure on a sole darkens and lowers the floor, the displaced ridge rises and lightens. Outside the planted areas the mesh follows the heel, the ball of each foot and the slide out of a turn. The imprints record earlier traffic. They stay in place through the rehearsal. See [dust](../../out/scratch/theatre-r2/colour/dust.png) 2A–D.

The ground pass should recheck **dust** 1A–B and **5**. Dark spots about 20–40 cm across remain conspicuous from above. The host tint already moderates the .234 and 1.42 fields. The 5.04 crust and the dry, loss and pit terms in [earth](../../src/gpu/materials.cuh) still act on the entire floor including the footprints. The upper walk in **bank** 2C uses the same material with tint `0xb1a18c` scaled by .92–1.025 over `SOIL`. The foot of the drain combines this floor with individual chips, stone and sediment. Protect the narrow soiled margin in **water** 1B–D when testing a shared change.

The [whole image comparison](../../out/scratch/theatre-r2/stats.txt) gives view 5 a mean display luma of 135.75 with standard deviation 52.08. For ref5 these are 134.93 and 52.71. The 5th, 50th and 95th percentiles are 40, 152, 209 for view 5 and 42, 144, 209 for ref5. The composition includes a broad area of blue sea and a deep porch shadow. The average red minus blue is 16.52 against 29.84 in ref5. Mean HSV saturation is 32.66% against 30.86%. These are image-wide figures. The fixed eye still gives little light to the door faces, and the tree shadows end mostly on the side banks. Several broken noses in **seating** 1D retain sharp facets in close view. **Fittings** 2B is exposed for the underside of the platform and clips the small opening to daylight.

### Repeating this round

All sixteen pairs use one full cache on dev, frozen on 16 December at about 16:24 UTC with the [assembled renderer](../../out/scratch/theatre-r2/clay/centre.log) on an RTX A4500. It contains 28,129 meshes, 41,016,932 unique triangles, 1,750,868 instances and 84 lamps. The [isolated module](../../out/scratch/theatre-r2/alone.log) has 238 meshes, 2,284,676 unique triangles and 69,304 instances. The extra triangles buy curved interlocking beds, broken edges and adaptive soil relief. The theatre uses seed `0x494b524941`, the roof 6602. For all inspections use seed 42, the default denoiser and the centred 1/60 s shutter. Construction views use preset 1 at time zero. Numbered views retain their own light presets. The two angle studies use preset 1.

| Set | Source pixels | Indirect bounces | Clay spp, EV | Colour spp, EV |
| --- | --- | --- | --- | --- |
| 5, study-lower, study-axis | 1664 × 936 | 3 | 10, −.70 | 24, 0 |
| 1, 7 and ordinary theatre details | 1088 × 612 | 3 | 8, −.72 | 15, 0 |
| Shaded details | 1088 × 612 | 3 | 12, +.75 | 19, +1.79 |
| doors-join, doors-bar, doors-pivot, platform-bed | 960 × 540 | 4 | 26, +3.4 | 76, +6.28 |
| Rehearsal, reverse | 1152 × 648 | 3 | 6, −.75 | 18, 0 |
| Routes | 1088 × 612 | 3 | 6, −.75 | 18, 0 |

The [shaded set](../../out/scratch/theatre-r2/colour/shade.log) contains platform-join, platform-detail, platform-head, stair-join, skene-join, skene-detail, skene-return, doors-face, doors-oblique, doors-detail, doors-sill, porch-join, porch-detail, roof-join, roof-framing and parodoi-bearing. The [open set](../../out/scratch/theatre-r2/colour/open.log) lists all ordinary details. Use the same lists in both passes and add the `theatre-` prefix to the construction and study cameras.

Build with `ops/remote --noslot 'flock build/build.lock cmake --build build -j10'`. Run the following on dev through slotted `ops/remote`. The static sample shows the first four bench views. Repeat in batches with the lists and settings above. Omit `--clay` for colour.

```sh
b=build/theatre-r2
o=out/scratch/theatre-r2
p=out/scratch/director-r3
mkdir -p "$b" "$o"
cp build/render "$b/render"
cp build/director_check "$b/check"
g++ -O3 -std=c++20 -Isrc "$p/sight.cpp" src/world/cameras.cpp build/libscene.a -o "$b/sight"
g++ -O3 -std=c++20 -Isrc "$p/probe.cpp" build/libpipeline.a build/libimages.a build/libscene.a -L/usr/local/cuda/lib64 -lcudart -o "$b/probe"
POLIS_LIFE_CONTACTS=1 "$b/render" --cache "$b/city.bin" --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv" > "$b/city.log" 2>&1
"$b/sight" "$b/city.bin" > "$o/sight.txt"
"$b/check" "$b/city.bin" > "$o/director.txt"
"$b/render" --load "$b/city.bin" --w 1088 --spp 8 --bounces 3 --seed 42 --clay --exposure -.72 --shot theatre-benches-face,theatre-benches-oblique,theatre-benches-join,theatre-benches-detail --out "$b/clay"
"$b/probe" "$b/city.bin" "$b/move" 1152 18 < "$o/frames.in"
"$b/probe" "$b/city.bin" "$b/route" 1088 18 < "$o/routes.in"
```

The [probe](../../out/scratch/director-r3/probe.cpp) uses `sampleFilm` for the [15 timed views](../../out/scratch/theatre-r2/frames.in). The [moving eyes](../../out/scratch/theatre-r2/move.log) and [contact details](../../out/scratch/theatre-r2/route-view.log) include time, camera and target velocity at frame/30. Use `./build/analyze sheet OUTPUT.png 4 544` followed by the eight original images for each construction sheet and routes, in the order above. Use `3 628` for interior, `3 688` for city, `1 1016` for angles, and `3 672` for both timed sheets. Keep 5 at its rendered size.
