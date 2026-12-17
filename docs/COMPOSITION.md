# The Last Crossing

A square sail enters the bay at first light. Its rigging leads to working ropes and the measured stroke of oars. The camera follows the shape of a jar from its packing to the potter’s shelf, then a load moving downhill. The market crowd finds the rhythm of a chorus. The steps of the theatre lead up to a gateway, a temple and a small bronze bowl. On the strongest downbeat the bowl becomes the sunlit curve of the theatre. As the camera rises, the whole harbour opens behind it. One last look at the linen, furled this time, and the water is dark.

The [site plan](../refs/README.md) governs scale. Use the [contract](CONTRACT.md) for ownership, [art bible](ART_BIBLE.md) for surface and light, and [camera source](../src/world/cameras.cpp) for exact poses. World triples are (X,Y,Z) in metres, plan pairs (X,Z). East is +X and north is −Z. All cameras use world up and a 36 × 20.25 mm gate. Images fill 16∶9.

## Eight fixed views

Time zero, zero camera velocity. Each view uses its own numbered lighting preset. Views 1–6 share southeast morning light, 7 has grazing western light, 8 has twilight and practical lamps. The aim point sets direction. Focus is the separate axial distance in the last column. Full vertical field in degrees is 2 atan(10.125 / focal length in mm).

| Shot | Eye | Aim | Lens | Vertical field | Stop | Focus m |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| [1 Landfall](../refs/ref1.png) | (−3,41.4,451) | (−26,−22.5,0) | 32.608 mm | 34.500° | f/8 | 130 |
| [2 Painted eaves](../refs/ref2.png) | (123,88.1,−57) | (96,90.4,−80) | 35.079 mm | 32.200° | f/8 | 39 |
| [3 Market day](../refs/ref3.png) | (−10.85,16.65,81.1) | (−6.6,24.35,31.5) | 21.347 mm | 50.750° | f/11 | 5 |
| [4 Potters’ stair](../refs/ref4.png) | (101.2,23.65,7) | (110,18,39) | 32 mm | 35.115° | f/11 | 6 |
| [5 Before the chorus](../refs/ref5.png) | (−142.3,47.5,−75.6) | (−120.65,34.15,−37) | 27.081 mm | 41.000° | f/11 | 31 |
| [6 Unloading](../refs/ref6.png) | (138,3.17,168.9) | (113,1.84,175.6) | 27.445 mm | 40.500° | f/8 | 10 |
| [7 Last sun](../refs/ref7.png) | (−220.9,74.67,−121.6) | (−49,−17.5,90) | 25.060 mm | 44.000° | f/11 | 42 |
| [8 Lights on the quay](../refs/ref8.png) | (54.45,3.65,243.29) | (14.82,8.65,145) | 28.000 mm | 39.761° | f/8 | 30 |

### Frame checks

Pairs below are projected fractions from left and top. For a point expressed as right, up and forward distances in camera space, use x = 0.5 + f × right / (36 × forward) and y = 0.5 − f × up / (20.25 × forward). Compare the projections for [2, 4 and 6](../out/scratch/director-r2/projection.txt), [3](../out/scratch/director-r5/check.log), [7](../out/scratch/director-r6/ensemble.log), [1](../out/scratch/director-r7/registration.log), [5](../out/scratch/director-r8/registration.log) and [8](../out/scratch/director-r9/final-pre.txt) with the [visible silhouettes](evidence/director.md). The last survey traces each ray against the full geometry, including foreground obstructions.

| View | Where to look | Perspective and priority |
| --- | --- | --- |
| 1 | Mast (.29,.67), waterline (.30,.90), gap edges (.38,.63) and (.75,.61), theatre (.32,.30), north stoa (.54,.35), temple ridge (.68,.09) | Follow the wake up the merchant’s quarter toward the western ramp. Leave room for the upper yard below the mole. The theatre and square are partly hidden behind roofs. |
| 2 | West foot of long side (.08,.71), southeast corner (.54,.82), east roof ornament (.73,.04), altar foot (.84,.91) | The near corner divides the two faces. Count 13 flank and six end columns including shared corners. Keep the top palmette and the altar within the crop. |
| 3 | Left goods (.33,.80), stoa east foot (.78,.69), stair porch (.80,.40), gateway roof (.70,.09), east frieze (.77,.20) | The high gateway overlaps the western temple. The inset curtain reveals the eastern painted band. The stair starts outside the right edge. |
| 4 | Door sill (.14,.84), shelf (.08,.73), donkey feet (.72,.64), sail head (.74,.32) | Looking slightly east of south puts the potter’s workshop in the left foreground. The gap between roofs admits the sail beyond the handler. |
| 5 | Orchestra (.53,.61), roof centre (.65,.31), outer group (.46,.51), leader (.63,.57), island (.71,.12) | Read over the seated spectators into the sunlit orchestra. The stage and the left bank of seats frame the chorus. Keep enough coast above the roof to see the harbour mouth and sailboats. |
| 6 | Near end of hull (.12,.87), yard (.41,.08), tie post (.57,.77), jars (.78,.67), sheds x .76–.81 | At over 200 m and partly hidden by rigging the slips are small. Show the shed mouths square on in the oar shot. |
| 7 | Tower gallery (.24,.78), tower face (.26,.98), return (.78,.78), stage roof (.43,.42), mouth x .55–.67, eastern island (.82,.12) | Follow the lit coping toward the port. Read the pale upper seats and stage over the wall. The theatre rim hides the centre of the orchestra. The nearest tower continues below frame. Keep the olive tips above the island. |
| 8 | Left spar (.04,.15), lifting pair (.27,.58), quay step (.33,.59), upper landing (.79,.18), east temple crest (.93,.11) | Keep the coiled line, jars and painted eye on the near bow. The other bow enters from the right. The gap between them carries several broken light trails to the landing. Leave pink sky behind the spar and blue above the temple. |

## Builder clearances

### Harbour, ships, walls and effects

- At zero seconds the inbound merchant is at (−32,350). Use a 15–18 m square sail on a 15–17 m mast, heading (0.30,−0.954). A velocity of (0.45,0,−1.43) m/s carries it toward (−5,264) after a minute. Keep crew, fittings and stern wake with it. Repeat a narrow ochre edging on flax at this vessel, the furled cargo yard and the dusk boats. This visual rhyme bridges separate working vessels.
- The eastern return deck spans X 112…141 and Z 164…170 at Y 1.5. Reserve X 136…140, Z 168.7…169.8 for the camera. Centre the 18–20 m merchant at (120,176), with furled yard at Y 8, gangplank near X 124, a real tie post at (133,169.6) and the jar rack at (132.5,168.4). Bring its paired handles and plugs up to Y 2.25. Carry the rope below the skyline. Keep workers 10 m or more from the lens. Pull awnings back from the line to the [shed mouths](../refs/sea.md#camera-and-slipway-study).
- The eastbound trireme starts at (−86,210), moving 1.2 m/s. It crosses X −73.04 at 10.8 s. Keep its sweep free of moorings. The opposing camera swings from (−44,7,227) through (−52.0625,7.5,237.875) to (−68,8,245). Preserve the view along the ranks and leave air at both ends of the hull.
- Leave the inner quay open. A freestanding gate at (−10,136) clears 6 m across and 4.5 m overhead. Houses carry the 9 m wide stepped approach on X −10 from Y 1.5 there to Y 15 at Z 82. The pale route connects quay, square and ascent in shot 1.
- At dusk leave the track from (44.4,6.35,240) to (54.45,3.65,243.29) free above the mole. The two [open boats](evidence/ships.md#crew-and-clearances) stay on their lines at (41.16,233.19) and (58.29,229.7). Keep the mast of `ships.left` against the sky and the rail of `ships.right` below the quay. The workers at X −21 pass their load left of the gate, about 121 m away. Let the bright openings and their reflections carry the eye across the water.

### Houses, market, agora and life

- Keep the 4 m potters’ stair clear on X 100…104. The camera occupies X 101.1…101.95, Z 7…8.6, Y 23.18…23.65. Recess the potter’s door into the east wall near (104,10.5). Show a drying board and a cluster of unfired handles around (103.7,22.4,9.9). Match their round lips to those in the cargo rack. Keep the joints and supports visible.
- Hang washing along the east side near Z 16.35. Lead a loaded donkey downhill at Z 24. Leave the ray to (102,13,218.2) clear of lintels, laundry and branches. The stair sail moves from (102,218.2) at (−.036,0,−.204) m/s. Verify that the street end opens to water.
- At Z 76…81, madder cloth on the left covers X −14…−11.5. On the right keep striped fabric at X ≥ −7.4, its inner eave at Y 18.2 and the near upright at X ≥ −7.3, Z ≥ 78.4. From still 3 the ray to (85,95,−80) crosses Y 18.2 at X −8.95, Z 77.91. Allow for the cloth’s full excursion. Low goods may reach X −8.5. Frame the crossing with food and jars at Z 77.5, cart wheel to the right.
- Keep X −11.5…−8.5 open down to Z 69. The lens steps diagonally from (−10.85,16.65,81.1) to (−10.385,16.48,80.539) at frame 648. Keep the cart wheel, baskets and temple visible through this mark. Rise to (−10.215,18.656,79.801) at 719 to put the greeting against pale earth. Leave 10 m to the nearest faces ahead. Continue a walkway diagonally to (30,42), with a way through to the sacred stair at (34,42).
- Three walkers enter the [crossing](CONTRACT.md) near Z 67, followed in depth by a pair at Z 64. On frames 719 and 720 keep the [right palm](../out/scratch/director-r8/hands.log) at (.437903,.526618). Measure 120 mm from the wrist along the fingers. Keep the elbow outside the red mantle, clear of the face and the pale canopy.

### Theatre, terrain, planting, acropolis and temple

- Two spaced rehearsal groups around (−127,34,−45) anchor the close theatre shot. The [twelve marks](evidence/life.md#staging) set the floor height at their feet. Leave room along the stage front from (−138.6,37.4,−36.14) to (−134.65,38.48,−35.57). Watch the eaves above the eastern end of this track. Keep a band of seating behind the raised hands. The second move lifts from (−147,50.6,−81) to (−155,68,−87). Keep its view of the stage corners clear.
- Still 5 looks down the tiers from (−142.3,47.5,−75.6). Leave the view to the outer group near (−120.87,35.4,−42.26) clear. The nearest bench is 1.30 m from the lens in the [assembly](../out/scratch/closing/director_check.log). The [nearest head](../out/scratch/life-r7/measure.txt) within a 0.2 m guard around the frame is 14.875 m away. Keep that space clear of additional spectators.
- Frame the western slope from (−220.9,74.67,−121.6). Preserve sightlines to the gallery at (−187,53,−103.7), its masonry below, the return at (−211,52,−82), the stage behind the curving seat backs and the gap between the moles. The separate reverse at frame 1296 sees over the rim to the floor.
- The olive for still 7 sits on a [stone ledge](../out/scratch/director-r5/ledge.txt) at (−224.29,67.75005,−116.88). Its bough should enter the upper right, leaving the sea at x .88–1, y .20–.42 clear. Test the tip motion and distance from the reverse with [vegetation_spur](../tests/vegetation_spur.cpp). Recheck the root above the actual ledge with the [terrain survey](../tests/terrain.cpp).
- Keep the curve of the upper theatre parapet open from (−129.5,97,−143) through (−132.51,101.2,−145.57). At Z −92.5 the four cypresses at X −128, −119, −111 and −147 have height limits of 7, 7.5, 8.6 and 9 m respectively. Allow for tip motion. Repeat the [sightline test](../tests/sight.cpp) on the assembled city after changes. See the [baseline](../out/scratch/director-r4/sight.txt).
- Observe the [recess and rock cut](../refs/README.md#south-curtain--market-sightline-refinement). From the market to (85,90,−80) the ray passes Y 85.11 at Z −69.25. The inset parapet at Y 85 leaves a narrow window. Keep it free of shrubs and dedications. The gateway eave ends at X 54.5. Keep the procession on the court side of the parapet at Z −71, X 64…87.
- Keep the wild olive at (62.618,69.516,−42.662) below 2.23 m above its bed. The [access test](../out/scratch/vegetation-r4/access.txt) checks every frame from 576 to 719 against the 21 marks at Y 90–95 on the temple. The new growth clears all 3,024 rays. Repeat after alterations to the hillside or overhanging cloth.
- Start at (43,76,−15), looking through the last turns to the porch. Keep the stair cheek, rock beds and gap between columns legible. Reserve X 46.8…49.2 through the door to Z −54. At frame 1068 the eye passes (47.907,86.326,−48.715) with the [traveller](../out/scratch/director-r8/entry.log) at (.464,.577). Let the traveller leave left as the lens turns east and the eye moves to (52,89,−57.2).
- The eastern court camera starts at (84,91,−61), still west of the southeast cornice at (97.55,96.25,−80.45). Keep the painted south face and its eastern return clear as the lens sweeps over the curtain to (104.73,87.81,−67.21) at frame 1200. The eye slows from (105.42,86.45,−70.86) at 1215 toward (105.10,86.10,−71.69) at 1233. Keep the [whole figure and plinth](../out/scratch/director-r10/bc-colour.png) clear through that beat. The altar near (110,−79) carries low coals and a thin smoke thread. Votives at (101,−76) and (110,−84) should separate against the pale steps. The first bowl faces southeast. Preserve its centre at (100.98,86.125,−75.963) and keep the rim clear through (103.46,85.94,−74.30). Avoid a live face in this close shot.

## Score and edit

The [score](../audio/score_map.md) runs at 100 BPM in 4/4. Each beat lasts 18 frames, each bar 72. At 48 kHz there are 1,600 stereo sample frames per video frame. Bar b, beat k starts on frame 72 × (b − 1) + 18 × (k − 1), counting bars and beats from one. The 25 bars fill exactly 1,800 frames and 2,880,000 stereo sample frames. Bar 19 opens on **frame 1296, 43.2 s, audio sample pair 2,073,600**. The [master’s loudest pair](../out/scratch/director-r2/score.txt) is 548 pairs later, within the same frame. All frame intervals below include both ends. Use straight cuts on the marked entrances. The one-beat breath and the last two beats hold only the lens.

| Start bar.beat | Frames | Seconds at start | Lens | Action and cut |
| --- | --- | ---: | --- | --- |
| 1.1 | 0–215 | 0 | 30 mm | Dawn. Descend around the stern from (−35,44,464) to (2,36.65,418). As the lyre rises the sail grows toward the lower left and the wake opens behind it. |
| 4.1 | 216–287 | 7.2 | 27 mm | Morning. Pick up the diagonal stay in the taut berth rope on the drum stroke. Track west and tilt up with the mast, keeping both ends of the yard. |
| 5.1 | 288–359 | 9.6 | 33 mm | Plucked eighths. Swing 24 m west and 18 m south against the rowers. Start looking down the banks from the bow and end nearly broadside with the stern clear. |
| 6.1 | 360–431 | 12.0 | 116.90 mm | Push 0.9 m toward the packed jars. On the clay taps pull focus from 5.70 to 4.65 m. Resolve the plug and binding above the wicker. |
| 7.1 | 432–503 | 14.4 | 100.55 mm | The taps change sides. Match the sealed rim to the open jar on the potter’s board. Focus pulls from 3.84 to 3.71 m as the handles overlap. |
| 8.1 | 504–575 | 16.8 | 32 mm | Widen and step downhill. Carry the eye from the drying board past pale linen to the donkey. Maintain the street meter from the close-up. |
| 9.1 | 576–719 | 19.2 | 22–28 mm | Midday. Match the linen to awning shade. Step 1.30 m forward and 0.64 m east from the baskets. From bar 10, lift the eye 2.18 m and tilt down from the ascent to the raised hand. Let the cart recede to the edge. |
| 11.1 | 720–863 | 24.0 | 33 mm | Cut from the crossing to the chorus against the stone tiers. Track east along the stage front. Both groups answer in 3 + 3 + 2 at frames 720, 747, 774, 792, 819 and 846. |
| 13.1 | 864–1007 | 28.8 | 25 mm | Open to rows, stage and roofs. Rise 17.4 m, easing to rest at 14.4, frame 990. Leave one beat of space. |
| 15.1 | 1008–1151 | 33.6 | 24 mm | Pick up the theatre aisle in the zigzag up the crag. Aim through the dark leaves into the bright court. Level at (48,86.5,−52.2) on 16.1, frame 1080. Focus 12 m at f/11. Sweep east to the end of the painted colonnade. |
| 17.1 | 1152–1259 | 38.4 | 35 mm | Cut closer on the southeast cornice, keeping its slope. Round the columns as the voices rise. Give the full bronze figure a beat centred on 18.1, frame 1224. Move in from 1233 to the hand at 1259. Follow focus from 22.50 to 3.33 m. |
| 18.3 | 1260–1295 | 42.0 | 180 mm | Two ringing notes. Isolate the bronze hand and its bowl against a column. Focus from 3.28 to 3.00 m at f/5.625. The lit rim grows to 53% of the frame width. |
| 19.1 | 1296–1583 | 43.2 | 23.3 mm | Golden reverse on the deep F. The lit rim becomes the theatre parapet from (.308,.429) through (.547,.674) to (.838,.493). Swing west from (−129.5,97,−143) through (−173.562,130.625,−164.625) to (−233,147,−163). The orchestra drops to (.43,.82) as the port opens above. |
| 23.1 | 1584–1655 | 52.8 | 40 mm | Blue hour. Return to the berth, looking up at the furled yard. Hold both ends of the cloth against the sky as the reed returns. |
| 24.1 | 1656–1799 | 55.2 | 28 mm | Pick up the mast and yard on the smaller boat. Slide east and down as the mast passes to the left, opening the water between two bows. Settle into still 8 at 25.3, frame 1764. Lamps continue to break on the water until the cut out. |

### Sampling and review

Use [sampleFilm](../src/cameras.hpp) for both the animatic and the approved full-resolution cut. Supply an integer frame from 0 through 1799. Centre each exposure at frame / 30 seconds. The [film renderer](../src/film.cpp) uses **1/90 s (120°) on frames 1152–1259 inclusive** and **1/60 s (180°) everywhere else**. The shorter exposure separates the bronze wrist from the bowl during the approach. The broader exposure keeps the fast foreground rail soft at the gateway. Keep 1/60 s as the clearance bound throughout. Compare the [shutter study](evidence/director.md#round-12--the-offering-shutter) at source scale.

The sampler evaluates independent cubic Bézier eye and aim tracks and supplies both analytic velocities in metres per second. Hard cuts never blend velocities. At the continuous gateway join the eye moves north at 5.125 m/s with zero vertical speed. The four arcs around the offering share eye and aim velocities at 1200, 1215 and 1233. Keep the [corner, bowl and yard](../out/scratch/director-r9/changed.log) at (.649597,.391106), (.50,.50) and (.45103,.57939) across the cuts at 1152, 1260 and 1656. Their local image scales rise by factors of 3.06, 5.24 and 1.72 respectively. World motion continues during both camera holds.

The market is the only zoom. Keep 22 mm through frame 612, then use 22 + 6t²(3−2t) mm with t = (frame−612)/107 through frame 719. Both ends have zero zoom speed. The lens samples once per frame while the eye and target move through the shutter.

Use dawn 9 at frame 0, harbour morning 6 at 216, shaded lane 4 at 432, noon 10 at 576, gold 7 at 1296 and dusk 8 at 1584. Morning shares one sun. The lane meter applies to both the near clay and the wide stair. Keep light fixed through each shot. The [director’s tests](evidence/director.md) include the two rim cuts at native size, matched clay and colour samples across every move, and clearance and velocity checks over all frames. At the [stills gate](CINEMATIC.md) check the scored low-resolution animatic through the entire edit, especially the clay match at 432, the greeting at 719–720, the doorway at 1066, the corner at 1151–1152 and the reverse at 1296. The 4K film follows approval.
