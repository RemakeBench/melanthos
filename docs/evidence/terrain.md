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
