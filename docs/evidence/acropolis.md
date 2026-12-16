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
