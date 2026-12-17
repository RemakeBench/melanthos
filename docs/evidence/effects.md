# The repair fire, hearths and evening lamps · Round 1

[Construction and cameras](../../src/world/effects.cpp) · [Inventory](../../out/scratch/effects-r1/labels.tsv) · [Camera table](../../out/scratch/effects-r1/views.tsv) · [Clay sheets](../../out/scratch/effects-r1/clay/) · [Colour sheets](../../out/scratch/effects-r1/colour/)

## How to read the evidence

Use the complete city on the dev RTX A4500, renderer seed 42, effects seed `0xcbad749a`, time 0 s, centred shutter of 1/60 s, three indirect bounces and normal denoising. Build with `ops/remote` and `flock build/build.lock cmake --build build -j10`. Save `--cache build/effects-r1/city2.bin --inventory out/scratch/effects-r1/labels.tsv --list-cameras out/scratch/effects-r1/views.tsv`. The inspection passes share that cache. Use the same seed, geometry, clocks and named cameras in both. Render clay first with `--clay`. See the [build](../../out/scratch/effects-r1/build.log), [tests](../../out/scratch/effects-r1/tests.log), [clay log](../../out/scratch/effects-r1/clay.log) and [colour log](../../out/scratch/effects-r1/colour.log).

In each pass a sheet name such as `bellows` means `out/scratch/effects-r1/clay/bellows.png` and `out/scratch/effects-r1/colour/bellows.png`. Read in rows of two, A–B on top, C–D below, then E–F and G–H if present. Panels are full frames resized with `build/analyze sheet`. For each camera stem append `-face`, `-oblique`, `-join`, `-detail` in A–D order. All camera names include the `effects-` prefix except the numbered shots.

| Inventory label | Object and use | Construction or bearing | Camera stem | Sheet and panels in both passes | Numbered context at 0 s |
| --- | --- | --- | --- | --- | --- |
| `effects.tripod` | Bronze stand for a public fire | Three broad feet, lower hoop and double studs at the collar | `effects-tripod` | tripod A–D | 8 |
| `effects.brazier` | Lift-out bowl | Returned lip, pinned ears with loose handles, charred olive wood over ash | `effects-brazier` | brazier A–D | 8 |
| `effects.quay-fire` | Nine dusk fires | Fuel to flame, changing reflection, thin smoke at the bowl | `effects-quay` | quay A–D, flicker A–B and G–H | 6, 8 |
| `effects.gate-fire` | Two fires on each side of the processional route at different elevations | Smaller tripods seat on the four marble pedestals | `effects-gate`, `effects-porch` | gate A–D, porch A–D | 3, 8 |
| `effects.lamp` | Wheel-thrown lamp with slip decoration | Drawn spout, thumb loop, open well, three strands of flax curled over the lip | `effects-lamp`, `effects-window` | lamp A–D, window A–D, hours A–B | 2, 8 |
| `effects.saucer` | Dish beneath the oil | Circular seat, raised rim and clearance to board or stone | `effects-lamp`, `effects-naos`, `effects-window` | lamp A–C, naos A–D, window B–C | 2, 8 |
| `effects.wick` | Light on the charred tip | Affine animation fixed at the wick. Three lights burn through the day inside the temple | `effects-lamp`, `effects-naos`, `effects-window` | lamp B–D, naos A–D, window C–D, flicker C–D | 2, 8 |
| `effects.stand` | Pottery support in the square and house courts | Wide bell foot, narrow hollow shaft and raised lip to hold the saucer | `effects-stand`, `effects-home` | stand A–D, home A–D | 3, 8 |
| `effects.forge` | Repair hearth on the inner apron | Four courses around a refractory bed, paired pipe entries and spilled charcoal | `effects-forge` | forge A–D | 1, 8 |
| `effects.bellows` | Two bag bellows feeding the fire | Stitched hides close between rails. Check shoulder on sill and binding over clay outlet | `effects-bellows` | bellows A–D | 1 |
| `effects.bench` | Support for vessels and tools | Joined timber, lower braces, feet on the paving | `effects-bench` | bench A–D | 1 |
| `effects.repairs` | Bronze vessels and tools | Hammer head, grips, formed edges and riveted patch | `effects-repairs` | repairs A–D | 1 |
| `effects.forge-fire` | Open working fire | Rising tongues between chunks of charcoal | `effects-forge` | forge A–D, plumes E–F | 1, 8 |
| `effects.kiln` | Two pottery fireboxes | Banked coals behind the stoking opening beneath the real flue | `effects-kiln` | kiln A–C, potters B, firebox | 4 |
| `effects.kiln-fire` | Flames at the kiln mouths | Coals below, smoke exits above | `effects-kiln` | kiln A–D, plumes G–H, potters B, flues A–D, vents A–D | 4 |
| `effects.coals` | Twelve cooking fires | Fractured fuel below the stone ring or at the base of the split wood | `effects-hearth` | hearth A–D, potters A | 1, 4, 7 |
| `effects.hearth-fire` | Cooking flames | Interleaving roots, narrow convection column above | `effects-hearth` | hearth A–D, plumes C–D, potters A | 1, 4, 7 |
| `effects.altar` | Hot fragments in the sanctuary fire bed | Seated among charcoal and charred kindling inside the rim | `effects-altar` | altar A–D | 2 |
| `effects.altar-fire` | Small flame in the altar ash | Brightest at the heart, tapering into light smoke | `effects-altar` | altar A–D, plumes A–B, flicker E–F | 2 |

## Effects without placement labels

| Sheet and panels | Cameras in order | What to follow |
| --- | --- | --- |
| city-a A–D, city-b A–D | `1`, `2`, `3`, `4`, then `5`, `6`, `7`, `8` | Numbered contexts. Use the smaller studies to resolve the fittings and the flame roots. |
| special A–F | `effects-town-gold`, `effects-town-hill`, `effects-town-gateway`, `effects-town-water`, `effects-town-alley`, `effects-town-deck` | Revised western eye, smoke above the houses, pools of light at the climb, reflected quay lamps, light beyond the shutters and eastern deck traffic |
| hours A–D | `effects-nozzle-day`, `effects-nozzle-dusk`, `effects-bowl-day`, `effects-bowl-dusk` | Clay retains the moving envelopes. In colour the public braziers and open-air lamps are lit at dusk only. Check the braid beneath the flame. |
| courts-a A–F | `effects-court--88`, `effects-court--43`, `effects-court--138`, `effects-court--58`, `effects-court-20`, `effects-court--163` | Rising smoke above the northern and western courts and one eastern house |
| courts-b A–F | `effects-court--80`, `effects-court-182`, `effects-court-129`, `effects-court-36`, `effects-court-94`, `effects-court-110` | Cooking smoke above the remaining courts, ending with the two on the potters’ stair |
| potters A–B | `effects-potters-fire`, `effects-potters-kiln` | Split wood under the cooking fire and the lower kiln seen from its stoking side |
| firebox | `effects-kiln-join` with `--pos 107.584,20.081,30.349 --target 106.97,19.929,30.223 --vfov 48` | A closer eye through the mouth of the upper kiln |
| flues A–B | `effects-kiln-oblique` with `--pos 102.2,25.3,31.4 --target 106.52,22.77,30.08 --vfov 60` | Upper kiln with lighting 1 and 8 |
| flues C–D | `effects-kiln-oblique` with `--pos 101.8,20.1,95.3 --target 96.71,17.54,93.71 --vfov 60` | Lower kiln with lighting 1 and 8 |
| vents A–B | `effects-kiln-detail` with `--pos 109.21,22.41,31.08 --target 106.58,21.49,30.16 --vfov 39` | Upper vent at 0 and 0.46 seconds |
| vents C–D | `effects-kiln-detail` with `--pos 94.7,17.0,94.73 --target 97.42,16.04,93.71 --vfov 39` | Lower vent at 0 and 0.46 seconds |
| night | `8` | Unscaled evening view from city-b D |
| plumes A–H | `effects-plume-altar`, `effects-plume-court`, `effects-plume-forge`, `effects-plume-kiln` | One camera per row at 0 and 1.27 seconds. Follow rolls in the rising columns. The wind carries them towards negative X and Z. |
| flicker A–H | `effects-quay-detail`, `effects-window-detail`, `effects-altar-join`, `effects-town-water` | One camera per row at 0 and 0.23 seconds. Compare flame silhouette, spill onto the sill and breaking reflections in the sea. |

## Settings by sheet

| Sheets | Original and panel size in pixels | Clay samples and EV | Colour samples and EV |
| --- | --- | --- | --- |
| city-a, city-b, special | 1440 × 810 to 720 × 405 | 10, −0.67 | 22, 0 |
| tripod, brazier, quay, forge, bellows, bench, repairs, altar, plumes, courts-a, courts-b, hours C–D | 1040 × 585 to 576 × 324 | 10, −0.67 | 22, 0 |
| stand, home, gate, potters A | Same | 16, +1.2 | 32, 0 |
| kiln A–B and D, hearth, porch, window A | Same | 16, −0.67 | 32, 0 |
| kiln C, lamp, window B–D, potters B | Same | 34, +3.35 | 32, 0 |
| naos | Same | 86, +4.7 | 42, +3.3 |
| hours A–B | Same | 34, +3.35 | 22, +3.9 in A, 0 in B |
| flicker | Same | 16, +0.1 except C–D at 34, +3.35 | 32, +0.1 |
| firebox | 1040 × 585 at full size | 40, +4.45 | 40, 0 |
| flues, vents | 1040 × 585 to 576 × 324 | 12, −0.67 | 28, 0 |
| night | 1440 × 810 at full size | 10, −0.67 | 22, 0 |

The clay log includes the initial exposure tests. Use the last entry for each shot and time. The shaded bowls, fireboxes and temple table needed extra samples and exposure. The courtyard, upper kiln and porch needed less exposure to hold their sunlit edges.

## Site contacts and motion

The quay lamps stand on Z = 149 at X = −58, −24, 0, 32, 35, 58, 91 and 127. The ninth stands on the eastern berth at (114.8, 1.5, 169). The feet extend 6 mm below nominal paving to accommodate wear and joint differences. The four smaller tripods on the stair and gateway stand on marble. The 55 oil lamps divide between 31 pottery stands, 17 open windows, four shrine tables and three positions inside the temple. The windows use the inner sill of an open shutter, 239 mm in from the wall frame, as supplied by [houses](../../src/world/houses.cpp).

The [reserved repair site](../CONTRACT.md) spans X = 94.1…98.1 and Z = 137.5…139.5 on the inner apron. The hearth is at (95.8, 1.5, 138.5). The attendant can stand at (96.66, 1.50, 139.21), facing −2.05 radians. The route from the potters’ stair remains east of the bench. The two hide bags are modelled at different amounts of inflation. The tools and bags are stationary.

The houses and potters publish `hearth` anchors. Twelve selected sites burn through the day, plus the acropolis fire at (110, 85.18, −79). The two potters’ `forge` anchors mark the flues. The fireboxes sit 1.357 m beneath them, 314 mm towards each mouth. The quay repair hearth is built when the X = 91 quay support is present. All four public gate lamps, nine quay braziers and 52 outdoor or domestic oil lamps light in preset 8. The temple interior, altar, twelve cooking fires, two kilns and repair fire keep their 19 lights by day.

The [tracer](../../src/gpu/trace.cuh) skips dormant daylight flame envelopes. In colour the [camera path](../../src/render.cu) shades the first gas surface as a translucent layer over the first solid hit behind the fire. The solid supplies depth and normal. Clay exposes the geometry of every tongue. Each uses 40 motion keys with shear, stretch and tilt around a fixed base. The [lighting model](../../src/gpu/lighting.cuh) estimates the fire as a soft source and varies its intensity over time. The sea highlights come from the lamp samples, visibility rays and animated wave normals. The reflected image of each flame is approximated by this light.

The [smoke model](../../src/gpu/sky.cuh) integrates 16 persistent plumes and 30 additional small wisps at dusk, including warm scatter near braziers and open windows. Turbulent density travels upwards and widens in the sea breeze. It is integrated along camera rays to the first surface at frame-centre time. It does not cast a shadow or affect indirect paths. The smoke is visible in the colour pass. Its origin, supports and moving source geometry can be inspected in both passes.

## Checks on the integrated scene

The full cache has 35,838,874 unique triangles in 26,814 meshes and 1,585,549 placements. The [effects counts](../../out/scratch/effects-r1/counts.txt) use the placement labels and count each distinct BLAS root once. The 19 labels cover 29 meshes, 313,102 unique triangles, 729 placements and 3,180,430 effective triangles. For the 542 animated tongues a transform comparison against time zero found a maximum shift of 0.077 mm at the root across 0.23, 1.27 and 58.1 seconds. The count of changing envelopes uses a 0.2 mm threshold on movement of the local Y tip. All five CTest targets passed.

The [contact probes](../../out/scratch/effects-r1/contacts.txt) cast vertical rays against the support geometry excluding the effects. The 17 window lamps, three lamps on the temple table and four shrine lamps have flush centres and four contact points around each seat. Two foot probes differ from the nominal floor by over 3 mm. Gravel reaches 11.7 mm above one court foot plane. One deck plank sits 4.3 mm below the datum under a foot with a 6 mm bearing depth. Lines marked `lamp` show sightlines from camera 8. The spur hides the shrine tables and the temple interior from this angle.

The [placement comparison](../../out/scratch/effects-r1/population.txt) covers the first and second full builds with windows. The poses and velocities of all 5,125 life placements, houses, cloth, market and agora placements agree. Vegetation changed across the terrain revisions. A separate comparison to the earlier cache before adding the sill hand-off also matched all life placements.

The altar coals follow the raked ash height function supplied by the acropolis builder. This study uses the first fanned billets, before the subsequent bark revision lowered the highest splinter by 11 mm. The central bed remains at Y = 85.190 m and the flame roots at Y = 85.208 m.

All 19 labels and all 96 named effects cameras occur in the [table check](../../out/scratch/effects-r1/checks.txt). The two passes cover the same 116 requested panels before the supplemental close view, flue studies and night enlargement. The [kiln alignment check](../../out/scratch/effects-r1/flue-contacts.txt) puts both plume bases 36 mm inside the outlet, within 0.01 mm of its axis. Clay has extra exposures in its log. Deep interior clay retains some grain on the temple table. See the same lamp in the clearer window and shrine views. [Frame statistics](../../out/scratch/effects-r1/stats.txt) use the original numbered dusk view and the revised golden hour camera. Dusk mean display luma is 70.0 against 73.6 in the reference, with a bluer balance and higher saturation. Golden hour mean luma is 102.6 against 112.0. These figures precede the later sky and camera work.

## Timing

The [whole-city probe](../../out/scratch/effects-r1/full-probe.log) ran alone on the dev RTX A4500. Geometry stays fixed, including the emitter meshes in all cases. The first two passes omit the lamp and smoke records, the third restores the lamps, and the fourth restores all smoke. Use `--shot 1,2,7,8,1,2,7,8 --w 960 --spp 12 --seed 42 --bounces 2`. Times below are seconds for the second repeat, using the original numbered cameras. The first four rows measure trace time.

| Probe | 1 | 2 | 7 | 8 |
| --- | --- | --- | --- | --- |
| Earlier renderer | 1.030 | 0.685 | 1.988 | 0.555 |
| New traversal and gas layer | 1.038 | 0.692 | 2.012 | 0.562 |
| Lamp sampling enabled | 1.044 | 0.695 | 2.020 | 0.763 |
| Smoke and warm scatter enabled | 1.052 | 0.702 | 2.033 | 0.773 |
| Complete frame including PNG | 1.071 | 0.725 | 2.058 | 0.793 |

Daylight adds roughly 2–2.5% on this test. At dusk most of the extra 0.218 s goes to light selection, soft shadow queries and reflections. A possible future optimisation is to skip groups of lamps outside their maximum influence radius, preserving reservoir order and weights. These are small inspection renders. Use the coordinator's dedicated 4K timing for the production estimate.

## Round 2 · Lamps in the threshold, working fires and smoke

[Clay sheets](../../out/scratch/effects-r2/clay/) · [Colour sheets](../../out/scratch/effects-r2/colour/) · [Inventory](../../out/scratch/effects-r2/labels.tsv) · [Cameras](../../out/scratch/effects-r2/views.tsv) · [Scene build](../../out/scratch/effects-r2/build.log) · [Tests](../../out/scratch/effects-r2/ctest.log)

### What changed

From the court at camera 2 the three burning lamps beneath the votive ship are behind two columns and a chamber wall. Their positions remain fixed. A separate [bronze lamp stand](../../src/world/effects.cpp) sits just inside the northern leaf on a clear patch of paving. Its splayed feet carry two cross rails, a longitudinal tie and a return lip under three saucers. Look back through the open doors to see both faces of the stand. The original dedication is visible above its own lamps in the deeper view.

The [sightline and contact check](../../out/scratch/effects-r2/contacts.txt) uses CPU rays into the complete scene from (123, 88.1, −57). It omits effects geometry on the way to the light centres. All three nearer paths reach their targets. A 55 mm shift south from the first trial takes the feet off a joint. Downward probes at each centre and eight points at 42 mm radius return the platform level within 0.005 mm. Rays across the stand towards the doors give 156 mm minimum clearance to the north and 1.343 m to the south. The sampled box at flame height has 302 mm minimum clearance to the northern leaf. These are static door positions.

There are 87 practical lights. By day the 22 active lights include the two groups of three in the temple, twelve domestic fires, the altar, two kilns and the quay workshop. At dusk all 13 public braziers and 52 further oil lamps light. The [two relocated sill anchors](houses.md#interfaces-and-surveys) are unlit. The [support and motion survey](../../out/scratch/effects-r2/motion.txt) samples each of the 58 saucers at the centre and at twelve points 49 mm from the axis in the local dish frame.

Hot material occupies broken recesses under dark caps on the coals. The kiln bed spreads towards the mouth between the split logs and under the crosspiece. Two narrow pockets of heat sit low in the altar ash at Y = 85.208 m. A worn brick curb surrounds the forge. Each pipe enters a packed joint below the coals. Loose fuel and ash collect on the bellows supports. The two hides have different folds and one shoulder has a sewn repair. The bags stay still while the attendant works the coals.

[Flame shading](../../src/gpu/lighting.cuh) uses the animated gas surface, view angle and a moving noise field to vary transmission and colour. The ray continues to the first solid surface. The sampled point lights vary in time and soften in a region around the source. The water uses a wider specular response. [Smoke](../../src/gpu/sky.cuh) starts as a narrow jet, then rolls and drifts in the wind. Each plume has its own growth rate and rise speed. The air column is integrated up to the first surface on camera rays. It does not cast a shadow. In clay look for the bounded flame geometry, the seat of the fuel and the open vent. Read smoke, heat, reflected light and flicker in colour.

### Reading the paired sheets

Use the same name in each directory, with the extension `.png`. Read across in pairs A–B, C–D, E–F, G–H. Use the `effects-` prefix for every camera name in the tables except the numbered cameras and the literal `life-` names. Camera names are given in panel order. A repeated angle uses the time in the last column.

| Sheet | Cameras in both passes | Times in seconds |
| --- | --- | --- |
| city | 1, 2, 7, 8 | 0 |
| opening | outward, trestle-face, trestle-oblique, by-leaf, trestle-join, trestle-detail | 0 |
| court | from-court, dedication, naos-face, naos-join | 0 |
| altar | altar-face, altar-oblique, altar-join, altar-detail | 0 |
| cooking | hearth-oblique, potters-fire, hearth-join, hearth-detail | 0 |
| kilns | kiln-face, kiln-join, potters-kiln, lowbox, firebox, kiln-detail | 0 |
| workshop | forge-face, forge-oblique, forge-join, life-attendant-join, stoke, rake | 0 |
| tools | bench-face, bench-detail, repairs-oblique, repairs-join | 0 |
| bellows | bellows-face, bellows-oblique, bellows-join, bellows-detail | 0 |
| lamps | lamp-oblique, lamp-join, nozzle-day, nozzle-dusk, stand-face, home-detail | 0 |
| quay | tripod-oblique, tripod-join, brazier-oblique, brazier-join, bowl-day, bowl-dusk | 0 |
| evening | porch-face, gate-detail, gate-face, porch-detail, quay-oblique, town-deck | 0 |
| house | town-alley, window-face, window-oblique, window-join | 0 |
| water | town-water, quay-face | Each at 0 and 0.23 |
| flicker | quay-detail, window-detail, lamp-detail, altar-join | Each at 0 and 0.23 |
| billow | plume-altar, plume-court, plume-forge, plume-kiln | Each at 0 and 1.27 |
| vents | upper-vent, lower-vent | Each at 0 and 1.27 |
| attendant | life-attendant-side twice, life-attendant-palm, life-attendant-draw, rake twice | Alternate 0 and 2.4 |

| Inventory label | Support or operation | Sheet and panels in both passes | Numbered context |
| --- | --- | --- | --- |
| `effects.trestle` | Flared feet, returned tray, studded bearing and clear passage beside the door | opening A–F, court A | 2 |
| `effects.lamp` | Oil reservoir, flax twist and nozzle | lamps A–D, opening C–D, house C–D | 2, 8 |
| `effects.saucer` | Shallow seat between reservoir and tray | opening C–D, house C–D, court C–D | 2, 8 |
| `effects.stand` | Ceramic column under the courtyard lamp | lamps E–F | 8 |
| `effects.wick` | Flame at the burnt end of the twist | lamps C–D, flicker C–F, court A–D | 2, 8 |
| `effects.altar` | Recessed coals among the acropolis billets | altar A–D | 2 |
| `effects.altar-fire` | Low flames at two pockets of heat | altar C–D, flicker G–H, billow A–B | 2 |
| `effects.coals` | Charcoal below the household fire and clay pots | cooking A–D | 1, 7 |
| `effects.hearth-fire` | Heat among short pieces of wood | cooking C–D, billow C–D | 1, 7 |
| `effects.kiln` | Deep bed and hot fragments down the stoking channel | kilns A–E | 1 |
| `effects.kiln-fire` | Two groups below the chamber, between and behind logs | kilns B–E, vents A–D | 1 |
| `effects.forge` | Curb, hearth, air channels, chips and rake | workshop A–F, attendant E–F | 1, 8 |
| `effects.forge-fire` | Hot material among coals at both inlets | workshop D–F, attendant A–B and E–F | 1, 8 |
| `effects.bellows` | Seams, grips, ties, repair and nozzle bearing | bellows A–D, workshop B and E | 1 |
| `effects.bench` | Braced timber repair bench | tools A–B, workshop A | 1 |
| `effects.repairs` | Rivets, hammer and forming block | tools C–D | 1 |
| `effects.tripod` | Stand bears bowl above coping or plinth | quay A–B, evening A–D | 8 |
| `effects.brazier` | Bowl, fuel and pierced ears for lift rings | quay C–F | 8 |
| `effects.gate-fire` | Smaller fires over the gateway pedestals | evening A–D | 8 |
| `effects.quay-fire` | Larger fires at nine shoreline positions | evening E–F, quay F, flicker A–B, water A–D | 8 |

For effects without separate placements use these same panels.

| Effect | Sheets and panels | Watch for |
| --- | --- | --- |
| Airborne smoke | billow A–H, vents A–D, city A and C | Changing depth and shape from each opening upwards and changes in height across the town |
| Local light | opening C–D, lamps C–F, house A–D, evening A–F | Spill onto wood, marble, shutter reveals, paving and deck |
| Water | water A–D, city D | Motion of the warm highlights below each source |
| Flicker | flicker A–H, attendant E–F | Change of shape and spill with the camera held still |
| Day and dusk | lamps C–D, quay E–F | The wick and bowl remain when their flames disappear |

### Build, sampling and checks

The complete city on the dev RTX A4500 uses `build/effects-r2/orbit` and `build/effects-r2/scene.bin`. The [build](../../out/scratch/effects-r2/build.log) took 112.589 s before saving the scene. It contains 62,309,485 unique triangles across 33,187 meshes and 2,034,179 instances. The [effects subset](../../out/scratch/effects-r2/motion.txt) has 20 placement labels, 35 meshes, 640,608 unique triangles, 776 placements and 3,515,388 effective triangles. Shared mesh roots count only once. All 582 animated tips changed by over 0.2 mm at 0.23, 1.27, 2.4 and 58.1 s against time zero. Maximum root shift was 0.072 mm. Both [before](../../out/scratch/effects-r2/cuda-old.log) and [after](../../out/scratch/effects-r2/cuda-new.log) the CUDA integration kernel uses 168 registers and 1,248 stack bytes. The launch bounds and the scene cache layout are unchanged.

Use the [clay log](../../out/scratch/effects-r2/clay.log), [colour log](../../out/scratch/effects-r2/colour.log) and [last dusk pass](../../out/scratch/effects-r2/night.log). The final renderer is `build/effects-r2/night`. It changes the glow of the nine quay fires and their water response, leaving all geometry, daylight and clay unchanged. All five [tests](../../out/scratch/effects-r2/ctest-final.log) passed and [kernel resources](../../out/scratch/effects-r2/cuda-night.log) stayed the same. A first clay process stopped at upload during shared use. The resumed batch completed. Use the last listed exposure per camera and time. In workshop D the attendant obscured the original forge detail, so use the lower view across the fire from the people builder.

Effects seed `0xcbad749a`, sample seed 42, centred 1/60 s shutter, three indirect bounces unless noted. City panels use 1280 × 720 reduced to 640 × 360. Other paired panels use 832 × 468 reduced to 384 × 216. Render with the named shot, time, width and sample count. Use `--clay` for the first pass. The [coverage check](../../out/scratch/effects-r2/checks.txt) verifies 94 panels per pass, the 20 inventory labels and clear overhead rays to 4 m from the nine quay lights on 11 × 11 grids. The overhead fabric seen behind the foreground bowl is farther back.

| Pass and panels | Samples | Exposure in stops |
| --- | --- | --- |
| Clay default | 12 | −0.67 |
| Opening, lamps E | 24 | +2.58 |
| House C–D, lamps A–D, flicker C–F | 28 | +3.42 |
| Kilns D–E | 40 | +4.57 |
| Workshop D, cooking B, evening B–D, kilns B–C, lamps F | 22 | +0.52 |
| Court B–D | 88, four indirect bounces | +4.6 |
| Colour default | 22 | 0 |
| Opening, kilns B–E | 31 | +1.12 |
| Court B–D, lamps C | 45 | +3.38 |
| Quay C–D and F, lamps A–B and D, evening B and D, house D, flicker A–F | 26 | −0.94 |

[Camera 8 comparison](../../out/scratch/effects-r2/dusk.png) shows the first dusk revision above the final pass. The [display measurements](../../out/scratch/effects-r2/levels.txt) compare the brightest pixel and 3 × 3 mean in six 19-pixel-wide strips across the sources and water below them. The 1280 × 720 originals use rows 381–398 over the quay and 415–505 on the sea. Display luma uses the weights 0.2126, 0.7152 and 0.0722 on the 8-bit channels. All six final peak values are higher at the fires. At X = 163 the 3 × 3 mean still favours the reflection. This comparison depends on the camera, wake, framing and partial occlusion at time zero.

The final dusk render took 3.351 s including the PNG on the A4500, against 3.366 s in the first revision. The first three colour views 1, 2 and 7 took 3.408, 2.021 and 5.480 s at 1280 × 720. These shared timings exclude scene loading. The deepest chamber still has grain in clay. The brightest flame edges and emissive seams can still reveal the faceted envelope at close range. Timed pairs show samples of the movement, with no continuous playback check.

## Round 3 · The firebed and the water gate

[Clay](../../out/scratch/effects-r3/clay/) · [Colour](../../out/scratch/effects-r3/colour/) · [Camera table](../../out/scratch/effects-r3/views.tsv) · [Inventory](../../out/scratch/effects-r3/labels.tsv) · [Construction](../../src/world/effects.cpp)

This check follows reviews 76, 88, 104, 108 and 114. It covers the changes in `178a622` and `744ce22`. Read A and B across the first row, C and D across the second and so on. Each name below has the prefix `effects-` except the numbered views and `life-f1764`. A pair means the same eye at 0 and 0.73 seconds. Single views use 0 seconds unless marked otherwise.

| Sheet | Cameras in reading order | Labels within `effects.` and what to inspect |
| --- | --- | --- |
| tools | bench-face, bench-oblique, rail, pin, strike, haft, stake, pan | `bench` A–D shows the boards on braced timbers and pinned joints. `repairs` A–B and E–H shows the wedged hammer eye, forming stake, stump, cracked pan, patch and peened rivets. |
| base | hearth-face, forge-face, kiln-face, lower-vent | The `coals` in the courtyard, the attendant at the `forge` between the `bellows` and `bench`, the upper `kiln` from its mouth and the lower kiln flue. |
| fuel | hearth-detail pair, hearth-join, potters-fire, altar-detail pair | `coals` and `hearth-fire` A–D among split fuel in a house and at the potters’ court. `altar` and `altar-fire` E–F among the summit billets. |
| heat | firebox pair, smoulder pair, rake pair, stoke, lowbox | `kiln` and `kiln-fire` A–D and H below and beyond the crossing logs. `forge` and `forge-fire` E–G at the air inlets beside the attendant. |
| smoke | plume-altar, plume-court, plume-forge, upper-vent, each a pair | Air above the four fires, from the first visible wisp at the altar to the stream at a kiln mouth. Plumes have no placement labels. Use the colour pass for them. |
| wick | oil-level, window-detail, quay-detail, each a pair | `lamp`, `saucer` and `wick` A–D show the charred tip under the flame and the dish resting on the sill. `brazier` and `quay-fire` E–F show the large fire from across the bowl. |
| shore | landing-face, landing-oblique, landing-join, landing-detail, jamb-face, jamb-oblique, gate-view, water-gate, all at 58.8 s | `tripod`, `brazier` and `quay-fire` A–D from the landing to the feet and fuel, E–G at both jambs, H from the eye offshore with a narrow lens. |
| people | east-light, goods, end-light, eastern-quay, quay-cross, town-water, all at 58.8 s | The same three labels among the workers. A–B at X = 19, C–D at X = 48, E across the bright bowl towards the sea, F across the reflections toward land. |
| water | water-gate pair, town-water pair | Follow reflections below the two jambs, landing and brightest coping light with the camera held still. |
| city | 7, 2, 8 at 0 s, life-f1764 at 58.8 s | A–B show the haze and altar in context. C–D show the lights and their reflections in the two dusk views. |

### Changes and anchors

Each split of char has a separate crust around a broken hot interior. Small sticks cross the coals beneath the household fuel. The nearer kiln light falls on the underside of the stoking log and through the gap in front of it. The two kiln plumes begin 48 mm inside their vents and rise 19.4 and 12.8 m. Household smoke rises 7.1–21.8 m at lower opacity. The forge and altar have individual 15.8 m and 3.65 m plumes. The 40 samples of each flame vary its height, width, twist, shear and lean about its own fixed origin. A first probe found gaps over the irregular kindling. The final stems reach farther into the bed while preserving the path of each tip.

The five new bronze tripods stand inland of the mooring line on Y = 1.5. Their heights and fire sizes vary. A stronger light at the main berth contrasts with the small light beyond the porters. There is no change to water shading or the movement of the figures. The original nine waterfront sites, the summit and stair approach, the windows and the three offerings beside the temple door keep their supports. See the round 2 sheets for those fittings.

| X | Z | Vertical scale | Relative fire output before the common multiplier |
| ---: | ---: | ---: | ---: |
| −15 | 146.61 | 0.871 | 3.92 |
| 19 | 146.61 | 0.745 | 2.57 |
| 48 | 146.61 | 0.582 | 0.89 |
| −15 | 138.38 | 0.710 | 2.68 |
| −5 | 138.38 | 0.759 | 3.13 |

### Reproduction

The studio A40 uses `build/effects-r3/final` and `build/effects-r3/final.bin`. Save with `--cache`, `--inventory` and `--list-cameras` together. Load the same cache for each pass. Render [clay](../../out/scratch/effects-r3/clay.log) before [colour](../../out/scratch/effects-r3/colour.log), including for the supplemental base sheet. Use seed 42, effects seed `0xcbad749a`, 1/60 s centred shutter, two indirect bounces, denoising and 832 × 468 frames. The C++ sheet tool reduces each frame to 312 pixels across, 292 in base and 540 in city. Both passes contain 62 panels.

| Panels | Clay samples and EV | Colour samples and EV |
| --- | --- | --- |
| Default | 12, −0.64 | 22, 0 |
| heat A–D and H | 27, +3.55 | 22, +0.85 |
| wick A–D | 27, +3.55 | 22, −0.83 |
| wick E–F | 12, −0.64 | 22, −0.83 |

The [city build](../../out/scratch/effects-r3/build.log) took 186.685 s before the cache write, with 48,137 meshes, 85,369,964 triangles, 2,376,361 placements and 94 lights. The effects subset contains 35 shared or individual meshes, 1,416,226 unique triangles and 831 placements. All five [CTest cases](../../out/scratch/effects-r3/tests.log) passed.

[Contact and motion test](../../tests/effects.cpp) · [Results](../../out/scratch/effects-r3/checks.txt) · [Shore clearance](../../out/scratch/effects-r3/quay.log)

Build the stand-alone test against the same library on the pod with `g++ -std=c++20 -O2 -Isrc -Itests tests/effects.cpp build/libscene.a -o build/effects-r3/effects_check`. Pass the full cache path to this executable and to `build/quay_check`. The tests found the following.

- Every foot of each new tripod reached the pavement at 8–13 of 13 samples. The least seated foot at each new site reached 3.49–5.23 mm into the nominal support. Each 17 × 17 grid spanning 928 mm around a stand had clear overhead rays up to 4 m above the pavement. These rays exclude people, who are checked separately.
- The [quay test](../../tests/quay.cpp) compared moving figures and their carried goods against stands and bowls at 181 shutter centres. The lower bounds were 160.0 and 160.1 mm respectively. Narrow obstructions between rays and motion between samples remain unverified.
- At time zero, downward rays over 627 roots found no positive gap to the first surface outside the flame envelopes. A crossing log can also be the first surface, so check the side views in heat and fuel. At 0.23, 0.73, 1.27 and 58.8 s, maximum displacement of any root was 0.0666 mm. At least 626 tips moved more than 0.2 mm at each sample relative to time zero.

### Reading the results

The white layer that hid most of the domestic fire now leaves the coals visible in fuel A–B. Compare the thinner plume against the darker wall in fuel C with the broad column over the lower kiln in base D. In heat A–D the fire lights both sides of the crossing log. The deepest seams still resolve as small bright facets. In wick A–B the luminous core sits above a dark translucent neck. Use the clay pair to see contact at the blackened end. In wick E–F the large flame overlaps the canopy in projection. People E looks back through the gap from the other side.

In [reference 2](../../refs/ref2.png) the smoke stands out against the temple steps. Here the altar burns low and its smoke is faint against the pale pavement. The three doorway lights remain visible in city B. Compare [reference 8](../../refs/ref8.png) with city C–D and water A–D. The returns break into changing lengths with dark gaps between them. The brightest landing light and its pool on the stall still dominate from offshore. The open gate reads best in shore E. At full harbour scale the stair and individual gestures remain small. In people C a porter hides the smallest stand. D separates the carrier from it.

The four colour views in city took 2.005, 0.791, 1.362 and 1.411 s respectively, including PNG output after scene upload on the shared A40. These are inspection frames. They test individual moments and cannot establish continuity between them.
