# Camera checks on the assembled city

## Round 12 · The offering shutter

**Use 120° for the offering only, frames 1152–1259. Keep 180° elsewhere.** On the approach, the middle column separates the wrist from the bowl and the foot from its support. The quiet beat at 1224 stays sharp across all three columns. The 90° exposure gives the rim a little more definition, at greater risk of judder in the moving paving and flutes. At the gateway the painted portal already reads at 180°. Keep the fast diagonal rail soft.

Read the [wide views](../../out/scratch/director-r12/whole-clay.png), [details](../../out/scratch/director-r12/detail-clay.png) and [contacts](../../out/scratch/director-r12/close-clay.png) in clay first. Then compare the [wide views](../../out/scratch/director-r12/whole-colour.png), [details](../../out/scratch/director-r12/detail-colour.png) and [contacts](../../out/scratch/director-r12/close-colour.png) in colour. Every row runs **180°, 120°, 90°** from left to right at 30 fps (1/60, 1/90 and 1/120 s). The wide panels are 432 pixels across. The other sheets retain the original pixels, with crop origins from top left.

| Frame | Detail 368 × 280 | Contact 336 × 220 | Median whole-view trail in pixels at 180° / 120° / 90° |
| --- | --- | --- | --- |
| 1008 | (417,440) leaves and stair | (441,73) gable | 4.77 / 3.18 / 2.38 |
| 1038 | (466,121) painted portal | (109,447) near rail | 9.06 / 6.04 / 4.53 |
| 1188 | (581,440) bronze enters | (944,467) attendant with bowl | 8.50 / 5.66 / 4.25 |
| 1206 | (442,184) wrist and bowl | (387,436) plinth | 8.31 / 5.54 / 4.16 |
| 1224 | (423,65) face and rim | (398,428) plinth and paving | 0.48 / 0.32 / 0.24 |
| 1251 | (390,110) wrist and rim | (334,500) feet and base | 7.77 / 5.18 / 3.89 |

The [measurement log](../../out/scratch/director-r12/trace.log) samples the visible surface every eight pixels on both axes and excludes sky and cast. Project each sampled point as fixed at both ends of the exposure using the camera velocities. The median trail on the bronze at 1251 falls from 7.41 to 4.94 pixels with the selected shutter. At 1224 even the widest shutter gives only 0.56 pixels. Small details can miss the sampling grid.

At 1038, assuming constant projected speed for one frame, the fastest tenth of samples move about 55 pixels or more. At the threshold of this group, a 120° shutter would leave about 36.5 pixels of travel between exposures, up from 27.4 at 180°. These estimates flag a risk of uneven motion. The six isolated instants cannot establish playback cadence.

The [C++ study](../../out/scratch/director-r12/shutter.cpp) updates the [closing assembly](../../out/scratch/closing/inputs.txt) at the same frame centre with each of the three shutter lengths. The 1280 × 720 renders used eight samples in clay at −0.75 EV and twenty in colour at 0 EV, three bounces, seed 42 and denoising. [Elapsed time](../../out/scratch/director-r12/trace.time) was 33.304 s on the RTX 4090 including loading the scene, measuring motion and writing individual images. The [contact cropper](../../out/scratch/director-r12/detail.cpp) uses the same images. The frozen diagnostics under `build/director-r12` use `build/closing/city.bin`.

```sh
POD=closing ops/remote 'build/director-r12/shutter'
POD=closing ops/remote --noslot 'build/director-r12/shutter pack && build/director-r12/detail 441 73 109 447 944 467 387 436 398 428 334 500'
```

The [film renderer](../../src/film.cpp) selects the shutter from the absolute frame number for the first frame and each asynchronous update. The initial renderer setup and all director checks retain the 180° exposure. The receipt includes both exposure lengths and the exact override interval, alongside the executable and scene fingerprints. The study precedes integration. Check both joins in the scored run.

## Round 11 · The raised hand

**Late 1 is the selected path.** The greeter's hand crossed a dark opening beneath an awning. Delaying the camera lift to bar 10 preserves the fruit, cart wheel and distant temple through frame 648. The camera then rises 2.18 m to separate the hand from the awning. The cart and produce occupy less of the final view. Late 4 also clears the background but brings more of the folded red shade into the left edge and turns faster.

| Study | Clay first | Matched colour | Columns from left | Rows from top |
| --- | --- | --- | --- | --- |
| Initial comparison | [Market](../../out/scratch/director-r11/market-clay.png) | [Market](../../out/scratch/director-r11/market-colour.png) | Previous, early 1, early 4, early 5 | 648, 675, 688, 696, 703, 708, 714, 719, 720 |
| Cut at source scale | [Hand](../../out/scratch/director-r11/hand-clay.png) | [Hand](../../out/scratch/director-r11/hand-colour.png) | Same four, 173 × 176 at (222,172) | 696, 703, 708, 714, 719, 720 |
| Timing of lift | [Market](../../out/scratch/director-r11/lift-clay.png) | [Market](../../out/scratch/director-r11/lift-colour.png) | Early 1, early 4, **late 1**, late 4 | 648, 675, 688, 696, 708, 719 |
| Final approaches | [Hand](../../out/scratch/director-r11/raise-clay.png) | [Hand](../../out/scratch/director-r11/raise-colour.png) | **Late 1**, late 4, 196 × 190 at (212,152) | 696, 708, 719 |

The [late survey](../../out/scratch/director-r11/late-dynamic.log) updates the [closing assembly](../../out/scratch/closing/inputs.txt) at every frame from 576 to 719. Variant 0 is the previous camera, variant 1 the selected lift. From 690 through 719, at shutter centre and both limits, cast five rays behind the moving palm of the greeter in `life.walkers`. Sample the centre, 8 cm to either side and 10 cm above and below, starting 1.25 m beyond the hand. The first surface is `agora.earth` or `agora.aprons` on all 450 rays for late 1 and late 4, up from 50 for the previous path. This measures background separation. Inspect the crops for the silhouette of the fingers and arm.

Late 1 peaks at 1.403 m/s and 9.800°/s, late 4 at 1.563 m/s and 10.366°/s. The closest surface is `market.madder` at 0.9586 m on frame 576. Across the trial paths, the nearest head within the frame including a 20 cm guard is 10.641 m away among 358 people. The [selected keys](../../src/world/cameras.cpp) take the incoming position and velocity of both eye and aim at 648. Only 649–719 change. The right palm at 719 keeps its 4K mark (1681.55,1137.49). Frame 720, the 22–28 mm zoom and the score clock are unchanged.

The [early](../../out/scratch/director-r11/trial.cpp) and [late](../../out/scratch/director-r11/late.cpp) trials used the previous cameras with `build/closing/city.bin` and its cast log. Both used 768 × 432, six samples in clay at −0.75 EV, then twelve in colour at 0 EV, three bounces and a 1/60 s shutter. The [first trace](../../out/scratch/director-r11/trial-frames.log) took [19.787 s](../../out/scratch/director-r11/trial-trace.time) and the [second](../../out/scratch/director-r11/late-frames.log) took [11.892 s](../../out/scratch/director-r11/late-trace.time) on the 4090. The [early survey](../../out/scratch/director-r11/dynamic.log) took [37.819 s](../../out/scratch/director-r11/dynamic.time), the late survey [37.331 s](../../out/scratch/director-r11/late-dynamic.time). These figures cover the study. The full integrated sweep is separate. The frozen diagnostic can repeat the selected comparison with the following commands.

```sh
POD=closing ops/remote --noslot 'build/director-r11/late dynamic'
POD=closing ops/remote 'build/director-r11/late proof 1 4'
```

## Round 10 · One beat for the bronze

**C is the selected path.** Read the [B and C views](../../out/scratch/director-r10/bc-clay.png) and [detail crops](../../out/scratch/director-r10/push-clay.png) in clay first, then the [same views](../../out/scratch/director-r10/bc-colour.png) and [crops](../../out/scratch/director-r10/push-colour.png) in colour. C is on the right. These isolated views use the [closing assembly](../../out/scratch/closing/inputs.txt), with the [placement labels](../../out/scratch/closing/labels.tsv) `sculpture.libation` for the figure, `sculpture.libation.base` for the pedestal and `sculpture.libation.phiale` for the bowl.

| Row | B and C views | What to follow |
| --- | --- | --- |
| 1–2 | 1188, 1206 | The eaves lift away. The base enters as the procession passes right. |
| 3–5 | 1215, 1224, 1233 | In C the figure fills about seven tenths of the frame height for the beat around bar 18. The remaining worshipper stays near the right edge. |
| 6–10 | 1241, 1246, 1251, 1254, 1258 | The two approaches converge on the hand. Compare the blur on the face and wrist in row 8. These five times also appear in order in the crops at (180,80), 284 × 288, at source scale. |

Round 9 kept the bowl centred across the cut but cropped the plinth on the approach. The first study compared that path with **A**, lowering only the aim, and **B**, slowing both the eye and the turn. See the [approach](../../out/scratch/director-r10/approach-clay.png) and [details](../../out/scratch/director-r10/detail-clay.png) in clay, then the [approach](../../out/scratch/director-r10/approach-colour.png) and [details](../../out/scratch/director-r10/detail-colour.png) in colour. Columns are round 9, A, B. Rows are 1152, 1188, 1206, 1215, 1224, 1233, 1241, 1251, 1259. Details show 1224, 1233 and 1241 cropped to 278 × 432 at (208,0). B gives the figure more space and time, then advances quickly through 1251.

In C the full figure comes into view earlier. The eye eases around the downbeat at 1224, leaving 26 frames from 1233 to 1259 to approach the hand. The [motion comparison](../../out/scratch/director-r10/motion.log) projects the start and end of each shutter onto the 768 × 432 gate. From 1233 onward the peak turn drops from 41.32°/s in B to 23.99°/s in C. At 1251, motion of the bowl centre during the shutter falls from 4.13 px to 2.90 px. The tradeoff is the faster early sweep, peaking at 39.40°/s on the way around the colonnade. Some motion blur remains.

### Measurement and repeatability

The [animated survey](../../out/scratch/director-r10/c3-dynamic.log) updated the whole city for every frame of the 108-frame approach. In this log 0 is round 9, **1 is C** and 2 is B. The survey projected every vertex of the figure, base and bowl at both shutter limits and at the centre. C keeps at least 5% clearance to all four edges for 34 consecutive frames, 1203–1236. Over 1215–1233 the minimum headroom is 12.21%, minimum room beneath the plinth 9.43% and height range 68.53–78.36%. The camera clears `acropolis.curtain` by 1.6235 m at its nearest approach. All 36 centre rays from 1224 through 1259 reach the bowl first. The closest guarded living head on the approach is 13.852 m away. Separately, [life round 7](../../out/scratch/life-r7/measure.txt) moves the nearest guarded head in still 5 to 14.875 m.

The [first trial](../../out/scratch/director-r10/third.cpp) and [B/C trial](../../out/scratch/director-r10/c3.cpp) use the round 9 endpoints including velocities. The [selected path](../../src/world/cameras.cpp) stores them at shutter centres 1152 and 1259, with shared velocities at 1200, 1215 and 1233. The 35 mm lens, 15 shots, two holds and score clock stay fixed. These measurements use the temporary study. Verify the integrated source with `director_check` on the complete assembly and compare the early and late motion in the scored rehearsal.

The [first](../../out/scratch/director-r10/third-frames.log) and [second](../../out/scratch/director-r10/c3-frames.log) traces used six samples in clay at −0.75 EV then twelve in colour at 0 EV, three bounces, denoising and a centred 1/60 s shutter. The 4090 runs took [23.112 s](../../out/scratch/director-r10/third-trace.time) and [18.571 s](../../out/scratch/director-r10/c3-trace.time). The corresponding animated surveys took [32.248 s](../../out/scratch/director-r10/dynamic.time) and [31.800 s](../../out/scratch/director-r10/c3-dynamic.time). The frozen diagnostics on closing use `build/closing/city.bin` and its cast log. The second trace numbers B and C images 1 and 2 respectively, in sheet order.

```sh
POD=closing ops/remote --noslot 'build/director-r10/c3 dynamic'
POD=closing ops/remote 'build/director-r10/c3 proof 768 12'
```

## Round 9 · The bronze bowl and the two yards

Start with the clay **[corner and offering](../../out/scratch/director-r9/bronze-clay.png)**, **[east mole](../../out/scratch/director-r9/mole-clay.png)**, [details](../../out/scratch/director-r9/detail-clay.png) and [landing](../../out/scratch/director-r9/pair-clay.png). Compare the same frames in colour **[corner and offering](../../out/scratch/director-r9/bronze-colour.png)**, **[east mole](../../out/scratch/director-r9/mole-colour.png)**, [details](../../out/scratch/director-r9/detail-colour.png) and [landing](../../out/scratch/director-r9/pair-colour.png). These 24 isolated views use the [steps assembly](../../out/scratch/steps/inputs.txt) and its [placement labels](../../out/scratch/steps/labels.tsv). The cameras come from the revised [edit](../COMPOSITION.md), except for the last right-hand panel at the mole, which uses the previous still.

| Row | Corner and offering | East mole | Details at source scale, with upper left crop origins |
| --- | --- | --- | --- |
| 1 | 1151 and 1152 | 1655 and 1656 | Cornice at 1151 and 1152, both (719,210) |
| 2 | 1161 and 1170 | 1665 and 1674 | Bowl at 1259 and 1260, both (528,288) |
| 3 | 1188 and 1206 | 1692 and 1710 | Yard at 1655 and 1656, both (465,345) |
| 4 | 1215 and 1224 | 1728 and 1746 | Still 8 mast (0,0) and temple (1056,0) |
| 5 | 1242 and 1251 | 1764 and 1799 | Still 8 landing (218,360) and coiled bow line (0,576) |
| 6 | 1259 and 1260 | Still 8 and previous still 8 | |

The separate landing sheet shows the old view (696,352) and new view (231,344) above frames 1764 and 1799 at (231,344). All detail crops measure 224 × 144 on the original 1280 × 720 images. The [capture log](../../out/scratch/director-r9/final.txt) lists file, frame, light, seconds, width, samples, eye, aim, velocities, vertical angle, focus and lens radius. Six clay samples at −0.75 EV precede 18 colour samples at 0 EV. Seed 42, three bounces, denoising and a centred 1/60 s shutter. Total [trace run](../../out/scratch/director-r9/final.time) on the A40 took 72.430 s.

### Three cuts

* **1151 to 1152.** The 35 mm lens now starts west of the southeast corner of `temple.frieze`. The [heading](../../out/scratch/director-r9/slopes.log) moves from 50.25° to 25.92° east of north. The cornice falls right in both frames, at 13.44° and 6.56° to the horizontal. Its eastern end stays at (2494.45,844.79) at 4K as scale grows 3.063×. The court floor leaves the image on the cut. The turn past the flutes takes place in view.
* **1259 to 1260.** The bronze figure rises into view under the columns. Two three-beat arcs share tangents at 1206. The camera slows from 13.69 to 1.92 m/s over the shot. At the insert its heading changes by just 0.06°. The arm, bracelet and bowl grow together as the lens changes to 180 mm. The bowl centre stays at (1920,1080) through the 5.235× increase. Its flutes are still small at 1259. Check the approach to the bronze, the quick move past the people at right and the drop in whole-frame brightness during the insert in the scored rehearsal.
* **1655 to 1656.** Two different yards pass through (1731.97,1251.48). The view jumps from the big cargo ship to a smaller craft on the mole. The matching point is the spar height on the mast axis, with the actual roll of each hull. The cloth shapes and stay angles differ. The 28 mm lens slides right, opening the water below the sail. Pitch eases from 15.77° to 2.70° with less than a tenth of a degree of yaw. At the two-beat hold the hulls still rock and the light paths break on the water. [Mean luma](../../out/scratch/director-r9/stats.txt) falls from 155.77 to 103.64 across the cut and reaches 74.50 at 1764 and 74.48 at 1799. The exposure setting stays fixed.

Compare [reference 8](../../refs/ref8.png), the [early east mole](../../out/scratch/rehearsal/pair-8.png) and the nearer quays in [round 7](../../out/scratch/director-r7/sea-colour.png) and [round 8](../../out/scratch/director-r8/landing-colour.png). In the new view `ships.left` brings the jars, line and painted eye back into the lower left. The bow of `ships.right` faces it across open water. The left mast approaches the top border and the right mast lies outside the frame. The temple sits farther right than in the reference. The [sightline](../../out/scratch/director-r9/final-pre.txt) to `life.giver` reaches the figure at 120.97 m. The brazier and reflection are distinct there, but the exchange of grips is small and the moored work boat overlaps the lower figures.

### Coverage and limits

The [comparison](../../out/scratch/director-r9/final-pre.txt) with the preceding cameras found exactly 252 changed frames, 1152–1259 and 1656–1799, and only still 8. All other poses, velocities, optics and lighting agree exactly, including still 5 and the bowl to theatre cut. The comparison took [5.305 s](../../out/scratch/director-r9/final-pre.time). Its preliminary clearance pass uses static geometry. The [head check](../../out/scratch/director-r9/final-heads.txt) took [6.015 s](../../out/scratch/director-r9/final-heads.time). It followed all 358 actors at each shutter centre and both limits with a 0.20 m guard, without discounting occlusion. Minimum 9.064 m at frame 857 and 94.91 m for still 8.

The [animated check](../../out/scratch/director-r9/changed.log) used the [new registration](../../out/scratch/director-r9/changed.cpp) in memory over 2,399,625 placements. It covered all eight stills, 1060–1076, 1151–1260 and 1655–1799 in [87.452 s](../../out/scratch/director-r9/changed.time). Clearance after aperture and relative shutter motion was 1.404 m at `acropolis.curtain` on frame 1234 and 2.148 m above `harbour.moles` in still 8. All 51 gateway rays cleared the doorway. All 37 rays from 1224 through 1260 reached `sculpture.libation.phiale` first. All 145 mast rays met ship geometry. During the last glide the joint moved at most 25.70 pixels per frame at 4K and the largest change in its step was 1.19 pixels per frame squared. Speed peaked at 4.32 m/s, rotation at 5.20°/s.

The [permanent test](../../tests/director.cpp) retains the half-pixel limit on the greeting and cornice and extends it to bowl and yard. Measured errors in that order are 0.001, below 0.001, 0.017 and 0.013 pixels. It also checks the cornice direction, the bowl axis and first surface, and requires 2.5% clearance to the frame edges at the two temple crest marks throughout the dusk track. The smallest measured margin was 5.196%. Run `build/director_check` with the fresh cache path on the complete new assembly for all 1,800 centres. The tests here use the earlier cast, planting and effects in `build/steps/city.bin`.

### Lens studies and reruns

Each study has four columns in input order. The [aim solver](../../out/scratch/director-r9/aim.cpp) uses the preceding film camera to locate a mark in the 16:9 gate and solves for the new direction with upright verticals. Lettered views are trials. Use the paired sheets at the top for the final comparison.

| Inputs | Clay | Colour | What changed |
| --- | --- | --- | --- |
| [A00–23](../../out/scratch/director-r9/a.in) | [A](../../out/scratch/director-r9/a-clay.png) | [A](../../out/scratch/director-r9/a-colour.png) | A00 uses the previous lens. A17 restores the near boats. |
| [B00–19](../../out/scratch/director-r9/b.in) | [B](../../out/scratch/director-r9/b-clay.png) | [B](../../out/scratch/director-r9/b-colour.png) | Vary the height and distance to the smaller mast on 1656. |
| [C00–19](../../out/scratch/director-r9/c.in) | [C](../../out/scratch/director-r9/c-clay.png) | [C](../../out/scratch/director-r9/c-colour.png) | Cornice in rows 1–3 and bowl in rows 4–5. |
| [D00–15](../../out/scratch/director-r9/d.in) | [D](../../out/scratch/director-r9/d-clay.png) | [D](../../out/scratch/director-r9/d-colour.png) | D02 on the spar, D08 on the corner and D12 on the insert axis. |
| [First arcs](../../out/scratch/director-r9/e.in) | [E](../../out/scratch/director-r9/e-clay.png) | [E](../../out/scratch/director-r9/e-colour.png) | The final mast slips just outside the left edge. |
| [F00–11](../../out/scratch/director-r9/f.in) | [F](../../out/scratch/director-r9/f-clay.png) | [F](../../out/scratch/director-r9/f-colour.png) | F03–05 recover the mast without crowding the temple. |
| [Final arcs](../../out/scratch/director-r9/g.in) | [G](../../out/scratch/director-r9/g-clay.png) | [G](../../out/scratch/director-r9/g-colour.png) | Reduce peak rotation on the descent from 36.25°/s to 30.54°/s. |

Frozen diagnostics and the [frame list](../../out/scratch/director-r9/final.in) remain on studio. The probe uses the earlier [sampling harness](../../out/scratch/director-r3/probe.cpp) and the new [camera source](../../src/world/cameras.cpp).

```sh
POD=studio ops/remote --noslot '
  set -e
  b=build/director-r9
  c=build/steps/city.bin
  "$b/final-pre" "$c"
  "$b/final-heads" "$c" build/steps/city.log
  "$b/slopes"
  "$b/final-changed" "$c"
'
POD=studio ops/remote '
  set -e
  b=build/director-r9
  "$b/final-probe" build/steps/city.bin "$b/repeat" 1280 18 <out/scratch/director-r9/final.in
  "$b/analyze" stats "$b"/repeat-colour-*.png
'
```

## Round 8 · The greeting and the temple corner

Start with the [landing](../../out/scratch/director-r8/landing-clay.png), [turn](../../out/scratch/director-r8/turn-clay.png) and [details](../../out/scratch/director-r8/detail-clay.png) in clay. Compare the [landing](../../out/scratch/director-r8/landing-colour.png), [turn](../../out/scratch/director-r8/turn-colour.png) and [details](../../out/scratch/director-r8/detail-colour.png) in colour. Both passes use the same 33 isolated views of the [cityscape assembly](../../out/scratch/cityscape/inputs.txt) with the revised [cameras](../COMPOSITION.md). Each sheet has two columns. Compare the [theatre](../../refs/ref5.png), [dusk](../../refs/ref8.png), [square](../../refs/ref3.png) and [temple](../../refs/ref2.png) with the earlier route in round 7.

| Row | Landing | Turn | Detail pair, with crop origins |
| --- | --- | --- | --- |
| 1 | Stills 5 and 8 | 1008 and 1026 | Still 5 spectators (482,521) and chorus (646,342) |
| 2 | 576 and 648 | 1044 and 1056 | 719 and 720 at (452,310) |
| 3 | 696 and 718 | 1065 and 1066 | 1008 rock and stair (250,244), 1066 traveller (500,345) |
| 4 | 719 and 720 | 1067 and 1068 | 1151 and 1152 at (725,205) |
| 5 | 721 and 736 | 1080 and 1102 | 1656 mast (302,56), 1764 mast (170,79) |
| 6 | 1655 and 1656 | 1120 and 1144 | 1656 exchange (799,400), 1764 exchange (696,360) |
| 7 | 1692 and 1728 | 1151 and 1152 | |
| 8 | 1764 and still 8 again | 1188 and 1224 | |
| 9 | | 1259 and 1260 | |

Details are 210 × 152 windows at the original scale of these 1280 × 720 traces. The first [pose log](../../out/scratch/director-r8/final.txt) gives the ordering, lighting, seconds, width, sample count, eye, aim, velocities, full vertical field, focus and lens radius. The [quay log](../../out/scratch/director-r8/quay.txt) supersedes still 8 and frames 1692, 1728 and 1764. The sheets above include those replacements. Seed 42, three indirect bounces, denoising, centred 1/60 s shutter, six clay samples at −0.75 EV then 14 colour samples at 0 EV. A40 elapsed time was [79.204 s](../../out/scratch/director-r8/time.log) plus [23.634 s](../../out/scratch/director-r8/quay.time) for the last four views. [Mean and median luma](../../out/scratch/director-r8/stats.txt) were 129.69 and 144 for still 5, 71.19 and 53 for still 8.

### What changed along the route

* **From the seats.** The 3.6 m lift puts the near `life.spectator` group wholly inside the lower edge. The curve of `theatre.benches` now encloses the rehearsal, with open water and the island above the roof. The performers are smaller. The central stair, leader and outer group remain separated. Check the stage posts and the lower aisle in landing row 1. [Placement labels](../../out/scratch/cityscape/labels.tsv) apply throughout.
* **The right hand.** The 22 mm market view holds for two beats. A six-beat zoom to 28 mm keeps fruit on the left, wheel on the right and a strip of ground below the mantle. Follow `life.walkers` into `life.leader`. On the same [palm mark](../../out/scratch/director-r8/hands.log), 120 mm along the fingers, the two shots meet at (1681.55,1137.49) in the 4K gate. Local scale increases by 25%. The first hand appears against a dark wall above the awning. The next is brighter against the seats. Look for the slight change in forearm angle.
* **Arrival at the gate.** At 1008 the view begins 22.3 m farther south. `acropolis.turns` shows both diagonals, the cliff, the door and the temple behind. By 1044 the [heading](../../out/scratch/director-r8/frame.log) is within 3° of north. The lift is fast, reaching 20.04 m/s, with visible blur on near stone. The opening stays clear as the [traveller](../../out/scratch/director-r8/entry.log) crosses it. At 1065–1068 [whole-frame luma](../../out/scratch/director-r8/transition.log) rises 93.24 → 102.21 → 111.48 → 120.36 as the jambs leave frame. The 240 × 144 window at (502,338) stays within 146.63–146.77. Neither interior frame departs from the mean of its neighbours by more than 0.20 overall or 0.07 in the window.
* **One corner, two scales.** After the continuous join at 1080 the traveller exits left. The camera follows the south colonnade eastward. At 1151–1152 the near corner of `temple.frieze` has a [survey mark](../../out/scratch/director-r8/corner.log) at (97.55,96.25,−80.45). The 24 mm and 43 mm shots put it at the same (2494.45,844.79) on a 4K screen. The view swings from 50.25° east to 49.62° west of north. The 3.28× change in projected scale carries the eye from the procession to the carved figures. Only part of the pediment fits at once. The camera follows the column down to the offering.
* **After the furled yard.** Carry the mast against the sky across 1655–1656. The hull of `ships.west` crosses the dark wall, then a band of water opens beneath the quay. The upper rigging is dark, with a small area of rose sky to the left. The light on the gate falls between the boats. The exchange by `life.giver` and `life.receiver` is visible between two braziers. Compare the close details across the retreat and the reflection trails across the full views. The first and last fixed compositions in landing row 8 are nine cycles apart for the workers.

### Checks and limitations

The [registration check](../../out/scratch/director-r8/registration.log) found changes only to stills 5 and 8 and 539 frames in the intervals 576–719, 1008–1259 and 1656–1799. The hand and cornice checks in [director.cpp](../../tests/director.cpp) require less than half a pixel of error at 4K and a scale increase above 2.5× for the corner. Each [measured error](../../out/scratch/director-r8/skyline.log) rounds to 0.001 px. The test locates the two current right hands ten placements after their respective heads. Recheck the indices after any change to the actor construction order.

The [heads](../../out/scratch/director-r8/heads.log) test follows all 358 actors at shutter centres and both limits, with a 0.20 m guard around each frustum. Minimum 9.064 m at 857. Still 5 has 15.16 m and 8 has 33.07 m. The [market](../../out/scratch/director-r8/market_check.log) retains clear rays to Y 90 and 95, including moving cloth. The [approach](../../out/scratch/director-r8/approach.log) clears all 18 gate and 3,024 summit rays. The [bowl reverse](../../out/scratch/director-r8/sight_check.log) returns 9,747 of 9,747 revetment hits, maximum error 0.173 px. [CPU times](../../out/scratch/director-r8/proof.time) in order are registration, heads, traveller, hands, reverse, market and approach. The [repeat](../../out/scratch/director-r8/refit.time) covers registration and heads after the last height change.

The [animated sweep](../../out/scratch/director-r8/sweep.log) checked all 1,800 shutter centres, 15 moves, both holds and 51 doorway rays in [535.117 s](../../out/scratch/director-r8/sweep.time). Minimum clearance after aperture and relative shutter travel was 0.6769 m beside the sacred olive at 1152. The closest approach to the stair was 0.7521 m at 1056. Both shutter limits and the centre of exposure kept the merchant and galley end marks inside the gate.

For still 8 and 1656–1799 use the [updated sweep](../../out/scratch/director-r8/skyline.log) with the lower eye. The [mast test](../../out/scratch/director-r8/skyline.cpp) follows the highest vertex on the western merchant and steps down in single 4K pixels to the first surface outside the ships. Foliage lay behind the tip in [13 samples](../../out/scratch/director-r8/initial-skyline.log). Lowering the eye by 0.85 m leaves at least 76 px to the next silhouette in all 145 samples, including still 8. The final sweep measures clearance and silhouette only. Read camera speeds from registration, where the final move peaks at 2.77 m/s and 2.66°/s. Dusk clearance exceeds the 2.5 m test cap. The [dusk test](../../out/scratch/director-r8/skyline.time) took 50.228 s.

The lens samples at frame centres. The market zoom peaks at 0.0841 mm per frame. The renderer integrates translation and pan over the shutter. It omits the additional radial blur from the zoom, at most about 3.3 px at either horizontal edge during a half-frame exposure at 4K. Inspect the market push, speed through the gate and corner reversal in the scored preview. These isolated frames measure alignment and exposure.

### Alternatives and reruns

Four columns in trial input order unless noted. Letter groups E, H, G and T denote theatre, quay, gate and temple. The two control poses in A use the cached lenses. Read live sample sheets E and F by frame number ascending, then stills 5 and 8.

| Input | Clay | Colour | Question |
| --- | --- | --- | --- |
| [E00–11, H00–19](../../out/scratch/director-r8/a.in) | [A](../../out/scratch/director-r8/a-clay.png) | [A](../../out/scratch/director-r8/a-colour.png) | How high can the eye rise before the chorus or ships lose scale? |
| [G00–11, T00–19](../../out/scratch/director-r8/b.in) | [B](../../out/scratch/director-r8/b-clay.png) | [B](../../out/scratch/director-r8/b-colour.png) | G02 sees both turns. T08–11 introduce the same southeast corner from either side. |
| [E12–19, H20–31, T20–31](../../out/scratch/director-r8/c.in) | [C](../../out/scratch/director-r8/c-clay.png) | [C](../../out/scratch/director-r8/c-colour.png) | Refine E13 and H23. Use T26–27 for the change in scale. |
| [Lens study](../../out/scratch/director-r8/d.in) | [D](../../out/scratch/director-r8/d-clay.png) | [D](../../out/scratch/director-r8/d-colour.png) | Pairs 719 and 576, 22–44 mm in 2 mm steps, then 720. [Solve](../../out/scratch/director-r8/match.cpp) for the aim that aligns the two palms. |
| [First pass](../../out/scratch/director-r8/e.in) | [E](../../out/scratch/director-r8/e-clay.png) | [E](../../out/scratch/director-r8/e-colour.png) | At 32 mm little of the cart remains at the right edge. The 1152 corner still shifts. |
| [Trim](../../out/scratch/director-r8/f.in) | [F](../../out/scratch/director-r8/f-clay.png) | [F](../../out/scratch/director-r8/f-colour.png) | Keep aisle, wheel and matching [cornice](../../out/scratch/director-r8/corner.cpp). |
| [H32–43](../../out/scratch/director-r8/g.in) | [G](../../out/scratch/director-r8/g-clay.png) | [G](../../out/scratch/director-r8/g-colour.png) | Two rows at 1764 then one at 1656. Compare open water, mast and sky. |
| [H00–03](../../out/scratch/director-r8/h.in) | [H](../../out/scratch/director-r8/h-clay.png) | [H](../../out/scratch/director-r8/h-colour.png) | Two columns. Previous height at left, selected height at right for still 8 above frame 1764. |

Use the frozen binaries on studio. The [sweep wrapper](../../out/scratch/director-r8/sweep.cpp) and [approach wrapper](../../out/scratch/director-r8/approach.cpp) rebind numbered and gateway lenses in memory on the earlier geometry. The latest sweep binary is `current-sweep`. Run `director_check` and `acropolis_check` directly on a fresh assembly with the new lenses. The ordinary source sync excludes `out/`. The inputs and copied diagnostics below remain on studio.

```sh
POD=studio ops/remote --noslot '
  set -e
  b=build/director-r8
  c=build/cityscape/city.bin
  "$b/heads" "$c" build/cityscape/city.log
  for n in current-sweep skyline approach market_check sight_check entry hands
  do "$b/$n" "$c"
  done
'
POD=studio ops/remote '
  set -e
  b=build/director-r8
  "$b/probe" build/cityscape/city.bin "$b/repeat" 1280 14 <out/scratch/director-r8/final.in
  "$b/transition" "$b"/repeat-colour-f106{5,6,7,8}.png
'
```

## Round 7 · From the stern to the landing

Read the **[sea](../../out/scratch/director-r7/sea-clay.png), [court](../../out/scratch/director-r7/court-clay.png) and [details](../../out/scratch/director-r7/detail-clay.png)** in clay first. Compare the same panels in colour **[sea](../../out/scratch/director-r7/sea-colour.png), [court](../../out/scratch/director-r7/court-colour.png) and [details](../../out/scratch/director-r7/detail-colour.png)**. These 30 isolated views use the [life R6 assembly](../../out/scratch/life-r6/inputs.txt), [inventory](../../out/scratch/life-r6/labels.tsv) and revised [edit](../COMPOSITION.md). The lens comes from the source at capture time. The geometry predates the next galley and planting changes. The lettered studies below are alternatives.

| Row | Sea, left to right | Court, left to right |
| --- | --- | --- |
| 1 | Stills [1](../../refs/ref1.png), [5](../../refs/ref5.png), [8](../../refs/ref8.png). Compare the previous [arrival](../../out/scratch/rehearsal/pair-1.png), [stage](../../out/scratch/rehearsal/pair-5.png) and [quay](../../out/scratch/rehearsal/pair-8.png). | 1008, 1026, 1044. Follow the last ramp around the porch into the opening. |
| 2 | 0, 108, 215. The sail moves from the centre toward the left as the stern grows in frame. | 1052, 1065, 1066. Closest approach to the door, then two consecutive frames entering the light. |
| 3 | 288, 324, 359. Look from the bow down the banks and across to the sheds. | 1067, 1068, 1080. Follow the figure in red through the jambs and into the open. |
| 4 | 1655, 1656, 1710. From the furled yard to the workers, then the bows draw apart. | 1102, 1128, 1151. A westward arc brings the temple corner out from behind its south face. |
| 5 | 1764, 719, 720. Check the settled lens, then compare the two raised hands on the earlier cut. | 1152, 1295, 1296. The far end of the temple, then the bronze rim and the lit theatre. |

The details are unscaled 246 × 158 windows of the 1280 × 720 samples. Origins are pixels from the upper left.

| Row | Left and right | What to inspect |
| --- | --- | --- |
| 1 | Still 1 (245,556) and 215 (174,549) | `ships.inbound`, `ships.canvas`, `life.helmsman`. Steersman, rigging and wake. The worker is small and partly hidden by the rail. |
| 2 | Still 5 (729,269) and 324 (360,293) | `life.leader`, `life.chorus`, `galleys.rowers`, `galleys.oars`. Look for the raised hand against open floor, then the forearms and shafts. The crew still reads in repeating ranks. |
| 3 | 1066 (502,338) and 1151 (499,547) | `acropolis.gateway`, `life.worshippers`, `temple.platform`. The traveller crosses the temple steps in projection and remains visible from head to foot. |
| 4 | Still 8 and 1764, both (660,326) | `life.giver`, `life.receiver`, `harbour.quay`. Both hands meet the frame between the braziers. These times are nine 196-frame transfer cycles apart. See the approach in sea row 4 and the [grip test](../../out/scratch/director-r7/heads.log) for the change of support. |

### Decisions and limits

* **Arrival.** From 24.6 m lower and 40 m nearer shore, the [mast marks](../../out/scratch/director-r7/registration.log) span y .666–.901, up from .736–.893. The upper yard sits under the western mole. The ramp, sheds and north stoa separate across the shore. The waterfront roofs still hide most of the square. The 30 mm dawn lens travels 37 m east, 46 m north and 7.35 m down over three bars. At 215 a narrow band of wake remains below the rudder.
* **Rowers and chorus.** The 33 mm swing includes both ends of the hull and their water contact. The main mast extends above frame. In still 5 the stair runs closer to the left edge. The leader falls at (.720,.481), the outer answer at (.484,.400) and the central stage steps behind them. The aisle still breaks the near tiers. The front spectators and right end of the stage continue below and beyond the frame, with a thin band of coast above the roof.
* **Court.** A 24 mm lens at f/11 keeps the traveller and painted porch distinct. The [whole figure](../../out/scratch/director-r7/entry.log) spans x .474–.507 and y .797–.953 at 1151. Another figure clips the lower left edge. The [heading](../../out/scratch/director-r7/frame.log) cuts from 41.69° east of north to 49.57° west at 1152. Pitch changes from 1.35° to 3.71°. Both eyes move west. The long side, steps and red wall carry the reversal. Check the first fast turn and this hard cut in the scored rehearsal.
* **Landing.** A 3.6 s retreat along the inner quay brings `ships.west` into the left edge opposite `ships.work`. The crest stays high on the right, the gate below it. The pair at x .60 now reads against two lamps. There is less open sky than at the former east mole station. The larger ship has a visible mast, the smaller boat lies low, and several paths of light run separately into the water. Only the camera stops for the last 36 frames.

### Checks on the frozen city

The [comparison](../../out/scratch/director-r7/pre.cpp) found identical poses, velocities, optics and lights on stills 2, 3, 4, 6 and 7 and all but 576 movie frames. Only 0–215, 288–359, 1008–1151 and 1656–1799 changed. The [hands](life.md#marks-for-the-director) remain at (.437884,.579385) and (.437903,.526618). Both jar and bronze cuts stay fixed. The [reverse](../../out/scratch/director-r7/sight_check.log) hits the revetment on 9,747 of 9,747 rays with maximum error 0.173 px on 21 marks at 4K.

The [animated sweep](../../out/scratch/director-r7/sweep.log) covered all eight stills, 1,800 shutter centres, 15 moves, both holds and 51 timed gateway rays in [537.275 s](../../out/scratch/director-r7/sweep.time). Clearance includes the aperture radius and relative travel during exposure. The minimum was 0.7587 m to the theatre wall at 864. The closest still approached within 0.9606 m of the market cloth in view 3. Dusk clearance stayed above 1.69 m. The gateway pan reaches 51.5°/s and slows through the threshold. The eye and aim derivatives agree across the join at 1080.

The [framing test](../../tests/director.cpp) ran [separately](../../out/scratch/director-r7/frame.log) on the same tracks and now runs within `director_check`. It measures signed edge margins at mid-exposure and both shutter limits for moving yard, mast, stern, galley ends and dusk summit points. Minimum margins were 4.43%, 2.82% and 11.73% of the respective image dimension for merchant, galley and temple. These are point checks. Inspect the silhouettes in the sea sheet. The [market](../../out/scratch/director-r7/market_check.log) and [access](../../out/scratch/director-r7/approach.log) tests clear 3,024 summit rays and 18 gateway rays. The [initial gate trial](../../out/scratch/director-r7/e-pre.log) approached within 2 mm of the jamb at 1052. Moving the first interior eye control to X 48 restored 0.9424 m clearance.

The [cast check](../../out/scratch/director-r7/heads.cpp) follows 358 head centres at three shutter samples per frame, expanding the frustum by 0.20 m without discounting hidden actors. The [nearest](../../out/scratch/director-r7/heads.log) is 9.0643 m at 857 and 9.2325 m in still 5. Among all three handoffs sampled 12 times per frame over one cycle, the largest deviation of the supporting pair from the grips is 0.091 mm. The seventh chorus member raises one foot 59.23 mm above the level bed at 781 and lands at 791.

The [four consecutive frames](../../out/scratch/director-r7/transition.log) at 1065–1068 have mean luma 129.10, 135.28, 140.84 and 147.37. The 240 × 144 window at (502,338) moves from 146.36 to 145.47. The two middle frames depart from the mean of their neighbours by +0.32 and −0.49 across the image, −0.11 and −0.01 inside. Light increases as the dark doorway slips off either edge, with no isolated pulse in these samples. [Still means and medians](../../out/scratch/director-r7/stats.txt) are 99.14 / 88, 121.98 / 141 and 69.38 / 55 in row 1 order.

### Selection studies and repeat

Four columns in input order. A, E, F and H denote the arrival, stage, galley and lamps. Negative frame numbers read cached controls. The `s` and `f` rows use stills and sampled tracks for that trial. Each matching `.txt` records the full parameters.

| Input | Clay | Colour | Selection |
| --- | --- | --- | --- |
| [A00–11, H00–19](../../out/scratch/director-r7/a.in) | [448](../../out/scratch/director-r7/a-clay.png) | [6 samples](../../out/scratch/director-r7/a-colour.png) | Compare the high eye with A01 and A04, then all three working pairs against the east mole. |
| [E00–15, F00–15](../../out/scratch/director-r7/b.in) | [480](../../out/scratch/director-r7/b-clay.png) | [7 samples](../../out/scratch/director-r7/b-colour.png) | Weigh the island against the answering group. Swing from near F07 through F09 toward broadside. |
| [A12–19, H20–43](../../out/scratch/director-r7/c.in) | [480](../../out/scratch/director-r7/c-clay.png) | [7 samples](../../out/scratch/director-r7/c-colour.png) | A12–13 retain the wake. H33 resolves the workers better than the distant H41. |
| [First tracks](../../out/scratch/director-r7/d.in) | [544](../../out/scratch/director-r7/d-clay.png) | [7 samples](../../out/scratch/director-r7/d-colour.png) | The stern and traveller run too near the lower edge. |
| [E16–23, H44–47, approach](../../out/scratch/director-r7/e.in) | [512](../../out/scratch/director-r7/e-clay.png) | [7 samples](../../out/scratch/director-r7/e-colour.png) | Use H44 and lower the E21 aim 0.28 m. Reject the gate path. |
| [Corrected turn](../../out/scratch/director-r7/f.in) | [480](../../out/scratch/director-r7/f-clay.png) | [7 samples](../../out/scratch/director-r7/f-colour.png) | Test the jamb clearance, the walker's feet and the slow retreat. |
| [Trim](../../out/scratch/director-r7/g.in) | [448](../../out/scratch/director-r7/g-clay.png) | [6 samples](../../out/scratch/director-r7/g-colour.png) | Compare the sail at five times, both temple corners and the rehearsal. |

The [final order](../../out/scratch/director-r7/final.in) and [poses](../../out/scratch/director-r7/final.txt) use seed 42, three indirect bounces, denoising and a centred 1/60 s shutter. Six clay samples at −0.75 EV precede 14 colour samples at 0 EV. The [A40 batch](../../out/scratch/director-r7/time.log) took 135.877 s. [Elapsed times](../../out/scratch/director-r7/proof.time) in seconds for registration, heads, traveller, reverse, market and approach were 11.476, 5.678, 4.860, 10.752, 38.656 and 54.122.

The [sweep](../../out/scratch/director-r7/sweep.cpp) and [approach](../../out/scratch/director-r7/approach.cpp) bind the new numbered and gateway cameras in memory. The studio cache retains the previous registrations. Use the frozen copies below for this comparison. On the next assembly run `director_check`, `sight_check`, `market_check` and `acropolis_check` directly against the new cache, then check heads against its own placement log.

```sh
POD=studio ops/remote --noslot '
  set -e
  b=build/director-r7
  o=out/scratch/director-r7
  c=build/life-r6/city.bin
  flock build/build.lock cmake --build build -j10
  g++ -O3 -std=c++20 -Isrc -Itests "$o/sweep.cpp" "$b/final.cpp" "$b/libscene.a" -o "$b/recheck"
  "$b/recheck" "$c"
  "$b/heads" "$c" build/life-r6/city.log
  for n in entry sight_check market_check approach
  do "$b/$n" "$c"
  done
'
POD=studio ops/remote '
  set -e
  b=build/director-r7
  "$b/probe" build/life-r6/city.bin "$b/repeat" 1280 14 <out/scratch/director-r7/final.in
  "$b/transition" "$b"/repeat-colour-f106{5,6,7,8}.png
'
```

## Round 6 · From the ship to the square

Review [neutral frames](../../out/scratch/director-r6/frames-clay.png) and [neutral details](../../out/scratch/director-r6/detail-clay.png), then [colour frames](../../out/scratch/director-r6/frames-colour.png) and [colour details](../../out/scratch/director-r6/detail-colour.png). These are 16 isolated views of the [shared assembly](../../out/scratch/ensemble/inputs.txt) using the camera source at `a46f0c8`. The earlier angles below are selection studies. The [edit](../COMPOSITION.md) retains the music, cut times and both holds.

| Row | Left | Right | Comparison |
| --- | --- | --- | --- |
| 1 | Still [1](../../refs/ref1.png) | Still [5](../../refs/ref5.png) | [Harbour](../../out/scratch/assembly111/pair-1.png) and [theatre](../../out/scratch/assembly111/pair-5.png). Read from the linen across the western ramp to the stage and north stoa. Follow the rehearsal from the group near the aisle to the answer in front of the doors. |
| 2 | Still [7](../../refs/ref7.png) | Still [8](../../refs/ref8.png) | [Western hill](../../out/scratch/assembly111/pair-7.png) and [east mole](../../out/scratch/assembly111/pair-8.png). Read along the parapet, across the roof to the mouth. At dusk follow the light across the quay between the bows. |
| 3 | 0 | 108 | Compare the [dawn pass](../../out/scratch/union111/colour-a.png). The camera now passes farther east of the sail and higher over the bay. |
| 4 | 215 | 1008 | Last open-water frame and first ascent frame. Check the wake below the ship and headroom above the porch separately. |
| 5 | 1065 | 1066 | Check for a change in light at the near stone and for a clear view through the doorway. |
| 6 | 1067 | 1068 | Compare the [former approach](../../out/scratch/union111/colour-b.png). The eye reaches the threshold earlier. Look through the dark jambs to the crossing figure and painted columns. |
| 7 | 1080 | 1102 | At the continuous join the lens moves due north. The turn to the east reveals the long side. |
| 8 | 1151 | 1764 | Last turning frame, then a separate sample on the final hold. Compare 1764 to still 8. The boats, water and lights have advanced by 58.8 seconds. |

The six details are unscaled 240 × 144 crops from the 1280 × 720 tests. Read left to right. The first pair starts at (404,164) and (603,274) for town and chorus, the next at (201,501) and (454,376) for tower and quay. The final pair at (502,338) shows the threshold on frames 1066 and 1068.

### Assembled views

The [city build](../../out/scratch/ensemble/city.log) took 203.725 s. It contains 35,587 meshes, 84,136,092 triangles, 2,363,748 instances, 358 people and 87 lamps. See the [inventory](../../out/scratch/ensemble/labels.tsv) and [registered eyes](../../out/scratch/ensemble/views.tsv). The [matched traces](../../out/scratch/director-r6/time.log) took 85.916 s including scene load on the shared A40. The [colour measurements](../../out/scratch/director-r6/stats.txt) give mean / median luma 97.04 / 90, 134.61 / 153, 115.20 / 112 and 74.21 / 61 for 1, 5, 7 and 8 in order.

| Place and visible labels | Read in the full views and details |
| --- | --- |
| Entrance · `ships.inbound`, `ships.canvas`, `harbour.armour`, `theatre.skene`, `agora.north` | The wake and high yard stay clear of the crop. The smaller ship leaves a strip of open water between linen and masonry. The theatre and civic roofline appear in the same detail. The quay hides much of the lower square. On the dawn pass the sky narrows above the western hill. |
| Theatre · `theatre.benches`, `theatre.orchestra`, `theatre.roof`, `life.leader`, `life.chorus` | Two people now occupy the near tiers. The answer breaks into clusters on the floor. The leader falls at (.691,.515) and the answering marks near (.513,.446) and (.510,.459) partially overlap. The island crest is distinct above the roof. More of the floor remains exposed than in the reference. |
| Western wall · `walls.gallery`, `walls.tower`, `vegetation.spur` | The lit return and the near tower read against their darker outer faces. A heavier limb enters the top right without crossing the bright trail. In this view the stage and audience rows are visible above the wall, though the rehearsal is mostly behind the seat backs. |
| Lamps · `ships.left`, `ships.right`, `harbour.quay` | The quay detail resolves people and the bright landing behind a moored hull. Separate broken trails remain across the water. The upper edge still cuts the spars. The left vessel is narrower than in the reference. |
| Doorway · `acropolis.turns`, `acropolis.court`, `life.worshippers`, `temple.platform` | The dark passage opens around the traveller. The near jambs soften as they pass, but the figure, court and painted temple stay clear. At 1068 the traveller is just left of the nominal path centre at (.486,.591). The ray through that mark hits the court beyond. |

The [transition test](../../out/scratch/director-r6/transition.cpp) compares the four consecutive colour samples in rows five and six. [Mean display luma](../../out/scratch/director-r6/transition.log) across the full view is 91.18, 92.03, 91.95 and 90.59. The inner crop measures 147.65, 147.95, 148.26 and 148.40. At 1066 the full frame is 0.47 code values brighter than the average of its neighbours and the inner crop is 0.008 values darker. Fewer than 1% of pixels in either view brighten above both neighbours by more than 24. Neither the four samples nor the measurements show a flash at that crossing. Check temporal noise in the scored preview as well.

### What the lens changes

The [first-hit survey](../../out/scratch/director-r6/survey.cpp) compares the [old positions](../../out/scratch/director-r6/a-metrics.txt) to the [new positions](../../out/scratch/director-r6/final-metrics.txt) on the same frozen city at time zero. Each count is the number of centre rays in a 192 × 108 grid whose nearest triangle carries that label prefix. A count covers every instance of the prefix visible from that eye. It measures projected area and cannot establish detail or readability on its own.

| Still | Movement and projected marks | Consequence on that city |
| --- | --- | --- |
| 1 | Shift 25 m east, 27 m up and 49 m out. The mast spans y .736–.893 and the temple test point falls at y .102. | The north stoa and theatre rise above foreground roofs. Agora hits increase from 72 to 105, benches from 34 to 57, temple stays at 75. The sail occupies less space. Canvas hits fall from 459 to 200. The ship still carries the wake in the left quarter. |
| 5 | Descend 1.7 m and advance 2.3 m. The nearer group reaches x .69, the answering group x .49. | More height for the figures and the island crest, with some overlap in the groups. Life hits rise from 213 to 242. The orchestra occupies more of the frame too, 4,164 against 3,803 hits. The outside end of the roof leaves frame. |
| 7 | Move 9.4 m south and 1.1 m east. The nearer gallery sits at (.241,.783), the return at (.785,.782). | Tower hits rise from 546 to 806, gallery from 876 to 1,281, benches from 249 to 333 and olive from 131 to 320. The stage remains visible over the ring. Its near rim hides the floor centre. The nearest tower continues below the crop. |
| 8 | Lift 0.60 m, draw back and use 29.33 mm. The quay now runs near y .60 with the eastern temple against the right edge. | Life hits rise from 37 to 44 and temple from 118 to 124. People remain small. Some rigging at the outer edges is cropped to keep both bows and a long open reflection path. |

### Selection studies

All studies use `build/resume111/city.bin`. Four columns per sheet. A, E, G and H refer to views 1, 5, 7 and 8. The initial 00 in each group is the cached control. Read the input as name, frame, light, eye, aim, full vertical field, focus and lens radius. A negative frame selects a cached camera. Names starting with f or s read the sampled edit or the numbered still in that trial. The [pose log](../../out/scratch/director-r6/pick.txt) records velocities too.

| Trials in panel order | Neutral | Colour | Question |
| --- | --- | --- | --- |
| [A00–11, E00–07, G00–11, H00–07](../../out/scratch/director-r6/a.in) | [448 wide](../../out/scratch/director-r6/a-clay.png) | [6 samples](../../out/scratch/director-r6/a-colour.png) | How much lateral motion before the ramp merges with the mast, the chorus overlaps or the olive interrupts the reflection? |
| [A12–19, E08–15, G12–19, H08–11](../../out/scratch/director-r6/b.in) | [480 wide](../../out/scratch/director-r6/b-clay.png) | [6 samples](../../out/scratch/director-r6/b-colour.png) | Compare [coverage](../../out/scratch/director-r6/b-metrics.txt). Keep the A14 station, give the mountain more room and use H09 with a 29.33 mm prime. |
| [Gate](../../out/scratch/director-r6/gate.in) | [416 wide](../../out/scratch/director-r6/gate-clay.png) | [5 samples](../../out/scratch/director-r6/gate-colour.png) | Frames 1008, 1033, 1046, 1056, 1063, 1066, 1068, 1074, 1080, 1086, 1094, 1102, 1110, 1128, 1151 and 1152. Test an earlier arrival and a lower speed through the architrave. |
| [Pick](../../out/scratch/director-r6/pick.in) | [544 wide](../../out/scratch/director-r6/pick-clay.png) | [7 samples](../../out/scratch/director-r6/pick-colour.png) | Frames 0, 108, 215, 1008, 1041, 1050, 1059, 1066, 1068, 1078, 1087, 1102, 1127, 1151, 1656 and 1764, then stills 1, 5, 7 and 8. The temple is close to the upper border at dawn. |
| [A20, E16–19, 0, 108, 215, 1008, 1, 5, 7](../../out/scratch/director-r6/c.in) | [576 wide](../../out/scratch/director-r6/c-clay.png) | [7 samples](../../out/scratch/director-r6/c-colour.png) | Compare the earlier 1 with a higher tilt. The final tilt raises the target another 4 m on the far shore. E17 preserves the steps below the stage and two distinct groups. |

G04 and G05 show the olive trunk, but the branch crosses 5,547 and 6,895 rays in the glint window. A [second search](../../out/scratch/director-r6/angle.cpp) checked 300 nearby eye and aim pairs. The [shortlist](../../out/scratch/director-r6/angle.txt) shows why G20 was rejected. Its low sprays overlap the island on 32 rays. G21 keeps the branch above the island across [seven wind phases](../../out/scratch/director-r6/check.log). The spray reaches x .750 and y .0875 with 3,456–3,725 hits out of 33,969 per phase. No glint or island guard changed.

### Continuity

The [comparison](../../out/scratch/director-r6/verify.cpp) checks both lens registrations and all 1,800 motion samples against the preceding camera source. [Only 504 poses change](../../out/scratch/director-r6/check.log), inside frames 0–215, 1008–1151 and 1656–1799. Both the greeting at 719–720 and the rim at 1295–1296 keep identical eye, aim, velocity, up vector, lighting, lens, stop and focus. The preflight uses stationary scenery outside 1060–1076. Its minimum clearances are 0.8834 m at still 5 and 1.0226 m on the new gateway path.

At 1068 the eye is at (48,86.1863,−44.6319), moving at 7.554 m/s against 8.909 before. On frame 1080 both cubic tangents point north at 5 m/s, reduced from 8.333. The [director test](../../tests/director.cpp) checks the join by central differences. It now casts three rays at each of frames 1060–1076, ending at the aim plane to allow the walker beyond, and compares the last two-beat hold with still 8. Its clearance test runs with the full animated geometry at every shutter centre.

The [second probe](../../out/scratch/director-r6/ensemble.cpp) repeated the [registration and projections](../../out/scratch/director-r6/ensemble.log) with the updated chorus marks on the assembled city in [14.228 s](../../out/scratch/director-r6/preflight.time). All eight cached lenses match. All 51 timed doorway rays cleared. The [market and doorway test](../../out/scratch/ensemble/acropolis_check.log) found clearances on all 3,024 summit rays and 18 doorway rays. The [olive window](../../out/scratch/ensemble/vegetation_spur.log) stayed clear. The [reverse](../../out/scratch/ensemble/sight_check.log) hit the revetment on 9,747 of 9,747 rays, with a maximum discrepancy of 0.173 px on 21 marks at 4K. These are targeted checks. The full animated clearance sweep runs separately.

### Repeat on studio

Use the [frozen assembly](../../out/scratch/ensemble/inputs.txt) with `build/ensemble/city.bin`. The [camera probe](../../out/scratch/director-r3/probe.cpp) and [transition reader](../../out/scratch/director-r6/transition.cpp) have copies on studio. The normal source sync excludes `out/`. The original probe source there is `build/director-r6/probe.cpp`. Keep large individual views under `build/`. The [input order](../../out/scratch/director-r6/final.in) and [sampled poses](../../out/scratch/director-r6/final.txt) give the corresponding presets, times, optics and velocities. Three indirect bounces, seed 42, denoising, centred 1/60 s shutter, six neutral samples at −0.75 EV followed by 14 colour samples at 0 EV.

```sh
POD=studio ops/remote --noslot '
  set -e
  b=build/director-r6
  o=out/scratch/director-r6
  flock build/build.lock cmake --build build -j10
  g++ -O3 -std=c++20 -Isrc "$b/probe.cpp" "$b/current.cpp" \
    "$b/libpipeline.a" "$b/libscene.a" "$b/libimages.a" \
    -L/usr/local/cuda/targets/x86_64-linux/lib -lcudadevrt -lcudart_static \
    -lrt -lpthread -ldl -o "$b/repeat"
  g++ -O3 -std=c++20 -Isrc "$o/transition.cpp" "$b/libimages.a" -o "$b/pulse"
  for x in director_check sight_check vegetation_spur acropolis_check
  do build/ensemble/$x build/ensemble/city.bin
  done
'
POD=studio ops/remote '
  set -e
  b=build/director-r6
  "$b/repeat" build/ensemble/city.bin "$b/repeat" 1280 14 <out/scratch/director-r6/final.in
  "$b/pulse" "$b"/repeat-colour-f106{5,6,7,8}.png
  for m in clay colour
  do "$b/analyze" sheet "$b/repeat-$m.png" 2 282 \
    "$b"/repeat-$m-s*.png "$b"/repeat-$m-f*.png
  done
'
```

## Round 5 · Bringing the crossing closer

Read [clay](../../out/scratch/director-r5/frames-clay.png) and [detail clay](../../out/scratch/director-r5/detail-clay.png) before [colour](../../out/scratch/director-r5/frames-colour.png) and [detail colour](../../out/scratch/director-r5/detail-colour.png). Each full sheet has six rows of two panels. The details are unscaled 272 × 184 crops of the 1280 × 720 tests. The first hill panel records a failed planting and remains here as a control.

**For still 7, review the replacement [clay](../../out/scratch/director-r5/seven-clay.png) and [colour](../../out/scratch/director-r5/seven-colour.png).** The olive now frames the right edge. Fine sprays touch the island silhouette. The bright path across the water stays open. Compared with the [reference](../../refs/ref7.png) the tower is left of centre, the face remains in shade, and the intervening houses obscure more of the rehearsal.

| Row | Left | Right | What changes from assembly 85 |
| --- | --- | --- | --- |
| 1 | Still [1](../../refs/ref1.png) | Still [3](../../refs/ref3.png) | In the [harbour](../../out/scratch/assembly85/pair-1.png) the eye advances 24 m and drops 7 m. The projected mast span grows from .208 to .249 of frame height. The tip and yard clear the masonry. At the [square](../../out/scratch/assembly85/pair-3.png), baskets and madder fringe take more space. The cart stays visible. The right canopy largely leaves the crop. The upper landing still hides the western temple. |
| 2 | Still [5](../../refs/ref5.png) | Still [7](../../refs/ref7.png) before the corrected olive | [Theatre](../../out/scratch/assembly85/pair-5.png) seat fronts run deeper across the left half. The island separates from the stage roof, whose right end leaves frame. Some dancers still overlap. In the [reverse](../../out/scratch/assembly85/pair-7.png) the camera descends 31.1 m. The tower at x .34 gains a full outside face. A pine overlaps the next tower. The pale seating and stage roof remain in view, while the revetment now hides the orchestra floor. |
| 3 | 576 | 648 | Compare [the middle of the entry](../../out/scratch/union85/colour-a.png), bottom left. At 648 the lens is 0.429 m farther west and 0.162 m farther forward. The wheel and baskets still bracket the crossing. |
| 4 | 719 | 720 | Pick up the raised right hand over madder cloth against the lighter awning. The answer is higher and larger. Mean luma [changes](../../out/scratch/director-r5/stats.txt) from 121.83 to 123.30. The camera at 719 differs by 0.132 mm at the eye and 720 is identical. |
| 5 | 792 | 864 | See the second group and seated observers on the higher steps. The stage move and first rising position stay fixed. Compare the former [rehearsal](../../out/scratch/union85/colour-a.png) and [lift](../../out/scratch/union85/colour-b.png). |
| 6 | 1068 | 1102 | Compare the [rail](../../out/scratch/union85/colour-b.png), top right. The eye rises 0.324 m at 1068, reducing the blurred stone at the base. At 1080 it is 0.35 m higher, moving horizontally. The aim is unchanged. The painted long side opens through the passage. |

Detail rows follow the same column order as rows 1, 2 and 4 of the full sheets. The upper-left corners are (192,372) and (805,41) for mast and summit, (580,255) and (207,168) for the answering group and far seats, then (424,339) and (424,330) for the two gestures.

### How the positions were chosen

The angle sheets use the vegetation round 6 assembly at time zero. Read across four columns except the last sheet, which has three. Each input file records the view label, frame, preset, eye, aim, full vertical field, focus and lens radius. A negative frame selects the corresponding cached view. Letter groups A, C, E and G refer to 1, 3, 5 and 7.

| Trial and inputs | Clay | Colour | Coverage and result |
| --- | --- | --- | --- |
| [Trial](../../out/scratch/director-r5/trial.in) | [448 px](../../out/scratch/director-r5/trial-clay.png) | [6 samples](../../out/scratch/director-r5/trial-colour.png) | A00–03, C00–07, E00–11, G00–11. Compare each first view against the ship size, produce, seat curvature and towers. |
| [Select](../../out/scratch/director-r5/select.in) | [512 px](../../out/scratch/director-r5/select-clay.png) | [7 samples](../../out/scratch/director-r5/select-colour.png) | A04–07, C08–11, E12–19, G12–23. Chose C10 for the woven fringe, fruit and sightline. E17 preserves the radial aisle and both groups. Small shifts around the original hill olive left the tower too far away. |
| [Line](../../out/scratch/director-r5/line.in) | [448 px](../../out/scratch/director-r5/line-clay.png) | [6 samples](../../out/scratch/director-r5/line-colour.png) | C12–15, G24–35. Moving several stalls east reveals a longer temple band but loses the goods, the cart and the 719 approach. Moving west encounters trees and walls. Lowering the hill eye makes the parapet and tower distinct. |
| [Wall](../../out/scratch/director-r5/wall.in) | [480 px](../../out/scratch/director-r5/wall-clay.png) | [7 samples](../../out/scratch/director-r5/wall-colour.png) | A08–11, G36–47. A10 keeps the wake and a band of blue above the mast. G45 makes room for another framing tree. |
| [Edge](../../out/scratch/director-r5/edge.in) | [448 px](../../out/scratch/director-r5/edge-clay.png) | [6 samples](../../out/scratch/director-r5/edge-colour.png) | G48–53. G48 lifts 1.7 m above G45 for more visible tiers while retaining a reachable bough. |

### Registration and clearance

The [frozen input record](../../out/scratch/director-r5/inputs.txt) and [cache report](../../out/scratch/director-r5/build.log) identify the first round 5 assembly. It built in 138.888 s with 71,532,125 unique triangles, 2,272,314 placements, 317 people and 87 lamps. [Numbered views](../../out/scratch/director-r5/views.tsv) use the actual cached registration. A [separate comparison](../../out/scratch/director-r5/check.cpp) with the preceding camera source found changes in stills 1, 3, 5 and 7 and 287 film poses, all within 576–719 and 1008–1151. [First hits and projections](../../out/scratch/director-r5/check.log) include the stage roof, leader and outer chorus member, both painted and lower points at the summit, tower gallery and eastern island. Screen coordinates behind the lens have negative depth.

- The [shutter test](../../out/scratch/director-r5/director.log) checked eight stills and all 1,800 shutter centres in 8 min 39.47 s on the frozen assembly. The smallest clearance after lens and motion allowance was 0.7587 m at the theatre rim on frame 864. The revised market and gateway moves cleared 0.9586 and 1.3930 m respectively. The [rim test](../../out/scratch/director-r5/sight_check.log) found 9,747 hits on 9,747 samples. Largest discrepancy at the 21 marks was 0.173 px at 4K. Both cameras and their velocities at 1295 and 1296 remained exactly equal to the preceding edit.
- The [market](../../out/scratch/director-r5/market_check.log), [acropolis](../../out/scratch/director-r5/acropolis_check.log) and [terrain](../../out/scratch/director-r5/terrain.txt) tests now use the registered still 3 eye. The former two completed in 40.21 and 51.31 s. No fabric hit either endpoint. All 3,024 fixed-eye summit rays over 144 frames and all 18 through the moving gateway cleared. The terrain survey reads the registered hill eye, 11.6192 m above the underlying slope.
- A [second test](../../out/scratch/director-r5/moving.cpp) follows the actual eye at every frame from 576 through 719. All 3,024 [moving-eye rays](../../out/scratch/director-r5/moving.log) to Y 90–95 cleared on vegetation round 7 in 44.94 s. At 648 this places the eye at (−10.385,16.48,80.53875).
- The first olive at (−223.54,−116.88) grew from the hillside at Y 62.99 under a stone whose top was Y 68.22. The [branch test](../../out/scratch/director-r5/spur-first.log) failed at every time. The [new ledge](../../out/scratch/director-r5/ledge.txt) is 0.75 m west. The [survey](../../out/scratch/director-r5/ledge.cpp) sampled it at 30 mm intervals on both axes. Rows run west to east, columns north to south. The terrain check now requires contact on all 225 points of the 420 mm square, with the central 35 mm tolerance unchanged. The collar follows rock varying from Y 67.484 to 68.076. It reserves ±350 mm vertically around the Y 67.75005 seat away from the centre and rejects stone through the trunk above that band.
- The replacement uses `build/vegetation-r7/scene.bin` and the [same camera](../../out/scratch/director-r5/seven.txt) on the frozen probe. [Clay and colour](../../out/scratch/director-r5/seven.log) took 1.08 and 3.27 s. See the [projected marks](../../out/scratch/director-r5/seven-check.log), [first hits](../../out/scratch/director-r5/seven-views.log) and [colour measurements](../../out/scratch/director-r5/seven.stats). The [root survey](../../out/scratch/director-r5/seven-roots.log) found 0.01 mm of ledge over the new olive origin. It also detected one unrelated failure among 2,020 bases. The terrain at (−159.57,−92.73) stood 479.77 mm above a cypress origin. This was sent to the vegetation builder for correction. The 25 mm rejection limit remains in place.

### Repeating the tests

All traces use the same [probe](../../out/scratch/director-r3/probe.cpp), seed 42, three bounces, denoising and a centred 1/60 s shutter. Clay uses six samples at −0.75 EV before colour at 0 EV. The [first pass](../../out/scratch/director-r5/interrupted.log) ended after the four colour stills. The [retry](../../out/scratch/director-r5/traces.log) repeated both passes for all eight timed frames in 38.58 s. [Still poses](../../out/scratch/director-r5/poses.txt) and [timed poses](../../out/scratch/director-r5/retry.txt) include velocities. The reconstruction below uses the current planting. Keep the original `build/director-r5` binaries and cache together on dev for the failed branch comparison.

```sh
POD=dev ops/remote --noslot '
  set -e
  b=build/director-repeat
  mkdir -p "$b"
  flock build/build.lock cmake --build build -j10
  POLIS_LIFE_CONTACTS=1 POLIS_BOTANY=1 POLIS_HOUSES_BED=1 build/render \
    --cache "$b/city.bin" --inventory "$b/labels.tsv" --list-cameras "$b/views.tsv"
  for x in director_check market_check acropolis_check sight_check vegetation_spur
  do build/$x "$b/city.bin"
  done
  d=build/CMakeFiles/render.dir/src
  flock build/build.lock c++ -O2 -Wall -Wextra -std=c++20 -Isrc tests/terrain.cpp \
    $d/world.cpp.o $d/calibration.cpp.o \
    $d/world/{terrain,houses,potters,acropolis,props,architecture,geom}.cpp.o \
    build/libpipeline.a build/libscene.a -o "$b/terrain"
  "$b/terrain"
  "$b/terrain" --roots "$b/city.bin"
  "$b/terrain" --views "$b/city.bin"
  g++ -O3 -std=c++20 -Isrc -Itests out/scratch/director-r5/moving.cpp \
    src/world/cameras.cpp build/libscene.a -o "$b/moving"
  "$b/moving" "$b/city.bin"
  g++ -O3 -std=c++20 -Isrc out/scratch/director-r3/probe.cpp \
    src/world/cameras.cpp build/lib{pipeline,scene,images}.a \
    -L/usr/local/cuda/targets/x86_64-linux/lib -lcudadevrt -lcudart_static \
    -lrt -lpthread -ldl -o "$b/current"
'
POD=dev ops/remote '
  b=build/director-repeat
  "$b/current" "$b/city.bin" "$b/final" 1280 14 <out/scratch/director-r5/frames.in
'
```

## Round 4 · Seeing the rehearsal from two distances

Stills 5 and 7 in `9f99b2e` use the [theatre assembly](theatre.md#round-3--weight-on-the-hillside). All 19 modules share one cache, `build/theatre-r3/city.bin`, with 30,784 meshes, 51,005,757 triangles, 1,957,179 placements and 84 lamps. The [inventory](../../out/scratch/theatre-r3/labels.tsv) is unchanged. The [pose log](../../out/scratch/director-r4/native.txt) gives the two new eyes, targets and lenses. The [exact comparison](../../out/scratch/director-r4/identity.txt) against the previous registration found the other six stills and all 1,800 film cameras identical, including velocity, lighting and focus. The [score](../../audio/score_map.md) and rehearsal marks stay fixed.

### Review order

Open the [full views in clay](../../out/scratch/director-r4/paired-clay.png) and [native clay details](../../out/scratch/director-r4/details-clay.png) first. Follow with [full views in colour](../../out/scratch/director-r4/paired-colour.png) and [native colour details](../../out/scratch/director-r4/details-colour.png). Each row shows a single still, 5 above 7. Both sets of detail panels are unscaled 912 × 672 crops from 3840 × 2160 originals. Coordinates below start at the upper left.

| View and comparison, reference left | Left detail | Right detail | Visible result and remaining differences |
| --- | --- | --- | --- |
| [5](../../out/scratch/director-r4/compare-5.png) | (126,1220) · spectators on the benches, radial steps and joints | (2070,779) · leader, answering group and timber stair | Both ends of the stage and three doors fit above the orchestra. The roof occupies more width than in the reference. The posts and joists are deep in shade. Two answering figures partly overlap. |
| [7](../../out/scratch/director-r4/compare-7.png) | (682,776) · stage, floor and the market beyond the roof | (982,1488) · tower deck and gallery along the outer wall | The stage, both groups and the pale seats clear the parapet. The tower is smaller and darker than in the reference. The right island enters at the edge. The near field has trees and grass, with space for an upper branch. |

The [measurements](../../out/scratch/director-r4/stats.txt) give mean / median luma 139.50 / 155 for 5 against 134.93 / 144 in the original. For 7 they give 105.49 / 83 against 112 / 104. The low sun lights the coping but leaves the outside face dark. Recheck that face and the shade under the stage after the light pass. These stills use the fixed renderer from before that pass.

### Angle trials

Read the following sheets in rows of three. The input files beside each sheet give the trial name, time in frames, preset, eye, aim, vertical field, focus and aperture radius. All trials use the same cached geometry at time zero on the dev RTX A4500. Seed 42, centred 1/60 s shutter, three indirect bounces and denoising. Clay uses six samples at −0.75 EV before the matching colour views at 0 EV. The [probe](../../out/scratch/director-r3/probe.cpp) reads the final cameras directly from the new source, overriding the earlier numbered views embedded in the cache. The [native log](../../out/scratch/director-r4/native.log) records the final 36-sample colour traces, 31.2 and 142.5 seconds each on the shared GPU.

| Coverage | Clay | Colour | Source width and colour samples |
| --- | --- | --- | --- |
| Stage · lateral position, then height | [A](../../out/scratch/director-r4/stage-a-clay.png) · [B](../../out/scratch/director-r4/stage-b-clay.png) | [A](../../out/scratch/director-r4/stage-a-colour.png) · [B](../../out/scratch/director-r4/stage-b-colour.png) | 512 at 6 |
| Stage · side entrances, then the final aisle | [C](../../out/scratch/director-r4/stage-c-clay.png) · [D](../../out/scratch/director-r4/stage-d-clay.png) | [C](../../out/scratch/director-r4/stage-c-colour.png) · [D](../../out/scratch/director-r4/stage-d-colour.png) | 560 at 7, 720 at 9 |
| Hill · west and north slopes, then the two tower bearings | [A](../../out/scratch/director-r4/hill-a-clay.png) · [B](../../out/scratch/director-r4/hill-b-clay.png) · [C](../../out/scratch/director-r4/hill-c-clay.png) | [A](../../out/scratch/director-r4/hill-a-colour.png) · [B](../../out/scratch/director-r4/hill-b-colour.png) · [C](../../out/scratch/director-r4/hill-c-colour.png) | 512 at 6 |
| Hill · two islands, then near branches | [D](../../out/scratch/director-r4/hill-d-clay.png) · [E](../../out/scratch/director-r4/hill-e-clay.png) | [D](../../out/scratch/director-r4/hill-d-colour.png) · [E](../../out/scratch/director-r4/hill-e-colour.png) | 592 at 8, 592 at 7 |

**Stage D1.** The [previous view](../../out/scratch/assembly51/pair-5.png) looked down from higher up the slope. Moving down several rows brings the front steps and five seated spectators into the foreground. At the twelve rehearsal marks a projected 1.70 m staff averages 143 px high at UHD, up from 126 px. The nearest pair of centres is 41 px apart. These [projections](../../out/scratch/director-r4/marks.txt) measure the space available for poses. The first detail row shows how the actual silhouettes occupy it.

**Hill E9.** The [previous view](../../out/scratch/assembly51/pair-7.png) was close enough to the wall that the rear of the theatre hid the stage. Raising the camera 36.6 m and moving 56.19 m north brings the stage roof to (.339,.488) and the players below it. [First hits](../../out/scratch/director-r4/ground.txt) confirm the leader and the outermost dancer in both views, and the gallery, bend tower and two mole ends in 7. Eye clearance including lens radius and shutter motion is 1.115 m to the bench in 5 and 0.813 m to the cypress in 7.

**Proposed olive, pending a planting test.** The [terrain survey](../../out/scratch/director-r4/ground.txt) places the root at (−240,100.28,−154). Allow about 6 m to the crown, 3.9 m eastward and 2.7 m in either direction along Z. Keep tips south of Z −157, away from the cypress at (−237.546,99.447,−158.864). The [ray survey](../../out/scratch/director-r4/marks.txt) found the western island behind a trial point at (−237.25,105.35,−154). Raise the bough centre to Y 105.70 there. Aim the outer spray toward (−236.4,105.55,−154), x .866, y .068 in the frame. Keep X −237.65…−236.62 and Y 103.88…105.00 at Z −154 open to the glint. Check the wall, both islands, the floor and the reverse after planting. The proposed olive is absent from these plates.

### Repeating the registration and visibility checks

The permanent [sightline test](../../tests/sight.cpp) in `793ff8a` uses the [shared CPU ray](../../tests/vegetation_ray.hpp). It tests 513 points across the rear parapet at every shutter centre from 1296 through 1314 inclusive. Each ray must hit `theatre.revetment` first. At seven of the frames it also projects the left tip, nearest point and right tip against the previous survey. The maximum permitted error is half a pixel at 3840 × 2160. The [full result](../../out/scratch/director-r4/registered.txt) has 9,747 hits, zero misses and a maximum discrepancy of 0.173 px across 21 marks. A separate [synthetic screen](../../out/scratch/director-r4/negative.cpp) blocked every ray and the test [returned failure](../../out/scratch/director-r4/rejected.txt). This checks silhouette continuity at the sampled points. Colour, motion blur and reflections still need a visual check.

The [build](../../out/scratch/director-r4/build.log) provides separate opt-in checks for the theatre and the acropolis. The latter covers the [market sightline](acropolis.md). The market olive still obstructed part of that line in this round. Repeat the two checks after planting. For the last command replace `build/current-city.bin` with the new city cache containing the revised numbered cameras.

```sh
POD=dev ops/remote --noslot 'flock build/build.lock cmake --build build -j10'
POD=dev ops/remote --noslot './build/sight_check build/theatre-r3/city.bin'
POD=dev ops/remote --noslot './build/acropolis_check build/theatre-r3/city.bin'
POD=dev ops/remote --noslot './build/director_check build/current-city.bin'
```

The [pose list](../../out/scratch/director-r4/poses.in) selects 5 and 7. To repeat the native samples on the same dev cache, run the saved probe in a regular GPU slot.

```sh
POD=dev ops/remote 'build/director-r4/current build/theatre-r3/city.bin build/director-r4/native 3840 36 < out/scratch/director-r4/poses.in'
```

For a fresh build and matching geometry cache, the equivalent slotted calls below override both older eyes. The light comes from the renderer being tested.

```sh
POD=dev ops/remote 'set -e
  b=build/director-r4
  mkdir -p "$b"
  cache=build/theatre-r3/city.bin
  for pass in clay colour; do
    options="--spp 36 --exposure 0"
    if [ "$pass" = clay ]; then options="--clay --spp 6 --exposure -.75"; fi
    ./build/render --load "$cache" --shot 5 --w 3840 --bounces 3 $options \
      --pos -135.4,44.45,-72.25 --target -120.7,33.7,-38 --vfov 44 \
      --focus 13 --aperture .001139102 --out "$b/review-$pass-5.png"
    ./build/render --load "$cache" --shot 7 --w 3840 --bounces 3 $options \
      --pos -235.77,105.6,-160.19 --target -124,-10,96 --vfov 50 \
      --focus 80 --aperture .000986961 --out "$b/review-$pass-7.png"
  done'
```

## Round 3 · The wall, the chorus and the bowl

The [edit](../COMPOSITION.md) in `2198d38` changes still 7 and moves 7, 8 and 13. All 15 time slots, the 100 BPM score and the remaining cameras hold. The [new assembly](../../out/scratch/director-r3/short.log) includes four shorter cypresses from `d569ce0`. See its [numbered cameras](../../out/scratch/director-r3/views.tsv), [inventory](../../out/scratch/director-r3/labels.tsv) and [projection checks](../../out/scratch/director-r3/projection.txt).

The dev RTX A4500 used one fixed renderer for these comparisons, with light from `0635dfb` and the sea in development at 13:58:54 UTC. At each sampled time the [probe](../../out/scratch/director-r3/probe.cpp) updates the city, using seed 42, three indirect bounces, denoising and a centred 1/60 s shutter with analytic camera velocities. Clay goes first at six samples and −0.75 EV. Colour follows at 0 EV, 17 samples for the timed panels and 32 for the 4K singles. The samples test framing and individual cuts. Check perceived speed, the claps and the new market traffic in the scored animatic.

### Still 7 · Last sun

Compare [the original at left and new view at right](../../out/scratch/director-r3/compare-7.png) with the [earlier high view](../../out/scratch/director-r2/registered-7.png). The [terrain check](../../out/scratch/director-r3/height.txt) guided the move down the hill. In the final angle trials ([clay](../../out/scratch/director-r3/hill-e-clay.png), [colour](../../out/scratch/director-r3/hill-e-colour.png)), row three left keeps the tower large and the diagonal line of masonry clear. A [pine](../../out/scratch/director-r3/branch.txt) frames the upper right. The olive on the higher terrace is now behind the lens.

| 3840 × 2160 source | Clay | Colour |
| --- | --- | --- |
| Full frame, reduced for review | [Hill](../../out/scratch/director-r3/hill-clay.png) | [Hill](../../out/scratch/director-r3/hill-colour.png) |
| Native crop, 1376 × 986 from (1092,1010) | [Tower](../../out/scratch/director-r3/tower-clay.png) | [Tower](../../out/scratch/director-r3/tower-colour.png) |

The crown and foot of the near tower fall at (.435,.631) and (.440,.834). Both harbour arms remain in view. The new bearing puts the western island at x 1.42 and hides much of the orchestra behind the sunlit seats. A small roof enters the upper left. The near face of the tower and the slope are darker than the reference. Mean and median luma are 94 and 66 against 112 and 104. Recheck the shadow detail and glint after the sunset light pass.

### Timed panels

Read each row from left to right. Each group of three below is one row on the sheet. Sources are 1088 × 612. [Times and poses](../../out/scratch/director-r3/beats.txt) · [Trace log](../../out/scratch/director-r3/beats.log) · [Statistics](../../out/scratch/director-r3/beats-stats.txt).

| Sequence | Clay | Colour | Frames |
| --- | --- | --- | --- |
| From lane to chorus and back over the seats | [Square](../../out/scratch/director-r3/square-clay.png) | [Square](../../out/scratch/director-r3/square-colour.png) | 575, 576, 612 · 648, 684, 719 · 720, 747, 774 · 792, 819, 846 · 852, 863, 864 · 936, 990, 1007 |
| From the offering to the furled yard | [Bowl](../../out/scratch/director-r3/bowl-clay.png) | [Bowl](../../out/scratch/director-r3/bowl-colour.png) | 1260, 1278, 1295 · 1296, 1314, 1332 · 1368, 1404, 1440 · 1476, 1512, 1583 · 1584, 1620, 1655 |

**The crossing.** Compare the [original pass](../../out/scratch/director-r2/cut-b-colour-2.png) with [alternative angles](../../out/scratch/director-r3/square-b-colour.png). A 1.7 m step keeps the table and cart on opposite sides of frame 719. At 720 the raised arms are visible against the earth, with a whole bank of curved seats and five spectators above. At 863 the leader lifts both arms into the cut back across the tiers. The central gap in the market still needs the [planned walkers](../CONTRACT.md). The target mantle position on 719 is (.422,.665), just below the leader’s gesture on 720.

The first stage track came within [2.8 mm of a tile](../../out/scratch/director-r3/near.txt) at frame 852. Compare the [failed approach](../../out/scratch/director-r3/timing-a-colour.png) with the [revised pass](../../out/scratch/director-r3/timing-b-colour.png). Moving the end of the track 1.45 m away from the roof gave 1.066 m minimum clearance across the full move.

**The offering.** The [quay angles](../../out/scratch/director-r3/bowl-a-colour.png) picked up the width of the bronze lip but broke the curve at the harbour mouth. The [theatre angles](../../out/scratch/director-r3/bowl-b-colour.png) gave a single pale edge and the depth of the bowl. At 1295 the bronze spans x .304–.838 and the nearest flutes fall toward y .68. At 1296 the outer parapet spans x .308–.838, its centre reaching y .674. The right tip sits a little lower than the bronze. Over the next four bars, the theatre drops toward the lower left, the bay opens and the cliff and island appear. The [loudest stereo sample](../../out/scratch/director-r2/score.txt) remains on 1296.

The [sightline test](../../out/scratch/director-r3/sight.cpp) casts 513 rays around the parapet at radius 41.58 m, height 49.615 m and angles ±1.231 rad, every third frame from 1296 through 1314. With the old trees 22–31 rays per frame landed on cypress tips. In the [new planting](../../out/scratch/director-r3/sight.txt), all 3,591 rays meet the theatre revetment first. The lower bench points in the separate projection table are inside this contour.

### Four cuts at native size

Each source is 3840 × 2160. [Full frames in clay](../../out/scratch/director-r3/cuts-clay.png) · [Full frames in colour](../../out/scratch/director-r3/cuts-colour.png) · [Pose list](../../out/scratch/director-r3/native.txt) · [Trace log](../../out/scratch/director-r3/native.log) · [Statistics](../../out/scratch/director-r3/native-stats.txt). The [native clay crops](../../out/scratch/director-r3/edge-clay.png) and [native colour crops](../../out/scratch/director-r3/edge-colour.png) are 1000 × 806. They show the first pair from (1030,923) and the third pair from (1680,855).

| Row | Cut | Mean luma | Watch |
| --- | --- | --- | --- |
| 1 | 719 → 720 | 131 → 142 | New crossing still to come. Keep the wheel and the leader’s raised hand distinct. |
| 2 | 863 → 864 | 153 → 156 | The same two groups read together from the upper seats. |
| 3 | 1295 → 1296 | 117 → 102 | Follow the bottom contour of the bowl across the cut. The glint at upper right is close to white. |
| 4 | 1583 → 1584 | 124 → 152 | The bay opens all the way to the island. Both ends of the furled yard fit. |

### Clearance on the new planting

The [full check](../../out/scratch/director-r3/director.txt) passed all eight numbered cameras, 1,800 shutter centres, 15 moves, two holds, lighting, velocities and beat timing. The closest frame remains 864, with 0.759 m to the revetment. The table covers the four changed shots only.

| Shot | Peak m/s | Peak rotation °/s | Minimum clearance m |
| --- | ---: | ---: | --- |
| 7 still | 0 | 0 | 1.845 to the pine |
| 576–719 | 0.422 | 1.992 | 1.216 to the market floor at 719 |
| 720–863 | 0.881 | 3.178 | 1.066 to the stage roof at 863 |
| 1296–1583 | 14.343 | 4.749 | ≥2.500 |

The [standalone check](../../tests/director.cpp) also builds as `director_check`. After rebuilding the city and test from the same source, substitute the new full cache path below. The second check prints the first-hit labels along the rim.

```sh
POD=dev ops/remote --noslot 'set -e
  b=build/director-r3
  o=out/scratch/director-r3
  cache=$b/short.bin
  ./build/director_check "$cache"
  g++ -O3 -std=c++20 -Isrc "$o/sight.cpp" src/world/cameras.cpp build/libscene.a -o "$b/sight"
  "$b/sight" "$cache"'
```

For single-frame comparison, the two lists are [33 timing points](../../out/scratch/director-r3/beats.in) and [nine native views](../../out/scratch/director-r3/native.in). On dev the frozen probe took `$b/probe $cache $b/beats 1088 17 < $o/beats.in` and `$b/probe $cache $b/native 3840 32 < $o/native.in` in normal GPU slots. The city cache and full individual images stay under `build/director-r3` on dev.

## Round 2 · Previous full registration

Round 2 uses the [eight numbered poses and fifteen moves](../COMPOSITION.md) in `714a870`. The [build](../../out/scratch/director-r2/registered.log) includes all 19 modules, 26,814 meshes, 35,838,874 unique triangles, 1,585,549 instances, 84 lamps, 46 plumes and five wakes. Camera work adds no asset labels. See the [inventory](../../out/scratch/director-r2/registered-labels.tsv), [camera list](../../out/scratch/director-r2/registered-views.tsv), [projected landmarks](../../out/scratch/director-r2/projection.txt) and [lighting snapshot](../../out/scratch/director-r2/light-b.txt).

Dev RTX A4500, seed 42, centred 1/60 s shutter, three indirect bounces and denoising throughout. Clay uses six samples at −0.75 EV. Colour uses 0 EV. These checks freeze the light and sea during the camera comparison. Later lighting, sea and geometry revisions need a new check. No continuous footage was rendered for this study.

### Still registration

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

### Moving cameras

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

### Matching two cuts

Four separate 3840 × 2160 samples, 32 colour samples per pixel. [Clay](../../out/scratch/director-r2/match-clay.png) · [Colour](../../out/scratch/director-r2/match-colour.png) · [Native clay crops](../../out/scratch/director-r2/native-clay.png) · [Native colour crops](../../out/scratch/director-r2/native-colour.png) · [Statistics](../../out/scratch/director-r2/match-stats.txt). Crops are 920 × 760 starting at (1420,575) in each original.

- Top pair 431 and 432. The plug and open mouth sit just left of centre at roughly 40% of the height. The clay taps move across the stereo field. Mean luma falls from 120 to 92 moving from the sunlit berth into the potter’s shade. The focus pulls across the cut end at 4.651 m and begin again at 3.840 m.
- Bottom pair 1295 and 1296. The bowl spans about 53% of the width, matching the two roots of the moles at x .298 and .827. Mean luma rises from 116 to 133. At 3.001 m focus with a 16 mm aperture radius the nearest part of the curved band softens and the blurred columns carry some grain at native size. Check sampling and the bronze detail again with final surfaces. The [score check](../../out/scratch/director-r2/score.txt) places the loudest stereo sample pair on frame 1296.

### Repeating the clearance check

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
