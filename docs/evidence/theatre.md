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

## Round 3 · Weight on the hillside

Use the same assembled town for [clay](../../out/scratch/theatre-r3/clay/) and [colour](../../out/scratch/theatre-r3/colour/). Begin at [5 in clay](../../out/scratch/theatre-r3/clay/5.png) with the lower end of the left flight and the cut at the right edge. Follow the grade in [7 in clay](../../out/scratch/theatre-r3/clay/7.png), then inspect the construction sheets. Compare [5 in colour](../../out/scratch/theatre-r3/colour/5.png) to [reference 5](../../refs/ref5.png) and [7 in colour](../../out/scratch/theatre-r3/colour/7.png) to [reference 7](../../refs/ref7.png). The open stepped arcs, side paths and low timber stage continue the [period interpretation](../PERIOD.md).

**Panel map.** The two directories use identical sheet names and panel order. All the row numbers below use A through D from left to right. Sheet names take the extension `.png`. The first group for each object gives face, oblique, joint and close detail. The [inventory](../../out/scratch/theatre-r3/labels.tsv) covers the whole city. These twelve labels include every theatre placement and fitted kit piece. No extra effects are attached. The [static eyes](../../out/scratch/theatre-r3/views.tsv) give the registered cameras. Numbered views are at time zero. All panels retain the full frame.

| Inventory label | Use and contact | Cameras in panel order | Both passes | Context |
| --- | --- | --- | --- | --- |
| `theatre.benches` | Dressed seat arcs, spalls and rougher recesses along the fronts, projecting heels on bedded fill. Check the ledges under five spectators and both wall ends | theatre-benches-face, theatre-benches-oblique, theatre-benches-join, theatre-benches-detail · theatre-benches-wear, theatre-benches-rim, theatre-benches-corner, theatre-benches-seated · toe | stone 1A–D, 2A–D · feet 1A | 1, 5, 7 |
| `theatre.aisles` | Narrow dished flights. Inspect the treads where they abut the seating and meet the drain crossing | theatre-aisles-face, theatre-aisles-oblique, theatre-aisles-join, theatre-aisles-detail | steps 1A–D | 5, 7 |
| `theatre.revetment` | Side retaining walls and upper walk. Look for bedding and wedge stones under the sloping covers, headers and returns at both ends, then roots and exposed fill at the toe | theatre-revetment-face, theatre-revetment-oblique, theatre-revetment-join, theatre-revetment-detail · theatre-revetment-bank, theatre-revetment-hill, theatre-revetment-tree, theatre-revetment-bed · theatre-revetment-west, theatre-revetment-east, theatre-revetment-return, theatre-revetment-side | earth 1A–D, 2A–D · ends 1A–D | 1, 5, 7 |
| `theatre.orchestra` | Beaten ground, both entry paths, displaced crust, crossing footsteps and heel turns. Follow the lift and plant of a sandal on level earth | theatre-orchestra-face, theatre-orchestra-oblique, theatre-orchestra-join, theatre-orchestra-detail · theatre-orchestra-centre, theatre-orchestra-drift, theatre-orchestra-gap, theatre-orchestra-scuff · theatre-orchestra-trail, theatre-orchestra-heel, theatre-orchestra-turn, theatre-orchestra-step · boot720, boot784, boot856 | floor 1A–D, 2A–D · crossing 1A–D · feet 1B, 2A–B | 5 |
| `theatre.drain` | Open runnel with crossing slabs and deposits against the lip. Trace outfall under the last flag to broken rock | theatre-drain-face, theatre-drain-oblique, theatre-drain-join, theatre-drain-detail · theatre-drain-head, theatre-drain-trap, theatre-drain-exit | steps 2A–D · crossing 2A–C | 5 |
| `theatre.parodoi` | Access past the wings. Check dust against the last flags and the corner post on its stepped bearing | theatre-parodoi-face, theatre-parodoi-oblique, theatre-parodoi-join, theatre-parodoi-detail · theatre-parodoi-bearing | ends 2A–D · crossing 2D | 5 |
| `theatre.platform` | Stage boards over doubled joists and exposed blocking with two pins above projecting stones. Inspect actor stance | theatre-platform-face, theatre-platform-oblique, theatre-platform-join, theatre-platform-detail · theatre-platform-support, theatre-platform-head, theatre-platform-foot, theatre-platform-act | support 1A–D, 2A–D | 5 |
| `theatre.stair` | Paired boards above notched stringers, fixed at the deck and resting on limestone | theatre-stair-face, theatre-stair-oblique, theatre-stair-join, theatre-stair-detail | frame 1A–D | 5 |
| `theatre.porch` | Stone feet beneath the timber posts. Check the pinned knees at the eaves | theatre-porch-face, theatre-porch-oblique, theatre-porch-join, theatre-porch-detail | frame 2A–D | 5 |
| `theatre.skene` | Framed and plastered changing room, open rear vent and worn edge at sill | theatre-skene-face, theatre-skene-oblique, theatre-skene-join, theatre-skene-detail | house 1A–D | 5 |
| `theatre.doors` | Three paired entrances. Check one open leaf, the inner ledges and bar, and the ring pulls | theatre-doors-face, theatre-doors-oblique, theatre-doors-join, theatre-doors-detail | house 2A–D | 5 |
| `theatre.roof` | Timber ties at the plates, rafter ends under the boards, lapping terracotta pans, covers and ridge | theatre-roof-face, theatre-roof-oblique, theatre-roof-join, theatre-roof-detail · theatre-roof-pass, theatre-roof-ridge, theatre-roof-board, theatre-roof-framing | tiles 1A–D, 2A–D | 1, 5, 7 |

### Construction and traffic

The first clay pass exposed a short projection at the low ends of the sloping wall. Both now terminate on bonded returns. Stone courses cross into the bank, with packed wedges under the tilted top stones. The sloping shoulders use loose rock, earth, dry tufts and narrow pockets of fines, with adjusted bed heights at the olives. The seat fronts take greater wear along the approaches. The cuts vary in frequency, depth and extent. Most upward surfaces start near .89 for benches and .91 for steps. Dirt sits deeper in the hollows and the sheltered band under the nose. The first colour test made the tread tops too dark under the revised limestone shading.

The earlier ring of prints has given way to interrupted tracks from the wings and steps across the rehearsal ground. Varying pressure displaces the surface and breaks the crust into fine fragments. Accumulations thicken at the drain and the changes of level. The [ground shader](../../src/gpu/materials.cuh) selects the orchestra in `preparedBed` for SAND at datum 34 m and local height within .32 m of that datum. The input tint is `V3(.993,.955,.968) * clamp(stain,.201,.761)`. Stain starts at .521 and includes foot traffic, silt, abrasion and windblown fines. The `packedEarth` function reads the resulting red channel in `h.tint.x`.

The floor remains level within .55 m of each rehearsal centre. Build checks bound the error at all twelve centre marks to .5 mm and at the five measured seat heights to .001 mm. The first seven courses of the occupied wedge retain their bearing profiles. The [cast checks](../../out/scratch/theatre-r3/contacts.log) report a maximum planted sole displacement of 2.46 × 10⁻⁷ m for the animated targets. The contact views show the actual stone, earth and sandals.

Four projecting stone returns stand below the doubled joists at the post feet. Their pinned timber ends remain open to the air between supports. The fitted roof follows the individual bays with slight deflection away from the bearings. The tiles shift together by up to 46 mm along the fall, keeping the pan and cover laps together. Three patches of newer clay occur on the two slopes. The pitch is .313 with .32 m overhang and .49 m verge.

### Sequence and exposure

* **City** · [Clay](../../out/scratch/theatre-r3/clay/city.png) and [colour](../../out/scratch/theatre-r3/colour/city.png) show 1, 5, 7 across one row. Views 5 and 7 are also available as individual images at the rendered size.
* **Motion** · [Clay](../../out/scratch/theatre-r3/clay/motion.png) and [colour](../../out/scratch/theatre-r3/colour/motion.png) use the [timed list](../../out/scratch/theatre-r3/frames.in). Three columns. First row f719, f720, f792 covers the transition into rehearsal. Second row f818, f846, f863 follows the chorus through the turn. Third row f864, f936, f1007 takes the reverse above the seats and past the wings. Fourth row f1295, f1296, f1314 gives the bronze bowl and the retaining wall at the match.
* **Feet** · [Clay](../../out/scratch/theatre-r3/clay/feet.png) and [colour](../../out/scratch/theatre-r3/colour/feet.png) use the [inspection eyes](../../out/scratch/theatre-r3/contact.in). Two columns. First row toe at time zero, boot720. Second row boot784, boot856. The [camera log](../../out/scratch/theatre-r3/track.log) gives the eyes, targets, velocities, field, focus and aperture for these and Motion.

The [lens test](../../out/scratch/theatre-r3/lens.log) checks 1,800 shutter centres, allowing for lens radius and maximum relative shutter travel. The fixed eyes clear the seating by 2.0311 m in 5 and the planting by 1.7724 m in 7. The minimum on the approach is 1.1582 m at the porch on f863. The reverse clears the upper wall by 0.7587 m at f864.

The [rim test](../../out/scratch/theatre-r3/sight.log) samples 513 rays to radius 41.58 m and height 49.615 m on each third frame from f1296 through f1314. All 3,591 first hits are `theatre.revetment`. The projected endpoints and centre agree with [round 2](../../out/scratch/theatre-r2/sight.txt) to all four reported decimal places at all seven samples. On f1296 they are (.3082, .4294), (.5465, .6737) and (.8382, .4926).

The [whole-frame statistics](../../out/scratch/theatre-r3/stats.log) compare these stills with the references. In view 5 mean luma is 135.79 against 134.93, standard deviation 52.46 against 52.71 and median red minus blue 37 against 40. The tiled field still forms parallel runs at distance. Its patches and slipped edges are clearer in tiles 1B, 1D and 2A. Deep shade hides parts of the stage. The lifted clay interior in house 2C retains some grain. The R2 fittings and interior sheets retain further views of the door hardware. Fine fragments of dried crust and exposed rock look angular close to the ground.

In 7 mean luma is 92.64 against 112.00 and median red minus blue 14 against 40. The shaded foreground is extensive. The rear wall obscures much of the stage from this eye, leaving a bright segment of seats above the bank. Earth 2B and Motion 4B–C show both the stage and the continuous outer wall from higher up. Keep the crest and timed camera fixed for the match. A higher eye for still 7 could be checked separately by the director.

### Reproduction on dev

Round 3 uses the complete nineteen-module build on RTX A4500. The [theatre count](../../out/scratch/theatre-r3/solo.log) is 1,054 meshes, 3,088,229 unique triangles and 92,571 placements. The increase includes separately fitted roof pieces. The [full cache](../../out/scratch/theatre-r3/contacts.log) contains 30,784 meshes, 51,005,757 unique triangles, 1,957,179 placements and 84 lamps. All panels in this round share that cache. Module seed `0x494b524941`, roof 6602, renderer 42. Use the default denoiser, centred 1/60 s shutter and time zero except where specified by frame number divided by 30. Use lighting 1 for inspection, the numbered presets for stills and the original `sampleFilm` settings for timed shots. Clay uses morning illumination.

| Batch and shot list | Source pixels | Indirect bounces | Clay spp, EV | Colour spp, EV |
| --- | --- | --- | --- | --- |
| [Numbered 5, 7](../../out/scratch/theatre-r3/colour/numbered.log) | 1440 × 810 | 3 | 9, −.71 | 22, 0 |
| [Open including 1](../../out/scratch/theatre-r3/colour/open.log) | 896 × 504 | 3 | 7, −.73 | 13, 0 |
| [Shade](../../out/scratch/theatre-r3/colour/shade.log) | 896 × 504 | 3 | 9, +.45 | 15, +1.45 |
| [Inside, doors-join](../../out/scratch/theatre-r3/colour/inside.log) | 896 × 504 | 4 | 20, +3.4 | 46, +6.19 |
| Motion and feet | 1024 × 576 | 3 | 6, −.75 | 16, 0 |

Build using `ops/remote --noslot 'flock build/build.lock cmake --build build -j10'`. Copy the renderer and link the [probe](../../out/scratch/director-r3/probe.cpp) and [rim test](../../out/scratch/director-r3/sight.cpp) as for round 2 with `b=build/theatre-r3` and `o=out/scratch/theatre-r3`. On the pod use slotted `ops/remote` for the GPU batches. The example renders the numbered clay pair. Repeat for the other lists above with their sample counts, widths, bounces and exposure, supplying the names on the Shot lines as a comma-separated list. Omit `--clay` for colour. Run the final two CPU checks separately under `--noslot`.

```sh
b=build/theatre-r3
o=out/scratch/theatre-r3
"$b/render" --only theatre --inventory "$b/solo.tsv" >"$o/solo.log" 2>&1
POLIS_LIFE_CONTACTS=1 "$b/render" --cache "$b/city.bin" --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv" >"$b/city.log" 2>&1
tail -18 "$b/city.log" >"$o/contacts.log"
"$b/render" --load "$b/city.bin" --w 1440 --spp 9 --bounces 3 --seed 42 --clay --exposure -.71 --shot 5,7 --out "$b/clay"
cat "$o/frames.in" "$o/contact.in" >"$b/probes.in"
"$b/probe" "$b/city.bin" "$b/track" 1024 16 <"$b/probes.in" >"$o/track.log" 2>"$o/time.log"
"$b/check" "$b/city.bin" >"$o/lens.log"
"$b/sight" "$b/city.bin" >"$o/sight.log"
```

Use `./build/analyze sheet OUTPUT.png 4 464` followed by the eight source images for each construction sheet in the panel order above. Use `3 592` for city, `3 528` for motion and `2 624` for feet. Use the original PNGs for 5 and 7.

## Round 4 · The grade and the runnel

The [city inventory](../../out/scratch/theatre-r4/labels.tsv) and [registered eyes](../../out/scratch/theatre-r4/views.tsv) belong to the assembly shared with the acropolis review. Start in [clay](../../out/scratch/theatre-r4/clay/) and follow the same panels in [colour](../../out/scratch/theatre-r4/colour/). Read across A–D then down, using the filenames below with the extension `.png`. Every panel shows the whole source frame. Numbered views are at time zero.

| Inventory label | Construction and use | Cameras in order | Sheet and panel in both passes | Context |
| --- | --- | --- | --- | --- |
| `theatre.benches` | Seat blocks worn by sitting and passing feet. Check the ledge under the next party's feet, the projecting nose and spalls where it meets the stair and side wall | theatre-benches-face, theatre-benches-oblique, theatre-benches-join, theatre-benches-detail · theatre-benches-wear, theatre-benches-rim, theatre-benches-corner, theatre-benches-seated · theatre-benches-flight, theatre-benches-upper, theatre-benches-joint · toe | seats 1A–D and 2A–D · treads 2A–C · feet 1A | 5, 7 |
| `theatre.aisles` | Dished half-steps. Check the two reaches for each rise, entrance paving and the crossing at the foot | theatre-aisles-face, theatre-aisles-oblique, theatre-aisles-join, theatre-aisles-detail | treads 1A–D | 5, 7 |
| `theatre.revetment` | Graded bank bearing the tiers. Follow the wall back to its upper walk and compare the two ends. Check bedding, rock and exposed soil, roots and approaches | theatre-revetment-face, theatre-revetment-oblique, theatre-revetment-join, theatre-revetment-detail · theatre-revetment-rear, theatre-revetment-corner, theatre-revetment-hill, theatre-revetment-ridge · theatre-revetment-west, theatre-revetment-east, theatre-revetment-return, theatre-revetment-side · toeast, peak, theatre-revetment-cut, theatre-revetment-ledge · theatre-revetment-walk | cut 1A–D and 2A–D · bearing 1A–D and 2A–D · treads 2D | 5, 7 |
| `theatre.orchestra` | Earth floor from wing to wing. See the street approach, displaced sediment, turns, heels and the sandalled foot. The worn ground continues into the discharge | theatre-orchestra-face, theatre-orchestra-oblique, theatre-orchestra-join, theatre-orchestra-detail · theatre-orchestra-sweep, theatre-orchestra-light, theatre-orchestra-turn, theatre-orchestra-step · boot720, boot784, boot856 | floor 1A–D and 2A–D · feet 1B, 2A–B · silt 2C–D | 5 |
| `theatre.drain` | Stone runnel. Recessed slabs on rebated sides, open invert, falling sill and unpaved fan of gravel below the mouth | theatre-drain-face, theatre-drain-oblique, theatre-drain-join, theatre-drain-detail · theatre-drain-run, theatre-drain-exit, theatre-drain-fall, theatre-drain-west | silt 1A–D and 2A–D | 5 |

The seven stage and entrance labels retain the R3 construction panels above. `theatre.platform` uses support 1 and 2, `theatre.stair` and `theatre.porch` use frame 1 and 2 respectively, `theatre.skene` and `theatre.doors` use house 1 and 2, `theatre.roof` uses tiles 1 and 2 and `theatre.parodoi` uses ends 2 and crossing 2D. All are in R4 view 5. Check contact with the new floor at the stair and approaches in floor 1A–C. No new effects.

The first pilot exposed a hard shelf where silt joined the earth and a steep roll beside the trees. The final cut uses a continuous bed for the discharge and longer slopes around root plates. Both channels fall from 61 mm below orchestra datum at midspan to 77 mm at the wings. The removable plates sit on the ledges with their undersides at −44 mm. Beyond them the bed falls across the last stone into fines about 113 mm below datum. The coarse deposits flank an open route for water. The bed ends in a gravel soakaway, with bare earth at −120 mm. The scene represents a dry season.

The shaded recess behind the sitter is deeper, the lower return under the nose more pronounced. Both the extent of polish and profile vary across the front of each seat. Older stone survives between patches of new work. Tints are centred around .75 on the seat and .82 on the stair before local wear. The ledges under the seated party retain their old profiles. The [period decision](../PERIOD.md) remains in force, with shallow open arcs, a flatter centre and a low timber stage.

The stage and rehearsal marks remain at Y = 35 and 34 m respectively. The red channel for the SAND material now starts at .563 with less pressure along the paths between prints. A wider contact at the ball, heel and pivot depresses the surface and increases compression at the centre of these marks. Mixed, worn grains replace most of the larger sharp fragments. The seating and rehearsal checks described for R3 remain active.

### Limits of the cut

The [town plan](../../src/houses.hpp) places the nearest housing strips at X = −175 and −78 and the upper lane at Z = −94. The soil extends out to 45.51 m along the cardinal axes from (−127,−45), spreading further into both corners. The [inventory](../../out/scratch/theatre-r4/labels.tsv) gives combined bounds for wall, rocks, vegetation attached to the bank and earth of X = −173.045…−81.148, Z = −90.782…−39.747. The conservative western bound is 45 mm beyond the nominal edge of the reservation. The gaps to the nearest strips are at least 1.95 m west, 3.14 m east and 3.21 m north. Beyond this the rising streets and house cuts determine the grade. The upper wall still has steep stretches at the corners of the cut.

The new grade turns down around the original tree roots outside the wall. The [survey](../../out/scratch/theatre-r4/contacts.log) lists the nine planted positions in the two upper corners. The cypresses on Z = −92.5 stand at least 1.71 m beyond the bank. The [root test](../../out/scratch/theatre-r4/roots.log) reports 1,970 supported trunks, five on the graded banks and two on the edge of the orchestra, with a maximum sampled gap of 0.7 mm. The [rim test](../../out/scratch/theatre-r4/sight.log) traces 513 rays at each shutter centre from f1296 through f1314. All 9,747 meet the retaining work first. The largest deviation of 21 registered points is 0.173 px at 4K. The [contact test](../../out/scratch/theatre-r4/contacts.log) includes all twelve chorus positions and a maximum planted sole displacement of 2.46 × 10⁻⁷ m across the cast. These are placement checks. Continuous motion between the rendered samples and buried surfaces require separate inspection.

**Motion and feet.** [Clay motion](../../out/scratch/theatre-r4/clay/motion.png) and [colour motion](../../out/scratch/theatre-r4/colour/motion.png) follow the [timing list](../../out/scratch/theatre-r4/frames.in). The three columns show f720, f792, f800 on row 1, f812, f818, f846 on row 2, f863, f864, f936 on row 3 and f1295, f1296, f1314 on row 4. The last row checks the offering against the arc of the outer wall with the new bank present. [Clay feet](../../out/scratch/theatre-r4/clay/feet.png) and [colour feet](../../out/scratch/theatre-r4/colour/feet.png) use the [contact eyes](../../out/scratch/theatre-r4/contact.in) with toe and boot720 on row 1, boot784 and boot856 on row 2. The [probe log](../../out/scratch/theatre-r4/track.log) includes time, lighting, eye, target, both velocities, vertical angle, focus and aperture.

### Reproduction on the development pod

One frozen renderer and cache for all R4 panels, shared with the acropolis. The complete build took 112.289 s on dev with 33,187 meshes, 62,221,741 unique triangles, 2,034,179 placements and 87 lamps. [Theatre alone](../../out/scratch/theatre-r4/alone.log) took 4.127 s for 1,071 meshes, 3,226,212 unique triangles and 99,825 placements. Seeds remain `0x494b524941` for the module, 6602 for the roof and 42 for the renderer. Default denoising and centred 1/60 s shutter. Times are zero or frame / 30 s. Use the original numbered and film presets, lighting 1 for the inspection details, morning for clay. All shots use three indirect bounces.

| Source | Dimensions | Clay spp, EV | Colour spp, EV |
| --- | --- | --- | --- |
| [5 and 7](../../out/scratch/theatre-r4/colour/fixed.log) | 1200 × 675 | 8, −.71 | 15, 0 |
| [Registered details](../../out/scratch/theatre-r4/colour/details.log) | 816 × 459 | 7, −.71 | 12, 0 |
| Motion, feet, two root views | 928 × 522 | 6, −.75 | 14, 0 |

Use `ops/remote --noslot` for the build, cache and checks. The [probe](../../out/scratch/director-r3/probe.cpp) updates the full scene to each time and renders the clay sequence before colour. Use regular slotted `ops/remote` for rendering. The clay command shows the fixed pair. Repeat for the details with their comma-separated shot names from the panel map, then repeat both sets without `--clay` for colour at the listed exposures and samples.

```sh
b=build/theatre-r4
o=out/scratch/theatre-r4
mkdir -p "$b" "$o"
flock build/build.lock cmake --build build -j10
cp build/render build/sight_check build/vegetation_foot "$b/"
g++ -O3 -std=c++20 -Isrc out/scratch/director-r3/probe.cpp build/libpipeline.a build/libimages.a build/libscene.a -L/usr/local/cuda/lib64 -lcudart -o "$b/probe"
POLIS_BOTANY=1 POLIS_LIFE_CONTACTS=1 "$b/render" --cache "$b/city.bin" --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv" >"$b/city.log" 2>&1
"$b/vegetation_foot" "$b/city.bin" >"$o/roots.log"
"$b/sight_check" "$b/city.bin" >"$o/sight.log"

"$b/render" --load "$b/city.bin" --shot 5,7 --w 1200 --bounces 3 --seed 42 --clay --spp 8 --exposure -.71 --out "$b/clay"
cat "$o/frames.in" "$o/contact.in" "$o/beds.in" >"$b/probe.in"
"$b/probe" "$b/city.bin" "$b/track" 928 14 <"$b/probe.in" >"$o/track.log" 2>"$o/time.log"
```

Two original registered eyes looked into foliage and soil after the changes. Use [toeast and peak](../../out/scratch/theatre-r4/beds.in) for bearing 2A–B. They show the eastern shoulder olive on the theatre bank and the neighbouring trunk on exposed ground. The other two test views in that list are omitted. Use `build/analyze sheet OUTPUT.png 4 391` followed by the eight uncropped sources for each construction sheet in the order given, using the same panel positions for both passes. Use `3 443` for motion and `2 536` for feet. Keep 5 and 7 at their rendered size.

The [clay pair](../../out/scratch/theatre-r4/clay/fixed.log) took 6.913 s including scene load. [Clay details](../../out/scratch/theatre-r4/clay/details.log) took 21.945 s. Colour took 10.175 s and 53.807 s respectively. These are inspection timings on the shared RTX A4500. The [whole-frame levels](../../out/scratch/theatre-r4/stats.log) for 5 are 133.39 ± 45.75 luma against 134.93 ± 52.71 in [reference 5](../../refs/ref5.png). The tread recesses break the sunlit stone into more distinct courses. Some cuts look angular close up, and the occupied low courses remain more even. The marks are strongest at a turn and much less legible in the full reverse. The two groups form straighter lines than in the reference.

The [colour view from the hill](../../out/scratch/theatre-r4/colour/7.png) measures 113.34 ± 51.40 against 112.00 ± 53.61 in [reference 7](../../refs/ref7.png). Both stage and floor are visible from the revised city eye. The outer wall still makes a clear arc at this distance, particularly where the west bank drops sharply toward the nearest houses. The rising bank covers more of the lower courses in cut 2A–D. The surrounding terrace and cypresses limit any further increase in width. No still or film cameras changed in this theatre pass.

## Round 5 · Seat wear, returns and outfalls

For these connections, read the [clay](../../out/scratch/theatre-r5/clay/) before [colour](../../out/scratch/theatre-r5/colour/). Both sets use the same panels, A–D across then down, with no crops. All geometry is in the assembled town. The [inventory](../../out/scratch/theatre-r5/labels.tsv), [inspection eyes](../../out/scratch/theatre-r5/views.tsv), [additional views](../../out/scratch/theatre-r5/track.in) and [time samples](../../out/scratch/theatre-r5/track.log) describe this assembly.

| Label | Construction and use | Cameras in order | Sheet and panels | Context |
| --- | --- | --- | --- | --- |
| `theatre.benches` | Rounded seat noses, joints, wear and the ledge beneath each spectator's feet | theatre-benches-face, theatre-benches-oblique, theatre-benches-join, theatre-benches-detail, theatre-benches-wear, theatre-benches-rim, theatre-benches-joint, theatre-benches-seated | seats 1A–D, 2A–D | 5 and motion 1A–B, 2B |
| `theatre.aisles` | Shorter steps cut through the seat courses and meet flags at the drain | theatre-aisles-face, theatre-aisles-oblique, theatre-aisles-join, theatre-aisles-detail | treads 1A–D | 5 |
| `theatre.drain` | Hollowed channel falls to the wings. Follow the open throat beneath the crossing, the last stone and the graded line through gravel into the shallow pool | theatre-drain-face, theatre-drain-oblique, theatre-drain-join, theatre-drain-detail, theatre-drain-run, theatre-drain-exit, theatre-drain-fall, theatre-drain-west | drain 1A–D, 2A–D | 5 |
| `theatre.orchestra` | Soil at the changed edge against the runnel and in both wash beds | theatre-drain-detail, theatre-drain-run, theatre-drain-exit, theatre-drain-fall, theatre-drain-west | drain 1D, 2A–D | 5 |
| `theatre.revetment` | Lateral banks meeting the town, alternating returns at the corner, packing courses, roots in spoil | theatre-revetment-face, theatre-revetment-corner, theatre-revetment-west, theatre-revetment-return, theatre-revetment-east, theatre-revetment-join, toeast, upper | bank 1A–D, 2A–D | 5, motion 1A–B, 2B, 3A–B |

The [clay motion sheet](../../out/scratch/theatre-r5/clay/motion.png) and [colour motion sheet](../../out/scratch/theatre-r5/colour/motion.png) use two columns. Row 1 contains still 7 at time zero and frame 864. Row 2 follows the bowl into the theatre on 1295 and 1296. Row 3 follows the rim and the bank on 1314 and 1512. The earlier contact views for the stage, doors, canopy and wings remain mapped in round 4. The earlier fixed-time foot studies of the dancers still apply. The twelve rehearsal marks, five occupied seat bearings and the coping followed in the match cut retain their coordinates.

The previous rectangular colour changes crossed individual stones at the transverse mesh cuts. Per-section tints acted together with strong polishing of sloping limestone faces in the material response. The revised blocks use the local bedrock exposed by the cut, occasional dressed replacements and one basic mineral tone per stone. Colour changes across the block follow the grain of the rock. The crest curves into the seat, with a more gradual descent into the worn foot shelf. The new stone at the projecting corner bears on a split footing. At the trees the soil rises between the exposed roots and tapers to the old grade near the centre. The uphill bed follows the dip of the terrain.

The first outfall study showed a ridge of sand between the last stone and the pool. A palm-wide central track now descends between the pebbles. The reamed bed starts 61 mm below the orchestra at the centre. The invert reaches −77 mm at the wing, continues beneath two footplates, then leaves the last sill at −86.6 mm. Compacted soil descends from −90 to −116 mm above bare ground at −120 mm. In each hollow a small amount of standing water remains at −105 mm. The water surface uses `WATER` and its mesh belongs to `theatre.drain`. There is no flowing stream. The builder samples each finished soil mesh at 73 stations along the low line, 10 mm apart from the last stone to the pool. It rejects an uphill step over 0.04 mm, a sample deeper than 119 mm or less than 8 mm of water at the far station. These are slope checks along the centre. They do not simulate rain.

### Reproducing round 5

The [isolated check](../../out/scratch/theatre-r5/alone.log) took 4.252 s. It built 1,078 meshes, 3,273,032 unique triangles and 100,817 placements. The [assembled check](../../out/scratch/theatre-r5/contacts.log) took 123.490 s for 33,599 meshes, 63,958,614 triangles and 2,164,101 placements, with 87 lamps. The maximum planted sole displacement in the cast was 2.46 × 10⁻⁷ m. The [tree survey](../../out/scratch/theatre-r5/roots.log) found support for all 1,970 trunks, with the lowest seat 0.7 mm below origin. This tests the trunk centre. See the edges of the same contacts in bank 2C–D. The [sight test](../../out/scratch/theatre-r5/sight.log) placed all 9,747 rays on the intended rim between frames 1296 and 1314. The maximum error over 21 registration marks was 0.173 px at 4K.

Use the development pod with the same module seed `0x494b524941`, scene at time zero and motion at frame / 30 s. Default denoising, centred 1/60 s shutter, three indirect bounces, renderer seed 42. Morning in clay, numbered and film presets for colour, lighting 1 on details. The frozen renderer and city on dev are `build/theatre-r5/render` and `build/theatre-r5/city.bin`. Use `ops/remote --noslot` for build and checks.

```sh
b=build/theatre-r5
o=out/scratch/theatre-r5
mkdir -p "$b" "$o"
flock build/build.lock cmake --build build -j10
cp build/render build/sight_check build/vegetation_foot "$b/"
g++ -O3 -std=c++20 -Isrc out/scratch/director-r3/probe.cpp build/libpipeline.a build/libimages.a build/libscene.a -L/usr/local/cuda/lib64 -lcudart -o "$b/probe"
"$b/render" --only theatre --inventory "$b/alone.tsv"
POLIS_BOTANY=1 POLIS_LIFE_CONTACTS=1 "$b/render" --cache "$b/city.bin" --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv"
"$b/vegetation_foot" "$b/city.bin"
"$b/sight_check" "$b/city.bin"
```

Run GPU jobs in regular slotted `ops/remote` calls. Repeat the clay commands in colour, omitting the clay and exposure switches, raising the samples to 18 for still 5 and 14 for the registered details. Supply the 26 `theatre-` names from seats, treads, drain and bank in the listed order as a comma-separated `shots` argument. The [probe](../../out/scratch/director-r3/probe.cpp) updates the city for each motion time and runs both passes at 928 × 522, clay first with 6 samples and −0.75 EV, then colour with 16 samples and 0 EV.

```sh
"$b/render" --load "$b/city.bin" --shot 5 --w 1152 --seed 42 --bounces 3 --spp 8 --clay --exposure -.71 --out "$o/clay/5.png"
"$b/render" --load "$b/city.bin" --shot "$shots" --w 768 --seed 42 --bounces 3 --spp 7 --clay --exposure -.71 --out "$b/clay"
"$b/probe" "$b/city.bin" "$b/track" 928 16 <"$o/track.in"
"$b/probe" "$b/city.bin" "$b/root" 768 14 <"$o/root.in"
```

Use `build/analyze sheet OUTPUT.png COLUMNS WIDTH` followed by the source frames listed in each row. The settings are `4 382` for seats and drain, `4 348` for treads, `4 370` for bank and `2 497` for motion. Keep still 5 at its rendered 1152 × 648 size. The construction frames are 768 × 432 except toeast at 928 × 522. The old peak eye is blocked by the new bank. Use upper, the first of the [replacement eyes](../../out/scratch/theatre-r5/root.in), for bank 2D. The [root study](../../out/scratch/theatre-r5/root.log) used 6 clay samples at −0.75 EV and 14 colour samples at 0 EV. The other alternate angles are omitted.

The [clay inspection of 5](../../out/scratch/theatre-r5/clay/fixed.log) took 5.944 s including loading and the [clay details](../../out/scratch/theatre-r5/clay/details.log) took 13.205 s. [Colour 5](../../out/scratch/theatre-r5/colour/fixed.log) took 7.284 s and the [colour details](../../out/scratch/theatre-r5/colour/details.log) took 21.113 s. On this RTX A4500 the [colour probe](../../out/scratch/theatre-r5/time.log) measured 0.925 s for frame 864, 1.543 s for 1296 and 1.256 s for 1512 excluding the scene load.

The [luma comparison](../../out/scratch/theatre-r5/stats.log) gives 132.13 ± 44.83 in 5 against 134.93 ± 52.71 in [reference 5](../../refs/ref5.png). The coarse seats carry a continuous grain across the crown. Some dressed replacements still have a brighter edge, particularly in seats 2B. The foreground retains less contrast than the photograph. The dark track now reaches the shallow water in drain 2C–D. The pools are small enough to lose in view 5. View 7 gives 113.04 ± 50.22 against 112.00 ± 53.61 in [reference 7](../../refs/ref7.png). The cypresses and uphill houses remain visible beyond the bank. The near wall runs below the frame by 1512.

## Round 6 · Back slope, walking stones and wet ground

The theatre keeps its 36 seat courses, five seated bearings, twelve rehearsal marks, wing entrances and front of the coping. The six flights now use a separate tread profile. Each of 432 steps overlaps the stone below and has a dressed top, a projecting nose of 14–33 mm and a raked face. The hollow from passage varies between 2 and 13 mm. A fracture can remove more material on one edge or at the leading corner.

Four beds of crumbling rock extend into the sloping ground outside the upper walk. The earth between them follows the breaks in height. The rock withdraws around tree sites, with buried heels, angled fissures and projections of different lengths. At five planted sites on the sides and two above them, smaller roots branch into the heaved soil. The points along each fork follow the surface of its own mound.

The two mouths still empty over worn stone into low patches of standing water. Across each wash the bed varies in width, the damp edge extends beyond the hollow and the fall eases towards the pool. The soil mesh determines the mineral colour and burial of the chips and shingle. Fragments spread into nearby drier sand, with coarser deposits in small groups. Each low line is probed at 73 stations, 10 mm apart. Starting at the last sill the builder allows at most 0.04 mm rise at a station, rejects soil below −119 mm and requires 8 mm or more water depth at the far point. This tests the bed in the centre of each run. The water is still.

Read [clay](../../out/scratch/theatre-r6/clay/) first, then the matching [colour](../../out/scratch/theatre-r6/colour/). Read across A–D within each row. The [inventory](../../out/scratch/theatre-r6/labels.tsv) and [camera list](../../out/scratch/theatre-r6/views.tsv) cover the assembly under test. The table gives the suffixes after the camera prefix in each row. Contacts on unchanged seats and the skene retain the earlier panel maps.

| Label | Contact | Camera prefix and suffixes in order | Sheet and panels | Context |
| --- | --- | --- | --- | --- |
| `theatre.revetment` | Back slope between houses and walk | `theatre-revetment-` rear, corner, town, ridge | bank 1A–D | 7, 1296, 1314 |
| `theatre.revetment` | Bedding, breaks in projection and soil | `theatre-revetment-` lime, shelf, fault, ledge, bed | bank 2A–D, 3A | 7, 1296 |
| `theatre.revetment` | Trunks in scree, secondary roots | `theatre-revetment-` olive, upper, roots | bank 3B–D | 5, 7 |
| `theatre.aisles`, `theatre.benches` | Full flight, seat joins, lower landing and wear | `theatre-aisles-` face, oblique, join, detail | joins 1A–D, native A–C | 5, 864, 1296 |
| `theatre.drain`, `theatre.orchestra` | Crossing, descending channel, stone mouth, wash on both sides | `theatre-drain-` join, run, exit, silt, fall, pool, spread, west | joins 2A–D, 3A–D | 5, 864 |

[City](../../out/scratch/theatre-r6/clay/city.png) has two columns. Row 1 contains stills 5 and 7. Row 2 contains 864 and 1295, the last frame of the bronze bowl. Row 3 shows the match at 1296 and the same edge on 1314. Row 4 continues to 1368 and 1512 for context on the ascent. The [native sheet](../../out/scratch/theatre-r6/clay/native.png) retains single pixels from the 3840 × 2160 sources. Its three 448 × 260 crops start at (1516,1856) in 5 and (1758,1193), (2192,1066) in 1296, measured from the upper left. The corresponding colour sheets are [city](../../out/scratch/theatre-r6/colour/city.png) and [native](../../out/scratch/theatre-r6/colour/native.png).

### Reproducing round 6

The [isolated build](../../out/scratch/theatre-r6/alone.log) took 5.914 s, with 1,079 meshes, 3,659,572 unique triangles and 105,219 placements. It checked the two outlet slopes, the five seated bearings and the twelve marks for the chorus. The camera height check covered the centre and ends of the shutter over frames 720–1007. It uses a conservative bound on the tiers. The full assembly used the same theatre source and seed `0x494b524941` on the studio A40. See [source hashes](../../out/scratch/resume111/inputs.txt) and [frozen binaries](../../out/scratch/theatre-r6/inputs.txt).

For a fresh build use the shared lock on the pod. Use `POD=studio ops/remote --noslot` for the CPU calls and `POD=studio ops/remote` for the images. The shared directory on studio is `build/resume111`. The camera names in `shots` are the 24 inspection names in the table, joined by commas. The files under `build/theatre-r6` can be reproduced with the following commands. Render both passes in the same order. In colour, set `d=build/theatre-r6/colour`, remove both `--clay` and `--exposure -.71`, and set 14 samples at 704 and 832 pixels wide and 16 samples at 3840. Keep three indirect bounces, seed 42, denoising on and a centred 1/60 s shutter. Registered views use time zero. The film uses the moving pose and camera at frame / 30 s.

```sh
r=build/resume111
d=build/theatre-r6/clay
mkdir -p "$r" "$d"
flock build/build.lock cmake --build build -j10
cp build/render build/film build/analyze "$r/"
"$r/render" --only theatre --inventory build/theatre-r6/alone.tsv --list-cameras build/theatre-r6/alone-views.tsv
POLIS_BOTANY=1 POLIS_LIFE_CONTACTS=1 "$r/render" --cache "$r/city.bin" --inventory "$r/labels.tsv" --list-cameras "$r/views.tsv"
build/sight_check "$r/city.bin"
```

```sh
"$r/render" --load "$r/city.bin" --shot "7,$shots" --w 704 --spp 6 --bounces 3 --seed 42 --clay --exposure -.71 --out "$d"
"$r/film" --load "$r/city.bin" --frames 864,1295,1314,1368,1512 --w 832 --spp 6 --bounces 3 --clay --exposure -.71 --out "$d/wide"
"$r/render" --load "$r/city.bin" --shot 5 --w 3840 --spp 6 --bounces 3 --seed 42 --clay --exposure -.71 --out "$d/5.png"
"$r/film" --load "$r/city.bin" --frames 1296 --w 3840 --spp 6 --bounces 3 --clay --exposure -.71 --out "$d/full"
```

Use `analyze crop INPUT.png OUTPUT.png X Y 448 260` for the three native panels. Give `analyze sheet` the output name, then columns and panel width, then the input files in the table order. For bank and joins use 4 and 352, for city use 2 and 432 and for native use 3 and 448.

### Checks on the assembled city

The [shared build](../../out/scratch/resume111/city.log) took 206.088 s for 35,516 meshes, 82,923,520 unique triangles, 2,344,572 placements and 87 lamps. The largest sole displacement reported for a planted foot was 2.46 × 10⁻⁷ m. The [rim survey](../../out/scratch/theatre-r6/sight.log) tested 513 rays at each shutter centre over frames 1296–1314. All 9,747 hit the revetment. The largest error at 21 registration marks was 0.173 px at 3840 × 2160. This verifies the projected edge against the approved camera. It does not measure the shape of the bronze in 1295.

In [clay](../../out/scratch/theatre-r6/clay/details.log) the 25 inspection views including still 7 took 21.177 s, the [five smaller poses](../../out/scratch/theatre-r6/clay/poses.log) 13.550 s, [still 5](../../out/scratch/theatre-r6/clay/fixed.log) 18.238 s and [1296](../../out/scratch/theatre-r6/clay/film.log) 23.851 s including load and output. The two larger frames took 11.657 s and 11.443 s after setup. The A40 was shared during these inspections.

In joins 1C–D the flatter walking stones and the dark rebate separate the two treads per course. The front edges show varying lengths of damage. Some of the noses are still very straight. On the opposite side of the orchestra the lower landing meets the crossing in 2A. At the outlets in 2D and 3A–D, darker fines and shallow pools extend between the clusters of stones. There is less gravel on the left in 3B. The change from damp to dry ground is easier to trace in colour. The sheet cannot demonstrate runoff.

The [colour details](../../out/scratch/theatre-r6/colour/details.log) took 50.771 s, the [five poses](../../out/scratch/theatre-r6/colour/poses.log) 23.589 s, [still 5](../../out/scratch/theatre-r6/colour/fixed.log) 44.512 s and [1296](../../out/scratch/theatre-r6/colour/film.log) 38.419 s including load and output. After setup the last two took 36.277 s and 28.977 s. Use the extra [clay](../../out/scratch/theatre-r6/clay/aisle.png) and [colour](../../out/scratch/theatre-r6/colour/aisle.png) crops at (2010,1228), 304 × 188, for the central flight of `theatre.aisles` in 1296. The edge between the aisle and tier ends shows in native A and the right of native B. The central aisle is legible as a descending strip at 1296. Individual steps lose separation viewed from above and behind, especially in clay. The fronts of the courses are clearer on the turn in native C.

[Whole-frame luma](../../out/scratch/theatre-r6/colour/stats.txt) for 5 is 133.75 ± 53.08 against 134.93 ± 52.71 in [reference 5](../../refs/ref5.png). The immediate shore still has less building and planting behind the skene, and the chorus stands in a broader open area. In 7 it is 109.77 ± 48.75 against 112.00 ± 53.61 in [reference 7](../../refs/ref7.png). The houses, bank and theatre can all be followed in city 1B and 3A–4B. The older lip maintains its curve through the change in viewpoint.

### Final fit of the rock and earth

The complete assembly above is the first fit. Its bank 1B and 1D showed high, narrow spurs beside the trees. In the final source each shelf samples the **actual earthwork triangles** along its foot, middle and outer projection. The top and toe descend with the bed where it dips into the tree pockets. The placement change is confined to `theatre.revetment`. The [revised inventory](../../out/scratch/theatre-r6/bank.tsv) has 18,388 placements and 10,935,750 effective triangles for this label. All other theatre counts and bounds are unchanged.

Use **bed** in [clay](../../out/scratch/theatre-r6/clay/bed.png) and [colour](../../out/scratch/theatre-r6/colour/bed.png) for the final bank. Three columns, A–C across. These panels supersede the first fit of the exposed ledges in bank 1A–3A. The full assembly remains useful for checking occupation, motion and adjoining buildings. The smaller build includes terrain, houses and planting with the theatre. It omits the rest of the city including cast and curtain walls. The planting selection and shadows differ. The registered 1296 camera uses the correct lens and position with everything at time zero in this smaller build.

| Final panel | Camera | Replaces or supplements |
| --- | --- | --- |
| bed 1A, 1B | 7, theatre-f1296 | New slope at the angles of city 1B and 3A and the rear approach of bank 1A |
| bed 1C, 2A | theatre-revetment-corner, theatre-revetment-ridge | Same eyes as bank 1B and 1D. Check both exposed ends and contact above the houses |
| bed 2B, 2C | theatre-revetment-lime, theatre-revetment-ledge | Same eyes as bank 2A and 2D. Check the return and fractured shelves in place of the earlier detail group bank 2A–3A |
| bed 3A–C | theatre-revetment-olive, theatre-revetment-upper, theatre-revetment-roots | Alternate light on trunk and root contacts of bank 3B–D. Use bed 3B in place of the shaded bank 3C |

The [focused check](../../out/scratch/theatre-r6/bank.log) took 125.691 s. The [second rim survey](../../out/scratch/theatre-r6/bank-sight.log) again found 9,747 hits with 0.173 px maximum error. These limits apply to the two assemblies tested. Recheck the revised slope in the next complete city. The [final input hashes](../../out/scratch/theatre-r6/bank-inputs.txt) identify this source and renderer. The studio cache is `build/theatre-r6/bank.bin`.

```sh
b=build/theatre-r6
flock build/build.lock cmake --build build -j10
cp build/render build/sight_check "$b/"
"$b/render" --only terrain,theatre,houses,vegetation --inventory "$b/bank.tsv" --list-cameras "$b/views.tsv" --cache "$b/bank.bin"
"$b/sight_check" "$b/bank.bin"
```

Use the same seed, time and shutter as the first fit. All bed views are 640 × 360. For rows 1–2, use six samples in clay at −0.71 EV, twelve in colour at 0 EV, three indirect bounces. The batch also checked the shelf, bed and fault eyes. Use row 3 at four bounces, twelve samples at −0.41 EV in clay and twenty at +0.56 EV in colour. An earlier brighter test lost detail at the lightest tree and is omitted. Arrange with `analyze sheet` at three columns, 280 pixels per panel.

The focused [clay pass](../../out/scratch/theatre-r6/clay/fit.log) took 7.915 s on the bank and 9.149 s on the final root exposures. [Colour](../../out/scratch/theatre-r6/colour/fit.log) took 10.556 and 13.911 s. In bed 1C the four exposed edges now break into the ground around the trees. The steepest patch at right is still quite bare. At the opposite corner in bed 2A the soil runs up almost to the lowest exposed masonry. The taper of the buried branches is clearest in bed 3B–C.

## Round 7 · From the uphill street to the theatre

Start with [clay](../../out/scratch/theatre-r7/clay/) and then [colour](../../out/scratch/theatre-r7/colour/). The two passes use identical geometry and eyes. Read left to right, A–D within each row. The [inventory](../../out/scratch/theatre-r7/labels.tsv) and [eyes](../../out/scratch/theatre-r7/views.tsv) are the theatre extracts from the cityscape assembly. This pass retains the stage, side entrances and twelve marks for the chorus. The cut through the upper bank and the access stair are reconstruction choices. The reference establishes the relationship of seating and hillside without showing a staircase on this side.

### Panel key

| Label | Contact or use | Camera prefix and suffixes | Sheet and panels | Context |
| --- | --- | --- | --- | --- |
| `theatre.climb` | Diagonal approach between cypresses, front view and both side elevations | `theatre-climb-` route, face, oblique, east | route 1A–D | 7, 1296, 1512 |
| `theatre.climb` | Street joint from either direction, bond in the stepped side, stone noses | `theatre-climb-` join, toe, bond, detail | route 2A–D | 1296 |
| `theatre.climb`, `theatre.revetment` | Return downhill, plan, crossing over the wall, inner landing | `theatre-climb-` down, plan, cap, inner | route 3A–D | 7, 1296 |
| `theatre.walk`, `theatre.revetment` | Upper terrace, partial paving, turn onto the central stair and adjacent gravel | `theatre-walk-` face, oblique, join, detail | tiers 1A–D | 7, 1296 |
| `theatre.aisles`, `theatre.benches` | Radial stairs down to orchestra, changes of level at seat ends and foot landing | `theatre-aisles-` face, oblique, join, detail | tiers 2A–D | 5, 864, 936 |
| `theatre.benches` | Seated people, used surfaces and broken corners | `theatre-benches-` oblique, wear, detail, seated | tiers 3A–D, detail A | 5, 864 |
| `theatre.revetment` | Exposed ends and return of the slope against the wall | `theatre-revetment-` corner, ridge, lime, ledge | stone 1A–D | 7, 1296 |
| `theatre.revetment` | Smaller beds, fill and nearby tree contacts | `theatre-revetment-` bed, shelf, upper, roots | stone 2A–D | 7, 1314 |
| `theatre.drain`, `theatre.orchestra` | Mouth of the channel, low point, shallow gravel deposits in both pools | `theatre-drain-` exit, fall, pool, spread | stone 3A–D | 5 |

City has two columns. Use row 1 for stills 5 and 7, row 2 for 864 and 936, row 3 for 1295 and 1296, and row 4 for 1314 and 1512. Detail A comes from (59,566) in still 5 at 1664 × 936, B from (571,404) in frame 1296 at 1440 × 810. Both crops are 374 × 210 with no rescaling. The first [small study](../../out/scratch/theatre-r7/pilot.png) was made without the hillside, street, trees or cast. It was used to adjust the top descent view and inspect the stair cheeks before the upper paving was added. Use the assembly for the final assessment.

### Passage and contacts

The stair starts on a stone plate embedded 35 mm into the edge of the street at (−135.8,46.207,−94.035). Twenty-one rises of 177.5 mm reach the sill on the existing wall, 49.934 m above sea level. A longer tread halfway up interrupts the climb. Separate slabs carry each half of the walking line. Their joints move across the width, with a recess below the projecting edges. Courses beneath each cheek turn back into the fill. The stair crosses over the original cap and descends five rises of 188.2 mm to the upper walk at 48.993 m. The gravel path widens into irregular flagged landings where the six radial aisles meet it. Side entrances at floor level remain open.

The [isolated check](../../out/scratch/theatre-r7/solo.log) took 5.943 s. It counted 1,082 meshes, 3,734,594 unique triangles and 106,289 placements. The stair builder checks seven lateral points on each of 28 treads or paving slabs, including the plate, central crossing and return. Each probe reads either side of a narrow joint. This check allows 32 mm of local depression and 8 mm of proud surface. It also checks the five occupied seat levels, twelve marks on the floor, the camera height over frames 720–1007 and the original 73 stations on each runnel. The [rim test](../../out/scratch/theatre-r7/check.log) on the isolated theatre placed all 9,747 rays on the crest, with 0.173 px maximum projection error at 4K.

The outermost palm-width of each unoccupied bench block next to a flight has a recut corner. A short stone haunch on each side of the lower step enters the side of the adjacent seat. The top planes are flatter and the worn heel of the stair descends to a dirt joint under the following tread. The original seat surfaces beneath the group in wedge 4 retain their positions. On the hill, the tips of the shorter rock beds return into earth, leaving space for the diagonal stair between them. At each pool the shallowest gravel bars alternate sides while the checked line through the centre stays clear. The still pools show a resting water level after drainage. They do not simulate runoff.

### Reproducing round 7

Use the frozen [cityscape sources](../../out/scratch/cityscape/inputs.txt) and [binaries](../../out/scratch/theatre-r7/inputs.txt) on studio, NVIDIA A40, sm86. Keep theatre seed `0x494b524941`, rendering seed 42 and denoising on. Registered cameras use time zero with the numbered lighting presets or light 1 on the inspection views. In motion use the camera, lighting and pose at frame / 30 s. The shutter lasts 1/60 s centred on the requested time. All passes have three indirect bounces. Run CPU work in `POD=studio ops/remote --noslot`. The complete cache was shared with the other assembly checks.

```sh
b=build/theatre-r7
r=build/cityscape
o=out/scratch/theatre-r7
mkdir -p "$b" "$r" "$o"
flock build/build.lock cmake --build build -j10
cp build/render build/film build/analyze "$r/"
cp build/render build/sight_check "$b/"
"$b/render" --only theatre --inventory "$b/solo.tsv" --list-cameras "$b/solo-views.tsv" --cache "$b/solo.bin"
"$b/sight_check" "$b/solo.bin"
POLIS_BOTANY=1 POLIS_LIFE_CONTACTS=1 "$r/render" --cache "$r/city.bin" --inventory "$r/labels.tsv" --list-cameras "$r/views.tsv"
g++ -O3 -std=c++20 -Itests -Isrc "$o/access.cpp" build/libscene.a -o "$b/access"
"$b/access" "$r/city.bin"
build/sight_check "$r/city.bin"
```

Run images in a slotted `POD=studio ops/remote` call, supplying the 36 inspection names from the panel key separated by commas as `shots`. The corresponding source file for each view is `shotNAME.png`. The time samples use the four-digit frame number. Repeat in colour by selecting `d=build/theatre-r7/colour`, removing the clay and exposure switches and taking 12 samples on inspections and motion, 20 on stills 5 and 7.

```sh
d=build/theatre-r7/clay
mkdir -p "$d"
"$r/render" --load "$r/city.bin" --shot "$shots" --w 608 --seed 42 --spp 6 --bounces 3 --clay --exposure -.71 --out "$d"
"$r/render" --load "$r/city.bin" --shot 5,7 --w 1664 --seed 42 --spp 6 --bounces 3 --clay --exposure -.71 --out "$d"
"$r/film" --load "$r/city.bin" --frames 864,936,1295,1296,1314,1512 --w 1440 --seed 42 --spp 6 --bounces 3 --clay --exposure -.71 --out "$d/time"
```

For `analyze sheet OUTPUT.png COLUMNS WIDTH` supply the ordered source names after the width. Use 4 and 292 for route, tiers and stone. Use 2 and 428 for city, 2 and 374 for detail, after taking the two crops with `analyze crop INPUT.png OUTPUT.png X Y 374 210`. The [grade table](../../out/scratch/theatre-r7/grade.log) was a preliminary site study from [bare ground](../../out/scratch/theatre-r7/grade.cpp), before the final cut. Use [access.cpp](../../out/scratch/theatre-r7/access.cpp) to examine the complete passage including trees and street.

### Assembly checks and limits

The [assembled city](../../out/scratch/cityscape/city.log) took 226.250 s to build, with 48,512 meshes, 89,353,170 unique triangles, 2,400,481 placements and 94 lamps. The cast check reports 2.46 × 10⁻⁷ m maximum displacement of a planted sole. The [terrain survey](../../out/scratch/cityscape/terrain-exit.log) tested 4,719 positions across the 2.85 m cut and found 0.010 mm maximum rise of the underlying surface above the intended grade.

The [access survey](../../out/scratch/theatre-r7/access.log) tested 91 stations on 25 lines. This spans 1.68 m along X or 1.467 m across the route at right angles. Of 2,275 points, 75 were on `houses.lane`, 1,875 on `theatre.climb`, 225 on the sill of `theatre.revetment` and 100 on `theatre.walk`. The highest of three rays straddling each joint fell within −18 to +25 mm of the tread plane at every station. There were no hits on vegetation between 50 mm and 2.11 m above the walking plane. These are rest-pose samples through the clear passage. They do not survey every exposed edge or the entire sway of each tree.

[Clay details](../../out/scratch/theatre-r7/clay/details.log) took 14.169 s, [stills](../../out/scratch/theatre-r7/clay/fixed.log) 10.090 s and [motion samples](../../out/scratch/theatre-r7/clay/track.log) 15.047 s including scene load and PNG. The six time samples used 5.012 s after setup.

[Colour details](../../out/scratch/theatre-r7/colour/details.log) took 20.864 s, [stills 5 and 7](../../out/scratch/theatre-r7/colour/fixed.log) 24.076 s including the scene load and [motion samples](../../out/scratch/theatre-r7/colour/track.log) 24.826 s. Individual stills took 5.159 and 11.658 s including PNG, and the six time samples took 15.013 s after setup. These timings include competition for the shared A40.

[Whole-frame luma](../../out/scratch/theatre-r7/colour/stats.txt) measures 121.93 ± 47.78 in 5 against 134.93 ± 52.71 in [reference 5](../../refs/ref5.png), and 114.75 ± 47.61 in 7 against 112.00 ± 53.61 in [reference 7](../../refs/ref7.png). The new 5 eye shows more of the chorus and fewer buildings beyond the stage. The overhanging roof and nearest aisle ends are darker than in the reference. In 7 the theatre floor is still largely hidden by the back wall. In city 3B, 4A and detail B, the diagonal stair breaks the outer edge of the ring and reaches the darker patch of paving directly above the central flight. The fine step divisions are hard to see at this distance. City 4B puts most of the near bank below the frame.

The route is easiest to follow downhill from route 3A, across the street threshold at 2A–B and over the crossing in 3C–D. Route 1C–D show long exposed lengths of stepped foundation in the cutting, particularly on the eastern side. Part of the west face falls into deep shade. The low ends of the aisle treads are visible in tiers 2C–D, while several dark end faces align in detail A. Stone 1C–D and 2A–B show the breaks in the shelves, with a few angular patches of exposed rock. In stone 3C the gravel deposits are partly submerged. The water edge and the damp ground are hard to distinguish in clay.
