# The sacred way and court · Round 1

[Module](../../src/world/acropolis.cpp) · [Inventory](../../out/scratch/acropolis-r1/labels.tsv) · [Cameras](../../out/scratch/acropolis-r1/views.tsv) · [Clay sheets](../../out/scratch/acropolis-r1/clay/) · [Colour sheets](../../out/scratch/acropolis-r1/colour/)

## Settings and panel order

The dev RTX A4500 built the four modules together with `--only terrain,acropolis,temple,sculpture`. The isolated acropolis has 312 meshes, 601,738 unique triangles and 47,735 placements. Its quarry stream starts at `0x504f525441`. Separate seeds in the source control the stone losses, planting, drainage, roofing, fittings and altar. Use `ops/remote` with `flock build/build.lock cmake --build build -j10`. Cache the combined scene at `build/acropolis-r1/revised` and supply `--inventory out/scratch/acropolis-r1/labels.tsv --list-cameras out/scratch/acropolis-r1/views.tsv`. The acropolis inventory labels are a subset of the combined TSV.

Both passes use `--quality preview --spp 12 --bounces 3 --w 1024`, renderer seed 42, denoising enabled, scene time 0 s and a centred 1/60 s exposure. Run the first pass with `--clay`. Render the four numbered cameras and the proposed olive study at 1600 × 900. The others are 1024 × 576. Use +1.1 EV inside the gate (4E–H), +2.7 EV inside the shrines (6A–H and 8G–H), and 0 EV elsewhere. The film samples use the camera positions, targets, lighting and velocities from `sampleFilm` at the indicated frames. This static architecture has no animated placements. No clip was rendered.

For both passes `N` means `out/scratch/acropolis-r1/clay/N.png` or `out/scratch/acropolis-r1/colour/N.png`. Read A–D left to right in row 1 and E–H in row 2. The single-row sheets end at D. Sheet 9 has two columns. Panels are uncropped, resized with `build/analyze sheet` to 512 × 288, or 800 × 450 on sheet 9. For each **camera stem** below, append `-face`, `-oblique`, `-join`, `-detail` in panel order. All names include the `acropolis-` prefix.

| Inventory label | Use and construction to inspect | Camera stem | Matched panels | Numbered context at 0 s |
| --- | --- | --- | --- | --- |
| `acropolis.approach` | Agora edge, approach paving, two 20-step flights and cheeks | `acropolis-approach` | 1A–D | 1, 3 |
| `acropolis.stair` | Four 30-step flights, exposed nosings, filled and retained sides, drainage and the outcropping flank | `acropolis-stair`, `acropolis-flank` | 1E–H, 12E–H | 1, 3, 8 |
| `acropolis.turns` | Six reversing 40-step flights with plumb joints, return pads, raking parapets, projecting water tables and scuppers | `acropolis-turns`, `acropolis-gutters` | 2A–D, 12A–D, 10A–C | 1, 3, 8 |
| `acropolis.porch` | Open shade porch at first turn. Fluted shafts, capital and entablature carry tied timberwork and the tiled roof. Pedestal for a lamp at the crossing | `acropolis-porch`, `acropolis-shade` | 2E–H, 8E | 1, 3, 8 |
| `acropolis.court` | Irregularly dressed flags on a fines bed with weeds, chipped joints and edged tree pits | `acropolis-court` | 3A–D, 10F–H, 11A–C, 13A | 2 |
| `acropolis.curtain` | Bonded returns, west and north wall walks, inset cap and stair access to the raised walk | `acropolis-curtain`, `acropolis-circuit` | 3E–H, 7E–H, 13B–D | 1, 2, 3, 8 |
| `acropolis.gateway` | Two four-column fronts, tall lintel between the wings, peg strips, blue triglyphs, gable rosettes, timber bearings, roof overlaps and lamp supports | `acropolis-gateway`, `acropolis-eaves`, `acropolis-shade` | 4A–D, 8A–D, 8F, 10A–F | 1, 3, 8 |
| `acropolis.leaves` | Pair of open ledged doors with lower pivot cups, spaced peened pins and suspended ring pulls | `acropolis-leaves` | 4E–H, 10D–E | 3, inside gateway |
| `acropolis.west` | East-facing shrine. Steps, deep porch, chamber threshold, inset double door, lamp tables, offering bowl and jug | `acropolis-west`, `acropolis-shade` | 5A–D, 6A–B, 8G | 2, left |
| `acropolis.north` | Open-fronted shrine, steps, wall ends carrying the architrave, painted upper work, lamp tables, offering bowl and jug | `acropolis-north`, `acropolis-shade` | 5E–H, 6E–F, 8H | 2, right |
| `acropolis.tripod` | Bronze cauldron resting in a riveted three-legged stand with feet and ring grips | `acropolis-tripod` | 6A–D, 5D | 2, inside west shrine |
| `acropolis.krater` | Fluted mixing bowl, flaring foot on stepped table, hollow mouth and two braced grips | `acropolis-krater` | 6E–H, 5E | 2, inside north shrine |
| `acropolis.altar` | Coursed base, stone top and raised fire rim, ash bed, charred sticks and uneven soot streaks | `acropolis-altar` | 7A–D, 11A–C | 2 |

The architecture and props kits use the owning assembly label. The camera stem `acropolis-shade` spans four different supports and offerings in order on sheet 8.

The 13 label rows above cover the acropolis inventory. All 88 module camera names in the TSV occur in these sheets. With the four numbered views there are 92 panels in each pass. Earlier test sheets have been set aside. Use the two named pass directories for review.

| Matched panel | Exact camera names in reading order |
| --- | --- |
| 9A–D | `1`, `2`, `3`, `8` |
| 10A–D | `acropolis-film-1008`, `acropolis-film-1038`, `acropolis-film-1068`, `acropolis-film-1080` |
| 10E–H | `acropolis-film-1102`, `acropolis-film-1113`, `acropolis-film-1127`, `acropolis-film-1151` |
| 11A–D | `acropolis-film-1152`, `acropolis-film-1220`, `acropolis-film-1259`, `acropolis-film-1260` |
| 13A–D | `acropolis-olive-study`, `acropolis-walk-head`, `acropolis-walk-foot`, `acropolis-walk-end` |

Panel 13A is also available at 1280 × 720 in [clay](../../out/scratch/acropolis-r1/clay/study.png) and [colour](../../out/scratch/acropolis-r1/colour/study.png). Its eye (123, 88.1, −57), target (96, 90.4, −80) and vertical field 32.2° are a framing study for the director. The numbered view 2 remains in 9B.

## Levels and hand-offs

The `steps` path starts at (34, 15, 42), turns at (48, 15, 42) and publishes a point at each tread centre and landing. The forty approach steps climb to (48, 21, 26). From there four 30-step flights rise 21 m. Their three 1.6 m rests give a 39 m run. The open shade porch stands on the landing from Z −13 to −19 at Y 42. Six transverse flights of 40 steps each rise 7 m per flight over 13 m in plan. The first goes east. Level return pads join each pair in the outer 3.5 m. From the base this gives 360 steps, 112.2 m of tread and a rise of 63 m. During construction each tread centre is checked against `ground()`. The cheek face and landing joints can be seen in 1G and 2C. At (34, 42) the flags stop flush with the future agora finish. Panel 1C still shows the 0.12 m bare excavation where the agora will meet the approach.

The 1.10 m walking corridor is set by the narrowest opening between columns. Its centre bends south to Z 43 around the first cheek, passes between two porch shafts at Z −16.91 and crosses the high apron at Z −44.38 on the seaward side of the gateway shafts. A final path adjustment for these clearances affects only the walking guide for the life module.

The gateway eave ends at X 53.94. The nearest shaft arris is 1.44 m from the axis at ground level. The underside of the lintel is near Y 89.22. On the flying approach the lens passes over the low outer parapet, then at Y 86.2 goes between the jambs at frame 1102. The passage stays open above the paving. The low curtain behind the eastward step in the plan runs across X 55…104 at Z −63. The cap at Y 85 stays below the ray from the market eye to the frieze at (85, 95, −80). Panels 7E, 7G, 7H and 9C show this recess and the exposed band on the east end.

Court grade is Y 84 at the gateway, temple, both bronze bases and altar. Damaged flags locally sink 4–17 mm outside the bearing sites. The soil in the edged tree pits is at Y 84.119. The first `tree` anchor is (115, 84.119, −57), intended for a framing olive with an approximately 2.7 m canopy radius. Ten more anchors supply the east, north and west margins. There are 22 `person` spots across the stair landings, courtyard and shrines.

| Effect anchor | Position in metres |
| --- | --- |
| `hearth` in the coals | (110, 85.18, −79) |
| Porch `lamp` pair | (45.04 and 50.96, 43.13, −15.14) |
| Gateway `lamp` pair | (44.915 and 51.085, 85.302, −46.95) |
| West shrine `lamp` pair | (30.967, 85.491, −79.44 and −76.56) |
| North shrine `lamp` pair | (94.56 and 97.44, 85.491, −117.092) |

## Inspection changes

The first clay silhouettes merged the switchbacks into a single flat tower. The next pass added battered buttresses, dark header courses, projection at each landing and plants in the sheltered offsets. A final check caught the closed outer lips above the discharge chutes. The open joins and end supports are visible in 12C–D and 12H. The corner courses of the inset now close the original opening at the return. The first lower flank rocks stretched into narrow spikes, so each stone now has its own height limit tied to its width. The altar gained broken pieces of fuel, split kindling, a wider soot wash and a scatter of spilled cinders. Extra wear and clusters of dry stems break up the flagstone grid. The west door camera moved off the shaft, and additional exposure resolves the dedications deep in the small shrines.

Compared with [reference 2](../../refs/ref2.png), the four-module preview shows more sky, cooler stone and fewer deep shadows. Measured with `build/analyze stats`, full-frame luma was 143.98 ± 48.16 at the registered eye and 144.22 ± 48.48 at the alternative eye. Reference luma was 134.91 ± 54.62. Mean R−B was −5.99, +3.35 and +20.83 respectively. The olive, people, lamps and plume are still downstream work. Views 1, 3 and 8 give partial context with the rest of the city omitted. The prescribed transverse stair section makes the rise considerably steeper than the photographic sketches.

# The sacred way and court · Round 2

[Isolated inventory](../../out/scratch/acropolis-r2/isolated.tsv) · [Combined inventory](../../out/scratch/acropolis-r2/labels.tsv) · [Cameras](../../out/scratch/acropolis-r2/views.tsv) · [Clay](../../out/scratch/acropolis-r2/clay/) · [Colour](../../out/scratch/acropolis-r2/colour/)

### Construction and clearances

The six reversing runs keep the original 240 tread positions. Wider stone courses step back into the slope over angular rock benches. Inclined bedding and a second set of cracks run through these benches and the smaller exposed ribs. Short tilted stones fill the triangular joints under the rising bands. At each of the three lower rests and on the upper turns, scuppers now pass through the breastwork under stone lintels. The channel starts 11 mm below the flags and falls another 109 mm to the outer lip. The front and rear views in 14A–D show the uninterrupted opening. The approach meets the agora's paved eastern threshold at Y 15 in 1C and 14E.

The return at the upper eastern corner has a shorter exposed rock bench. This was needed after eight new placements blocked the surveyed market ray. The terrain owner's [triangle test](../../tests/terrain.cpp) then reported zero terrain and zero other placements on the ray to (85,90,−80), no grade flags and no stair overlaps, with 431 points along the sacred way. Sheet 17 compares that corner. The gateway, flight lengths, landings, passage and all effect anchors retain the levels in round 1.

The recessed parapet now lies along Z −69.25 between X 55 and 104. The two returns extend 21.25 m from Z −48. Its coping tops out at Y 85. The procession follows Z −71 on an uninterrupted strip of Y 84 flags behind the wall. The inset coping has a recessed bed through the joints. Older merlons have split courses, and small banks of grass follow the more weathered sections of the paving. The shrine walls have a solid backing behind the stone joints. The two handles of the krater end in riveted leaves.

At the altar the ash mound reaches Y 85.190 at the centre. Fourteen partly burned pieces of wood surround a hollow for the flame roots. Fine dark cracks divide the flaking outer layers, with lighter ash on the raised edges. The tallest fragment reaches Y 85.251. The effects module adds live coals, light and smoke at the original (110,85.18,−79) anchor. Compare the same angles with and without the fire in sheets 7, 14 and 16.

### Panel map

Every number means the matching PNG under both pass directories. Read left to right across each row, then downward. Unless indicated otherwise, A–D are the first row and E–H the second. Each group of four with one stem uses the same suffixes in order, `-face`, `-oblique`, `-join`, `-detail`. Prefix the stems in the table with `acropolis-`, and the inventory labels with `acropolis.`.

| Label | Stems | Panels | Context |
| --- | --- | --- | --- |
| approach | approach | 1A–D, 14E | 1, 3 |
| stair | stair, flank, water | 1E–H, 12E–H, 14A–D | 1, 3, 8 |
| turns | turns, gutters | 2A–D, 12A–D, 14F, 10A–C, 15A, 17B and D | 1, 3, 8 |
| porch | porch | 2E–H, 8E | 1, 3, 8 |
| court | court | 3A–D, 10F–H, 11A–C, 15B–D | 2 |
| curtain | curtain, circuit | 3E–H, 7E–H, 13B–D, 15B–C | 1, 2, 3, 8 |
| gateway | gateway, eaves | 4A–D, 8A–D, 8F, 10A–F | 1, 3, 8 |
| leaves | leaves | 4E–H, 10D–E | 3, inside gateway |
| west | west | 5A–D, 6A–B, 8G | 2 |
| north | north | 5E–H, 6E–F, 8H | 2 |
| tripod | tripod | 6A–D, 5D | 2, inside west shrine |
| krater | krater | 6E–H, 5E | 2, inside north shrine |
| altar | altar | 7A–D, 14G–H, 16A–F, 15D | 2 |

| Panels | Cameras in order, adding `acropolis-` except for numbered views |
| --- | --- |
| 8E–H | shade-face, shade-oblique, shade-join, shade-detail |
| 9A–D, two columns | 1, 2, 3, 8 |
| 10A–H | film-1008, film-1038, film-1068, film-1080, film-1102, film-1113, film-1127, film-1151 |
| 11A–D | film-1152, film-1220, film-1259, film-1260 |
| 13A–D | olive-study, walk-head, walk-foot, walk-end. C uses the acropolis alone to see past the olive |
| 14E–H | street, beds, flame, centre |
| 15A–D, two columns | market, crest, procession, olive-study |
| 16A–F, three columns | altar-face, altar-oblique, altar-join, altar-detail, flame, centre. Acropolis alone |
| 17A–D, two columns | 3 before and after shortening the eastern rock bench, then market before and after |

### Reproduction

On the shared dev RTX A4500, build with `ops/remote` and `flock build/build.lock cmake --build build -j10`. Use `--only terrain,acropolis,agora,temple,sculpture,life,effects,vegetation` with `--cache build/acropolis-r2/scene --inventory out/scratch/acropolis-r2/labels.tsv --list-cameras out/scratch/acropolis-r2/views.tsv`. Sheet 16 and panel 13C use `--only acropolis --cache build/acropolis-r2/bare --inventory out/scratch/acropolis-r2/isolated.tsv`. The pre-trim comparison on 17A and C uses `build/acropolis-r2/before`.

The eight modules use 20,665,657 unique triangles and 722,187 placements, including 95 people. The acropolis has 525 meshes, 918,884 unique triangles, 52,032 placements and 41,367,080 triangles after instancing. Its 13 rows match across both inventories. All 99 named acropolis cameras and the four numbered views appear in the 114 panels in each pass.

Use `--quality preview --bounces 3 --w 1088` and leave denoising enabled. Set width 1536 for 9, 13A, 15 and 17. Both passes use seed 42, time 0 s and centred 1/60 s shutter. The film numbers select lens, pose and lighting samples. People, trees and fire remain at the still time. Use `--clay --spp 8 --exposure -0.69` then `--spp 14 --exposure 0` in colour. The earlier clay on 17A and C has 10 samples. Add 1.1 EV to each pass for 4E–H and 2.7 EV for 6A–H and 8G–H. With `build/analyze sheet` use 512 pixel panels except 768 on 9 and 15, 624 on 16 and 864 on 17. The numbered views show the selected modules only. The harbour, ships, housing, theatre, market stalls and other city modules are outside this test.

### Visual comparison

The [paired views](../../out/scratch/acropolis-r2/reference.png) put reference 1, 2, 3 and 8 on the left in that order, with the selected assembly on the right. Reproduce with `build/analyze sheet`, two columns of 720 pixels. Each right-hand source took 4.525, 4.293, 3.477 and 3.292 seconds respectively including PNG output under shared load.

The reverse slopes are distinct against the rock in 2A–B, 10A and 17D. In the market view the stair still takes up much more of the hillside and masks more of the temple than in the reference. This follows the 42 m rise of the switchbacks over 24 m northwards. In 9B and 11A–C the olive takes up more of the left foreground than in reference 2. The study in 15D clears the rear corner and gives a longer view of the paving. It also reveals the return of the low parapet on the left. The paved forecourt has fewer dense weed patches than in the reference, particularly around the people and plinths. The lit coals are still angular at the closest inspection distance in 14H.

# The sacred way and court · Round 3

[Full inventory](../../out/scratch/acropolis-r3/labels.tsv) · [Acropolis inventory](../../out/scratch/acropolis-r3/isolated.tsv) · [Cameras](../../out/scratch/acropolis-r3/views.tsv) · [Clay](../../out/scratch/acropolis-r3/clay/) · [Colour](../../out/scratch/acropolis-r3/colour/)

## Construction

The L-shaped elbow at the square retains its 15 m walking height. Short steps in the plinth under each approach cheek enter a packed bank. It follows the terrain and bursts through the surface in pockets of broken limestone, fines and scrub. Gravel gathers against the walls and along the outer joint of the paving. The first flight still rises 3 m in twenty steps.

At the upper turns, a low dressed curb follows the inner edge of the stair in pairs of steps. The newly exposed beds stand back at the feet, projecting further out where there is headroom. A second set of fractures dips across the first. Rooted branches follow them out into the light. On the outer returns the beds continue into the irregular flanks of the spur. The slope and plan of the six reversing flights and the finished surfaces of all seven landings are unchanged.

A splayed southeast corner under the highest east landing replaces the old square pier. Deep headers span back past the notch and successive corbels project back out to carry the full 3.5 m landing at Y = 77 m. The parapet, lintelled drain and projecting lip remain at the survey positions. Compare the view from the market eye on the right of [Round 2 sheet 17](../../out/scratch/acropolis-r2/colour/17.png) with `rock` B here.

Fire has spalled the low rim of the altar, old soot washes down the stone and the projecting plinth is chipped. Split wood lies across the back and on either side of a central hollow. The hearth stays at (110,85.18,−79) and the centre of the undisturbed ash is at Y = 85.19 m. The effects module still places individual coals against the rippled ash bed. Its flames and plume are present on `altar` and absent on `fuel`.

## Panel key

Read each PNG left to right and then down, with the same name under both pass directories. All camera names except the numbered views take the prefix `acropolis-`. The first four cameras on `approach`, `turns` and `altar` take the corresponding stem followed by `-face`, `-oblique`, `-join` and `-detail`, in order. Prefix each inventory label below with `acropolis.`.

| Sheet | Panels | Labels and contacts | Cameras in order |
| --- | --- | --- | --- |
| approach | A–D | approach, cheeks and paving | approach group |
| approach | E–H | approach against square and bank, stair and approach handoff | street, toe, foot, stair-face |
| turns | A–D | turns, tread ends and landing | turns group |
| turns | E–H | turns, shoulders and return bearings | gutters-oblique, splay, seats, crevice |
| rock | A–D | turns, curtain, rock, coping and splayed corner | oblique, market, beds, cut |
| rock | E–H | porch, stair, turns, drain, gateway | porch-face, gutters-join, film-1008, film-1038 |
| altar | A–D | altar against court and fire | altar group |
| altar | E–H | altar, ash and coals under flame | rim, fuel, flame, centre |
| fuel | A–H | altar and court without effects | same as altar |
| crossing | A–F, three columns | turns, last parapet, gateway and leaves | film-1063 through film-1068 |
| views | A–D, two columns | whole city, stair and spur in 1, 3 and 8, altar in 2 | 1, 2, 3, 8 |
| window | A–B, two columns | turns, curtain, upper columns and wild olive | market, adjusted target and lens, frames 0 and 704 |

Only `approach`, `turns` and `altar` change geometry. The Round 2 label table supplies the dedicated inspections for `stair`, `porch`, `court`, `curtain`, `gateway`, `leaves`, `west`, `north`, `tripod` and `krater`.

## Reproduction

The dev RTX A4500 ran the build with `ops/remote` and `flock build/build.lock cmake --build build -j10`. A copy of the executable at `build/acropolis-r3/render` froze the assembly. The geometry in this round is from `149aabf`. The original cache used the camera set before the new theatre and hillside studies. Views 1, 2, 3, 8 and the passage to the gate retain their registrations.

For the fuel sheet, build with `--only acropolis`. The module generated 781 meshes, 1,347,098 unique triangles and 59,803 placements, or 53,024,758 triangles after instancing. Save `--inventory out/scratch/acropolis-r3/isolated.tsv`. The quarry begins at seed `0x504f525441`. The apron, cut corner and new rocky beds have independent streams. Rebuild without `--only` for the other seven sheets. Use `--cache build/acropolis-r3/scene.bin --inventory out/scratch/acropolis-r3/labels.tsv --list-cameras out/scratch/acropolis-r3/views.tsv`. The full scene contains 31,040 meshes, 51,435,371 unique triangles, 1,964,941 placements, 310 people and 84 lamps. The 13 acropolis inventory rows agree across both builds.

Use `--load build/acropolis-r3/scene.bin --quality preview --bounces 3` with denoising, seed 42, time 0 s and centred 1/60 s shutter. Render all the camera names in a size group as a comma-delimited list. For the first pass use `--clay --spp 8 --exposure -0.75`. In colour use 0 EV and 15 samples, except 17 on `window`. Sheet order is identical in both passes.

| Sheets | Source pixels | Panel width with `build/analyze sheet` | Columns | Time |
| --- | --- | --- | --- | --- |
| approach, turns, rock, altar | 1088 × 612 | 544 | 4 | 0 s, including rock G and H which use the registered moving lenses |
| fuel | 1088 × 612 | 612 | 4 | 0 s |
| views | 1472 × 828 | 832 | 2 | 0 s |
| crossing | 928 × 522 | 640 | 3 | Each shutter centre at frame / 30 s |
| window | 1216 × 684 | 856 | 2 | 0 s, 23.4666667 s |

For `window` use `--shot acropolis-market --target 85,92.5,-80 --vfov 5.9`. The eye remains at (−10,16.65,81.5). For `rock` B keep the regular 14° study and target (85,90,−80). The numbered market view is `views` C. The crossing and window panels are individual stills.

## Contacts and open sightline issue

**Footing.** In [approach B, C, F and G](../../out/scratch/acropolis-r3/colour/approach.png) the old scooped hollow is now occupied by the projecting steps of the plinth, broken stone and bank. [Turns C and G–H](../../out/scratch/acropolis-r3/colour/turns.png) show the dressed end at the paved return and the curb against the native rock. In [rock C and F](../../out/scratch/acropolis-r3/colour/rock.png) the sloping coping and open channel sit above the facing. At the very closest angles the rubble is still angular, and the switchbacks form a stronger architectural stripe on the cliff than in reference 3.

**Grade and headroom.** The [site survey](../../out/scratch/acropolis-r3/survey.txt) used the terrain, houses, potters and acropolis modules and the [terrain test](../../tests/terrain.cpp), following [terrain Round 4](terrain.md). It found zero grade flags across the 431 sacred way points, zero overlaps with the stair and zero market ray hits in that build. The [access check](../../out/scratch/acropolis-r3/access.txt) also casts five rays down from 2.21 m above the middle of each of the 240 reversing treads, at centre and offsets ±0.355 and ±0.710 m. The filter accepts only acropolis geometry. Five rays initially met the backing slope 117.5 mm below the tread through open joints. The added bed of compacted chips closes these joints. All 1,200 samples now finish within 14 mm of nominal. The test samples the walking lane, leaving hand contact with guards and the extreme edges to visual inspection.

**Moving eye.** The [track report](../../out/scratch/acropolis-r3/track.txt) uses `Probe` and `Report` from [the director test](../../tests/director.cpp) on full scene geometry for the four relevant stills and every shutter centre 1008–1151. It reserves lens radius and relative travel over half the 1/60 s shutter. The closest surface is `acropolis.turns` at frame 1084 with 1.1891 m clear. Each frame 1063–1068 clears at least the 2.5 m search radius. In [the six frames](../../out/scratch/acropolis-r3/colour/crossing.png) the parapet falls away steadily as the light paving appears between the open doors. To repeat the clearance calculation run `build/director_check build/acropolis-r3/scene.bin` from the same build as its cache. The per-frame rows use a fresh `Report` for each of those six frames. After the freeze, two unrelated still registrations changed. A later all-stills registration check stopped at view 5, so the recorded subset uses the stored poses for stills 1, 2, 3 and 8 and verifies the six stored gate poses against `sampleFilm`.

**Fire.** Compare the two views of the split ends at D and H on [fuel](../../out/scratch/acropolis-r3/colour/fuel.png) and [altar](../../out/scratch/acropolis-r3/colour/altar.png). The flame roots and red coals are visible between the pieces. The smoke rises clear of the rim at the scale of view 2. The ash chips and coals show individual facets in the extreme close-ups.

**Market.** In [the narrow study](../../out/scratch/acropolis-r3/colour/window.png), four front capitals show beyond the returning masonry. The higher rays to Y = 91.5…95 m clear the complete city. A wild olive just below the inset still breaks the lower part of the window. The tree in [rock D](../../out/scratch/acropolis-r3/colour/rock.png) has a trunk at (62.6177,69.5155,−42.6618), placement 1489177 in this assembly. Its upper foliage crosses the low ray in [the full view](../../out/scratch/acropolis-r3/colour/views.png) C.

Use the [standalone C++ check](../../tests/acropolis.cpp) via `ops/remote` on a freshly built city with the vegetation included. The following commands run inside the project on the dev pod.

```sh
d=build/acropolis-r3
flock build/build.lock c++ -std=c++20 -O2 -Wall -Wextra -Isrc tests/acropolis.cpp build/libscene.a -o "$d/check"
"$d/check" "$d/scene.bin" >out/scratch/acropolis-r3/access.txt
```

The eye is fixed at view 3 for a still and then for the 144 frame centres from 576 to 719. Each row records 21 rays to (85,Y,−80) with Y increasing by 0.25 m from 90 to 95. An X records a hit before the endpoint after excluding the temple itself. A separate pass tests the acropolis alone under any nearer foliage. The coordinates on each frame row give the closest hit across that row. The rows at the end give the nearest hit per height across the 144 moving samples.

The check returns **1** on this frozen build. The ray to Y = 90 m met foliage at time zero and on 77 of the 144 moving samples, with the nearest hit at frame 582 at (62.98738,73.00394,−42.57854). At least one of the lower six rays crosses foliage on every sampled frame. All 464 first hits were `vegetation.wild`. The acropolis registered zero hits across 3,024 moving samples. Repeat the check after adjusting the planting. A subsequent change to the tree should be evaluated against the same register of targets and the same moving cloth.

# Rock seats and gateway approach · Round 4

The revised [approach](../../out/scratch/acropolis-r4/colour/bearing.png) has a wider foot with a dark foundation course and a paler cap. The bank steps back under the lip. Compare the last three panels of the [old isolated return](../../out/scratch/terrain-r7/colour/return.png) with the [new isolated view](../../out/scratch/acropolis-r4/colour/revisit.png). The lower rock now recedes behind paired headers in the side of the cut. The outcrop can overhang the steps again above 2.55 m. A continuous stone channel runs between the headers and the walking edge. Harder, pale outer lips frame the darker bed and small pockets of grit.

The way through the [last turn](../../out/scratch/acropolis-r4/colour/gate.png) passes round the end pier and between the parapet and the front rank of columns. The centre of the crosswalk guard now stands 0.82 m above the landing. Its upper course is 12 cm shallower. The two tall end piers, lower course and projecting drain remain in place. Along each flight and across the return a lighter strip follows foot travel. The most worn stones sit 5.5 mm below the original level. The stair pitch, route, gateway, planted anchors, lamp and court have the same survey positions as in Round 3.

## Reading the contact sheets

See [clay](../../out/scratch/acropolis-r4/clay/) then [colour](../../out/scratch/acropolis-r4/colour/). Read each sheet across, starting at the top. Camera names take the prefix `acropolis-` except for numbered city views. Inventory names take `acropolis.`. Changes are confined to `approach` and `turns`. The other subjects in the table are contacts.

| Sheet | Panels | Labels and purpose | Camera names in order |
| --- | --- | --- | --- |
| revisit | A–D | turns, approach with surroundings removed, same angles as terrain R7 return | cut, seats, crevice, toe |
| bearing | A–D | approach in use, plinth side, lower corner, bank from above | approach-oblique, footing, toe, batter |
| arrive | A–F | turns at the head of each flight from the stair | arrive-0 through arrive-5 |
| return | A–F | turns looking back over both flights from above the level pad, gateway at F | return-0 through return-5 |
| channel | A–D | turns against rock, waterway beside the nosings and close joint | seats, crevice, invert-1, rill |
| channel | E–F | turns, projecting outlet at a return and entry at the top walk | gutters-join, top-drain |
| gate | A–C | turns, gateway, last flight, corner, reverse view along crosswalk | pass, pivot, top-reverse |
| gate | D–F | turns, gateway, leaves and court looking into and back through the doorway | gate-turn, enter, leave |
| context | A–C | stair, turns, gateway, temple and spur | 1, 3, 8 |
| context | D–F | turns, porch, bearing of the high east return and temple window from market | turns-oblique, splay, market |
| door | A–F | turns, gateway, leaves and court at successive lens positions | film-1063 through film-1068 |
| threshold | A–B | turns, gateway and leaves, previous and current city at the same shutter centre | film-1068 twice |
| threshold | C–D | turns to gateway from the end of the landing and from over the guard | pass with override, film-1080 |

## Registration and rendering

The [assembled inventory](../../out/scratch/acropolis-r4/labels.tsv) and [camera table](../../out/scratch/acropolis-r4/views.tsv) are from the same build as the theatre Round 4 review. The shared frozen dev executable is `build/theatre-r4/render`, paired with `build/theatre-r4/city.bin`. The city generated 33,187 meshes, 62,221,741 unique triangles, 2,034,179 placements and 87 lamps. The [separate assembly](../../out/scratch/acropolis-r4/isolated.tsv) for `revisit` used `build/acropolis-r4/render --only acropolis --cache build/acropolis-r4/stair.bin` and generated 781 meshes, 1,347,098 unique triangles and 61,094 placements. The two affected rows match the full city. The main quarry seed remains `0x504f525441`. A separate stream per flight sets the trim and gravel.

Render with the corresponding executable and `--load` cache, `--quality preview --w 992 --bounces 3`, seed 42, denoising, time 0 s and 1/60 s shutter. Use `--spp 7 --clay --exposure -.72` first, then colour at 12 samples and 0 EV. The isolated `revisit` uses 976 × 549, 8 and 15 samples respectively. Each batch uses a comma-separated `--shot` list. The dev RTX A4500 took 16.0 s for the 34 assembled registered stills in clay, 27.1 s in colour, exclusive of the timed views.

* For `bearing` B–D use `--lighting 7` with +0.19 EV in clay and +0.23 EV in colour. Clay retains the renderer's fixed morning light. The west face of the plinth catches the low afternoon sun in colour.
* For `door`, hold the people and weather at 35.6 s to isolate the change of lens position. Use the registered moving cameras 1063–1068. Their shutter velocities remain in effect. The geometric checks below use the changing scene at each shutter centre.
* On `threshold` use 35.6 s at A and B. For A only use the former `build/understory-r2/final --load build/understory-r2/review.bin`. At C use `--shot acropolis-pass --pos 39.06,85.68,-43.03 --target 43.65,84.84,-43.18 --vfov 76` at 0 s. For D use 36.0 s.
* Use `build/analyze sheet` with four columns at 490 px for revisit, 476 px for bearing. Use three columns at 444 px for arrive and return, 476 px for channel and gate, 512 px for context, 412 px for door. Use two at 584 px for threshold.

## Access checks

Run the [acropolis test](../../tests/acropolis.cpp) via `ops/remote --noslot` on the shared full cache. The project build uses `flock build/build.lock cmake --build build -j10`.

```sh
d=build/acropolis-r4
flock build/build.lock c++ -std=c++20 -O2 -Wall -Wextra -Isrc tests/acropolis.cpp build/libscene.a -o "$d/check"
"$d/check" build/theatre-r4/city.bin >out/scratch/acropolis-r4/access.txt
```

The [run log](../../out/scratch/acropolis-r4/access.txt) reports the following results on the full city.

| Sample | Result |
| --- | --- |
| Seven rays per tread from 2.21 m up, spaced 355 mm across the walking lane | 1,680 within 14 mm of the tread height |
| Three points per step along the middle of the sloping gutter, down from 1.42 m | 720 within 23 mm of the bed |
| Three lines 310 mm apart along each level turn, round the pier and through the gateway to Z = −55 | 1,293 within −40 to +14 mm of the finished level, allowing 33 mm for pavement joints |
| Three rays at shutter centre from each stored lens 1063–1068 to its target and 1 m either side | 18 clear |
| View 3 eye to the 21 targets on the temple, at rest and on each of frames 576–719 | No obstruction on the still or on 3,024 moving samples |

The first test measures acropolis geometry. The next two include both acropolis and terrain. Those tests omit people. Both views through the gateway and market window include the moving city. The checks sample the route and the view through the doorway. They cannot establish continuous solid contact under buried courses or the footing of individual walkers.

On the [shared camera test](../../out/scratch/union74/director.log), the closest surface to the lens across 1008–1151 is `acropolis.turns` at frame 1084. Clearance after allowing for aperture and relative shutter travel is 1.3091 m.

The [comparative views](../../out/scratch/acropolis-r4/colour/threshold.png) A–B keep the frame 1068 eye at (48,85.5741,−38.6667). The top of the nearby guard drops about 11 pixels at the displayed 584 px width. More shaded paving appears inside the doorway. The guard remains soft and conspicuous below the entry. The turn is clearest at [return F](../../out/scratch/acropolis-r4/colour/return.png) and [gate A–D](../../out/scratch/acropolis-r4/colour/gate.png). The closest corner remains sharply cut. A moving figure crosses the lower left edge in arrive E, and the shade at the base of the bank remains deep in the morning view of revisit D.

# Foundation seats and runoff · Round 5

## What changed

At the approach the lower flights have 32 half-metre seats along either side. Each seat steps up with the grade. A course of headers rests on the dressed shelf, then shorter stretchers and a projecting cap. Broken scales gather against its toe. Terrain Round 9 lowers the outside bank and keeps loose material away from both cheeks. The foot of the roughened face extends below the queried ground.

Above the porch the groove for the inner curb now cuts further back into the overhanging rock. Each tread pair has a visible backing and cap. On the outside flank of every turn, upright joints follow steps in the exposed bed. The number and width of these steps vary with the outcrop. The high eastern corner has its own diagonal foundation. Three rises in the native rock carry double courses and long through stones beneath a series of deep projecting headers. These leave the view from the market to the temple open. The six landings, gateway, upper guard and temple retain the previous levels.

The high edge of each return collects the runoff from the flight above. Paired checks continue along the outside wall and turn back towards a low lintelled opening. The first end above the porch uses a short slotted catch basin. At the five other feet the open channel descends through the parapet between the projecting jaws of a trough. Three outriggers support the spout. The carved end narrows to a projecting groove, with a broken mineral crust on the underside and residue on the supporting courses. The same profile appears on the lower straight stair. The season is dry.

## Sheet key

Read [clay](../../out/scratch/acropolis-r5/clay/) before [colour](../../out/scratch/acropolis-r5/colour/). Read panels across, then down. Except for 3 and 8, camera names take the prefix `acropolis-`. The [inventory](../../out/scratch/acropolis-r5/labels.tsv) and [camera poses](../../out/scratch/acropolis-r5/views.tsv) cover the shared assembly. The [isolated inventory](../../out/scratch/acropolis-r5/isolated.tsv) covers views with the surrounding terrain removed. Prior evidence applies to unchanged assemblies.

| Sheet | Panels | Label and contact | Camera names in order |
| --- | --- | --- | --- |
| foot | A–D | acropolis.approach in use, toe, west elevation and return | approach-oblique, footing, bed-face, bed-oblique |
| foot | E–H | acropolis.approach against the paired cut, close packing and stepped seats | bed-join, rim-day, bank-day, beds-day |
| rock | A–D | acropolis.turns, inside capstones and backing with the rock overhead | seats, crevice, seam, rake |
| lower | A–D | acropolis.stair, outlet on the straight climb, seats and lintel | water-face, water-oblique, water-join, water-detail |
| drain | A–D | acropolis.turns, channel on the 63 m landing, fall to the outlet and through its opening | run-face, run-oblique, run-join, run-detail |
| drain | E–H | acropolis.turns, entry at the stair, discharge, lip and supporting courses | inlet, throat, lip, underside |
| exposed | A–F | acropolis.turns, six outer seats in isolation with the bare ground removed | abut-0 through abut-5 |
| seats | A–D | acropolis.turns, eastern splay, diagonal shelf and low angle | splay, stitch, diagonal, ties |
| scope | A–D | acropolis.turns and acropolis.stair against the crag, oblique and market opening | 3, 8, turns-oblique, market |
| porch | A–C | acropolis.turns, exposed ledges of two west supports and first catch basin | heel-1, heel-3, inlet with override |
| flanks | A–I | acropolis.turns, six outer contacts with terrain, splay, spout and dusk study | abut-0 through abut-5, saddle, gully, 8 with override |

## Reproduction and findings

On dev the frozen executable is `build/acropolis-r5/render`. The shared `--cache build/acropolis-r5/city.bin` took 117.309 s for 33,537 meshes, 63,605,504 unique triangles, 2,163,170 instances and 87 lamps. Terrain Round 9 cut the apron to grade minus 0.90 m, easing at the ends, and reserved 0.78 m outside the upper cheeks for the ledges. The isolated `--only acropolis --cache build/acropolis-r5/stair.bin` took 1.827 s for 881 meshes, 1,645,304 triangles and 61,526 placements. Counts of 3,554 approach, 7,012 stair and 20,439 turns placements agree in both builds. The quarry seed is 0x504f525441, the bench seed 63291 plus index, the lower ledges 216562 plus sign and the drains 916641 plus index.

On the RTX A4500 use `--load` with the relevant cache and comma-separated `--shot` names at `--quality preview --bounces 3`, seed 42, denoised, time zero and 1/60 s shutter. Isolated exposures for exposed and porch use 928 × 522, clay 8 spp at −0.31 EV then colour 13 spp at 0 EV. Porch C uses `--pos 39.686,43.461,-20.261 --target 38.94,42.1,-21.587 --vfov 53`. The 44 assembled angles at 992 × 558 took 23.314 s clay at 7 spp and −0.42 EV then 44.563 s colour at 12 spp and 0 EV. Flanks I adds `--target 48,63,-29 --vfov 10.8 --focus 274` to 8 at the same settings, 5.686 and 6.179 s. Sheet panel widths are foot 448, rock 462, lower 440, drain 472, exposed 436, seats 466, scope 540, porch 412 and flanks 352 pixels.

The first drainage probe found a 22 mm dip near the lip. After recutting the outlet, [the assembled survey](../../out/scratch/acropolis-r5/access.txt) passed all 1,715 gutter samples within 21 mm across five turns, 720 channel samples within 23 mm, 1,680 tread samples within 14 mm and 1,293 landing and gateway probes within −40 to +14 mm. All 18 gateway rays at frames 1063–1068 and 3,024 market rays over frames 576–719 to elevations 90–95 m cleared. Reproduce with `c++ -std=c++20 -O2 -Wall -Wextra -Isrc tests/acropolis.cpp build/libscene.a -o build/acropolis-r5/check` then run the check on the city cache. These are sampled geometric checks. They omit flow simulation and continuous pedestrian motion.

Foot F shows the bottom step entering the bank and drain D shows daylight through the wall. The west rock partly hides two ledges in flanks D and F, so compare the matching isolated panels. Some exposed cut faces remain angular. At the scale of 3 and especially at dusk in 8, the large steps read together and small packing stones disappear.

# Sloping bond and fractured heels · Round 6

## Revision

The lower apron now has a continuous inclined course of long stretchers across the short bearing steps. A second line breaks the bond again under the drip edge. The level step at each seat takes a skew stone, with irregular scales and fragments against the bank. On the inside of the six high flights, a separate rising cap carries across the ends of the lower skew stones. The exposed crest of the slab behind it recedes into the backing low down. At the top crossing the projecting belt now stops behind the rising edge and leaves its outlet open.

At the six returns the lengths of exposed masonry depend on the height of the cut. When the rock falls away, adjacent walls share coursing across the ledges and break their joints by varying the lengths of the blocks. Outside this cut a face with two intersecting sets of inclined joints rises above the wall foot. The broken crown follows a different line up each flank. At the eastern splay a narrower sliver bridges the three shelves and at the west ends, four successive heavy beds dip out of the cutting towards the market. The broadest of these go into the neighbouring spur. The old 780 mm seat and the terrain mesh are unchanged. The dry outlets, route, actor anchors, gateway and court retain their previous locations.

## Panel guide

Inspect [clay](../../out/scratch/acropolis-r6/clay/) before [colour](../../out/scratch/acropolis-r6/colour/), from left to right then down. Only the two revised labels and their contacts are listed. See [the inventory](../../out/scratch/acropolis-r6/labels.tsv) and [view settings](../../out/scratch/acropolis-r6/views.tsv). The unnumbered names in the table take the prefix `acropolis-` except the two `terrain-` views.

| Inventory label | Function and contact | Matched sheet | Views in order |
| --- | --- | --- | --- |
| acropolis.approach | Occupied stair, inclined course at the west bank, footing against the east bank | foot A–C | approach-oblique, bed-oblique, bank-day |
| acropolis.approach | Cap over the rising joint, side elevation, turn at the base | foot D–F | rim-day, bed-face, footing |
| acropolis.turns | Inside elbow, cap behind the walking lane, skew beds, reverse down the incline | inner A–D | seats, crevice, seam, rake |
| acropolis.turns | Six landings in climbing order, outer seats against the native rock | rock A–F | abut-0 through abut-5 |
| acropolis.turns | Eastern cleft, western cleft, diagonal buttress on its shelves | rock G–I | terrain-rebate-join, terrain-rebate-detail, diagonal |
| acropolis.turns | Market, harbour, closer study from the market eye, stair from the west | scope A–D | 3, 8, market, turns-oblique |
| acropolis.turns | View up the turns and detail at dusk | scope E–F | film-1008, 8 with the lens settings below |

## Tests and settings

A preliminary [terrain and stair study](../../out/scratch/acropolis-r6/first.png) took 43.838 s to build and 2.225 s to render at 544 × 306, 4 spp, 2 bounces, −0.48 EV. In order the four columns show bed-face, bank-day, seats, crevice, abut-0 through abut-5, terrain-rebate-join, terrain-rebate-detail, market, turns-oblique, saddle and front. The [isolated recheck](../../out/scratch/acropolis-r6/second.png) used 624 × 351, 6 spp, 2 bounces and −0.53 EV. It took 1.966 s to build and 0.856 s to render. Read abut-1, splay, diagonal, seam, rake, bed-join, cut and beds-day. This clay study precedes the westward extension of the three lowest sets of strata on the west faces.

The first check reported two high channel samples after the change to the backing altered the seed sequence for the gutter plants. Restoring the original draws preserved the old distribution. A new survey in `tests/acropolis.cpp` follows the two cap lines at 100 mm intervals. At the foot three rays reached the course below through the joints. On the upper runs the probe initially followed the rear of the stone into the backing. Following the outer line of the handhold exposed a projecting belt near the top landing. The final build includes the bedding within the cap joints and a narrower belt behind the head walk.

The frozen dev assembly `build/acropolis-r6/render --cache build/acropolis-r6/city.bin --inventory out/scratch/acropolis-r6/labels.tsv --list-cameras out/scratch/acropolis-r6/views.tsv` built in 152.253 s. It contains 34,415 meshes, 74,684,268 unique triangles, 2,291,103 placements and 87 lamps. The approach contributes 3,849 placements and the turns 21,143. Fixed seeds include 216562 plus side for the lower bed, 118128 plus flight for the inclined coping and 582555 plus turn for the projecting cliff.

Run `build/acropolis-r6/check build/acropolis-r6/city.bin` using the CMake acropolis_check target. [The full result](../../out/scratch/acropolis-r6/access.txt) shows all 320 lower and 780 inside coping checks within −41 to +23 mm, all 1,680 tread, 720 channel, 1,715 return drain and 1,293 pad and doorway probes within the Round 5 bounds, and clear views through the gate and to the market target for the same frames and rays as before. These probes do not establish hydraulic behaviour, continuous support or individual foot contact.

All final panels are uncropped 832 × 468 previews from the same cache, seed 42, three indirect bounces, 1/60 s shutter and time zero on the dev RTX A4500. Scope E uses the view from film frame 1008 with the scene at time zero. Scope F keeps the harbour eye in 8 with `--target 48,61,-29 --vfov 12.1 --focus 278`. The clay batch took 13.335 s plus 6.429 s for the extra lens at 7 spp and −0.54 EV. The four clay sheet panel widths in table order are 314, 338, 306 and 342 px.

The matching colour batch at 11 spp and zero EV took 19.902 s plus 6.278 s for scope F. To limit storage, the sheets carry the same frames at panel widths 267, 287, 260 and 291 px. In foot C–E a sloping band now crosses the short steps in the bed. In inner A and B the low edge runs free beneath the rock, with the high overhang still visible. Rock G and H show the former dark slots interrupted by broken stone. A narrow cleft remains on the east and the closer west spur hides part of the wall foot. Several of the smaller projections are angular. Scope C and F retain the exposed temple columns and show how much wall the higher shoulders cover. The upper runs still look narrow from the harbour, and walkers on the lower flight are difficult to distinguish at this scale.

# The stepped foundations · Round 7

## Construction

The six switchbacks and the oblique east corner now share a single stepped section between the rock and the wall. The former upper shell of loose rock rose independently of the dressed ledges. Its sharp ends projected in front of the stones. The new section sets the cut height and the number of masonry courses together. The width of the damp-stained first course leaves a margin of exposed rock. The next strip falls away to shed water. Fractures return around the exposed ends. The stone ledges carry scales of chipped limestone, weeds and sparse thorn. The corbel courses above the diagonal have a more gradual change in projection.

The wall of the inner curb now uses long inclined stretchers bedded under a projecting cap. The sloping channel has a deeper lip reaching into the stair bed. A short two-part heel follows the change in fall where the flight enters the level gutter. Above the valley the capstones have a brighter finish and the drip projects another 98 mm outwards. The walking line has the same width.

## Panel guide

Read the [clay sheets](../../out/scratch/acropolis-r7/clay/) before their [colour matches](../../out/scratch/acropolis-r7/colour/), across then down. The revised label is `acropolis.turns`. Terrain, stair levels, route and temple geometry are unchanged by this round. The [inventory](../../out/scratch/acropolis-r7/labels.tsv), [camera list](../../out/scratch/acropolis-r7/views.tsv) and [source hashes](../../out/scratch/acropolis-r7/inputs.txt) are for the partial assembly. Unnumbered names take the prefix `acropolis-` except where `terrain-` is specified. The four standard suffixes are face, oblique, join and detail in order.

| Sheet | Panels | Camera names | Inspect |
| --- | --- | --- | --- |
| returns | A–F | abut-0 through abut-5 | Outside walls ascending in order, dressed seats against both flanks of the spur |
| returns | G–H | terrain-rebate-join, terrain-rebate-detail | East and west cuts from the viewpoints of the earlier cleft studies |
| seat | A–D | ledge, four standard suffixes | Cut at the third turn, horizontal bearing, lip and angular step between adjacent seats |
| seat | E–H | spring, four standard suffixes | East and west ends of the two highest returns, two angles each |
| inside | A–D | seats, crevice, seam, rake | Inclined cap, inner lip, joints and reverse downhill |
| inside | E–H | outfall, four standard suffixes | Channel from the flight into the landing, heel and view up the slot |
| drop | A–D | inlet, run-oblique, run-join, throat | Third landing from the incoming channel to the projecting spout under the lintel |
| cleft | A–D | terrain-bench, four standard suffixes | Earlier terrain bench poses, showing the cut below the wall, from both directions |
| cleft | E–F | diagonal, saddle | Projecting corner and the lower bed beneath it |
| scope | A–C | 3, 8, terrain-film-648 | Angle from the market and harbour, then the moving market camera at 21.6 s |
| scope | D–F | lens-3, lens-8, turns-oblique | Same still eyes with 24° and 13° vertical lenses on the ascent, then high side view |

## Iteration and checks

The [first neutral](../../out/scratch/acropolis-r7/survey.png) and [first colour](../../out/scratch/acropolis-r7/try.png) pass used the terrain and acropolis only. Read abut-0 to abut-5, diagonal, saddle, terrain-bench in standard order, terrain-rebate-join and -detail, market and turns-oblique. At 736 × 414, 3 bounces, 7 and 10 spp, −0.63 and zero EV, the two batches took 4.219 and 5.836 s. Cache construction took 57.981 s. The exposed western end had a faceted fan and the eastern return ended abruptly. A second build carried the split faces around the corners and lowered the bed under the first course of the eastern return.

The [second clay study](../../out/scratch/acropolis-r7/middle.png) shows terrain-rebate-detail then -join, abut-4 and -5, and the ledge, spring and outfall groups in standard order. The earliest close views of the ledge and western end looked straight into the neighbouring spur. Several final cameras move higher. The intermediate 656 × 369 study used 2 bounces, 6 spp and −0.54 EV. Construction took 57.330 s and rendering 2.911 s. Two height probes found the diagonal heel projecting over the preceding return drain at X 55.62 and 55.66. The final heel recedes behind the channel here. Neither the terrain nor the channel moved.

## Final assembly and limits

On studio the frozen executable `build/acropolis-r7/render` built `build/acropolis-r7/district.bin` with `--only acropolis,terrain,temple,agora`, cache, inventory and camera export in 64.863 s. The assembly has 20,649 meshes, 20,994,777 unique triangles and 912,164 instances, of which 20,287 are `acropolis.turns`. The quarry seed remains 0x504f525441, the foundation seed is 1951037 plus 29 times its index. The diagonal is index 6. The partial assembly deliberately omits people, town, ships, market stalls and several other layers. The empty harbour and town pads in scope are outside this test.

All final frames use the same cache on the studio A40, preview, three indirect bounces, seed 42, shutter 1/60 s and time zero except scope C. The 35-view comma batch at 944 × 531 ran for 14.521 s at 8 spp and −0.654 EV in clay, then 17.729 s at 13 spp and zero EV in colour. Scope C used the same settings with `--shot terrain-film-648 --time 21.6`, 2.263 and 2.401 s. The additional drop angles used 704 × 396 at the same sample counts, 2.249 and 2.540 s. The uncropped display widths are 336 px for returns, 348 for seat, 338 for inside, 249 for drop, 342 for cleft and 364 for scope.

The [district results](../../out/scratch/acropolis-r7/access.txt) come from `build/acropolis-r7/check build/acropolis-r7/district.bin`, a frozen copy of the CMake acropolis_check target. The new survey shoots short rays from inside the lowest course and inside its seat, in opposite directions. Four or more of the five pairs on each of the 29 horizontal cuts must find both surfaces at the expected 2 mm embedment within 1 mm. Of 145 pairs, 143 did so directly. The two exceptions occur on the first and fourth returns at coordinates 7.7682 and 5.7226 m along their walls. All four neighbours at ±60 mm meet the specified depth. These samples are consistent with local breaks at joints. They cannot certify continuous buried support or the stability of the masonry.

The 1,680 tread, 720 channel, 1,715 return drain, 1,100 coping and 1,293 landing and doorway samples all pass. The 18 gateway checks across 1063–1068 and the fixed-eye 3,024 temple rays across 576–719 are clear in this assembly. The route and drain probes inspect geometry. They do not track pedestrian footfalls or flowing water.

Compare the three rising seats in cleft F with the previously exposed spike. Seat D, F and H resolve the projecting stone edge over the native cut. In seat C a foreground mass still masks part of the horizontal joint. A narrow dark split remains where the west ledge meets the cliff in returns H. The projecting courses in cleft E still form strong bands. Inside E–H and drop A–D show how runoff leaves the rising stretch and crosses to the outlet. The upper flights remain more distinct in the market view than from the harbour at dusk.
