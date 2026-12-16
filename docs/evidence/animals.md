# Animals · inspection 1

The [animal builder](../../src/world/animals.cpp) uses the two level donkey sites and the margin of the farm road. Nine gulls travel over the bay. The source seed is `0xa562b915`, with separate streams for the different parts. The module adds 953,622 unique triangles and 192 placements in the six-module test. The [inventory](../../out/scratch/animals-r1/labels.tsv), [camera table](../../out/scratch/animals-r1/views.tsv) and [contact survey](../../out/scratch/animals-r1/checks.txt) belong to the same build.

## Contact and movement

- In the square the donkey stands at (−4, 15, 58), yaw 1.7. In the animal's axes the handler stands at (+0.81, 0, +1.38). The clear space between the muzzle and the cart in shot 3 is narrow. Moving the handler forward lets the figure emerge beside the muzzle as the lens reaches Z 70.
- On the stair the donkey stands at (101.55, 19.36, 24), yaw 0.08. The handler is at (+1.00, 0, +0.89) from that point in the animal's axes. The 4 m landing carries them both. They pause here during the downhill shot. All four hooves stay planted throughout.
- Both handlers turn −0.33 radians from their animal's heading. The right palm is (−0.285, 1.03, 0.365) from the handler's feet in the handler frame. The 16 mm lead runs along local +X for 150 mm through the grip. The fixed outer end falls below the palm. Eighteen animated sections continue from the straight part back to the spliced eye at the cheek. The builder solves for constant length by varying sag.
- The [survey](../../out/scratch/animals-r1/checks.txt) evaluates both leads at all 1,800 frame centres using the scene's interpolated placement transforms. Between cheek and grip the market line ranges from 731.977 to 732.025 mm and the stair line from 585.969 to 586.031 mm. The largest endpoint offsets are 0.074 mm at the moving knot, 0.048 mm between sections and 0.026 mm at the fixed end, rounded up. This tests centreline closure. Panel 1G shows finger contact, supplied by `life`.
- The same survey compares the bearing level at the centre of each hoof with the finished surface. It traces the actual square and stair triangles and queries the tessellated earth under each goat. The levels lie 6.83–9.18 mm into the dust, 5.00 mm into the stair and 6.01–6.51 mm into the verge. At the verge, the placement search also considers the bounding boxes of loose gravel. Individual tips of the cloven hooves follow a local tangent plane. The check samples the centre and leaves contact along the whole rim to visual inspection.
- The animals have shaped transverse sections blended through shoulder, barrel and hip, with a separate swept brush, eyelids, rolled pinnae and locks aligned with the coat. The pack moves with the 3 mm breathing motion. The head, bridle and ears share the same neck turn, with the ears rotating independently. The goats browse at 0.158, 0.143 and 0.201 cycles per second. They lift their heads at different times. A short stem carried between the lips moves with the chewing action. The ground plants remain rooted.
- The wider flight takes 64.8 s per circuit and the inner turn 50.4 s. Gusts run towards (−0.47, −0.88) in plan. The programme blends glides with bursts of 174 and 143 possible strokes per circuit respectively. The arm carries the secondaries. The hand carries the outer black-tipped primaries. Intermediate coverts follow the half angle at the wrist. Body, tail and the three parts of each wing have separate placement transforms. The feet fold under the tail.

## Matching views

All sheets use 1280 × 720 source images, seed 42, two indirect bounces and the renderer's default denoiser. Clay forces morning light. Colour uses the lighting in the camera table. The normal shutter is 1/60 s centred on the sample. The two close flight sheets use 1/2000 s for both passes to resolve the outer feathers. The numbered and film cameras retain the normal shutter. The engine blurs translation and holds orientation through each exposure.

Read panels A–H in four rows of two, left to right. In sheets 1–5 the four names in each group take the suffixes `-face`, `-oblique`, `-join`, `-detail`, in that order. All are at time zero, 12 spp, −0.63 EV in clay and +0.19 EV in colour. Each panel is 560 pixels wide.

| Sheet | A–D | E–H |
| --- | --- | --- |
| [1 clay](../../out/scratch/animals-r1/clay/01-market.png) · [colour](../../out/scratch/animals-r1/colour/01-market.png) | `animals-donkey` | `animals-lead` |
| [2 clay](../../out/scratch/animals-r1/clay/02-stair.png) · [colour](../../out/scratch/animals-r1/colour/02-stair.png) | `animals-stair` | `animals-pack` |
| [3 clay](../../out/scratch/animals-r1/clay/03-flock.png) · [colour](../../out/scratch/animals-r1/colour/03-flock.png) | `animals-goat` | `animals-horn` |
| [4 clay](../../out/scratch/animals-r1/clay/04-fodder.png) · [colour](../../out/scratch/animals-r1/colour/04-fodder.png) | `animals-browse` | `animals-verge` |
| [5 clay](../../out/scratch/animals-r1/clay/05-gull.png) · [colour](../../out/scratch/animals-r1/colour/05-gull.png) | `animals-gull` | `animals-plumage` |

Checks 6–8 use 8 spp, −0.61 EV in clay, +0.15 EV in colour except for the two context sheets at 0 EV in colour. Motion panels are 520 pixels wide, context panels 640. Divide the frame number by 30 for seconds. The numbered stills are at time zero. An `animals-f` view copies the corresponding `sampleFilm` lens, eye, aim, lighting and camera velocities.

| Sheet | Row or panel order |
| --- | --- |
| [6a clay](../../out/scratch/animals-r1/clay/06-01-hand.png) · [colour](../../out/scratch/animals-r1/colour/06-01-hand.png) | `animals-lead-oblique` and `animals-stair-face` at frames 516, 586, 620, 666 down the rows |
| [6b clay](../../out/scratch/animals-r1/clay/06-02-feed.png) · [colour](../../out/scratch/animals-r1/colour/06-02-feed.png) | `animals-browse-face` and `animals-horn-face` at the same four times |
| [7 clay](../../out/scratch/animals-r1/clay/07-flight.png) · [colour](../../out/scratch/animals-r1/colour/07-flight.png) | `animals-gull-face` at zero, then `animals-wing6`, `animals-wing18`, `animals-wing23`, `animals-wing31`, `animals-wing44`, `animals-wing58`, `animals-wing72` at the named frame numbers |
| [8a clay](../../out/scratch/animals-r1/clay/08-01-street.png) · [colour](../../out/scratch/animals-r1/colour/08-01-street.png) | `3`, `animals-f576`, `animals-f648`, `animals-f719`, `4`, `animals-f504`, `animals-f575`, `7` |
| [8b clay](../../out/scratch/animals-r1/clay/08-02-sea.png) · [colour](../../out/scratch/animals-r1/colour/08-02-sea.png) | `1`, `animals-f0`, `animals-f108`, `animals-f215`, `8`, `animals-f1656`, `animals-f1764`, `7` |

### Additional angles

Panel 1D adjusts the aim to leave the handler clear of the camera. [9 clay](../../out/scratch/animals-r1/clay/09-fittings.png) and [9 colour](../../out/scratch/animals-r1/colour/09-fittings.png) show the stair landing, grip, both packed jars and the two ends of the market sling in three rows of two. These six panels use 560 pixels each, time zero, 12 spp, 1/60 s, +0.17 EV in clay and +1.08 EV in colour to look into the shadows. Apply the following overrides to the registered views in both passes.

| Panel | Camera | Overrides |
| --- | --- | --- |
| 1D | `animals-donkey-detail` | `--target -3.147,16.298,58.111` |
| 9A | `animals-stair-oblique` | `--pos 100.48,20.52,28.46 --target 101.93,20.22,24.23 --vfov 29` |
| 9B | `animals-stair-detail` | `--pos 102.065,20.576,25.432 --target 102.252,20.39,25.09 --vfov 24` |
| 9C | `animals-stair-detail` | `--pos 102.17,21.18,23.52 --target 102.025,20.507,23.898 --vfov 44` |
| 9D | `animals-stair-detail` | `--pos 100.796,21.089,24.468 --target 101.07,20.513,23.986 --vfov 44` |
| 9E | `animals-pack-join` | `--pos -4.642,15.397,59.141 --target -4.162,15.836,58.513 --vfov 37` |
| 9F | `animals-pack-detail` | `--pos -4.024,16.77,58.475 --target -3.845,16.246,58.356 --vfov 32` |

### Reading the context sheets

The [comparison](../../out/scratch/animals-r1/comparison.png) places the original references on the left and the colour panels 8aA and 8aE on the right. From the top left, the 256 × 192 reference crops start at (936, 400) in ref3 and (1112, 452) in ref4. The 196 × 147 render crops start at (694, 422) and (804, 322) in their respective 1280 × 720 images. Each tile displays at 420 pixels wide. The [statistics](../../out/scratch/animals-r1/stats.txt) give mean luma 140.36 and 102.09 across the first row, 127.76 and 67.99 across the second. The dark colonnade and the foreground cart fill much of the first crop. The stair landing lies in deep shade, with less separation of coat, pannier and wall than in ref4. These are six-module checks. Recheck the lighting and occlusion in the assembled city.

Panels 6aA, C, E and G follow the moving head and the hanging line. The feet stay planted while the animals wait. At high magnification the coat resolves into individual tapered locks. The two goats in 6b show different feeding phases. In 8aH and 8bH the road is too distant to resolve the goats. Use sheets 3 and 4 to inspect the verge. In 8bA look low to the right over bright water. In 8bE the birds are small by the left peak. In 8bF–G they cross the sky above the centre. Panels 7D–F show the wrist transition, where the coverts turn in relatively stiff groups.

## Inventory key

Each panel refers to both the clay and colour links above. Camera stems use the same four suffixes.

| Inventory label | Object, construction and contact | Camera stems | Panels | Numbered context |
| --- | --- | --- | --- | --- |
| `animals.donkey` | Two pack animals. Follow the hock into the hoof, the mane to the poll and the switch behind the breeching. | `animals-donkey`, `animals-stair`, `animals-lead` | 1A–F, 2A–D, 6aA–H | 3, 4 |
| `animals.halter` | Stitched nose and cheek pieces, bronze eyes and the splice on the near side | `animals-donkey`, `animals-lead` | 1B, 1D–F, 1H | 3, 4 |
| `animals.lead` | Slack between muzzle and fingers, horizontal grip and whipped end | `animals-lead`, `animals-stair` | 1B, 1E–H, 2D, 6aA, C, E, G, 9A–B | 3, 4 |
| `animals.packsaddle` | Wool pad, curved trees, horns and ties. The girth passes under the barrel. Fore and hind straps resist movement on the stairs. | `animals-pack`, `animals-stair`, `animals-donkey` | 1A–B, 2A–B, 2D–H, 9C–F | 3, 4 |
| `animals.pannier` | Woven floors, stakes, 39 alternating rows, bound rims, packing straw and leather slings led beneath the baskets | `animals-pack`, `animals-stair` | 2A–B, 2D–H, 9A, 9C–F | 3, 4 |
| `animals.jars` | Two footed jars, seated in straw on the woven floors on the stair | `animals-stair` | 2A–B, 2D, 9C–D | 4 |
| `animals.sacks` | Gathered necks of tied sacks projecting between the slings on the market animal | `animals-pack`, `animals-donkey` | 1A, 2E–F, 2H, 9F | 3 |
| `animals.goat` | Three animals on the north bank. Cloven feet, short raised tails, ridges and points on the horns, beards and jaw movements | `animals-goat`, `animals-horn`, `animals-verge` | 3A–H, 4E–H, 6bA–H | 7, western road |
| `animals.browse` | Rooted stems with paired surfaces on each leaf, broken sprigs carried in the mouth | `animals-browse`, `animals-horn`, `animals-verge` | 4A–F, 3H, 6bA–H | 7, western road |
| `animals.gull` | Nine seabirds. Look for the leading edge, overlapping flight feathers and coverts, markings, tail fan, bill and tucked webbed feet. | `animals-gull`, `animals-plumage`, tracking cameras above | 5A–H, 7A–H, 8bA, C, E–G | 1, 8 |

## Reproduce on the development pod

Run inside a slotted `ops/remote` call. The example rebuilds the cache and reproduces sheet 1. Use the camera groups above for the other panels. For each motion or film camera also pass `--time` with the frame divided by 30. The high shutter speed applies only to sheets 5 and 7.

```sh
B=build/animals-r1
O=out/scratch/animals-r1
mkdir -p "$B" "$O/clay" "$O/colour"
flock build/build.lock cmake --build build -j10
POLIS_ANIMALS_CHECK=1 ./build/render --only terrain,agora,market,potters,animals,life \
  --cache "$B/final.bin" --inventory "$O/labels.tsv" --list-cameras "$O/views.tsv" 2>"$O/checks.txt"
V=animals-donkey-face,animals-donkey-oblique,animals-donkey-join,animals-donkey-detail
V=$V,animals-lead-face,animals-lead-oblique,animals-lead-join,animals-lead-detail
./build/render --load "$B/final.bin" --shot "$V" --quality preview --spp 12 \
  --clay --exposure -.63 --out "$B/clay"
./build/render --load "$B/final.bin" --shot "$V" --quality preview --spp 12 \
  --exposure .19 --out "$B/colour"
./build/render --load "$B/final.bin" --shot animals-donkey-detail --target -3.147,16.298,58.111 \
  --quality preview --spp 12 --clay --exposure -.63 --out "$B/clay/shotanimals-donkey-detail.png"
./build/render --load "$B/final.bin" --shot animals-donkey-detail --target -3.147,16.298,58.111 \
  --quality preview --spp 12 --exposure .19 --out "$B/colour/shotanimals-donkey-detail.png"
for p in clay colour
do
  ./build/analyze sheet "$O/$p/01-market.png" 2 560 \
    "$B/$p"/shotanimals-{donkey,lead}-{face,oblique,join,detail}.png
done
```

## Round 2 · Four footfalls on the landing

The donkey on the potters' stair now walks 338 mm within the level pad. The feet advance in the order fore −X, hind +X, fore +X, hind −X, where +X is the handler's side. This is a single cautious stride beside a waiting handler. The animal backs during the unseen return of its eight-second cycle. The market donkey adjusts one foot at a time. Both keep the same handler and palm anchors. The [source](../../src/world/animals.cpp) and this record are the changed files.

### Round 2 inspection key

Use the paired links in the table for review. Panels run left to right, then down. Prefix each camera name with `animals-` except the five numbered views. Frame zero is the still. Other times are frame / 30 seconds. The three film samples `f504`, `f540` and `f575` copy the moving lens exactly. The second and third columns of that sheet keep fixed eyes as the baskets approach. The hand and the leading legs have their own fixed-eye sequences.

| Set | Clay and colour | Frames | Camera order | Columns × panel width | EV clay / colour | Exposure |
| --- | --- | --- | --- | --- | --- | --- |
| A | [clay](../../out/scratch/animals-r2/clay/context.png) · [colour](../../out/scratch/animals-r2/colour/context.png) | 0 | 1, 3, 4, lane, 7, 8 | 3 × 392 | −0.51 / 0 | 1/60 s |
| B | [clay](../../out/scratch/animals-r2/clay/lane.png) · [colour](../../out/scratch/animals-r2/colour/lane.png) | 504, 540, 575 | f504, follow, cross. Substitute f540 then f575 in column 1 | 3 × 393 | −0.43 / +0.10 | 1/60 s |
| C | [clay](../../out/scratch/animals-r2/clay/lead.png) · [colour](../../out/scratch/animals-r2/colour/lead.png) | 504, 540, 575 | pull, clasp, pair | 3 × 388 | +0.13 / +0.89 | 1/60 s |
| D | [clay](../../out/scratch/animals-r2/clay/walk.png) · [colour](../../out/scratch/animals-r2/colour/walk.png) | 498, 507, 518, 527, 538, 548, 558, 568, 578 | stride for all nine | 3 × 422 | +0.20 / +0.98 | 1/300 s |
| E | [clay](../../out/scratch/animals-r2/clay/contact.png) · [colour](../../out/scratch/animals-r2/colour/contact.png) | 504, 568, 0 | four, trail in the first two rows. Then cloven, knot-side | 2 × 376 | +0.17 / +0.90 for rows 1–2, −0.59 / +0.16 for row 3 | 1/300 s then 1/60 s |
| F | [clay](../../out/scratch/animals-r2/clay/trade.png) · [colour](../../out/scratch/animals-r2/colour/trade.png) | 0 | donkey-face, donkey-oblique, earing, lead-join, knot, coronet, pack-oblique, pack-join, cinch | 3 × 380 | −0.59 / +0.16 | 1/60 s |
| G | [clay](../../out/scratch/animals-r2/clay/gear.png) · [colour](../../out/scratch/animals-r2/colour/gear.png) | 540 | stair-detail, tree, jars, sling, stair-oblique, trail | 3 × 378 | +0.12 / +0.79 | 1/60 s |
| H | [clay](../../out/scratch/animals-r2/clay/grass.png) · [colour](../../out/scratch/animals-r2/colour/grass.png) | 0 | lane, goat-face, nibble, horn-face, horn-join, goat-join | 3 × 374 | −0.60 / +0.06 | 1/60 s |
| I | [clay](../../out/scratch/animals-r2/clay/nibble.png) · [colour](../../out/scratch/animals-r2/colour/nibble.png) | 53, 67, 83 | goat-face, nibble, goat-join. Then goat-face, goat-detail, goat-join. Then browse-face, chew, goat-join | 3 × 381 | −0.54 / +0.02 | 1/300 s |
| J | [clay](../../out/scratch/animals-r2/clay/bank.png) · [colour](../../out/scratch/animals-r2/colour/bank.png) | 53, 73, 83 | cloven, goat-face | 2 × 380 | −0.46 / +0.31 | 1/300 s |
| K | [clay](../../out/scratch/animals-r2/clay/flight.png) · [colour](../../out/scratch/animals-r2/colour/flight.png) | 0, 31, 44, 58 | gull-face, gull-join, plumage-detail. Then wing, wrist, axil with the frame appended to each name | 3 × 356 | −0.46 / −0.22 | 1/2000 s |
| L | [clay](../../out/scratch/animals-r2/clay/spray.png) · [colour](../../out/scratch/animals-r2/colour/spray.png) | 108, 136, 159 | water, touch with the frame appended to each name | 2 × 381 | −0.39 / −0.15 | 1/2000 s |
| M | [clay](../../out/scratch/animals-r2/clay/joint.png) · [colour](../../out/scratch/animals-r2/colour/joint.png) | 504, 540, 575 | four, trail, fingers | 3 × 376 | +0.11 / +0.93 | 1/300 s |

### What carries the load

| Inventory label | Panels in both passes | Connection and motion | Numbered context |
| --- | --- | --- | --- |
| `animals.donkey` | B2–3, B5–6, B8–9, C3,6,9, D1–9, E1–4, F1–3,6,8–9, G5–6, M1–2,4–5,7–8 | Shoulder and hip follow the barrel. Knees and hocks flex in opposite directions. Look for heel lift, scuffed walls and trailing fetlock hair in E. The ears turn independently. | 3, 4 |
| `animals.halter` | C1,4,7, F2,5, E6 | Nose band and cheek strap on the moving bronze ring | 3, 4 |
| `animals.lead` | B3,6,9, C1–9, E6, F2,4–5, M3,6,9 | A spliced eye, a line of changing sag and three laid strands entering the leather stop horizontally. The free fall continues beyond the hand. | 3, 4 |
| `animals.packsaddle` | G1–5, F7–9, D1–9 | Curved wooden trees compress the pad and the coat. The centre girth indents the barrel. | 3, 4 |
| `animals.pannier` | G1–5, F7, B2,5,8 | Two leather slings loop below each floor. Ties above the rim return to the horns. The loaded baskets swing about the two lashings. | 3, 4 |
| `animals.jars` | G1–3, B2,5,8 | Upright in straw, supported inside the slings. Recheck both jars in round 1 panels 9C–D. | 4 |
| `animals.sacks` | F1–2,7 | Tied sacks of unequal height moving with the market baskets. Round 1 panel 2H shows the gathered opening. | 3 |
| `animals.goat` | H1–6, I1–9, J1–6, E5 | A turning ruff bridges shoulder and neck. Look along the horns to their roots, across the lid to the horizontal pupil and down to the cloven feet. The reverse view J shows a forefoot lifting against the light stone. | 7, road detail A4 |
| `animals.browse` | H2–5, I1–2,4–5,7–8, J2,4,6 | Cupped leaves supported by veins. The stem caught under the upper lip lifts away from the rooted shoots. | 7, road detail A4 |
| `animals.gull` | K1–12, L1–6 | Upper and lower contour feathers overlap the arm. The wrist fan closes under the primaries on recovery. A second bird opens its feet and brakes at the water. | 1, 8 |

### Builds, checks and limits

All views use the module seed `0xa562b915`, render seed 42, two indirect bounces and default denoising. A and B use 1072 × 603, 9 spp. C–M use 960 × 540, 8 spp. Run `flock build/build.lock cmake --build build -j10` and construct caches with `POLIS_ANIMALS_CHECK=1` inside CPU-only `ops/remote --noslot` calls. Use slotted `ops/remote` for the paired views. Render clay first with `--clay` and then colour using each camera's lighting. The shutter is centred. Short exposures in the close studies separate the legs and outer feathers. The [timings](../../out/scratch/animals-r2/timings.txt) include PNG writing. On the shared RTX A4500 the three camera frames in B took 0.588, 0.624 and 0.624 seconds in clay, 0.715, 0.746 and 0.748 in colour, excluding loading.

- A and M use the retained whole city, `build/animals-r2/full.bin`. [Build and contact survey](../../out/scratch/animals-r2/full.txt), [labels](../../out/scratch/animals-r2/full-labels.tsv), [cameras](../../out/scratch/animals-r2/full-views.tsv). The last two files extract the animal rows. This build took 113.461 s for 57,667,374 triangles, 2,058,007 placements and 84 lamps. The animals account for 1,614,784 unique triangles and 379 placements.
- B uses the whole city just before the last adjustment to the roots of the gull's shoulder feathers. [Build](../../out/scratch/animals-r2/city2.txt), [labels](../../out/scratch/animals-r2/latest-labels.tsv), [cameras](../../out/scratch/animals-r2/latest-views.tsv). The counts are identical. Reproduce B with the retained cache.
- C–I use `--only terrain,potters,agora,market,animals,life` before the final wing passes. [Build and probe results](../../out/scratch/animals-r2/contacts.txt), [labels](../../out/scratch/animals-r2/labels.tsv), [cameras](../../out/scratch/animals-r2/views.tsv). For E5, E6 and F5 use the new camera registrations listed above, which reproduce overrides on the earlier cache. The three overrides respectively used `--pos -221.611,17.988,46.310 --target -221.299,17.789,46.747 --vfov 34`, `--pos -2.764,16.01,57.442 --target -2.981,16.025,57.740 --vfov 22` and `--pos -2.932,16.154,57.382 --target -2.986,16.022,57.735 --vfov 23`.
- J–L use `--only terrain,animals`. The [goat check](../../out/scratch/animals-r2/sea.txt) uses [these labels](../../out/scratch/animals-r2/sea-labels.tsv) and [angles](../../out/scratch/animals-r2/sea-views.tsv). The [final wing check](../../out/scratch/animals-r2/water.txt) uses [these labels](../../out/scratch/animals-r2/water-labels.tsv) and [angles](../../out/scratch/animals-r2/water-views.tsv).

For example, run the following on the development pod with a GPU slot for the two passes of B4–6.

```sh
B=build/animals-r2
C=animals-f540,animals-follow,animals-cross
./build/render --load "$B/full.bin" --shot "$C" --time 18 --w 1072 --spp 9 \
  --clay --exposure -.43 --out "$B/inspect-clay"
./build/render --load "$B/full.bin" --shot "$C" --time 18 --w 1072 --spp 9 \
  --exposure .10 --out "$B/inspect-colour"
```

The 44 sections in the moving span divide its arc length equally, with the end tangent along the stop. At 1,800 frame centres the separation of adjacent ends on both leads stayed below 0.047 mm and the grip error below 0.023 mm. The landing span varied from 607.575 to 607.842 mm. The market span varied from 761.445 to 761.643 mm. The check covers the centreline. It cannot establish finger pressure. The handler's feet remain in place during the donkey's approach. The `life` builder owns those poses, the hands and the stop.

The survey compares an interpolated point beneath each planted toe to its intended rest point. Peak deviations are 0.016 mm on stone, 0.215 mm in the market and 0.201 mm on the verge, rounded up. At the two ends of each step the bearing rims sit about 3.5 mm into the stair or 7 mm into the dust. Thin grit, the entire rim and individual hairs are outside this measurement. J shows the verge hoof against a near rock. The ground model follows the soil tangent and does not resolve contact with every small loose stone.

Compared with [the assembled street](../../out/scratch/assembly60/pair-4.png) and [the rehearsal](../../out/scratch/rough/animatic-2.png), the space between the two panniers now shifts with the lumbar roll. The animal stays below the opening to the ships. Its hind legs still overlap when viewed along the spine. Read D beside B. The [market](../../out/scratch/assembly60/pair-3.png) has very little lateral space between the muzzle and the cart. The hand, jar bases, birds and roadside shoots are too small or hidden for a construction check in the numbered views.

The goat carries a bitten stem throughout its cycle. There is no simulation of tearing the rooted plant. The wrist has three intermediate rows turning through one quarter, one half and three quarters of the hand angle. The individual vanes stay rigid. The outer bird checks its flight with a brief water landing. At the sampled phases its lowest ankle is 5.48 mm below the mean sea plane and its lowest measured wingtip is 348 mm above it. Surface ripples come from the existing sea model. There is no separate splash emitter or sustained floating phase.
