# Ground materials · development comparison 1

The [ground shader](../../src/gpu/materials.cuh) now samples the shoreline at the ray hit. Soil, scrub and sand share wet sediment across the former 0.29 m triangle boundary. Above 0.61 m the wash fades into the dry material by 1.33 m. Below water, grain sorting and cross-bars vary the sand through the refraction path. The sea shader, water volume, support heights and triangle assignments are unchanged by this work.

Rough rock and wet rock now share tilted beds, interrupted fractures, softer eroded layers and a local tidal film. The cut-stone and marble response is preserved. Scrub follows exposure and drainage. On the road, aggregate thins out in the two wheel grooves and collects at the shoulders. The small inclusions affect colour, normal and roughness and fade with pixel footprint. They supplement the actual loose stones in the [terrain build](terrain.md).

## Controlled views

Each colour pair has the baseline shader from `39819d4` on the left and the revised shader on the right. Both columns use the same cached triangles, materials, camera and light. This is a shader comparison during construction. The terrain builder supplies the separate geometry review and label coverage.

The shared release build ran on the development pod with `--only terrain`, geology seed `0x48c2cb56`, sampling seed 42, time 0 s, centred 1/60 s shutter and denoising enabled. Preview frames use 1280 × 720, 8 spp and two indirect bounces. Clay uses −0.85 EV, colour uses 0 EV. The [camera table](../../out/scratch/groundshade-r1/views.tsv) includes eye, aim, field of view, lighting, focus and aperture. The [scene inventory](../../out/scratch/groundshade-r1/labels.tsv) corresponds to `build/terrain-r3/work.bin`, 8,034,615 unique triangles in 280,220 instances.

The four rows of the [clay sheet](../../out/scratch/groundshade-r1/clay.png) correspond to the four rows below. Read left then right in clay, top then bottom on each colour sheet. Clay panels are 400 pixels wide and colour panels are 680 pixels wide.

| Comparison | Upper camera | Lower camera | Material and location |
| --- | --- | --- | --- |
| [Shore](../../out/scratch/groundshade-r1/coast.png) | terrain-sea-join | terrain-headlands-detail | `SAND`, `SOIL` and `SCRUB` at the slip. The bright horizontal strip has gone. `CRAG` and `WET_ROCK` share the wet lip below the cape. |
| [Rock](../../out/scratch/groundshade-r1/beds.png) | terrain-spur-detail | terrain-hills-join | Fractures on the spur and the transition from exposed beds into hillside soil. |
| [Terrace](../../out/scratch/groundshade-r1/terrace.png) | terrain-key-oblique | terrain-key-toe | Pits and iron stains on the face and wedge. Loose talus rests on finer granular fill. |
| [Road](../../out/scratch/groundshade-r1/road.png) | terrain-road-detail | terrain-road-join | Compacted crown, wheel wear and the shoulder along `farmRoadZ`. |

For the [dry section](../../out/scratch/groundshade-r1/dry.png), read the [dry clay](../../out/scratch/groundshade-r1/dryclay.png) left to right, then down. The four colour rows are `terrain-seabed-face`, `terrain-seabed-detail`, `terrain-seabed-join` and `terrain-sea-join`, each 656 pixels wide per column. The sharp green islands are gone. Sediment changes gradually below the bed of the slip. Both columns use the same `POLIS_DRY_BED=1` [dry cache](../../out/scratch/groundshade-r1/dry.tsv) and [cameras](../../out/scratch/groundshade-r1/dry-views.tsv). This later cache, `build/terrain-r3/dry.bin`, contains 8,127,603 unique triangles and 315,458 instances. It includes later geometry edits, so compare across each row independently.

## Reference checks

The [numbered views](../../out/scratch/groundshade-r1/targets.png) and [crop sheet](../../out/scratch/groundshade-r1/samples.png) show references on the left and bare terrain on the right in the order below. [Measurements](../../out/scratch/groundshade-r1/colour.txt) use `build/analyze crop` and `stats` on native images before sheet resizing. Rectangles give X, Y, width, height from the upper left. Values are mean display RGB and Rec.709 luma mean ± standard deviation on a 0–255 scale.

| View and sampled area | Reference rectangle | Preview rectangle | Reference RGB · luma | Preview RGB · luma |
| --- | --- | --- | --- | --- |
| 1 · crag | 1210 147 246 73 | 966 98 154 101 | 115 102 89 · 104 ± 38 | 84 90 109 · 90 ± 24 |
| 3 · square | 603 629 427 139 | 330 587 591 129 | 214 172 140 · 178 ± 21 | 195 155 128 · 162 ± 13 |
| 5 · orchestra | 928 601 242 94 | 708 429 248 117 | 193 157 131 · 163 ± 18 | 196 157 129 · 163 ± 11 |
| 6 · water over berth | 360 843 197 85 | 471 622 197 85 | 52 98 93 · 88 ± 36 | 30 102 126 · 88 ± 13 |
| 7 · near rocks | 34 755 342 114 | 294 589 342 114 | 96 75 58 · 79 ± 33 | 95 80 66 · 82 ± 32 |

The crag in view 1 has more cool shade than the target. The water in view 6 still runs blue and lacks the strong variation under the moored hull. Recheck both after integration. The square and orchestra are bare receiving beds. Their finished surfaces still need the scuffs, foot traffic and chips shown in the references. The near shore in the working cache still shows triangular facets under grazing light. The terrain builder is revising that geometry separately.

## GPU cost

On the NVIDIA RTX A4500 the thirteen preview views took 1.961 s of tracing [before](../../out/scratch/groundshade-r1/before.log) and 1.979 s [after](../../out/scratch/groundshade-r1/after.log), summing printed timings. The [dry trial](../../out/scratch/groundshade-r1/dry.log) is separate.

Shot 1 at `--quality final` (3840 × 2160, 16 spp, two indirect bounces) took 3.385 s to trace and 3.697 s including PNG output. The [timing log](../../out/scratch/groundshade-r1/4k.log) also records the first baseline at 6.264 s and a repeat at 3.712 s including output. Shared pod load varied. These are terrain-only frame costs. The [native crop](../../out/scratch/groundshade-r1/4k.png) shows X 2852, Y 266, width 624, height 443, baseline left and revision right.

## Round 2 · Travelled earth

The three beds in the occupied city use two materials. [Square::earth](../../src/world/agora.cpp) cuts two ruts 1.414 m apart and stamps the path between the stalls. [The theatre](../../src/world/theatre.cpp) models heel depressions, raised edges of powder and the turning arc in its floor. Both use `SAND`. [The potters](../../src/world/potters.cpp) use `SOIL` under separate blocks of limestone. The [material change](../../src/gpu/materials.cuh) selects the sand floors by their model origins at Y = 15 and 34 m and the potters’ beds by the upper face of the block, its tint and the district bounds. This depends on the meshes retaining those origins and colours.

At the square the colour and roughness respond to the actual depth, wheel gauge and route to the east. In the theatre they follow the builders’ chalk dressing and pressure tints. The old 5.04 cycles/m crust no longer covers these beds. Fine drag lines follow the sweep of the wheel or the rehearsal turn, with occasional angled slides and lighter displaced powder. Coarser fragments are sparse on polished tracks. Normal perturbations, albedo and roughness vary together. The marks stay fixed between frames. The shader adds no geometry or placement labels and changes no support, light, actor or camera.

### Reading the sheets

Read each row from left to right, starting at the top. Inspect clay first. The colour and clay panels use the same [assembled geometry](../../out/scratch/groundshade-r2/labels.tsv) and [cameras](../../out/scratch/groundshade-r2/views.tsv). Each baseline link uses the previous earth shader, with the same cache and sampling as the new colour render.

| Area | Clay | Colour | Baseline | Panel order |
| --- | --- | --- | --- | --- |
| Square | [Clay](../../out/scratch/groundshade-r2/clay/square.png) | [Colour](../../out/scratch/groundshade-r2/colour/square.png) | [Earlier](../../out/scratch/groundshade-r2/checks/square.png) | 3, agora-walk-face · agora-walk-oblique, agora-walk-detail |
| Lane | [Clay](../../out/scratch/groundshade-r2/clay/lane.png) | [Colour](../../out/scratch/groundshade-r2/colour/lane.png) | [Earlier](../../out/scratch/groundshade-r2/checks/lane.png) | 4, potters-stair-face · wide, joint |
| Stage | [Clay](../../out/scratch/groundshade-r2/clay/stage.png) | [Colour](../../out/scratch/groundshade-r2/colour/stage.png) | [Earlier](../../out/scratch/groundshade-r2/checks/stage.png) | 5, theatre-orchestra-oblique · theatre-orchestra-trail, theatre-orchestra-step |
| Sweep | [Clay](../../out/scratch/groundshade-r2/clay/sweep.png) | [Colour](../../out/scratch/groundshade-r2/colour/sweep.png) | [Earlier](../../out/scratch/groundshade-r2/checks/sweep.png) | theatre-study-axis, theatre-orchestra-face · theatre-orchestra-heel, theatre-orchestra-detail |
| Joins | [Clay](../../out/scratch/groundshade-r2/clay/joins.png) | [Colour](../../out/scratch/groundshade-r2/colour/joins.png) | [Earlier](../../out/scratch/groundshade-r2/checks/joins.png) | terrain-road-detail, terrain-shoal-oblique · theatre-drain-oblique, potters-cross-join · potters-court-join, agora-square-face |
| Outside | [Clay](../../out/scratch/groundshade-r2/clay/outside.png) | [Colour](../../out/scratch/groundshade-r2/colour/outside.png) | [Earlier](../../out/scratch/groundshade-r2/checks/outside.png) | terrain-sea-join, terrain-sea-detail · terrain-headlands-detail, terrain-road-join |
| Edit stills | [Clay](../../out/scratch/groundshade-r2/clay/cut.png) | [Colour](../../out/scratch/groundshade-r2/colour/cut.png) | [Earlier](../../out/scratch/groundshade-r2/checks/cut.png) | Frames 540, 575 · 648, 719 · 720, 792 |

Two lane views use `potters-stair-detail` with the following overrides. **Wide** uses `--pos 100.452,21.057,15.822 --target 102.052,19.906,16.611 --vfov 47`. **Joint** uses `--pos 103.188,20.418,16.23 --target 103.563,19.956,16.627 --vfov 42`. The ordinary stair detail looks uphill into the risers. Looking across a longer tread reveals the earth between the raised flags.

| Existing label | Contact and material | Sheets and panels |
| --- | --- | --- |
| `agora.earth` | Wheel troughs, hoof impressions and chips in the packed bed | Square all, joins 3B, edit 2A–B |
| `potters.stair` | Exposed bed against patch stones | Lane all, edit 1A–B |
| `potters.grit` | Raised fragments distinct from embedded grains | Lane 2A–B |
| `potters.crossing` | Soil under the joint between landings | Joins 2B |
| `potters.yard` | Earth next to the short court stair | Joins 3A |
| `theatre.orchestra` | Rehearsal marks, existing sole contacts, sediment at rim | Stage and sweep all, edit 3A–B |
| `theatre.drain` | Swept strip into the edge channel | Joins 2A, sweep 2B |

The [feet in clay](../../out/scratch/groundshade-r2/clay/feet.png) and [feet in colour](../../out/scratch/groundshade-r2/colour/feet.png) preserve native pixels. Each panel measures 492 × 282. Read square 1B at (644,402), lane 2A at (339,628), stage 2A at (369,332), then stage 2B at (706,272). The native [edit clay](../../out/scratch/groundshade-r2/clay/native.png) and [edit colour](../../out/scratch/groundshade-r2/colour/native.png) panels measure 508 × 222 and follow the edit stills above. Top left origins are (816,697), (756,696), (464,710), (531,701), (484,696) and (692,707).

### Colour checks and limits

The [comparison at native scale](../../out/scratch/groundshade-r2/checks/match.png) shows the reference, previous shader and revised shader across each row. The [measurements](../../out/scratch/groundshade-r2/crops.txt) are mean display RGB followed by Rec.709 luma mean ± standard deviation on a 0–255 scale. The 520 × 178 samples cover comparable areas, with different coverage of shadows, stone, people and other objects.

| View | Reference origin | Render origin | Reference | Previous | Revised |
| --- | --- | --- | --- | --- | --- |
| 3 · Square | 559,589 | 436,748 | 212 171 141 · 178 ± 25 | 224 193 149 · 196 ± 10 | 211 171 138 · 177 ± 12 |
| 4 · Lane | 794,754 | 869,707 | 136 124 123 · 126 ± 37 | 204 173 136 · 177 ± 28 | 200 169 143 · 174 ± 30 |
| 5 · Orchestra | 678,550 | 767,594 | 193 157 131 · 163 ± 24 | 192 154 127 · 160 ± 19 | 192 156 130 · 162 ± 17 |

The [first trial](../../out/scratch/groundshade-r2/checks/test-side.png) left a pink cast and too many dark pits. The [second](../../out/scratch/groundshade-r2/checks/cal-side.png) reduced their size and adjusted the chalk balance. Each has the earlier colour at left and trial at right, in the order agora-walk-face, theatre-orchestra-oblique, theatre-orchestra-trail. The right panels used 9 and 12 spp respectively. The current version thins the dark marks, concentrates thin streaks on travelled areas and restores the contrast inside heel marks.

Both ruts now show between the stalls. The square still has more bright chips and less local contrast than ref3. In the lane, the interstices darken and the embedded aggregate looks cooler. More of the stone is in direct sun than in ref4 and the paving remains more regular. On the orchestra the turning arc appears from above. The larger patches across the bare areas have receded. Fine relief there still looks softer than ref5, particularly beyond the actors. In the tightest views, the raised lips on individual impressions retain some angular faces. The old prints and new slides are traces of earlier traffic and stay in place during the performance.

The [control measurements](../../out/scratch/groundshade-r2/control.txt) for joins 1A–B and all four outside panels have the same luma means and standard deviations to two decimal places in both colour passes. This includes the two wheel grooves on the country road, the quay, slip, rocks and shallows. A few histogram bins differ by several pixels in the full frame.

### Reproduction and cost

The [occupied theatre cache](theatre.md) on dev was `build/theatre-r2/city.bin` with fingerprint `facefbc27856a377`, 28,129 meshes, 41,016,932 unique triangles, 1,750,868 instances and 84 lamps. The previous shader matches `597b7d5`. Both renderers were copied to `build/groundshade-r2` on the pod. Rebuild with `ops/remote --noslot 'flock build/build.lock cmake --build build -j10'` and render in regular slotted `ops/remote` calls. Use the camera names from the table as a comma-separated `--shot` list. Run the two lane overrides individually. Example commands for a batch on the pod follow.

```sh
build/render --load build/theatre-r2/city.bin --w 1664 --seed 42 --spp 10 --bounces 3 --clay --exposure -.70 --shot 3,agora-walk-face,agora-walk-oblique,agora-walk-detail --out build/groundshade-r2/recheck-clay
build/render --load build/theatre-r2/city.bin --w 1664 --seed 42 --spp 24 --bounces 3 --shot 3,agora-walk-face,agora-walk-oblique,agora-walk-detail --out build/groundshade-r2/recheck-colour
```

Use time zero, a centred 1/60 s shutter, three indirect bounces and default denoising. The [clay](../../out/scratch/groundshade-r2/clay.log), [previous](../../out/scratch/groundshade-r2/old.log) and [colour](../../out/scratch/groundshade-r2/colour.log) batches use 1664 × 936 at 10, 24 and 24 spp respectively. The first clay log also contains two stair riser views replaced by the [lane overrides](../../out/scratch/groundshade-r2/lane-clay.log). Clay is at −0.70 EV in morning light and colour at 0 EV in the camera's light preset. For joins and outside use 1088 × 612, 8 spp for clay and 14 for colour. The [six timed stills](../../out/scratch/groundshade-r2/cut-colour.log) use the same 1664 settings through `build/film` with `--frames 540,575,648,719,720,792` at frame/30 s. The first pair uses preset 4 and the other four use preset 10. Clay uses morning light throughout.

Use `build/analyze crop` for the rectangles above and `build/analyze sheet` with two columns. Panel widths are 640 for square, lane, stage and sweep, 496 for joins, 448 for outside and 552 for edit stills. The earlier square, lane, stage and sweep sheets use 544. The reference crops use three columns at 520.

For the [timing check](../../out/scratch/groundshade-r2/time.log) on the development RTX A4500 the order was previous, revised, revised, previous. Each batch loaded the full scene and rendered 3, 4 and 5 at 1088 × 612, 8 spp and three indirect bounces. Summing both batches per version gives 3.689 s of tracing before and 3.671 s after, or 3.851 and 3.833 s including image output. With scene setup the totals were 10.456 and 10.538 s. The small differences are within normal run variation. The comparison is limited to these cameras and resolution.
