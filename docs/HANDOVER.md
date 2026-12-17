# The Last Crossing · production handover

Start with the [current status](STATUS.md), [scored animatic and verification](#market-and-offering-in-the-scored-animatic) and [current 4K estimate](#4k-estimate-for-the-current-edit). This file records successive builds in order. Earlier budgets, poses and measurements refer to their respective builds.

The current scope is in [PROMPT](PROMPT.md), [CINEMATIC](CINEMATIC.md) and the [pod instructions](../ops/README.md). The approval package comprises eight 3840 × 2160 stills, an original 48 kHz stereo score, the entire scored low-resolution animatic and the status report. The operator reviews these before the full 4K film. Check `cat ops/balance` for both time and rental limits. Waiting at the gate is excluded from the production clock.

## Integration

| Delivery | Evidence or dependency |
| --- | --- |
| Site and references | [Plan](../refs/README.md), eight independent PNGs and their prompts in [sea](../refs/sea.md), [hill](../refs/hill.md) and [civic](../refs/civic.md). Only the comparisons use these files. |
| Engine | Run all five CTest suites on the pod. The [art bible](ART_BIBLE.md) uses the reference statistics from the C++ analyzer. |
| City | Assemble registered C++ modules per [contract](CONTRACT.md). Start with the terrain cuts and common joinery, roof and cargo libraries. Check each producer's anchors with its consumers. |
| Film | Camera samples in `src/world/cameras.cpp` share 25 four-beat bars at 100 BPM with the [score map](../audio/score_map.md). One frame spans 1,600 stereo sample frames. Check cuts, collisions, motion, payloads and the change to golden light at frame 1,296. |
| Review | Each visible asset family needs identified clay and colour panels, plus an inventory check. Fresh independent judges see only evidence and rubric. Rebuild the weakest subjects, regenerate the evidence and repeat. |

## Timing baseline

An RTX A4500 rendered the synthetic test scene with 1,183,798 unique triangles and 181,384 placements. Three 3840 × 2160 views at 64 samples per pixel and three indirect bounces took 6.401, 7.572 and 7.668 seconds each including PNG output, with 23.093 seconds elapsed on the pod including startup. The 16-sample, two-bounce establishing angle took 1.679 seconds. The measurements are reproducible with `--benchmark --shot 1,2,8 --quality final --spp 64 --bounces 3`.

Use actual city measurements for scheduling. Budget for 1,800 frames, encoding and transfer. Recheck available GPUs and prices before the approved final run. Keep the source, local results and evidence here because pod storage is disposable.

## Integration checks

The 24-hour production clock and the GPU budget are shared by all runs. Check the live balance before scaling up and time representative frames at all five film lighting presets. Include the cost of encoding, scene setup, output and any retries. End each rental when its work has been retrieved.

- Reproduce the original composition with `./build/score build/repeat.wav` on the pod. Two renders matched exactly. `./build/score --check audio/score.wav` measures the delivered 60.000-second stereo PCM24 recording at 48 kHz. See `out/score/measure.txt` for channel correlation, dynamics, peak and timing.
- Review the handle match at 431/432, the market opening at 576, the chorus at 720, the ascent from 1008 through 1151, and the bronze-to-bay cut at 1295/1296. Inspect exposure changes, moving anchors, overlaps, the prow and oar sweeps and the extinguishing daylight in the last two shots.
- The bare coast test at 1152 × 648, 56 samples and three bounces is in `out/scratch/coord-sea-r0`. It isolates the water from ships, structures and planting. Warm speckling over the foreground in 1, evenly spaced wave trains and an overcast horizon in 7 persist at this quality. Check grazing reflections, wave slope filtering and the light source relative to camera direction during look development. Recheck with moving wakes, quay lights and their occluders in place.
- The [second water study](evidence/sea.md) brings the reflected path through the same atmosphere as the primary ray. The [matched terrain views](../out/review/terrain-r2/colour/) use the revised sky reflection. The open water in 1 still measures 65/95/138 against 35/70/106 in the reference. Verify the result with the morning sky and its direct-light direction set for shots 1–6.

### Testing the cut from bronze to water

The [registered 75 mm study](../out/scratch/coord-bowl-r1/context.png) leaves the rim tangent to a dark band of paint. In the [height study](../out/scratch/coord-bowl-r1/bar.png) lowering the eye by 25 cm clears the band. The [long lens trials](../out/scratch/coord-bowl-r1/lens.png) keep the bowl small in the picture until the shoulder and head leave it. In the [closer study](../out/scratch/coord-bowl-r1/lens2.png), lower right, the rim lies against pale stone and spans about 53% of the frame. The mole roots span almost exactly that distance on the following beat. Test the following endpoint at frame 1295 with the completed bronze and the harbour. The [edit](COMPOSITION.md) remains authoritative until that test.

| Eye | Aim | Vertical field | Focus | Aperture radius | Light |
| --- | --- | ---: | ---: | ---: | ---: |
| (103.46,85.94,−74.30) | (100.96,86.095,−75.95) | 6.44° | 3 m | 0.016 m | 10 |

Initially try a small approach along the same diagonal and protect the fingers from an edge tangent. At 1920 × 1080 on the A4500 the earlier 75 mm [test at 8, 24 and 64 samples](../out/scratch/coord-bowl-r1/native.png) took 0.784, 2.131 and 5.591 seconds per frame with three bounces, including PNG. The lower sample counts leave noise in defocused high-contrast edges. Inspect the aperture blur again at the target resolution.

## Independent reviews

No calibration scene receives an asset score. Each round in [LOG](LOG.md) states the minimum, the three weakest subjects, coverage and remaining corrections. Every subject must reach at least four out of five, with the clay verdict as its upper bound.

### Framing the first two views

With the court, temple, stair, both shrines and the sculptures in place, the [first angle trials](../out/scratch/coord-court-r1/court.png) reproduced the roof line but hid the doorway behind stone. The [second trials](../out/scratch/coord-court-r1/approach.png) retain the opening. The lower left trial also holds both standing figures, the altar and nearly the full court. Test it as a candidate for shot 2 from (123,88.1,−57) aimed at (96,90.4,−80) with 32.2° vertical field. Check the olive at (115,84.119,−57) against the west end of the colonnade both here and during the moving shot. The [gateway sequence](../out/scratch/acropolis-r1/secondC/10.png) shows the ascent and clearance at eight points from frames 1008 to 1151.

In the [sea trials](../out/scratch/coord-court-r1/sea.png) the long lens crops too much of the flanks. The lower left trial uses the registered eye (0,36,507), aims slightly west to (−26,−2,0) and takes 23.15° vertically. Evaluate that angle after the sail, walls, moles and the seating of the theatre are visible. Check where the yard crosses the mole tips. The full physical harbour occupies more vertical space in this projection than in the target.

### Six-module port study

The [clay](../out/scratch/coord-tide-r1/clay.png) and [colour](../out/scratch/coord-tide-r1/colour.png) views show the port, vessels and temple together with the terrain, acropolis and sculpture. This interim scene for camera tests had 13,412,891 unique triangles and 421,185 instances. It took 25.819 s to assemble. The A4500 took 1.273, 0.600, 1.924 and 0.938 s respectively for the four 1664 × 936 panels at 18 samples and three indirect bounces with PNG. The panels precede the revised paving, billow and relocation of the stair sail.

The [two preferred projections](../out/scratch/coord-tide-r1/guide.png) preserve the temple roof line and separate the yard from the stone tip. Use these settings for tests in the complete city. The berth test needs another look at the left steering oar and the silhouette of the stern against the other sail. Compare both wake arms and the top clearance of the mast in the dawn move, where the framing changes continuously.

| Study | Eye | Aim | Vertical field |
| --- | --- | --- | ---: |
| 1 | (9,54,509) | (−19.5,−12,0) | 27.4° |
| 6 | (137.7,3.17,168.8) | (113,1.84,174.32) | 39.9° |

The stair sail starts farther south at Z 218.2 and advances about 19 m over the minute. Keep its upper edge visible through the street. See the [quay survey](evidence/harbour.md) and [clearance checks](../out/scratch/ships-r1/clearance.txt) for contacts. The second yard study in [clay](../out/scratch/ships-r1/midway-clay.png) and [colour](../out/scratch/ships-r1/midway-colour.png) restores the cropped afterpost from (138,3.17,168.9) toward (113,1.84,175.6) with 40.5° vertical field. Test that position with the stevedores.

### Four 4K probes with the oared craft

The [clay](../out/scratch/coord-row/clay.png) and [reduced colour images](../out/scratch/coord-row/colour.png) add the ship sheds in use and the eastbound trireme. This [interim world](../out/scratch/coord-row/labels.tsv) includes terrain, acropolis, temple, sculpture, harbour, ships and galleys. It contains 16,841 meshes, 14,689,861 unique triangles and 429,571 instances. It built in 26.73 s, loaded from 1.4 GB of cache in 0.71–0.75 s, with no lamps yet. The clay pass used 1600 × 900 at six samples and −0.8 EV. The colour pass used 3840 × 2160 at 24 samples, default exposure, three indirect bounces and seed 42. Times include PNG encoding on the A4500, with other inspections sharing the pod.

| Panel | Frame or camera | Seconds |
| --- | --- | ---: |
| 1 | Sea study at (9,54,509), as above | 7.757 |
| 2 | Berth at (138,3.17,168.9), aimed at (113,1.84,175.6), 40.5° | 8.743 |
| 3 | Film frame 324, centred on 10.8 s | 13.166 |
| 4 | Registered shot 8 at zero seconds | 6.047 |

At that mean, 1,800 frames would occupy one A4500 for about 4 h 28 min before encoding the film. Recalculate on the completed city, including vegetation, secondary lighting, smoke, higher sampling and scene updates. Check the native [oar bank](../out/scratch/coord-row/blades.png) for shoulder, belt and thigh transitions and the [rigging](../out/scratch/coord-row/rig.png) for a small seizing displaced above the mooring line. The stair sail now travels (−0.036,0,−0.204) m/s to avoid the closing yard composition.

The shipbuilder corrected the [mooring ties](../out/scratch/ships-r1/bow-test.png) on all 22 shore lines and raised the fishing boat soles. The [fleet survey](evidence/ships.md) also identifies two framing tests. Tilt enough at the end of the cargo move to preserve the upper yard at frame 287. Separate the nearer and farther trading sails from frames 504 to 575 once both edges of the street are in place. The [earlier cloth sample](../out/scratch/sky-r2/before-cloth.png) and [transmitted light sample](../out/scratch/sky-r2/layer-cloth.png) show the effect of crossing one exit face of a thin surface. In the lower right panel the rigging throws shadows through the sail. The upper right panel shows the same effect from the street.

### Northwest wall and hillside reverse

The [first set](../out/scratch/coord-gold/colour.png) shows that the rock immediately in front of the original shot 7 eye hides the corner tower, and little sky remains above the island. The narrower angles lose the lower wall. The [lower eye trials](../out/scratch/coord-gold/select-clay.png) confirm the limit imposed by the crest. The bottom two probes lie inside rock. The final trials, in [clay](../out/scratch/coord-gold/finalists-clay.png) and [colour](../out/scratch/coord-gold/finalists-colour.png), retain the foreground return, the whole theatre site and more of the view to sea.

Try panel 3 from **(−262,126.5,−166) towards (−139,25,68), 52° vertical** with the occupied theatre and adjacent houses. Panel 4 moves the eye to (−262,128.8,−168), aim (−139,26,68) at the same angle for more foreground clearance. Frame the upper right corner with a near bough from a western olive rooted on the terrace. Keep the diagonal from the corner tower to the water open. The first option places the theatre floor at roughly (0.31,0.64) and the tower at (0.47,0.78). The opening between moles remains just left of centre. The [interim scene](../out/scratch/coord-gold/labels.tsv) contains 15,539,389 unique triangles and 492,541 instances with the first wall build. These studies use seed 42, three bounces, 1440 × 810, six samples at −0.9 EV in clay and 18 samples at nominal exposure in colour.

### First combined precincts

[Clay](../out/scratch/coord-civic/clay.png) and [colour](../out/scratch/coord-civic/colour.png) show 1 and 2, 3 and 5, then 7 and 8, using the preferred camera studies for 1, 2 and 7. The [inventory](../out/scratch/coord-civic/labels.tsv) includes the first assembly with the theatre, the civic buildings, the walls and the fleet. These trials used 1760 × 990, six samples at −0.85 EV for clay and 20 samples for colour, three bounces. The ten-module scene built in 29.09 s with 18,621,579 triangles and 562,344 placements. It loaded in 0.84–0.96 s. The colour stills took 1.18–1.80 s each including PNG.

The market [window onto the frieze](../out/scratch/coord-civic/window.png) is narrow. [Changing the eye and lens](../out/scratch/coord-civic/square-colour.png) buys little extra temple, loses the shade stalls or clips the gateway. Keep the registered view through the two stalls. Test whether recessing the centre of the summit wall a little farther north can reveal the upper column shafts, maintaining a safe platform for the temple, two offerings and the bowl camera. Verify the rock and the stair at the same time before changing the plan. A distinct ledge cuts across the background of the dusk view at the theatre and beneath the square. Check it again after the town is populated.

### From the seating to the ships

The first six studies in [clay](../out/scratch/coord-civic/theatre-clay.png) and [colour](../out/scratch/coord-civic/theatre-colour.png) use the ten-module scene above. The registered shot is upper left. Longer lenses bring the roof to the right edge, cropping the passage. In the second [neutral](../out/scratch/coord-civic/second-clay.png) and [colour](../out/scratch/coord-civic/second-colour.png) set, panel 3 uses **(−141,48,−75.5) towards (−121,35.5,−41), 41.5° vertical**. Both passages remain legible and the stage occupies 56% of the width. Try this with the chorus at rehearsal and the homes behind. Panel 1, from (−144,50.4,−82) towards (−119.4,36.85,−44), 40°, has a deeper foreground. Both sets use 1360 × 765, three bounces, six samples at −0.85 EV for clay, 16 at default exposure for colour. Repeat with the revised bed under the side walls.

Bench tops are pink and mottled across the seating, the door leaves merge into deep shade, and tile covers are much redder than the target. Preserve the distinction between the shaded stage house and the sunlit overhead beam. [Measurements](evidence/theatre.md#context) of the isolated angle include the empty hillside. Check the coloured shadows and local contrast again with the town and moving performers.

### With the first 261 houses

This [eleven-module survey](../out/scratch/coord-homes-r1/labels.tsv) adds the first terraces and the market approach. The houses, walls, court and waterfront remain under review. The strip for the potters to the east of the broad stair is still empty. The A4500 built 21,037 meshes, 20,480,249 unique triangles and 930,402 instances in 32.737 s. Reload took 0.91–0.98 s. [Sheet A clay](../out/scratch/coord-homes-r1/clay-a.png) and [colour](../out/scratch/coord-homes-r1/colour-a.png) show 1, 3, 5, 7. [Sheet B clay](../out/scratch/coord-homes-r1/clay-b.png) and [colour](../out/scratch/coord-homes-r1/colour-b.png) show 2, 4, 6, 8. These use the earlier landfall study at Z = 509, the higher eye on the court, the lower rows of seating, the oblique afterpost study and the northwest corner tower at 52°. The other three positions are the registered stills. [Colour statistics](../out/scratch/coord-homes-r1/stats.txt) are for 1760 × 990 at 20 samples and three bounces. Clay uses six samples and −0.85 EV. Including PNG, colour takes 0.929–1.972 s.

The next [clay](../out/scratch/coord-homes-r1/bay-clay.png) and [colour](../out/scratch/coord-homes-r1/bay-colour.png) trials move lower and closer to separate the temple from the ridge. The sail merges with the left mole in five views. In the [wider study](../out/scratch/coord-homes-r1/still-clay.png) in [colour](../out/scratch/coord-homes-r1/still-colour.png), use the **second panel from (12,46,466) towards (−42,−29,0) at 32.7° vertical**. It fits the merchant ship, a length of wake, both arms of the port, the theatre and the temple. Check the crest behind the roof where two shapes meet, the length of the shadow from the crag, and the open water in front of the sheds. Both surveys use 1440 × 810, five samples at −0.85 EV in clay, 16 in colour, three bounces.

Try moving the morning sun farther south. The front of the crag, the portico on the stage and much of the potters' stair fall into purple shade. Check the colour of the paving, the lit flank of the temple, the backlit sail and the screen of merchants' awnings together. Preserve the shared daylight and intentional areas of shade. The [first test of the workshop](../out/scratch/potters-r1/testc.png) includes shot 4, frames 432 and 575. Maintain the line of sight through to the two sails as planting, laundry and animals go in.

### Street connections

The [twelve-module inspection](../out/scratch/coord-pass/labels.tsv) includes the potters’ strip, an early assembly of sixteen households. Read the [clay](../out/scratch/coord-pass/clay.png) and [colour](../out/scratch/coord-pass/colour.png) rows from left to right.

| Row | Left | Centre | Right |
| ---: | --- | --- | --- |
| 1 | West gate looking east | East gate looking west | Harbour gate looking uphill |
| 2 | Rise towards market | Threshold from market | Sacred way from the east exit of market |
| 3 | Crossing towards the east | Crossing towards the west | North entrance to potters’ stair |
| 4 | Potters’ stair from quay | East flank of ship sheds | West flank of ship sheds |

The three portal openings lead onto unobstructed routes. Inspect the first risers on both landward routes for cart access, the sharp material boundary on the threshold, and the broad strips of bare slope either side of the ship sheds and below the potters’ street. Use these strips for paths, yard traffic, trees and dry scrub at the edges. Preserve clear passage for the ships and access to all ground-floor doors. These test views used 1152 × 648, three bounces, six samples at −0.6 EV in clay and 18 at default exposure in colour.

### Sun angle and street shadow

The same early twelve-module cache as the gate inspection gives six views, numbered in order, at [clay](../out/scratch/coord-pass/sun-clay.png), [dawn](../out/scratch/coord-pass/sun-dawn.png), [morning](../out/scratch/coord-pass/sun-early.png) and [noon](../out/scratch/coord-pass/sun-noon.png). Morning uses the wider landfall study and all preferred angles from the eleven-module sheet. The unmodified street view at 4 already includes the workshop, before laundry, planting or life. The earlier square is open. Each test is 1216 × 684, seed 42, three bounces at 20 samples in colour or six samples at −0.6 EV in clay.

| Shot | [Target](ART_BIBLE.md) mean luma | [Dawn](../out/scratch/coord-pass/sun-dawn.txt) | [Morning](../out/scratch/coord-pass/sun-early.txt) | [Noon](../out/scratch/coord-pass/sun-noon.txt) |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 100.28 | 101.24 | 93.73 | 100.98 |
| 2 | 134.91 | 157.41 | 149.19 | 146.37 |
| 3 | 119.44 | 130.88 | 130.08 | 143.13 |
| 4 | 119.07 | 73.60 | 87.28 | 98.64 |
| 5 | 134.93 | 119.02 | 132.42 | 145.71 |
| 6 | 128.78 | 130.81 | 125.30 | 118.98 |

In 4, median luma rises from 66 to 78 between morning and noon while the target is 117. The narrow workshop and entrance still need considerably more reflected light. The noon angle lights much of the stair but costs too much shadow detail on the ship in 6. Keep dawn for the opening of the film. For shared morning, try an intermediate southeast azimuth and elevation. Keep a distinct ground bounce in the street and preserve the direction of shadows through the change to noon.

### Thirteen modules and the cut from cargo to clay

The [first thirteen modules](../out/scratch/coord-city-a/labels.tsv) include the fitted cart, market and workshop. This scene predates the last small changes to two housing liners. See [clay A](../out/scratch/coord-city-a/clay-a.png) and [colour A](../out/scratch/coord-city-a/colour-a.png) for 1, 3, 5 and 7, [clay B](../out/scratch/coord-city-a/clay-b.png) and [colour B](../out/scratch/coord-city-a/colour-b.png) for 2, 4, 6 and 8. The views use the same preferred angles and settings as the eleven-module studies with the wider landfall substitution. [Timing](../out/scratch/coord-thirteen.log) includes a 35.943 s build of 23,608 meshes, 23,872,119 unique triangles and 1,044,225 placements. There are no lights yet. The A4500 took 1.292–2.340 s per colour panel including PNG. Check [statistics](../out/scratch/coord-city-a/stats.txt) again with trees.

[Clay film samples](../out/scratch/coord-city-a/clay-cut.png) and [colour](../out/scratch/coord-city-a/colour-cut.png) are 1248 × 702, six samples at −0.85 EV and 20 at default, three bounces. Read across from frame 431 to 432, 503, 504, 575, 576, 612, 648 and 719. At the first cut each group of vessels is recognisable. The dominant rim in the workshop is higher and less distinct than the stopped transport jar. The direction of travel turns back to the street at 504. Both sails remain visible. The market canopy leaves the frame quickly, so make sure there is plenty of movement at the stalls and the crossing by frame 612. The [clearance report](../out/scratch/market-r1/checks.txt) includes every frame centre of this move.

The [first match studies](../out/scratch/coord-city-a/match-clay.png) and [colour](../out/scratch/coord-city-a/match-colour.png) compare three pairs at 431 and 432. In the refined [rim studies](../out/scratch/coord-city-a/rim-clay.png) and [colour](../out/scratch/coord-city-a/rim-colour.png), use the **top pair**. The front jar mouths align within about 1% of the width and 2% of the height. The upper row gives room for the eye to see the change from plaited crate to drying board. The bottom row sacrifices the board. Maintain a small amount of motion and check focus at both ends of each move. A moving focus distance may help.

| Frame | Eye | Aim | Vertical field | Focus | Aperture radius |
| ---: | --- | --- | ---: | ---: | ---: |
| 431 | (136.8064,2.5316,169.65) | (132.51,2.13,168.37) | 9.9° | 4.65 m | 8.93 mm |
| 432 | (101.1,23.5,7) | (103.588,22.405,9.995) | 11.5° | 3.84 m | 7.03 mm |

The studies used 1152 × 648, three bounces, six samples at −0.6 EV for clay and 24 samples for colour. See the [camera inventory](../out/scratch/coord-city-a/views.tsv) for baseline framing and [sampleFilm](../src/world/cameras.cpp) for the centre velocities of the original moves. Keep wood and clay distinct in the shaded doorway.

### Fourteen modules and the cost of the olive groves

The [timing log](../out/scratch/coord-trees/trace.log) covers four probes after adding 3.19 million unique triangles and 275 thousand placements for the first trees. The integrated cache contains 23,735 meshes, 27,065,591 triangles and 1,319,117 instances. No lamps yet. It takes 1.29–1.42 s to read, another 0.58–0.67 s to index the timber grain and about 0.5 s more for uploads and setup. Pay these once per sequence. Use `build/vegetation-r1/scene.bin` with the snapshot `build/coord-trees/render` on dev. The snapshot predates the second sea, plaster and clay changes and the last refinements to the branches.

[Clay](../out/scratch/coord-trees/clay.png) uses 1920 × 1080 at six samples, −0.85 EV. [Colour](../out/scratch/coord-trees/colour.png) uses 3840 × 2160 at 32 samples, default exposure. The views use seed 42, three indirect bounces, 1/60 s at time zero, the same camera overrides as in the thirteen-module assembly and the registered still for 4. These RTX A4500 times include PNG and may include competition with other jobs. Compare the [statistics](../out/scratch/coord-trees/stats.txt) and the native crops in this order.

| View | Seconds | Mean luma | Median | Next check |
| --- | ---: | ---: | ---: | --- |
| [1](../out/scratch/coord-trees/spur.png) | 30.834 | 89.77 | 79 | The lower stair leads to an over-regular pattern of vertical ribs. Vary the upper bearings. The rock needs ledges, beds and crevice plants. Preserve the opening onto the bay and break up the repeated two-storey frontage and parallel ridge lines. |
| [4](../out/scratch/coord-trees/olive.png) | 16.125 | 85.52 | 64 | Light the interior and pale jars by bounce from the street. The shutter is clear. The tree needs to extend to the right above the line. Check the wall repairs at full resolution. |
| [6](../out/scratch/coord-trees/gables.png) | 23.188 | 125.41 | 133 | The gables lie behind other sails and posts. Keep short gaps into the bays through the traffic on the quay. Populate the bare shore above the mole. Examine the undersides of stones on the western hill. |
| [7](../out/scratch/coord-trees/tower.png) | 66.809 | 102.43 | 99 | Roof patterns repeat behind the wall. Preserve the low sun on the front face. Keep a bright sea beyond the bough. Check the sharp triangular creases in the near rocks and the edges of the area behind the theatre. |

Allow for a fresh assessment of all fifteen moves at their intended times with movement, cloth, water, lamps and smoke enabled. Time these on a dedicated candidate GPU before estimating the full cut. A 30 s average would imply 15 GPU-hours on this A4500. Plan for separate shot ranges to run on several faster devices and retrieve an encoded, verified sequence for each range. Reserve startup, checking and assembly time. Only run the final cut after approval.

### At the last pickup and the reverse

On the last half of bar 18 the close bronze can carry the cut to bar 19. The first three studies in [clay](../out/scratch/coord-rims/clay.png) and [colour](../out/scratch/coord-rims/colour.png) vary the distance and angle onto the harbour. Keep the broader view in the top row. It leaves the tilted golden roofs low in frame and admits the lower seats on the right. The second row loses the temple court. The third keeps more sky but the rim ends too soon.

Use the **upper pair** in the [aligned clay](../out/scratch/coord-aligned/clay.png) and [colour](../out/scratch/coord-aligned/colour.png) study. The left rim sits above the first shoulder of the mole, the right nearly reaches the bend in the other arm. The arm holding the bowl becomes the cliff edge. On the next frame the boats gain movement against a bright sea. A few fingers, folds and details on the cliff still need refinement. Give the camera time to find the theatre in the lower corner as the bar unfolds.

| Frame | Eye | Aim | Vertical field | Focus | Aperture radius |
| ---: | --- | --- | ---: | ---: | ---: |
| 1295 | (103.46,85.94,−74.30) | (100.98,86.125,−75.963) | 6.44° | 3 m | 16 mm |
| 1296 | (−105,134,−160) | (−20,44,60) | 45.75° | 100 m | 1.045 mm |

The probes used the later fourteen-module cache with 1,320,168 placements. Time = frame / 30, centred 1/60 s, seed 42, lighting 10 then 7, three indirect bounces. The first studies are 1120 × 630 at five samples in clay and 20 in colour. The aligned trials are 1408 × 792 at eight and 32 respectively. Clay compensation is −0.65 EV. The upper pair uses zero camera velocity. Repeat with the moving lens and focus. Use enough samples or a smaller stop on the hand to control noise in the defocused columns.

Before the close-up, use the [moving olive study](../out/scratch/vegetation-r1/colour/summit.png) to keep the three upright shoots off the frieze as the view turns past the painted gable. At frame 1296 the camera looks from above the city. The olive branch in the upper right of still 7 is over 150 m west of this eye. Preserve the match to the bowl on this cut. The framing branch belongs in the hillside still.

### CUDA 12.8 and a dedicated GPU

The [build log](../out/scratch/timing/build.log) records the first 16-module check on a dedicated GeForce RTX 4090. All three CTest suites passed. The scene built in 42.517 s after compilation with `-DCMAKE_CUDA_ARCHITECTURES=89`. Query the GPU on each pod. Three RTX 5090 attempts on ALL failed to expose a connection in the six minutes allowed for each. The scripts removed those rentals. A 4090 on SECURE started on the first attempt at $0.89/h and was terminated after retrieval. Stock and prices change.

The [inventory](../out/scratch/timing/labels.tsv) has 23,904 meshes, 31,140,893 unique triangles, 1,325,480 placements, 279 people outside the oar banks and no lamps. This trial includes the trees, first pack animals and first crowd pass. Understory, drying linen, banners, smoke and lights were absent. The early revision of the figures lacked the last grip and cloth corrections. These are individual camera and performance checks. See the [cameras](../out/scratch/timing/views.tsv), [results](../out/scratch/timing/results.log) and [colour measurements](../out/scratch/timing/stats.txt).

Read across and then down through [clay A](../out/scratch/timing/clay-a.png) and [B](../out/scratch/timing/clay-b.png) at 1280 × 720, eight samples and −0.7 EV. [Colour A](../out/scratch/timing/colour-a.png) and [B](../out/scratch/timing/colour-b.png) come from 3840 × 2160 frames at 32 samples and default exposure. Both use three indirect bounces, seed 42, denoising, the stated frame / 30 and centred 1/60 s exposure. The time includes output and excludes cache reload and scene upload, which should be shared across all frames of a run.

| Panel | Frame | Trial lens or subject | Seconds | Frames represented |
| --- | ---: | --- | ---: | ---: |
| A1 | 108 | Dawn, animals-f108 | 8.182 | 216 |
| A2 | 252 | Preferred berth still | 4.211 | 72 |
| A3 | 306 | Release, [detail](../out/scratch/timing/oars.png) | 7.275 | 72 |
| A4 | 431 | Matched stopper | 5.719 | 72 |
| A5 | 432 | Matched bare jar | 4.107 | 72 |
| A6 | 540 | [Lane](../out/scratch/timing/lane.png) | 4.421 | 72 |
| A7 | 648 | Market pan | 5.657 | 144 |
| A8 | 792 | [Chorus](../out/scratch/timing/chorus.png) | 6.010 | 144 |
| B1 | 936 | Rising above the steps | 6.953 | 144 |
| B2 | 1068 | Approach to gate lintel | 3.928 | 144 |
| B3 | 1206 | Painted gable | 6.681 | 108 |
| B4 | 1295 | Aligned macro | 5.155 | 36 |
| B5 | 1296 | Aligned reverse | 5.363 | 144 |
| B6 | 1512 | Late reverse | 5.504 | 144 |
| B7 | 1620 | Yard, eye (137.6,3.15,169.5), aim (120,8,176), 23.82°, focus 18 m and 6 mm lens radius | 1.463 | 72 |
| B8 | 1764 | [Final harbour](../out/scratch/timing/dusk.png) | 4.662 | 144 |

The frame count weighting gives 10,115.64 seconds, or 2.81 GPU-hours and $2.50 for the current rendering work. Exclude rental startup, motion updates between frames, quality changes and the encoder from this early comparison. Repeat with all modules and the sequence renderer. Plan to divide ranges by measured duration. Allow time to change providers if a GPU fails to start.

The shoulder of the vessel overlaps the left arm in A1. Lift the dawn eye to see more open water behind it. The jar shapes hold through A4–5, but not the brightness. In A7 the parapets consume most of the temple view. Keep a little more height in the moving angle, carry people through the empty centre and group the walkers towards the chorus cut. Check the leading edge of the furled yard at B7, the sunset shadows behind the other ship at B8 and the colour of light on the columns at B3.

### Eighteen assembled modules

This check brings the actors, their props, the two donkeys, the verge, crops and washing into the same world as the architecture. Fire, lighting fixtures and smoke are still pending. The [inventory](../out/scratch/coord-city-b/labels.tsv) comes from the first `build/cloth-r1/scene.bin`, since retired. There were 25,017 meshes, 34,082,966 unique triangles and 1,561,815 instances. This precedes the ring, hem and plot 175 corrections. The snapshot `build/coord-city-b/render` also predates the effects changes. The [camera file](../out/scratch/coord-city-b/views.tsv) lists the registered poses. The eight stills here use the overrides in the thirteen-module check with the preferred 7. Original poses for 3, 4 and 8.

Compare [clay A](../out/scratch/coord-city-b/clay-a.png), [clay B](../out/scratch/coord-city-b/clay-b.png), [colour A](../out/scratch/coord-city-b/colour-a.png) and [colour B](../out/scratch/coord-city-b/colour-b.png). Read across and down, odds then evens. All 1792 × 1008, seed 42, time zero, 1/60 s, three indirect bounces, six samples in clay at −0.85 EV, 20 in colour at 0 EV. [Measurements](../out/scratch/coord-city-b/stats.txt) give display luma in 8-bit units. The reference is first in each comparison and pair of numbers. [Timings](../out/scratch/coord-city-b/test.log) are from a shared RTX A4500.

| Pair | Mean | Median | Integration finding |
| --- | ---: | ---: | --- |
| [1](../out/scratch/coord-city-b/colour-1.png) | 100 / 90 | 91 / 79 | Similar mast height. Pale reef and quay strips barely break at the posts. A very long run of same-height houses follows the left wall. Carry patches of silver foliage and plaster down the hill to the apron. |
| [2](../out/scratch/coord-city-b/colour-2.png) | 135 / 141 | 148 / 157 | All columns, doorway, statues and altar in frame. The cella wall is cool red in shade. Aim for deeper recesses under the eaves and warmer reflected light on the flute edges. |
| [3](../out/scratch/coord-city-b/colour-3.png) | 119 / 97 | 118 / 88 | The groups now meet in the central opening. Large dark shadow over the cart. The high stair overwhelms the [frieze](../out/scratch/coord-city-b/colour-ascent.png). Test a setback leaving a walk behind it at Z = −71. |
| [4](../out/scratch/coord-city-b/colour-4.png) | 119 / 83 | 117 / 62 | Near sail above handler and donkey, second sail to its left, laundry clear. The wheel, door frame, jugs, upper branch, donkey and paving all lose texture in shade. Recover reflected light throughout this lane, including the approach to the jar cut. |
| [5](../out/scratch/coord-city-b/colour-5.png) | 135 / 129 | 144 / 148 | Both groups and spectators are legible. Repeated horizontal cuts across the seats and an unbroken line of saturated tile need wear and sun bleaching. Lift the stage side in shadow, vary heights and spacing of the spires. |
| [6](../out/scratch/coord-city-b/colour-6.png) | 129 / 128 | 140 / 141 | Good match in brightness. A little more of the waterfront should break the sea line and bare apron behind the carriers. Add cargo behind the jar rack. Hull and plank details disappear in the darkest shade. |
| [7](../out/scratch/coord-city-b/colour-7.png) | 112 / 103 | 104 / 101 | The corner tower and olive frame the theatre, but little building detail breaks the long roof ridges. Keep open pockets in the dry grass and bring light to the right of the water. |
| [8](../out/scratch/coord-city-b/colour-8.png) | 74 / 69 | 67 / 55 | Clear reach through the boats. Let the lights pick out the workers and a path up from the quay. Check dusk reflections, especially the broken bands below the three central posts. |

For the market sightline trial preserve the walking loop of four figures between X = 64 and 87 on Z = −71, which runs independently of the approach path. Keep both groups on the temple side of the parapet and check the moving camera at the bronze. A single physically consistent morning sun and shadow treatment should also be judged in the lane, theatre and temple court before deciding the shade exposure.

### Street exposure and indirect depth

Compare [market](../out/scratch/coord-bounce/light-3.png) and [lane](../out/scratch/coord-bounce/light-4.png) at 1248 × 702, 26 samples per pixel, seed 42, centred 1/60 s at time zero, from the same eighteen-module cache. The [market measurements](../out/scratch/coord-bounce/stats-3.txt) and [lane measurements](../out/scratch/coord-bounce/stats-4.txt) start with the reference, followed by these panels in reading order.

| Panel | Light | Indirect bounces | Compensation | Mean / median luma 3 | Mean / median luma 4 |
| --- | --- | ---: | ---: | ---: | ---: |
| Reference | | | | 119 / 118 | 119 / 117 |
| 1 | Morning | 3 | 0 | 97 / 88 | 83 / 63 |
| 2 | Morning | 7 | 0 | 97 / 89 | 83 / 63 |
| 3 | Morning | 7 | +0.85 | 126 / 125 | 107 / 91 |
| 4 | Noon | 7 | 0 | 111 / 123 | 93 / 71 |
| 5 | Noon | 7 | +0.85 | 140 / 162 | 118 / 103 |
| 6 | Noon | 7 | +1.45 | 160 / 189 | 136 / 131 |

The extra four bounces buy less than a quarter of a display level in either mean. Stay at three. The last two exposures bring out the handler and the weight of the load. The sunlit road is too bright and the interior still lacks reflected light. Use an earlier sun, a gentler toe on the shaded lime and a longer shoulder for the far street and awnings. Meter for the different light levels in the lane and square. Hold the same meter setting on the jar and wider angle within each location, using the same sun for morning in the whole town. Set any changes between locations at the cuts. Check the two jar rims again at frames 431 and 432.

### First look through the edit

The [film driver](evidence/film.md) sampled the first, middle and last frame of each of the 15 shots against the [revised cloth assembly](../out/scratch/cloth-r1/labels.tsv), including corrections to the attachments and a [cleared court](../out/scratch/cloth-r1/verify.png). That cache, `build/cloth-r1/revision.bin`, has 24,935 meshes, 34,200,878 unique triangles, 1,554,908 instances and no lamps or smoke. These probes use the original camera paths, before the two close lens changes. Use 1024 × 576, centred 1/60 s exposure, seed 42, three indirect bounces, six samples at −0.75 EV in clay and 16 samples at 0 EV in colour. Read each row in time order. See the [clay timing](../out/scratch/coord-cuts/clay.log), [colour timing](../out/scratch/coord-cuts/colour.log) and [statistics](../out/scratch/coord-cuts/stats.txt). Recheck the two cut points at full resolution as individual frames.

| Sheet and row | Frames | Mean luma | Direction |
| --- | --- | --- | --- |
| [1 clay](../out/scratch/coord-cuts/clay-1.png) · [colour](../out/scratch/coord-cuts/colour-1.png), 1 | 0, 108, 215 | 121, 115, 109 | The yard cuts the quay throughout the move. Bring the eye up and around the stern. Keep some sea visible behind the sail. |
| 1.2 | 216, 252, 287 | 134, 130, 125 | Tilt up before losing the right side of the yard. Keep the weight of the porter and the change of direction. |
| 1.3 | 288, 324, 359 | 75, 74, 72 | The banks are suddenly dark. Show the faces of the oar blades moving through white water against a brighter background. Keep the shed mouths at left. |
| 1.4 | 360, 396, 431 | 124, 124, 123 | Align the stopper using the closer lens in the rim study. Enter close enough for the change to take only 72 frames. |
| 1.5 | 432, 468, 503 | 48, 48, 48 | Very large exposure step. Aim at the bare lip. Slide past it to disclose the craft and the street. |
| [2 clay](../out/scratch/coord-cuts/clay-2.png) · [colour](../out/scratch/coord-cuts/colour-2.png), 1 | 504, 540, 575 | 83, 88, 92 | Keep the animal and cloth separated. Allow a little movement of the olive over this slice of sky. |
| 2.2 | 576, 648, 719 | 111, 142, 145 | Hold the high view a little longer. Find the crossing figures earlier and carry one group to the chorus downbeat. |
| 2.3 | 720, 792, 863 | 132, 136, 142 | Bring up the feet and hands through staggered gestures and clear the overlap in the far group. |
| 2.4 | 864, 936, 1007 | 153, 133, 125 | The aisle slopes down right. Follow the change in direction into the switchbacks. |
| 2.5 | 1008, 1080, 1151 | 119, 120, 132 | Gateway passage works. Keep the pillars moving against the distant colonnade. |
| [3 clay](../out/scratch/coord-cuts/clay-3.png) · [colour](../out/scratch/coord-cuts/colour-3.png), 1 | 1152, 1206, 1259 | 123, 118, 110 | Move further into the court to get out from behind the three stems. Reveal the bronze and hold it long enough to find its hand. |
| 3.2 | 1260, 1278, 1295 | 141, 143, 146 | Use the 180 mm end of the aligned study. Let the bowl fill the middle half of the picture. |
| 3.3 | 1296, 1440, 1583 | 119, 127, 132 | Match the bowl, then give the harbour time to open. Try a greater change in angle over four bars. |
| 3.4 | 1584, 1620, 1655 | 125, 125, 124 | Vivid sky behind a held curve of linen. Protect its right end to the cut. |
| 3.5 | 1656, 1728, 1799 | 69, 69, 69 | Let the lights replace the highlights in the sky. Leave the sea moving under the camera hold. |

### Market sightline and the processional walk

The [clay check](../out/scratch/coord-inset/clay.png) and [colour check](../out/scratch/coord-inset/colour.png) use a 14° vertical field from the market eye to (85,90,−80), focused at 200 m. First row left uses the cloth revision cache at the old inset of 15 m. Right shows the deeper inset of 21.25 m. A little more than three column tops now appear under the painted band. Compare the corresponding crops of the ordinary 22 mm market view [before](../out/scratch/coord-city-b/colour-ascent.png) and [after](../out/scratch/coord-inset/colour-ascent.png). The gateway and the top transverse stair still dominate this section.

The bottom panels check the new apron and processional walk from (76,105,−36) toward (77,82,−70), field 39°, and (98,85.67,−71.4) toward (73,85.13,−71), field 50°. The [trial](../out/scratch/coord-inset/labels.tsv) uses terrain, acropolis, temple, sculpture, agora, market and life. It includes 115 people. Unbuilt areas are outside the test. All panels use seed 42, time zero, centred 1/60 s, three indirect bounces, seven samples at −0.85 EV in clay and 18 at 0 EV in colour. The four views use 1824 × 1026. The crop uses 682 × 490 at (1110,0) of 1792 × 1008.

The [support check](../tests/terrain.cpp) measured the approach and the court at 125 mm intervals, including the floor under the moving procession. The ray to Y = 90 clears both the rock and the finished parapet. Keep the section as built, check it again in the complete assembly and leave the rest of the sacred way in place.

### The east mole at blue hour

The first study shows both spars in [panel 1](../out/scratch/coord-night/colour.png). The tips of the bows fall at 30% and 70% of the width. The [second study](../out/scratch/coord-night-b/colour.png) opens a wider passage and increases the scale of the waterfront. Both use 35,523,052 triangles and 84 lamps. For a third study compare the [clay](../out/scratch/coord-night-c/clay.png), [colour](../out/scratch/coord-night-c/colour.png) and [measurements](../out/scratch/coord-night-c/stats.txt). The second cache has 35,838,874 triangles, 1,585,549 placements and a new face to the zigzag stair. All panels use the lighting and focus of shot 8, at time zero, 1280 × 720, centred 1/60 s shutter, seed 42, three indirect bounces, 6 samples at −0.72 EV for clay and 17 at 0 EV in colour.

| Third study | Eye | Aim | Vertical field |
| --- | --- | --- | ---: |
| 1 | (53.3,3.35,242.6) | (14,6,145) | 41.5° |
| **2** | **(54.1,3.50,242.3)** | **(11,6.35,145)** | **41°** |
| 3 | (54.2,3.43,242.5) | (14,7,145) | 40.5° |
| 4 | (54.72,3.68,243) | (12,7,145) | 43° |
| 5 | (52,3.55,243) | (10,7,145) | 44.5° |
| 6 | (53.6,3.65,242.45) | (14,5.85,145) | 39° |

Use panel 2 for the next pass at still 8 and the held shot at the end of the film. The two stems fall at 20% and 77%, the quay at 58% of the height. Move the left boat on its moorings to bring back the mast visible on the left of panel 5. Try centring it at (42,0,232.6), turning to E − 0.34 rad so the bow still comes towards the mole. Watch the new lead angles at the two bitts and clear them throughout the camera move. Bring out the weight of the net and individual timbers, including the coils and baskets that catch the last light. The temple reads small from here. Keep the sky dark enough behind it for the pale columns to catch the eye.

With lamps in place, panel 2 measures 65.91 mean and 55 median luma against 73.60 and 67 in the target. The 75th percentile is 78 against 106. Mean R−B is −25.85 against −15.99 and mean saturation is 39.01% against 31.69%. The emphasis belongs on the walls and lap of the water beneath them. Recover the texture and warmth of the stone and lime in twilight. Keep the broken streaks of light from the braziers. Check whether the angular rock shelves can recede into air a little earlier on the left.

### First complete assembly on a dedicated GPU

A [clean release build](../out/scratch/timing-full/build.log) on a 24 GB GeForce RTX 4090 with compute capability 8.9 and CUDA 12.8 passed all five CTests. The 19-module [world](../out/scratch/timing-full/labels.tsv) built in 65.884 seconds. It includes 261 houses in the main residential module, 279 people outside the oar banks, 26,814 meshes, 35,838,874 unique triangles, 1,585,549 placements, 84 lamps, 46 plumes and five wakes. This is the `b0253b2` assembly with the [original paths](../out/scratch/timing-full/views.tsv) and first light and smoke pass. The [film renderer](evidence/film.md) samples time and both camera velocities. All samples use three indirect bounces, centred 1/60 s at frame / 30, seed 42, denoising, zero EV for colour. The three sets use the same individual frames. The two panels at 431–432 and 1295–1296 test the cost before changing those lenses.

* The [clay A](../out/scratch/timing-full/clay-a.png) and [B](../out/scratch/timing-full/clay-b.png) sets use 1280 × 720 at eight samples and −0.7 EV. The [clay run](../out/scratch/timing-full/clay.log) spent 4.211 s in the frame loop.
* The [small A](../out/scratch/timing-full/animatic-a.png) and [B](../out/scratch/timing-full/animatic-b.png) sets use 960 × 540 at 16 samples. The [loop](../out/scratch/timing-full/animatic.log) took 5.590 s including output for 16 images. With refit and upload included, 0.349 s per image suggests 10½ minutes for 1,800 frames before encoding. The processor and memory speed of the host affect this rate.
* [Colour A](../out/scratch/timing-full/colour-a.png) and [B](../out/scratch/timing-full/colour-b.png) use 3840 × 2160 at 48 samples. The [4K run](../out/scratch/timing-full/colour.log) took 140.087 s in the loop, 145.294 s overall. See the [colour measurements](../out/scratch/timing-full/stats.txt) and native crops of the [first light](../out/scratch/timing-full/dawn.png), [lane](../out/scratch/timing-full/street.png), [market](../out/scratch/timing-full/market.png), [court](../out/scratch/timing-full/smoke.png) and [dusk](../out/scratch/timing-full/fire.png). The time below includes tracing, filtering and download. CPU frame preparation and PNG encoding overlap the GPU. The cache is loaded once.

| Panel | Frame | Lighting | Seconds | Frames represented |
| --- | ---: | ---: | ---: | ---: |
| A1 | 108 | 9 | 13.786 | 216 |
| A2 | 252 | 1 | 5.907 | 72 |
| A3 | 324 | 1 | 10.845 | 72 |
| A4 | 431 | 1 | 10.379 | 72 |
| A5 | 432 | 1 | 6.448 | 72 |
| A6 | 540 | 1 | 7.637 | 72 |
| A7 | 648 | 10 | 8.951 | 144 |
| A8 | 792 | 10 | 9.266 | 144 |
| B1 | 936 | 10 | 10.902 | 144 |
| B2 | 1068 | 10 | 5.912 | 144 |
| B3 | 1206 | 10 | 10.418 | 108 |
| B4 | 1295 | 10 | 6.724 | 36 |
| B5 | 1296 | 7 | 9.668 | 144 |
| B6 | 1512 | 7 | 9.354 | 144 |
| B7 | 1620 | 8 | 2.689 | 72 |
| B8 | 1764 | 8 | 10.345 | 144 |

Weighting the rows by duration gives 16,779 s, 4.66 GPU-hours, or $4.15 at the observed $0.89/h. Reserve extra for provisioning, upload, compilation, cache, encoding, download and retries. The rental ended after retrieval. Retest with the finished paths, relief at the waterline, revised lighting and vegetation. With similar timing and three GPUs the rendering portion alone would occupy about 94 minutes. Split work by wall time and allow more for the first shot, oars, painted gable, reverse and last dusk.

### Art direction after assembling the nineteen modules

The linked comparisons below put an original target at left and the occupied city at right. The [new angle studies](../out/scratch/director-r2/registered-clay.png) establish the geometry for this round. The [southeast light study](../out/scratch/sky-r3/meter.png) and [cloud study](../out/scratch/sky-r3/bank-zoom.png) put more light into the streets. Check these alongside the earlier colours in the comparisons. Keep the [numbered poses and moving cameras](COMPOSITION.md) together. Check every installation from an angle which exposes how it works and again with the rest of the city present. Give each moving attachment a sequence of samples. Preserve all published contacts unless a coordinated change is in the contract.

| View | Work across modules |
| --- | --- |
| [1](../out/scratch/director-r2/registered-1.png) | The identical wall lengths and rows of eaves stand out from the road inland through the first four blocks above the gate. Vary the height of adjoining houses, roof returns and plaster repairs. Break the lines with dark, rounded crowns as well as cypress. Show backed terraces and staggered distant ridges above. Darken and roughen the outer armour. Give the incoming vessel different wear on its two quarters, visible stowage, strain at the steering oar and a broken wake. |
| [2](../out/scratch/director-r2/registered-2.png) | Keep the two exterior dedications and altar legible against the steps. Seat the figures' feet, group them by intent and show what the hands do. Inspect the gables and reliefs on both fronts. Protect the near bronze bowl and its hand in the [macro study](../out/scratch/director-r2/cut-a-colour-3.png). Break the long diagonal mineral stripes around the drums. Carry local heat loss and irregular deposits into the altar face. Reserve the flame centre for the live embers. |
| [3](../out/scratch/director-r2/registered-3.png) | Keep the opening to the upper three columns between the striped awning and the parapet. Maintain visible returns at the six landings. Replace the smooth apron with a compacted and travelled surface. Increase the density of trading under the eaves and make exchanges legible in the sun. Separate market goods in small heaps with different silhouettes. Check fibres in shadow and under transmitted light. Watch how the green stems and dry ends lie in the baskets. |
| [4](../out/scratch/director-r2/registered-4.png) | Cut through the ochre to expose the older base at the worn jamb and sill. Match the two levels of wear at the workshop, inside and out. Put crushed fragments and dust where feet stop, with deeper individual steps interrupted by repairs. Keep the handles, drying shelf and pot mouths intact for the match. Wind the olive bough farther over the lane and cast moving leaf shadows. Vary each washed piece from shoulder to hem, open the long view under it and show how it pulls against the cord. |
| [5](../out/scratch/director-r2/registered-5.png) | Carry worn lips, irregular ends, patches of older seating and soft edge shadows around the bowl. Keep room between the feet of the chorus. Vary the timing of elbows, steps and tunic folds within each group. Retain the three doorways in shade. Several low olive crowns rising close to the seats on the left and reaching above the far slope can break the strip of bare water. |
| [6](../out/scratch/director-r2/registered-6.png) | Keep the actual quay angle and position of the sheds. Let the distant coastal ridge overlap the empty section of skyline towards the west, consistent with all other shots. Break up the regular fittings, taut repeated bands in the furled sail and dark unmarked hull. Let wet timber catch reflected light. Show a raised, heavily loaded basket, varied handling of a jar and rope strain. Revisit the modern-looking crates and the weight and contacts of the net. Make the shallow dressings on the quay heavy and worn at the landing. Reduce the hard white grid of refracted sun on the bed. |
| [7](../out/scratch/director-r2/registered-7.png) | Check the bark and silver leaves on the near olive in raking light. Vary crown height, leaf response and understory. From here and during the harbour reverse, a line of similar houses and matching roofs cuts through several blocks. Show soil beds, cantilevered eaves, timber galleries, different intervals of shadow and potted plants inside the walls. Keep the angled sun path at right. Vary slope and edge profiles of the two islands in every view. |
| [8](../out/scratch/director-r2/registered-8.png) | The new eye gains open water. See the [mooring study](#the-east-mole-at-blue-hour) before changing the two boats. Restore the left mast and keep the furled yard on the skyline. Add gear where it is used and show the worn bearing surfaces of the coils. Distinguish fire reflections from broken light on wet timber. At blue hour let the low lamps pick out the pavement and the open windows without washing out the sills. |

Use the [review log](LOG.md) to choose detailed inspection panels. Show every changed subject and its joins. Retain passing evidence for unaffected subjects. Inspect real changes to the whole assembly again against the eight original photographs before releasing the stills.

## First complete scored rehearsal

The [first cut](../out/scratch/rough/review.mp4) is a working copy of the edit in `2198d38`, with four younger trees in `d569ce0`, lighting in `0635dfb`, moving water in `75cdea8` and the [stereo score](../audio/score.wav). The [clock](COMPOSITION.md#score-and-edit) puts the strongest musical attack on the change from bronze to sunlit theatre. The camera rises to disclose the port. These pictures precede the newer cargo fittings, planting, occupants and coast. Replace the [approval copy](../out/final/melanthos_animatic.mp4) with a new run of the finished assembly for the gate. Keep the original rehearsal available for comparison.

A separate GeForce RTX 4090 ran the [release build and tests](../out/scratch/rough/build.log), [frozen binary](../out/scratch/rough/freeze.log) and [19-module scene](../out/scratch/rough/labels.tsv). On this host the city built in 60.43 seconds. Cameras, placements and lights use a common shutter centre. The [continuous run](../out/scratch/rough/render.log) took 738.782 seconds in the picture loop, 742.988 seconds including setup, without sharing the GPU. At $0.89/h this is about $0.18 of rendering. The pod also did the build, tests, encoding and transfer, then was terminated. Use 960 × 540, seed 42, three indirect bounces, 20 samples per pixel and denoising. Keep the separate clay inspection at nine samples and −0.70 EV. The [45 clay samples](../out/scratch/rough/clay.log) took 16.893 seconds.

| Five moves per sheet | Clay | Rehearsal | Frames by row |
| --- | --- | --- | --- |
| 1–5 | [A](../out/scratch/rough/clay-1.png) | [A](../out/scratch/rough/animatic-1.png) | 0,108,215 · 216,252,287 · 288,324,359 · 360,396,431 · 432,468,503 |
| 6–10 | [B](../out/scratch/rough/clay-2.png) | [B](../out/scratch/rough/animatic-2.png) | 504,540,575 · 576,648,719 · 720,792,863 · 864,936,1007 · 1008,1080,1151 |
| 11–15 | [C](../out/scratch/rough/clay-3.png) | [C](../out/scratch/rough/animatic-3.png) | 1152,1206,1259 · 1260,1278,1295 · 1296,1440,1583 · 1584,1620,1655 · 1656,1728,1799 |

The [second run](../out/scratch/rough/resume.log) verified all 1,800 checksums and skipped all frames. The independent [image check](../out/scratch/rough/checks.log) registered the 14 planned cuts and found no blanks, damaged frames or duplicates. The [per-frame measurements](../out/scratch/rough/metrics.tsv) flag a reversal of the brightness slope near frame 1066. Across [1063–1068](../out/scratch/rough/crossing.png) the dark step edge drops away as the camera clears a sunlit landing and sees through the gateway. Mean luma rises 123, 125, 130, 133 then falls to 131 and 128. The [longer approach](../out/scratch/rough/gate.png) shows the eye passing the tread, then entering shade. It is a gradual change in visible stone area. Keep the cut continuous. Check the same passage after rebuilding the landings.

To reproduce from a complete cache on a clean pod, invoke the [driver](evidence/film.md) inside a GPU slot. Repeat this command with the same cache and binary to verify or resume.

```sh
./build/film --load build/city.bin --w 960 --spp 20 --bounces 3 --start 0 --end 1800 --out build/animatic
```

The [sequence tool](evidence/sequence.md#scored-animatic) supplies the check and encoder commands. Use the [master](../audio/score_map.md) from its first sample. The [first encode](../out/scratch/rough/encode.log) combines H.264 at 30 fps and AAC-LC stereo at 48 kHz. Its first metadata check flagged a difference of exactly the encoder's priming interval. The [corrected reader](../src/sequence_mp4.cpp) verifies [every time slot](../out/scratch/rough/checked.txt) and the programmed trim independently. The original [file](../out/scratch/rough/signature.txt) spans exactly 60 seconds, 1,800 distinct picture times and 2,880,000 stereo periods. This validates the sources and the mux tables. A listener still needs to assess musical balance at the gate.

## The city after the first material and planting revisions

These eight pairs bring the last four reviews together on the same ground. They use the [vegetation assembly](../out/scratch/assembly37/labels.tsv) of 27,898 meshes, 38,950,254 unique triangles and 1,689,667 placements with the surface response of `da1c261`. This includes the revised cape, 30 taller courtyard olives, new evening rig, changed deck cargo and the revised helmsman positions. It precedes the next pass on people, galleys and fruit. The [tests](../out/scratch/union36/ctest.log) of traversal, image I/O and the three geometry kits passed.

Use the [camera table](../out/scratch/assembly37/views.tsv) at time zero. The pod ran these commands with the frozen executable and cache. The [clay pass](../out/scratch/assembly37/clay.log) and [colour pass](../out/scratch/assembly37/colour.log) include per-frame timings on the shared A4500. The foreground foliage in 7 was the most expensive of these angles.

```sh
build/assembly37/render --load build/vegetation-r2/scene.bin --shot all --quality preview \
  --w 1664 --h 936 --bounces 3 --seed 42 --clay --exposure -.70 --spp 10 --out build/assembly37/clay
build/assembly37/render --load build/vegetation-r2/scene.bin --shot all --quality preview \
  --w 1664 --h 936 --bounces 3 --seed 42 --spp 28 --out build/assembly37/colour
./build/analyze stats refs/ref{1..8}.png build/assembly37/colour/shot{1..8}.png
```

Read across rows in [clay 1–4](../out/scratch/assembly37/clay/plate-1.png), [clay 5–8](../out/scratch/assembly37/clay/plate-5.png), [colour 1–4](../out/scratch/assembly37/colour/plate-1.png) and [colour 5–8](../out/scratch/assembly37/colour/plate-5.png). Open the numbered pairs below at larger scale. Each [measurement](../out/scratch/assembly37/stats.txt) gives the reference first and the assembled city second. Luma and red minus blue are display code values, saturation is a percentage.

| Pair | Mean luma | Median luma | Mean saturation | Mean red minus blue |
| --- | ---: | ---: | ---: | ---: |
| [1 Landfall](../out/scratch/assembly37/pair-1.png) | 100 / 99 | 91 / 85 | 41 / 41 | −28 / −22 |
| [2 Eaves](../out/scratch/assembly37/pair-2.png) | 135 / 136 | 148 / 149 | 43 / 39 | 21 / 6 |
| [3 Market](../out/scratch/assembly37/pair-3.png) | 119 / 118 | 118 / 122 | 44 / 41 | 35 / 17 |
| [4 Stair](../out/scratch/assembly37/pair-4.png) | 119 / 120 | 117 / 115 | 36 / 44 | 34 / 46 |
| [5 Theatre](../out/scratch/assembly37/pair-5.png) | 135 / 136 | 144 / 148 | 31 / 33 | 30 / 16 |
| [6 Unloading](../out/scratch/assembly37/pair-6.png) | 129 / 123 | 140 / 130 | 33 / 38 | −15 / −19 |
| [7 Last sun](../out/scratch/assembly37/pair-7.png) | 112 / 92 | 104 / 64 | 40 / 29 | 44 / 19 |
| [8 Mole](../out/scratch/assembly37/pair-8.png) | 74 / 76 | 67 / 67 | 32 / 38 | −16 / −18 |

The same morning sky accounts for very different fractions of 2, 3 and 5. Inspect local colour on a column, the earth under the stoa, the bright stair and the quay. Preserve the direction of light and check how the walls and foreground cloth bounce it into the shade. In 4 the yellow paving and ochre in shadow both contribute to the extra warmth. Keep the potter's shelves readable. The skyline is open above the landing in 6, with a longer sweep of headland to carry outcrops and scrub.

The largest remaining mismatch is in 7. The camera under the pine puts much of the foreground in deep shade. Keep the dark silhouettes against the glint. Look for a wider band of warm light along the near wall, through the branches and over the house fronts. At the same setting check the sweep out over the moles from frame 1296. The lit rim and water there already approach display white. Check the two angles together before changing exposure. At dusk compare the open water between the two bows and the heights of the reflections beneath each group of lamps.

## Rehearsal marks and camera clearance

The near overlap in review 32 was between a raised hand and the head behind it. Keep the [new marks](evidence/life.md#staging) when fitting the performance floor and paths. The [actor probe](../out/scratch/life-r2/checks.txt) checks every shutter centre from 720 through 863 and finds the closest edges of the projected hand and head discs separated by 0.00189 of the image height at frame 800. That gives only one pixel in the animatic. Check the actual image at this point and at 812, 818 and 846. Look across the cut at the crossing before checking the hands in isolation.

The carrying case and hand edits in `ddda9ce` and `aee129f` share a [1,690,570-placement assembly](../out/scratch/props-r5/city-labels.tsv) on the development pod. The five [integration tests](../out/scratch/union40/ctest.log) passed. The [camera test](../out/scratch/union40/director.log) verified registration on all eight stills and all 1,800 motion samples. The tightest clearance after allowing for aperture and movement over the shutter is 0.759 m above the retaining work at frame 864. On the previous frame the eaves have 1.066 m clearance. At frame 431 the lens approaches to 1.013 m from the stone deck. Recheck all three when the theatre and berth change.

All [3,591 test rays](../out/scratch/union40/sight.log) to the curved rim hit the revetment first from frames 1296 through 1314 at intervals of three frames. Keep the curve from (.308,.429) through (.547,.674) to (.838,.493) on the first of those images. The [test instructions](evidence/director.md) apply with the new cache path `build/props-r5/city.bin`.

Use the [period note](PERIOD.md) on stone seating to interpret the concern in review 39. Stone rings are required by the brief. The segmented, flatter central arcs and simple timber stage are a reconstruction choice. Treat the group as an imagined early installation and keep its paving and stage modest. The theatre should show its bearing on the slope in both the full view and the access passages.

## Reading the first 45 reviews

The [field survey inventory](../out/scratch/terrain-r6/combined.tsv) has 326 named groups in nineteen modules. Each line counts all placements of a construction. The triangle column includes copies. Use the mesh count and unique triangle count from the build log when estimating memory. The [review log](LOG.md) records clay and final scores, subject, observations and panels. The table below indexes those reviews before the next set of repairs. A group can appear in more than one. For example, the judge can see a cargo rack fixed to the decking even when the water contact of the ship that carries it remains unseen. A later pass on the paint alone leaves both previous findings in force. Carry each weakness forward until there is a change and an independent inspection of that specific feature.

| Inventory prefix | Where to start in the log | Checks to carry forward |
| --- | --- | --- |
| terrain | 02, 04, 07, 26, 34 | Urban cuts, shale, field packing, talus and road grit. Then the cape, west island, coastal shelves and spur beds. See the separate water tests below. |
| walls | 13, 19, 25 | Deck timbers and door leaves, bearing at footing and the actual connection between the ring, wall and staff. |
| acropolis | 06, 27, 28 | Road bed, turns against rock, altar fuel and flame. Recheck the changing light over the tread near 1066. |
| temple | 05, 30, 39 | Chamber, colour, reliefs and lower west elevation. Confirm directional sunlight under the pediment. |
| sculpture | 05, 29, 32 | Votive figures and both pediment groups, including animal stance. Protect the rim profile across the cut. |
| theatre | 14, 19, 39, 44 | Stone seats, dust and the performance. The two side paths and supports read in the newer views. |
| agora | 15, 21, 30, 39 | Trafficked earth, aprons, both stoas and fountain from feeds to outfall. Check spray through time. |
| harbour | 09, 33, 40, 43, 45 | Quay joints, steps, moles, armour, coil and bales. The case handles now carry a load. |
| ships | 10, 36, 37, 40, 42, 45 | Steering pair, cargo restraint, fall, paint, gathered sail, vessel identity and motion in fixed views. |
| galleys | 11, 38, 42, 45 | Stroke, wrists, benches in use, opposite steering and a clear bearing under the hauled hull. Recheck extraction with falling water. |
| houses | 18, 19, 25, 28, 39 | Occupation and massing, yards and streets, repairs, beds, overhead supports and living rooms. |
| potters | 16, 19, 25, 28, 39, 45 | Street levels, visible building fabric, wheel and ware, planting, water, fire, sockets below jars and washing. |
| market | 17, 33, 37, 40, 45 | Awnings under wind, stocks and carried goods, cart, loaded case, firing and forms specific to each stand. |
| vegetation | 20, 35, 39 | Species and branch connections, roots in the revised ground, crown clearance in inhabited courts, wind and leaf shadows. |
| understory | 23, 35 | Garden earth, vines, fruit, scrub and flowers, spatial distribution and motion by species. |
| animals | 22, 37, 41 | Load, gait, lead through hand, grazing, coat compression under tackle and wing articulation. |
| life | 24, 32, 37, 41, 44, 45 | Fingers and release, poker, basket contact, walkers, audience and chorus. Keep the answering hands at 719 and 720. |
| cloth | 25, 30, 37 | Bearing on the city wall, doubled lengths, cuts at neck and hem, gust response and distribution across courts. |
| effects | 28, 30, 41 | Forge and attendant, hearth and kiln beds, flame, fuel, lamp spill, flicker, vents and the movement of smoke. |

Inspect the [joint and roof studies](evidence/architecture.md) with reviews 01, 03, 08 and 19. For the [goods](evidence/props.md) see 02, 08, 33, 40 and 43. Check the use of these constructions on site as well. For finishes compare 19, 37 and 45. For [water](evidence/sea.md) see 21, 31, 42 and 45. Distinguish open waves, the bed under refraction, the wet boundary on land and boats, displaced water in motion, reflected light and freshwater. Compare [light](evidence/sky.md) in 06, 12 and 30 with the revised city in 39. For movement, registration and continuity read 29 and 32 alongside 41 and 44. The final eight views and the complete timed edit require inspection with all these revisions in place.

## Continuity across assemblies and encoders

After the planting pockets were cleared, the [1,868,237-placement lens test](../out/scratch/union46/director.log) passed on `build/terrain-r6/city.bin`. All eight still eyes were registered. The nearest moving clearance remained 0.759 m at 864, followed by the landing at 431 with 1.015 m. At 1084 the turns had 1.189 m. Compare the 513 samples per frame of the [rim test](../out/scratch/union46/sight.log) with the [earlier measurement](../out/scratch/union40/sight.log). From 1296 through 1314 at intervals of three frames the visible arc remains clear. This assembly predates the latest sail, earth and street changes.

If production needs separate machines after approval, place the boundaries on cuts. Each move contains a multiple of three frames. Each part therefore contains an exact number of milliseconds at 30 fps. Use matching encoder settings and a 15,360 Hz video time base throughout. Keep the frame numbers absolute when preparing the images. Encode each part from presentation time zero with no audio. Assemble in story order using stream copy and add the stereo master just once. Check all per-part frame receipts before joining, then verify the duration and every presentation time in the combined movie.

A test on twelve existing [development frames](../out/scratch/sequence-test/cut.png) divided the last six pictures of the bowl and the first six of the theatre into separate streams. The [source inspection](../out/scratch/segment-test/check.txt) passed. The [320 × 180](../out/scratch/segment-test/movie-320.txt) and [160 × 90](../out/scratch/segment-test/movie-160.txt) joins both contained twelve picture times, 19,200 stereo sample periods and a duration of 400 ms. Both audio edit lists trimmed 1,024 samples. This checks the frame schedule and the mux tables. Use the complete original mix from sample zero on the approval cut and master. The offset below is specific to this test.

Run on the pod with the [test pictures](evidence/sequence.md#development-check) available.

```sh
set -eo pipefail
b=build/segment-test
o=out/scratch/segment-test
s=build/sequence-test/sample
mkdir -p "$b" "$o"
./build/sequence check "$s" --w 320 --h 180 --start 1290 --end 1302 > "$o/source.tsv" 2>"$o/check.txt"
for pic in 320 160; do
  dims=320x180; h=180; half=
  if [ $pic = 160 ]; then dims=160x90; h=90; half=--half; fi
  for start in 1290 1296; do
    ./build/sequence yuv "$s" --w 320 --h 180 --start $start --end $((start+6)) $half |
    ffmpeg -y -hide_banner -loglevel warning -nostdin -f rawvideo -pixel_format yuv420p -video_size $dims -framerate 30 -i pipe:0 -map 0:v:0 -an -c:v libx264 -crf 14 -preset fast -pix_fmt yuv420p -flags +cgop -x264-params open-gop=0:repeat-headers=1 -color_primaries bt709 -color_trc iec61966-2-1 -colorspace bt709 -color_range tv -chroma_sample_location center -video_track_timescale 15360 "$b/seg-$pic-$start.mp4"
  done
  printf "file seg-$pic-1290.mp4\nfile seg-$pic-1296.mp4\n" > "$b/list-$pic.txt"
  ffmpeg -y -hide_banner -loglevel info -nostdin -f concat -safe 1 -i "$b/list-$pic.txt" -ss 43 -t 0.400 -i audio/score.wav -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 320k -ar 48000 -ac 2 -video_track_timescale 15360 -movflags +faststart "$b/test-$pic.mp4" 2>"$o/encode-$pic.log" || { tail -20 "$o/encode-$pic.log"; exit 1; }
  ./build/sequence mp4 "$b/test-$pic.mp4" --w $pic --h $h --start 1290 --end 1302 2>&1 | tee "$o/movie-$pic.txt"
  sha256sum "$b/test-$pic.mp4"
done
```

## The square and the residential blocks together

These [329 labels](../out/scratch/assembly51/labels.tsv) include new civic counters, market stocks in the colonnade and household stores (`agora.counters`, `agora.goods`, `houses.stock`). The [camera list](../out/scratch/assembly51/views.tsv) and render cache are from the nineteen-module housing assembly of 17:44 UTC on December 16. It includes the revised fleet, fountain and earth and the housing designs in `1bf9eee`. It predates the last changes to the soil and scattered chips on the lane and steps in `c432116`. See the separate [potters’ views](evidence/potters.md) for those. The assembly used 29,867 meshes, 45,976,098 unique triangles, 1,919,560 placements and 84 lamps.

The [five tests](../out/scratch/union51/ctest.log) passed. The [clearance check](../out/scratch/union51/director.log) found 1.642 m in the square and 1.323 m in the stair still. During the move past the workshop, frame 432 has 1.218 m clearance to the plaster, and on the cut at 719 the ground lies 1.215 m from the moving lens after allowing for aperture and shutter travel. The nearest point remains at 864 as in the previous assembly. The [rim probe](../out/scratch/union51/sight.log) kept the same clear span of stone beyond the bowl.

Read [neutral 1–4](../out/scratch/assembly51/clay/plate-1.png) and [5–8](../out/scratch/assembly51/clay/plate-5.png) before [colour 1–4](../out/scratch/assembly51/colour/plate-1.png) and [5–8](../out/scratch/assembly51/colour/plate-5.png). The commands for the [neutral](../out/scratch/assembly51/clay.log) and [colour](../out/scratch/assembly51/colour.log) runs follow the earlier eight-view comparison. Substitute `build/houses-r2/render`, `build/houses-r2/city.bin`, 1920 × 1080 and 12 and 32 samples respectively. Retain three indirect bounces and a 1/60 s exposure centred at time zero. The GPU was shared during these runs. The [native measurements](../out/scratch/assembly51/stats.txt) show each target first and then the city. Values below are display code levels, rounded to the nearest integer.

| Target and city | Mean luma | Luma SD | Median luma | 95th percentile | Red minus blue |
| --- | ---: | ---: | ---: | ---: | ---: |
| [1 Landfall](../out/scratch/assembly51/pair-1.png) | 100 / 98 | 47 / 43 | 91 / 84 | 197 / 190 | −28 / −23 |
| [2 Eaves](../out/scratch/assembly51/pair-2.png) | 135 / 136 | 55 / 50 | 148 / 149 | 214 / 195 | 21 / 6 |
| [3 Market](../out/scratch/assembly51/pair-3.png) | 119 / 113 | 60 / 54 | 118 / 120 | 202 / 185 | 35 / 14 |
| [4 Stair](../out/scratch/assembly51/pair-4.png) | 119 / 108 | 53 / 58 | 117 / 97 | 217 / 213 | 34 / 37 |
| [5 Theatre](../out/scratch/assembly51/pair-5.png) | 135 / 136 | 53 / 52 | 144 / 154 | 209 / 209 | 30 / 16 |
| [6 Unloading](../out/scratch/assembly51/pair-6.png) | 129 / 123 | 61 / 55 | 140 / 129 | 210 / 200 | −15 / −18 |
| [7 Last sun](../out/scratch/assembly51/pair-7.png) | 112 / 92 | 54 / 65 | 104 / 64 | 212 / 220 | 44 / 19 |
| [8 Mole](../out/scratch/assembly51/pair-8.png) | 74 / 77 | 39 / 33 | 67 / 68 | 140 / 130 | −16 / −18 |

The hard stripe across the stair still divides the scene in two. In 4 the treads get sun while the shelves and wall on the left stay dark. Seek a broken shadow from the olive and a little more light on the stored pots. In 7 the dark end absorbs much of the foreground and the bright end already exceeds the target. Hold the sea and catch the upper course of the wall with warm light. Compare the road into the agora with the shade beneath the stalls. Keep the middle of the crossing open as the group nearer the front moves through it.

## Cost of the inhabited town

The [clean build](../out/scratch/cost/build.log) includes the new cuts, lighting, market stocks, theatre and both olives through `a8744a1`. It precedes the next revision to the shore, rowers and blade release. See the [source checksums](../out/scratch/cost/inputs.txt), [331 groups](../out/scratch/cost/labels.tsv) and [camera table](../out/scratch/cost/views.tsv). This adds `vegetation.lane` and `vegetation.spur` to the previous survey. No reference images are used to render a pixel. The GeForce RTX 4090 ran at compute capability 8.9 with a 450 W limit, on the secure cloud at $0.89/h. Host setup took about six minutes on this rental. All five CTests passed. The 19-module assembly built in 133.154 seconds with 31,125 meshes, 53,579,560 unique triangles, 2,043,875 placements, 4,072,651 top-level nodes, 84 lights, 46 plumes and five wakes. This includes 261 courtyard houses before the potters' strip and 310 people outside the oar banks.

### Pictures and contact tests

The [clay](../out/scratch/assembly60/clay.log) and [colour](../out/scratch/assembly60/colour.log) stills used the same setup as the previous eight comparisons, this time on the dedicated GPU. See [neutral A](../out/scratch/assembly60/clay/plate-1.png) and [B](../out/scratch/assembly60/clay/plate-5.png) before the [colour A](../out/scratch/assembly60/colour/plate-1.png) and [B](../out/scratch/assembly60/colour/plate-5.png). The [measurements](../out/scratch/assembly60/stats.txt) show the original first and the 1920 × 1080 image second. Luma, standard deviation and red minus blue use 8-bit display levels.

| Target and city | Mean luma | Luma SD | Median luma | Saturation % | Red minus blue |
| --- | ---: | ---: | ---: | ---: | ---: |
| [1 Landfall](../out/scratch/assembly60/pair-1.png) | 100 / 99 | 47 / 46 | 91 / 84 | 41 / 41 | −28 / −21 |
| [2 Eaves](../out/scratch/assembly60/pair-2.png) | 135 / 136 | 55 / 50 | 148 / 145 | 43 / 42 | 21 / 18 |
| [3 Market](../out/scratch/assembly60/pair-3.png) | 119 / 120 | 60 / 56 | 118 / 124 | 44 / 41 | 35 / 25 |
| [4 Stair](../out/scratch/assembly60/pair-4.png) | 119 / 114 | 53 / 51 | 117 / 111 | 36 / 36 | 34 / 34 |
| [5 Theatre](../out/scratch/assembly60/pair-5.png) | 135 / 136 | 53 / 46 | 144 / 175 | 31 / 34 | 30 / 20 |
| [6 Unloading](../out/scratch/assembly60/pair-6.png) | 129 / 130 | 61 / 54 | 140 / 136 | 33 / 35 | −15 / −13 |
| [7 Last sun](../out/scratch/assembly60/pair-7.png) | 112 / 113 | 54 / 52 | 104 / 107 | 40 / 40 | 44 / 43 |
| [8 Mole](../out/scratch/assembly60/pair-8.png) | 74 / 75 | 39 / 36 | 67 / 62 | 32 / 35 | −16 / −16 |

A close mean can mask large differences within a scene. In 5 the sunlit tiers and the pale earth of the performance area occupy a large fraction of the picture, but the thin roof keeps the stage in deep shadow. At 7, the median has risen from 64 to 107. The sky over the warm wall leaves less separation in some of the shadows between roofs. At 8, inspect the fall of light from the fires onto stone against the light reflected from the water.

* Run the [market](../out/scratch/cost/market.log), [stair](../out/scratch/cost/acropolis.log) and [rim](../out/scratch/cost/sight.log) checks on the full assembly. The closest foot of the cart stand sinks 8.34 mm into the earth. Both tyre bottoms are within 2.36 mm. All 1,200 tread probes, 3,024 market rays and 9,747 rim probes passed.
* [Routes](../out/scratch/cost/routes.log), [both gate toes](../out/scratch/cost/gates.log), [drains](../out/scratch/cost/drains.log) and [visibility](../out/scratch/cost/views.log) use the [terrain](evidence/terrain.md) and [house](evidence/houses.md) checks. No overlaps in 72,453 stone bounds over the reserved lots and paths. The greatest height change at either gate toe was 1.74 mm across a 22 mm span. The least fall on the 261 drainage runs was 15.8 mm.
* The [wood and bed tests](../out/scratch/cost/foot.log) found a surface at all 1,950 trunk origins. The [reverse clearance test](../out/scratch/cost/roots.log) found 231.5 mm of existing ground above one of them at (−64.41,17.4889,42.8). Inspect the foot here in section. The [39 courts](../out/scratch/cost/court.log), [22 lane trees](../out/scratch/cost/lanes.log) and [spur bough](../out/scratch/cost/spur.log) clear the neighbouring roofs, lines and sight marks in the sampled poses. The [shared morning sun](../out/scratch/cost/shade.log) gives 26,953 transitions between sun and the moving shadow of the workshop tree on the 20 mm grid.
* The [master](../audio/score.wav) checks at −16.20 LUFS, −1.80 dBTP and 2,880,000 stereo periods. Its loudest pair remains at frame 1296.
* The [lens survey](../out/scratch/cost/director.log) checked all eight stills and all 1,800 shutter centres, including the two holds. After allowing for the lens and relative motion, the smallest still clearance is 0.8132 m beside the cypress at 7. The nearest moving point is 0.7587 m above the theatre revetment at 864. The lens clears a gateway turn by 1.1891 m at 1084.

### Motion samples at release resolution

These are separate test images distributed over the edit. Use three indirect bounces, seed 42 and the centred 1/60 s shutter. The GPU rendered these views alone. Some CPU geometry probes ran at the same time. See the [neutral run](../out/scratch/cost/clay.log) at 1280 × 720, ten samples and −0.7 EV, [A](../out/scratch/cost/clay-a.png) and [B](../out/scratch/cost/clay-b.png). The [3840 × 2160 run](../out/scratch/cost/colour.log) at 48 samples and 0 EV took 179.227 seconds in the loop and 187.302 seconds overall. See [colour A](../out/scratch/cost/colour-a.png), [colour B](../out/scratch/cost/colour-b.png) and [statistics](../out/scratch/cost/stats.txt). Read panels across each row. Timing includes path tracing, filtering and download. Preparation of the next frame and PNG encoding overlap tracing.

| Panel | Frame | Light | Seconds | Frames represented | Estimated seconds |
| --- | ---: | ---: | ---: | ---: | ---: |
| A1 | 108 | 9 | 17.302 | 216 | 3737 |
| A2 | 252 | 6 | 6.907 | 72 | 497 |
| A3 | 324 | 6 | 14.643 | 72 | 1054 |
| A4 | 431 | 6 | 9.067 | 72 | 653 |
| A5 | 432 | 4 | 8.05 | 72 | 580 |
| A6 | 540 | 4 | 11.35 | 72 | 817 |
| A7 | 648 | 10 | 11.285 | 144 | 1625 |
| A8 | 792 | 10 | 11.508 | 144 | 1657 |
| B1 | 936 | 10 | 12.706 | 144 | 1830 |
| B2 | 1068 | 10 | 6.74 | 144 | 971 |
| B3 | 1206 | 10 | 8.595 | 108 | 928 |
| B4 | 1295 | 10 | 11.543 | 36 | 416 |
| B5 | 1296 | 7 | 17.15 | 144 | 2470 |
| B6 | 1512 | 7 | 13.217 | 144 | 1903 |
| B7 | 1620 | 8 | 3.173 | 72 | 228 |
| B8 | 1764 | 8 | 14.98 | 144 | 2157 |

At this rate, **21,523 s or 5.98 GPU-hours** pays for 1,800 images at 48 samples per pixel, about $5.32 at the measured rental rate. Earlier geometry needed 4.66 GPU-hours. The [80-sample test](../out/scratch/cost/dense.log) takes 28.895, 15.119, 19.230, 28.566 and 24.958 seconds for [frames 108, 431, 1295, 1296 and 1764](../out/scratch/cost/dense.png). Compare the [neutral crop guide](../out/scratch/cost/native-clay.png), [48-sample crops](../out/scratch/cost/native-colour.png) and [80-sample crops](../out/scratch/cost/native-dense.png) in order down each strip. The two colour strips show original pixels. Extra sampling makes the defocused area above the sealed pot quieter. Grain persists at the edges of the distant posts. Identify the affected parts of the edit before increasing that budget. The seams on the vessels, shape of the bronze and wear at the stage are similar at both rates.

For the approved film, a starting plan at 48 samples per pixel splits at cuts as follows. It permits one encode per section, one final audio encode and a lossless video stream copy of the sections in story order, per the [join test](#continuity-across-assemblies-and-encoders). Numbers are half-open frame ranges. Use the same seed and absolute frame time on all workers. Check that the scene digest matches on all hosts.

| GPU | Sections | Seconds of GPU work |
| --- | --- | ---: |
| A | [0,360) | 5,289 |
| B | [360,864) | 5,332 |
| C | [864,1152) and [1584,1800) | 5,186 |
| D | [1152,1584) | 5,717 |

The slowest part takes about 95 minutes, or about 127 minutes if raised to 64 samples throughout. With five machines, a division at 288, 720, 1008, 1296, 1584 and 1656 gives 4,235, 4,729, 3,715, 4,471 and 4,373 seconds at 48 samples. Give the sixth section to C and the seventh to D. At 64 samples this gives a longest estimate near 105 minutes. Allow for provisioning, compilation, assembly, codec, transfer and recovery. Refresh times after changes in the water and light transport. GPU availability and host performance vary.

### Scheduling work on the GPU

The blade release study added trajectories for falling water to the intersection code. This raised the register count of the kernel on every ray. A test used the [same cache](../out/scratch/cost/build.log), [snapshot of the new water code](../out/scratch/cost/water-stage.txt), camera times and seed as above on the same 4090. For this comparison use 1536 × 864, 24 samples and three bounces. The rendering times exclude first upload and cache verification. The final column multiplies each frame's measured GPU time by the number of pictures it represents.

| Version | Registers per thread | Stack bytes | Frame 324 | 16-frame loop | Weighted seconds |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Before](../out/scratch/cost/cost-before.log) | [168](../out/scratch/cost/before-res.txt) | 1,176 | 1.385 | 16.938 | 1,954 |
| [New, three blocks](../out/scratch/cost/cost-three.log) | [168](../out/scratch/cost/three-res.txt) | 1,248 | 1.460 | 17.225 | 1,984 |
| [New, default](../out/scratch/cost/cost-free.log) | [179](../out/scratch/cost/free-res.txt) | 1,232 | 1.948 | 22.681 | 2,653 |

The 16 × 8 thread block uses 128 threads. Keep the `__launch_bounds__(128,3)` hint on `integrate` and recheck the resource count after changes to the path tracer. With the same compiler settings, removing just the hint costs about a third more time in this test. The SHA-256 digests of the [16 bounded pictures](../out/scratch/cost/three-hash.txt) match [all 16 from the unbounded run](../out/scratch/cost/free-hash.txt). Neither the register count nor the performance result is guaranteed on a different architecture. Against the previous version, the weighted time with the hint is up 1.5 percent at this test resolution. The 4090 rental ended after retrieval.

## The inhabited slips and safe passage

The comparisons in [61–63](LOG.md#61--the-city-and-the-cost-frames) span several assemblies. Use the original [clean city](../out/scratch/cost/inputs.txt) to reproduce the sixteen-frame timings. The newer [quay build](../out/scratch/harbour-r3/build.log) combines the new contact surface of the moving water, the rising and draining oars, the entire rowing bench revision, new arm profiles and three levels of sheltered cargo. This is 54,500,772 unique triangles in 31,187 meshes and 2,052,359 placements. Follow [the shore inspection](evidence/harbour.md#round-3--from-the-mole-heads-to-the-back-of-the-quay) and [way bearings](evidence/galleys.md#round-3-panel-key) for the geometry. Keep the following checks together on any further occupied port.

1. Set `POLIS_GALLEYS_AUDIT=1 POLIS_SHIPS_AUDIT=1` on the **build** of the cache. Read the rail contact fractions and examine the [end faces](../out/scratch/galleys-r3/colour/bedding.png). The numeric test is sensitive to the actual dressed timber surface. The main bearing remains hard to see. Verify the loaded supports from a lit end in the next inspection. Check the sailing envelope against the new extents of the moles. They leave a 65.94 m opening in X. The inbound trader clears the west by over eight metres on its current line.
2. Run `build/quay_check` on that cache to test the people close to the gear and compare the closest turns of rope to the fishing net. The first test flagged overlap near X 83. Moving the tail to the opposite side of one post leaves [494.5 mm or more](../out/scratch/harbour-r3/quay.log) between all sampled people and coils and 163.1 mm or more between coils and net. Check the report even when the program exits normally. Zero calls for inspection. The test covers the stated areas every ten frames and at 1799, with conservative bounds around the shutter period for each sample.
3. Run `build/director_check` on the same cache. It checks all shutter centres for clearance around the moving lens. The [results](../out/scratch/harbour-r3/clearance.log) leave 1.0155 m to the berth in the last frame of the cut on the cork and 2.0531 m to the mole near 1762. The least clearance remains 0.7587 m at the theatre wall. Keep that route clear when working on the banking.
4. Check [context](../out/scratch/harbour-r3/colour/context.png) and [the new bays](../out/scratch/harbour-r3/colour/dusk.png) from 1, 6, 7 and 8. The nearest canopy is at Z 136.356 m. Keep room on the residential side of the gate at Z 133. Check lamp spread, reflections and the reading of people and freight against the fronts of the houses. Inspect the [exact cork pose](../out/scratch/harbour-r3/colour/jars.png) beside the next shop shot. Distinguish the two pottery stocks from each other.

### Space for the release

Keep the raw pictures, frame receipts and separate encodes for both sizes in the workers' own build directories. Each raw 4K RGB frame occupies at most about 25 MB before allowing for headers or compression. The longest proposed section of 504 pictures would need about 12.55 GB at this rate. Allow additional room for the cache, build products, compressed video, scratch data and corresponding preview. The full uncompressed RGB sequence is about 44.79 GB. Avoid collecting those pictures on one machine. Check free space on every rental before starting.

After approval, reserve a host as the joining station. Transfer each individually encoded part there once, verify lengths and SHA-256 digests with the originating worker, and keep the verified worker copies until there is a second copy. The small test above establishes the concatenation method for each size. At 100 Mbit/s one minute of picture takes about 750 MB. Leave a generous margin for the actual rate, preview, stereo and filesystem overhead. Return the joined files and verification logs to this workspace. Staging under build keeps incomplete video out of automatic result transfers.

### Passing through the square

The [joint cache](../out/scratch/union65/assets.log) for the [new inhabitants](evidence/life.md#round-3--under-load-at-the-stalls-and-on-the-beat) and [dedication](evidence/temple.md#east-temple--round-2) precedes the last bronze and pediment changes. It contains 55,784,200 triangles and 2,054,915 placements. See the [camera run](../out/scratch/union65/director.log), [walking and grip tests](../out/scratch/life-r3/checks.txt) and [shore contacts](../out/scratch/life-r3/quay.txt). The crew revision raised the number of moving parts checked from 5,802 to 8,296. A maximum of 1,778 parts passed the position filter at any of the 181 times, and the smallest reported clearance to fittings was 160 mm. Keep the [palm cut](../out/scratch/life-r3/colour/cut.png) just left of centre. The raised hand moves from 43.6 to 43.7 percent of the width. The closest face in view is 9.07 m away at 857. Check the leftmost player as the lens reaches the porch.

From that cast and set the test found [stone at all 1,200 tread probes and 3,024 clear sightlines](../out/scratch/temple-r2/acropolis.log) and [9,747 unobstructed samples at the rim](../out/scratch/temple-r2/sight.log). The largest error across 21 registration marks on frames 1296–1314 is 0.173 pixels at release resolution. The tightest clearances along the route were unchanged, 813.2 mm next to the cypress for still 7 and 758.7 mm at the stone bank at frame 864. This check took eight minutes on the development host alongside the inspection renders.

### The stone landing and the revised houses

The [full build](../out/scratch/animals-r2/full.txt) at 87d2625 includes the new [courts](evidence/houses.md), [gates](evidence/walls.md), [pediments](evidence/sculpture.md) and [pack animals](evidence/animals.md). It precedes the next change to the crowns, low plants and linen. The 31,639 meshes contain 57,667,374 unique triangles. The cache has 2,058,007 placements and 84 lamps. The developer GPU host built the scene in 113.461 seconds. The [five unit tests](../out/scratch/union70/ctest.log) passed.

* The [landing study](../out/scratch/animals-r2/colour/lane.png) reads down the columns at frames 504, 540 and 575. Follow the load from the pad to the floor of the basket in the [gear plates](../out/scratch/animals-r2/colour/gear.png). The feet advance 338 mm. The [stride study](../out/scratch/animals-r2/colour/walk.png) shows the stationary handler and alternating lifts. The leading line shortens its horizontal span while the knot remains at the right hand. Keep the line under review with the new sleeves and folds on the other side of the stair. Measured positions apply to the centre of the rope and a point under each bearing hoof.
* The [quay survey](../out/scratch/union70/quay_check.log) sees 2,403 fittings, with the smallest reported gap to a person 160 mm across 181 samples. The [market route](../out/scratch/union70/market_check.log) passes between −11.510 and −8.367 m on X. It leaves 247 mm between furnishings and the exchange, excluding the counter beneath. No checked fruit crosses its outer weave.
* All 1,200 tread probes and 3,024 sightlines clear in the [market and ramp check](../out/scratch/union70/acropolis_check.log). The [theatre reverse](../out/scratch/union70/sight_check.log) still gives 9,747 first hits on the rim and a maximum discrepancy of 0.173 px. The [lens survey](../out/scratch/union70/director_check.log) takes 466 s on the same host. The closest moving pass remains 0.7587 m above the theatre wall at frame 864. There is 1.0155 m clear of the landing at 431 and 1.2178 m clear of the workshop at 432. In the new street the closest pass is 1.3202 m from the rendered wall at 504. Repeat the full check on the cache used for the next animatic.

### From the upper bank to the doorway

The shared [theatre](evidence/theatre.md#round-4--the-grade-and-the-runnel) and [acropolis](evidence/acropolis.md) build includes the court trees, lower planting, linen and the new temple lamp stand. It predates the last changes to the coals. The 33,187 meshes contain 62,221,741 triangles, with 2,034,179 instances and 87 lamps. The [camera survey](../out/scratch/union74/director.log) took 473.9 seconds on the development host for all 1,800 frames, 15 moves and both holds. Distances include lens radius and relative shutter travel.

* The [rehearsal and wall](../out/scratch/theatre-r4/colour/motion.png) retain 1.1582 m and 0.7587 m respectively at 863 and 864. On the reverse, [9,747 rays](../out/scratch/theatre-r4/sight.log) reach the rim and the 21 registration points remain within 0.173 px at 4K. Keep this edge for the cut from the offering at 43.2 seconds. The [outer shoulder](../out/scratch/theatre-r4/colour/cut.png) now leaves less than two metres to the western house strip at its narrowest. Check the grade through to the next row of cypresses and the corner roots at any change in that strip.
* The [climb](../out/scratch/acropolis-r4/colour/door.png) retains 1.3091 m at 1084. Lowering the parapet in the centre clears more of the [threshold](../out/scratch/acropolis-r4/colour/threshold.png) at 1068, with a soft obstruction still below it. [The walk and three sight rays per frame](../out/scratch/acropolis-r4/access.txt) pass across the upper landing. The [market window](evidence/acropolis.md) is clear on 3,024 samples and the nearest surveyed surface at 719 is 1.2146 m from the lens.
* Still 7 remains 813.2 mm clear of the cypress. The [root test](../out/scratch/theatre-r4/roots.log) bounds the sampled gap above the ground by 0.7 mm across 1,970 trees. It does not establish the maximum depth of planting. Keep separate checks for roots disappearing below the surface.

### At the new crest

The [shared assembly](evidence/acropolis.md#reproduction-and-findings) contains the 87-lamp scene, the revised market, the sounding pass for the sea, the complete changes to the stair and the first pass at the new pockets for the trees on the spur. It precedes the last soil changes in [terrain round 9](evidence/terrain.md#round-9--rock-joints-shore-and-stair), the reworked sail folds and the next change to seat faces. The [nine checks](../out/scratch/union80/) took 569 seconds in succession on the development host.

* The [lens](../out/scratch/union80/director_check.log) cleared all 1,800 shutter centres. The nearest points remain 813 mm at 7 and 759 mm at 864. The [reverse](../out/scratch/union80/sight_check.log) retains all 9,747 surveyed points on the rim with a maximum registration error of 0.173 px. The [final local stair check](../out/scratch/terrain-r9/built.txt) includes the extra 1,715 points down the five landing outlets. The first pass found four high spots on the cut beneath the approach. The corrected [footing](../out/scratch/terrain-r9/footing.txt) survey reports 0.00191 mm maximum excess over nominal across 2,126 probes.
* The [market check](../out/scratch/union80/market_check.log) shows 246.536 mm clear of the hand targets and 0.5702 mm maximum discrepancy at the striped overlap in 432 samples. In the [shore survey](../out/scratch/union80/quay_check.log) both fire bowl and tripod remain at least 160 mm clear of people. There are 181 sampled times including 0 and 1799. These tests do not rule out intersections between adjacent folds or between instants.
* Ground under [1,970 centres](../out/scratch/union80/vegetation_foot.log), [62 crowns](../out/scratch/union80/vegetation_court.log), [22 lane trees](../out/scratch/union80/vegetation_lanes.log) and the [olive limb](../out/scratch/union80/vegetation_spur.log) passed the assembled checks. The moving tree gives [26,193 changes](../out/scratch/union80/vegetation_shade.log) between direct sun and leaf shadow at the workshop. These precede the last adjustment at the ledge. Recheck on the cache for the cut.

### The occupied district and the second timing study

This [fresh 4090 build](../out/scratch/union85/build.log) contains the gallery of stair outlets, the shop ledge and potters’ kiln, the new outfall at the theatre and the reworked vessel bearings. Use the [input hashes](../out/scratch/union85/inputs.txt). It contains `e3fef76` and the static pose accessor from `9560252`. The galley source is an intermediate version, digest beginning `3acda484`. The last adjustments to toes, board, seat and lap cloth came afterwards. The shots also predate the latest mole facing in `28f868d`. With all nineteen modules, the builder took 121.731 seconds for 64,579,620 unique triangles, 33,663 meshes, 2,190,710 instances, 87 lamps and 310 people. Compare [the next complete dry-dock build](../out/scratch/galleys-r4/city.txt) with 64,756,068 triangles on the same number of placements.

* CUDA 12.8, architecture 89, 450 W limit, three indirect bounces, centred 1/60 s shutter and seed 42. All five CTest cases passed. The [score check](../out/scratch/union85/build.log) measured −16.20 LUFS integrated and −1.80 dBTP. The loudest sample pair is 2,074,148 of 2,880,000, on frame 1296. The [rim survey](../out/scratch/union85/sight_check.log) found all 9,747 first hits. The maximum displacement of any alignment mark was 0.173 px at release size.
* The [lens test](../out/scratch/union85/director.log) took 480.107 seconds with other work running. Across all 1,800 positions, the closest approach was 758.7 mm above the theatre bank at 864. From the cork into the shop, pay particular attention to the wall of the near house. The passage changed to 1.2079 m clear at 432 and 1.3039 m at 504. The [market](../out/scratch/union85/market_check.log), [quay](../out/scratch/union85/quay_check.log), [upper passage](../out/scratch/union85/acropolis_check.log) and five vegetation checks passed. Ground work rose no more than 16 mm above any of the [1,970 sampled tree bases](../out/scratch/union85/roots.log). The [sill survey](../out/scratch/union85/drains.log) tested 261 grates and 32,103 first hits. It found 15.8 mm or more fall remaining. The [crown](../out/scratch/union85/vegetation_court.log), [lane](../out/scratch/union85/vegetation_lanes.log) and [crossing](../out/scratch/union85/gates.log) results apply before the next house changes.
* In the [eight pairs](../out/scratch/assembly85/) the original and rendered means are now close. The largest luma difference is 4.35 in the street. The [spread](../out/scratch/assembly85/stats.txt) is smaller across all eight. The largest gaps in standard deviation are 45.18 against 52.71 at the theatre and 53.02 against 61.25 at the quay. At the theatre the mean red minus blue difference is 17.57 compared with 29.84. Look again at grazing light on the seat edges and pedestrian shadows. In the square inspect canopy transmission and the colour of shade under it.
* The [sixteen independent 4K studies](../out/scratch/union85/colour.log) at 48 samples took 177.842 s in the loop and 184.751 s including startup, with no other GPU job. CPU contact surveys ran concurrently. The [clay controls](../out/scratch/union85/clay.log) use ten samples at 1280 × 720. Below, use the same panel order and frame weights as in [the first study](#motion-samples-at-release-resolution).

| Frames | Seconds at 48 samples in frame order | Weighted seconds |
| --- | --- | ---: |
| 108, 252, 324, 431 | 16.216, 6.991, 16.260, 9.091 | 5,831.280 |
| 432, 540, 648, 792 | 8.147, 11.253, 10.641, 11.668 | 4,609.296 |
| 936, 1068, 1206, 1295 | 12.412, 6.849, 8.245, 11.147 | 4,065.336 |
| 1296, 1512, 1620, 1764 | 16.974, 12.525, 3.035, 15.509 | 6,699.672 |

A minute at 30 frames/s projects to **21,206 s or 5.89 GPU-hours** at 48 samples, about $5.24 at $0.89/h. Linear scaling gives 7.85 GPU-hours or $6.99 at 64 samples. Recheck after the optics and sea passes. The city and host will change. These figures exclude provisioning, build, encoding and transfers.

A six-card split after approval can use half-open ranges [0,216), [216,576), [576,864), [864,1152) plus [1260,1296) and [1584,1656), [1152,1260) plus [1296,1440), then [1440,1584) plus [1656,1800). The slowest estimate is 4,037 s at 48 samples or 90 minutes at 64. The division at 1440 lies inside a shot. Check matching camera seeds and exposure, identical cache and build digests, neighbouring frames and video parameters on both sides. Leave time to recover a worker or rebalance. With scarce local disk, relay verified video sections between remote build directories through the supplied SSH wrappers. Do not stage the raw release sequence on the Mac. Preserve the source parts until both final sizes and the AAC mux pass local-file and stream checks. The test machine was stopped after retrieval.

## Reading reviews 46–89

The [first index](#reading-the-first-45-reviews) covers the early builds. Use the [log](LOG.md) for individual ratings and the image links. This second index follows unresolved work across boundaries, including cases in which the object has passed but its contact in another scene remains unclear. None of these rows awards a score. For example, the cypress beside the wall passed in 89, while the terrace cypress, soil transitions and wide view of the gust still need attention.

| Subject | Reviews | What still needs inspection |
| --- | --- | --- |
| [Ground](evidence/terrain.md) | 46, 47, 60, 78, 79, 81 | Trace soil and retaining joints from the stoa and housing ramps to the terrace ends. Check the cliff seam beside the turn and the serration of the two islands. Check both exposed and flooded rock with the moving surface. |
| [Outer wall](evidence/walls.md) | 68 | Follow the deck over the tower base and observe the eastern door clearance through the cambered swing. |
| [Acropolis](evidence/acropolis.md) | 56, 60, 74, 80, 81 | Compare dressed stone to bearing rock across the route and inside coping. Preserve the descending passage from each landing to its outlet. Keep the summit in sight from the square. |
| [Temple](evidence/temple.md) and [sculpture](evidence/sculpture.md) | 65, 67, 87 | Resolve plant and figure details at the shrine and both pediments. Read the palm under the bowl at 1295 without changing its profile against the theatre at 1296. |
| [Theatre](evidence/theatre.md) | 47, 54, 57, 61, 75, 78, 83, 87 | Hold the seating and stone runnel. Distinguish the walking treads from benches, spread the silt at the mouth and blend bare rock with the back bank. Test rear planting against the match. |
| [Agora](evidence/agora.md) and [market](evidence/market.md) | 47, 49, 53, 77, 87 | Follow the water from its feeding joints to the pool, jar and outflow. Inspect the changing spans of both awnings from below and the folds under tension. Check the summit, merchant groups and cart together at 3. |
| [Harbour](evidence/harbour.md) | 64, 85, 86 | Keep the new landing steps. Improve the irregular sea face, ledges, cap gaps and submerged support at the return. Show the loaded ship with its own slip and transverse fastenings. |
| [Ships](evidence/ships.md) and [galleys](evidence/galleys.md) | 48, 62–64, 82, 85, 87 | Check the stowed shaft in its rest, packed jars and cloth compression against the ties. Inspect moving torso and lap, the upper bearing of the keel and lateral restraint at the rail. |
| [Sea](evidence/sea.md) | 62, 79, 81, 86, 87 | Separate the close study of blade extraction and bow wave from foam on rocks, reflections, changing depth, sea floor and open wave profiles. Check the held vessel as carefully as the moving one. |
| [Housing](evidence/houses.md) | 52, 69, 78, 87, 88 | Check the lower gate with the ramp, lime and coping, and the rear roofs and planting over the theatre. Inside, check food, bedclothes, bracket and screen joints, standing vessels and stored fuel. |
| [Potters](evidence/potters.md) | 47, 50, 55, 84, 87 | Check grit at the crossing, wear in the yard, broken plaster, fired and open pots, wheel, fire supports and the outlet level inside the reservoir. Protect the cut on the vessels. |
| [Trees](evidence/vegetation.md) and [low plants](evidence/understory.md) | 55, 59, 72, 73, 78, 81, 88, 89 | Check wind with fork and tip together, root tips at the new grades, the olive at 7 and the upper lanes. Include the garden vine beside the field vineyard. |
| [Cast](evidence/life.md) and [animals](evidence/animals.md) | 66, 70, 75, 87, 88 | Carry reference grips through the entire basket lift, the halter, the steerers and the handoff at the stalls. Vary the two groups of performers. Check all four feet, the load and the bird’s strike on the sea. |
| [Cloth](evidence/cloth.md) | 68, 71, 77, 88 | Hold the eye and loaded rope, follow a free corner through the gust and compare cloth at different scales inside the frame. |
| [Fire](evidence/effects.md) and [light](evidence/sky.md) | 58, 65, 76, 87, 88 | Reconcile wick and coal contacts under a controlled exposure with actual light reaching room, doorway and quay. Inspect fine leaves in backlight. Moderate orange sunset fill without losing the sun path. |
| [Cut](COMPOSITION.md) and [cameras](evidence/director.md) | 51, 57, 61, 66, 74, 87 | Test the market eye and gesture, stage to seats, threshold at 1068 and foreground wall at 7. Recheck pose, aperture and shutter clearance with the latest combined cast and planting. |

The [shared housing and tree survey](../out/scratch/vegetation-r6/survey.txt) reached 71,454,625 unique triangles, 33,841 meshes and 2,272,166 placements in 144.737 seconds on the development host. It includes the repaired harbour rim, and precedes the next change to sea optics and cast. The [2,020 trunk centres](../out/scratch/vegetation-r6/vegetation_foot.txt) had support. All [62 court trees](../out/scratch/vegetation-r6/vegetation_court.txt), [22 lane trees](../out/scratch/vegetation-r6/vegetation_lanes.txt) and the [west framing olive](../out/scratch/vegetation-r6/vegetation_spur.txt) cleared the sampled limits. Keep the visual scores for earth and bark separate from those numeric tests.

### Across the square and over the theatre wall

Reviews [91 through 93](LOG.md#91--hands-and-moving-loads) use the same cast and camera edit. They share the [site agreement](CONTRACT.md#interfaces-checked-in-the-assembled-town). Distinguish three source states when repeating tests.

| Build | Unique triangles | Placements | Purpose |
| --- | ---: | ---: | --- |
| [First crossing](../out/scratch/director-r5/build.log) | 71,532,125 | 2,272,314 | Working hands, seated audience, revised still eyes, approach through the square and rising lift. The [sweep](../out/scratch/director-r5/director.log) of 1,800 exposures and eight stills took 519.47 s. |
| [Added ledge](../out/scratch/lighting91/build.log) | 73,235,522 | 2,272,343 | Matched wet and dry studies use these [inputs](../out/scratch/lighting91/inputs.txt). Five CTest cases passed. Host build of the city took 151.455 s, with 33,850 meshes and 87 lamps. |
| [Refitted olive](../out/scratch/vegetation-r7/survey.txt) | 73,251,079 | 2,272,333 | The corrected cypress and shorter pendant sprays are in this build. Use the [latest samples](../out/scratch/vegetation-r7/vegetation_spur.txt) for the glint, both in-frame island marks and the outline of the island. |

The [first-hit map](../out/scratch/vegetation-r7/frame-hits.txt) uses 224 × 126 samples per view. Only 64 of 28,224 first hits in view 1 show seat fronts. In 5, 9,707 reach benches and 5,146 the orchestra. In 7 the eye is closer to the tower and sees 343 hits on seats and 15 on the orchestra. The central ray toward the stage roof [actually reaches it](../out/scratch/director-r5/check.log). The rays toward the two groups reach the back wall. Preserve the contrast between the rehearsal inside the theatre and this glimpse across the roofs. To separate the civic square from the house backs at landfall, inspect the nearest visible obstruction along each route from the incoming ship.

There are 2,071 acropolis hits in view 3 but only 45 temple hits. The narrow slit up to the frieze [remains clear](../out/scratch/vegetation-r7/acropolis_check.txt) to 21 test points in each of the 144 exposures. For another approach compare the area actually visible at 3, 576 and 648 as well as these rays. A camera that sees the sanctuary but loses the sellers and tables misses the market. For the cut, both hands project to about x .436, but the hand rises nearly 0.095 picture heights and the second figure is larger. The [cropped pair](../out/scratch/director-r5/detail-colour.png) shows how the direction and size of the gesture change. Inspect the upper hand against the cloth behind it while the greeter turns.

At the summit the [return and gutter survey](../out/scratch/vegetation-r7/acropolis_check.txt) still passes. Six shutter centres from 1,063 through 1,068 each see the upper landing at all three test points. Carry the test beyond the doorway to see whether both temple faces emerge in time for the cut to 1,152. Hold the offering out to 1,295. The [registration check](../out/scratch/vegetation-r7/sight_check.txt) again found all 9,747 hits with 0.173 px maximum error. Keep the [downbeat](../audio/score_map.md) at stereo pair 2,073,600 and the loudest sample 548 pairs later.

### Housing and changes in viewing distance

The [combined inventory](../out/scratch/terrain-r10/labels.tsv) for reviews 95 and 96 comes from a build of 73,740,318 unique triangles and 2,290,104 placements. It includes the new roof types, shutters, gates and stoa fill. The later re-cut of the upper packing stones was examined separately. The [floor check](../out/scratch/boundary96/inlets.log) repeated the isolated side-door survey against this assembly. All 261 openings contributed across 16,888 samples. The smallest leaf clearance was again 16 mm. This does not establish the seating of the top hinges.

The [first-hit table](../out/scratch/boundary96/angular.tsv) identifies 39 housing labels across the stills and housing probes, with adjacent cloth, effects and plants recorded separately. Repeat with `tests/houses.cpp`, options `--inlets` and `--panels`, on the same city cache. At 160 × 90, all 14,400 rays in each of the tighter pivot views land on `houses.shutter`. Even perfect coverage of this label leaves the upper bearing out of sight. To prove contact, carry a view from the sill along the hinged edge to the lintel, with enough room inside the opening to see the underside of the timber.

When repeating the [lens tests](evidence/optics.md), keep the same source, device, binary and cache for both frame orders. The [film driver](../src/film.cpp) and the [still driver](../src/main.cpp) initialise the sea soundings and timber associations at time zero with the film shutter before uploading the requested pose. The [hash comparison](../out/scratch/optics/final.txt) covers 431, 432 and 1295 in both orders and a separate still at 431. Check the [radius threshold](../out/scratch/optics/gates.txt) again if a lens, focus distance or image width changes. The current 180 active frames include 360–503 and 1260–1295.

### Distribution by shot

The [first six-way estimate](#the-occupied-district-and-the-second-timing-study) can be simplified to one contiguous job per device. Split at 216, 576, 864, 1296 and 1494. Keep 1296 at the head of its file for the cut on the strongest attack. The only division inside a shot now falls on beat 83 in the retreat over the theatre. Frame 1494 is 49.8 seconds from the beginning, or stereo pair 2,390,400. Do not split the soundtrack. Encode the whole score once per output and check the merged video against it.

For planning only, keep the sixteen weights above and substitute the [nine-frame trial](../out/scratch/optics/colour-C.log) at the six shared times. 108, 431, 432, 1295, 1296 and 1764 took 17.996, 9.507, 8.250, 10.903, 17.668 and 17.399 seconds each at 48 samples on the 4090. The two tests used different hosts and different versions of the city. These estimates include neither worker startup nor the encode and retrieval.

| Frames, end excluded | From the earlier 16 tests, seconds | Substituting six measurements, seconds |
| --- | ---: | ---: |
| 0–216 | 3,503 | 3,887 |
| 216–576 | 3,725 | 3,763 |
| 576–864 | 3,212 | 3,212 |
| 864–1296 | 4,065 | 4,057 |
| 1296–1494 | 3,121 | 3,221 |
| 1494–1800 | 3,579 | 3,851 |

The mixed estimate is 21,991 seconds, 6.11 GPU-hours, $5.44 at the observed $0.89/h rate. The slowest device would take about 68 minutes, or about 90 minutes at 64 samples under linear scaling. Refresh the full set after changes to sky, coast and scene. Verify the visual cut and continuous motion across every worker boundary with the same settings on both sides.

### Small figures, leaf edges and the frequency of the roof tiles

Compare [the clay views](../out/scratch/sampling100/clay-use.png) and [native details](../out/scratch/sampling100/clay.png) before [colour views](../out/scratch/sampling100/colour-use.png) and [details](../out/scratch/sampling100/colour.png). The upper row is the cut at 1296. The lower row is 108. The left detail in each pair shows the native 3840 × 2160 run. The right shows a 7680 × 4320 render reduced to the same delivery size. Both use 132,710,400 camera rays per neutral image and 398,131,200 per colour image. The larger render resolves materials with smaller pixel footprints. The sampling pattern and bounce filter also change. This is a comparison of the complete paths to delivery.

Use the [frozen driver and cache](../out/scratch/sampling100/inputs.txt) from the [stair tests](evidence/acropolis.md), with the initial-pose fix in `b719111`. The separate [revised temple feet](evidence/temple.md#east-temple--round-3) and the next changes to the wakes and pedestal are absent. Use 1296,108 in that order, seed 42, three bounces and denoising. Apply −0.70 EV in clay and zero in colour. The project's [linear sRGB box filter](../src/image.cpp) integrates four encoded source pixels after linearisation, then returns to sRGB. Use `analyze resize` to 3840 before `analyze crop`. Each detail covers 520 × 300 pixels. Start at (2120,1002) for the orchestra and (700,491) for the western wall.

| Setting | Seconds in the two-frame loop, including PNG | Orchestra luma, mean ± sd | Wall luma, mean ± sd |
| --- | ---: | ---: | ---: |
| [Native clay, 16](../out/scratch/sampling100/clay-native.log) | 37.492 | [155.38 ± 35.37](../out/scratch/sampling100/clay-native.txt) | 135.56 ± 30.19 |
| [Larger clay, 4](../out/scratch/sampling100/clay-tall.log) | 30.418 | [155.33 ± 35.44](../out/scratch/sampling100/clay-tall.txt) | 135.10 ± 30.34 |
| [Native colour, 48](../out/scratch/sampling100/colour-native.log) | 138.679 | [133.46 ± 28.83](../out/scratch/sampling100/colour-native.txt) | 108.34 ± 34.72 |
| [Larger colour, 12](../out/scratch/sampling100/colour-tall.log) | 130.163 | [133.12 ± 28.99](../out/scratch/sampling100/colour-tall.txt) | 108.16 ± 34.53 |

The RTX A4500 was shared for development. These timings omit resizing and startup and cannot be used to rank throughput across different hosts. Check the elbows and arms above the sunlit floor, short edges of the stairs, back wall, fine roof lines and leaf clusters along the tower. The changes in average display luma are all below half a code value.

### The departure of the gull

The [complete build](../out/scratch/union111/build.log) in review [108](LOG.md#108--the-occupied-harbour-and-the-ascent) used the [source list](../out/scratch/union111/inputs.txt) of `070280c`. Its 19 modules produced 34,450 meshes, 75,942,246 unique triangles, 2,282,503 instances, 317 people and 87 lamps. The [336 labels](../out/scratch/union111/labels.tsv) include the new gull spray assessed in [106](LOG.md#106--weight-transfer). The 246.528 s construction time excludes the compiler. The CUDA 12.8 build on an RTX 4090 at 450 W passed all five CTest cases and the PCM24 score check. Use this snapshot to estimate cost before the next water and shore changes.

The [lens survey](../out/scratch/union111/director.log) checked the 1,800 shutter centres, 15 moves and two holds in 676.955 s while other checks ran. Minimum clearance was .7587 m at 864. The [bowl alignment](../out/scratch/union111/sight_check.log) had all 9,747 hits and a maximum 0.173 px displacement over 21 marks, with [3,024 unobstructed rays](../out/scratch/union111/acropolis_check.log) through the market opening. The [market](../out/scratch/union111/market_check.log) test recorded .078 mm maximum drift of the red awning over 432 samples. [Quay](../out/scratch/union111/quay_check.log) sampling covers 181 instants. The [root survey](../out/scratch/union111/roots.log) found at most 16 mm of cover over 1,943 centres. All [62 court trees](../out/scratch/union111/vegetation_court.log) and [22 lane trees](../out/scratch/union111/vegetation_lanes.log) passed clearance checks. The [drain check](../out/scratch/union111/drains.log) visited 261 grates, minimum residual fall 15.8 mm. These checks cover sampled contacts and visibility. Construction grades come from independent inspection.

The [neutral plates](../out/scratch/assembly111/clay/) use 12 samples, −.70 EV, 1920 × 1080, seed 42 and three indirect bounces. Their [colour matches](../out/scratch/assembly111/colour/) use 32 samples at zero compensation. [Luminance and colour](../out/scratch/assembly111/stats.txt) below are measured on the source frames, before reduction to 400-pixel panels.

| Pair | Reference luma ± SD | Render luma ± SD | Reference / render mean HSV saturation in % |
| --- | ---: | ---: | ---: |
| [1](../out/scratch/assembly111/pair-1.png) | 100.28 ± 47.12 | 98.44 ± 43.63 | 40.60 / 41.06 |
| [2](../out/scratch/assembly111/pair-2.png) | 134.91 ± 54.62 | 135.74 ± 52.85 | 42.85 / 42.57 |
| [3](../out/scratch/assembly111/pair-3.png) | 119.44 ± 60.45 | 117.58 ± 57.59 | 43.84 / 43.46 |
| [4](../out/scratch/assembly111/pair-4.png) | 119.07 ± 53.37 | 117.78 ± 55.15 | 36.25 / 38.29 |
| [5](../out/scratch/assembly111/pair-5.png) | 134.93 ± 52.71 | 134.00 ± 51.96 | 30.86 / 34.39 |
| [6](../out/scratch/assembly111/pair-6.png) | 128.78 ± 61.25 | 127.73 ± 60.14 | 33.16 / 34.45 |
| [7](../out/scratch/assembly111/pair-7.png) | 112.00 ± 53.61 | 111.27 ± 52.37 | 40.11 / 38.41 |
| [8](../out/scratch/assembly111/pair-8.png) | 73.60 ± 39.09 | 72.39 ± 38.07 | 31.69 / 35.23 |

The [16 separate cost probes](../out/scratch/union111/colour.log) at 3840 × 2160 and 48 samples took 184.642 s in the loop and 197.671 s including startup, on a dedicated GPU with CPU surveys running concurrently. [Clay poses](../out/scratch/union111/clay.log) use the same shutter centres, ten samples at 1280 × 720. Take the [same frame weights](#motion-samples-at-release-resolution) as the earlier study. On this driver the number in the saved-file message can lag by one image because output is asynchronous. Read the frame line above each trace.

| Frames in order | Trace, filter and download in seconds |
| --- | --- |
| 108, 252, 324, 431 | 17.602, 7.464, 16.763, 9.258 |
| 432, 540, 648, 792 | 7.980, 11.292, 10.935, 11.578 |
| 936, 1068, 1206, 1295 | 13.064, 7.208, 7.710, 10.767 |
| 1296, 1512, 1620, 1764 | 17.813, 13.020, 3.119, 16.674 |

The weighted 22,047 s project to 6.12 GPU-hours and $5.45 at $0.89 an hour. Linear scaling to 64 samples gives $7.27. Splitting at 216, 576, 864, 1296 and 1494 gives six workloads of 3,802, 3,799, 3,242, 4,139, 3,268 and 3,797 seconds at 48 samples. Allow at least the 69 minutes for the longest job plus startup, encoding, transfer, verification and recovery. Recheck rates and the remaining budget before starting after approval.

The original development and lighting pods were lost during the operator interruption. The [proof audit](evidence/neutral.md#inventory-after-recovery) and [earlier rehearsal signature](../out/scratch/rough/signature.txt) survived. The binary scene caches and private scratch tools from those pods must be rebuilt from the corresponding source and instructions.

### Rebuilding on the A40

The [new host](../out/scratch/resume111/configure.log) reports a 46,068 MiB A40 with CUDA 12.4. The [rebuild](../out/scratch/resume111/compile.log) passed all five CTest cases in 4.67 s, measured the 48 kHz master again at −16.20 LUFS and −1.80 dBTP, then assembled the 19 modules in 206.088 s. The [inventory](../out/scratch/resume111/labels.tsv) contains 336 labels for 35,516 meshes, 82,923,520 unique triangles and 2,344,572 placements. These include 317 people and 87 lamps. [Camera list](../out/scratch/resume111/views.tsv) and [source hashes](../out/scratch/resume111/inputs.txt) refer to the initial cache on this machine.

The [sweep](../out/scratch/resume111/director.log) took 510.617 s with other work running. All 1,800 shutter centres, fifteen moves, the two holds and eight stills passed. Minimum clearance was 0.7587 m above the theatre revetment on frame 864. View 5 was 1.4403 m from the nearest bench. These measurements apply to the earlier lenses in [108](LOG.md#108--the-occupied-harbour-and-the-ascent).

The three new reviews share that starting point. Use the [wind test](evidence/vegetation.md#fruit-in-reverse-light--planting-inspection-8) at `ad1358b` for the additional angles in 111. The [focused hillside](evidence/theatre.md#final-fit-of-the-rock-and-earth) in 112 uses `36c4492` and changes the exposed rock around the banks. The [water review](evidence/sea.md#round-11--harbour-shallows-and-the-open-reach) in 113 uses the original assembly with the `c792f2f` kernels. The later bank and kernel changes need a new full build together before production.

## Reading reviews 90–113 against the inventory

The [336 labels](../out/scratch/resume111/labels.tsv) describe assemblies. A label can have multiple contacts and states. For example, resolving the lower bearing on an open door leaves the top hinge to be checked separately. Read this index alongside [the earlier index](#reading-reviews-4689) and the per-subject tables in the [review log](LOG.md). The last column names visible issues that still require work at this snapshot. These counts do not include separate lighting, optics, motion or edit tests.

| Prefix | Labels | Further reviews | Checks to carry forward |
| --- | ---: | --- | --- |
| terrain | 23 | 46, 60, 78, 96, 102, 107 | Erosion at roots, pinning between courses, slate shapes, parallel bed furrows and cape toes. |
| walls | 13 | 68, 109 | Meeting gap of shut leaves, underside of deck lid and rock at tower foot. |
| acropolis | 13 | 56, 74, 80, 99 | Load path through cut on turns, inner bearing and shoulder against the cliff. |
| temple | 10 | 65, 98 | Fruit membranes, carved horses, gestures under the moulding. |
| sculpture | 18 | 67, 103 | Flow of both carved shores, knees and garment pressure on seats. Hands under bronze passed at close range. |
| theatre | 12 | 54, 57, 75, 83, 100, 112 | Aisle edges, runnel and shelf bedding. Verify ensemble readability from above. |
| agora | 16 | 49, 105 | Splash at impact, gravel transitions at aprons, water feeds and bearing at the stoa. |
| harbour | 19 | 64, 86 | Shell cavities at waterline, overlapping stones on moles and landing scuffs. |
| ships | 22 | 48, 82, 104, 108 | Furled sail repeats, workboat fitting, freight chocks and landing shadow. |
| galleys | 8 | 63, 85, 108 | Crew variety, shoulder rotation, keel, bearings and slipway. |
| houses | 39 | 52, 69, 88, 95 | Unseen upper pivots, backing at plaster losses, bonding and roof variation. |
| potters | 30 | 47, 50, 55, 84 | Cistern outlet and pole, incremental gravel burial, crossing. |
| market | 28 | 49, 53, 77 | Weak movement of the red canopy, stripe fixings, load restraint. |
| vegetation | 13 | 59, 72, 89, 93, 104, 111 | Broken wood on both olives, roots and exposed fruit. |
| understory | 11 | 73, 89 | Soil between plants, cereal sheath, mastic and layers of cover. |
| animals | 11 | 70, 106 | Wing wrists, toes at water entry, sacks at pannier rims. |
| life | 20 | 53, 66, 91, 108 | Exchange after release, weight shift on deck, formation and response. |
| cloth | 10 | 55, 71 | Short rag, regular gusts on hems and response at loaded corners. |
| effects | 20 | 76, 88, 104 | Fire and wick at ignition, cooking coals, kiln and forge, repeated smoke. |

For `terrain.sea` follow 62, 79, 81, 90, 94, 101, 110 and 113. The section pairs in 94 address three hidden water contacts in 90. The exposed ridges at the island, offshore banding and trader wakes remain visible in 113. For the occupied lighting, lenses and cut compare 51, 57, 58, 61, 87, 92, 97, 100, 104 and 108 with the assembly studies. A successful clearance probe, colour match or projection test cannot raise a visual grade.

## The cast on the revised route

The [build at 6f042d8](../out/scratch/ensemble/compile.log) includes the new cameras, cast, housing, hillside and water. The five tests passed in 4.78 s. The city took 203.725 s to build on the A40 host. Its [336 labels](../out/scratch/ensemble/labels.tsv) cover 35,587 meshes, 84,136,092 unique triangles, 2,363,748 placements, 87 lamps and 358 people. See [inputs](../out/scratch/ensemble/inputs.txt) and [cameras](../out/scratch/ensemble/views.tsv).

The [continuous sweep](../out/scratch/ensemble/director.log) sampled all 1,800 shutter centres in fifteen moves, including the two holds, the eight still cameras and 51 rays at the gateway. The closest object to a still lens was a bench in view 5 at 0.8834 m. Frame 864 clears the revetment by 0.7587 m. The traveller comes within 5.695 m at 1151 but the entire figure has already exited at lower left. Its [projected bounds](../out/scratch/life-r5/entry.txt) intersect the image no closer than 9.155 m. In the [contact test](../out/scratch/ensemble/city.log) the closest potentially visible face across the cast is the leader at 9.064 m. [Adjacent frames](../out/scratch/director-r6/transition.log) no longer show a spike in mean luma at 1066–1067. Check again at rehearsal density.

| Question | Independent checks against this assembly |
| --- | --- |
| Does the reveal still register? | [9,747 rays](../out/scratch/ensemble/sight_check.log) with no misses and 21 marks within 0.173 px. [Market to temple](../out/scratch/ensemble/acropolis_check.log) clear of the acropolis across all 3,024 rays. |
| Where can the cast work? | [Quay](../out/scratch/ensemble/quay_check.log) sampled at 181 times. The lowest box clearance to cloth was 0.1137 m. The [cart, shade and produce](../out/scratch/ensemble/market_check.log) were checked before the next fabric revision. |
| Does planting interrupt the shot? | [Olive foot](../out/scratch/ensemble/vegetation_foot.log), [island window](../out/scratch/ensemble/vegetation_spur.log), [62 crowns](../out/scratch/ensemble/vegetation_court.log), [line clearance](../out/scratch/ensemble/vegetation_lanes.log) and [workshop shade](../out/scratch/ensemble/vegetation_shade.log). The bough stays out of the reflection. |
| Are the moving leaves and drains supported? | The subsequent [9,386 bearings](../out/scratch/houses-r6/bearings.txt) and [84 outlets](../out/scratch/houses-r6/outlets.txt) passed their contact and fall probes. See review 116 for the remaining visible issues. |

For review of small actions use [the unpainted views](../out/scratch/sight116/clay/) first, then [the colour views](../out/scratch/sight116/colour/). These are windows into diagnostic 3840 × 2160 test frames at 12 and 40 samples respectively, three indirect bounces, seed 42. The reduced context sheet pairs 1 with 5, 8 with 1296 and 719 with 720. The crops retain the source pixel size. Waterfront and crew show the two depths of view 1. Dusk shows the central berth from view 8. Company shows the floor of 5 and bowl the reverse above it at 1296. Gesture stacks 719 above 720 at equal scale. The widths differ from the reduced panels in 115. Keep both records to distinguish the limits of the animatic from those of the underlying poses.

## Rehearsal at 2c913fc

[Host and toolchain](../out/scratch/rehearsal/configure.log) · [C++ and CUDA inputs](../out/scratch/rehearsal/inputs.txt) · [Tests and score](../out/scratch/rehearsal/compile.log) · [Scene](../out/scratch/rehearsal/city.log) · [Inventory](../out/scratch/rehearsal/labels.tsv) · [Cameras](../out/scratch/rehearsal/views.tsv)

This is the first full rehearsal with the occupied harbour, improved water, new gateway move and market exchange. Use the sources at `2c913fc`. The 4090 host compiled with CUDA 12.8 for architecture 89. The five CTests passed in 2.52 s. The score test measured −16.20 LUFS, −1.80 dBTP and peak pair 2,074,148 as before. The nineteen modules took 122.497 s to build on this host. The assembly contains 48,137 meshes, 85,471,142 unique triangles, 2,376,350 instances, 4,723,153 top-level nodes, 94 lamps, 54 plumes and five wakes. The 336 inventory labels are unchanged. The additional meshes include the separately moving pieces of the two shades. The cast remains at 358. Trace inputs include both the cache digest `181b7ef8183b22e6` and the renderer digest `b8d2629c0de85e13`.

The [neutral inspection](../out/scratch/rehearsal/clay.log) used 45 individual poses at 960 × 540, nine samples, −0.70 EV, three bounces, seed 42. In [one](../out/scratch/rehearsal/clay-1.png), [two](../out/scratch/rehearsal/clay-2.png) and [three](../out/scratch/rehearsal/clay-3.png), each row is one move, showing its entry, an interior sample and its last frame. Use these before colour. Retain the [first rehearsal](../out/scratch/rough/review.mp4) for comparison. Its hash is in the [earlier record](../out/scratch/rough/signature.txt), which records its original path.

All six assembly tests passed with that renderer and cache. The composition sweep ran from 05:39:17 to 05:46:31 UTC with the 20-sample rehearsal in flight.

| Probe | Result |
| --- | --- |
| [Fire and supports](../out/scratch/rehearsal/effects_check.log) | First non-flame surface at or above the base of all 627 tongues. At four sampled times maximum base motion 0.0666 mm. |
| [Quay](../out/scratch/rehearsal/quay_check.log) | At 181 times, people and loads kept 0.1600 m from tripods and 0.1601 m from bowls. |
| [Moving shade](../out/scratch/rehearsal/market_check.log) | Both sightlines clear. Passage from X −11.508 to −8.367. Largest seam difference 1.419 mm with mean horizontal hem ranges of 515 and 305 mm. |
| [Temple](../out/scratch/rehearsal/acropolis_check.log) | All 3,024 rays clear of the acropolis. |
| [Theatre](../out/scratch/rehearsal/sight_check.log) | 9,747 hits in 9,747 rays. Largest registration error 0.173 px. |
| [Director](../out/scratch/rehearsal/director_check.log) | All 1,800 shutter centres, 15 moves, two holds and 51 gate rays passed. Minimum 0.7587 m at 864. Nearest still clearance 0.8834 m at 5. |

This snapshot includes the changes reviewed in [118](LOG.md#118--across-the-thwarts), [119](LOG.md#119--gusts-above-the-stalls) and [120](LOG.md#120--fuel-under-the-flame). It predates the water exclusion inside the small boats and the second quay transfer. At this snapshot the low soles can be awash inside the hull, particularly in the inspection view of the forward jars. Check the revised hull sections before approving a master.

### The second recorded cut

The [complete low-resolution movie](../out/scratch/rehearsal/review.mp4) runs 60 s at 960 × 540, with colour at 20 samples and the same seed, shutter and three bounces as the neutral check. The [render](../out/scratch/rehearsal/render.log) used 918.343 s from the first frame through the last PNG and 924.663 s overall. The [restart](../out/scratch/rehearsal/resume.log) verified all 1,800 existing frames in 27.257 s and wrote none. The [sequence scan](../out/scratch/rehearsal/checks.log) found no errors and no frames flagged for review across all 14 planned cuts.

[One](../out/scratch/rehearsal/colour-1.png), [two](../out/scratch/rehearsal/colour-2.png) and [three](../out/scratch/rehearsal/colour-3.png) follow the neutral sheets. Read the [measurements](../out/scratch/rehearsal/metrics.tsv) alongside the following details. Mean absolute change is measured on the three RGB channels in 8-bit code values from the frame immediately before the numbered frame.

| Event | Neutral | Colour | Change |
| --- | --- | --- | --- |
| Sealed to open clay, 431–432 | [Upper row](../out/scratch/rehearsal/clay-rims.png) | [Upper row](../out/scratch/rehearsal/colour-rims.png) | 3.71 to 52.92 |
| Answer in red, 719–720 | [Both cues](../out/scratch/rehearsal/clay-call.png) | [Both cues](../out/scratch/rehearsal/colour-call.png), [approach and exit](../out/scratch/rehearsal/reply.png) | 6.66 to 60.55 |
| Gateway, 1008, 1068, 1151, 1152 | [Track](../out/scratch/rehearsal/clay-gate.png) | [Track](../out/scratch/rehearsal/colour-gate.png), [1064–1071](../out/scratch/rehearsal/passage.png) | 12.80 at 1066, 12.52 at 1067 |
| Bronze to theatre, 1295–1296 | [Lower row](../out/scratch/rehearsal/clay-rims.png) | [Lower row](../out/scratch/rehearsal/colour-rims.png) | 0.42 to 56.97 |

Frame 1066 in this rehearsal has a change in mean luma of +0.85 followed by −0.09 at 1067. The transient in the previous check is absent. The arm at 719 still merges with the far awning. Compare the next cast trial separately.

The [encode](../out/scratch/rehearsal/encode.log) used the in-project C++ YUV conversion, x264 at CRF 14 slow and AAC-LC stereo at 320 kb/s with [the master](../audio/score.wav). The [container check](../out/scratch/rehearsal/movie.txt) found 1,800 unique picture times and exactly 2,880,000 stereo sample periods from zero after accounting for 1,024 ticks of AAC priming. The new [signature](../out/scratch/rehearsal/signature.txt) matched the local 116,247,916-byte copy. These tests verify stream timing. They do not constitute a listening test.

### Matching the colours and pricing the edit

The [neutral views](../out/scratch/rehearsal/clay/) and [colour views](../out/scratch/rehearsal/colour/) contain plates for all eight cameras and two sheets of benchmark frames. Read plate 1 then 5, across then down. The underlying test plates were rendered at 1920 × 1080, [16 samples neutral](../out/scratch/rehearsal/clay-frames.log) then [48 in colour](../out/scratch/rehearsal/colour-frames.log), three bounces. The [statistics](../out/scratch/rehearsal/stats.txt) give these display luma values in 8-bit units. The reference is on the left of each pair.

| Pair | Target mean | Scene mean | Target σ | Scene σ |
| --- | ---: | ---: | ---: | ---: |
| [1](../out/scratch/rehearsal/pair-1.png) | 100.28 | 96.73 | 47.12 | 39.49 |
| [2](../out/scratch/rehearsal/pair-2.png) | 134.91 | 135.29 | 54.62 | 53.12 |
| [3](../out/scratch/rehearsal/pair-3.png) | 119.44 | 117.88 | 60.45 | 58.76 |
| [4](../out/scratch/rehearsal/pair-4.png) | 119.07 | 117.58 | 53.37 | 55.20 |
| [5](../out/scratch/rehearsal/pair-5.png) | 134.93 | 134.40 | 52.71 | 54.54 |
| [6](../out/scratch/rehearsal/pair-6.png) | 128.78 | 126.63 | 61.25 | 60.56 |
| [7](../out/scratch/rehearsal/pair-7.png) | 112.00 | 114.87 | 53.61 | 47.78 |
| [8](../out/scratch/rehearsal/pair-8.png) | 73.60 | 74.01 | 39.09 | 36.02 |

The largest departures are in the two deep panoramas. Compare their separation of buildings, mountains and water by eye. Agreement on brightness alone tells little about whether the materials or the occupied spaces hold up.

For time estimates see the [neutral poses](../out/scratch/rehearsal/clay-cost.log) at 1280 × 720 and 12 samples and [isolated colour timings](../out/scratch/rehearsal/colour-cost.log) at 3840 × 2160 and 48 samples. These are single test exposures across the edit. They use three indirect bounces and the same shutter as the rehearsal. The sixteen test frames took 203.829 s in the loop and 210.526 s overall. The frame times below include the filter and download. Cache refit and PNG output overlap rendering.

| Frames | Measured seconds | Number represented |
| --- | --- | --- |
| 108, 252, 324, 431 | 18.624, 8.249, 19.369, 10.278 | 216, 72, 72, 72 |
| 432, 540, 648, 792 | 8.635, 12.776, 12.121, 12.601 | 72, 72, 144, 144 |
| 936, 1068, 1206, 1295 | 14.957, 7.409, 8.271, 11.532 | 144, 144, 108, 36 |
| 1296, 1512, 1620, 1764 | 20.579, 14.858, 3.441, 19.247 | 144, 144, 72, 144 |

The weighted 24,504 s correspond to 6.81 GPU-hours and $6.06 for tracing at $0.89/h on this type of host. After approval, six equal-speed workers split before 216, 576, 864, 1296 and 1494 would take about 4,023, 4,270, 3,560, 4,529, 3,766 and 4,357 s respectively. The last boundary is within the continuous reverse and requires matching camera evaluation, world digest, settings and presentation times. The longest workload takes 75.5 min before overhead. Adding 15–25 min per host gives a planning range of 91–101 min and $7.39–$8.28. Availability, transfer and changed geometry are further uncertainties. If needed, linear sample scaling projects $5.05 for tracing at 40 samples or $4.54 at 36. Recheck the budget and benchmark before choosing a rate. Keep the whole 60 s and 3840 × 2160 frame size.

## Bearing and clearance after the second transfer

Use `da0d755` to reproduce the [next complete scene](../out/scratch/life-r6/checks.txt), with the new [hull mask](evidence/ships.md#round-6--fractions-of-a-metre-at-the-waterline), [paired lifting bars](evidence/life.md#round-6--four-hands-on-the-lifting-bars) and [tree seats](evidence/vegetation.md#torn-limbs-and-rock-sockets--planting-inspection-9). All source hashes in the [original manifest](../out/scratch/life-r6/inputs.txt) agree with the workspace at that revision. The three extra files ending in `.cpp.part` are transient editor files retained on the studio machine. CMake only selects files ending in `.cpp` in that directory.

The build took 201.897 seconds and produced 48,164 meshes, 87,171,912 unique triangles, 2,385,014 placements and 94 lamps. Of the [338 labels](../out/scratch/life-r6/labels.tsv), the new ones are `life.giver` and `life.receiver`, both in review 124. The 358 people use 9,625 placements. The [quay](../out/scratch/life-r6/quay_check.txt) and [market](../out/scratch/life-r6/market_check.txt) probes cover separation from furnishings. The [load check](../out/scratch/life-r6/bearings.txt) samples the lifting cycle twelve times per frame. At least one worker holds both handles within 0.091 mm throughout that sampling. The nearest guarded head centre in view is 9.064 m from the lens at frame 857. The [traveller](../out/scratch/life-r6/entry.txt) is outside the frame on the turn.

The [camera sweep](../out/scratch/life-r6/director_check.txt) completed all 1,800 frames, both holds and 51 rays. The [separate registration check](../out/scratch/life-r6/sight_extra.txt) recorded all 9,747 intersections with maximum error 0.173 px over 21 marks. The [planting survey](evidence/vegetation.md#inspection-9-readings) includes this same check and the 138 root ends. These numbers refer to [these lenses](../out/scratch/life-r6/views.tsv), before the next harbour compositions.

## Reading reviews 114–127 against the inventory

Use the [inventory](../out/scratch/coast/labels.tsv) with the [earlier table of modules](#reading-reviews-90113-against-the-inventory). The number of labels under `life` went from 20 to 22. The other eighteen counts and label names are unchanged. These are the areas revisited since that table.

| Prefix | Reviews | What the images settle and what remains |
| --- | --- | --- |
| life | 115, 117, 124 | Both new workers show the transfer of weight at the same grips in 124. A single view of a loaded hand does not establish pressure through the palm. In 115 the small assembly picture at 1 could not resolve any group. The full-scale crop in 117 resolved the crew and stations but scored 2. Compare the later helm view and the red cue in 124. |
| houses | 116 | Head, shoe and swing visible in several installations. Earthen repairs, coating edges, fall and cover at the street approach remain uneven in quality. |
| ships | 118, 121 | See the gathered sail and lifting gear at the turn to evening. The water contacts all reached 4 in 121. Recheck the sharp upper joins of the freight jars and projecting oar ties. |
| market | 119 | Good bearing under the cart and wrapped loads. Uneven response to the wind and repeated hitches. Look for light through the madder shade. |
| effects | 120 | Wick and cup carry the flame, and the forge and kiln read clearly. Tips and smoke repeat. |
| vegetation | 125, 127 | The root tip test missed unsupported arches. Sections and profiles now show soil under the roots. Their exposed portions meet the trunk too abruptly. |
| galleys | 126 | Both sides of the slip, propped hull, rower grips and pivoting oars read. Shoulder rotation and creases in the tunic need another pass. |

Read 114 for the previous camera route and 122–123 for the full rehearsal, including shot-by-shot weaknesses. A pass in one view cannot cancel a lower score for a different use or a failure to see that action from another lens.

## The landing and the last stair

At `4746cf0` the [registered lenses](../out/scratch/coast/views.tsv) and the [full city](../out/scratch/coast/city.log) agree with these [source hashes](../out/scratch/coast/inputs.txt). The [build](../out/scratch/coast/compile.log) passed the five CPU tests and score check. The 19 modules took 213.638 s on the A40 host. The [inventory](../out/scratch/coast/labels.tsv) keeps all 338 previous names. This assembly contains 48,320 meshes, 88,758,704 unique triangles, 2,385,358 placements and 94 lamps. See [galley](evidence/galleys.md#round-5-panel-key), [roots](evidence/vegetation.md#inspection-10-sheets) and [composition](evidence/director.md#round-7--from-the-stern-to-the-landing) for the three component studies.

| Whole scene test | Result |
| --- | --- |
| [Root sections](../out/scratch/coast/vegetation_bearing.log) | Matches the isolated study. One outer sample over 10 mm on the spur, two on the hillside. Maxima 28.3 and 40.6 mm. |
| [Olive](../out/scratch/coast/vegetation_spur.log), [flame](../out/scratch/coast/effects_check.log) | No intrusion in the seven island and reflection checks. The tips move while the flame bases stay within a fraction of a millimetre. |
| [Market](../out/scratch/coast/market_check.log), [quay](../out/scratch/coast/quay_check.log), [summit](../out/scratch/coast/acropolis_check.log) | Tests passed. The protected sightline to the temple stays clear over 3,024 rays across 144 frames. |
| [Cast](../out/scratch/coast/heads.log), [traveller](../out/scratch/coast/entry.log) | 358 heads, 0.20 m guard. Closest in 5 at 9.232 m, in the moving shot at 9.064 m at 857. The traveller now clears the bottom edge at 1151 with 4.72% of frame height to spare. |
| [Sight](../out/scratch/coast/sight_check.log) | 9,747 of 9,747 rays hit the parapet. Maximum registration error 0.173 px. |
| [Sweep](../out/scratch/coast/director_check.log) | All eight views, 1,800 frames, 15 moves, 51 rays through the gateway and both holds passed. Closest point 0.7587 m at the revetment at 864. Nearest approach to the doorway 0.9424 m at 1052. Framing marks for the merchant, galley and high temple have minimum edge margins of 4.43%, 2.82% and 11.73%. |

The proof of motion is split across the [technical sweep](../tests/director.cpp) and [review 128](LOG.md#128--from-the-stern-to-the-landing). The visual review uses the previous placements and the same lenses. The placement changes concern the galley and two trees, reviewed in 126 and 127. Neither the clearances nor the framing tests settle the perceived speed at the entry or the cut to the other end of the temple.

## The uphill street in the complete town

[Inputs](../out/scratch/cityscape/inputs.txt) for `e6b642e` · [compile and tests](../out/scratch/cityscape/compile.log) · [cast and building records](../out/scratch/cityscape/city.log) · [inventory](../out/scratch/cityscape/labels.tsv) · [lenses](../out/scratch/cityscape/views.tsv)

The five CTest cases passed on the A40 host. The assembly took 226.250 s. It contains 48,512 meshes, 89,353,170 unique triangles, 2,400,481 placements, 358 people, 94 lamps and 340 labels. The additions are `theatre.climb` and `theatre.walk`, reviewed in 131. See 129 for the ground beneath the turns and 130 for the roofs.

The [cut through the bank](../out/scratch/cityscape/terrain-exit.log) clears 4,719 stations across 2.85 m. The [walking surface survey](../out/scratch/theatre-r7/access.log) continues into the street on 25 lines, 91 stations each. All 2,275 samples have support and overhead clearance from tree growth at the sampled time. The [surface survey](../out/scratch/cityscape/terrain-faces.log) registers 191, 96, 156 and 106 first hits on the temple in 1, 3, 8 and at frame 648 on a 320 × 180 grid. The stairs remain visible in all four. Check [the other sightlines](../out/scratch/cityscape/terrain-views.log) at 224 × 126. The [ascent](../out/scratch/cityscape/acropolis_check.log) records no obscured frames in 144. The [rim test](../out/scratch/cityscape/sight_check.log) places all 9,747 rays on the retaining wall. The maximum error over 21 marks is 0.173 px.

The [street test](../out/scratch/houses-r7/combined-clear.txt) clears all 46,107 samples to 2.14 m. [Roofs](../out/scratch/houses-r7/combined-outlets.txt) drain by gravity through 85 channels with a minimum drop of 79.86 mm. This measures clear paths. Runoff volume is unknown. [Seventeen lights](../out/scratch/houses-r7/combined-lamps.txt) sit on their sills. The [planting check](../out/scratch/houses-r7/court.txt) accepts all 62 crowns. Across [1,943 bases](../out/scratch/cityscape/terrain-roots.log), the greatest rise of added work is 16 mm. Both [ledges](../out/scratch/cityscape/vegetation_bearing.log) retain the air gaps in 127. The [olive](../out/scratch/cityscape/vegetation_spur.log) leaves the island and glint clear.

The [market](../out/scratch/cityscape/market_check.log), [working quay](../out/scratch/cityscape/quay_check.log) and [fire](../out/scratch/cityscape/effects_check.log) probes passed. Minimum distance to a [guarded head](../out/scratch/cityscape/heads.log) in view 5 is 9.225 m and in motion 9.064 m at 857. The [crossing](../out/scratch/cityscape/entry.log) and [full sweep](../out/scratch/cityscape/director_check.log) use the lenses in 128. All eight stills, 1,800 shutter centres, both holds and 51 gateway rays passed. Minimum eye clearance remains 0.7587 m at 864. The next camera study changes the market, court, dusk and theatre framing.

## A sightline above the steps

The full build at `c90b1ba` combines the foundations, cameras and olive study. The [input hashes](../out/scratch/steps/inputs.txt) matched the local checkout immediately after assembly. See the [compile, five tests and master check](../out/scratch/steps/compile.log), [build survey](../out/scratch/steps/city.log), [labels](../out/scratch/steps/labels.tsv) and [lenses](../out/scratch/steps/views.tsv). The A40 host built 48,495 meshes, 90,753,258 unique triangles, 2,399,625 placements and 94 lights in 217.322 s. The same 340 labels occur as at `e6b642e`. Each label suffix has a corresponding entry in its module evidence. That index locates the work. The review of each visible installation, contact and state still governs its grade.

| Whole city check | Reading |
| --- | --- |
| [Access](../out/scratch/steps/terrain-exit.log) and [growth](../out/scratch/steps/terrain-roots.log) | 4,719 points across the theatre track clear, maximum 16 mm rise under 1,943 tree bases. |
| [Surfaces](../out/scratch/steps/terrain-faces.log), [districts](../out/scratch/steps/terrain-views.log) | At 320 × 180 the temple takes 191, 99, 103 and 123 first hits in 1, 3, 8 and frame 648. Stair alone takes 139, 1,949, 62 and 1,739. |
| [Climb](../out/scratch/steps/acropolis_check.log) | 143 of 145 pairs meet the expected embedment directly. Two misses each have two neighbouring hits at 60 mm. Treads, gutters and doorway pass. All 3,024 market rays clear. Compare the apparent underside gap in 132. |
| [Sections](../out/scratch/steps/vegetation_bearing.log), [island window](../out/scratch/steps/vegetation_spur.log) | No positive gaps under 8,914 and 8,152 sampled outer columns. The glint and island remain clear at all seven times. See 134 for join quality. |
| [Wick](../out/scratch/steps/effects_check.log), [market](../out/scratch/steps/market_check.log), [quay](../out/scratch/steps/quay_check.log) | All three tests passed. The quay survey covers 181 states including both endpoints. |
| [Performers](../out/scratch/steps/heads.log), [crossing](../out/scratch/steps/entry.log) | 358 heads at centre and limits with a 0.20 m guard. Closest distance in 5 is 15.16 m and in 8 is 33.07 m. Closest in the edit is 9.064 m at 857. The last traveller exits left before 1151. |
| [Bowl](../out/scratch/steps/sight_check.log) | 9,747 hits from 9,747 rays. Maximum error 0.173 px across 21 registration marks. |
| [Two cuts](../out/scratch/steps/director_check.log) | 0.001 px error on both the greeting and the cornice at 3840 × 2160, projected size changes by factors of 1.250 and 3.282. Review 133 records the change of direction that remains. |

The [camera sweep](../out/scratch/steps/director_check.log) passed all eight views, 1,800 shutter centres, 15 moves, two holds and 51 rays through the gateway. Minimum clearance after the lens and shutter allowance was 0.6769 m at 1152 by the sacred olive and 0.7521 m at 1056 on the ascent. The market zoom evaluates the focal length once per frame. It omits up to [3.3 px](../out/scratch/director-r8/skyline.log) of outward blur at the horizontal edges at release resolution.

Use [128](LOG.md#128--from-the-stern-to-the-landing) and [133](LOG.md#133--gesture-and-direction) for the successive lens studies. The remaining exterior questions include the cliff aspect in 129, occupied upper rooms and bonded plaster in 130, seating and uphill access in 131, the third bearing and the two cliff seams in 132 and the olive bases and branch scars in 134. The far shots and the local tests have different limits. A clear silhouette from the water cannot tell whether the third course sits on stone.

## From shipping to the pottery and the offering bowl

The working town at `af67851` includes the shared freight kit, the new hand on the bronze and the workshop. [Source manifest](../out/scratch/earthen/inputs.txt) and [fresh compile with CTest](../out/scratch/earthen/compile.log). The [pottery build](../out/scratch/potters-r4/inputs.sha256) used the same source files. Ignore the five temporary paths ending in `.part` on that host. Neither CMake nor the local source tree includes those paths.

That [assembly](../out/scratch/earthen/city.log) took 197.839 s for 48,538 meshes, 91,776,356 unique triangles, 2,437,915 placements and 94 lights. The [inventory](../out/scratch/earthen/labels.tsv) keeps all 340 names. Five names gain bindings on cargo carriers, totalling 1,271 new placements across the agora, harbour, ships, houses and market. Extra ground detail adds 26,504 placements under `potters.grit` and 10,515 under `potters.yard`.

The [market](../out/scratch/earthen/market_check.log) and [cargo clearance](../out/scratch/earthen/quay_check.log) probes passed. The [theatre](../out/scratch/earthen/sight_check.log) takes all 9,747 rays with a peak registration error of 0.173 px. [The street survey](../out/scratch/earthen/houses-clear.log) found no low housing obstructions at 46,107 samples. The [roof test](../out/scratch/earthen/houses-outlets.log) found 255 of 255 clear paths through the kerb at 85 outlets. All [17 window lamps](../out/scratch/earthen/houses-lamps.log) have sill support.

A later [workshop correction](evidence/potters.md#round-4--wet-clay-axle-and-overflow) at `9ade61b` lowers the stones below the channel by 34 mm. Use [the later water study](../out/scratch/potters-r4/water.txt) for these joints. The [registered lenses](../out/scratch/earthen/views.tsv) in the earlier town predate the internal camera change. The final rehearsal needs the corrected bed.

### Freight across four districts

The [full town above](../out/scratch/earthen/labels.tsv) includes cargo in houses and both sides of the square. Follow the new shared kit from the five affected labels to its users. The ship and quay panels are in 135. [The district study](evidence/potters.md#round-4--wet-clay-axle-and-overflow) crops the shop trestle close under the pots. The views below include the feet, bracing and threshold.

| Sheet | First four panels | Second four panels |
| --- | --- | --- |
| [Counter clay](../out/scratch/earthen/clay/counter.png) · [colour](../out/scratch/earthen/colour/counter.png) | `agora-counter`, cradled cargo on the north counter | `agora-pottery`, sale pots with ring feet |
| [Stock clay](../out/scratch/earthen/clay/stock.png) · [colour](../out/scratch/earthen/colour/stock.png) | `houses-stock`, stand beside street drain | `market-freight`, packed and bare jars on display |
| [Restraint clay](../out/scratch/earthen/clay/restraint.png) · [colour](../out/scratch/earthen/colour/restraint.png) | `market-cargo`, restraints on cart | `potters-board`, outside trestle and board bearing |
| [Display clay](../out/scratch/earthen/clay/display.png) · [colour](../out/scratch/earthen/colour/display.png) | `potters-sales`, trestle with two people | `potters-shop`, relation to door, high landing and stairs |

Each group uses `-face`, `-oblique`, `-join`, `-detail` from the [registered poses](../out/scratch/earthen/views.tsv). Time zero, 1/60 s shutter, seed 42 and three bounces at 848 × 477 on an A40. The [initial survey](../out/scratch/earthen/trial.png) showed dark interiors. The [neutral set](../out/scratch/earthen/clay/) uses 11 samples and the [colour set](../out/scratch/earthen/colour/) uses 18. See batch0, batch1 and batch2 text files in each directory for the commands including local exposure adjustments. In order, the changes in stops were −0.5, +0.52 and +2.05 for neutral and +0.04, +1.15 and +2.75 in colour. The brighter last batch sacrifices detail outside the shade. Each study sheet is two columns at 397 pixels per panel.

## Reading reviews 128–141 against the inventory

The [inventory for the new rehearsal](../out/scratch/closing/labels.tsv) has 340 labels. The additions since [the earlier inventory](../out/scratch/coast/labels.tsv) are `theatre.walk` and `theatre.climb`. Use the [review log](LOG.md) for the clay and final results of each study. The observations below distinguish what works on screen from outstanding questions about the same objects in use.

| Subject | Reviews | What changed and what to check |
| --- | --- | --- |
| [Terrain](evidence/terrain.md), [climb](evidence/acropolis.md) | 129, 132 | The rebates take the returning stair. Look under landing three and across the join in the cliff. Some of the worn stone has straight furrows. |
| [Housing](evidence/houses.md) | 130 | The roof drains have fall and a route through the kerb. Check occupation of upper rooms, backing at damaged lime and the return into narrow openings. |
| [Theatre](evidence/theatre.md) | 131 | The climb and crosswalk connect the upper end with the tiers. The opening and repeated stair notches still stand out. |
| [Olives](evidence/vegetation.md) | 134 | Branches and seated roots carry the near views at the ridge. Wounds and transitions into the bole remain regular at close range. |
| [Freight](evidence/props.md) | 135, 138 | Follow the kit from ship and quay to cart, stalls and houses. The cages, stoppers and restraint read clearly. The handle roots and narrow ties show facets. |
| [Bronze and pediments](evidence/sculpture.md) | 136 | The hand visibly bears the dish. Look for the join at the index root, the carved wrists and bases under the reclining figures. |
| [Potters](evidence/potters.md) | 137, 138 | The wider inspection shows the feet of the stand and passage past it. The shape of the pots repeats. The wheel bearing and channel outlet need clearer functional detail. |
| [Cameras](evidence/director.md) | 128, 133, 139 | The east mole lines up the two bows and lamp trails. The western transfer is now seen behind a boat. The closer grip studies in 124 still describe the action. |
| [People](evidence/life.md) | 140 | The red leader cues four nearby performers and seven opposite. The first answer reads in view 5. Hands and elbows remain stiff and movement at the edge of the crowd needs separate evidence. |
| [Circuit](evidence/walls.md) | 141 | Under the tower the first courses take the grade. The hatch opens on a visible pin. The worn recess, gate clearance and vertical seams in the parapet remain weak. |

## Rehearsal at 968af6d

[Host and configuration](../out/scratch/closing/configure.log) · [Source hashes](../out/scratch/closing/inputs.txt) · [Build and tests](../out/scratch/closing/compile.log) · [Assembly](../out/scratch/closing/city.log) · [Labels](../out/scratch/closing/labels.tsv) · [Lenses](../out/scratch/closing/views.tsv)

CUDA 12.8, Release, sm_89, NVIDIA GeForce RTX 4090. All 88 build inputs in the manifest matched the Mac. Five CTests passed in 2.56 s. The C++ score check again measured −16.20 LUFS with −1.80 dBTP at the 43.2 s cut. Building all nineteen modules took 129.819 s. The [recorded cache](../out/scratch/closing/clay.log) has digest `cfd7929854162038` and this version of the film executable has digest `43e06dde0a5cc84e`.

There are 48,820 meshes with 92,450,269 unique triangles, 2,450,214 placements and 4,868,897 TLAS nodes. Lights number 94, smoke plumes 54 and wakes five. The cast includes 358 people in the life module in addition to the galley crews. There are 261 house plots. Relative to `af67851`, the six altered wall assemblies add 12,385 placements. Adjusting the chorus adds three and the changes to the floor remove 89. The same 340 labels remain. The workshop includes the lowered bed.

| Whole city test | Evidence |
| --- | --- |
| [Track](../out/scratch/closing/terrain-exit.log), [trees](../out/scratch/closing/terrain-roots.log), [house clearance](../out/scratch/closing/houses-clear.log) | All 4,719 samples along the theatre track within 3 mm. Maximum rise of ground work at 1,943 tree seats 16 mm. No low obstruction at 46,107 samples inside the streets. |
| [Drainage](../out/scratch/closing/houses-outlets.log), [lights](../out/scratch/closing/houses-lamps.log), [crowns](../out/scratch/closing/vegetation_court.log) | 255 paths through 85 roof outlets, least fall 79.86 mm. Seventeen seated lamp saucers and 62 clear court trees. |
| [Olives](../out/scratch/closing/vegetation_bearing.log), [hillside](../out/scratch/closing/vegetation_spur.log) | No gaps over 10 mm in the sampled outer columns. The two tower rays reach deck and gallery at 39.086 and 41.695 m. At all seven times, no branches in the glint or the island window. |
| [Distant targets](../out/scratch/closing/terrain-views.log), [cliff and temple](../out/scratch/closing/terrain-faces.log) | At 320 × 180 the temple receives 191, 99, 314 and 123 first hits in views 1, 3, 8 and frame 648. View 8 had 103 in the inner harbour study. |
| [Acropolis](../out/scratch/closing/acropolis_check.log) | 143 of 145 probes at the specified embedment. Two exceptions, each with two neighbouring hits at 60 mm. All 3,024 market rays clear of these works. See 132 for the visual failure at a landing. |
| [Square](../out/scratch/closing/market_check.log), [quay](../out/scratch/closing/quay_check.log), [fire](../out/scratch/closing/effects_check.log) | Both temple targets clear through moving shades. Maximum seam difference 1.419 mm. At 181 times the nearest box clearance from a person to the quay awning is 0.1137 m. The sampled flame roots drift at most 0.0666 mm. |
| [Chorus](../out/scratch/closing/city.log), [reverse](../out/scratch/closing/sight_check.log) | Nearest guarded head 9.064 m at 857. No misses across 9,747 rays at the reverse. Largest registration error 0.173 px over 21 marks. |
| [Camera sweep](../out/scratch/closing/director_check.log) | All eight stills, 15 moves, 1,800 shutter centres, both holds and 51 gateway rays passed. Tightest clearance after allowances 0.7521 m at 1056. Closest still camera 0.9606 m from the market shade in 3. |

Measured discrepancies in the palm, corner, bowl and yard matches are 0.001, 0.000, 0.017 and 0.013 px in a 3840 × 2160 projection. These are projected centres. At the fourth cut the apparent scale of the yard changes by a factor of 1.722. The jury in 139 noticed the sudden change around the aligned point.

## Eight studies and the first two edits

The [paired review](LOG.md#146--eight-views-of-melanthos) uses [16 clay samples](../out/scratch/closing/clay-frames.log) and [48 colour samples](../out/scratch/closing/colour-frames.log) per pixel, three indirect bounces and a stationary lens at time zero. All sixteen [1920 × 1080 files](../out/scratch/closing/proofs.sha256) matched the local hashes. See the [colour contact sheet](../out/scratch/closing/eight.png) and [full distributions](../out/scratch/closing/stats.txt). The largest mean luma difference occurs in the theatre, 5.69 below its reference on the 0–255 scale. Means alone conceal missing skyline, repetitive detail and the new proportion of sea in this view.

For playback the rehearsal uses 960 × 540, 28 samples, three bounces, denoising, seed 42, a 180° shutter and the score mapped in [bars and frames](../audio/score_map.md). [Rebuilding the master](../out/scratch/closing/master.txt) produced the exact bytes in `audio/score.wav`. In each edit the [C++ sequence tool](../src/sequence.cpp) reads the 1,800 RGB images, checks the cuts and holds and converts the frames to 4∶2∶0 for the external H.264 and AAC encoder. The [movie checker](../src/sequence_mp4.cpp) validates the packet and edit tables. This does not include decoding every encoded sample or auditioning the mix.

| Cut | Source and validation | Changed frames and review |
| --- | --- | --- |
| [First](../out/scratch/closing/review.mp4) | `968af6d` · [render](../out/scratch/closing/render.log) · [restart](../out/scratch/closing/resume.log) · [sequence](../out/scratch/closing/checks.log) · [container](../out/scratch/closing/movie.txt) · [hash](../out/scratch/closing/signature.txt) | 1,800 frames in 1,306.34 s including setup. The restart read and verified all 1,800 receipts in 27.70 s. The plinth stays below the frame for much of the approach to the bowl. |
| [Second](../out/scratch/revision/review.mp4) | `a4a04ae` · [inputs](../out/scratch/revision/inputs.txt) · [tests](../out/scratch/revision/compile.log) · [sweep](../out/scratch/revision/director_check.log) · [render](../out/scratch/revision/colour.log) · [restart](../out/scratch/revision/resume.log) · [sequence](../out/scratch/revision/checks.log) · [container](../out/scratch/revision/movie.txt) · [hash](../out/scratch/revision/signature.txt) | Replaced the lens motion between the cornice and dish. [106 images](../out/scratch/revision/different.txt) differ from 1153 through 1258. Rendered 1151–1260 in 106.88 s. All 108 inside the shot verified on restart. |

All 88 source hashes in the second manifest match the first except `src/world/cameras.cpp`. The assembly, placements and numbered views stay fixed. The movie takes its motion from the executable. The [first comparison](LOG.md#142--a-beat-with-the-full-figure) found the missing plinth. The [follow-up](LOG.md#144--a-longer-approach-to-the-hand) led to the longer push in the second edit. The camera slows into the 18-frame beat centred on 1224. The review of [all the joins](LOG.md#145--the-full-scored-edit) gives the move 4/5 with a remaining concern in the detail shot immediately afterwards. See [native views](LOG.md#147--native-detail-during-travel) and [supports](LOG.md#148--supports-from-porch-to-plinth) for the dark gaps under the pedestal, the sole and the grip.

The [per-frame measurements](../out/scratch/revision/metrics.tsv) flag possible flashes at 1049 and 1062 and changes in brightness at 1058 and 1070. Across [1044–1058](../out/scratch/revision/gate1044.png) and [1059–1073](../out/scratch/revision/gate1059.png), the sides of the entrance and then the lintel cross the frame with the sunlit court still visible. See 145 for the independent reading. The 14 scheduled cuts pass. The original and revised checks report the same four warnings and no errors.

## Market and offering in the scored animatic

[Screening copy](../out/final/melanthos_animatic.mp4) · [Fifteen moments](../out/scratch/shutter-cut/arc-colour.png) · [Cue sheet](../audio/score_map.md) · [Exact path](COMPOSITION.md)

**Market.** [The new movement](evidence/director.md#round-11--the-raised-hand) at `fbf51ca` changes only the camera source in the [88 inputs](../out/scratch/market-cut/inputs.txt). The [five tests](../out/scratch/market-cut/compile.log) and [all-frame survey](../out/scratch/market-cut/director_check.log) passed. Clearance at frame 576 was 0.9586 m. The camera reaches 1.403 m/s, turning at up to 9.8°/s. The shift puts the palm over clear earth on every one of 450 sampled rays. At 719/720 its centre moves 0.002 px against a 4K frame, changing local scale by 1.261. The minimum moving clearance remains 0.7521 m, on the gateway track. See [the signal](LOG.md#149--above-the-produce-stall) and [the response](LOG.md#150--from-the-lane-to-the-reply).

Replacing [575–720](../out/scratch/market-cut/colour.log) took 95.78 s. Both adjacent images match. The [restart](../out/scratch/market-cut/resume.log) verified all 144 in the shot and [71 files](../out/scratch/market-cut/different.txt) changed from 649 to 719. The [third edit](../out/scratch/market-cut/review.mp4) passed the [frame checks](../out/scratch/market-cut/checks.log) with the same four flags and the [container check](../out/scratch/market-cut/movie.txt). The [original hash](../out/scratch/market-cut/signature.txt) now applies to this archived copy.

**Offering.** The [shutter change](evidence/director.md#round-12--the-offering-shutter) at `4b08a3a` affects the film driver and one header comment in the [manifest](../out/scratch/shutter-cut/inputs.txt). No camera position, velocity or cut changed. The full sweep retains the longer shutter as a conservative bound. All [five tests](../out/scratch/shutter-cut/compile.log) passed. For the rehearsal render use 48 samples on 1152–1259 at 1/90 s, 28 on all others at 1/60 s, with the same denoising, seed, bounces and colour settings as the first cut. The higher sample count reduces noise at moving edges in this section. [All 108 images](../out/scratch/shutter-cut/different.txt) in the shot changed. The [render](../out/scratch/shutter-cut/colour.log) took 84.79 s including setup. The [two neighbours](../out/scratch/shutter-cut/boundary.log) matched the preceding edit and [all 108 verified on restart](../out/scratch/shutter-cut/resume.log). See [151–153](LOG.md#151--three-exposures-of-the-same-turn) for the comparison and effect on detail.

**Reproduction check.** The [last executable](../out/scratch/shutter-cut/crosscheck.log) independently reproduced 58 PNGs byte for byte in two new sessions, using a different frame order. These include the endpoints and middle sample of all 15 shots, the changes in the market, the four flagged frames, the turn at the temple and the last hold. The scene was the same cached city throughout. The director calls for each frame come from the executable. The resume receipt depends on both binary and scene. For a new full run, generate the whole sequence with one version. The test above only reused RGB after checking which frames were affected.

**File checks.** The [last source check](../out/scratch/shutter-cut/checks.log) gives zero errors across 1,800 PNGs with the same four [measurements for review](../out/scratch/shutter-cut/metrics.tsv) and no new flags. [Encoding](../out/scratch/shutter-cut/encode.log) used the C++ YUV conversion, BT.709 coefficients and sRGB transfer, H.264 CRF 14 slow and 320 kb/s stereo AAC. The [MP4 tables](../out/scratch/shutter-cut/movie.txt) describe 1,800 video packets and 2,814 AAC packets. After the leading edits each track covers exactly 60 seconds. [SHA-256](../out/scratch/shutter-cut/signature.txt) matched the transferred 108,648,360-byte file. The stereo master is 17,280,044 bytes and still matches the regenerated score. Source frames, timing, container metadata and hashes were checked. The encoded streams were not fully decoded or auditioned.

## 4K estimate for the current edit

These timings are from isolated poses on the closing 4090 at 3840 × 2160, 36 colour samples, three indirect bounces, denoising and seed 42. They measure the reported per-frame trace and postprocess time. Take the unchanged poses from [the first 16](../out/scratch/closing/colour-cost.log), the mean of [the two market poses](../out/scratch/market-cut/colour-cost.log) and the [six gateway and court exposures](../out/scratch/shutter-cut/colour-cost.log) from the last build. The interval durations are weights, including a split between the two ends of the reverse. They are not additional cuts. The film has 1,800 frames.

| Frames represented | Sample | Count | Seconds each | Weighted seconds |
| --- | --- | ---: | ---: | ---: |
| 0–215 | 108 | 216 | 13.676 | 2954.02 |
| 216–287 | 252 | 72 | 6.046 | 435.31 |
| 288–359 | 324 | 72 | 15.895 | 1144.44 |
| 360–431 | 431 | 72 | 7.538 | 542.74 |
| 432–503 | 432 | 72 | 6.764 | 487.01 |
| 504–575 | 540 | 72 | 9.625 | 693.00 |
| 576–719 | 648 and 719 | 144 | 8.973 | 1292.11 |
| 720–863 | 792 | 144 | 9.077 | 1307.09 |
| 864–1007 | 936 | 144 | 11.122 | 1601.57 |
| 1008–1037 | 1008 | 30 | 7.043 | 211.29 |
| 1038–1067 | 1038 | 30 | 7.310 | 219.30 |
| 1068–1151 | 1068 | 84 | 5.303 | 445.45 |
| 1152–1199 | 1188 | 48 | 6.344 | 304.51 |
| 1200–1214 | 1206 | 15 | 5.503 | 82.55 |
| 1215–1232 | 1224 | 18 | 4.902 | 88.24 |
| 1233–1259 | 1251 | 27 | 5.556 | 150.01 |
| 1260–1295 | 1295 | 36 | 8.452 | 304.27 |
| 1296–1439 | 1296 | 144 | 15.262 | 2197.73 |
| 1440–1583 | 1512 | 144 | 11.046 | 1590.62 |
| 1584–1655 | 1620 | 72 | 2.513 | 180.94 |
| 1656–1799 | 1764 | 144 | 13.508 | 1945.15 |
| Total | 22 poses | 1,800 | 10.099 | 18,177.34 |

That is 5.049 GPU-hours at the sampled rate, $4.49 at $0.89 per hour. The split points below name the first frame on each worker. Assume workers are stopped as soon as their sections are safe and allow 15–25 extra billed minutes on each for provisioning, build, assembly, refits, I/O, checks, transfer and encoding. Elapsed estimates assume concurrent availability, overlap of refits and writes with tracing, and enough transfer capacity for the output. A slow serial merge, a failed host or more samples could exceed this allowance.

| 4090 workers | Starts | Trace seconds by worker | Estimated elapsed | Total GPU charge |
| ---: | --- | --- | --- | --- |
| 4 | 0, 288, 792, 1296 | 3389, 4813, 4061, 5914 | 114–124 min | $5.38–5.98 |
| 5 | 0, 216, 648, 1008, 1440 | 2954, 3949, 3555, 4003, 3717 | 82–92 min | $5.61–6.35 |
| 6 | 0, 216, 576, 864, 1296, 1494 | 2954, 3302, 2599, 3407, 2794, 3120 | 72–82 min | $5.83–6.72 |

These are projections for the film after approval. Additional art, stills and review passes cost extra. The prices assume comparable GPUs and exclude the guard reserve. Follow the [operator process](../ops/README.md) and keep frame sequences off the Mac. On a new host rebuild the scene cache from source. The comparison views and all MP4s named above live under the local ignored output tree. Preserve it alongside the Git history.
