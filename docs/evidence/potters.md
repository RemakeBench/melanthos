# Potters’ stair · inspection 1

## Occupation and connections

Sixteen compounds share the stair, eight per side. Together with the 261 built by `houses` in this inspection they give 277 occupied courts. The northern range of each compound stands uphill on a higher terrace. A flight from the court reaches it under a shaded timber gallery. Seven houses have a separate side room under a lower tiled roof. Eleven have an upper storey above the rear wing. A wooden stair climbs to its porch. The broad landing near the top of the street serves the workshop, its wheel, shelves and drying board.

The four approaches are in `ends.png` and the four actual joints in `beds.png`, with housing included. The northern joint is at Z 4, Y 22.8571 and the southern at Z 124, Y 4.00. The street runs from X 100 to 104. It has 111 drops, the last at Z 123.76. The only furniture inside the lane is the commissioned display on the east edge above its fitted stone footing.

The cross street runs from X 86 to 118 between Z 46.4 and 49.6. From each edge at Y 17.84, descend 170 mm at X 98.62 from the west or 105.38 from the east. Descend another 170 mm at X 100 or 104. The two routes share the full central landing at Y 17.50. There is only 2.35 mm above bare ground across its north edge at Z 46.4. A flat sill covers the first 580 mm before the paving joints begin. The highest surveyed bed under the intermediate steps is about 17.63. The scene builder tests clearances at each change of level, on the cross street and under each house pad. Set `POLIS_POTTERS_BED=1` during the scene build for the full bed survey, door levels and anchor coordinates.

### Placements for later assembly

| Recipient | Handoff |
| --- | --- |
| Cloth | Path `washing` from (99.902,24.4,16.35) to (104.098,24.4,16.35). Lash round the 111 × 103 mm timber sections between the pins. Hang laundry mostly on the east, X 102.4–103.84. Protect the view to the sail. |
| Trees | First `tree-court` here at (105.73,20.374,15.554) is the olive near the workshop in shot 4. The 1.5 m courtyard limit applies towards the buildings, north, east and south. For this tree only, branches reaching west over the street have room as far as X 102.70 above Y 24.60 and X 103.30 below that height. Leave 0.30 m clear around the line and its ties at Z 16.35 and the sail ray near X 101.3. |
| Understory | Anchors `pot` give soil levels in our reused earthenware pots. The two nearest are (104.36,21.2832,15.174) and (99.64,21.5886,17.176). Use `planter` for new planted vessels on the coping, foot diameter up to 340 mm. The first two are (104.36,21.056,14.49) and (99.64,21.228,15.18). |
| Animals | `donkey` at (101.55,19.36,24), yaw .08. The flat landing runs from Z 22.10 to 26.10 across the full stair. Space for the handler on the east. |
| People | Two `person` anchors outside that landing at (104.5017,19.525,24.58) and (99.6472,19.525,24.58). In the court the `potters-vendor` stands at (110.49,16.30,72.656) facing south. The `potters-buyer` stands at (110.914,16.30,74.108) facing north across the drying table. These tags are separate from the market exchanges. |
| Effects | Two `forge` points at open kiln flues (106.58,21.26,30.16) and (97.42,15.82,93.71). The `hearth` points sit on embers in the yards. Use a selection of those for cooking smoke. |

## Reproduction

Use the [locked build and render commands](../CONTRACT.md#build-render-and-inspect) on the default development GPU. Scene selection `--only terrain,houses,potters,ships,harbour`, cache `build/potters-r1/scene.bin`, district seed `0x79d362ca`. The district alone used 1,823 meshes, 833,482 unique triangles and 77,763 placements. The combined scene had 14,355,547 unique triangles and 825,916 placements. It built in 26.02 s.

The [inventory](../../out/scratch/potters-r1/labels.tsv) and [camera table](../../out/scratch/potters-r1/views.tsv) cover this combined selection. All inspections used 1280 × 720, `--quality preview --spp 10`, two indirect bounces, sample seed 42, default denoiser and centred 1/60 s shutter. Times are 0 s except the film poses. The lighting, aperture and focus columns in the camera table are for colour. Clay forces the grey material and morning lighting.

| Inspection sheet | Clay EV | Colour EV |
| --- | ---: | ---: |
| shop, board, jars | +1.25 | +1.46 |
| workshop, wheel | +3.4 | +4.5 |
| stairs, loft, court, sales | +1.01 | +1.58 |
| Remaining sheets including numbered views and film poses | −0.62 | 0 |

These inspection exposures make the mechanisms inside the shaded shop and rear rooms visible. The numbered colour views and film poses retain normal exposure. Use `build/analyze sheet OUTPUT.png 2 640` with four inputs in the order below. The same panel order applies to the [clay](../../out/scratch/potters-r1/clay/) and [colour](../../out/scratch/potters-r1/colour/) directories. Read from left to right on the top row, then the bottom row.

| Sheet | 1 · Face | 2 · Oblique | 3 · Join | 4 · Detail |
| --- | --- | --- | --- | --- |
| shop.png | potters-shop-face | potters-shop-oblique | potters-shop-join | potters-shop-detail |
| board.png | potters-board-face | potters-board-oblique | potters-board-join | potters-board-detail |
| jars.png | potters-jars-face | potters-jars-oblique | potters-jars-join | potters-jars-detail |
| workshop.png | potters-workshop-face | potters-workshop-oblique | potters-workshop-join | potters-workshop-detail |
| wheel.png | potters-wheel-face | potters-wheel-oblique | potters-wheel-join | potters-wheel-detail |
| well.png | potters-well-face | potters-well-oblique | potters-well-join | potters-well-detail |
| kiln.png | potters-kiln-face | potters-kiln-oblique | potters-kiln-join | potters-kiln-detail |
| fire.png | potters-fire-face | potters-fire-oblique | potters-fire-join | potters-fire-detail |
| stairs.png | potters-stairs-face | potters-stairs-oblique | potters-stairs-join | potters-stairs-detail |
| loft.png | potters-loft-face | potters-loft-oblique | potters-loft-join | potters-loft-detail |
| court.png | potters-court-face | potters-court-oblique | potters-court-join | potters-court-detail |
| meal.png | potters-meal-face | potters-meal-oblique | potters-meal-join | potters-meal-detail |
| sales.png | potters-sales-face | potters-sales-oblique | potters-sales-join | potters-sales-detail |
| post.png | potters-post-face | potters-post-oblique | potters-post-join | potters-post-detail |
| plant.png | potters-plant-face | potters-plant-oblique | potters-plant-join | potters-plant-detail |
| stair.png | potters-stair-face | potters-stair-oblique | potters-stair-join | potters-stair-detail |
| way.png | potters-way-face | potters-way-oblique | potters-way-join | potters-way-detail |
| cross.png | potters-cross-face | potters-cross-oblique | potters-cross-join | potters-cross-detail |
| ends.png | potters-ends-face | potters-ends-oblique | potters-ends-join | potters-ends-detail |
| beds.png | potters-beds-face | potters-beds-oblique | potters-beds-join | potters-beds-detail |
| shutter.png | potters-shutter-face | potters-shutter-oblique | potters-shutter-join | potters-shutter-detail |
| roof.png | potters-roof-face | potters-roof-oblique | potters-roof-join | potters-roof-detail |
| homes.png | potters-homes-face | potters-homes-oblique | potters-homes-join | potters-homes-detail |
| port.png | potters-port-face | potters-port-oblique | potters-port-join | potters-port-detail |

The [context](../../out/scratch/potters-r1/colour/context.png) reads top to bottom as 4, 1, 7, using a single column at 1040 px. The [six film poses](../../out/scratch/potters-r1/colour/poses.png) use two columns at 800 px. Read the rows as `potters-film-431` and `potters-film-432`, `potters-film-503` and `potters-film-504`, then `potters-film-540` and `potters-film-575`. They use the original camera velocities and `--time` at frame number divided by 30. The six times are 14.366667, 14.4, 16.766667, 16.8, 18 and 19.166667 s. These are individual poses of the cut, including the incoming freight view. There is no clip.

## Inventory key

The sheet names and panel indices below resolve to exact camera names in the table above, for both passes. Each row corresponds to one `potters.` label in the inventory. Use the numbered context sheets at time zero for the surrounding district. Use the close inspections for the work behind the façades.

| Label | Construction and contact | Sheets and panels | Context |
| --- | --- | --- | --- |
| `potters.stair` | Worn walking line through the centre, stones embedded in earth, changing depth at landings | stair 1–4, way 1–2, port 1, beds 1–2 | 4 |
| `potters.grit` | Loose pebbles and fired chips at the edges of the walking line | way 4, stair 3–4, port 3 | 4 |
| `potters.crossing` | Two changes of level on each approach and one shared paved rest | cross 1–4, ends 3–4, beds 3–4 | 4 |
| `potters.yard` | Packed earth of the courts, floors and garden terraces | court 1–3, post 2, fire 1–2, meal 1–2 | 1, 7 |
| `potters.retaining` | Paired short blocks beside headers, terrace returns and masonry behind the street steps | court 3, stair 2–3, port 1, 3–4 | 4 |
| `potters.threshold` | Steps from the stair to each door, rise from the courtyard and beds under the board and jars | shop 1–3, board 1–2, way 3, court 3, port 3–4 | 4 |
| `potters.shutters` | Shutter board, straps, pegged battens and pivots in sill and lintel | shutter 1–4, shop 1–2, roof 2 | 4 |
| `potters.render` | Torn plaster edge over the socle, patches beneath eaves and cracks from jambs | shop 1–2, 4, jars 1–2, post 3, roof 2 | 4 |
| `potters.socle` | The rough stone base of the wall and long coping stones on the low garden wall | jars 1–2, post 1–3, plant 1–2, port 4 | 4 |
| `potters.wall` | Thick returns around the door, plaster over earthen wall, lower garden and upper rooms | shop 1–4, loft 1–2, ends 1–4 | 1, 4, 7 |
| `potters.doors` | Ground pivots and lintels, leaves swung inside the deep reveals, upper entrance on the porch | shop 1–4, workshop 1–2, loft 1, way 3 | 4 |
| `potters.tiles` | Ridge ends, rafter tails, pans and covers, seven secondary gables at the uphill range | roof 1–4, homes 1–4, port 2 | 1, 4, 7 |
| `potters.gallery` | Lean-to above the north steps seated on paired braced posts | court 1–4, roof 1 | 7 |
| `potters.loft` | Porch planks and joists, pegged knees, return handrail and upper threshold | loft 1–4, stairs 2, 4 | 1, 7 |
| `potters.flight` | Stair stringers and rails rising from two foot blocks to the porch header | stairs 1–4, loft 2, 4 | 1, 7 |
| `potters.wheel` | Clay wheel head, collar and pivot standing in a stone socket, unfinished thrown form on top | workshop 1–2, wheel 1–4 | 4 |
| `potters.basin` | Bowl of slip and narrow wood tool beside the wheel | wheel 1–2, 4, workshop 2 | 4 |
| `potters.stool` | Low work seat at the wheel and pegged trestles for a meal | workshop 1–2, wheel 2, meal 1–4 | 4, 7 |
| `potters.rack` | Three tiers of drying shelves with upright posts, shelf lips and pegged cleats | workshop 1–4 | 4 |
| `potters.unfired` | Footed drying jars, small pouring lips, unfired dishes on the shelves and sales table | board 1–2, 4, workshop 2–3, sales 1–2, 4, poses 2–4 | 4 |
| `potters.trestle` | Splayed feet and diagonal braces, pinned battens and a stretcher through both frames | board 1–3, sales 1–3 | 4 |
| `potters.amphora` | Paired grips, open mouths and pointed feet supported by rings of straw against the wall | jars 1–4, shop 1–2 | 4 |
| `potters.laundry` | Braced timber sockets and rope turns above the garden cap, pins at the heads for the line | post 1–4, poses 4–6 | 4 |
| `potters.herbs` | Empty handled planting tubs on the wall and a separate block, pockets of soil ready for herbs | plant 1–4, post 1–2 | 4 |
| `potters.tableware` | Finished water jar by the cistern, jug and dish at the courtyard meal | well 1–2, meal 1–2, 4 | 7 |
| `potters.hearth` | Ring of fire stones with clay supports around the ash bed | fire 1–4 | 7 |
| `potters.wood` | Split billets and spent fuel at the fire mouth and central hearth | kiln 1–3, fire 1–2, 4 | 7 |
| `potters.cistern` | Stone draw-ring with a worn lip, high overflow outlet and water within | well 1–4 | 7 |
| `potters.drain` | Half-round clay channels laid with laps and stones to hold them under the spout | well 1–3 | 7 |
| `potters.kiln` | Chamber over the brick fire mouth, stepped courses narrowing to an open throat | kiln 1–4 | 7 |

## Comparison and remaining assembly

The [comparison](../../out/scratch/potters-r1/comparison.png) places reference 4 at left. The [measurements](../../out/scratch/potters-r1/statistics.txt) show that the shaded lane is darker than the target. Mean luma is 90.20 against 119.07, median 67 against 117 and p95 209 against 217. Lowering the first garden terrace brought direct light across the stair. A wider single door folded back to the near side reveals the shelves. The open sail remains visible at all three sampled downhill poses. Recheck the light and this sightline with the olive, herbs, people, washing, donkey and smoke in place. Those modules are absent from this inspection.

## Round 2 · The potters at work

The [clay](../../out/scratch/potters-r2/clay/) and [colour](../../out/scratch/potters-r2/colour/) inspections include the full city. Read the four panels of each inspection sheet across the top row, then across the bottom. The filename stem is the subject in the [camera list](../../out/scratch/potters-r2/views.tsv). For example, the four panels of `yard.png` are `potters-yard-face`, `potters-yard-oblique`, `potters-yard-join` and `potters-yard-detail`. This naming and order applies to both passes of every four-panel sheet. The two `lane` views at the top reproduce the wide and joint views of ground inspection 47. The bottom pair looks into the verge below the workshop.

### Continuity

A comparison of the pre- and post-build [anchor surveys](../../out/scratch/potters-r2/anchors.txt) found all 40 district anchors unchanged to 0.1 mm and the recorded yaws unchanged to 0.001 radian. The post sections, peg levels, drying board, matched jar foot, threshold opening and door swings are the same. The longer westward reach of the olive above Y 25.05 follows the [current district clearances](../CONTRACT.md#plants-line-and-animals-on-the-potters-stair). The pad for the pack animal remains at 19.36. The grade survey still checks every drop, the crossing and the house terraces.

The stair now has packed earth behind a continuous stone nose on each drop. Wear follows two tracks. Each slab has its own gridded upper surface and a chipped edge. The backs of the joints are packed below the walking line. The bed meets the north pinch of the crossing at Y 17.50. The longer lateral approaches have exposed earth behind their two terminal courses. In the yards the earth rises alongside the cheek walls, with angular chips, broken pottery and swept fines concentrated around footings and thresholds. The two tints `0x9f999d` and `0xcbb294` identify the sloping prepared soils for the lane shader. They replace the unit-block test.

At the workshop a worn lime layer shows beneath the ochre and the return runs behind the jamb. The broad leaf opens into the room. The paired pointed jars are pressed into two differently sized saddles with reed lining, side stones and shoulder pads against the masonry. The kit's underlying wet shapes retain their open mouths and grips. Variants of the section, thumb pressure and blade marks change the drying vessels. A blade and wet slip sit beside the wheel, with trimmings on its head. The well has a separate lining, water level and stone collar. Lapped tiles discharge to packed shingle. The kiln and hearth use tapered radial stones and beds of fuel. The two lighted hearth views include the assembled fire.

### Reading the inventory

The [inventory](../../out/scratch/potters-r2/labels.tsv) uses the exact labels below. The common context is [shot 4 in clay](../../out/scratch/potters-r2/clay/4.png) and [shot 4 in colour](../../out/scratch/potters-r2/colour/4.png), at 0 s. The aerial `homes` panels run downhill from the first houses to the harbour. The courts are behind the street façades. The `poses` panels correspond to `potters-film-431`, `potters-film-432`, `potters-film-503`, `potters-film-504`, `potters-film-540` and `potters-film-575` in three rows of two. Use the upper row for the cargo cut, the middle row for the widening view from the board to the street and the last row for the moving camera below the olive. These are samples of contact and movement at six times.

| Inventory label | Contact or use | Matched sheets and panels |
| --- | --- | --- |
| potters.stair | Dished nosings, embankment and exposed routes | stair 1–4, lane 1–4, way 1–3, beds 1–2, poses 4–6 |
| potters.grit | Graduated rubble underfoot, broken fired clay, smaller grains in joints | lane 1–4, stair 3–4, way 4 |
| potters.crossing | Central landing, stepped approaches, eastern and western joins | cross 1–4, ends 3–4, beds 3–4 |
| potters.yard | Rises and wear beneath gallery, indoor and outdoor transitions | yard 1–4, court 2–3, workshop 1–2, meal 1–3, fire 1 |
| potters.retaining | Filled cheek walls, bond at terrace ends and the verge | post 1–3, port 1–4, lane 3–4, stair 3 |
| potters.threshold | Side backing and repairs at the shop, court, doors and display | shop 1–3, stair 3, court 1–3, yard 2–4, port 3–4 |
| potters.shutters | Working straps, pivots and dressed sill | shutter 1–4, shop 1–2 |
| potters.render | Ragged foot of the wash, older base, breaks at the lintel | shop 1–4, post 3, shutter 1–2, port 3–4 |
| potters.socle | Stone bond, jamb end and rubble packed into joints | shop 2–3, jars 1–2, charge 3–4, post 3 |
| potters.wall | Coarser core, worn returns on both faces, room depth | shop 1–4, door 1–3, workshop 1–2, yard 1–2 |
| potters.doors | Swing into the shop, wear at sill, strike plate and ring | shop 1–4, door 1–4, way 3 |
| potters.tiles | Roof ridges, pans and exposed ends | roof 1–4, homes 1–4 |
| potters.gallery | Supported gallery roof over the courtyard steps | court 1–4, yard 1–2 |
| potters.loft | Landing and projecting upper porch | loft 1–4, stairs 2–4 |
| potters.flight | Bearers, handrail and feet of the stair | stairs 1–4, loft 2–4 |
| potters.wheel | Socket, foot, wheelhead, cut clay and unfinished bowl | wheel 1–4, workshop 1–2 |
| potters.basin | Wet level, timber blade, clearance at the wheel | brush 1–4, wheel 1–2 |
| potters.stool | Seating and leg joints | wheel 2, meal 1–3 |
| potters.rack | Drying shelves, brace and lip | workshop 1–4 |
| potters.unfired | Foot rings, powder, blade cuts and paired handles | board 1–2 and 4, workshop 2–3, sales 1–2 and 4, poses 2–3 |
| potters.trestle | Joined stand and bracing, clay carried onto boards | board 1–3, sales 1–3 |
| potters.amphora | Fitted pointed toes, shoulder stops and open mouths | jars 1–4, charge 3–4, shop 1–2 |
| potters.laundry | Post sockets, lower tensioning turns, peg and line | post 1–4, wash 1–4, poses 4–6 |
| potters.herbs | Filled handled tubs and occupied coping | plant 1–4, post 1–2 |
| potters.tableware | Serving and drawing vessels in the court | meal 2 and 4, well 1–2 |
| potters.hearth | Stone ring and three fired clay rests, cold and lit | fire 1–4, charge 1–2 |
| potters.wood | Split billets across embers and beneath the fire mouth | fire 1–4, charge 1–2, kiln 1–3 |
| potters.cistern | Collar, waterline and outlet through the wall | well 1–4, soak 4 |
| potters.drain | Joints, supports and receiving bed | well 1–3, soak 1–3 |
| potters.kiln | Stepped brick dome, chamber and open throat | kiln 1–4 |

### Reproduction

Use the [locked build](../CONTRACT.md#build-render-and-inspect), then copy `build/render` to `build/potters-r2/render` on dev. Build the complete scene at time 0 with `--cache build/potters-r2/scene.bin --inventory out/scratch/potters-r2/labels.tsv --list-cameras out/scratch/potters-r2/views.tsv`. District seed `0x79d362ca`. The district alone uses 2,896 meshes, 2,005,290 unique triangles and 110,942 placements. The cache includes all modules at this point in the joint build. It has 29,867 meshes, 45,976,098 unique triangles, 1,920,952 placements and 84 lamps.

Run `build/potters-r2/render --load build/potters-r2/scene.bin --quality preview --w 1088 --h 612 --bounces 3` with comma-separated camera names in the order above. Set `--clay --spp 10` for the first pass. Set `--spp 14` for colour. Use sample seed 42, centred shutter 1/60 s, default denoising and the lighting in the view table. Clay uses morning light. The table gives the `--exposure` values in EV for each group. Use `build/analyze sheet OUTPUT.png 2 470` with the four individual files in panel order.

| Subjects | Clay | Colour |
| --- | ---: | ---: |
| stair, way, cross, ends, beds, port, homes, lane, roof, fire, kiln, well, soak, post, wash, plant | −0.68 | 0 |
| charge, shop, board, jars, shutter, loft, sales, court, stairs, meal | +0.57 | +1.1 |
| door, yard | +1.96 | +2.43 |
| workshop, wheel, brush | +3.39 | +4.3 |

Use 1664 × 936 at 10 and 18 spp for shot 4 and resize to 1360 px wide. The [comparison](../../out/scratch/potters-r2/comparison.png) uses the same render with the original at left. The six pose renders use 1280 × 720 at 10 and 16 spp, with `--time` set to 14.366667, 14.4, 16.766667, 16.8, 18 and 19.166667 s. Assemble them two across at 700 px panel width. Shot 4 and all poses use −0.68 EV for clay and 0 EV for colour. Other settings as above.

The [native samples](../../out/scratch/potters-r2/surface.png) repeat the lane comparison in inspection 47. Crop 520 × 178 at (794,754) in the original and (869,707) in shot 4 before resizing. The [measurements](../../out/scratch/potters-r2/statistics.txt) cover both whole images first and then their two crops.

Mean luma on the lane is 143.42 against 126.45 in the reference. The sunlit strip still needs more broken shade, particularly over the tread edges. The whole frame averages 109.24 against 119.07, so dimming the entire view would widen that difference. The upper houses, open shop and interior shelves remain visible in shot 4. Both sails clear the rooflines in all three sampled downhill views. The jar handles stay in view on both sides of the cut.

The new yard surface meets the step in `yard 4`. The earlier overhanging patch at that corner is gone. The bare verge beside the stones still has abrupt earthen faces in `way 4` and `port 3–4`. Some longer stretches of broken render show a repeating wave. The reed saddles obscure the very tips of the jars. The six film samples test individual instants only.

## Round 3 · Surfaces and working contacts

This inspection follows the district review in round 50 and the cargo cut in round 61. The [inventory](../../out/scratch/potters-r3/labels.tsv) lists the entire district. Use the [new camera list](../../out/scratch/potters-r3/views.tsv) for these inspections. The [anchor survey](../../out/scratch/potters-r3/anchors.txt) matches all 40 positions and directions in the second survey to the recorded precision. The stair endpoints, cross street, landing for the pack animal, supports of the line and centre of the matching vessel are unchanged.

Read each pair of [clay](../../out/scratch/potters-r3/clay/) and [colour](../../out/scratch/potters-r3/colour/) sheets in rows of two from top to bottom. For the named inspection views add `potters-` to each camera below. Four consecutive letters F, O, J and D mean the suffixes `-face`, `-oblique`, `-join` and `-detail`.

| Sheet | Cameras in reading order | Inspection |
| --- | --- | --- |
| stairs | stair F O D, way D, lane F O J D | Climb from below, tread surfaces and joints under the olive |
| crossing | cross F O J D, beds F O J D | Two approaches, central landing and four handoffs to housing |
| fires | kiln F O J D, fire F J D, charge O | Sealed load gate, firebox and vent, cold and lit cooking fires |
| walls | post J D, port J D, lime F O J D | Laundry supports, returns beside the lower steps, clay wall at the shop |
| shop | shop F O J D, board F O D, shutter O | Lintel, door, board, vessel mouths and window reveal |
| jars | footring F O J D | Handle fillets, neck and weight on the board |
| water | draw F O J D, well F J, soak J D | Pole and carrying cord, drawpot, shaft and outlet to the soak |
| loading | load F O J D, yard F O J D | Unsealed kiln, vessels over vents and the two court approaches |
| wheel | wheel O, brush F J D, heel F O J D | Slip bowl and bound bristles, braced leaf, strap and pivot |
| cut | film-431, film-432, film-431-wide, film-504 | Two sides of the cut, a wider look down at the freight, street reveal |
| feet | film-504 and film-575, then feet F O J D in pairs | Each row samples frames 504 and 575. From the second row the eyes are fixed. |

### Contacts for the district labels

| Label | Sheets and panels |
| --- | --- |
| potters.stair | stairs 1–8, feet 1–10, crossing 5–6 |
| potters.grit | stairs 3–8, crossing 3–4, feet 7–10 |
| potters.crossing | crossing 1–4 and 7–8 |
| potters.yard | loading 5–8, water 5–8 |
| potters.retaining | walls 1–3 and 6–7, stairs 7–8 |
| potters.threshold | shop 1–3, walls 3–4, loading 6–8 |
| potters.socle | walls 3–7, shop 1–2, loading 6–8 |
| potters.render | walls 1–8, shop 1–4 and 8 |
| potters.wall | walls 5–8, shop 1–4 |
| potters.doors | shop 1–4, wheel 5–8 |
| potters.shutters | walls 5 and 8, shop 8 |
| potters.unfired | jars 1–4, shop 5–7, cut 2 |
| potters.trestle | shop 5–6, jars 1 and 3 |
| potters.amphora | walls 5–6, shop 1–2 |
| potters.laundry | walls 1–2, feet 1–2 |
| potters.basin | wheel 1–4 |
| potters.wheel | wheel 1–2 |
| potters.kiln | fires 1–4, loading 1–4 |
| potters.hearth | fires 5–8 |
| potters.wood | fires 1–3 and 5–8 |
| potters.cistern | water 1–6 and 8 |
| potters.drain | water 5–8 |

The second inspection remains the full map of unchanged assets. Shot 4 gives the assembled street context for both passes.

### Assembly and settings

District source `e3fef76`, seed `0x79d362ca`. The isolated build took 4.335 s and produced 2,948 meshes, 2,387,056 triangles and 137,381 placements. The complete city took 129.339 s to build on dev. It contains 33,663 meshes, 64,579,620 unique triangles, 2,190,710 placements and 87 lamps. Use the [locked build](../CONTRACT.md#build-render-and-inspect), then copy `build/render` to `build/potters-r3/render` and create the complete city with `--cache build/potters-r3/city.bin --inventory build/potters-r3/all.tsv --list-cameras build/potters-r3/allviews.tsv`. For the anchor survey run the frozen executable with `POLIS_POTTERS_BED=1`, `--only potters` and `--inventory build/potters-r3/own.tsv`. The records beginning with `potters ` on stderr give the survey.

Use the same executable and `--load build/potters-r3/city.bin --quality preview --bounces 3` with seed 42, centred shutter 1/60 s, original optics and lighting, and default denoising. Use the cameras above in comma-separated batches grouped by EV, resolution, samples and time. Run the complete `--clay` selection first. The two columns for each pass give samples per pixel and exposure in EV. All named inspection cameras and 4 are at time 0 except in the two timed sheets. Use 14.366667 s for both 431 views, 14.4 s for 432, 16.8 s for 504 and 19.166667 s for 575. Assemble each sheet with two columns in `build/analyze sheet`. Widths are per panel.

| Files | Resolution | Clay | Colour | Panel width |
| --- | --- | --- | --- | --- |
| stairs, crossing, walls, fires | 864 × 486 | 6 at −0.68 | 9 at 0 | 324, 286, 260, 324 |
| shop, jars | 864 × 486 | 6 at +0.55 | 9 at +1.14 | 324, 411 |
| water, loading | 864 × 486 | 6 at +1.60 | 9 at +2.24 | 324 |
| wheel | 864 × 486 | 10 at +4.08 | 13 at +5.17 | 324 |
| cut, feet | 960 × 540 | 7 at −0.68 | 10 at 0 | 342, 258 |
| 4 | 1664 × 936 | 8 at −0.68 | 14 at 0 | 820 |

Two closer views use lens overrides to clear foreground leaves and the near edge of the sandals. For walls 7 use `--pos 103.226,20.737,15.524 --target 104.17,20.39,15.381 --vfov 32` at 8 spp and 0 EV in clay, 12 spp and +0.83 EV in colour. For feet 9 and 10 use `--pos 103.171,19.786,23.328 --target 102.465,19.426,24.675 --vfov 23` at 8 spp and −0.25 EV in clay, 12 spp and +0.66 EV in colour. Times are unchanged.

The wider 431 camera preserves the original eye, focus and aperture. It looks toward Y 1.944 with a vertical field of 17.8°. The original two film cameras are unchanged. The district uses the same line endpoints, shelf, board, matching jar position and donkey pad as the second build. The upper firing chamber in `loading` is the kiln being loaded in the third east plot. Compare it with the closed firing kiln in `fires`. The timber laid across the cistern rim and its bound line carry a drawpot through the water surface. The outlet has a 22 mm bore radius at its entrance, its centre at 393 mm and the nominal fill at 377 mm above the yard. Each open channel section falls about 9 mm over the 366 mm interval between sockets.

### Results and limits

The [batch timings](../../out/scratch/potters-r3/timing.txt) include loading and PNG output. Read the first nine lines for clay and repeat in colour. The order is shot 4, street exteriors, shop and jars, water and loading, wheel and door, then the four times 431, 432, 504 and 575. The six lens overrides took 5.68–7.02 s per invocation. The 1664 × 936 context itself took 2.058 s in clay and 2.615 s in colour including PNG encoding.

The [lane comparison](../../out/scratch/potters-r3/surface.png) repeats round 2 at native resolution, 520 × 178 from (794,754) in the original on the left and (869,707) on the right. In [the measurements](../../out/scratch/potters-r3/statistics.txt), reference and render average 119.07 and 114.64 across the full frame. The same order gives 126.45 and 129.04 over the lane. Shadow and sun have a wider spread in the reference, with luma standard deviations of 36.95 and 25.93. The long straight transverse bands have broken up. Some of the smaller joints, the tops of the clay rests and the plaster margins are still angular. The first test revealed bright wedges of backing at the risers. Moving the fill 90 mm farther back and joining the sloped banks cleared them in stairs 4 and crossing 3–4.

The jar cut preserves the same shoulder and grip position. The wider freight image shows the baskets bearing on the quay. The two sails remain visible beyond the linen. The hooves advance between the two sampled times while the handler's sandals stay planted. The hand at the lead is small in this set. Check the separate animal and figure studies for that attachment and intervening motion. The deep interior shows noise at the pivot and under the rim of the slip bowl. The drawpot, overflow and kiln show a single working state each. These pictures do not resolve the concealed internal bearings or demonstrate a draw cycle.

## Round 4 · Wet clay, axle and overflow

[Inspection sheets](../../out/scratch/potters-r4/) pair each `-clay.png` with `-colour.png`. Read all the clay sheets first, two columns across then down. Each bare camera family below expands to face, oblique, join, detail in that order. Prefix all names except 4 with `potters-`. See [optics](../../out/scratch/potters-r4/views.tsv), [placement totals](../../out/scratch/potters-r4/labels.tsv) and [40 unchanged survey points](../../out/scratch/potters-r4/anchors.txt). Prefix labels with `potters.`.

| Sheet | Ordered cameras | Label and contact | Panel px | EV clay / colour |
| --- | --- | --- | ---: | --- |
| wares | footring, rim | unfired 1–8, trestle under bases 1, 3 | 369 | +0.48 / +1 |
| cistern | draw-face, draw-detail, shoe, well-face, well-join | cistern 1–8, drain 6–8, yard 1, 7 | 328 | +1.10 / +1.78 |
| channel | outflow | drain 1–4, yard 1–2, 4 | 340 | +1.13 / +1.91 |
| wheel | wheel, journal | wheel 1–8, basin 1–2, bearing rings 3, 5–8 | 308 | +3.98 / +5.18 |
| landing | stair, cross | stair 1–4, crossing 5–8, grit 2–8, threshold 3 | 329 | −0.53 / +0.24 |
| shop | jars, lime | amphora and chocks 1–4, 6, render over socle 4–8 | 278 | +0.25 / +0.84 |
| fire | fire | hearth and wood 1–4 | 262 | −0.50 / +0.20 |
| city | film-431, film-432, 4, film-503 | freight to unfired 1–2, street 3, unfired 4 | 491 | −0.68 / 0 |

The studio build in `build/potters-r4` uses these [inputs](../../out/scratch/potters-r4/inputs.sha256). The frozen `render` built `own.bin` in 3.930 s with `POLIS_POTTERS_BED=1 --only potters`, and `city.bin` in 197.839 s with all modules. Use `--cache`, `--inventory` and `--list-cameras` together. The city has 48,538 meshes, 91,776,356 unique triangles, 2,437,915 placements and 94 lamps. District counts are 2,980, 2,932,470 and 174,400. In the first channel test the pavers broke through its wet floor. The final cistern and channel sheets use the separate `build/potters-water-r4` build with a 34 mm lower bed, 3 mm higher stream and an interior camera clear of the bail. That district took 4.109 s to build with the same counts. The earlier city cache predates this small courtyard change.

Render one comma list per row with `--load`, `--quality preview --bounces 3`, seed 42, time zero, centred 1/60 s shutter, default lighting per camera and default denoiser. Use 864 × 486 at 7 spp clay then 10 colour. Use 11 and 14 for wheel, 1184 × 666 at 7 and 11 for city. Assemble with `analyze sheet` at the widths above. [Batch times](../../out/scratch/potters-r4/timing.txt), [corrected water times and hashes](../../out/scratch/potters-r4/water.txt) and [city times](../../out/scratch/potters-r4/assembly.txt) include cache loads and PNG output.

Dry jars and jugs on the rack and board share indexed loops between the strap and the outer thrown surface. The survey checks exactly one reverse edge for each directed triangle edge in those meshes. The lining is unpierced. The shoulder pulls up into a flatter strap, then spreads into the neck. Wares 2, 6 and 7 expose the upper bend. Unequal lip compression and the slip follow the wheel section. The separate shared kit still supplies the cargo, open pointed amphora blanks and kiln load.

The pole sits in paired shoes with inboard cord stops. The 391 mm cistern level reaches 20 mm above the inlet invert. Panel 5 looks through the upper portion of the bore, 6 back toward the socket, channel 3 across the jet and 2 and 4 toward the last lap and damp shingle. The wheel journal runs in a sleeve below the loaded head. Fine hardware in shadow is noisy. Some fractured stone edges and hearth rests retain visible facets. The water, wheel, pots and paving are static working states. There is no simulated draw cycle or torque test.

City 1, 2 and 4 use the frame **camera poses** for 431, 432 and 503 with the world held at zero to isolate the silhouettes. Use the director's timed rehearsal for performance and the round 3 timed sheets for the animal and handler. The cargo lips and loops carry across the cut, with bare openings and paler clay on the board. Against [reference 4](../../refs/ref4.png), the doorway, hanging laundry and breaks of sun along the worn track remain readable. City 3 still shows the two sails beyond the loaded animal. Landing 6 omits the neighbouring builders' approaches in the isolated district. Use round 3 crossing 7–8 for those external connections. Channel 3 now shows an uninterrupted dark stream at the socket. The edges of some soil patches around the crossing remain angular.
