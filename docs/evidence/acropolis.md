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
