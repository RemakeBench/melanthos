# The hillside houses and streets · inspection 1

## Occupation

The [survey](../../out/scratch/houses-r1/plots.txt) lists **261 compounds** in 53 strips. The [potters’ stair](potters.md) adds 16 more. Each plot has a street door, an enclosed lower court, a side room with its own door, a stone stair to a raised terrace and a pair of communicating rooms uphill. The ground floor includes a room for sleeping and another for eating or working. The loft is reached from the court via the raised terrace.

Five roof arrangements give the plots their survey names. There are 39 open terraces under a long roof, 69 long roofs with a shaded porch, 46 lower houses with the gable facing the court, 31 full upper storeys and 76 shorter upper rooms beside a lower roof slung from the side wall. The last two groups can also turn their gables towards the street. The widths, hands, front alignments, exposed foundation heights, roof pitches, corner rooms, openings, wall finishes and uses of the courts vary independently. There are 109 bracketed entrance roofs, 180 pottery shelves, 68 outdoor tables with fresh figs, 81 cisterns and 49 trained grapevines. The interiors and courtyard furniture share the [architectural](architecture.md) and [pottery](props.md) kits.

The [cut under each plot](../../src/houses.hpp) runs level across the contour. A higher cut takes the back rooms. Watch the exposed retaining beds while climbing the public stairs. Where a flight meets a lane its watercourse stops short of the crossing. The lower and upper flights are independent. A shuttered room on a short terrace may face a much higher lane behind it.

## Connections

| Site | Passage and finished levels in metres |
| --- | --- |
| Market stair | From X −14.5 to −5.5. From the agora at Z 82, Y 15, take 18 steps down to the rest at Z 93.5–95.5, Y 12.18. Two flights of 20 lead to rests at Z 107–109, Y 8.82 and Z 120.5–122.5, Y 5.45. Then 18 lead to Z 132, Y 2.5 and seven gentler steps lead through the [harbour gate](walls.md) to the apron at Z 135.82–136, Y 1.5. The kerbs and the cheek walls stop clear of the piers on this last flight. |
| West gate | At Z 48 the 3.2 m lane comes off the gate road at X −195.134, Y 17.50. A rutted bank rises continuously to X −191, Y 17.84. The paved way runs past house thresholds until X −64.85. Seventeen drops bring pedestrians into the square at X −60, Y 15. |
| East gate | The matching bank runs from X 191.536, Y 17.50 to X 187, Y 17.84. Laden carts can reach the first residential frontage on either side of town. Pedestrians cross the potters’ stair and continue west. The last 17 drops to the agora run from X 38.85 to X 34. |
| Workshop crossing | The two short paved links meet the potters’ lateral street at X 86 and 118, Z 46.4–49.6, Y 17.84. Within the workshop precinct the other builder supplies two 170 mm drops each side and the uninterrupted central landing at Y 17.50. |
| Workshop stair | X 100–104. The upper continuation descends from Z 0, Y 24.85 to Z 4, Y 22.8571. The lower continuation begins at Z 124, Y 4, crosses a short rest and reaches Z 136, Y 1.5. |
| Quay frontages | Beside the final flights, the south ends of the residential lanes have four drops from Y 2.10 at Z 134.94 to Y 1.50 at Z 135.90 followed by a short landing to Z 136. The opening for the shipsheds remains clear. |

The public path tag `steps` gives one point on each walkable tread, with the side channels excluded from the width. A `lane` path follows a rest, ramp or cross street. The gate banks meet bare ground at the outer end. The first loading positions are in the paved lanes. The residential route to the square includes steps.

### Handoffs to later builders

| Tag | Count | Point and clearance |
| --- | ---: | --- |
| `tree-court` | 66 | Soil centre 199 mm above court level within a stone ring. A compact crown can reach a 1.5 m radius. |
| `planter` | 78 | Empty paving inside the courtyard gate, both pot and plant needed. Keep the foot within a 0.25 m radius and check neighbouring furnishings before expanding the foliage. |
| `washing` | 39 paths | Two elevated bronze rings on the gate wall and the first veranda post. The centreline is 2.298 m above the lower floor, with about a metre either side for moving cloth. The rings lie in the YZ plane. Pass the line across X through each 49 mm hole at the path endpoints, then tie it off around the 13 mm bronze section pointing into the span. The domestic tables below need clearance for the hanging hems. |
| `hearth` | 28 | Centre of the stacked sticks 235 mm above the court floor, open overhead. Use a selection for smoke. |
| `lamp` | 24 | Floor just inside the gate to receive a lamp and light. |
| `person` | 105 | Standing space in the lower court between the gate and the side room. Use the orientations as starting directions and check open leaves, other people and camera proximity. |

These are attachment or standing positions. Only the rings, soil, hearths and courtyard vines are in this build. Other modules supply trees, planted vessels, laundry, people, smoke and lit lamps. The vine leaves and purple fruit in these courtyards are part of the housing assembly.

## Reproduction and scope

The selection `--only terrain,walls,acropolis,temple,theatre,agora,harbour,houses,potters` produced 23,288 meshes, 18,608,275 unique triangles and 1,038,030 instances. The scene build took 29.760 s. The separate `--only houses` run took 2.512 s for 2,882 meshes, 2,106,800 unique triangles and 379,119 instances. The [37 housing labels](../../out/scratch/houses-r1/isolated.tsv) match the corresponding lines of the [combined inventory](../../out/scratch/houses-r1/labels.tsv) including triangle counts and bounds. The [camera table](../../out/scratch/houses-r1/views.tsv) records positions, targets, lighting, lens and focus. The [isolated table](../../out/scratch/houses-r1/isolated-views.tsv) lists the same housing cameras separately.

The residential seed is `0x8af52109`. Use `POLIS_HOUSES_BED=1` during construction to report every strip and plot, selected details, anchors and any sampled street grades standing above their finished paving. The combined build reported no grade exceptions at the public stairs or lanes. The `plot` lines of stderr form the survey file. Each line gives the house origin, direction along its frontage, clear building width, full depth of its parcel to the lane and height of its upper terrace.

Both passes use the same combined scene, RTX A4500, `--quality preview`, default denoiser, sample seed 42, time 0 s and centred 1/60 s shutter. Construction and survey views use morning light. Clay forces morning light throughout. Numbered colour views use the registered light for the shot. The positive exposure offsets are for inspecting sheltered details and interiors.

| Sheets | Render size | Samples | Indirect bounces | Clay EV | Colour EV |
| --- | --- | ---: | ---: | ---: | ---: |
| open, porch, cross, upper, return, annex, lane, gate, steps, market, harbour, port, seat, door, wing, ramp, crossing, bed, repair | 1280 × 720 | 12 | 2 | −0.55 | 0 |
| shelter, bolt, shade, loft, floor, line, drain, hearth, coping, window panels 1, 3 and 4 | 1280 × 720 | 16 | 3 | +0.55 | +1.18 |
| window panel 2, inside looking out | 1280 × 720 | 80 | 4 | +3.47 | +4.81 |
| vine, bunch, garden, food, cistern, water | 1280 × 720 | 24 | 3 | +1.36 | +2.18 |
| room | 1024 × 576 | 112 | 4 | +4.41 | +5.54 |
| couch | 1024 × 576 | 128 | 4 | +5.92 | +6.94 |
| context, survey-1 through survey-5 | 1440 × 810 | 10 | 2 | −0.55 | 0 |

## Panel key

Open the [clay sheets](../../out/scratch/houses-r1/clay/) first and then the [colour sheets](../../out/scratch/houses-r1/colour/). Every construction sheet uses `build/analyze sheet` with two columns and panel width 576. All four inputs are from the same pass. Read across the upper row and then the lower row. The sheet and panel numbers in the label table apply to **both** directories.

| Sheet | 1 · Face | 2 · Oblique | 3 · Join | 4 · Detail |
| --- | --- | --- | --- | --- |
| open.png | houses-open-face | houses-open-oblique | houses-open-join | houses-open-detail |
| porch.png | houses-porch-face | houses-porch-oblique | houses-porch-join | houses-porch-detail |
| cross.png | houses-cross-face | houses-cross-oblique | houses-cross-join | houses-cross-detail |
| upper.png | houses-upper-face | houses-upper-oblique | houses-upper-join | houses-upper-detail |
| return.png | houses-return-face | houses-return-oblique | houses-return-join | houses-return-detail |
| annex.png | houses-annex-face | houses-annex-oblique | houses-annex-join | houses-annex-detail |
| wing.png | houses-wing-face | houses-wing-oblique | houses-wing-join | houses-wing-detail |
| shade.png | houses-shade-face | houses-shade-oblique | houses-shade-join | houses-shade-detail |
| floor.png | houses-floor-face | houses-floor-oblique | houses-floor-join | houses-floor-detail |
| loft.png | houses-loft-face | houses-loft-oblique | houses-loft-join | houses-loft-detail |
| door.png | houses-door-face | houses-door-oblique | houses-door-join | houses-door-detail |
| bolt.png | houses-bolt-face | houses-bolt-oblique | houses-bolt-join | houses-bolt-detail |
| window.png | houses-window-face | houses-window-oblique | houses-window-join | houses-window-detail |
| repair.png | houses-repair-face | houses-repair-oblique | houses-repair-join | houses-repair-detail |
| coping.png | houses-coping-face | houses-coping-oblique | houses-coping-join | houses-coping-detail |
| shelter.png | houses-shelter-face | houses-shelter-oblique | houses-shelter-join | houses-shelter-detail |
| seat.png | houses-seat-face | houses-seat-oblique | houses-seat-join | houses-seat-detail |
| drain.png | houses-drain-face | houses-drain-oblique | houses-drain-join | houses-drain-detail |
| line.png | houses-line-face | houses-line-oblique | houses-line-join | houses-line-detail |
| food.png | houses-food-face | houses-food-oblique | houses-food-join | houses-food-detail |
| cistern.png | houses-cistern-face | houses-cistern-oblique | houses-cistern-join | houses-cistern-detail |
| water.png | houses-water-face | houses-water-oblique | houses-water-join | houses-water-detail |
| hearth.png | houses-hearth-face | houses-hearth-oblique | houses-hearth-join | houses-hearth-detail |
| garden.png | houses-garden-face | houses-garden-oblique | houses-garden-join | houses-garden-detail |
| vine.png | houses-vine-face | houses-vine-oblique | houses-vine-join | houses-vine-detail |
| bunch.png | houses-bunch-face | houses-bunch-oblique | houses-bunch-join | houses-bunch-detail |
| room.png | houses-room-face | houses-room-oblique | houses-room-join | houses-room-detail |
| couch.png | houses-couch-face | houses-couch-oblique | houses-couch-join | houses-couch-detail |
| lane.png | houses-lane-face | houses-lane-oblique | houses-lane-join | houses-lane-detail |
| steps.png | houses-steps-face | houses-steps-oblique | houses-steps-join | houses-steps-detail |
| gate.png | houses-gate-face | houses-gate-oblique | houses-gate-join | houses-gate-detail |
| ramp.png | houses-ramp-face | houses-ramp-oblique | houses-ramp-join | houses-ramp-detail |
| crossing.png | houses-crossing-face | houses-crossing-oblique | houses-crossing-join | houses-crossing-detail |
| market.png | houses-market-face | houses-market-oblique | houses-market-join | houses-market-detail |
| bed.png | houses-bed-face | houses-bed-oblique | houses-bed-join | houses-bed-detail |
| harbour.png | houses-harbour-face | houses-harbour-oblique | houses-harbour-join | houses-harbour-detail |
| port.png | houses-port-face | houses-port-oblique | houses-port-join | houses-port-detail |

### Housing inventory

The last column locates the district in a wider numbered view. Small fittings and sheltered objects are visible in the construction panels. The full sheets include neighbouring work by other builders.

| Label | Use and contact to inspect | Clay and colour sheets · panels | Context, 0 s |
| --- | --- | --- | --- |
| `houses.lane` | Threshold flags, compacted infill and repairs where a stair crosses the lane | lane 1–4, steps 3, door 2–3 | 1, 7 |
| `houses.gravel` | Loose stones and small debris collect along the kerb and out of the main tread | lane 3–4, steps 4, ramp 4 | 1, 7 |
| `houses.street` | Narrow public stair runs, retaining sides and the two links at either end of the potters’ stair | steps 1–4, port 1–4 | 1, 4 |
| `houses.drain` | Grated courtyard inlet, stone channel through the socle and uncovered outlet. The street flights have recessed channels between treads and cheeks | drain 1–4, market 4, steps 4 | 1, 7 |
| `houses.gateway` | Wheel tracks on the graded banks, flush lane ends at both gates, potters’ lateral approaches and pedestrian way down to the agora | gate 1–4, ramp 1–4, crossing 1–4 | 1, 7 |
| `houses.market` | Broad flights and rests, stepped supporting walls, coping seats and unkerbed final approach through the harbour gate | market 1–4, bed 1–4, harbour 1–4 | 1, 8 |
| `houses.terrace` | Frontage plinth, higher filled bed under the back rooms and retaining face against the court | door 2–3, open 1–3, upper 3, line 2, port 1 | 1, 7 |
| `houses.gallery` | Terrace flags and edge guards. Timber posts, bases, knees and bearer over the covered walk | open 3, porch 3, upper 3, shade 1–3, floor 4 | 1, 7 |
| `houses.stair` | Private stone flight through the guard. Loft stairs have a footstone, two inclined stringers, pegged saddles and wooden treads | open 1–3, return 3, loft 1–4, floor 3 | 1, 7 |
| `houses.socle` | Foot of the mudbrick wall. Short courses, split stones and packing turn into door and drain reveals | bolt 1–2, door 1–3, drain 1–3 | 1, 5 |
| `houses.lime` | White and ochre wall finishes with a worn lower edge over the stone. Openings turn through 360 mm of wall | wing 1–4, door 1–4, drain 1, room 1–2 | 1, 5, 8 |
| `houses.inner` | Independent room doors and the passage between chambers. Check the leaves and lintels from both sides | wing 1–2, open 3, shade 1–2, room 1–2 | 1, 7 |
| `houses.repair` | Trowelled patch and fine split above the bearing end of a timber lintel | repair 1–4, shelter 3, return 4 | 1, 7 |
| `houses.shutter` | Open leaves from both sides, sill, pier fixing and turn at the bottom pivot. Closed pair on the street | window 1–4, wing 3–4, floor 1 | 1, 8 |
| `houses.bench` | Working and dining tables with fitted legs, stretcher, wedge and planked top | food 1–3, room 1–4 | 1, 7 |
| `houses.jars` | Storage jars and pouring vessels. Handles, lips, feet and their bearing on wood and stone | seat 1–4, room 2–4, food 1–2 | 1, 7 |
| `houses.meal` | Open bowls beside jugs and between the working edge and the basket | room 1–2 and 4, food 1–2 | 1, 7 |
| `houses.couch` | Laced bed frame and pillow. Look under the mattress at the rails and webbing | couch 1–4 | 1, 7 |
| `houses.water` | Water jar next to the cistern with two lifting handles, pouring grip and foot ring | water 1–4, cistern 1–2, room 2 | 1, 7 |
| `houses.loft` | Upper floor and balcony, joist bearing, guard and return at the stair head | floor 1–4, loft 3, upper 1–3 | 1, 7 |
| `houses.cross` | Main roof turned across the slope, gable over the porch, ridge and projecting tile edges | cross 1–4, return 1–2 and 4 | 1, 5 |
| `houses.return` | Short lower roof below the loft, wall ledger, projecting joints and tiled abutment | annex 1–4, return 1–2 | 1, 7 |
| `houses.wing` | Independently tiled side-room roof at right angles to the main rooms | wing 1–2, open 1–2, porch 2, return 1–2 | 1, 8 |
| `houses.cap` | Overhanging stone caps seated on a thin bedding course where the side wall meets the taller gate wall | coping 1–4, vine 2 | 1, 7 |
| `houses.entry` | Street threshold and opening. Twin leaves, retaining brackets, crossbar and pull rings from inside and outside | door 1–4, bolt 1–4 | 1, 7 |
| `houses.cistern` | Staggered rings of stones bearing the rounded wellhead above stored water | cistern 1–4, vine 1 | 1, 7 |
| `houses.trellis` | Independent shade frame. Braced corners, cross battens, locking pegs and rope lashings | vine 1–4, bunch 2 | 1, 7 |
| `houses.vine` | Trained trunk, ties on the post, lateral canes, serrated leaves and branching veins | vine 1–4, bunch 1–3 | 1, 7 |
| `houses.fruit` | Bunches hang clear of the battens on short side shoots | bunch 1–4 | 1, 7 |
| `houses.roof` | Long ridge, overlapping pans and covers above rafters and fascia. Compare low and upper eaves | open 1–4, porch 1–2 and 4, upper 1–2 and 4 | 1, 3, 5, 7, 8 |
| `houses.portico` | Lower porch roof, wall ledger, projecting rafter tails and exposed tiled head below main roof | porch 1–3, shade 1–4 | 1, 7 |
| `houses.shade` | Small roof over the street door. Wall plate and paired knee brackets carry the overhang | shelter 1–4, door 2 and 4 | 1, 7 |
| `houses.hook` | Washing-line rings, fixed backing plates and pins on the gate wall and opposite post | line 1–4 | 1, 7 |
| `houses.figs` | Handled basket on a work table, woven side, foot contact and the individual fruit | food 1–4 | 1, 7 |
| `houses.seat` | Continuous stone shelf with a projection beyond the supporting courses, outside the entrance | seat 1–4, bolt 1, lane 3 | 1, 7 |
| `houses.garden` | Raised ring of wedge-shaped masonry surrounding a renewed bed of soil | garden 1–4, return 2 | 1, 7 |
| `houses.hearth` | Low stone fire ring. Crossed sticks rest on ash and small charred fragments inside the court | hearth 1–4, cross 2 | 1, 7 |

### Plot and survey key

The surveys overlap across the seams. The list assigns each parcel to the panel nearest its centre. Each panel is 776 pixels wide. Across the four panels X centres are −150, −50, 50 and 150 m. The top of each view points inland. The five rows centre on Z −120, −62, −4, 54 and 112 m. The camera looks towards its centre from 86 m above and 16 m to the south. The civic clearances, workshop precinct and shipsheds are included to locate boundaries.

| Sheet | 1 · West | 2 · West centre | 3 · East centre | 4 · East |
| --- | --- | --- | --- | --- |
| survey-1.png | houses-survey-1a · 000–001, 008–009, 017–020, 027–031 | houses-survey-1b · 002–007, 010–016, 021–026, 032–037 | houses-survey-1c · precinct | houses-survey-1d · precinct |
| survey-2.png | houses-survey-2a · 063–066 | houses-survey-2b · 038–057 | houses-survey-2c · precinct | houses-survey-2d · 165–172 |
| survey-3.png | houses-survey-3a · 067–074, 084–090, 100–106 | houses-survey-3b · 058–062, 075–081, 091–097, 107–108 | houses-survey-3c · 082–083, 098–099, 175–177, 184–187 | houses-survey-3d · 173–174, 178–183, 196–205 |
| survey-4.png | houses-survey-4a · 109–115, 118–124, 127–133 | houses-survey-4b · 116–117, 125–126, 134–135 | houses-survey-4c · 188–195 | houses-survey-4d · 206–220 |
| survey-5.png | houses-survey-5a · 136–147 | houses-survey-5b · 148–164 | houses-survey-5c · 221–244 | houses-survey-5d · 245–260 |

The construction cameras select the following occupied plots. For the vine and its grapes use the court in plot 121.

| Plot | Construction sheets |
| --- | --- |
| 117 | porch, shade, coping, bolt, repair, seat, drain, wing, cistern, water |
| 120 | cross, door, shelter, hearth |
| 121 | vine, bunch |
| 122 | return, annex, loft, floor, garden |
| 124 | window |
| 135 | food |
| 136 | open, room, couch |
| 141 | upper |
| 143 | line |

## Numbered views

The two `context.png` sheets in the pass directories have 808 pixel panels. In row order they show cameras 1 and 3, 4 and 5, 7 and 8. Shot 1 shows the lower residential slope and roof bands behind the theatre. Shot 3 looks over the stoa towards the inland plots. Shot 4 looks along another builder's working street, with the housing continuations at its ends. Shot 5 shows the roofs below the theatre. Shot 7 puts the houses against the circuit. Shot 8 shows the west end at dusk.

In the [comparison](../../out/scratch/houses-r1/reference.png) and [smaller copy](../../out/scratch/houses-r1/alt.png), each row contains the reference on the left and the matching colour view on the right. The rows follow the context order. Panel widths are 704 and 448. The [channel and luminance summaries](../../out/scratch/houses-r1/statistics.txt) cover the six references followed by the six rendered frames. No crop or image correction is applied.

The unplanted selection makes the block outlines and long roof alignments especially visible in shots 1 and 7. The distant tiles look more saturated than the references. The comparison lacks vessels, moving cloth, market stalls, people, most planting, smoke and evening lights. The deep interiors need raised inspection exposures and still show some grain. The shutters and doors occupy fixed open or closed positions. Use the full assembly to check the skyline, planting clearances, working streets and dusk lighting.

## Round 2 · Rooflines, rooms, courts and approaches

The [clay inspection](../../out/scratch/houses-r2/clay/) and [colour inspection](../../out/scratch/houses-r2/colour/) include the city around the houses, the workshops, washing, trees, flames, water traffic and people. Each directory has 43 construction sheets, five survey sheets, one numbered sheet and one sheet at a second time. Start with `city.png`, then the two views of the high roof meeting the low one in `raised.png`. For the work around a single yard, compare `porch`, `cistern`, `dipper`, `drain`, `wing`, `screen` and `repair`. All show house 117.

### Continuity

The plan still has 261 residential plots in 53 strips. The labels open, porch, cross, upper and return in the [plot list](../../out/scratch/houses-r2/plots.txt) describe the inherited plan. There are now 105 divided rooflines taking their bearings from a partition carried up above the lower roof. A smaller gable or a cross gable covers the taller chamber. Three other variations change the street face. A total of 96 wings have a taller light or vent above the ground-floor shutter, 84 wings shed water into the court from a single pitch, and 42 storage rooms have a boarded screen on stone feet. The stair moved more than 52 cm in 67 courts. The outlines of the regular blocks still show most strongly in the high surveys.

All [1,413 anchor and path records](../../out/scratch/houses-r2/summary.txt) in the isolated module matched the previous geometry, including 902 `lamp-window` positions. The [interface test](../../tests/houses.cpp) serialises tags, full-precision values and order. Each comparison used a fresh build of the module with its original seed 0x8af52109. The [terrain survey](../../out/scratch/houses-r2/clearance.txt) includes both housing and potters’ streets. It checked the registered courses and grades. [Visible samples](../../out/scratch/houses-r2/sightlines.txt) include the temple in 3, the east stair in 4 and the theatre in 7 and at 43.2 seconds.

The [court check](../../out/scratch/houses-r2/court.txt) found clearance for all 30 high olive crowns. The [foot check](../../out/scratch/houses-r2/foot.txt) found 66 seats on `houses.garden` and ground support under 1,915 trees in total. Three trees in the coastal margins have positive-height origins over geometry labelled terrain.seabed. The knots meet the timber-mounted bronze eyes at the two ends of a line. Track the cloth beside the food table in plot 143.

For the [drain survey](../../out/scratch/houses-r2/drain.txt), the test starts behind the sixth bar and checks the invert by casting three lines of rays through the wall to the outlet. The bottom drops from 3 to 55 mm below the yard, with the approach and outlet length varying from 1.087 to 2.732 m. All 261 channels were open on these samples. The least further fall at 81 mm past the lip was 15.8 mm. A separate [gate survey](../../out/scratch/houses-r2/gates.txt) compares 51 pairs of points at each toe, 11 mm either side. The initial check found steps of 42 mm at the west gate and 95 mm at the east gate on the low side of the approach. The repair continues the ground crossfall into the fill, reducing it along the run. The central Y 17.5 to 17.84 cart path remains unchanged. These are geometry checks. They do not simulate water or vehicle movement.

### How to read the panels

Each construction sheet has four cameras. In the table, `name` means both `clay/name.png` and `colour/name.png`. In reading order their exact names are `houses-name-face`, `houses-name-oblique`, `houses-name-join` and `houses-name-detail`. The earlier survey key maps every plot to the same panel again in round 2. See the [full list of registered views](../../out/scratch/houses-r2/views.tsv), [assembly inventory](../../out/scratch/houses-r2/labels.tsv), [housing rows](../../out/scratch/houses-r2/houses.tsv) and [pinhole footprint of each label](../../out/scratch/houses-r2/coverage.tsv). The latter ranks cameras by the number of first hits in a 160 × 90 frame at mid-shutter. It includes unused registered cameras as well. The table below indexes only delivered panels.

| Inventory label | Panels in each pass | Construction or contact | Numbered context |
| --- | --- | --- | --- |
| `houses.lane` | lane 1, 3–4 · steps 3 | Reset kerbs of different lengths, broken paving and shallow runnel | 1, 7 |
| `houses.gravel` | lane 3–4 · steps 3–4 · ramp 2, 4 | Stone chips, embedded dust and fines at the walking edges and wheel tracks | 1, 7 |
| `houses.street` | steps 1–4 · port 1–4 | Independent paved flights and joins to potters’ stair | 1, 4 |
| `houses.drain` | drain 1–4 · stock 3 | Recessed inlet, six pinned bronze bars, wall opening and falling invert | 1, 7 |
| `houses.gateway` | ramp 1–4 · gate 3–4 · crossing 3–4 | Rutted bank, cambered toe, edge stones, east and west landings | 7 |
| `houses.market` | market 1–4 | Main rise, crossings and edge watercourse | 1, 8 |
| `houses.terrace` | open 1, 3 · hearth 2 · garden 2 | Excavated court and retained upper chambers | 1, 7 |
| `houses.gallery` | upper 3 · loft 3 · shade 1–2 | Posts and braces below the upper deck or shaded portico | 1, 7 |
| `houses.stair` | loft 1–4 · return 3 | Stair foot, open treads and timber connection to the deck | 1, 7 |
| `houses.socle` | drain 1–3 · stock 3 · lane 4 | Narrower bedding, dressed rubble, stone return at openings | 1, 3 |
| `houses.lime` | wing 1, 3 · repair 1–2 · line 3 | Render above the bedding, at the reveal and at the wall-mounted fixture | 1, 3, 8 |
| `houses.inner` | screen 1–4 · room 1–2 · store 1–2 | Door swings, earthen fillet and pegged screen on a stone foot | 1 |
| `houses.repair` | repair 1–4 | Recessed fracture over the lintel, newer wash feathered over broken edges | 1 |
| `houses.shutter` | wing 3–4 · lowwing 1 | Small openings at street level with shutter leaves and hinges | 1, 3, 8 |
| `houses.bench` | food 1–3 · room 3–4 | Worn worktop, long rails and end grain | 1, 7 |
| `houses.jars` | seat 1–4 · food 2 · screen 3 | Vessels on the doorstep, bench and floor | 1 |
| `houses.meal` | room 4 · food 1–3 | Tableware and placement on the boards | 1 |
| `houses.couch` | couch 1–4 · upperroom 1–2 | Lacing, pressed mattress, pinched ticking and sewn edge | 1 |
| `houses.water` | water 1–4 · cistern 1–2 | Grips and foot on the water carrier beside the well | 1, 7 |
| `houses.loft` | upperroom 1–4 · loft 3 | Enclosed upper room, planks and sill, balcony floor at stair head | 1, 7 |
| `houses.cross` | return 1–2, 4 · annex 1–2 | Cross gable of the partial upper chamber on plot 122 | 1, 3, 7 |
| `houses.return` | raised 1–4 · annex 2–4 · cross 4 · porch 4 | Short roof against high wall, ledgers and shuttered clerestory | 1, 3, 7, 8 |
| `houses.wing` | vent 1–4 · upperwing 1–4 · lowwing 1–4 | Hooded vents and louvers, shuttered high room, sloping roof over the separate side room | 1, 7, 8 |
| `houses.cap` | coping 1–4 | Stone caps bedded above the walls | 1 |
| `houses.entry` | door 1–4 | Street doorway, leaves and threshold | 1, 8 |
| `houses.cistern` | cistern 1–4 · dipper 1–4 | Uneven courses, segmented cap, peg, lifting cord and small vessel at the rippled surface | 1, 7 |
| `houses.trellis` | vine 1–3 · bunch 2 | Braces, cord and transverse battens | 7 |
| `houses.vine` | vine 1–4 · bunch 1, 3–4 | Tied trunk and curved canes, lobed leaves and veins | 7 |
| `houses.fruit` | bunch 1–4 | Pendant grapes on side sprays | 7 |
| `houses.roof` | upper 1–2, 4 · lane 2 | Unbroken upper ridge, flashing, tile beds and eaves | 1, 3, 5, 7, 8 |
| `houses.portico` | shade 1, 3–4 · cross 3–4 | Lower roof over the porch and its bearing on the posts | 1, 7 |
| `houses.shade` | shelter 1–4 · door 4 | Bracketed hood over a street entrance | 1, 8 |
| `houses.hook` | line 1–4 · motion 1–2 | Bronze eyes with curved necks, finger clearance and cord turns | 7 |
| `houses.figs` | food 1–4 | Woven fruit basket at working height | 7 |
| `houses.seat` | seat 1–4 · lane 3 | Stone slab on a rubble base | 1 |
| `houses.garden` | garden 1–4 · motion 5–6 | Embedded irregular masonry, bank, clods, shoots and root flare of the courtyard fig | 1, 7 |
| `houses.stock` | stock 1–4 · store 1–4 | Sealed jar in a reed carrier and basket of pomegranates clear of the drain at plot 136. Sack and tied bale behind the screen in plot 117 | 1, 8 |
| `houses.hearth` | hearth 1–4 · fuel 1–4 · embers 1–4 · motion 3–4 | Stone ring, ash, split billets, stored fuel and coals under the flame | 1, 7, 8 |

### Render and test record

The first assembly used all 19 modules, with 29,867 meshes, 45,976,098 triangles, 1,919,560 instances and 84 lamps. The gate revision used the [next full assembly](../../out/scratch/houses-r2/latest.txt), with 29,869 meshes, 46,117,066 triangles, 1,920,909 instances and 84 lamps. The [final housing inventory](../../out/scratch/houses-r2/final.tsv) differs only in `houses.gateway` and `houses.gravel`. It matches the housing rows of the [isolated inventory](../../out/scratch/houses-r2/isolated.tsv) with 3,143 meshes, 2,847,490 triangles and 418,837 instances. The [full inventory](../../out/scratch/houses-r2/latest.tsv) also contains revisions to seven potters’ labels. Both passes of `gate`, `ramp` and `crossing` use the later assembly and [camera list](../../out/scratch/houses-r2/latest-views.tsv). All other panels use the first assembly. The largest height changes across the 22 mm gate samples were 1.23 mm west and 1.74 mm east.

On dev, each build ran under `flock build/build.lock cmake --build build -j10`. I copied the renderer to `build/houses-r2/render`, later `build/houses-r2/final`. I used `POLIS_HOUSES_BED=1 POLIS_BOTANY=1` and `--cache` with `--inventory` and `--list-cameras`. The later cache `build/houses-r2/latest.bin` supersedes `city.bin`. Rendering on the RTX A4500 used `--load`, comma-separated `--shot` names, preview quality, default denoising, seed 42, time 0 and shutter 0.01666667 s except for the second time below. The clay pass uses morning light. Colour uses the numbered presets and lighting 1 for the inspections. Sheet assembly used `build/analyze sheet` with two columns.

| Sheet stems | Frame | Samples | Indirect bounces | Clay EV | Colour EV | Panel width |
| --- | --- | --- | --- | --- | --- | --- |
| city | 1104 × 621 | 10 | 2 | −0.55 | 0 | 640 |
| survey-1 to survey-5 | 1104 × 621 | 10 | 2 | −0.55 | 0 | 436 |
| raised vent upperwing lowwing wing repair lane gate ramp steps crossing port market door porch open upper annex stock seat | 896 × 504 | 10 | 2 | −0.42 | 0 | 392 |
| cistern dipper hearth fuel garden embers | 896 × 504 | 13 | 3 | −0.13 | +0.46 | 392 |
| vine bunch food line drain | 896 × 504 | 16 | 3 | +0.68 | +1.34 | 392 |
| loft shade coping shelter cross | 896 × 504 | 10 | 2 | −0.05 | +0.50 | 392 |
| water return | 896 × 504 | 14 | 3 | +0.34 | +1.18 | 392 |
| upperroom screen | 800 × 450 | 98 | 4 | +4.43 | +5.37 | 384 |
| room | 800 × 450 | 142 | 4 | +5.18 | +6.29 | 384 |
| couch | 800 × 450 | 142 | 4 | +6.08 | +7.09 | 384 |
| store | 768 × 432 | 128 | 5 | +7.23 | +8.56 | 384 |
| motion | 900 × 506 | 14 | 3 | +0.08 | +0.86 | 412 |

Read `city` as 1, 3, 4, 5, 7, 8 and `motion` at 1.53 s as `houses-line-face`, `houses-line-oblique`, `houses-embers-oblique`, `houses-embers-join`, `houses-garden-face`, `houses-garden-detail`. I moved three cameras after the first clay trial to clear the laundry and see the higher eaves. These overrides apply to both passes including the motion samples.

| Camera | Position | Target | Vertical field |
| --- | --- | --- | --- |
| houses-open-detail | −184.89,21.23,89.312 | −185.16,20.34,87.13 | 51° |
| houses-porch-detail | −83.46,25.82,40.025 | −83.73,24.88,37.52 | 51° |
| houses-line-oblique | −162.365,4.28,129.31 | −163.397,4.51,128.37 | 43° |

Build the survey executable on dev with the same scene objects.

```sh
d=build/CMakeFiles/render.dir/src
flock build/build.lock c++ -O2 -Wall -Wextra -std=c++20 -Isrc tests/houses.cpp $d/world.cpp.o $d/calibration.cpp.o $d/world/{terrain,houses,props,architecture,geom}.cpp.o build/libpipeline.a build/libscene.a -o build/houses-r2/check
```

Run `check` without arguments for the interface snapshot or with the cache filename for the drain survey. Prefix the cache filename with `--gates`, `--stores` or `--panels` for the other checks. The court and foot results use `tests/vegetation_court.cpp` and `tests/vegetation_foot.cpp`. The route and sightline checks use `tests/terrain.cpp`. The route survey predates the final toe revision. The sightline, vegetation, drain and panel checks used the later assembly.

The [storage test](../../out/scratch/houses-r2/stores.txt) found no direct sky in the sampled directions from the 42 recesses. The high inspection exposure still leaves noise in the storage recess, particularly in clay, and the colour walls receive a warm reflected cast. The underside of the low wing stays dark. Some split billet ends look angular at this scale. The tiled roofs read redder and the shore has fewer trees than in the reference. View 5 shows only part of the housing beyond the theatre and 4 mostly shows the working lane. The two time samples check cloth, fire and planting contacts at those instants only.

## Third assembly · LOG52 and LOG61

The [clay](../../out/scratch/houses-r3/clay) and [colour](../../out/scratch/houses-r3/colour) sets each contain 28 matched sheets from one 19-module cache. R1 and R2 above retain the interior and furnishing studies. This pass covers exterior construction, the shape of the waterfront and upper town, and contacts affected by those changes. Start with `city.png` in each set, top to bottom 1, 7 and 8. Compare the corresponding originals in [assembly60](../../out/scratch/assembly60). Then use the five survey sheets with the R1 key. Each row of plots can be followed in the same order in [plots.txt](../../out/scratch/houses-r3/plots.txt). The plan class describes the layout around the court. It no longer predicts the profile of the roof.

All 261 houses remain occupied. In the 53 strips there are 134 one-way roofs and 25 smaller shoulders, 68 double pitches, 98 vented wings and 54 wings draining towards a court. The 12 open shop fronts have a lower screen, thick plank counter and corbels, eight with a pinned single-pitch shelter and four open to the sky. Six wings step back about 1.03–1.44 m at 142, 161, 240, 242, 258 and 260. The freed ground provides room for loading, a seat or a tree. Three additional upper galleries open up the shaded side of the frontage. The [count sheet](../../out/scratch/houses-r3/summary.txt) locates plot cameras and lists the shared furniture and planting. No house was removed for a public precinct.

### Panel guide

Each four-panel PNG reads across then down. A stem such as `arcade` gives the camera prefix `houses-arcade-`. Panels 1–4 are `face`, `oblique`, `join`, `detail`. The survey sheets use suffixes a–d. The labels in the table have prefix `houses.`. The [inventory](../../out/scratch/houses-r3/houses.tsv) has 39 housing labels. [All placements by label](../../out/scratch/houses-r3/labels.tsv), [registered views](../../out/scratch/houses-r3/views.tsv) and [visible sample counts](../../out/scratch/houses-r3/final-coverage.tsv) include the rest of the scene or additional registered views outside these sheets. Sample counts use one 160 × 90 visibility pass. They indicate coverage, independent of presentation resolution.

| Label or subject | Sheet and panels | Construction to inspect |
| --- | --- | --- |
| Plot variation | city 1–3, survey-1 to survey-5 a–d | Approach past the theatre, stacked streets, shoreline and harbour canopy overlaps |
| Upper town | hill 1–4 | Alongside and above theatre, then inland shoulders and short returns |
| Waterfront | shore 1–4 | West from the harbour and above the quay in 1–2, east in 3–4 |
| gateway | ramp 1–4, bank 1–4 | Gate approaches, camber into graded rubble, traffic wear and outer toes |
| gravel | lane 3–4, steps 3–4, ramp 2 and 4, bank 3–4 | Fines, irregular chipped stones and dust at the packing edge |
| lane, street | lane 1–4, steps 1–4 | Through passage, stair boundary, coping and fall |
| terrace, stair | yard 1–4 (164), barter 1–2, towers 2 | Worn path beside the riser, occupied landing and stair contact |
| socle | bond 1–4 (117), lane 4, wing 1 | Two interlocking courses, smaller keys, inset bed and plaster bearing |
| lime | wing 1–3, apron 1 and 3, repair 1–2 | Variable broken painted skirts, thinning plaster around openings |
| repair | repair 1–4 (117) | Packing, laths and pin under a lifted edge over the lintel |
| wing | vent 1–4 (120), upperwing 1–4 (137), lowwing 1–4 (117), apron 1–2 (240) | Vent peg, head drip, end pad under gable heels, three heights and pitches |
| shutter | wing 3–4 | Opening and hinged leaf support |
| return | slope 1–4 (244), brow 1–4 (28) | One-way roof, step at high window, bearing beam and verge |
| cross, roof | veranda 1–3, hill 1–2 and 4, survey-3 b | Pitched upper mass and alignment of adjoining wings |
| gallery, loft, portico | veranda 1–4 (240), brow 2 | Shade roof bearing, gallery post, restraint and floor |
| arcade (new) | arcade 1–4 (239), barter 1–4 (162) | Framed sheltered selling bay and open counter |
| stock, jars | apron 1–4 (240), arcade 1 and 4, barter 4, yard 4 | Working apron, sack, jar and bundle placement |
| entry, cap | arcade 1–2, apron 1, yard 1 | Screen ends at threshold and garden wall |
| garden | shorebed 1–4 (161), towers 1–4 (67), motion 1–4 and 7–8 | Contact of bed with low wall, adjacent shade, clearance at canopy |
| hook and cloth contact | motion 5–6 (143) | Line ends and washing by the raised frontage |

`motion.png` pairs times 0 and 1.37 s left and right. Rows use `houses-shorebed-face`, `houses-shorebed-join`, `houses-line-face`, `houses-towers-oblique`. The cloth changes shape while the bole remains planted. These samples only check those instants.

### Interfaces and surveys

The [20 new tree positions](../../out/scratch/houses-r3/new-trees.txt) include the two waterside clusters. Bed coverage in the first row is four of four plots from X −82 to −16 and three of six from −4 to 85. [Bed and line coordinates](../../out/scratch/houses-r3/beds-lines.txt) list 86 centres and 78 hook points, paired in path order. Of the 1,413 earlier anchor and path records, [two unlit window anchors moved](../../out/scratch/houses-r3/changes.txt). At X −65.21331 the Z coordinate changes from 130.88263 to 130.35445. At X 181.30424 it changes from 130.84064 to 130.29605. Active lamps, people, routes and all 39 housing washing lines retain their coordinates.

The [bed survey](../../out/scratch/houses-r3/bed.txt) measures conservative world bounds of housing, cloth, potters and walls above each bed at time zero. Its broad-crown filter uses a free trunk radius of 0.51 m, cloth beyond 3.3 m and maximum heights under 3.50 and 5.581 m within 1.5 and 2.5 m. 78 of 86 qualify. Keep the eight existing trimmed beds on smaller crowns. All 20 new beds also meet the tighter requested heights of 3.4 and 5.58 m. The largest observed heights there were 2.940 and 5.260 m respectively. The [planted forms](../../out/scratch/houses-r3/tree-list.txt) include 16 new court olives in the [55 of 55 olive crown check](../../out/scratch/houses-r3/court.txt). The other four have a motion radius limit of 1.485 m. Their separate bed measurements follow, all in metres relative to the planting origin.

| Plot | Form | Free trunk radius | Highest within 1.5 | Highest within 2.5 | Nearest cloth |
| --- | --- | ---: | ---: | ---: | ---: |
| 142 | Column cypress | 1.044 | 2.873 | 2.873 | 10.254 |
| 163 | Fig | 1.108 | 2.821 | 4.759 | 12.342 |
| 186 | Spire cypress | 1.053 | 2.706 | 2.706 | 21.897 |
| 228 | Column cypress | 1.322 | 2.261 | 2.876 | 12.636 |

The same survey samples the centre and two offsets at ±0.33 path width every 0.334 m or less along lanes and steps. Of 46,107 upward rays, 446 encountered housing or pottery structures. None encountered them below 2.14 m. The [lane trees](../../out/scratch/houses-r3/lanes.txt) cleared 22 checks and the [root survey](../../out/scratch/houses-r3/foot.txt) found support for all 1,970 trees. The [route survey](../../out/scratch/houses-r3/routes.txt) includes potters, acropolis and houses, with 1,263 anchors, 213 paths and 1,620 segments. It found no approach, grade, stone or access conflicts in those checks.

All [261 drains](../../out/scratch/houses-r3/drains.txt) retained a fall with at least 15.8 mm residual over 32,103 samples. This checks geometry only. At the [gate toes](../../out/scratch/houses-r3/gates.txt) the largest sampled changes across 22 mm were 1.23 mm west and 1.74 mm east. [44 screened recesses](../../out/scratch/houses-r3/stores.txt) were checked for direct sky. The [camera sweep](../../out/scratch/houses-r3/sight.txt) found no misses in 9,747 rays and maximum mark error 0.173 px. See also the [view survey](../../out/scratch/houses-r3/sightlines.txt), [acropolis probe](../../out/scratch/houses-r3/temple.txt) with zero intercepted rays of 3,024 and [spur time samples](../../out/scratch/houses-r3/spur.txt).

### Reproduction and observations

Dev build under the shared lock, then a frozen `build/houses-r3/render` and `city.bin` there. The full scene built in 143.200 s with 31,634 meshes, 57,572,382 unique triangles, 2,056,388 placements and 84 lamps. Housing alone built in 4.126 s with 3,402 meshes, 3,749,218 unique triangles and 414,642 placements. Use the R2 survey compilation above with the R3 directory. The added `--clear` option takes the cache path. Set `POLIS_HOUSES_LIST=1` on the interface snapshot for decimal centres and washing endpoints. The additional checks use tests/vegetation_{court,lanes,foot,spur}.cpp, tests/terrain.cpp, tests/sight.cpp and tests/acropolis.cpp.

```sh
h=build/houses-r3
o=out/scratch/houses-r3
POLIS_HOUSES_BED=1 POLIS_BOTANY=1 $h/render --cache $h/city.bin --inventory $o/labels.tsv --list-cameras $o/views.tsv
```

On the RTX A4500, use `--load` with the frozen cache and comma-separated `--shot` names. Housing seed 0x8af52109, render seed 42, preview denoise, 1/60 s shutter, time 0 except the paired frames. The first pass uses `--clay` and morning light. Colour uses the registered light, generally 1 except hill 1–2 in 7 and numbered city views in their own light. Assemble rowwise using `build/analyze sheet` at the indicated panel width.

| Batch | Frame | Samples, bounces | Clay / colour EV | Panel width | Clay / colour batch seconds |
| --- | --- | --- | --- | --- | --- |
| city, hill, shore | 1280 × 720 | 11, 2 | −0.48 / 0 | 916 one column for city, 497 otherwise | 20.987 / 27.639 |
| surveys | 956 × 538 | 9, 2 | −0.48 / 0 | 362 | 34.116 / 32.978 |
| 19 construction sheets | 800 × 450 | 10, 2 | −0.31 / 0.08 | 348 | 42.903 / 33.557 |
| closer and shadow retakes | 800 × 450 | 14, 3 | 0.21 / 0.98 | 348 | separate calls |
| motion | 800 × 450 | 15, 2 | −0.14 / 0.41 | 383 | separate calls |

Retakes replace bank 2–4, veranda 3, arcade 3–4, brow 3–4, slope 3–4, yard 4 and shorebed 3–4 in both passes. Three use explicit `--pos`, `--target` and `--vfov` in place of the registered values.

| Camera | Eye | Target | Vertical field |
| --- | --- | --- | --- |
| houses-brow-detail | −143.17,54.977,−101.236 | −143.472,54.404,−102.291 | 37° |
| houses-slope-detail | 70.07,10.127,127.691 | 70.967,10.305,126.875 | 47° |
| houses-yard-detail | −23.98,3.118,130.02 | −23.11,2.412,129.01 | 47° |

After the first assembly I extended the shaded gallery, changed several slopes above the theatre and lowered a return near 194 to protect an existing tree. The middle shore in 8 now has more breaks between roofs and an open upper bay above the harbour shelters. The regular street spacing is still visible in 7, especially on the uphill privacy walls in hill 2. Those long pale rear walls repeat small high shutters. The roofs read redder than the references and some crowns remain narrow. A few thin repair edges look linear, small packing stones angular, and the bank still shows an abrupt patch of soil against grass. The high-exposure views leave some grain in shaded bays. Interior furnishings, vine skin, hearths, seats and hooks retain their earlier construction.

## Fourth assembly · Furnishings, working joints and hillside roofs

This pass addresses the domestic interiors and moving contacts in LOG52 and the upper profiles and washing in LOG69. The [clay](../../out/scratch/houses-r4/clay) and [colour](../../out/scratch/houses-r4/colour) sheets use identical framing. R3 above still covers the street, gates, exterior stonework, shop fronts and the remaining labels. Compare [reference and assembly 85, shot 7](../../out/scratch/assembly85/pair-7.png), [views around the theatre](../../out/scratch/union85/colour-b.png), and the [R3 upper row](../../out/scratch/houses-r3/colour/hill.png) with the new city panels.

The 261 occupied plots retain every R3 anchor and path. On dev the cached R3 survey executable and the rebuilt survey produced identical full-precision snapshots with 1,433 records. This includes all 39 washing lines. The raised rooms received a fitted ventilating band on six houses, slotted on the uphill side with the new wall plate carried by short piers. Several roofs over the theatre now terminate at a higher room or fall the other way. There are 71 stepped double pitches, 27 smaller sloping shoulders and 134 one-way roofs in the [count sheet](../../out/scratch/houses-r4/summary.txt). Several high shutters open over the uphill lane. The extra openings stay unlit. The assembly still uses the original window lamp anchors. The plaster runoff below projecting sills and eaves is separate geometry.

### Construction sheets

Read rows from left to right. The camera prefix here is `houses-`. F, O, J, D stand for `face`, `oblique`, `join` and `detail`. [Isolated cameras](../../out/scratch/houses-r4/houses-views.tsv), [inventory](../../out/scratch/houses-r4/houses.tsv) and [160 × 90 pinhole hits for registered cameras](../../out/scratch/houses-r4/coverage.tsv) include the rest of the module. One camera override is listed under settings. The coverage count for that camera is for its original position.

| Label | Sheet and panels | Cameras | What to inspect |
| --- | --- | --- | --- |
| houses.inner | screen 1–4, 5–8, inside 3–4 | screen F–D, brace F–D, upperroom F/J | Free end on a stone foot, housed toe, rail and pinned knee, rear diagonal, storage aisle, door swing |
| houses.stock | screen 5–6 | brace F/O | Standing room behind screen at the stored bundle |
| houses.meal | table 1–6, inside 1–2 | food F/O, meal F–D, room F/D | Table service, crushed pulses, olives and torn bread seated inside the bowl |
| houses.bench | table 1–5 | food F/O, meal F/O/J | Pegged working top and level foot ring |
| houses.figs | table 1–3 | food F/O, meal F | Woven basket beside prepared food |
| houses.jars | table 1–4, shade 5–8 | food F/O, meal F/O, seat F–D | Pot purchase on timber and stone |
| houses.couch | bedding 1–8, inside 3 | couch F–D, web F–D, upperroom F | Stuffed ticking, depression and piping, sag of crossed bands, turns and pins underneath |
| houses.loft | inside 3–4, landing 1–6 | upperroom F/J, floor F/O, purchase F–D | Threshold, joist ends over outside beam, pegs aligned to the joist line |
| houses.gallery | landing 1–5 | floor F/O, purchase F/O/J | Supports below the elevated sleeping room |
| houses.trellis | vine 1–5 | vine F–D, leaves F | Posts and tied frame under the crop |
| houses.vine | vine 1–8 | vine F–D, leaves F/O, bunch J, leaves D | Trained cane, individual curved leaves, lobes and veins |
| houses.fruit | vine 7 | bunch J | Stem under the new canopy |
| houses.shade | shade 1–4 | shelter F–D | Two knees under tiled door hood, wedged bearer and locking pins |
| houses.entry | shade 1 | shelter F | Access under the shelter |
| houses.seat | shade 5–8 | seat F–D | Worn leading edge and supported flat for vessels |
| houses.hearth | fuel 1–6 | hearth F/D, fuel F–D | Ash under crossed kindling, skids, stacked splits with bark, end grain and broken faces |
| houses.shutter | ridge 1–8 | private F–D, raisedback F–D | Open uphill windows on plots 29 and 19, the extended sill and its two supports |
| houses.lime | ridge 2–8 | private O/J/D, raisedback F–D | Local runoff and uneven upper coat at the openings |
| houses.return | ridge 5–6 | raisedback F/O | Ventilated top course, plate under the raised roof and lower side room |

### Camera and test record

Build on dev with the shared lock. For the furnishings use the frozen `build/houses-r4/render-r4`, `--only houses`, `--cache build/houses-r4/final.bin`, `--inventory`, `--list-cameras` and `POLIS_HOUSES_BED=1`. Build took 5.478 s for 3,550 meshes, 4,813,394 unique triangles and 424,680 placements. Floor fastenings use one reusable strip per joist. Use the survey build in R2 substituting the R4 directory. The [recess check](../../out/scratch/houses-r4/stores.txt) found no direct sky in the sampled directions in the 44 screen bays.

The nine isolated sheets use 624 × 351 px, time 0, shutter 1/60 s, seed 42, preview denoise, light 1 and the unchanged town seed 0x8af52109. [GPU batch times](../../out/scratch/houses-r4/times.txt) include the separate reverse and foot views. Clay was inspected before colour. Exposure and sample pairs below are clay then colour. Use `build/analyze sheet` with two columns.

| Sheet | Samples | Indirect | EV | Panel width |
| --- | --- | --- | --- | --- |
| screen 1–4, 8 | 90 / 114 | 4 | +4.63 / +5.34 | 252 |
| screen 5–6 | 116 | 5 | +7.39 / +8.50 | 252 |
| screen 7 | 96 | 5 | +5.15 / +6.00 | 252 |
| bedding | 100 / 122 | 4 | +6.67 / +7.52 | 258 |
| inside | 80 / 101 | 4 | +5.11 / +5.96 | 247 |
| landing | 11 | 3 | +0.19 / +0.30 | 254 |
| table | 13 / 17 | 3 | +0.15 / +1.15 | 258 |
| shade | 12 / 13 | 3 | +0.06 / +0.32 | 255 |
| vine | 15 | 3 | +0.84 / +1.35 | 250 |
| fuel | 14 | 3 | +0.07 / +0.19 | 253 |
| ridge | 12 | 2 | −0.14 / +0.36 | 255 |

Screen panel 7 replaces `houses-brace-join` in both passes with eye −83.025,18.654,41.451, target −82.576,18.170,41.051 and vertical field 37°. The first view from behind hit the wall of the jar. The revised angle is on the aisle side of the post. Light reflected off plaster leaves appreciable red grain behind the partition, particularly in panels 5–6. The foot, board ends, knee and outside fastener read more clearly in panels 3, 4, 7 and 8. Pilot renders also led to rounding the bread and reducing sawlike peaks on billet ends. The draped hem and the leading stone edge still have some visible facets.

### Full city and moving contacts

For the shared R6 planting assembly on dev use `build/vegetation-r6/orbit` and `build/vegetation-r6/scene.bin`. All 19 modules built together in 144.737 s with 33,841 meshes, 71,454,625 unique triangles, 2,272,166 placements and 87 lamps. The [assembled inventory](../../out/scratch/vegetation-r6/labels.tsv) and [cameras](../../out/scratch/vegetation-r6/views.tsv) match the isolated records for all housing labels and cameras. The numbered and film views use their registered light in colour. Morning lighting applies throughout clay. The remaining colour views use their registered lighting, including dusk at the oil lamp.

| Label or subject | Sheet and panels | Cameras | Contact |
| --- | --- | --- | --- |
| houses.roof, houses.cross, houses.return | city 1–4 | 7, terrain-film-1296, houses-hill-oblique, houses-hill-face | Front row at 7, moving camera above the theatre, rear windows and ridges from two nearer angles |
| houses.hook | fastening 1–6 | houses-line-face, houses-line-detail, cloth-washer-near, cloth-washer-far, cloth-washer-cross, cloth-washer-lock | Line under load, near eye and post, far plate on masonry, rope through eye, turns and tied end |
| houses.garden | courts 1–4 | houses-garden F–D | Root flare, hoed earth, shoots and twigs against the stone rim |
| houses.hearth | courts 5–8 | effects-hearth F–D | Flame and coals with the ring and split wood at plot 120 |
| Household handling | carry 1–4 | life-house-face, life-house-join, life-house-clear, life-house-detail | Two-hand lift of a provision basket, stance and handle. The food on the serving table is a separate setting. |
| houses.shutter and lamp | carry 5–6 | effects-window-join, effects-window-detail | Lit oil lamp seated on the inner window sill |

`motion.png` repeats each camera at 0 and 0.73 s across one row. From top to bottom use `houses-line-face`, `cloth-chiton-tie`, `cloth-washer-cross`, `effects-hearth-detail`, `life-house-detail`, `effects-window-detail`. The eye stays fixed as the sheet pulls against it. The near tie and eye views are different lines. The last three rows isolate the cooking fire, the carrying hand and the wick. The life, effects and cloth geometry belong to their respective modules. No people, practical lights or laundry paths were added to housing.

`city.png` uses one column of 434 px panels from 960 × 540, 10 samples, two indirect bounces, 43.2 s and EV −0.33 / 0. The other assembled studies above use 672 × 378, 15 samples, three indirect bounces and EV +0.19 / +0.47. At time 0 the widths are 250 px for fastening, 249 for courts and 245 for carry. Motion uses 218 px across both times. The [batch timings](../../out/scratch/houses-r4/assembly-times.txt) list city, time zero and 0.73 s in that order for clay, then colour. Keep seed, shutter and denoiser as for the interiors. The carrier raises the basket out of the closest frame at 0.73 s. [Two earlier samples](../../out/scratch/houses-r4/colour/lift.png) show the hand at 0 and 0.21 s from `life-house-detail` in the second row, below `cloth-chiton-join` at the same instants. These use 608 × 342 at 15 samples, three bounces, EV +0.03 / +0.19, panel width 220 and [separate calls](../../out/scratch/houses-r4/lift-times.txt).

The assembled [lamp survey](../../out/scratch/houses-r4/lamps.txt), using the new `--lamps` mode, tests each actual window saucer at its centre and twelve points on a ring of radius 49 mm in its own frame. All 221 samples on 17 sills reached housing at the expected level within 0.01 mm. The [bed and clearance check](../../out/scratch/houses-r4/bed.txt) found 78 of 86 beds clear for broad crowns using the R3 filter, and 446 overhead intersections in 46,107 samples of the lane and stair clearance, none below 2.14 m. The [drain survey](../../out/scratch/houses-r4/drains.txt) recorded minimum residual fall 15.8 mm for 261 grates. The shared planting surveys report [62 of 62 court crowns](../../out/scratch/vegetation-r6/vegetation_court.txt), [lane clearance](../../out/scratch/vegetation-r6/vegetation_lanes.txt), [2,020 supported trees](../../out/scratch/vegetation-r6/vegetation_foot.txt), [9,747 sightline checks without a miss](../../out/scratch/vegetation-r6/sight_check.txt) and [no acropolis hits in 3,024 rays](../../out/scratch/vegetation-r6/acropolis_check.txt).

In the assembled views the sloping upper extensions, the ventilating band and the different washes interrupt the previously continuous rear profile. The row remains unusually straight near the theatre. The roofs still read redder and the harbour quieter than in reference 7. The far eye now shows the returning strand and binding in profile. The eye, the seized loop and the tie remain nearly stationary between the samples, with movement more apparent in the hanging cloth. Cooking smoke obscures some of the coals in colour. Cross-check against the unlit fuel sheet. The timed frames sample contacts only at those instants.

## Fifth assembly · roof profiles, openings and wall fabric

The survey still covers 261 compounds. The upper rooms have different finishes, opening hoods and occasional transverse gables. Across both main houses and street wings, 84 roofs have a low earthen surface carried on boards and joists. The two falls in the wearing surface direct rain to a break in the kerb. A projecting clay channel on a timber support takes the water beyond the edge. Look for these flatter rooflines and for 111 new lattice openings in the gateway walls and high rear rooms. Their planted pots sit under short hoods or directly on the cantilevered sills. Other work includes the mortar beds and chinking in the lower courses, embedded straw and chips at the lintel repairs, saddle copings, the packings at rafter ends, raised gable support, stopped flashing over lower returns, stone surfaces below side doors and the taper of the cart approaches.

### Inspection key

Read [clay](../../out/scratch/houses-r5/clay/) before [colour](../../out/scratch/houses-r5/colour/). Panels count across then down. F, O, J and D are the `face`, `oblique`, `join` and `detail` suffixes on the [housing cameras](../../out/scratch/houses-r5/views.tsv). Use all four in order where no suffix appears. The [39-label inventory](../../out/scratch/houses-r5/labels.tsv) and [plot key](../../out/scratch/houses-r5/summary.txt) cover the focused work. Omitted labels retain the earlier evidence.

| Label or contact | Sheet and panels | Camera or inspection point |
| --- | --- | --- |
| houses.socle | bond 1–4, inlet 1 | Plot 117 lane, bedding below lime, jamb stone and joint filler |
| houses.lime | bond 1–2, repair 1–4, crest 1–2 and 9–12 | Plaster transitions, door head and rear walls |
| houses.repair | repair 1–4 | Exposed laths, underlying stone and lost wash on 117 |
| houses.cap | coping 1–4 | Side wall, corner return, edge undercut and saddle profiles |
| houses.inner | inlet 1–4, bond 3 | Slot below the open leaf on 117, sloped paved inlet to the storeroom |
| houses.return | crest 1–6, shoe 1–4 | brow F/O and nose F/J on 28, slope F/O and shoe F–D on 244 |
| houses.wing | crest 7–8, heel 1–3, fastening 4 | lowwing F/O on 117, packing on 100 and high end on 117 |
| houses.roof | deck 1–4, crest 9–12 | Deck on 85, joists at the edge, clay outlet between kerb returns and small guard upstands |
| houses.shutter | wicket 1–4, pivot 1–4, fastening 1, crest 9–12 | 83 lattice and planted shelf, uphill shutter on 20, base of pivot then private F/O on 29 and raisedback F/O on 19 |
| houses.gateway, houses.gravel | gates 3–10 | ramp F–D and bank F–D at both land gates, including both connections to terrain |
| houses.market | gates 1–2, city 1–2 | market F/O, route from harbour and public buildings beyond |
| houses.hook and laundry | gates 11–12 | cloth-washer-near, cloth-washer-far at 43.2 s. See the paired times under R4 |
| Plot groups, houses.roof, houses.return, houses.cross | city 1–8 | 1, 3, 7, 8, terrain-film-1296, houses-hill-oblique, houses-hill-face, houses-shore-join |

### Build and checks

The isolated dev build uses `build/houses-r5/run --only houses` with `POLIS_HOUSES_BED=1`, the original housing seed and `build/houses-r5/own.bin`. It took 5.699 s for 3,944 meshes, 5,158,030 unique triangles and 433,155 placements. A full-precision comparison of all 1,433 anchor and path records against R4 was identical. Moving the window centres in an earlier trial also changed the survey of downstream masonry and fittings. Those centre shifts were removed before assembly.

Compile the survey as in R2 using the current tests/houses.cpp. The [new inlet probe](../../out/scratch/houses-r5/inlets.txt) uses `--inlets` on the isolated cache. At each open side door, it samples between the lower edge of the leaf and the new paving. In 16,888 paired hits on 261 openings the smallest separation was 16 mm. The test covers the displayed leaf positions. The swing between those angles remains unmeasured. The [store probe](../../out/scratch/houses-r5/stores.txt) found no direct sky in 1,536 directions per screen in 44 storage recesses.

### Detail settings

Both detail passes use preview denoising, seed 42, morning, t = 0, shutter 1/60 s and `build/analyze sheet`. The principal [two batches](../../out/scratch/houses-r5/times.txt) ran in 6.133 s and 7.448 s. Clay uses 13 samples and −0.06 EV, colour 17 samples and +0.33 EV at 624 × 351 and three bounces. Use two columns, 215 px panels or 241 px for crest. The [first eight small trials](../../out/scratch/houses-r5/preclay.png) and [colour](../../out/scratch/houses-r5/precolour.png) precede the changes to the roof groups. They use 512 px source, 174 px panels, two bounces and 7 / 9 samples. They show bond D/J, coping D/F, lowwing J, repair D/J, slope D in that order.

For the [tighter views](../../out/scratch/houses-r5/fasten.txt), 480 × 270 at three bounces, 20 samples, +1.54 / +2.27 EV and 181 px across. Two of these and the first heel detail clipped the geometry. Inspect **bearing 1–3** for the replacements, also 480 × 270, at four bounces, 28 samples, +1.20 / +2.00 EV and 168 px across in three columns. [Times](../../out/scratch/houses-r5/bearing.txt) are per view.

| Panel | Eye | Target | Vertical field |
| --- | --- | --- | --- |
| fastening 1, lower socket on the sill | −97.014,54.1271,−120.408 | −96.916,54.126,−120.393 | 23° |
| fastening 4, high end of low wing | −83.81,22.729,45.608 | −84.01,23.085,45.067 | 34° |
| bearing 1, socket below the shutter | −97.073,54.155,−120.35 | −96.916,54.151,−120.393 | 36° |
| bearing 2, plate packing and rafter | −185.833,21.486,27.544 | −186.404,21.906,27.758 | 37° |
| bearing 3, low wing at front wall | −185.867,21.422,28.912 | −186.449,21.879,28.258 | 35° |

### Whole city

On dev the frozen renderer and full cache are `build/terrain-r10/orbit` and `build/terrain-r10/city.bin`. All nineteen modules built in 156.442 s for 34,317 meshes, 73,740,318 unique triangles, 2,290,104 placements and 87 lamps. All 39 housing rows match the [shared inventory](../../out/scratch/terrain-r10/labels.tsv). The assembled views used 800 × 450, two indirect bounces, t = 43.2 s, default shutter, preview denoising and seed 42. Clay uses morning at −0.36 EV and 9 samples, then the colour views use each camera's own light at 0 EV and 11 samples. [Batch times](../../out/scratch/houses-r5/alltimes.txt) were 13.128 and 16.435 s. Use two columns at 267 px for city and 177 px for gates.

* [Gate check](../../out/scratch/houses-r5/gates.txt) sampled 51 times at each gate. Across 22 mm at the lower end of the ramp, the largest elevation changes were 1.23 mm west and 1.74 mm east.
* [Lane and bed survey](../../out/scratch/houses-r5/bed.txt) found room for 78 broad crowns in 86 beds. Of 46,107 walk samples 446 passed below housing without any overhead hit below 2.14 m.
* [Lamp survey](../../out/scratch/houses-r5/lamps.txt) found all 13 expected contacts on each of the 17 lit window saucers.
* [Drain check](../../out/scratch/houses-r5/drains.txt) found no obstructions at 261 grates in 32,103 hits. The smallest residual fall was 15.8 mm. This check concerns the ground-level drains. The roof outlets are shown separately in deck 3–4.
* [Theatre](../../out/scratch/terrain-r10/sight_check.txt) retained all 9,747 sightline hits. The [upper route](../../out/scratch/terrain-r10/acropolis_check.txt) had no acropolis obstruction in 3,024 rays.
* All 62 [court crowns](../../out/scratch/houses-r5/vegetation_court.txt) and 22 [lane trees](../../out/scratch/houses-r5/vegetation_lanes.txt) cleared the sampled envelopes. The workshop branch stays at least 0.5897 m from the line and posts. Individual moving leaf tips were outside this survey.

The stepped route and the gap below the sanctuary remain visible in 1 and 3. From 7 and the closer theatre pass, clay decks and short gables break the former band of ridge tiles. Several upper backs still follow a straight boundary, with small high shutters and similar tiled courses. The waterfront in 8 retains more uninterrupted masonry than the reference and has less contrast between the lamp groups. At the gate toes the dust carries through the first flags. A narrow straight change of texture survives nearer the upper kerb. The return close-ups still show a fine line on the plate in shoe 3 and regular ends under the high rafter. Bearing 2–3 show the lower member meeting the plaster and the stone below. The new mortar nearly fills the vertical joints in bond 4, with small recesses at the corners. Some lime speckling recurs across the upper walls. The isolated pots are rigid and the paired washing check in this assembly covers the two ends at a single instant.

## Sixth assembly · upper bearings, earthen repairs and roof drainage

Use the [clay sheets](../../out/scratch/houses-r6/clay/) before [colour](../../out/scratch/houses-r6/colour/) for `6f042d8`. The 261 plots use the same strip survey, including the 84 low roofs and 111 lattice lights. A binary comparison of full precision text records gave 1,433 identical anchors and paths against R5, including the tree centres, lamps and washing fittings. [Plot and opening log](../../out/scratch/houses-r6/summary.txt), [labels](../../out/scratch/houses-r6/labels.tsv) and [cameras](../../out/scratch/houses-r6/views.tsv) describe the housing selection. Other housing labels retain the exact panel keys in rounds 1–5. The small pilots outside the clay and colour directories are excluded from the final sets.

### The hanging leaf

In each sheet the camera prefix is `houses-` followed by the sheet stem. Panels 1 and 2 are `face` outside and `inside` in the room. Panels 3 and 4 show the two corners with `lintel` and `sill`, using `high` and `low` on the wide leaves where the broad view strikes the panel edge. Panels 5 and 6 use `head` and `foot` for the strap and stile. Panels 7 and 8 are `crown` and `heel`, grazing the shoe, thrust washer and turning collar. Read across then down.

| Sheet | Label | Plot | Left opening, radians | Contact |
| --- | --- | ---: | ---: | --- |
| light-shut | houses.shutter | 2 | 0 | Exterior fastenings, two leaves against their stops |
| light-ajar | houses.shutter | 20 | 0.572317 | Timber cheek inside the reveal and turning strap |
| light-wide | houses.shutter | 5 | 1.218018 | Upper ferrule behind the swung plank and lower sill fixing |
| upperdoor-shut | houses.inner | 3 | 0 | Hanging inside the upper room, light from next window |
| upperdoor-ajar | houses.inner | 4 | 0.696000 | Aperture behind the upper shoe, clearance under the stile |
| upperdoor-wide | houses.inner | 24 | 1.294370 | Inward leaf and lintel at large angle |

These are six installed openings on different houses. Their positions are static. Only the visible side of a buried pin can be resolved optically. The survey matches the actual placements of each pair of sockets and straps to the shoes above and below the opening. A ray against the appropriate sill or head tests the centre of the pin and each of the two dogs. For all 9,386 bearings the [largest axis offset](../../out/scratch/houses-r6/bearings.txt) was 0.00000763 m. The pin projects 78 mm beyond the start of the ferrule. All 28,158 probes met supporting material within the insertion depths. The dark band below the upper flange in row four is the iron washer. The floor survey checks the opening under the stiles separately.

### Masonry and roof panels

F/O/J/D abbreviate face, oblique, join and detail. The camera prefix is `houses-` unless otherwise indicated.

| Label | Sheet and panels | Cameras | Construction or use |
| --- | --- | --- | --- |
| houses.repair | key 1–10 | repair F/O, key inside/back, repair J/D, key F/O/J/D | Plot 117. Split above lintel, corresponding lime patch inside, exposed ends of the wash and earthen bed of the laths |
| houses.lime | key 1–6, walls 1–2 and 5 | repair F/O/J/D, key inside/back, bond F/O, inlet F | Coat turns and chipped sides above the base, room side retouched |
| houses.socle | walls 1–5 | bond F/O/J/D, inlet F | Staggered footing, long headers, inset mortar, bedding and small stone packings against jamb |
| houses.inner | walls 5–6 and the three upperdoor sheets | inlet F/O | Lower door over worn flags and the ramp into the room |
| houses.entry | entry 1–6 | door F/O, bolt F/O, bolt O with two lens overrides below | Open entrance in the lane and a pair of closed leaves seen from both sides, top and bottom bearings on the courtyard face |
| houses.cross | axis 1–4, walls 9 | hill D, return F/O/J, annex F | Transverse roofs across the residential slope and around plot 122 |
| houses.return | walls 9–10 | annex F/O | Lower pitch landing on upper room of plot 122 |
| houses.roof | roof 1–8 | deck F/O/J/D and outlet F/O/J/D | Slab falling in two directions, lifted rim, rebate through kerb and projecting scupper on timber, plot 85 |
| houses.cap | roof 9–14 | coping F/O, cove F/O/J/D | Saddles with a rolled mortar fillet over the end stone at the higher return |
| houses.wing | roof 11–12, walls 7–8 | cove F/O, cross F/O | Higher wing on 91 and court access on 120 |
| houses.market | grades 1–2 | market F/O | People climbing to the central square and landings between street blocks |
| houses.gateway | grades 3–8 | ramp F/O/J/D, bank F/O | Approach from each gate, buried heads at the edge and first flags |
| houses.gravel | grades 7–10 | bank F/O/J/D | Banks of small stones below the curb and sides of the gate ramp |
| Plot groups and roof batches | city 1–8 | 1, 7, 8, 5, terrain-film-1296, hill O/F, shore J | Full assembly from both sides of the city, upper range at the theatre and seaward courts |

### Reproduction

The housing-only frozen renderer on studio is `build/houses-r6/render`, with `own.bin` in the same directory. Use `--only houses` at construction with `POLIS_HOUSES_BED=1`, `--cache`, `--inventory` and `--list-cameras`. Build took 7.517 s for 4,015 meshes, 6,371,026 unique triangles and 452,269 placements. The complete assembly uses `build/ensemble/render` and `build/ensemble/city.bin`. All nineteen modules took 203.725 s for 35,587 meshes, 84,136,092 unique triangles, 2,363,748 placements and 87 lights. See the [assembled inventory](../../out/scratch/ensemble/labels.tsv), [camera positions](../../out/scratch/ensemble/views.tsv) and [source hashes](../../out/scratch/ensemble/inputs.txt).

All captures use housing seed 0x8af52109, sample seed 42, preview denoising, default shutter 1/60 s, t = 0 except city 5 at 43.2 s. Morning for clay and the separate construction studies, otherwise use the registered lights. Assemble the two-column sheets with `build/analyze sheet`. Pairs in the table give clay then colour. The higher exposures in interior views trace the indirect light entering the house. Both passes use the actual doors, walls and ceiling.

| Group | Panels | Source | Indirect bounces | Samples | EV | Panel width |
| --- | --- | --- | ---: | --- | --- | ---: |
| d1 | upperdoor 2–8, except wide 3–4 | 576 × 324 | 5 | 102 / 135 | +6.23 / +7.81 | 212 |
| d2 | upperdoor-wide 3–4, light 2, key 3–4 | 576 × 324 | 5 | 70 / 94 | +4.64 / +6.22 | 212, key 250 |
| d3 | light 3–8 | 576 × 324 | 4 | 32 / 41 | +0.79 / +1.46 | 212 |
| d4 | upperdoor and light 1 | 576 × 324 | 3 | 17 / 23 | −0.29 / +0.07 | 212 |
| ip, ia, ib | entry 1–4, 5, 6 | 576 × 324 | 3 | 25 / 25 | +0.091 / +0.33 for 1–4, +0.93 / +1.58 for 5–6 | 190 |
| m | roof, walls, key except 3–4 | 672 × 378 | 3 | 14 / 20 | −0.18 / +0.13 | 237, 213, 250 respectively |
| axis | axis 1–4 | 640 × 360 | 3 | 17 / 17 | −0.27 / +0.06 | 181 |
| a | city, grades | 832 × 468 | 2 | 9 / 13 | −0.31 / 0 | 305, 187 respectively |

[Hinge batches](../../out/scratch/houses-r6/hinges.txt) took 9.635 / 11.973 s, 3.451 / 4.348 s, 3.799 / 4.691 s and 1.354 / 1.497 s. [Masonry](../../out/scratch/houses-r6/masonry.txt) took 4.540 / 6.203 s. [Whole assembly](../../out/scratch/houses-r6/city.txt) took 22.494 / 38.469 s at zero and 12.088 / 11.195 s for the theatre pass.

The [street entrance](../../out/scratch/houses-r6/entry.txt) uses 1.882 / 1.669 s for the first four panels. Entry 5 uses eye (−77.817,19.958,44.681), target (−77.519,20.065,45.088), vertical field 29°, taking 1.081 / 1.215 s. Entry 6 uses eye (−77.731,18.278,44.599), target (−77.478,18.14,45.074) and 29°, taking 1.167 / 1.312 s.

The final `--panels` survey distinguished the original plot type from the roofs actually visible. At 160 × 90 the `cross-oblique` camera had seven samples of houses.cross. The [additional axis pair](../../out/scratch/houses-r6/axis.txt) took 2.137 / 2.982 s. Its first panel has 1,618 samples of the transverse roof label and the two overviews of plot 122 have 608 and 649 samples.

### Support and clearance surveys

Compile `tests/houses.cpp` on the pod using the R2 command and the new build directory. Apply the bearing, inlet, store, outlet and footing modes to the isolated cache. The full city checks use the shared cache. These probes sample the actual triangles at their rendered positions.

* `--bearings` covers the three opening labels as described above. The additional 522 pairs on houses.entry are the same assembly on the street doors. The upper room door sheets show the single-leaf version in detail.
* `--inlets` found [17,440 gaps](../../out/scratch/houses-r6/inlets.txt) under the leaves on 261 paved inlets. The smallest was 16 mm. `--stores` found no direct sky in [44 screened storage bays](../../out/scratch/houses-r6/stores.txt).
* `--outlets` follows the three routes through each roof kerb, from tamped clay 412 mm before the edge to the end of the projected channel. The [24,192 samples](../../out/scratch/houses-r6/outlets.txt) found the channel as the top surface in all 252 passages through the kerb. Minimum net fall was 79.86 mm. The largest local rise was 2.07 mm at the clay lip, enough to leave a little water behind.
* `--footings` identifies each separately instanced stone bay at the base of a wall and checks the platform underneath at three points across its width. All [30,846 hits](../../out/scratch/houses-r6/footings.txt) over 10,282 bays reached the raised platform or retained earth. The footing overlapped this supporting geometry by 43.50–55.01 mm.
* `--gates` found [changes of 1.23 and 1.74 mm](../../out/scratch/houses-r6/gates.txt) across 22 mm at the two lower ramp connections. The [drains](../../out/scratch/houses-r6/drains.txt) had 15.8 mm minimum residual fall with no flags on 261 grates.
* `--clear` found 78 of 86 [soil beds](../../out/scratch/houses-r6/bed.txt) still suitable for the wider crowns under the R3 filter. None of 46,107 route samples hit a housing or workshop projection below 2.14 m. The [17 lit sill saucers](../../out/scratch/houses-r6/lamps.txt) each gave 13 expected contacts with `--lamps`. The full and isolated inventories agree on all 39 housing rows.

### Findings and limits

In the trial views the inside hinges were lost against the unlit backing. Keeping the view fixed and exposing for the interior revealed the strap, collar and pin. It also clips the exterior sky behind the wide-open door. The shut door still shows some indirect-light noise in clay. The new earth bed holds both slats, with clay returning over them in places. The repair barely registers on the inner face. Its lighter edge can be seen at upper right in key 4. The narrow wedge of the cracks still shows some angular changes of direction close up. The first version of the seal against the higher wall ended too high, exposing a black slot. The lowered edge is shown in roof 13–14.

Powder and the lower stone heads blend into the cart ramp in grades 3–8. The upper kerb still projects above the verge. Pebbles in 9–10 have some sharp flats. Opposing falls lead into the clay spout in roof 5–8. This is a dry surface check and provides no measure of runoff capacity. In city 1 and 5 there are visibly separate groups of pale and dark fired clay. The closer row in 7 remains warm under the low sun and several room backs still line up. The harbour in 8 concentrates the lamps near the gates and retains a more continuous built edge than the original. The three angle studies do not establish clearance through every intermediate shutter position.

## Seventh assembly · stepped workrooms and roof groups

Read [clay](../../out/scratch/houses-r7/clay/) before [colour](../../out/scratch/houses-r7/colour/). Compare the [first](../../out/scratch/rehearsal/pair-1.png), [seventh](../../out/scratch/rehearsal/pair-7.png) and [eighth](../../out/scratch/rehearsal/pair-8.png) pairs and the [theatre reverse](../../out/scratch/rehearsal/colour-rims.png). The [updated approach from the sea](../../out/scratch/director-r7/sea-colour.png) changes what is visible between the vessels. The present sheets cover the changed construction and its use in those views. The earlier rounds retain the keys for the other subjects.

Twenty-three rooms continue higher on the spine walls. The new band ranges from 1.36 to 2.53 m above the neighbouring plates. Light enters between the braces, through slatted screens or open bays. Several cross ridges now meet lower one-way roofs or the remaining portion of an earthen deck. The edge against a high wall follows the fall of the deck. Sloping ceramic pieces bed into the wall over a plastered foot. The gap below a straight timber cover in the first trial prompted this change. The neighbouring large gables behind the theatre competed with each other, so the centre bay at plot 29 received a lower roof turned through 90 degrees.

A separate stream controls pale and darker clay batches, verge depths and repairs. Some roofs above older rooms retain the previous colour on only one side of a division. Iron pigment and marine lime vary on the walls below. At the wing fronts, some additional shutters stand open and light projecting shades cover other windows. The new openings stay unlit. Eight gallery roofs now cover upper landings. Three trial galleries at 47, 87 and 147 lost their covers after the planting check. The narrow eave at 47 stood above a restricted bed and the other two would have limited broad crowns.

### Sheet and camera key

Read across then down. F/O/J/D mean face, oblique, join and detail after the `houses-` prefix and camera stem. The final contact sheets use the [survey](../../out/scratch/houses-r7/summary.txt), [label inventory](../../out/scratch/houses-r7/labels.tsv) and [positions](../../out/scratch/houses-r7/views.tsv). The pilot sheets in drafts are excluded.

| Labels | Sheet and panels | Cameras | Look for |
| --- | --- | --- | --- |
| houses.return | fan 1–4 | fan F/O/J/D | Plot 21 from the rear lane. Peg through the head, brace pair and the return of the screen seen inside |
| houses.return, houses.roof | fan 5–8 | halfdeck F/O/J/D | Same house, courtyard and opposite corner. The old paving falls beneath the new wall flashing. Side view under turned drip |
| houses.shutter, houses.wing | sun 1–4 | slats F/O/J/D | Plot 63. Slatted shade, braced jamb socket, outer rail and peg seen from both sides |
| houses.gallery, houses.portico | sun 5–8 | veranda F/O/J/D | Plot 240. Upper gallery below the new screened room, roof bearing above guard and post bed below |
| houses.lime, houses.socle, houses.inner | lime 1–4 | bond F/O/J/D | Plot 117. The projecting edge of the render turns down over the footing, with deeper lobes across the joints |
| houses.repair, houses.lime | lime 5–14 | repair F/O/J/D, key F/O/J/D, key inside/back | Same plot, room door. Ends of the laths buried deeper in the earth, exposed fastenings and small interior lime patch |
| Roof groups, houses.cross, houses.roof, houses.return, houses.wing, houses.gallery | city 1–6 | 1, 7, 8, terrain-film-1296, terrain-film-1512, houses-hill-oblique | Whole city, western profile, waterfront, reverse and swing out, then the staggered range above the theatre |

### Reproduction and checks

Build on studio as in R2 with the frozen executable and survey in `build/houses-r7/{render,analyze,check}`. The housing selection with `POLIS_HOUSES_BED=1 --only houses`, cache `own.bin`, inventory and camera list took 8.250 s for 4,172 meshes, 6,379,632 unique triangles and 461,053 placements. Full-precision R6 and R7 [snapshots](../../out/scratch/houses-r7/matched.txt) compared byte for byte with `cmp` on the pod, preserving 1,433 anchors and paths.

Use the default preview denoiser, seed 42, shutter 1/60 s and t = 0. The houses are static. Named film poses below sample the lens and composition at the given frame. The other modules use their t = 0 poses. Pairs give clay then colour. The construction views use morning light. Interior exposure lifts the shaded bearing and the underside of the lime patch. [Construction batch times](../../out/scratch/houses-r7/recheck.txt) were 3.984 / 5.711 s, 1.273 / 1.232 s and 1.555 / 1.727 s on the final rerender. Use `analyze sheet` with two columns.

| Panels | Resolution | Indirect bounces | Samples | EV | Panel width |
| --- | --- | ---: | --- | --- | --- |
| fan 1–3, 5–8, sun 1–8, lime 1–12 | 704 × 396 | 3 | 14 / 19 | −0.12 / +0.17 | 224 / 185 / 170 for the three sheets |
| fan 4 | 704 × 396 | 4 | 31 / 39 | +1.8 / +2.8 | 224 |
| lime 13–14 | 576 × 324 | 5 | 54 / 73 | +4.7 / +6.3 | 170 |
| city 1–6 | 944 × 531 | 2 | 9 / 12 | −0.32 / +0.01 | 329 |

Apply the survey to the isolated cache. The [85 outlet check](../../out/scratch/houses-r7/outlets.txt) uses the new deck count from the builder. It found 255 open paths in 24,480 samples. Minimum fall was 79.86 mm with a maximum local rise of 2.06 mm. The [bearing check](../../out/scratch/houses-r7/bearings.txt) found 9,386 bearings and no flags in 28,158 timber and stone samples. All [10,282 footing bays](../../out/scratch/houses-r7/footings.txt) have support in the three measured locations. The [261 entrances](../../out/scratch/houses-r7/inlets.txt) showed 16 mm minimum clearance in 17,440 paired hits. The [44 storage recesses](../../out/scratch/houses-r7/stores.txt) remain screened. The [isolated route check](../../out/scratch/houses-r7/clear.txt) found 78 of 86 broad-crown envelopes clear and all 46,107 lane samples open to 2.14 m.

The [panel survey](../../out/scratch/houses-r7/panels.tsv) gives ten high sample counts per selected label, at 160 × 90. In the two head joints, fan 3–4, the return measured 13,914 and 13,570 samples. In fan 7 the lower roof measured 3,883 samples. Lime 14 recorded 9,812 samples of the room-side repair.

### Full assembly and limits

The [cityscape build](../../out/scratch/cityscape/inputs.txt) on studio used `build/cityscape/{render,city.bin}`. Construction took 226.250 s for 89,353,170 unique triangles, 2,400,481 placements and 94 lamps. All 39 housing rows matched the [combined inventory](../../out/scratch/cityscape/labels.tsv). The [city batches](../../out/scratch/houses-r7/city.txt) took 10.745 / 15.003 s. Use light 1 for clay and registered light for colour. The street and courtyard test uses `check --clear`, including the full set of street projections, walls, potters and cloth. The [clearance result](../../out/scratch/houses-r7/combined-clear.txt) still admits broad crowns at 78 of 86 beds. All 46,107 samples remained clear under 2.14 m. Compile `tests/vegetation_court.cpp` against `libscene.a` and run on the assembled cache. The [62 planted courts](../../out/scratch/houses-r7/court.txt) met the wood, washing and building envelopes, including the washing sweep over 5.4 s. The [roof paths](../../out/scratch/houses-r7/combined-outlets.txt) matched the isolated survey. All [17 lit window saucers](../../out/scratch/houses-r7/combined-lamps.txt) had 13 supporting contacts each.

In city 1 the new roof steps break the white and clay runs, most clearly below the civic buildings. In 7 and the reverse the walls still follow a straight contour. City 6 shows a lower screened centre between the larger gables. Two ranges in front still have very similar paired openings. In 8 the gap between the vessels reveals the changing level of the rear ranges, with several small dark apertures above the lamps. The town remains warmer in gold light than the reference. The interior paint edge in lime 14 shows radial facets at this scale. In fan 4 the back of the brace remains dark against the exterior sky. The route and outlet tests measure geometry only. They give no estimate of runoff volume or of dynamic shutter travel.
