# Terrain and sea · first inspection

The [placement header](../../src/terrain.hpp) gives receiving levels for the house plots, bowl, market, court, slips and quay. The terrain builder samples the exact triangles used in the scene, including finer joints between neighbouring grid sizes. Loose stones sit above that bare bed. The build checks the market threshold, both stair profiles at key joints, the terrace at the shot 7 eye, gate, summit and inset, six slips and the depth of the eastern berth.

At the western gate, the first point of `farm-road` is at X −201.134, Y 17.5, Z 48. Keep 1.6 m clear either side. The forty benches carry either one `olive-row` with a 5.1 m planting width or two `vine-row` paths each 1.32 m wide. Interpolate from the west end every 6 m or 1.7 m respectively and use `ground(x,z)` at each root. Keep the strips above the coping open, with the individual framing tree west of (−264, 123.3, −170).

## Proof

The [inventory](../../out/scratch/terrain-r1/labels.tsv), [cameras](../../out/scratch/terrain-r1/views.tsv) and PNGs in [terrain-r1](../../out/scratch/terrain-r1/) use `--only terrain`, seed 42 for sampling and 0x48c2cb56 for geology, time 0 s, a centred 1/60 s shutter, 1280 × 720 at 8 spp with two indirect bounces. Each family sheet has four columns in the camera order below. The upper 270 pixels show clay at −0.85 EV. The lower row begins at Y 274 and shows colour at 0 EV. The [three additional details](../../out/scratch/terrain-r1/extra.png) show the approach, residential stair cut and inset in that order, 560 × 315 per panel. Camera lighting follows the TSV in colour, with morning light throughout clay.

| Family sheet | Column 1 | Column 2 | Column 3 | Column 4 |
| --- | --- | --- | --- | --- |
| [polis](../../out/scratch/terrain-r1/polis.png) | terrain-polis-face | terrain-polis-oblique | terrain-polis-join | terrain-polis-detail |
| [spur](../../out/scratch/terrain-r1/spur.png) | terrain-spur-face | terrain-spur-oblique | terrain-spur-join | terrain-spur-detail |
| [hills](../../out/scratch/terrain-r1/hills.png) | terrain-hills-face | terrain-hills-oblique | terrain-hills-join | terrain-hills-detail |
| [terraces](../../out/scratch/terrain-r1/terraces.png) | terrain-terraces-face | terrain-terraces-oblique | terrain-terraces-join | terrain-terraces-detail |
| [road](../../out/scratch/terrain-r1/road.png) | terrain-road-face | terrain-road-oblique | terrain-road-join | terrain-road-detail |
| [headlands](../../out/scratch/terrain-r1/headlands.png) | terrain-headlands-face | terrain-headlands-oblique | terrain-headlands-join | terrain-headlands-detail |
| [ridges](../../out/scratch/terrain-r1/ridges.png) | terrain-ridges-face | terrain-ridges-oblique | terrain-ridges-join | terrain-ridges-detail |
| [west](../../out/scratch/terrain-r1/west.png) | terrain-west-face | terrain-west-oblique | terrain-west-join | terrain-west-detail |
| [east](../../out/scratch/terrain-r1/east.png) | terrain-east-face | terrain-east-oblique | terrain-east-join | terrain-east-detail |
| [sea](../../out/scratch/terrain-r1/sea.png) | terrain-sea-face | terrain-sea-oblique | terrain-sea-join | terrain-sea-detail |
| [seabed](../../out/scratch/terrain-r1/seabed.png) and [dry](../../out/scratch/terrain-r1/dry.png) | terrain-seabed-face | terrain-seabed-oblique | terrain-seabed-join | terrain-seabed-detail |
| [extra](../../out/scratch/terrain-r1/extra.png) | terrain-polis-rise | terrain-polis-lane | terrain-spur-crown | |

The [numbered context sheet](../../out/scratch/terrain-r1/context.png) uses shots 1, 3 and 5 on row 1, 6, 7 and 8 on row 2, with the same shots in colour below. The [comparison](../../out/scratch/terrain-r1/reference.png) places each reference on the left in that same six-shot order. These are bare construction sites. The numbered frames must be checked again with their buildings, steps, retaining work, harbour, vegetation, boats, people and final shading.

| Inventory label | Use and joint to check | Sheet and columns, clay above colour | Numbered context at 0 s |
| --- | --- | --- | --- |
| `terrain.polis` | Cut and filled sites, rising city grade, seat of the theatre and sloping slip channels | polis 1–4, extra 1–2 | 1, 3, 5, 6, 7 |
| `terrain.spur` | Limestone core, inset court and cheek cuts below the six returns | spur 1–4, extra 3 | 1, 3, 8 |
| `terrain.spur.beds` | Inclined jointed blocks keyed into the cliff | spur 1–4 | 1, 3, 8 |
| `terrain.spur.talus` | Small displaced fragments at the foot of the ledges | spur 4 | 1, 3 |
| `terrain.hills` | Shoulder, camera terrace, upper field beds, paths and road camber | hills 1–4, road 1–4, terraces 1–3 | 1, 7, 8 |
| `terrain.hills.lenses` | Clusters of emerging rock on the hillside | hills 1–3 | 1, 7 |
| `terrain.hills.shale` | Chips at the uphill lip of the olive terrace | hills 3–4 | 7 |
| `terrain.terraces.wall` | Battered dry wall bearing back into retained earth | terraces 1–4 | 1, 7 |
| `terrain.terraces.coping` | Broad closure stones at the path margin | terraces 3–4 | 7 |
| `terrain.terraces.pinning` | Small wedges set in open joints | terraces 4 | 7 |
| `terrain.terraces.talus` | Loose rubble along the toe | terraces 3–4 | 7 |
| `terrain.road.gravel` | Grit by the ditch, scattered chips crossing the tracks | road 2–4 | 7 |
| `terrain.headlands` | Natural return of the western coast and cut beach | headlands 1–4 | 5, 6, 7 |
| `terrain.headlands.beds` | Bedding and collapsed stones down to the wet band | headlands 1–4, sea 4 | 5, 6, 7 |
| `terrain.ridges` | Three northern divides, drainage folds between them | ridges 1–4 | 1, 3, 8 |
| `terrain.ridges.beds` | Bands of exposed limestone on the folds | ridges 2–4 | 1, 8 |
| `terrain.west-island` | Western shelf, channels and coastline | west 1–4 | 7, right edge |
| `terrain.west-island.beds` | Outcrops, splash band and submerged fragments | west 2–4 | 7 |
| `terrain.east-island` | Eastern shelf and eroded coves | east 1–4 | 5, 7 |
| `terrain.east-island.beds` | Jointed stone continuing below sea level | east 2–4 | 5, 7 |
| `terrain.sea` | Closed sea volume meeting the rock, with moving normals supplied by the sea shader | sea 1–4, seabed 1–4 | 1, 5, 6, 7, 8 |
| `terrain.seabed` | Dredged central basin and shoals near the mole arms | dry 1–4, seabed 1–4 | 1, 6 |
| `terrain.seabed.rubble` | Submerged spalls at the quay and across the bottom | dry 3–4, seabed 3–4 | 6 |

## Reproduction and handoff

Build the scene through the locked shared CMake build on the development pod, then use the [contract commands](../CONTRACT.md) with `--only terrain`. The ordinary scene took 12.385 s to build on that host and contains 6,508,573 unique triangles and 187,271 instances. The isolated test linked the terrain, camera, geometry, calibration and renderer objects from that same build while adjacent modules were in progress. The prepared cache is `build/terrain-r1/final.bin`. Render the named views twice with `--quality preview`, first adding `--clay --exposure -0.85`. Assemble sheets with `build/analyze sheet OUTPUT.png 4 480` in the stated order.

For the bed section only, set `POLIS_DRY_BED=1` on a fresh build of the scene and repeat both passes from the four seabed cameras. The [section inventory](../../out/scratch/terrain-r1/dry.tsv) omits just the sea volume. In the normal clay pass the upper surface is opaque. All wave motion and refractive detail in the colour pass come from the sea shader.

Development passes exposed a high serrated skyline, an artificial cut at field ends, straight margins on the rocky shoulder, a sawtooth wet band and loose chips on vertical rock. The revised relief uses independent scales for each divide, a graded field perimeter, road grooves and swales, irregular tapering bands of outcrop, a finer quay break and a slope test for loose scree. Stone, scrub and water shading was still in development when these sheets were made. Revisit island haze, landfall glitter and ridge contrast with the final materials.

## Round 2 · cuts, exposed beds and loose stone

Start with the fourteen sheets in [clay](../../out/scratch/terrain-r2/clay/), then compare the matching [colour sheets](../../out/scratch/terrain-r2/colour/). The [ordinary inventory](../../out/scratch/terrain-r2/labels.tsv) uses the same 23 labels as round 1. The two tables above give the panel map for every label and the order of the [cameras](../../out/scratch/terrain-r2/views.tsv). Each sheet now contains a single pass. The four panels from left to right are the face, oblique, join and detail views at 560 × 315 each. The three panels in `extra.png` are 600 pixels wide. Each `context.png` has two rows, shots 1, 3, 5 above 6, 7, 8. The numbered shots show terrain alone from the production cameras.

| Review pair | Changes and visible joints |
| --- | --- |
| [Polis clay](../../out/scratch/terrain-r2/clay/polis.png) · [colour](../../out/scratch/terrain-r2/colour/polis.png) | Branching gullies across the ground between surveyed contours. Banks carry loose stone at the sides of the ship cut and along the theatre and market excavations. The level platforms receive the paving, seats, steps and buildings of other modules. |
| [Additional cuts in clay](../../out/scratch/terrain-r2/clay/extra.png) · [colour](../../out/scratch/terrain-r2/colour/extra.png) | Gravel shoulders and shallow drains along the market approach and potters’ stair. The east return of the inset has short ribs under the curtain, east of X 102. They stop before the three surveyed sections at Z −48, −61 and −63. |
| [Spur clay](../../out/scratch/terrain-r2/clay/spur.png) · [colour](../../out/scratch/terrain-r2/colour/spur.png) | Beds along both stair cheeks stop outside the full width of the reservation. The talus includes fallen plates at the foot of the large beds and smaller fragments farther down each fan. |
| [Hills clay](../../out/scratch/terrain-r2/clay/hills.png) · [colour](../../out/scratch/terrain-r2/colour/hills.png) | Shale splits into thin tapered flakes on the lip below the olive terrace. The shale and loose ground stone take their bearing from the supporting triangle. |
| [Terraces clay](../../out/scratch/terrain-r2/clay/terraces.png) · [colour](../../out/scratch/terrain-r2/colour/terraces.png) | Joint wedges run back into the wall above the course below. Look for the exposed tip in the upper right of the detail. Thin spalls surround larger pieces close to the toe. Stone faces share a portion of the surrounding face normals. |
| [Road clay](../../out/scratch/terrain-r2/clay/road.png) · [colour](../../out/scratch/terrain-r2/colour/road.png) | Variable wear, deeper wheel cuts and a broken outside bank. Small grit enters the ruts, with the coarser material concentrated by the drainage channels. Geometry and verge shading use the same centreline. |
| [Ridges clay](../../out/scratch/terrain-r2/clay/ridges.png) · [colour](../../out/scratch/terrain-r2/colour/ridges.png) | Overlapping inclined slabs emerge from a common bed. Slabs toward the end of each run are buried deeper. |
| [Headland clay](../../out/scratch/terrain-r2/clay/headlands.png) · [colour](../../out/scratch/terrain-r2/colour/headlands.png), [west clay](../../out/scratch/terrain-r2/clay/west.png) · [colour](../../out/scratch/terrain-r2/colour/west.png), [east clay](../../out/scratch/terrain-r2/clay/east.png) · [colour](../../out/scratch/terrain-r2/colour/east.png) | Rooted lower shelves, eroded recesses and a fractured upper lip. Beds at the waterline follow each actual shore crossing. The wet mineral band uses surface position. |
| [Dry bed clay](../../out/scratch/terrain-r2/clay/dry.png) · [colour](../../out/scratch/terrain-r2/colour/dry.png), [submerged clay](../../out/scratch/terrain-r2/clay/seabed.png) · [colour](../../out/scratch/terrain-r2/colour/seabed.png) | Rippled sand bars break around scoured hollows. Coarse stones collect near the quay. Groups of finer chips taper away across the berth. Sediment shading crosses triangle boundaries. |
| [Sea clay](../../out/scratch/terrain-r2/clay/sea.png) · [colour](../../out/scratch/terrain-r2/colour/sea.png), [numbered clay](../../out/scratch/terrain-r2/clay/context.png) · [colour](../../out/scratch/terrain-r2/colour/context.png) | Water remains a closed volume. Clay shows its opaque surface. Assess reflection, absorption, wave spacing and the contact with the shore in colour. The wave shader has a separate review. |

The shared release build used `--only terrain`, geometry seed 0x48c2cb56 and the preview settings of round 1. Both passes used 1280 × 720, 8 samples per pixel, two indirect bounces, sampling seed 42, time 0 s and a centred 1/60 s shutter. Clay used −0.85 EV and colour 0 EV. The ordinary scene took 14.625 s to build and contains 7,598,775 unique triangles and 220,227 instances. The inspection caches on the development pod are `build/terrain-r2/final.bin` and `build/terrain-r2/dry.bin`. For the latter, `POLIS_DRY_BED=1` omits just the 12 triangles of the water volume. Compare the [section inventory](../../out/scratch/terrain-r2/dry.tsv) with the ordinary one.

Use the surveyed centreline and [height query](../../src/terrain.hpp) under house pads, roadside objects and footings. The public sites and full stair cores are intentionally bare in these sheets. Check their edges again after placing the buildings and retaining walls, especially the cheek returns, the side of the ship cut and the turn from the agora into the sacred way.

## Round 3 · bearings, shore erosion and the court

Inspect the [clay set](../../out/scratch/terrain-r3/clay/) first and open the matching [colour set](../../out/scratch/terrain-r3/colour/) second. The [terrain inventory](../../out/scratch/terrain-r3/labels.tsv) retains all 23 labels in the first table of uses above. The fourteen earlier sheet names and panel order still apply. The [terrain cameras](../../out/scratch/terrain-r3/views.tsv) include sixteen further inspections. Apart from the five assemblies in the second table below, all sheets show terrain alone. No walls, paving, props or vegetation screen the receiving cuts.

| Added inspections | Reading left to right |
| --- | --- |
| [key clay](../../out/scratch/terrain-r3/clay/key.png) · [colour](../../out/scratch/terrain-r3/colour/key.png) | `terrain-key-face`, `-oblique`, `-heel`, `-toe`. The first pair shows one joint of the dry wall. Follow the upper chip down to the wider packing stone and the bearing across the lower course. The stepped end reveals the short rubble return and the tails of the stones in the bank. The last panel looks across the fallen spalls. |
| [shards clay](../../out/scratch/terrain-r3/clay/shards.png) · [colour](../../out/scratch/terrain-r3/colour/shards.png) | `terrain-shards-face`, `-oblique`, `-join`, `-detail`. Look across the wheel rut, then along the verge. The third view is the foot of the spur. The fourth is the shale at the edge of the olive terrace. |
| [cuts clay](../../out/scratch/terrain-r3/clay/cuts.png) · [colour](../../out/scratch/terrain-r3/colour/cuts.png) | `terrain-cuts-face`, `-oblique`, `-join`, `-detail`. Stage apron, back corner of the market, ship cut and potters’ stair verge. |
| [shelf clay](../../out/scratch/terrain-r3/clay/shelf.png) · [colour](../../out/scratch/terrain-r3/colour/shelf.png) | `terrain-shelf-face`, `-oblique`, `-join`, `-detail`. Low views of the cape, west and east islands and the slip entrance. Check the shallow recesses below the leading lips and the sand between the slips and the dredged basin. |
| [bluff clay](../../out/scratch/terrain-r3/clay/bluff.png) · [colour](../../out/scratch/terrain-r3/colour/bluff.png) | `terrain-headlands-detail` at the full preview size. The right-hand rock turns from sun to shadow. |

The five additional assemblies use `--only terrain,acropolis,temple,sculpture`. See the [combined inventory](../../out/scratch/terrain-r3/combined.tsv) and [combined cameras](../../out/scratch/terrain-r3/combined-views.tsv). The suffixes in each row expand the first camera’s name.

| Assembled inspection | Cameras and joints |
| --- | --- |
| [court clay](../../out/scratch/terrain-r3/clay/court.png) · [colour](../../out/scratch/terrain-r3/colour/court.png) | `terrain-spur-face`, `-oblique`, `-join`, `-crown`. Compare the spur and extra sheets without structures. |
| [circuit clay](../../out/scratch/terrain-r3/clay/circuit.png) · [colour](../../out/scratch/terrain-r3/colour/circuit.png) | `acropolis-circuit-face`, `-oblique`, `-join`, `-detail`. The sloping natural stone under the lowest course continues around the inset. |
| [access clay](../../out/scratch/terrain-r3/clay/access.png) · [colour](../../out/scratch/terrain-r3/colour/access.png) | `acropolis-approach-face`, `acropolis-stair-oblique`, `acropolis-turns-face`, `acropolis-turns-oblique`. Paving at the approach, bedrock at the cheeks and the returning flights. |
| [front clay](../../out/scratch/terrain-r3/clay/front.png) · [colour](../../out/scratch/terrain-r3/colour/front.png) | `acropolis-approach-join`, `acropolis-approach-detail`, `terrain-polis-rise`, `terrain-polis-lane`. Approach paving and the rising profiles in front of the crag. |
| [combined clay](../../out/scratch/terrain-r3/clay/combined.png) · [colour](../../out/scratch/terrain-r3/colour/combined.png) | Shots 1, 3 and 5 above 6, 7 and 8. Compare [bare clay](../../out/scratch/terrain-r3/clay/context.png) and [bare colour](../../out/scratch/terrain-r3/colour/context.png). The other districts remain absent. |

### Geometry and checks

The wall builder cuts matching lower corners in adjacent blocks. Thinner wedges take an asymmetric seat. Deeper pockets accept two pieces with a common taper. At the stepped ends small pieces of rubble close the space between the soil and the facing. Loose spalls sink into the ground. Clusters of grit and clay follow the local triangle, with a second check on the slope at either end to sink or discard a cluster that crosses a drop.

The three inland divides carry inclined beds. Their traces follow the intersection between a folded layer and the actual ground. At the shore the rock envelope carries an offset across a fault and a hollow around the exposed foot. The six adjoining surface patches share smoothed normals. A separate tapered profile makes the small plates of shale. The six ramps continue under the water with scour between the raised edges. The [section inventory](../../out/scratch/terrain-r3/dry.tsv) uses `POLIS_DRY_BED=1` for [dry clay](../../out/scratch/terrain-r3/clay/dry.png) and [dry colour](../../out/scratch/terrain-r3/colour/dry.png). The water is present from the same cameras in [ordinary clay](../../out/scratch/terrain-r3/clay/seabed.png) and [ordinary colour](../../out/scratch/terrain-r3/colour/seabed.png).

The rising grade previously crossed the paving at the elbow of the sacred way. The build checks the turn at 0.25 m intervals against a bed at Y 14.88 m, alongside the earlier supports, slip slopes, berth, return stair and inset checks. The inset rock is trimmed against the sloping clearance plane using the height of each mesh. The terrain height query excludes placed stones.

### Reproduction

The release build on the development pod produced the terrain in 19.349 s with 8,801,727 unique triangles and 318,196 instances. The ordinary, dry and combined caches are `build/terrain-r3/final.bin`, `section.bin` and `combined.bin` respectively. Use `--quality preview --spp 12` for both passes, adding `--clay --exposure -0.66` for the first pass only. Each source camera is 1280 × 720 with two indirect bounces, sampling seed 42, time 0 s and a centred 1/60 s shutter. The terrain seed remains 0x48c2cb56. Assemble four panels at 560 pixels each with `build/analyze sheet`. Use three columns for `extra` at 600 pixels each and for the two numbered sheets at 560 pixels each.

## Round 4 · the south recess, working streets and exposed rock

Open the [clay sheets](../../out/scratch/terrain-r4/clay/) before the [matched colour sheets](../../out/scratch/terrain-r4/colour/). The [inventory](../../out/scratch/terrain-r4/labels.tsv) includes all 23 terrain labels. The first inspection table of uses and the Round 3 sheet names still apply, with additions and one panel change listed below. The [bare cameras](../../out/scratch/terrain-r4/views.tsv) and [assembled cameras](../../out/scratch/terrain-r4/combined-views.tsv) give the actual poses. Compare the numbered frames with [targets 1, 3, 5 and 7](../../out/scratch/terrain-r4/targets-a.png) and [targets 2, 4, 6 and 8](../../out/scratch/terrain-r4/targets-b.png).

### Site and slope inspections

The repeated four-panel order for each `terrain-<name>` is `face`, `oblique`, `join`, `detail`. All labels in the following table carry the prefix `terrain.`.

| Subject | Frames to inspect | Visible change |
| --- | --- | --- |
| `ridges`, `ridges.beds` | `ridges`, `gulch` | The channels fork uphill while their banks widen towards the plain. Slab ends step down from the divides. Inspect the drainage beneath the exposed bedding in the last two views. |
| `hills`, `hills.lenses`, `hills.shale` | `hills`, `shards` 4, `drift` | Angled splinters extend beyond the tilted outcrops. The last three drift views follow overlapping flakes down the olive slope. The first shows their position above the city at sunset. |
| `terraces.wall`, `terraces.coping`, `terraces.pinning`, `terraces.talus`, `road.gravel` | `terraces`, `key`, `road`, `shards` 1–2 | Inspect worn banks under the caps, the toe of the wall and the transition from wheel grooves to open land. |
| `headlands`, `headlands.beds`, `west-island`, `west-island.beds`, `east-island`, `east-island.beds` | `headlands`, `bluff`, `west`, `east`, `shelf` | The fractured lips at the cape and the two islands have high and low beds, skew joints and irregular undercuts at water level. |
| `seabed`, `seabed.rubble`, `sea` | `seabed`, `dry`, `shoal`, `dry-shoal`, `sea`, `shelf` 4 | Streaks of ochre stone and shell fragments lie between the darker rocks in the eastern berth. [Dry inventory](../../out/scratch/terrain-r4/dry.tsv) and both dry sheets use `POLIS_DRY_BED=1` to remove only the water. Sea shading is a separate pass of work. |
| `polis` | `polis`, `cuts`, `extra` 1–2, `works-bed` | The `terrain-works` quartet follows both sides of the ship sheds, then the landing south of the potters’ steps. The bare sections show the rut, drainage and loose grit between reserved building pads. |
| `spur`, `spur.beds`, `spur.talus` | `spur`, `extra` 3, `shards` 3, `shoulder-bed` | The `terrain-shoulder` quartet follows tilted blocks below the east return, the corner and the market sightline. The slot for the returns of the stair is bare until the acropolis module fills it. |

The [assembled inventory](../../out/scratch/terrain-r4/combined.tsv) covers `--only terrain,walls,acropolis,temple,sculpture,theatre,agora,harbour,houses,potters,cloth,vegetation,understory`. The set excludes people, vessels, market stalls and effects. Numbered contexts `context` and `combined` show shots 1, 3 and 5 above 6, 7 and 8. The first provides bare foundations and the second shows the built city. For the remaining assemblies use these camera orders.

| Assembled sheets | Reading left to right |
| --- | --- |
| `homes` | `terrain-homes` quartet. Follow the space between the stair, crag and upper courtyard. The final camera repeats the washing-line view of plot 175. |
| `works`, `shoulder` | Same cameras as `works-bed` and `shoulder-bed`. Check the shed walls, potters’ stair and east curtain. `terrain-shoulder-detail` looks towards the temple from the eye of shot 3 at a 9.1° vertical angle of view. |
| `ascent` | `terrain-ascent` quartet, two rows. The view from the lower stair leads to the side of the returning flights. The lower pair shows the rock at the east corner and the joint beneath the temple parapet. |
| `court`, `circuit`, `access`, `front` | Use the Round 3 camera order. The final two `front` panels now use `houses-ramp-face` and `houses-ramp-oblique` to show the gate bearings. |
| `crops` | `terrain-drift-face`, `terrain-terraces-face`, `terrain-road-oblique`, `terrain-hills-face`. Check the terraces and the gate road within the planting. |

### Survey and reproduction

The south court and rock share `summitRecess` at Z −69.25 m, 6.25 m farther inland. The occupied strip at Z −71 m retains a bed at Y 83.88 m. The [survey](../../tests/terrain.cpp) checks the recessed strip and the lower elbow every 0.125 m and the outer court supports every 0.25 m. It intersects actual triangles along the segment from (−10, 16.65, 81.5) to (85, 90, −80). It also checks headroom at the published stair points. The [results](../../out/scratch/terrain-r4/clearance.txt) include the actual highest rock vertex. A rotated mesh’s bounding box can extend above this vertex.

Rock placement now projects the bounds of each irregular mesh into world space before reserving clearance for houses and routes. The survey tests those bounds against the 53 housing strips, published footprints, anchors, path widths, washing lines and stair reservation. It checks that the bare grade does not rise through the specified seats. These are static geometric checks of the terrain, court, dwellings and potteries. The camera inside plot 175 also shows the actual hanging cloth at time zero. It does not test the sweep of moving laundry.

Run the survey on the development pod from the project root.

```sh
ops/remote --noslot '
set -e
mkdir -p build/terrain-r4
flock build/build.lock cmake --build build -j10
d=build/CMakeFiles/render.dir/src
flock build/build.lock c++ -O2 -Wall -Wextra -std=c++20 -Isrc tests/terrain.cpp \
  $d/world.cpp.o $d/calibration.cpp.o \
  $d/world/{terrain,houses,potters,acropolis,props,architecture,geom}.cpp.o \
  build/libpipeline.a build/libscene.a -o build/terrain-r4/test
POLIS_HOUSES_BED=1 ./build/terrain-r4/test 2>build/terrain-r4/town.txt
grep -E "Houses |^plot 175" build/terrain-r4/town.txt
'
```

The terrain build took 21.933 s for 9,813,231 unique triangles and 344,863 placements. The ordinary, dry and assembled caches are `build/terrain-r4/final.bin`, `section.bin` and `town.bin`. Each source view is 1280 × 720 with `--quality preview --spp 12`, two indirect bounces, terrain seed 0x48c2cb56, sampling seed 42, time 0 s and a centred 1/60 s shutter. Clay uses `--clay --exposure -0.70`. Colour uses the camera lighting at zero exposure compensation. Assemble sheets as in Round 3 except `ascent`, two columns at 1008 pixels each, and `bluff`, a single full-size view.

The assembled terrain entries match the bare inventory exactly. The dry inventory differs by one water placement. For the external review, look closely at the narrow strip of prepared ground under the parapet in `ascent` 4, broken shadows in the steepest channels in `gulch` 4 and the bright line pattern over the dark ballast in `shoal` 3–4.

## Round 5 · Western headland, cliff beds and the berth

Review [clay](../../out/scratch/terrain-r5/clay/) first, followed by the same filenames in [colour](../../out/scratch/terrain-r5/colour/). The [bare inventory](../../out/scratch/terrain-r5/labels.tsv) and [camera list](../../out/scratch/terrain-r5/views.tsv) cover the first table. Compare the full town using the [combined inventory](../../out/scratch/terrain-r5/combined.tsv) and [combined camera list](../../out/scratch/terrain-r5/combined-views.tsv). The two sets use identical terrain. Compare `combined` with the eight [numbered targets](../../refs/).

### Panel map

In each directory `name` means `name.png`. Four-panel rows use cameras `terrain-name-face`, `terrain-name-oblique`, `terrain-name-join`, `terrain-name-detail` in that order. `key` ends in `-heel` and `-toe`. `bluff` is the full `terrain-headlands-detail` frame. The [sectional inventory](../../out/scratch/terrain-r5/dry.tsv) uses `POLIS_DRY_BED=1`. Both `dry-` sheets repeat the cameras named after that prefix, with the single water volume removed. `places` and `combined` show the numbered views 1–8 at time zero, read across the rows.

| Exact label | Sheets and panels | Form and contact | Context |
| --- | --- | --- | --- |
| `terrain.ridges` | `ridges` 1–4, `gulch` 1–2 | Front scar, recessed middle saddle and higher watershed behind the valley | 1, 8 |
| `terrain.ridges.beds` | `ridges` 2–4, `gulch` 1, 3–4 | Remnant slabs emerge from the flanks where drainage intersects an inclined layer | 1 |
| `terrain.hills` | `hills` 1–4, `road` 1 | Approach through the pass, pine shoulder and upper olive seat | 1, 7 |
| `terrain.hills.lenses` | `hills` 2–4, `road` 1–2 | Buried basal ledge, oblique fractures and fragments towards the drains | 7 |
| `terrain.hills.shale` | `drift` 1–4, `shards` 4 | Flakes and tilted broken leaves on the slope below the olive | 7 |
| `terrain.headlands` | `cape` 1–4, `headlands` 1–2 | Mainland connection, western passage and successive folds behind the ship | 4, 5, 6, 7 |
| `terrain.headlands.beds` | `bluff`, `headlands` 1–4, `shelf` 1 | Exposed nose, erosion channel and the two rock beds separated by it | 6, 7 |
| `terrain.west-island` | `west` 1–4, `cape` 1 | Inclined scarp tapers to an eastern tail, separated from the mainland | Beyond the right edge of 7 |
| `terrain.west-island.beds` | `west` 3–4, `shelf` 2 | Deeply cut ledge with the lower fragments resting in the bay | Beyond the right edge of 7 |
| `terrain.east-island` | `east` 1–4 | Unequal paired ridges, saddle and long inlets on the opposite slope | 4, 5, 7 |
| `terrain.east-island.beds` | `east` 3–4, `shelf` 3 | Lower shell limestone bench and dipping lip under the weathered top | 4, 7 |
| `terrain.seabed` | `dry-seabed` 1–4, `dry-shoal` 1–2, `seabed` 1–4 | Cross-bars thin out in the dredged channel and near the quay | 6 |
| `terrain.seabed.rubble` | `dry-seabed` 3–4, `dry-shoal` 3–4, `shoal` 3–4 | Quay spalls, pale shell fragments and planes of mineral rubble under the surface | 6 |
| `terrain.sea` | `shoal` 1–4, `shelf` 1–4 | Existing water at the berth, coast and slips. Wave work is separate | 4, 5, 6, 7 |
| `terrain.polis` | `places` 1, 3–6, 8, `slopes` 3 | Exposed pads, occupied quays and slip approach | 1, 3, 4, 5, 8 |
| `terrain.spur` | `spur` 1–3, `ascent` 1–4, `shoulder` 1–4 | Return stair bed and the southern recess through the upper shoulder | 1, 3 |
| `terrain.spur.beds` | `spur` 1–4, `shoulder` 1–3, `ascent` 2–4, `bearing` 1–4 | Joint planes cross several successive buttresses. Recessive layers leave a lip on the heavier beds | 1, 3 |
| `terrain.spur.talus` | `fan` 1–4, `shards` 3 | Fallen blocks, lateral gravel and a taper of fines onto open grade | 1, 3 |
| `terrain.terraces.wall` | `terraces` 1–4, `caps` 1, 3 | The battered fieldstone wall carries the backfill and capping course | 1, 7 |
| `terrain.terraces.coping` | `caps` 1–4, `terraces` 2–3 | Varying joints, tipped crowns, projecting toes and longer buried tails | 1, 7 |
| `terrain.terraces.pinning` | `key` 1–3, `terraces` 4 | Wedges and packing below the capping course | 7 |
| `terrain.terraces.talus` | `key` 4, `terraces` 3–4 | Loose fragments at the toe | 7 |
| `terrain.road.gravel` | `road` 2–4, `shards` 1–2 | Wheel grooves, verge debris and passage between outcrops | 1, 7 |

### Assembled checks

| Sheet | Camera order across rows | Check |
| --- | --- | --- |
| `combined` | 1 to 8 | Landfall silhouette, temple, curtain, street, theatre, cape behind the merchantman, pine and blue-hour shore |
| `bearing` | `terrain-ascent` quartet | Built flights and parapet over the bare beds in `ascent` |
| `lip` | `terrain-lip` quartet from the combined camera list | East island across the water and from below the lip, west island toe, mainland waterline |
| `checks` | `terrain-shoulder-detail`, `terrain-homes-detail`, `terrain-terraces-face`, `terrain-road-oblique` | View through the market awnings, occupied court of plot 175, planting above wall caps and road clearance |
| `slopes` | `terrain-hills-face`, `terrain-drift-face`, `terrain-polis-join`, `terrain-spur-face` | Vegetated shoulder, higher olive seat, slips in use and occupied slope |
| `timing` | `terrain-film-1296`, `terrain-film-1583` | Individual still checks at 43.2 s and 52.7666667 s with the moving lens at the two ends of the reverse |

### Site survey and reproduction

The extension behind the merchant hull belongs to the mainland. Two adjoining ridges, centred near X −911 m and −1,578 m at their tips, continue the western shoulder. The coast turns back before Z 1,376 m. The offshore islands remain centred near (−760, 1,700) and (470, 2,350). The [survey](../../tests/terrain.cpp) sampled a 4 m grid across the western passage from Z 1,376 to 1,460 m and found a minimum depth of 14.24 m there. The grid describes a strip across the gap. It is not a hydrographic chart.

Run the Round 4 survey command with directory `build/terrain-r5`. The [results](../../out/scratch/terrain-r5/clearance.txt) include the published residential and court contacts, the 3.2 m road envelope, pine root, revised eye and market ray. The road check uses transformed bounds at 0.125 m intervals along X and excludes the gravel within the track. The pine seat is at Y 60.3821 m. The revised eye sits 7.2524 m above bare grade. The physical olive seat at Y 123.3 m is behind this camera. The ground at the temple still meets the inset at Z −69.25 m.

The development pod built `--only terrain` with 10,294,093 unique triangles and 427,408 placements. The dry pass removed one placement of 12 triangles. The mesh generator seed is 0x48c2cb56. All views use `--quality preview --spp 12` at 1280 × 720, two indirect bounces, sampling seed 42 and a centred 1/60 s shutter. Time is 0 s except the two `timing` stills. Render `--clay --exposure -.68` first. The colour pass uses the same lighting numbers at zero compensation. Each assembled sheet reads across two columns. Use `build/analyze sheet` with 584 pixels per view for bare ground and 620 for the dry section. The assembled widths per view are 760 for `combined`, 864 for `bearing`, 731 for `lip`, 718 for `checks`, 672 for `slopes` and 944 for `timing`. The assembled build includes every registered module with `POLIS_BOTANY=1` for the planting log.

The full city at 14:46 UTC on 16 December built in 59.49 s with 37,702,038 unique triangles, 1,688,307 placements and 84 lamps. All 23 terrain inventory entries matched the bare build. The main assembled batch of 24 cameras took 42.94 s in clay and 42.04 s in colour on the development pod. The two timed camera checks used separate scene updates.

In `combined` 6 the lower ochre shoulder and higher blue ridge lie behind the shrouds. In 7 the high part of the island stays open, while fine pine tips overlap the low right end. The temple columns remain visible above the wall in `checks` 1. Inspect the narrow level bed directly under the parapet in `bearing` 4 and the smoother rock behind the shell beds in `lip` 1–2. The light patterns in `shoal` change the apparent edges of the rubble. Use `dry-shoal` to see the actual extent of the chips.

## Round 6 · Cut banks, fieldstone and wheel tracks

Read the [clay sheets](../../out/scratch/terrain-r6/clay/) before opening the [colour sheets](../../out/scratch/terrain-r6/colour/). Each pair shows the same geometry, camera and time. See the [terrain inventory](../../out/scratch/terrain-r6/labels.tsv) and [camera list](../../out/scratch/terrain-r6/views.tsv). Round 5 covers the coasts, spur, sea and other land outside this review.

### Ground and structures

The inspection rows use four 600 px panels. For `name.png`, read `terrain-name-face`, `terrain-name-oblique`, `terrain-name-join`, `terrain-name-detail` left to right. The last two views of `key` are `terrain-key-heel` and `terrain-key-toe`. The retaining beds, coping and visible packing all come from the actual wall above the western olive plots.

| Inventory label | Panels | Construction and contact | City view |
| --- | --- | --- | --- |
| `terrain.polis` | `polis` 1–4, `cuts` 1–4, `banks` 1–4, `works` 1–4 | Forecourt under stage, cut behind the west stoa, shed approach and workshop lane. In `banks` the first three look directly into the exposed beds and the last across the gravel track. | 1, 3, 4, 5, 7, 8 |
| `terrain.hills.shale` | `drift` 1–4, `flake` 1–4, `shards` 4 | Cleavage planes below the high olive seat. Look under the edge of the same broken plate in `flake` 2–4. | Upper slope behind 7 |
| `terrain.terraces.pinning` | `key` 1–3, `shims` 1–4, `terraces` 4 | Five broken corner profiles. The two largest openings take a separate upper leaf. `key` 3 looks from the return into the short packing behind the wall. | 7 |
| `terrain.terraces.talus` | `key` 4, `toe` 1–4, `margin` 1–4, `terraces` 3–4 | Washed clay and graded chips below the open joints. Broken layers project from the soil at the unfinished ends of the fields. | 7 |
| `terrain.road.gravel` | `road` 1–4, `shards` 1–2, `rut` 1–4 | Heavy deposits in the verge and finer grit at the edges of the wheel grooves. | 1, 7 |
| `terrain.hills` | `margin` 1–4, `road` 1–4, `drift` 1 | Turn at end of field, natural slope, road and supporting earth below shale. | 1, 7 |
| `terrain.terraces.wall` | `terraces` 1–4, `shims` 1–4 | Adjacent blocks share the profile of each pin. The long sides continue into the backfill. | 7 |
| `terrain.terraces.coping` | `caps` 1–4, `terraces` 2–3 | Capstones bear on the upper course with an overhang toward the lower field. | 7 |

`shards` 3 retains the previous spur talus camera for comparison. `cuts` 4 shows the reserved stair bed. The potters supply the built surface there. The flat sand pad at the market is reserved for the agora builder. Uniform excavations beneath occupied plots intentionally follow the housing survey.

### Survey

The [base sample](../../out/scratch/terrain-r6/base.txt) and [revised survey](../../out/scratch/terrain-r6/clearance.txt) used [tests/terrain.cpp](../../tests/terrain.cpp) and the Round 4 command with directory `build/terrain-r6`. A half-metre grid across X −940…218, Z −258…152 gives 1,902,257 samples of the actual terrain triangles. Its digest of the float values remained `3b1fd38be7c2dc35`. The 64 field rows and one road, with 6,299 points in total, retained digest `3d98d519eee1c863` including the path widths. The survey tests the bare support heights separately from individual stone placements. It checked 75,038 urban stone bounds, all 53 residential strips, 1,243 anchors, 1,620 route segments and 431 points of the sacred way. The market pad, temple sightline and road envelope remained clear. The pine seat at Y 60.3821 m and the 7.2524 m clearance under the hillside eye match the earlier survey.

### Complete assembly

See the [assembly inventory](../../out/scratch/terrain-r6/combined.tsv) and [assembly camera list](../../out/scratch/terrain-r6/combined-views.tsv). Read across the rows in two columns.

| Sheet | Cameras in order | Contacts |
| --- | --- | --- |
| `combined` | 1, 3, 4, 5, 7, 8 | Inhabited slopes, awnings, potters’ lane, occupied theatre, hillside pine and evening view |
| `checks` | `terrain-shoulder-detail`, `terrain-homes-detail`, `terrain-polis-detail`, `terrain-works-join` | Temple above the parapet, plot 175, seating above the theatre cut, steps through the potters’ bank |
| `planting` | `vegetation-column-face`, `vegetation-column-oblique`, `terrain-margin-join`, `terrain-margin-detail` | Compare with `margin` in the same order. The straight excavations on the right of panels 1–2 lie under the residential plots behind the curtain wall. |
| `farming` | `terrain-terraces-face`, `terrain-terraces-detail`, `terrain-road-oblique`, `terrain-road-detail` | Planted fields, near wall and packing, road with the verge planted, near wheel groove |
| `return` | `terrain-return-face`, `terrain-return-oblique`, `terrain-return-join`, `terrain-return-detail` | Oblique and high angles into the packing partially hidden by the rock in `key` 3 |
| `bowl` | `terrain-film-1296` | Individual still at 43.2 s. Check the north cypresses against the lit seating at the cut. |

### Build and repeatable checks

The development pod generated the terrain with seed `0x48c2cb56`. The `--only terrain` cache contains 10,821,689 unique triangles and 544,599 placements. All 23 terrain inventory rows matched the corresponding rows of the complete build. The latter used every registered module and `POLIS_BOTANY=1` for the planting log. Its 42,917,930 unique triangles, 1,868,237 placements and 84 lamps built in 76.54 s. The final combined cache is `build/terrain-r6/city.bin` on dev. Both passes used the frozen renderer `build/terrain-r6/orbit` with `--quality preview --spp 12`, 1280 × 720, seed 42, two indirect bounces and a centred 1/60 s shutter. Time is 0 s except `bowl`. Use `--clay --exposure -.68` first and then the normal materials and camera lighting at zero compensation. `build/analyze sheet` uses 776 px per view for `combined`, 676 for the other assembled sheets and 600 for the isolated terrain. `bowl` is the entire 1280 px still.

The support probe checks upward gaps. A second ray from 3 m above each trunk detects rocks covering the rootstock. The [first pass](../../out/scratch/terrain-r6/roots-before.txt) found four centres covered by more than 27 cm. Reopening planting pockets on the grades beside the theatre, west stoa and terraces removed 488 rock or gravel placements. The [revised probe](../../out/scratch/terrain-r6/roots.txt) found a maximum rise of 1.61 cm. Those rays sample the centre of the trunk against the revised rock families and the urban surface. They do not test the entire spread of roots. The [support](../../out/scratch/terrain-r6/trees.txt) and [court tests](../../out/scratch/terrain-r6/courts.txt) cover 1,915 tree bases and 30 courts. Three trees on coastal tiles carry the `terrain.seabed` label at positive elevation above the tide.

The [full lens clearance test](../../out/scratch/terrain-r6/cameras.txt) used the first assembly before removing those stones. For the final assembly, [visibility](../../out/scratch/terrain-r6/visibility.txt) counts the first mesh on 224 × 126 centre rays. In view 3, 51 hit temple geometry. In 4, 91 hit sailcloth. In 7, 171 hit the east island and 315 hit theatre benches. At frame 1296 the benches and orchestra receive 1,370 and 510 hits respectively. The counts measure unobstructed geometry at mid-shutter. Use the rendered stills to judge light, motion and the apparent outlines.

After the standalone survey build above, use the following commands against a fresh full scene.

```sh
ops/remote --noslot '
set -e
u=build/terrain-r6
./$u/test --roots $u/city.bin
./$u/test --views $u/city.bin
for item in foot court
do
    flock build/build.lock c++ -O3 -std=c++20 -Isrc tests/vegetation_$item.cpp build/libscene.a -o $u/plant-$item
    ./$u/plant-$item $u/city.bin
done
./build/director_check $u/city.bin
'
```

## Round 7 · The stair and the seaward faces

Review the [clay](../../out/scratch/terrain-r7/clay/) before the matching [colour](../../out/scratch/terrain-r7/colour/). Each PNG has four panels, read left to right and then down. References 1, 3 and 8 show the spur. Reference 6 looks across the bay. References 4, 5 and 7 look back out towards the islands. This round covers those cliffs, the cut seats beside the turns and the shore interface. The sea shader, ship channels, road, fields and market surface retain their previous construction.

### Evidence map

The [full inventory](../../out/scratch/terrain-r7/labels.tsv) and [cameras](../../out/scratch/terrain-r7/views.tsv) cover the assembled sheets. The [land inventory](../../out/scratch/terrain-r7/land.tsv) and [land cameras](../../out/scratch/terrain-r7/land-views.tsv) cover the single-module inspections. Prefix the labels below with `terrain.`. For a sheet named after a terrain subject, use `terrain-<sheet>-face`, `-oblique`, `-join`, `-detail` in order. The other cameras are listed below.

| Label or contact | Panels | What to inspect |
| --- | --- | --- |
| spur | cleared C–D, rebate A–D, ascent D | Steps in the exposed bed below the returns and the lower shelf at the inset. |
| spur.beds | shoulder A–D, cleared A–B, ascent A–C, rock A–D | Projecting noses, inclined joints, exposed heels and the market opening. Check the same ledges with and without shrubs. |
| spur.talus | ramp A–B, ascent A, join A–B | Edges of the debris pockets against the ascent. The round 5 fan views cover the apron at the foot. |
| headlands | cape A–D, headlands A–B, combined C | Channel between the western point and the first island. Two shoulders behind the yard and deck in 6. |
| headlands.beds | cape C–D, headlands A–D, shelf A, lip D | Breaks through the higher ground, angled ledges in the cove and fragments below the lip. |
| west-island | west A–D, lee A–B, lookout C | Unequal profiles of the high northern cliff and lower tail. Check the channel in cape A. |
| west-island.beds | west C–D, shelf B, lee A–C, lip C | The narrow northern face carries dipping outcrops down through the water. Broken benches on the southern slope. |
| east-island | east A–C, lookout A–C, timing D | Two summits, saddle, channels between the high ribs and the flank seen beyond the orchestra. |
| east-island.beds | east B–D, shelf C, lee D, lip A–B | Warmer stone, lower dip and a thicker heel under the projecting ledges. |
| Land and water | lip A–D, lee A–D, dry-lip A–D, dry-lee A–D | The same rocks and cameras across the tide, down to the sand on the sheltered side. Shelf D is the separate slip entrance as a control. |
| Stair contact | ramp C–D, join B–D, return A–D, rebate A–D, timing A–B | Compare the outer ashlar, rebates and natural rock with the inner curb at the landing. |
| Root and lens contact | shoulder C–D, lookout C–D, timing C–D | The low olive below the inset and the western branch in 7. Check both islands and the rear rim. |

| Sheet | Camera order or selection |
| --- | --- |
| cape, headlands, west, east, shelf, lip, lee | Standard groups on `--only terrain` |
| dry-lip, dry-lee | Same lip and lee groups on `POLIS_DRY_BED=1` with [section inventory](../../out/scratch/terrain-r7/dry.tsv) and [section views](../../out/scratch/terrain-r7/dry-views.tsv) |
| cleared | `terrain-shoulder-face`, `terrain-shoulder-join`, `terrain-rebate-face`, `terrain-rebate-join` on terrain alone |
| return | `acropolis-cut`, `acropolis-seats`, `acropolis-crevice`, `acropolis-toe` on [acropolis alone](../../out/scratch/terrain-r7/court.tsv) with [its cameras](../../out/scratch/terrain-r7/court-views.tsv) |
| shoulder, ascent, rebate | Standard groups on the complete assembly |
| rock | `acropolis-oblique`, `acropolis-market`, `acropolis-beds`, `acropolis-cut` |
| ramp | `acropolis-turns-face`, `acropolis-turns-oblique`, `acropolis-splay`, `acropolis-seats` |
| join | `acropolis-stair-face`, `acropolis-gutters-oblique`, `acropolis-crevice`, `acropolis-toe` |
| combined | 1, 3, 6, 8 |
| lookout | 4, 5, 7, `vegetation-scree` |
| timing | `acropolis-film-1008` at 33.6 s, `acropolis-film-1038` at 34.6 s, `terrain-film-1296` at 43.2 s, `terrain-film-1583` at 52.766667 s |

### Changes and verification

The limestone now breaks along oblique joints through a dipping bed. The remnant nearest a split loses projection as its thickness falls. Earlier trial views showed an almost horizontal blade below the court and a pale projecting end on the opposite flank. Compare cleared A–B with the occupied shoulder A and C. The cut beside the stair has a seat at each change in return height. A rebate leaves the course ends exposed. The supporting earth steps inside the stair remain at the surveyed levels. At the coast, grooves branch higher up each island. Cross sections inland from deep water locate the rock on the steep face even where its horizontal reach is small. Shorter exposed beds and fallen stone continue below the wash. The seeds of the dredged floor and shoal are fixed separately to preserve the previous rock distribution beneath the ships.

The [site survey](../../out/scratch/terrain-r7/clearance.txt) found zero overlaps with the main stair, house strips, anchors and routes in 72,453 urban stone bounds. It checked 431 sacred-way points. The highest actual rock vertex is at 83.8546 m. The inventory uses conservative transformed boxes. The full agricultural path digest remains `3d98d519eee1c863`. The area digest changes to `01b45384d6bbc810` with the exterior bench cuts. Olive grades measured 100.2796 m to the west and 69.5155 m at the inset. The sampled western passage has at least 14.2443 m depth on the 4 m grid.

The [outcrop test](../../out/scratch/terrain-r7/beds.txt) sampled 172,784 placements across the four bed groups. It found an interior point below ground on 170,324 and a shared interior point with a supported neighbour on the remaining 2,460. None had a shortest placement axis below 10.2 percent of the longest. The check assumes a closed stone centred on an interior origin. It samples connections and axis lengths. Local bevels, the width of individual contacts and apparent projections still require a visual check. The western cliff is in deep shade in lee A. The nearest broken edges in shelf A show some facets. On the east return a smoother strip remains near the planted pocket in rebate C.

The [stair and market test](../../out/scratch/terrain-r7/access.txt) found all 1,200 vertical samples within 14 mm of their treads. All 3,024 fixed-eye rays to Y = 90…95 at the temple cleared during frames 576–719. In return B–D the projecting inside stones survive removal of all terrain. Those are part of the acropolis assembly and warrant a separate curb review. The [theatre check](../../out/scratch/terrain-r7/sight.txt) hit the revetment on all 9,747 rays over frames 1296–1314, with a largest registration error of 0.173 px. On the [224 × 126 first-hit grid](../../out/scratch/terrain-r7/visibility.txt) 56 rays reached the temple in 3 and 1,508 hit the headlands in 6. In 7, 183 hit the eastern island, 59 the western island and 288 the new olive. The [foot probe](../../out/scratch/terrain-r7/foot.txt) found support for all 1,950 trees. The [previous ground-contact test](../../out/scratch/terrain-r7/roots.txt) found one unrelated tree near the west stoa with 23.15 cm of existing stone above its origin at (−64.41,17.4889,42.8).

### Reproduction

The dev build used the shared release lock and copied `build/render` to `build/terrain-r7/orbit`. The terrain seed remains `0x48c2cb56`. Bare terrain had 10,991,179 unique triangles in 623,312 placements. Its 23 labels match the assembled terrain. The dry selection omits the 12 triangles of the water volume for inspection. The complete city built in 128.671 s with 53,579,560 unique triangles, 2,043,875 placements and 84 lamps. It used `POLIS_BOTANY=1` for the log. Use `--quality preview --spp 10` at 1280 × 720, two indirect bounces, seed 42 and the centred 1/60 s shutter. Time is zero except on timing. Render `--clay --exposure -.72` first, then colour at zero compensation, batching the matching cameras by selection and time. Assemble the full images with `build/analyze sheet`, four columns at 514 px each on terrain and its dry sections, 448 px each for cleared and return, 548 px on the assembled views. Timing uses two columns at 588 px each.

Repeat the standalone terrain probe from round 4 under `build/terrain-r7` with the current test file. Run `test --beds` on a fresh terrain-only cache, then `test --views`, `test --roots`, `build/sight_check`, `build/acropolis_check` and the vegetation foot test from round 6 on the same full city cache. The retained city cache on dev is `build/terrain-r7/city.bin`.

## Round 8 · The upper bank, dry wall and wagon road

Inspect the [clay sheets](../../out/scratch/terrain-r8/clay/) before [colour](../../out/scratch/terrain-r8/colour/). A–D read left to right, then down on motion. Crop has two views. Compare **before-bank**, **before-stoa**, **before-face** and **before-edge** with their occupied counterparts. “Before” shows the same completed terrain with the other 18 modules absent. Use [the bare inventory](../../out/scratch/terrain-r8/land.tsv) with [its registered cameras](../../out/scratch/terrain-r8/land-views.tsv), then [the full inventory](../../out/scratch/terrain-r8/labels.tsv) with [full cameras](../../out/scratch/terrain-r8/views.tsv). Standard groups use `terrain-NAME-face`, `-oblique`, `-join`, `-detail` in order. The [additional poses](../../out/scratch/terrain-r8/grades.in) replace three cameras hidden inside later buildings. The unused wall pose caught leaves in front of the lens.

| Sheets | Label and connections | Cameras |
| --- | --- | --- |
| before-bank, bank | `terrain.polis` under `theatre.revetment`, rise above the road, planted sockets between rock ribs and packed earth | Standard bank |
| before-stoa, stoa | `terrain.polis` and root at X −64.41, Z 42.8 beside the stoa | Standard stoa |
| before-face, face | `terrain.polis` grades, theatre seat, cut between houses and stoa, north corner | terrain-polis-face, terrain-polis-detail, look, rear |
| before-edge, edge | `terrain.polis` boundaries at both shed tracks, the stage wall and the foot of the potter's stair | terrain-works-face, terrain-works-oblique, terrain-cuts-face, road |
| gate | `terrain.polis` under the approaches of `houses.gateway` at both outer entrances | houses-ramp-face, houses-ramp-oblique, houses-bank-face, houses-bank-oblique |
| return | `terrain.terraces.pinning` stepped end, crossing headers, adjacent `terrain.terraces.wall` and buried toe | Standard return |
| shims | `terrain.terraces.pinning` individual chocks under broken corners, single and paired | Standard shims |
| caps | `terrain.terraces.coping` upper faces, projections, corners and overlaps above `terrain.terraces.wall` | Standard caps |
| toe | `terrain.terraces.talus` against the first wall course, spall and smaller fractions | Standard toe |
| fields | Occupied hillside plots, wall, packing, talus, coping and outcrop beyond the cropped bed | terrain-terraces-face, terrain-return-face, terrain-terraces-detail, terrain-margin-detail |
| flake, crop | `terrain.hills.shale` above and among the weeds, exposed dip and lips | Standard flake, then terrain-shards-detail and terrain-hills-detail |
| rut, way | `terrain.road.gravel` on the wheel lines, spoil against the bank, cart road in use | Standard rut, then terrain-road-face, terrain-road-oblique, terrain-shards-face and terrain-shards-oblique |
| still, motion | Theatre silhouette, exposed wall, market sightline and sunset grades | 1, 3, 5, 7 then [frames](../../out/scratch/terrain-r8/times.in) 1296, 1314, 1482 and 1512 |

### Contact checks

Along the bank a separate compacted layer reaches out from under the tailings. It follows the surveyed soil as far as the paved street and branches between the tree sockets. The [centre test](../../out/scratch/terrain-r8/roots.txt) samples the revised labels over every trunk and fails above 25 mm. It reported 16.0 mm maximum rise across 1,970 trees. The previously buried stoa tree now meets grade within 0.01 mm. At 27 theatre trees in the area the measured differences were within 0.02 mm. The [foot test](../../out/scratch/terrain-r8/vegetation_foot.txt) found support under all 1,970 trees. These checks sample centres. The exposed flares in stoa C–D and the cypress behind bank D also need a visual check.

The [parcel survey](../../out/scratch/terrain-r8/clearance.txt) retains the ground and planting digests `01b45384d6bbc810` and `3d98d519eee1c863`. It checked 92,775 urban stone bounds against 53 residential strips, 1,263 anchors and 1,620 segments with no overlaps. The bench and street are still necessary in the square gaps in before-edge A–B. Compare the house ends in edge A–B. The outer gate shows a wider transition of soil, grit and buried flakes beneath the house builder's rubble. A straight edge at the first flags remains. The [stair test](../../out/scratch/terrain-r8/acropolis_check.txt) reported no misses at 1,680 tread samples, 720 channels and 1,293 probes of the turns and doorway, and no blocked market rays in 3,024. The [theatre test](../../out/scratch/terrain-r8/sight_check.txt) hit the parapet first on all 9,747 rays, maximum displacement 0.173 px. The [visibility grid](../../out/scratch/terrain-r8/views.txt) returned 1,373 bench hits at 1296 and 618 at 1512, 56 temple hits in 3 and 91 on canvas in 4. Compare still A, C and D with [1](../../out/scratch/assembly60/pair-1.png), [5](../../out/scratch/assembly60/pair-5.png) and [7](../../out/scratch/assembly60/pair-7.png), then motion with [the earlier reverse](../../out/scratch/rough/animatic-3.png). The pale seating still stands out at sunset. The rear bank and dark foliage now meet the wall across most of its sweep.

At the end of the wall shorter lifts turn into the slope with crossed stones and backing below the stepped end. Compare return B–D with [the earlier heel](../../out/scratch/terrain-r6/clay/return.png). The earlier projecting triangular blades are absent in these views. The [coping test](../../out/scratch/terrain-r8/bearing.txt) casts through the flat underside at five stations across each slab, four depths per station. All 6,196 overlap the top wall course at three or more stations. At the least embedded slab the deepest of the sampled contacts measures 25.6 mm. This test measures bearing on the wall only. It does not measure all the chocks or the pressure on their faces. A dark line remains above the upper chock in shims D. At very close range the pale fallen slab in toe D shows radial facets. There are still open intervals of relatively smooth dust across the wheel line.

### Reproduction

Use the locked release build on dev. The [assembly](../../out/scratch/terrain-r8/build.log) with `POLIS_BOTANY=1` took 118.679 s, 63,168,743 unique triangles, 2,134,470 placements, 87 lamps. The terrain alone took 37.943 s with 11,324,911 triangles and 722,874 placements. Keep `build/terrain-r8/orbit` with `build/terrain-r8/city.bin`. Recreate the bare selection with `--only terrain`. Link the [standalone survey](../../tests/terrain.cpp) as in round 4. Run it without arguments for clearance, with `--bearing` on the terrain cache, and with `--views` and `--roots` on the city cache. Use the same city file with `build/sight_check`, `build/acropolis_check` and `build/vegetation_foot`.

The terrain seed remains `0x48c2cb56`. For the registered shots use separate batches per selection, clay first at −.72 EV then colour at zero, 832 × 468, three indirect bounces, renderer seed 42, 1/60 s shutter at zero. Use 8 spp on terrain and 9 on the city. Terrain [clay](../../out/scratch/terrain-r8/clay/country.log) and [colour](../../out/scratch/terrain-r8/colour/country.log) batches took 8.277 and 10.187 s. The city [clay](../../out/scratch/terrain-r8/clay/contact.log) and [colour](../../out/scratch/terrain-r8/colour/contact.log) batches took 25.676 and 30.125 s. Use the [director's probe](../../out/scratch/director-r3/probe.cpp) compiled separately under the same dev configuration for grades.in at 832 px and 9 spp and [motion](../../out/scratch/terrain-r8/motion.log) at 960 px and 11 spp. Its clay pass uses 6 spp at −.75 EV. Motion took 14.013 s for both passes including loading. Use `build/analyze sheet` with four columns, 351 px for bare ground, 441 px for return and shims, 354 px in the occupied set, 448 px for still. Two columns at 328 px for crop and 492 px for motion.

## Round 9 · Rock joints, shore and stair

Read the [clay sheets](../../out/scratch/terrain-r9/clay/) first and then [colour](../../out/scratch/terrain-r9/colour/). A–D run left to right, then down on motion. Toe and window have two panels. The terrain [camera table](../../out/scratch/terrain-r9/views.tsv) uses `terrain-` before each name. Standard groups are face, oblique, join, detail. Compare the shore with [the earlier wash](../../out/scratch/sea-r6/colour/landfall.png), the stair with [the earlier rebate](../../out/scratch/terrain-r7/colour/rebate.png) and the ridge with the previous [opening](../../out/scratch/assembly60/pair-1.png) and [dusk](../../out/scratch/assembly60/pair-8.png).

| Subjects | Sheets and panels | Cameras or frames |
| --- | --- | --- |
| `terrain.spur` and `terrain.spur.beds` under the court | cleared A–B without the wall, shoulder A–B occupied, steps C–D | shoulder-face, shoulder-join, ascent-face, shoulder-detail |
| `terrain.spur` at the high cuts under `acropolis.turns` | cleared and shoulder C–D, wall and cheek A–B. The straight seats in cleared C and wall A receive the masonry in shoulder C and cheek A | rebate-face, rebate-join, rebate-oblique, rebate-detail |
| Lower bed on `terrain.polis` beneath `acropolis.approach` | wall C–D without the stairs, cheek C–D occupied, steps A–B. Toe compares the exposed bank before and after final trimming | base-join, base-detail, base-face, base-oblique and [toe](../../out/scratch/terrain-r9/toe.in) |
| `terrain.headlands.beds` | region A–B, shelf A and D, lip D, skyline C | cape-detail, headlands-detail, shelf-face, headlands-join, lip-detail, 6 |
| `terrain.west-island.beds` | region C, shelf B, lip C, lee A–C | west-join, shelf-oblique, lip-join, lee-face, lee-oblique, lee-join |
| `terrain.east-island.beds` | region D, shelf C, lip A–B, lee D | east-join, shelf-join, lip-face, lip-oblique, lee-detail |
| `terrain.sea` against all three shores | lip and lee paired with dry-lip and dry-lee | Standard lip and lee in both sets |
| Root flares on `terrain.spur` and `terrain.hills` | unplanted bare, socket occupied. A–B show the inset olive, C–D the western olive. Plant is a check on surrounding scrub | Standard socket. Plant uses understory-mastic-stock, understory-everlasting-stock, understory-shore and understory-wild |
| `terrain.ridges`, ridge beds and open sightlines | skyline, window and motion | 1, 8, 6, 7. Window uses 3 and base-join. [Motion](../../out/scratch/terrain-r9/motion.log) uses 1008, 1038, 1296 and 1512 |

### Inspection

The limestone faces follow intersections of up to seventeen bedding and cleavage planes. The joints cross the arrises, with a slipped heel, shorter secondary cracks and loss along the seaward face. Fragments spread off the transverse beds below water. The shelf chart uses the assembled rock. The [dry selection](../../out/scratch/terrain-r9/dry.tsv) removes just the sea volume. The dark wet band on the exposed bed retains the submerged material response. The [support check](../../out/scratch/terrain-r9/beds.txt) found an interior sample below grade on 197,093 placements and an intersection with a supported neighbour on the other 2,973. It assumes each tested stone is closed and contains its origin. Shelf B still shows a serrated edge on the nearest break. In dry-lip C a mostly bare interval of sand runs up to the exposed rock. The high western face in lee A remains in shade.

The [first footing check](../../out/scratch/terrain-r9/first-footing.txt) measures the soil height against the target cut 900 mm below the lower grade. At four points the soil was 14.23645 mm too high, with the approach surface 1.826 m above it. At two exposed exterior points it was high by 2.20 and 2.91 mm. The final cut extends to the adjacent mesh vertex near Z 31. The [recheck](../../out/scratch/terrain-r9/footing.txt) and [site survey](../../out/scratch/terrain-r9/clearance.txt) cover 2,126 seat samples. The maximum excess was 0.00191 mm against the +2 mm limit. No transformed rock bounds enter the reserved beds. The upper turn has 780 mm reserved on its two outer faces. A narrow shadow between the rock and the steps remains in shoulder D. No house, path or anchor overlaps were found among 92,079 urban stone bounds. The agricultural paths retain digest `3d98d519eee1c863`. Grade digest is now `0c1bffc21681e37e`.

The [complete city](../../out/scratch/terrain-r9/acropolis_check.txt) and [final rebuilt stair](../../out/scratch/terrain-r9/built.txt) both cleared 1,680 tread checks, 720 channels, 1,715 gutter points, 1,293 turn and doorway checks and 3,024 market rays. The [root test](../../out/scratch/terrain-r9/roots.txt) measured +4.94, +5.29 and +5.00 mm at the western olive, pine and inset olive. The [foot test](../../out/scratch/terrain-r9/vegetation_foot.txt) found support at all 1,970 tree centres. The soil lip stops before the steep fall below the inset olive. The [olive envelope](../../out/scratch/terrain-r9/vegetation_spur.txt) clears the lens by 3.497 m in 7. The [sample grid](../../out/scratch/terrain-r9/views.txt) found 55 temple hits in 3, 1,434 headland hits in 6 and both islands visible in 7. All 9,747 [theatre rays](../../out/scratch/terrain-r9/sight_check.txt) hit the revetment. The higher central divide recedes westwards, visible above the opening city. In 8 the nearer planted hill still dominates the left side.

### Reproduction and limits

Use the release build on dev. Standard batches use 848 × 477 at time zero, three bounces, seed 42, 1/60 s shutter and clay at −.72 EV before colour at zero. The [bare](../../out/scratch/terrain-r9/land.tsv) and dry batches used 7 spp and 331 px wide panels. The [shared assembly](../../out/scratch/acropolis-r5/labels.tsv) with [all cameras](../../out/scratch/acropolis-r5/views.tsv) supplied shoulder, cheek, steps, skyline and plant at 8 spp and 328 px. The two passes took 24.218 and 18.162 s. The [director's probe](../../out/scratch/director-r3/probe.cpp) used [these samples](../../out/scratch/terrain-r9/times.in) at width 864 px and 6/10 spp, 364 px panels, 11.521 s total. The probe uses −.75 EV on clay.

After trimming the soil to the olive ledge the [new terrain](../../out/scratch/terrain-r9/grade.tsv) took 38.332 s. Unplanted uses 7 spp and 207 px panels. The [complete scene](../../out/scratch/terrain-r9/labels.tsv) took 122.130 s with 63,616,490 unique triangles and 2,163,047 placements. Socket and window used this scene at 9 spp and 218 px. The frozen dev files are `build/terrain-r9/{orbit,city.bin}`. The last change to the lower bank is included only in the [rebuilt terrain and acropolis](../../out/scratch/terrain-r9/stair.tsv), 40.326 s, `build/terrain-r9/{stair,stair.bin}`. Toe uses the same probe at width 640 px and 6 spp with 170 px panels. The full scene is on the left and the rebuilt pair on the right. Small differences in indirect lighting are expected with the other modules absent.

Rebuild the standalone test as in round 4. Use no options for surveyed bounds, `--footing` and `--beds` on the rebuilt pair, then `--roots` and `--views` on the city. Run `build/acropolis_check` on both, and `build/sight_check`, `build/vegetation_foot` and `build/vegetation_spur` on the city. The sampled tests do not establish continuous support across entire faces, under every fine plant or between time samples.

## Round 10 · The gate banks and terrace joints

Inspect [clay](../../out/scratch/terrain-r10/clay/) before [colour](../../out/scratch/terrain-r10/colour/). Read A–D left to right. The [cameras](../../out/scratch/terrain-r10/views.tsv) have the prefix `terrain-` unless marked otherwise. Standard groups use face, oblique, join and detail in order. The [city](../../out/scratch/terrain-r10/labels.tsv) includes housing round 5 and the new olive on the western ledge. See the [isolated terrain](../../out/scratch/terrain-r10/land.tsv) for the stonework. The earlier [stoa](../../out/scratch/terrain-r8/colour/stoa.png), [shims](../../out/scratch/terrain-r8/colour/shims.png) and [fallen stones](../../out/scratch/terrain-r8/colour/toe.png) show the same subjects before this round.

| Subject | Panels and connections | Cameras |
| --- | --- | --- |
| `terrain.polis` and stoa olive | stoa A–D, cut C without the trunk. Raised soil and gravel pass under the root fork | Standard stoa |
| `terrain.polis` under `houses.gateway` | gate A–B look along the two inclines. C–D show both banks against the kerbs and the first flags | houses-ramp-face, houses-ramp-oblique, houses-bank-face and houses-bank-oblique |
| `terrain.polis` beside the potter's stair and shed tracks | step A–B and strip C–D at the stair. Step C–D and strip A–B at the two tracks. Cut A–B remove buildings and foliage at step C–D | Standard step and works |
| `terrain.terraces.wall` and `terrain.terraces.pinning` | return and farm A–B at wall ends, shims A–C for single keys, head for the final stacked key. Shims D and fitted are earlier trials | Standard return, shims and shims-detail. Farm A–B use return-face and terraces-detail |
| `terrain.terraces.coping` and `terrain.terraces.talus` | caps, toe, farm A–B | Standard caps and toe |
| `terrain.hills.shale`, `terrain.road.gravel` | flake and farm D for inclined splits and scrub. Rut and farm C for wheel lines and falls into the ditch | Standard flake and rut. Farm C–D use road-oblique and shards-detail |
| Site continuity | overview A–D, compare the director's [new poses](../../out/scratch/director-r5/frames-colour.png) and [western ledge](../../out/scratch/director-r5/seven-colour.png) | 1, 3, 5, 7 |

The [parcel survey](../../out/scratch/terrain-r10/clearance.txt) checked 94,044 stone bounds with no overlap on the 53 residential strips, 1,263 anchors or 1,620 access segments. Ground digest `0c1bffc21681e37e` and agricultural digest `3d98d519eee1c863` are unchanged. All 225 samples on the new olive ledge found rock. The [stoa test](../../out/scratch/terrain-r10/roots.txt) puts the central soil 5.00 mm above the root. Largest measured cover is 16 mm. The [foot test](../../out/scratch/terrain-r10/vegetation_foot.txt) found support under all 2,020 trees. The [market check](../../out/scratch/terrain-r10/acropolis_check.txt) found no blocked rays in 3,024. The [theatre check](../../out/scratch/terrain-r10/sight_check.txt) hit the revetment on all 9,747 rays. The [visibility grid](../../out/scratch/terrain-r10/views.txt) returned 45 temple hits in 3 and 312 eastern island hits in 7.

Earth follows the existing grade outside the ramps and overlaps the builder's fill beneath the outer row of stones. The first course along the lane still has a straight joint. The wider views in strip include shrubs in front of the treads and tracks. Step A–B show the steps from underneath that foliage. The high sun catches individual chips between the stoa roots. Their stock remains in deep shade in stoa C. The lighter fallen slabs at the retaining wall have a shallower broken face. The fragments below them merge into dust. Small smooth patches remain between deposits in rut A and C.

The outer corners of adjacent stones have a flat upper seat. An inserted stone fills the opening from both sides. In taller notches a second stone takes the load on an inclined bed. The [packing test](../../out/scratch/terrain-r10/key-seat.txt) followed segments from each top key into both neighbouring wall stones. For each direction it bisects to a point inside the key, then tests whether the segment from the neighbouring stone to that point crosses an outside surface. The probe found overlap at both ends on 8,554 keys and between both leaves of all 3,393 stacked sets. This assumes closed meshes and interior starting points. It tests for shared volume. It cannot establish the bearing pressure or prove the contact is broad. The [coping test](../../out/scratch/terrain-r10/key-cap.txt) found at least three supported stations on all 6,196 crowns. At the least embedded crown the deepest measured overlap was 22.57 mm.

### Reproduction

Use the locked release build on dev. The initial terrain alone took 41.859 s for 11,619,055 triangles and 761,751 placements. The shared city built in 156.442 s with `POLIS_BOTANY=1 POLIS_HOUSES_BED=1`, 73,740,318 unique triangles, 2,290,104 placements and 87 lamps. Keep `build/terrain-r10/{orbit,city.bin}` together. Use 768 × 432, three bounces, time zero with a 1/60 s shutter, renderer seed 42, clay −.62 EV and colour at zero. The bare six sheets used 8 spp, 256 px panels and took 3.911 s and 4.668 s. Stoa, step, gate, strip, farm and overview used 9 spp and 222 px panels in the shared assembly, 18.098 s and 20.906 s. The second isolated test took 43.484 s to build. Fitted and cut took 2.023 s and 1.965 s at 10 spp, 252 px and 154 px respectively.

In the shared city the upper key in shims D casts a dark line at the top. The next trial, fitted D, pushed the face too far out and left an angular shadow in the middle. In the [final selection](../../out/scratch/terrain-r10/top.tsv) only the double stone has a raised head. The single inserts have the profile shown in shims A–C. Head shows the final pair from the same view as shims D. The broad gap at the top is absent in this view. A small shadow remains on the face and another at the seam between stones. The final change is confined to the packing. For that change use `build/terrain-r10/{joint,top.bin}` on dev. This selection built in 40.813 s. The two head renders took 1.212 s and 1.083 s at 10 spp, with a 176 px panel.

Link the standalone survey as in round 4 with [the updated source](../../tests/terrain.cpp). Run the survey without arguments and use `--packing` and `--bearing` against the final terrain cache. Repeat `--roots`, `--views`, `build/vegetation_foot`, `build/acropolis_check` and `build/sight_check` against the city cache.

## Round 11 · Six stair seats, olive banks and distant relief

Review [neutral clay](../../out/scratch/terrain-r11/clay/) before [colour](../../out/scratch/terrain-r11/colour/). Read each strip left to right, and motion across its two rows. [Camera register](../../out/scratch/terrain-r11/views.tsv), [full inventory](../../out/scratch/terrain-r11/labels.tsv) and [section inventory](../../out/scratch/terrain-r11/section.tsv) go with this pass. The final stair faces are in abut and cleft. The full assembly predates only the last local fracture pass below those six returns.

| Sheet | Subject | Camera order |
| --- | --- | --- |
| abut | terrain.spur and acropolis supports C, E, F, nearby diagonal | acropolis-abut-2, -4, -5, acropolis-diagonal |
| cleft | terrain.spur inner joints G, H and western flanks | terrain-rebate-join, -detail, acropolis-abut-1, -3 |
| socket | terrain.spur olive collar A–B, terrain.hills over terrain.hills.lenses C–D | terrain-socket-face, -oblique, -join, -detail |
| root | Western and eastern olive feet | [two close cameras](../../out/scratch/terrain-r11/base.in), [records](../../out/scratch/terrain-r11/base.log) |
| west | terrain.west-island and its beds | terrain-lee-face, -oblique, terrain-west-join, terrain-lee-join |
| east | terrain.east-island and beds A–B, terrain.headlands.beds C–D | terrain-east-join, terrain-lee-detail, terrain-headlands-detail, terrain-cape-detail |
| ridges | terrain.ridges and terrain.ridges.beds | terrain-ridges-face, -oblique, -join, -detail |
| context | Divide in 1, stair and market opening in 3, stair detail, island and western olive in 7 | 1, 3, terrain-shoulder-detail, 7 |
| motion | Approach, nearer return, theatre and bay | [frames 1008, 1038, 1296, 1512](../../out/scratch/terrain-r11/motion.log) |

The first stair trial had a high, smooth projecting face. See clay/pilot A and D. Clay/test A and C show the lowered seat and steep toe. In the last pass two oblique joint systems split the exposed end grain down to grade. The blocks turn back into the existing cut at each fault. Their inner ends stay outside the reserved 780 mm for the stone heel. Abut C still has a large smooth foreground face obscuring part of the bearing. The courses project particularly strongly in abut B. Cleft A shows the closed bank and intervening smaller stones, with a thin dark joint at left. Cleft B has a vertical slot where the dressed return recedes. These views do not show the hidden weight distribution.

The eastern soil now follows the lower shoulder of the pocket. The new western collar uses the same measured 300 mm grid as the tree on the sloping lens. Pebbles and raised earth follow lobes at the fork. Root A shows exposed ends crossing the earth onto bare stone. Root B has a small shadow immediately below the outer lip. Socket D is tight on bark, so use C and root A for the western junction. The [root check](../../out/scratch/terrain-r11/roots.txt) measured +4.95 and +5.01 mm of cover at the two centres. All [1,943 tree bases](../../out/scratch/terrain-r11/vegetation_foot.txt) were supported and none had more than 16 mm of cover. This check does not test individual root tips.

The far divide rises behind the lower saddle. Low-angle beds extend farther along the mountain strike and flatten on shallow slopes. The western scarp has broad fused joints interrupted by shorter splinters. Inclined steps cut the east island above 5.81 m. Tie beds extend through the gentler ground below several shoulders. Isolated blocks remain on east D and the crest remains craggy in ridges A. In the [bed survey](../../out/scratch/terrain-r11/beds.txt), 203,917 stones had sampled interior points below grade, 3,000 shared interior points with anchored stones and none were unresolved. It covers spur, headland and island bed placements. The new solid stair ledges are part of terrain.spur. Wave profile and low wet seam are separate work.

The [second survey](../../out/scratch/terrain-r11/bench.txt) found no intersections with 53 strips, 1,263 anchors or 1,620 route segments. It found support at 225 western ledge samples and no grade excess on 2,126 footing samples. The [final section route check](../../out/scratch/terrain-r11/access.txt) and [city check](../../out/scratch/terrain-r11/acropolis_check.txt) found no obstruction on 3,024 market rays. [Registration](../../out/scratch/terrain-r11/sight_check.txt) returned 9,747 theatre hits and the [visibility test](../../out/scratch/terrain-r11/views.txt) found 44 temple hits in 3 and 333 east island hits in 7.

On dev use `build/terrain-r11/{orbit,city.bin}` for the whole city. Build with the R10 environment. Construction took 153.606 s, with 74,840,724 unique triangles and 2,280,370 placements. The five full strips used 848 × 477, three bounces, 10 spp, 301 px panels and −.62 EV clay then zero colour, taking 13.544 and 15.543 s. Use `build/terrain-r11/probe` from `out/scratch/director-r3/probe.cpp` for motion and root. Those pairs ran at 864 px, clay 6 spp −.75 EV, colour 10 and 12 spp respectively, 13.936 and 8.649 s total.

For the final six stone faces use `build/terrain-r11/{result,cut.bin}`. Run the round 4 survey with the output cache path as the only argument and `POLIS_HOUSES_BED=1`, then repeat with `--beds` against the saved cache. This section contains terrain, houses, potters and acropolis, 21,146,653 unique triangles and 1,405,156 placements. The extra weathering added 180,320 triangles to terrain.spur. Abut and cleft ran together at 848 px, 12 spp, 285 px panels and the same exposure as context, 9.107 and 11.256 s.

## Round 12 · Entrance channel, berth gravel and wave-cut shores

Start with the [clay sheets](../../out/scratch/terrain-r12/clay/) and then the [colour sheets](../../out/scratch/terrain-r12/colour/). Read A–D left to right. The first sheet in each pair exposes the ground with the harbour, ships and water removed. Its companion uses the same cameras with all three present. Wet clay shows the opaque ocean surface. [Dry labels](../../out/scratch/terrain-r12/dry.tsv) and [wet labels](../../out/scratch/terrain-r12/wet.tsv) give placement bounds. See [dry cameras](../../out/scratch/terrain-r12/dry-views.tsv) and [wet cameras](../../out/scratch/terrain-r12/views.tsv). All camera names below have the prefix `terrain-`.

| Sheets | Cameras A–D | Subjects |
| --- | --- | --- |
| floor, deep | throat-face, seabed-oblique, throat-join, throat-detail | terrain.seabed, entrance grades between the arms, ribs above the trough and loose stone |
| shoal, berth | seabed-face, shoal-join, shoal-detail, shoal-face | terrain.seabed and terrain.seabed.rubble, protected merchant berth, steering sweep and rope shadow |
| shelf, water | west-join, lee-join, east-join, lee-detail | terrain.west-island.beds A–B and terrain.east-island.beds C–D, slopes into sand and wash |
| cape | headlands-detail, cape-detail, buttress-face, buttress-oblique | terrain.headlands.beds, inlet at the waterline and high western shoulder, two views across the lower joints |

The central cut deepens before the mole heads. The western sand tongue extends further offshore, broken by cross currents. A quiet strip follows each arm below the outer armour. At Z 250 the centre is 14.19 m deep. At X −70 and +70 depths are 4.15 and 4.59 m. The dark channel continues into the enclosed basin in deep A. A few grooves in floor A and shoal A run quite regularly. Some small stone detail disappears in the deeper water, particularly deep C. The merchant shoal has locally finer tessellation, chipped split faces, inclined partings and 137 variants for loose ballast. Smaller fragments disperse from the foot of the largest. Compare the exposed group in shoal C to berth C under the refracting surface.

The [depth survey](../../out/scratch/terrain-r12/soundings.txt) clips all terrain triangles against each rectangular footprint, including transformed rubble faces. A triangle reaches its shallowest depth at one of the clipped vertices. The merchant box X 107–134, Z 171–181 clears 2.8621 m, the central lane X −20…20, Z 222–336 clears 8.0380 m, and both boxes beneath the boats near the east mole clear 2.9494 m. Dry and wet runs returned identical terrain measurements. All 33,989 seabed rubble origins were within 2 mm of grade or buried. This checks placement centres. Individual chips within compound meshes may project over a hollow. The separate [ship audit](../../out/scratch/terrain-r12/hulls.txt) samples the bare bed below the conservative hull envelope. The merchant margin was 1.53211 m. The two checks measure different quantities.

Alternate pockets of bare sand and broken joints now interrupt the western fringe. The eastern apron has unequal turns, dip, slab thickness and exposure. On the high cape, a long shelf projected into space in the earlier colour/skim D. The second pass lowers protruding ends and gives each exposed lip a transverse buttress and two smaller shoulders. The [first cape measurement](../../out/scratch/terrain-r12/old.txt) found 886 visible rock samples over earth in the selected area. The final run found 1,200. The maximum visible stone surface rose from 12.81 to 15.58 m above bare grade at a different point. This measures the height of an exposed mass over its original slope, including all supporting rocks. It does not measure an air gap. The [contact survey](../../out/scratch/terrain-r12/beds.txt) found 217,760 directly embedded placements and 724 joined to embedded neighbours, with no unresolved placements across the four bed labels. The smoother slope between fingers is visible in cape C–D. Pilot and skim are development views. The sea artist's assembly precedes the final adjustment high above the western shore.

Use `build/terrain-r12/{render,dry.bin}` and `build/terrain-r12/{orbit,wet.bin}` on dev. The first used `POLIS_DRY_BED=1 --only terrain`, the second `POLIS_SHIPS_AUDIT=1 --only terrain,harbour,ships`, with inventory and camera export. Construction took 27.868 s for 12,193,311 unique triangles and 801,166 placements, and 38.883 s for 19,165,081 and 903,550 respectively. The extra high-cape supports account for 17,205 reused placements. Use 848 × 477, three bounces, seed 42, time 0, 1/60 s shutter, −.78 EV clay then zero colour, 284 px panels. Dry 12 spp batches took 2.656 and 2.753 s. Wet 15 spp batches took 6.037 and 6.312 s. Link [the survey](../../tests/terrain.cpp) as in round 4 and run `--beds` on dry plus `--soundings` on both. The appearance of moving water and light over time is covered separately in the sea pass.

## Round 13 · The limestone crown and the ascent

The crown uses 32 new eroded stone meshes with shared edges, fluted faces, seams across the dip and warm iron bands. A second series of broken beds follows the actual ground triangles around the west and south shoulders. The beds follow a common dip across several blocks, then terminate against diagonal joints. At the returns the narrower exposed ends step up to the dressed masonry. Small buttresses interrupt the upright edge visible in the first pass. The soil at both olive seats trails over the ledge and down into local fissures. The distant exposed beds sink further into the slopes and vary less in pitch near the skyline. The new summit stones leave the earlier cape work separate.

Compare [clay](../../out/scratch/terrain-r13/clay/) first and then [colour](../../out/scratch/terrain-r13/colour/). Each sheet has panels A–D from left to right. The [camera list](../../out/scratch/terrain-r13/views.tsv) and [inventory](../../out/scratch/terrain-r13/labels.tsv) accompany the assembled district. Standard suffixes below are face, oblique, join and detail in order.

| Sheet | Cameras or film samples | What is exposed |
|---|---|---|
| scope | 1, 3, 8, terrain-shoulder-detail | Skyline, stair, west face and market line to temple |
| climb | terrain-climb, standard | terrain.spur and terrain.spur.beds, broad face, market, gully and stepped strata |
| bench | terrain-bench, standard | Rock on the two sides of the upper switchbacks |
| abut | acropolis-abut-2, -4, -5, acropolis-diagonal | Course ends over both shoulders and spring of stair |
| cleft | terrain-rebate-join, terrain-rebate-detail, acropolis-abut-1, -3 | acropolis.turns against the cut and fractures below the corner |
| section | terrain-climb-oblique, terrain-climb-detail, acropolis-abut-5, terrain-rebate-detail | Same contacts without the plant and market layers, with nearby houses |
| seat | terrain-socket, standard | East olive and soil lip A–B, west root contact C–D |
| foot | terrain-fan, standard | terrain.spur.talus and the foot of the exposed bed within the grove |
| ridges | terrain-ridges, standard | terrain.ridges.beds through haze and their lower slope contacts |
| timed | terrain-film-648, -1008, -1038, -1068 | 21.6, 33.6, 34.6, 35.6 s. Market, last steps, gateway, court |

In the [first-hit survey](../../out/scratch/terrain-r13/faces.txt), the temple accounts for 191, 96, 156 and 106 samples in 1, 3, 8 and frame 648 at 320 × 180. The switchbacks remain visible in all four. The survey traces pinholes through static geometry and skips the sea. In cleft B the near upright and its shadowed slit remain visible. All 18 central samples on that upright hit acropolis.turns. Climb D still shows bare rock between beds. Angular upper shelves remain visible in ridges A and C. Use foot A–C and seat C for ground contact because the foreground trunks mask much of D on those sheets. Pilot and wall record the earlier form before the final cuts and extra broken stone.

The [district check](../../out/scratch/terrain-r13/clearance.txt) retained height digest 0c1bffc21681e37e and planting and road digest 3d98d519eee1c863. No overlaps appeared at 97,608 stone bounds, 1,263 anchors or 1,620 path segments. All 225 ledge samples had support and none of 2,126 heel samples exceeded 2 mm. The [bed survey](../../out/scratch/terrain-r13/beds.txt) found 221,479 directly embedded placements and 745 supported by neighbours across the four bed labels, with none unresolved. The [camera sweep](../../out/scratch/terrain-r13/market.txt) returned zero obstructions over 3,024 rays. The [root survey](../../out/scratch/terrain-r13/roots.txt) found 4.95 and 5.01 mm of cover at the two olives and 16 mm maximum in the district. The [foot survey](../../out/scratch/terrain-r13/foot.txt) found support at all 1,851 trees present.

The theatre entrance crosses the added shoulder between (−131.50, −86.32) and (−135.80, −94.035) in X,Z. Its raised earth and stones give way to the original ground in a 2.85 m corridor and return to full height by 4.75 m total width. The [exit check](../../out/scratch/terrain-r13/exit.txt) tested the terrain only, with 4,719 samples and a maximum rise of 0.010 mm. The theatre owner checks the finished steps.

On studio use build/terrain-r13 with frozen orbit, analyze and probe. The main wet.bin subset used terrain, acropolis, temple, sculpture, agora, market, theatre, vegetation and understory. Construction took 164.710 s for 58,231,560 unique triangles and 1,570,377 placements. Empty housing and harbour pads in scope are deliberate omissions. The director checks the complete assembly. Use probe --roots and --faces on wet.bin plus the vegetation_foot and acropolis_check executables. The default district test wrote check.bin with terrain, acropolis, houses and potters. Use --beds and --exit on that cache. The section sheet uses check.bin.

Main frames used 992 × 558, three bounces, seed 42, 1/60 s shutter, 10 spp, time zero, −0.62 EV clay and zero colour, reduced to 336 px per panel. The two batches reported 22.956 and 26.101 s. Timed samples used 9 spp and 352 px panels, 6.095–7.579 s each. Section used 736 × 414 at 7 spp, 3.205 and 3.128 s. Pilot and wall used 608 × 342 at 6 spp, 2.631 and 2.585 s. These are render totals excluding scene construction.
