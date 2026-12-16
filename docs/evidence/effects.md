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
