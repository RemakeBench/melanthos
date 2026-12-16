# The Last Crossing

A square sail enters the bay at first light. Its rigging leads to working ropes and the measured stroke of oars. The camera follows the shape of a jar from its packing to the potter’s shelf, then a load moving downhill. The market crowd finds the rhythm of a chorus. The steps of the theatre lead up to a gateway, a temple and a small bronze bowl. On the strongest downbeat the bowl becomes the curve of the whole harbour, seen from the opposite side of the city. One last look at the linen, furled this time, and the water is dark.

The [site plan](../refs/README.md) governs scale. Use the [contract](CONTRACT.md) for ownership, [art bible](ART_BIBLE.md) for surface and light, and [camera source](../src/world/cameras.cpp) for exact poses. World triples are (X,Y,Z) in metres, plan pairs (X,Z). East is +X and north is −Z. All cameras use world up and a 36 × 20.25 mm gate. Images fill 16∶9.

## Eight fixed views

Time zero, zero camera velocity. Each view uses its own numbered lighting preset. Views 1–6 share southeast morning light, 7 has grazing western light, 8 has twilight and practical lamps. The aim point sets direction. Focus is the separate axial distance in the last column. Full vertical field in degrees is 2 atan(10.125 / focal length in mm).

| Shot | Eye | Aim | Lens | Vertical field | Stop | Focus m |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| [1 Landfall](../refs/ref1.png) | (0,36,507) | (−17,−7,−3) | 45 mm | 25.361° | f/8 | 230 |
| [2 Painted eaves](../refs/ref2.png) | (126,87.4,−54) | (98,91,−77) | 38 mm | 29.839° | f/8 | 42 |
| [3 Market day](../refs/ref3.png) | (−10,16.65,81.5) | (−7,24,31.5) | 22 mm | 49.426° | f/11 | 5 |
| [4 Potters’ stair](../refs/ref4.png) | (101.2,23.65,7) | (110,18,39) | 32 mm | 35.115° | f/11 | 6 |
| [5 Before the chorus](../refs/ref5.png) | (−147,50.6,−81) | (−117,37,−46) | 24 mm | 45.747° | f/8 | 18 |
| [6 Unloading](../refs/ref6.png) | (138,3.1,169) | (113,2,177) | 27 mm | 41.112° | f/8 | 10 |
| [7 Last sun](../refs/ref7.png) | (−264,125,−170) | (−172,22,68) | 23 mm | 47.520° | f/11 | 100 |
| [8 Lights on the mole](../refs/ref8.png) | (55,3.35,244) | (9,10,145) | 23 mm | 47.520° | f/8 | 55 |

### Frame checks

Pairs below are projected fractions from left and top. For a point expressed as right, up and forward distances in camera space, use x = 0.5 + f × right / (36 × forward) and y = 0.5 − f × up / (20.25 × forward). These are pinhole predictions. Check occlusion in the integrated clay frames.

| View | Where to look | Perspective and priority |
| --- | --- | --- |
| 1 | Mast head (.29,.59), waterline (.29,.81), gap edges (.35,.64) and (.75,.62), theatre (.26,.32), ridge of temple (.70,.07) | The lower flight leads into town. Both flank walls can run out of frame. Retain open water between the tips. |
| 2 | West foot of long side (.09,.77), southeast corner (.57,.86), east roof ornament (.75,.09), altar foot (.85,.92) | The near corner divides the two faces. Count 13 flank and six end columns including shared corners. Let the stair gateway fall outside this crop. |
| 3 | Left goods (.22,.79), stoa east foot (.79,.69), stair porch (.82,.38), gateway roof (.72,.06), east frieze (.80,.17) | The high gateway overlaps the western temple. The inset curtain reveals the eastern painted band. The stair starts outside the right edge. |
| 4 | Door sill (.14,.84), shelf (.08,.73), donkey near (.69,.64), sail head (.74,.32) | Looking slightly east of south puts the potter in the left foreground. The long descending street crops the hull. Protect the mast and cloth above it. |
| 5 | Orchestra (.63,.62), roof centre (.73,.40), stage ends near x .57 and .96 | Stepped aisles interrupt the sweep of dressed stone. The sanctuary falls outside the left edge. |
| 6 | Near end of hull (.18,.86), yard (.45,.10), tie post (.64,.66), jars (.83,.67), sheds x .80–.85 | The slips are over 200 m away, much smaller and more oblique than in the reference. Separate dark interiors with bright gables. |
| 7 | Theatre (.22,.63), wall bend (.41,.80), mouth x .33–.43, islands x .56 and .98 | The western island can crop against the right edge. Let leaves break the sky there. Keep the theatre and both arms readable. |
| 8 | Left spar (.06,.01), right spar x .95, quay step (.39,.59), temple ridge x .78–.90 | The camera sees along the east mole. Isolated lamps should cast long broken reflections through the open centre. |

## Builder clearances

### Harbour, ships, walls and effects

- At zero seconds the inbound merchant is at (−32,350). Use a 15–18 m square sail on a 15–17 m mast, heading (0.30,−0.954). A velocity of (0.45,0,−1.43) m/s carries it toward (−5,264) after a minute. Keep crew, fittings and stern wake with it. Repeat a narrow ochre edging on flax at this vessel, the furled cargo yard and the dusk boats. This visual rhyme bridges separate working vessels.
- The eastern return deck spans X 112…141 and Z 164…170 at Y 1.5. Reserve X 136…140, Z 168.7…169.8 for the camera. Centre the 18–20 m merchant at (120,176), with furled yard at Y 8, gangplank near X 124, a real tie post at (133,169.6) and the jar rack at (132.5,168.4). Bring its paired handles and plugs up to Y 2.25. Carry the rope below the skyline. Keep workers 10 m or more from the lens. Pull awnings back from the line to the [shed mouths](../refs/sea.md#camera-and-slipway-study).
- The eastbound trireme starts at (−86,210), moving 1.2 m/s. It crosses X −73.04 at 10.8 s. Keep its sweep free of moorings. The opposing camera crosses X −61…−72 and Z 245…242 at Y 7…6.5. Leave the mast sightline open.
- Leave the inner quay open. A freestanding gate at (−10,136) clears 6 m across and 4.5 m overhead. Houses carry the 9 m wide stepped approach on X −10 from Y 1.5 there to Y 15 at Z 82. The pale route connects quay, square and ascent in shot 1.
- At the east mole keep the lens above the inner edge from (54.8,3.35,242.8) to (55,3.35,244). Frame it with low moored boats near (41,236) and (58,229). Keep their spars out of the centre bearing (−.42,−.91). Place lamps in small separated groups along the quay near Z 149, visible above their supports. Leave dark intervals between reflections.

### Houses, market, agora and life

- Keep the 4 m potters’ stair clear on X 100…104. The camera occupies X 101.1…101.95, Z 7…8.6, Y 23.18…23.65. Recess the potter’s door into the east wall near (104,10.5). Show a drying board and a cluster of unfired handles around (103.7,22.4,9.9). Match their round lips to those in the cargo rack. Keep the joints and supports visible.
- Hang washing along the east side near Z 16. Lead a loaded donkey downhill at Z 24. Leave the ray to (102,13,200) clear of lintels, laundry and branches. Ships supply the square sail at (102,200). Verify that the street end opens to water.
- At Z 76…81, madder cloth on the left covers X −14…−11.5. On the right keep striped fabric at X ≥ −7.4, its inner eave at Y 18.2 and the near upright at X ≥ −7.3, Z ≥ 78.4. The frieze ray crosses Y 18.2 at X −8.12, Z 78.3. Allow for the cloth’s full excursion. Low goods may reach X −8.5. Frame the crossing with food and jars at Z 77.5, cart wheel to the right.
- Keep X −11.5…−8.5 open down to Z 69. The lens travels from the square threshold to Z 70. Leave at least another 10 m before the first faces directly ahead. Stage exchanges in small groups farther across the opening and in shade by the stoa. Continue a walkway diagonally to (30,42), with a way through to the sacred stair at (34,42).

### Theatre, terrain, planting, acropolis and temple

- Two spaced rehearsal groups around (−127,34,−45) anchor the close theatre shot. Keep the northwest seats and aisles free of spectators near both camera tracks. The first travels from (−140,44,−68) to (−149,47.5,−62). The second lifts from the still 5 eye to (−155,68,−87). Leave the views to the stage corners clear. Place tall cypresses off those axes.
- At (−264,−170) put a narrow olive terrace at Y 123.3. Drop the downhill lip within about 2 m of the eye toward the theatre. The sightline to the orchestra loses 0.49 m per horizontal metre. Keep the west bough on the right margin. The separate aerial reverse passes above the north wall at Y 134…145.
- Observe the [recess and rock cut](../refs/README.md#south-curtain--market-sightline-refinement). From the market to (85,95,−80) the ray reaches Y 79.48 at Z −48 and Y 86.75 at Z −63. The inset parapet at Y 85 leaves a narrow window. Keep it free of shrubs and dedications. The gateway eave ends at X 54.5.
- Reserve X 46.8…49.2 from Z −42 through −64 up to Y 89 for the rising move. Carry the final approach on the specified return flights. The lens crosses X 48, Z −48 near Y 86.2. Keep processional figures to the sides, clear of the passage. Protect the view of the long colonnade from inside the gateway.
- The eastern court camera travels from (126,87.4,−54) to (121.8,88.5,−54.5). Keep the altar near (110,−79), with low coals and a thin smoke thread. Votives at (101,−76) and (110,−84) should separate against the pale steps. Turn the first offering bowl southeast toward the lens, around (101,86.1,−76). Keep its rim clear from (106.6,86.05,−71.4). Avoid a live face in this close shot.

## Score and edit

The score runs at 100 BPM in 4/4. Each beat lasts 18 frames, each bar 72. At 48 kHz there are 1,600 stereo sample frames per video frame. Bar b, beat k starts on frame 72 × (b − 1) + 18 × (k − 1), counting bars and beats from one. The 25 bars fill exactly 1,800 frames and 2,880,000 stereo sample frames. The peak at bar 19 is **frame 1296, 43.2 s, audio sample frame 2,073,600**. All frame intervals below include both ends. Use straight cuts on the marked entrances. The one-beat breath and the last two beats hold only the lens.

| Start bar.beat | Frames | Seconds at start | Lens | Action and cut |
| --- | --- | ---: | --- | --- |
| 1.1 | 0–215 | 0 | 41 mm | Dawn. Rise from (−9,20,469) to (−1,28.5,447). Keep the sail left as the crag emerges. On the third bar let the hull approach the lower edge. |
| 4.1 | 216–287 | 7.2 | 29 mm | Morning. Pick up the diagonal stay in the taut berth rope. Track west on the cargo deck past the tie point. |
| 5.1 | 288–359 | 9.6 | 53 mm | Cut across the oar bank. Track against the rowers while aim follows their hull. |
| 6.1 | 360–431 | 12.0 | 50 mm | Push 0.9 m toward the packed jars. Let the rope leave the frame and hold the lip in focus. |
| 7.1 | 432–503 | 14.4 | 45 mm | Match the clay opening on the potter’s board. A tiny forward move catches the curve of the handles. |
| 8.1 | 504–575 | 16.8 | 32 mm | Widen and step downhill. Carry the eye from the drying board past pale linen to the donkey. |
| 9.1 | 576–719 | 19.2 | 22 mm | Midday. Match the linen to awning shade. Cross into sun and lower aim from the ascent to people in the square. |
| 11.1 | 720–863 | 24.0 | 54 mm | Cut a group in the square to the chorus on earth. Arc across the benches around a fixed point above the floor. |
| 13.1 | 864–1007 | 28.8 | 25 mm | Open to rows, stage and roofs. Rise 17.4 m, easing to rest at 14.4, frame 990. Leave one beat of space. |
| 15.1 | 1008–1151 | 33.6 | 25 mm | Match aisles to the upper switchbacks. Lift from (48,71,−22), level at (48,86.2,−42) on 16.1, frame 1080, and pass through the gate without cutting. Turn toward the frieze at (48,86.8,−62). |
| 17.1 | 1152–1259 | 38.4 | 38 mm | Cut across the court. Follow the painted rhythm round the corner toward the bronze figures. |
| 18.3 | 1260–1295 | 42.0 | 75 mm | Isolate the hand and bowl against the temple. Let the rim catch light on the pickup. |
| 19.1 | 1296–1583 | 43.2 | 24 mm | Golden reverse. Cut the small rim to the whole basin. Ease west from (−105,134,−160) to (−175,143,−185). Both mole roots open at x .30 and .83. Keep four bars for the roofs and water. |
| 23.1 | 1584–1655 | 52.8 | 48 mm | Blue hour. Return to the berth, now looking up at the furled yard. Repeat the first flax edging in silhouette. |
| 24.1 | 1656–1799 | 55.2 | 23 mm | Draw back between spars into view 8. At 25.3, frame 1764, settle completely. Lamps continue to break on the water until the cut out. |

### Sampling and review

Use [sampleFilm](../src/cameras.hpp) for both the animatic and the approved full-resolution cut. Supply an integer frame from 0 through 1799. Update the scene at frame / 30 seconds with a centred 1/60 s exposure, a 180° shutter. The sampler evaluates independent cubic Bézier eye and aim tracks and supplies both analytic velocities in metres per second. Hard cuts never blend velocities. At the continuous gateway join the eye moves north at 8.33 m/s with zero vertical speed. World motion continues during both camera holds.

The film uses presets 9, 1, 10, 7 and 8 in order. Daylight changes coincide with cuts. Let sky, haze and reflected light mark the passage of time under one consistent grade. At the [stills gate](CINEMATIC.md) check the scored low-resolution animatic through the entire edit, especially the clay match at frame 432, the doorway at 1102 and the reverse at 1296. Compare with the numbered stills and inspect contact and sightlines at native size. The 4K film follows approval.
