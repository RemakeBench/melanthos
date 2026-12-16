# Camera checks on the assembled city

Round 2 uses the [eight numbered poses and fifteen moves](../COMPOSITION.md) in `714a870`. The [build](../../out/scratch/director-r2/registered.log) includes all 19 modules, 26,814 meshes, 35,838,874 unique triangles, 1,585,549 instances, 84 lamps, 46 plumes and five wakes. Camera work adds no asset labels. See the [inventory](../../out/scratch/director-r2/registered-labels.tsv), [camera list](../../out/scratch/director-r2/registered-views.tsv), [projected landmarks](../../out/scratch/director-r2/projection.txt) and [lighting snapshot](../../out/scratch/director-r2/light-b.txt).

Dev RTX A4500, seed 42, centred 1/60 s shutter, three indirect bounces and denoising throughout. Clay uses six samples at −0.75 EV. Colour uses 0 EV. These checks freeze the light and sea during the camera comparison. Later lighting, sea and geometry revisions need a new check. No continuous footage was rendered for this study.

## Still registration

Use [clay](../../out/scratch/director-r2/registered-clay.png) first, then [colour](../../out/scratch/director-r2/registered-colour.png). Read rows left to right, 1–8. Source size 1536 × 864, time zero, preset numbered as the shot, 20 colour samples. [Clay log](../../out/scratch/director-r2/registered-clay.log) · [Colour log](../../out/scratch/director-r2/registered-colour.log) · [Statistics](../../out/scratch/director-r2/registered-stats.txt). Each link below compares the original on the left to the city on the right. Medians are 8-bit luma in the same order.

| Pair | Medians | What to check |
| --- | --- | --- |
| [1](../../out/scratch/director-r2/registered-1.png) | 91 / 87 | The sail clears the west mole and leads toward the hill. Sky clears the inland trees. The real mouth is wider and the waterfront more regular than the target. |
| [2](../../out/scratch/director-r2/registered-2.png) | 148 / 163 | Palmette, corner, altar and both bronzes fit. Check the bright drums for lost fluting. The olive stays left of the frieze. |
| [3](../../out/scratch/director-r2/registered-3.png) | 118 / 120 | Both stalls frame the ascent. About three eastern capitals show beside the gateway. The ramp blocks the rest. |
| [4](../../out/scratch/director-r2/registered-4.png) | 117 / 117 | The drying shelf, donkey, linen and two sails stay distinct. The back of the shop is still dark. |
| [5](../../out/scratch/director-r2/registered-5.png) | 144 / 157 | The stone tiers wrap around two groups on earth below three stage doors. The sea is a broad strip above the roof. |
| [6](../../out/scratch/director-r2/registered-6.png) | 140 / 141 | Yard, hawser, wicker and plank span the frame. The distant sheds are foreshortened. The broadside at 288 shows their openings. |
| [7](../../out/scratch/director-r2/registered-7.png) | 104 / 94 | Olive fills the right margin, away from the port. The inner wall and orchard are lower in frame. The western island crops against the branch. |
| [8](../../out/scratch/director-r2/registered-8.png) | 67 / 71 | Both bows leave a clear lane for light. The left yard enters from above but the mast is outside the crop. Recheck the [mooring revision](../HANDOVER.md#the-east-mole-at-blue-hour) through 1656–1799. |

## Moving cameras

Sampled at frame / 30 with analytic eye and aim velocity. Source size 1024 × 576, 16 colour samples. [Clay log](../../out/scratch/director-r2/cut-b-clay.log) · [Colour log](../../out/scratch/director-r2/cut-b-colour.log) · [Statistics](../../out/scratch/director-r2/cut-b-stats.txt). Each sheet has five rows. Columns are the first, middle and last frames of the shot. The last two numerical columns give peak camera speed and the smallest clearance in metres over **all** shutter centres in that shot.

| Sheet | Clay | Colour |
| --- | --- | --- |
| A | [Sail through jars](../../out/scratch/director-r2/cut-b-clay-1.png) | [Sail through jars](../../out/scratch/director-r2/cut-b-colour-1.png) |
| B | [Lane through gateway](../../out/scratch/director-r2/cut-b-clay-2.png) | [Lane through gateway](../../out/scratch/director-r2/cut-b-colour-2.png) |
| C | [Court through dusk](../../out/scratch/director-r2/cut-b-clay-3.png) | [Court through dusk](../../out/scratch/director-r2/cut-b-colour-3.png) |

| Row | Frames | Light | m/s | Clear m | What to follow |
| --- | --- | ---: | ---: | ---: | --- |
| A1 | 0, 108, 215 | 9 | 4.56 | ≥2.50 | Rise across the stern and keep sea above the moving sail. |
| A2 | 216, 252, 287 | 6 | 0.96 | 1.53 | Taut stay to tie point. The mast passes across the near edge of the deck cargo. |
| A3 | 288, 324, 359 | 6 | 4.38 | ≥2.50 | Rowers and blades pass the shed mouths. |
| A4 | 360, 396, 431 | 6 | 0.45 | 1.01 | Short push with focus on bindings. |
| A5 | 432, 468, 503 | 4 | 0.27 | 1.21 | Open rim in shade, board visible below. |
| B1 | 504, 540, 575 | 4 | 0.93 | 1.32 | The nearest handles leave the frame as the donkey comes forward. |
| B2 | 576, 648, 719 | 10 | 2.68 | 1.63 | Cross the line of shade and lower toward the small groups on the square. |
| B3 | 720, 792, 863 | 10 | 2.63 | ≥2.50 | Arc around the two groups during the claps. |
| B4 | 864, 936, 1007 | 10 | 6.39 | 0.76 | Climb over the revetment and hold for one beat. |
| B5 | 1008, 1080, 1151 | 10 | 12.33 | 1.19 | Level through the architrave opening and turn toward the southern flank. |
| C1 | 1152, 1206, 1259 | 10 | 5.54 | 1.91 | Olive exits left, court settles onto the bronze hand. |
| C2 | 1260, 1278, 1295 | 10 | 0.31 | 1.92 | The bracelet and fingers carry the growing curve of the bowl. |
| C3 | 1296, 1440, 1583 | 7 | 15.43 | ≥2.50 | The cliff replaces the arm. The orchestra enters low on the right, then moves towards centre. |
| C4 | 1584, 1620, 1655 | 8 | 0.44 | 1.54 | Both tips of the yard stay in against the pink sky. |
| C5 | 1656, 1728, 1799 | 8 | 0.49 | 2.05 | Pull back to still 8. Water moves through the two-beat hold. |

Additional [clay](../../out/scratch/director-r2/gate-clay.png) and [colour](../../out/scratch/director-r2/gate-colour.png) at 1280 × 720 with 20 colour samples show frames 990, 1084, 1102 and 1764 in reading order. These are the first hold, nearest approach to the upper landing, threshold and final hold.

## Matching two cuts

Four separate 3840 × 2160 samples, 32 colour samples per pixel. [Clay](../../out/scratch/director-r2/match-clay.png) · [Colour](../../out/scratch/director-r2/match-colour.png) · [Native clay crops](../../out/scratch/director-r2/native-clay.png) · [Native colour crops](../../out/scratch/director-r2/native-colour.png) · [Statistics](../../out/scratch/director-r2/match-stats.txt). Crops are 920 × 760 starting at (1420,575) in each original.

- Top pair 431 and 432. The plug and open mouth sit just left of centre at roughly 40% of the height. The clay taps move across the stereo field. Mean luma falls from 120 to 92 moving from the sunlit berth into the potter’s shade. The focus pulls across the cut end at 4.651 m and begin again at 3.840 m.
- Bottom pair 1295 and 1296. The bowl spans about 53% of the width, matching the two roots of the moles at x .298 and .827. Mean luma rises from 116 to 133. At 3.001 m focus with a 16 mm aperture radius the nearest part of the curved band softens and the blurred columns carry some grain at native size. Check sampling and the bronze detail again with final surfaces. The [score check](../../out/scratch/director-r2/score.txt) places the loudest stereo sample pair on frame 1296.

## Repeating the clearance check

Use the [standalone test](../../tests/director.cpp) on a fresh full scene cache after the normal dev build. For this run the cache was `build/director-r2/registered.bin`. The moving samples used the same geometry and effects in `build/effects-r1/city2.bin` and the newly compiled edit from `film`. The still cameras are stored in the cache. The test rejects stale numbered poses. Substitute the newest cache path for the gate.

```sh
POD=dev ops/remote --noslot 'set -e
  mkdir -p build/director-r2 out/scratch/director-r2
  g++ -O3 -std=c++20 -Wall -Wextra -Isrc tests/director.cpp src/world/cameras.cpp \
      build/libscene.a -o build/director-r2/check
  build/director-r2/check build/director-r2/registered.bin > out/scratch/director-r2/director.txt
  cat out/scratch/director-r2/director.txt'
```

The [report](../../out/scratch/director-r2/director.txt) covers eight stills and all 1,800 shutter centres. The test updates moving placements at each frame, traverses the scene and mesh trees and measures eye-to-triangle distances in world space. The clearance estimate reserves the aperture radius plus relative travel during half an exposure, using the renderer’s linear shutter model. Search stops at 2.5 m. An 80 mm guard catches near collisions. The nearest still is 7 at 0.917 m from foliage. The closest moving frame is 864 at 0.759 m from the theatre revetment. This test checks the camera against mesh surfaces. Framing, occlusion, water, volumetrics and material detail still require inspection of the images.
