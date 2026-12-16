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
