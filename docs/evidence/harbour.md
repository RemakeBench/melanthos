# Harbour · round 1

The unloading deck is a return from the eastern mole. A timber trestle carries a stone walking surface at quay level. On the other side of the bay, the western apron ends at the raked walls of six shipsheds. The channel cut runs right through the ordinary shoreline. The vessels, gangway, ship lines, crews, lamps and flames are separate work.

## Interface survey

- All ordinary walking surfaces finish at Y 1.50 m. The quay spans X −150…150 and Z 136…150 except the diagonal cut for the sheds. The cargo berth runs X 112…140.50 and Z 164…170 on its own piles. The adjoining mole carries the final half metre to X 141. The gangway lands about X 124.4, Z 169.1. The [inventory](../../out/scratch/harbour-r1/labels.tsv) bounds the pile work at Z 169.9482 and the deck at 170. The code samples the bare bed every half metre from X 110 to 130 and Z 173 to 179. It requires at least 2.79 m depth there. The dry section below exposes the actual brace line and lower portions of the pilings.
- Each `slip` faces 15° east of south. For index i in 0…5 use s = 3.10 + 6.20 i and horizontal distance t positive toward the sea. The running surface is (−130 + s cos15° + t sin15°, 0.05 − 0.085 t, 150 − s sin15° + t cos15°). The 0.50 m king plank and two 0.34 m side runs at s ± 1.95 extend from t = −41 to 15. The rear stop faces down the ramp at t ≈ −40.52. Two posts at t = −41.18, offset ±0.88 m, project 0.55 m above the ways. Keep the hull inside a 5.64 m width and allow 5.45 m clear height at the edge, 5.90 m at the centre. The roof angle follows the fall of the ramp.
- Each `bollard` gives the lead at the **rope centre**, Y 1.91. Berth leads lie at X 133 and 112.65, Z 169.785. Their post axes are at Z 169.60. Quay pairs have Z 149.785 at X (−76,−64), (−46,−35), (−18,−5), (14,26), (41,52), (72,83), (95,106), (121,134). Dusk pairs have X (45,50) and (59,67), Z = 226 + (145 − X) × 24/102 − 4.29. Ship lines terminate on the highest turn of three-strand rope. Lower turns lead into a slack coil.
- The two inner-quay water steps are centred at X −10 and 62. Descending steps carry `steps` paths. `quay` paths follow the inner apron at Z 142.3, pass through the gate at X −10, run along both arms, and connect cargo stations at Z 167.4. The three berth `porter` spots in plan are (124,167.45), (120.7,166.8), (116,168.9). Keep faces out of the close foreground. Quay `lamp` seats use Y 1.50, Z 149 at X −58, −24, 0, 32, 35, 58, 91 and 127. The berth seat is (114.8,1.50,169), clear of the coil.
- The first packed jar stands on its reed foot at (132.50,1.50,168.40). The paired handles face the camera at a yaw of 1.303 radians. The plug reaches Y 2.251, the cut target for frame 431. Clear routes flank the jars. The moving edges are separate linen valances. They rotate about their sewn upper edges while the tensioned main panels, seam cords, ties and standards remain fixed.

## Inspection procedure

Source [harbour.cpp](../../src/world/harbour.cpp) registers `harbour` at order 60. The root seed is `0x57a7e005`. The dry selection, `--only harbour`, uses 920 meshes, 882,536 unique triangles and 51,037 placements. It omits both the sea and the terrain so embedded members are exposed. [Dry inventory](../../out/scratch/harbour-r1/dry.tsv). The ordinary selection, `--only terrain,harbour`, contains 9,684,263 unique triangles and 369,233 placements. [Inventory](../../out/scratch/harbour-r1/labels.tsv) · [camera list](../../out/scratch/harbour-r1/views.tsv).

The render seed is 42, with two indirect bounces, a centred 1/60 second shutter and time zero except for the named film poses and the wind test. The GPU inspection panels are 1280 × 720 at 8 spp for clay, 12 spp for colour. Standard exposures are −0.80 EV in clay and 0 EV in colour. Three dark details have separate inspection exposures. In clay and colour respectively, `harbour-roof-join` uses +0.90 and +1.50 EV, `harbour-slip-join` uses +2.65 and +4.30 EV, and `harbour-piles-join` uses +0.85 and +2.25 EV. The full panels reside in `build/harbour-r1/` on the development pod. The sheets below preserve each whole frame at reduced size.

In the first clay test, a canopy standard obscured one shed and the outer wash wall formed a uniform line at sea level. The revised build pulls back the canopies, thickens the broken underwater skirts and headwork, steps down the inner masonry and opens ventilation strips in the side walls. A second inspection at ship scale led to recutting the cargo surface. Individual flags fit the adjacent courses, with irregular bevels, wear, recessed joints and deposits of grit at the tie points. The slanted shed bank still appears very small from the east berth. Its full frontage is visible from a separate camera on its axis.

## Panel index

All rows below use panels 1–4 in reading order, left to right across the first row, then the second. The panels show the object, its depth, a connection and a close detail. The numbered views appear in [clay](../../out/scratch/harbour-r1/clay/context.png) and [colour](../../out/scratch/harbour-r1/colour/context.png) in order 1, 6, 7, 8.

| Inventory label | Construction and use | Inspection cameras in panel order | Matched sheets | Context |
| --- | --- | --- | --- | --- |
| `harbour.quay` | Stairhead and apron over cut-back masonry, offset joints and wet lower courses | harbour-quay-face, harbour-quay-oblique, harbour-quay-join, harbour-quay-detail | [Clay](../../out/scratch/harbour-r1/clay/quay.png) · [Colour](../../out/scratch/harbour-r1/colour/quay.png) | 1, 8 |
| `harbour.steps` | Water stair treads, bearings, cheek wall returns and coping | harbour-steps-face, harbour-steps-oblique, harbour-steps-join, harbour-steps-detail | [Clay](../../out/scratch/harbour-r1/clay/steps.png) · [Colour](../../out/scratch/harbour-r1/colour/steps.png) | 1, 8 |
| `harbour.moles` | Paved breakwaters, mitres, wash walls and head markers | harbour-moles-face, harbour-moles-oblique, harbour-moles-join, harbour-moles-detail | [Clay](../../out/scratch/harbour-r1/clay/moles.png) · [Colour](../../out/scratch/harbour-r1/colour/moles.png) | 1, 7 |
| `harbour.armour` | Exposed stone skirt over broken rock and stepped submerged core | harbour-armour-face, harbour-armour-oblique, harbour-armour-join, harbour-armour-detail | [Clay](../../out/scratch/harbour-r1/clay/armour.png) · [Colour](../../out/scratch/harbour-r1/colour/armour.png) | 1, 7 |
| `harbour.shed` | Six halls with ashlar supports on inclined runs, capitals and ledgers | harbour-shed-face, harbour-shed-oblique, harbour-shed-join, harbour-shed-detail | [Clay](../../out/scratch/harbour-r1/clay/shed.png) · [Colour](../../out/scratch/harbour-r1/colour/shed.png) | 1, 6 |
| `harbour.roof` | Tiled gables, valley drains, tie beams, rake mouldings and louvres | harbour-roof-face, harbour-roof-oblique, harbour-roof-join, harbour-roof-detail | [Clay](../../out/scratch/harbour-r1/clay/roof.png) · [Colour](../../out/scratch/harbour-r1/colour/roof.png) | 1, 6, 7 |
| `harbour.slip` | Rail pitch, keelway and outer runs, rear stop and dogs pinned to sleepers | harbour-slip-face, harbour-slip-oblique, harbour-slip-join, harbour-slip-detail | [Clay](../../out/scratch/harbour-r1/clay/slip.png) · [Colour](../../out/scratch/harbour-r1/colour/slip.png) | 1, 6 |
| `harbour.berth` | Cargo return on stringers, plank bed and staggered stone flags | harbour-berth-face, harbour-berth-oblique, harbour-berth-join, harbour-berth-detail | [Clay](../../out/scratch/harbour-r1/clay/berth.png) · [Colour](../../out/scratch/harbour-r1/colour/berth.png) | 6 |
| `harbour.piles` | Pile rows, braced transoms, fishplates and growth at the waterline | harbour-piles-face, harbour-piles-oblique, harbour-piles-join, harbour-piles-detail | [Clay](../../out/scratch/harbour-r1/clay/piles.png) · [Colour](../../out/scratch/harbour-r1/colour/piles.png) | 6 |
| `harbour.bollard` | Checked post, oak pin, wedges and rope turns | harbour-bollard-face, harbour-bollard-oblique, harbour-bollard-join, harbour-bollard-detail | [Clay](../../out/scratch/harbour-r1/clay/bollard.png) · [Colour](../../out/scratch/harbour-r1/colour/bollard.png) | 6, 8 |
| `harbour.coil` | Working end leading off the lowest turn to a loose three-strand coil | harbour-coil-face, harbour-coil-oblique, harbour-coil-join, harbour-coil-detail | [Clay](../../out/scratch/harbour-r1/clay/coil.png) · [Colour](../../out/scratch/harbour-r1/colour/coil.png) | 6 |
| `harbour.awning` | Stitched linen, corner ties, pinned braces and flapping hem | harbour-awning-face, harbour-awning-oblique, harbour-awning-join, harbour-awning-detail | [Clay](../../out/scratch/harbour-r1/clay/awning.png) · [Colour](../../out/scratch/harbour-r1/colour/awning.png) | 6, 8 |
| `harbour.net` | Seine draped over cordage, stone weights and bark floats | harbour-net-face, harbour-net-oblique, harbour-net-join, harbour-net-detail | [Clay](../../out/scratch/harbour-r1/clay/net.png) · [Colour](../../out/scratch/harbour-r1/colour/net.png) | 6 |
| `harbour.mending` | Hung seine, diagonal feet, knotted headrope and tied float | harbour-mending-face, harbour-mending-oblique, harbour-mending-join, harbour-mending-detail | [Clay](../../out/scratch/harbour-r1/clay/mending.png) · [Colour](../../out/scratch/harbour-r1/colour/mending.png) | 1, 8 |
| `harbour.freight` | Packed transport jars, pointed toes nested in reed and tied stoppers | harbour-freight-face, harbour-freight-oblique, harbour-freight-join, harbour-freight-detail | [Clay](../../out/scratch/harbour-r1/clay/freight.png) · [Colour](../../out/scratch/harbour-r1/colour/freight.png) | 6 |
| `harbour.crates` | Planked cases, corner stiffening, foot contact and pierced rope handles | harbour-crates-face, harbour-crates-oblique, harbour-crates-join, harbour-crates-detail | [Clay](../../out/scratch/harbour-r1/clay/crates.png) · [Colour](../../out/scratch/harbour-r1/colour/crates.png) | 6 |
| `harbour.bales` | Bundles under shelter, compression and crossed ties | harbour-bales-face, harbour-bales-oblique, harbour-bales-join, harbour-bales-detail | [Clay](../../out/scratch/harbour-r1/clay/bales.png) · [Colour](../../out/scratch/harbour-r1/colour/bales.png) | 6 |
| `harbour.baskets` | Open packing baskets, stake and weft, wrapped grips | harbour-baskets-face, harbour-baskets-oblique, harbour-baskets-join, harbour-baskets-detail | [Clay](../../out/scratch/harbour-r1/clay/baskets.png) · [Colour](../../out/scratch/harbour-r1/colour/baskets.png) | 6 |

### Bearings, moving cloth and guest vessels

| Feature | Inspection cameras and time | Matched sheets |
| --- | --- | --- |
| Exposed ways and pile line with water and ground omitted | harbour-slip-dry, harbour-slip-sleeper, harbour-piles-dry, harbour-berth-bottom | [Clay](../../out/scratch/harbour-r1/clay/dry.png) · [Colour](../../out/scratch/harbour-r1/colour/dry.png) |
| Mole return, broken armour, descending steps and tip | harbour-moles-join, harbour-moles-arm, harbour-moles-stair, harbour-moles-detail | [Clay](../../out/scratch/harbour-r1/clay/turns.png) · [Colour](../../out/scratch/harbour-r1/colour/turns.png) |
| Valance hinges with corner lashings fixed | harbour-awning-move at 0, 0.2, 0.4 and 0.6 seconds | [Clay](../../out/scratch/harbour-r1/clay/wind.png) · [Colour](../../out/scratch/harbour-r1/colour/wind.png) |
| Mooring turn, landing, dusk boats and open berth | harbour-use-hawser, harbour-use-landing, harbour-use-pair, harbour-use-channel at time zero | [Clay](../../out/scratch/harbour-r1/clay/contact.png) · [Colour](../../out/scratch/harbour-r1/colour/contact.png) |
| Approach and anchorages with ships | Views 1, 6, 7 and 8 at time zero | [Clay](../../out/scratch/harbour-r1/clay/anchorage.png) · [Colour](../../out/scratch/harbour-r1/colour/anchorage.png) |
| Approach and cargo track | harbour-frame-0, harbour-frame-215, harbour-frame-216, harbour-frame-287 | [Clay](../../out/scratch/harbour-r1/clay/poses1.png) · [Colour](../../out/scratch/harbour-r1/colour/poses1.png) |
| Jar cut and golden reverse | harbour-frame-360, harbour-frame-431, harbour-frame-1296, harbour-frame-1583 | [Clay](../../out/scratch/harbour-r1/clay/poses2.png) · [Colour](../../out/scratch/harbour-r1/colour/poses2.png) |
| Furled yard and dusk pair | harbour-frame-1584, harbour-frame-1655, harbour-frame-1656, harbour-frame-1764 | [Clay](../../out/scratch/harbour-r1/clay/poses3.png) · [Colour](../../out/scratch/harbour-r1/colour/poses3.png) |

The last five rows use `--only terrain,harbour,ships` to check the join with guest vessels. See their [inventory](../../out/scratch/harbour-r1/use.tsv) and [camera list](../../out/scratch/harbour-r1/use-views.tsv). Each named film camera comes from `sampleFilm(f)` at time f/30 seconds. These are isolated stills. All movement represented is in the source scene, including the short exposed hems, guests and sea. There are no separate shoreline shader effects owned by this module.

### Reference comparison

At [view 6](../../out/scratch/harbour-r1/compare.png) the reference is on the left and the test is on the right. The same selection with guest vessels rendered at 1920 × 1080, 16 spp, two bounces and 0 EV on the RTX A4500. Scene loading took 0.528 s. The frame took 1.519 s including PNG output. The [whole-frame measurements](../../out/scratch/harbour-r1/stats.txt) give display luma 117.74 ± 56.36 and HSV saturation 48.43% against 128.78 ± 61.25 and 33.16% in the reference. The dark hull and saturated sky and water occupy more of the view. The deck is warmer and the far slips are smaller than in the reference. The character of the marker stones and their ochre bands is a design choice. The technical plans govern berth dimensions and shed placement.

## Reproduction

Run through a slotted `ops/remote` call on the shared GPU pod after building the project. Generate a cache once per selection. Use the same `--load` cache for both passes and select the camera names above. These examples show the packed jar and the film pose on the cut.

```sh
b=build/harbour-r1
o=out/scratch/harbour-r1
mkdir -p "$b" "$o"
./build/render --only terrain,harbour --cache "$b/test.bin" --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv"
./build/render --only harbour --cache "$b/dry.bin" --inventory "$o/dry.tsv"
./build/render --only terrain,harbour,ships --cache "$b/use.bin" --inventory "$o/use.tsv" --list-cameras "$o/use-views.tsv"
./build/render --load "$b/test.bin" --clay --exposure -.8 --spp 8 --w 1280 --shot harbour-freight-face,harbour-freight-oblique,harbour-freight-join,harbour-freight-detail --out "$b/clay"
./build/render --load "$b/test.bin" --spp 12 --w 1280 --shot harbour-freight-face,harbour-freight-oblique,harbour-freight-join,harbour-freight-detail --out "$b/colour"
./build/render --load "$b/use.bin" --clay --exposure -.8 --spp 8 --w 1280 --shot harbour-frame-431 --time 14.36666667 --out "$b/use-clay"
./build/render --load "$b/use.bin" --spp 12 --w 1280 --shot harbour-frame-431 --time 14.36666667 --out "$b/use-colour"
```

The separate presentations deliberately show the load-bearing work with no hull covering it, then the actual boarding plank and lines in use. The port-only tests leave the surrounding town and adjacent modules out of frame. The full opening and dusk views still depend on the other builders for the landward skyline, galleys, stevedores and practical lights. The skirts are fixed stone by the sea module's mean waterline. Moving waves use the sea shader's optical displacement.

## Round 2 · The working quay

### Survey and inspection

The walkway and cargo level, slip pitch, lead centres, lamp seats, jar cut and pedestrian marks in the first survey are unchanged. The [new module inventory](../../out/scratch/harbour-r2/dry.tsv) has 18 labels and bounds the cargo piles at Z 169.9482. The post axes are still at Z 169.60 on the cargo return, with both rope leads at Z 169.785 and Y 1.91. The clear landing spans X 122.7…125.5. A row of pinned sleepers supports each inclined rail. The top of the side rails and the shoulders of the king plank remain on the specified running plane. The compression marks run a few millimetres below it.

A frozen renderer on the development RTX A4500 built the [assembled city](../../out/scratch/harbour-r2/build.log) including the new handle variant from the carrying case kit. The [full inventory](../../out/scratch/harbour-r2/labels.tsv) has 1,727,250 placements and the [camera list](../../out/scratch/harbour-r2/views.tsv) gives both the inspection angles and sampled film poses. The [isolated selection](../../out/scratch/harbour-r2/dry.log) uses 1,047 meshes, 1,374,162 unique triangles and 78,855 placements. Source seed `0x57a7e005`, render seed 42, centred 1/60 s shutter. The individual 1152 × 648 frames use two indirect bounces and denoising. Both passes share camera and time. Clay uses seven samples per pixel and −0.75 EV, colour twelve samples and 0 EV. Time is zero except for the timed sheets.

Read each pair from left to right, then down. Panels 1–4 in the first sixteen rows take the suffixes `face`, `oblique`, `join`, `detail`, with `harbour-` and the label stem in front. For example, the fourth panel of Quay is `harbour-quay-detail`. Extra panel names omit only the prefix `harbour-`. The complete city appears in [context clay](../../out/scratch/harbour-r2/clay/context.png) and [context colour](../../out/scratch/harbour-r2/colour/context.png) at numbered views 1, 6, 7, 8 in that order. Inspect the arm, slips and landing against [1](../../refs/ref1.png), the cargo against [6](../../refs/ref6.png), the high reverse against [7](../../refs/ref7.png) and the candlelit quay against [8](../../refs/ref8.png).

| Inventory label | Panel key and contact | Paired sheets |
| --- | --- | --- |
| `harbour.quay` | Loading apron, road and outlet. 5–6 quay-coping, quay-head | [Clay](../../out/scratch/harbour-r2/clay/quay.png) · [Colour](../../out/scratch/harbour-r2/colour/quay.png) |
| `harbour.moles` | Wash wall, mitre and seamark. 5–6 moles-stair, moles-arm | [Clay](../../out/scratch/harbour-r2/clay/moles.png) · [Colour](../../out/scratch/harbour-r2/colour/moles.png) |
| `harbour.armour` | Toe, cleaved faces, support. 5–6 armour-packed, armour-foot | [Clay](../../out/scratch/harbour-r2/clay/armour.png) · [Colour](../../out/scratch/harbour-r2/colour/armour.png) |
| `harbour.slip` | Ramps and heel stop. 5–6 slip-grease, slip-loaded | [Clay](../../out/scratch/harbour-r2/clay/ways.png) · [Colour](../../out/scratch/harbour-r2/colour/ways.png) |
| `harbour.piles` | Wet band, bearings and shoulders. 5–6 piles-brace, piles-dry | [Clay](../../out/scratch/harbour-r2/clay/piles.png) · [Colour](../../out/scratch/harbour-r2/colour/piles.png) |
| `harbour.berth` | Plank bed, stone flags and restraint. 5–6 berth-peg, berth-flags | [Clay](../../out/scratch/harbour-r2/clay/berth.png) · [Colour](../../out/scratch/harbour-r2/colour/berth.png) |
| `harbour.bollard` | Post and turns. 5–6 bollard-wedge, bollard-head | [Clay](../../out/scratch/harbour-r2/clay/ropes.png) · [Colour](../../out/scratch/harbour-r2/colour/ropes.png) |
| `harbour.coil` | Loose end leaving the hitch. 5–6 coil-end, use-hawser | [Clay](../../out/scratch/harbour-r2/clay/slack.png) · [Colour](../../out/scratch/harbour-r2/colour/slack.png) |
| `harbour.net` | Loose seine, crossings over the hemp, stone sinkers and bark floats | [Clay](../../out/scratch/harbour-r2/clay/net.png) · [Colour](../../out/scratch/harbour-r2/colour/net.png) |
| `harbour.awning` | Shade, lashings, posts and corner. 5–6 awning-side, awning-move | [Clay](../../out/scratch/harbour-r2/clay/canvas.png) · [Colour](../../out/scratch/harbour-r2/colour/canvas.png) |
| `harbour.crates` | Full group and foot contact. 5–6 crates-lid, crates-runner | [Clay](../../out/scratch/harbour-r2/clay/cases.png) · [Colour](../../out/scratch/harbour-r2/colour/cases.png) |
| `harbour.steps` | Treads, bearings and cheeks at the two landings | [Clay](../../out/scratch/harbour-r2/clay/steps.png) · [Colour](../../out/scratch/harbour-r2/colour/steps.png) |
| `harbour.shed` | Six covered runs, side bearings and capitals | [Clay](../../out/scratch/harbour-r2/clay/sheds.png) · [Colour](../../out/scratch/harbour-r2/colour/sheds.png) |
| `harbour.roof` | Eaves, ventilated gable and timber roof structure | [Clay](../../out/scratch/harbour-r2/clay/roof.png) · [Colour](../../out/scratch/harbour-r2/colour/roof.png) |
| `harbour.mending` | Drying seine, braced posts and float | [Clay](../../out/scratch/harbour-r2/clay/mending.png) · [Colour](../../out/scratch/harbour-r2/colour/mending.png) |
| `harbour.freight` | Sealed transport jars in reed stands | [Clay](../../out/scratch/harbour-r2/clay/jars.png) · [Colour](../../out/scratch/harbour-r2/colour/jars.png) |
| `harbour.bales` | Tied bales and seam contact in 1–4 | [Clay](../../out/scratch/harbour-r2/clay/packing.png) · [Colour](../../out/scratch/harbour-r2/colour/packing.png) |
| `harbour.baskets` | Faces, oblique, bearing and woven rim use baskets-face, baskets-oblique, baskets-join, baskets-detail in 8, 5, 6, 7 | [Clay](../../out/scratch/harbour-r2/clay/packing.png) · [Colour](../../out/scratch/harbour-r2/colour/packing.png) |
| `harbour.crates`, `harbour.baskets` | crates-wool, crates-jugs, crates-bolt, baskets-face | [Clay](../../out/scratch/harbour-r2/clay/unpacking.png) · [Colour](../../out/scratch/harbour-r2/colour/unpacking.png) |
| `harbour.slip`, `harbour.berth`, `harbour.piles` | slip-dry, slip-sleeper, berth-bottom, berth-pass | [Clay](../../out/scratch/harbour-r2/clay/support.png) · [Colour](../../out/scratch/harbour-r2/colour/support.png) |
| Ship contacts | use-hawser, use-landing, use-pair, use-channel | [Clay](../../out/scratch/harbour-r2/clay/ships.png) · [Colour](../../out/scratch/harbour-r2/colour/ships.png) |
| Moving shade | Each row shows awning-move then awning-side. Top to bottom at 0, 0.39, 0.78 and 1.17 s | [Clay](../../out/scratch/harbour-r2/clay/wind.png) · [Colour](../../out/scratch/harbour-r2/colour/wind.png) |
| Assembled film poses | `harbour-frame-F` at F/30 s. Frames 0, 215, 216, 287, 300, 431, 1656, 1764 | [Clay](../../out/scratch/harbour-r2/clay/track.png) · [Colour](../../out/scratch/harbour-r2/colour/track.png) |

The isolated selection uses `--only harbour` to expose members below the water and behind the hull. This applies to all steps, piles 1, 3, 5, 6, berth 1, support 1–3 and all moving shade panels. Piles 3 and 5 have inspection exposures +0.8 and +1.85 EV for clay and colour. Roof 3 uses +0.9 and +1.5 EV. Ways 3 uses +2.65 and +4.3 EV to reach the stop inside the shed. The remainder comes from the assembled city.

### Changes after inspection

* **Waterfront.** Eight stone drains drop from 13 to 85 mm across five rows of flags. Each discharges over a projecting spout on corbels. The first test exposed bare terrain behind the upper course. Deeper returns now cover it, with repair stones and grit in the failing joints. The mole has irregular coping, packed armour down to a submerged footing and a painted stone mark wedged into its socket. Some blocks divide along a tilted fracture. Neighbouring fractures looked parallel in the first clay pass, so their planes, chips and displacements now vary independently.
* **Working surfaces.** Recessed fastenings, bruised channels and grease interrupt the tops of the haulways. On the cargo apron, oak edge members retain the flags. Gaps drain the bed. Splits, wet bands, incrustation, washer plates and retaining pins distinguish the battered piles from the dry beams above them. The main post receives a wedged crosspin through its bore. The merchant's lead meets the first turn at (133, 1.91, 169.785).
* **Ropes and canvas.** The hawser runs down to a loose coil whose later turns settle over the earlier ones. The second rope pile supports a weighted net. Its knotted mesh follows a tensioned surface over the settled turns. This method approximates contact and can leave local intersections between fibres. The awning has a stitched patch, fixed ends, 18 moving bands with shared edge displacement and four separately swinging hems. The motion repeats at 0.32–0.53 Hz per shade, with faster hems. This is a prescribed cycle without cloth collision simulation.
* **Packing.** A lashed lid covers the case at X 130.19, Z 168.10. The case at 129.47, 168.68 has a lower grip from the carrying case kit and two empty spaces among the wool rolls. One roll lies on folded cloth by the edge. Two jugs rest in packing at 128.92, 167.84. The cases sit at different angles, clear of the plank and the footpath. The frame 431 jar remains on its reed stand at 132.5, 168.4.

### Reproduction and checks

The following slotted calls repeat one construction study and the jar cut using the renderer and frozen city in the development build. Change the comma-separated camera list using the panel key. For dry studies use `--only harbour` in place of the cache load. The sheet maker uses two columns and a panel width of 528 px for the construction studies, 832 px for context, 624 px for the film track and 512 px for wind.

```sh
ops/remote 'b=build/harbour-r2
mkdir -p $b/repeat
$b/render --load $b/city.bin --w 1152 --spp 7 --bounces 2 --clay --exposure -.75 --shot harbour-armour-face,harbour-armour-oblique,harbour-armour-join,harbour-armour-detail,harbour-armour-packed,harbour-armour-foot --out $b/repeat
build/analyze sheet $b/repeat/armour.png 2 528 $b/repeat/shotharbour-armour-{face,oblique,join,detail,packed,foot}.png'
ops/remote 'b=build/harbour-r2
$b/render --load $b/city.bin --w 1152 --spp 12 --bounces 2 --time 14.36666667 --shot harbour-frame-431 --out $b/repeat'
```

The [clearance check](../../out/scratch/harbour-r2/clearance.log) on this same assembly passed all eight still cameras, 1,800 shutter centres, 15 moves and both holds. After allowing for lens radius and shutter travel, still 6 clears the berth by 1.6678 m and still 8 clears the mole by 2.0562 m. At frame 431 the berth is 1.0155 m clear. The final move has 2.0561 m minimum clearance at frame 1762. This test checks the lens against the scene. It does not certify mutual clearance of moving hulls or ropes.

In the assembled views, the landing bears on the flags and the mooring turns meet the ship's lead. The main shade lifts while the end ties hold. The row of flags is still more regular inland than along the worn outer edge. The back of the slip and the underside of the jetty fall into deep shadow in the ordinary views, so use Ways 3, Piles 5 and Support 1–3 to check the bearings. The two dusk boats frame the lit wall from the revised eye. Their separate leads and hull motion remain part of the ship inspection.

## Round 3 · From the mole heads to the back of the quay

The earlier wide views made both breakwaters look very slight, particularly against the light in [reference 1](../../refs/ref1.png). The lamp line in [reference 8](../../refs/ref8.png) also has working depth behind it. I kept the surveyed centrelines, moorings, lamp points, free road and slip alignments, and rebuilt the outside section of the moles and the bays behind the lamps. Compare Context 1 and 4 with Entrance 1–3 and Dusk. For [reference 6](../../refs/ref6.png), check the shaded load contacts in Bearing and Jars. Context 3 and Track 4 show the arms from inland, including the reverse from [reference 7](../../refs/ref7.png).

### Panel key

The [build](../../out/scratch/harbour-r3/build.log) and [inventory](../../out/scratch/harbour-r3/labels.tsv) cover all nineteen world modules, 31,187 meshes, 54,500,772 unique triangles, 2,052,359 placements and 84 lamps. The [harbour alone](../../out/scratch/harbour-r3/dry.tsv) occupies [1,095 meshes, 1,914,558 unique triangles and 87,324 placements](../../out/scratch/harbour-r3/dry.log). The [camera list](../../out/scratch/harbour-r3/views.tsv) uses the prefix `harbour-` before each named view below. The first four panels for a single named subject show its face, oblique view, join and detail in that order unless the row gives four explicit names. Numbered stills use the director cameras. Read each pair left to right, then down.

| Sheet and inventory label | Panel order and contact | Paired sheets |
| --- | --- | --- |
| Quay · `harbour.quay` | quay 1–4, quay-head, quay-coping. Outlet and pavement above the retained wall | [Clay](../../out/scratch/harbour-r3/clay/quay.png) · [Colour](../../out/scratch/harbour-r3/colour/quay.png) |
| Steps · `harbour.steps` | steps 1–4, steps-wear, moles-stair. Quay landing and breakwater flight | [Clay](../../out/scratch/harbour-r3/clay/steps.png) · [Colour](../../out/scratch/harbour-r3/colour/steps.png) |
| Arms · `harbour.moles` | moles 1–4, moles-band, moles-counter. End return, bed and elbow | [Clay](../../out/scratch/harbour-r3/clay/arms.png) · [Colour](../../out/scratch/harbour-r3/colour/arms.png) |
| Armour · `harbour.armour` | armour 1–4, armour-packed, armour-foot. Outer slope from each side and low at the water | [Clay](../../out/scratch/harbour-r3/clay/armour.png) · [Colour](../../out/scratch/harbour-r3/colour/armour.png) |
| Entrance · `harbour.moles`, `harbour.armour`, `harbour.shed`, `harbour.roof` | moles-entry, moles-exit, moles-arm, quay-lading | [Clay](../../out/scratch/harbour-r3/clay/entrance.png) · [Colour](../../out/scratch/harbour-r3/colour/entrance.png) |
| Coil · `harbour.coil` | coil 1–4, coil-end, coil-underside. Crossings, whipping, bearing on flags | [Clay](../../out/scratch/harbour-r3/clay/coil.png) · [Colour](../../out/scratch/harbour-r3/colour/coil.png) |
| Hawser · `harbour.bollard`, `harbour.coil` | bollard 1–4, coil-lead, use-hawser. Standing part into ship lead and slack into coil | [Clay](../../out/scratch/harbour-r3/clay/hawser.png) · [Colour](../../out/scratch/harbour-r3/colour/hawser.png) |
| Clear · `harbour.coil`, `harbour.net`, `harbour.quay` | coil-safe, coil-work, quay-edge, use-pair. Revised X83 turn, working feet and moorings | [Clay](../../out/scratch/harbour-r3/clay/clear.png) · [Colour](../../out/scratch/harbour-r3/colour/clear.png) |
| Bales · `harbour.bales` | bales 1–4, bales-binding, bales-exposed. Sheltered and sunlit packs | [Clay](../../out/scratch/harbour-r3/clay/bales.png) · [Colour](../../out/scratch/harbour-r3/colour/bales.png) |
| Racks · `harbour.racks`, `harbour.crates`, `harbour.bales`, `harbour.baskets` | racks 1–4, racks-second, racks-work. Bracing, post foot, shelves and retained stock | [Clay](../../out/scratch/harbour-r3/clay/racks.png) · [Colour](../../out/scratch/harbour-r3/colour/racks.png) |
| Shade · `harbour.awning` | awning 1–4, awning-high, awning-high-angle. Landing and high trading bays | [Clay](../../out/scratch/harbour-r3/clay/shade.png) · [Colour](../../out/scratch/harbour-r3/colour/shade.png) |
| Wind · `harbour.awning` | Each row pairs awning-high with awning-high-angle at 0, 0.39, 0.78 and 1.17 s | [Clay](../../out/scratch/harbour-r3/clay/wind.png) · [Colour](../../out/scratch/harbour-r3/colour/wind.png) |
| Dusk · Quay, canopies, lamps and housing | evening, evening-gate, evening-west, evening-bank with lighting 8 | [Clay](../../out/scratch/harbour-r3/clay/dusk.png) · [Colour](../../out/scratch/harbour-r3/colour/dusk.png) |
| Bearing · `harbour.berth`, `harbour.freight`, `harbour.net`, `harbour.crates` | use-landing, berth-pass, berth-flags, freight-sole, net-face, crates-runner | [Clay](../../out/scratch/harbour-r3/clay/bearing.png) · [Colour](../../out/scratch/harbour-r3/colour/bearing.png) |
| Jars · `harbour.freight` | frame-431, freight-cut, freight-low, freight-sole. Film eye, widened view, low eye and contacts at 14.36666667 s | [Clay](../../out/scratch/harbour-r3/clay/jars.png) · [Colour](../../out/scratch/harbour-r3/colour/jars.png) |
| Work · `harbour.slip`, `harbour.shed`, `harbour.roof` | slip-angle, slip-loaded, slip-enter, slip-detail. Six slips, occupied bay and ramp | [Clay](../../out/scratch/harbour-r3/clay/work.png) · [Colour](../../out/scratch/harbour-r3/colour/work.png) |
| Context · Harbour in the city | Stills 1, 6, 7, 8 at time zero | [Clay](../../out/scratch/harbour-r3/clay/context.png) · [Colour](../../out/scratch/harbour-r3/colour/context.png) |
| Track · Film eyes | frame-215, frame-216, frame-287, frame-1296, frame-1764, frame-300, each at its own frame / 30 s | [Clay](../../out/scratch/harbour-r3/clay/track.png) · [Colour](../../out/scratch/harbour-r3/colour/track.png) |

The `harbour.piles` and `harbour.mending` assemblies retain the Piles and Mending views in round 2. For more views inside the loaded slips see the galleys inspection.

### Construction and corrections

* Both arms retain the 9 m plan width of the main platform. Seven stepped beds of quarried rock extend outward beneath the wash. Along the exposed top, three full 584 mm courses carry an interrupted fourth. Five courses turn at the head, seven meet at the elbow. Alternating headers pass through the bisector. The first clay showed thin, pointed projections in the broken stone. I limited the extreme cuts of the 68 rock forms, set their cleavages at different rakes, and packed gaps between larger pieces with shims.
* The apron has smaller edge breaks, backing under the coping and at the drains, salt loss beside the joints and projecting outlets. Each tread uses 41 cross sections with local damage and two wear paths through the nosing. The central landing stays open.
* Three laid strands follow a single transported frame from the turns on the post through the transition into the loose end. Sampling the fall every 6 mm lets later turns settle over the earlier ones. Repeated projection against the floor and crossing heights rounds the approaches. This is a shaped compressed rope. Local contact between fibres is approximate. The first clearance test located a worker's foot at the coil beside X83. I turned the fall to the opposite hand at that post and repeated the test with the nearby seine.
* Five local wool packs vary in fill, end folds, seam placement and pressure under the bindings. The cords follow the compressed tracks and turn back on themselves at the knots. Shipboard cargo retains the original shared kit.
* Twenty-four waterfront canopies now frame open intervals at different heights. Twelve braced stands carry three levels of cases, wool and basketry. The cargo stays drawn back under cover both day and evening. The three shades on the landing retain their stations. The nearest new awning edge is at Z136.356 m. The gate, routes, gangway and lamp points stay fixed.

### Clearances and scope

The [ship survey](../../out/scratch/harbour-r3/build.log) includes the outer edges of the breakwaters, steps and submerged rock. The west arm stays at X ≤ −30.4613 m and Z ≤ 279.755 m, the east at X ≥ 35.4803 m and Z ≤ 262.616 m. At least 65.94 m separates their X extents. The incoming ship's surveyed rocking envelope starts with X between −40.7999 and −22.9724 m, Z between 340.628 and 360.851 m. It translates by (+0.45, −1.43) m/s. Projecting the minimum X and Z of that envelope and the maximum X and Z of the west arm on the unit normal parallel to (1.43, 0.45) leaves more than 8.4 m throughout the transit. At 60 s the ship's easternmost X is still 31.45 m short of the east arm. Reversing this same envelope along this line would leave the same room. There is no separate outbound manoeuvre in the film.

The low cargo hull envelope clears the reserved pier shelf by 2.1235 m. The two dusk boats and the vessel by the stair have 8.584, 7.972 and 3.454 m respectively to the nominal inner line of the east arm in the survey. These latter figures measure from the design line offset 4.5 m from the axis. They do not include projecting masonry or the intentional line and gangway contacts.

The [shore check](../../tests/quay.cpp) reconsiders all 5,802 life placements on each of 181 samples, every tenth frame plus 1799. It filters by each part's centre, Y 0.65–5.45 m, on the quay within |X| < 152 m and Z 134–151.65 m or on the landing at X 110–143 m and Z 162.75–171 m. It takes the furniture from these zones at time zero and includes all canopies. At most 1,274 life placements are in range of the 2,403 pieces of furniture. The test pads transformed bounds by half the shutter travel plus 0.5 mm on each side and subdivides close pairs up to 22 levels. The [results](../../out/scratch/harbour-r3/quay.log) give conservative lower bounds at those times. Coils and workers clear by 0.4945 m, stands and people by 1.2568 m, coils and seines by 0.1631 m. The smallest reported separations for the canopies and tripods are 0.1600 m, the subdivision threshold. A person entering after time zero remains eligible. Parts outside the spatial limits and the intervening unsampled times are beyond this check.

The [camera check](../../out/scratch/harbour-r3/clearance.log) passed all eight stills, 1,800 shutter centres, 15 moves and both holds on the assembled city with the revised X83 turn. The margin after lens radius and shutter travel is 1.6678 m at still 6, 2.0532 m at still 8, 1.0155 m at frame 431 and 2.0531 m at frame 1762 on the final move.

### Inspection conditions and reproduction

The paired passes share the same assembled scene, camera, times and centred 1/60 s shutter. The source seed is `0x57a7e005`, ray seed 42. The RTX A4500 rendered whole 1056 × 594 frames with two indirect bounces and denoising. Clay used 7 samples per pixel at −0.72 EV and colour 13 at 0 EV. Work 3 alone uses +1.30 and +2.38 EV respectively to inspect the shadow behind the colonnade. All other shadow and load contacts use the ordinary light. The sheets reduce the whole frames to 464 px per panel, 840 for Context, 548 for Dusk, 528 for Jars and Track and 412 for Wind.

The frozen development build is in `build/harbour-r3`. The renderer, camera check and shore check were copied from `build/render`, `build/director_check` and `build/quay_check`. The renderer built a single full cache with `POLIS_SHIPS_AUDIT=1` for the paired evidence. To repeat a sample on the development pod while the cache is present, run the following from the project root.

```sh
ops/remote --noslot 'b=build/harbour-r3
$b/quay $b/city2.bin
$b/check2 $b/city2.bin'
ops/remote 'b=build/harbour-r3
mkdir -p $b/repeat
$b/render2 --load $b/city2.bin --w 1056 --bounces 2 --clay --spp 7 --exposure -.72 --shot harbour-coil-face,harbour-coil-oblique,harbour-coil-join,harbour-coil-detail,harbour-coil-end,harbour-coil-underside --out $b/repeat
build/analyze sheet $b/repeat/coil.png 2 464 $b/repeat/shotharbour-coil-{face,oblique,join,detail,end,underside}.png'
ops/remote 'b=build/harbour-r3
$b/render2 --load $b/city2.bin --w 1056 --bounces 2 --spp 13 --time 14.36666667 --shot harbour-frame-431,harbour-freight-cut,harbour-freight-low,harbour-freight-sole --out $b/repeat'
```

The new crowns remain visible from the sea even in backlight. The openings between the lit bays show the road and lower doorways, though the distant silhouettes of the timber stands still merge with the people in places. The gangway end, runners, reed feet and shaded packs cast shadows on the flags. Jars 2–4 show the full near group and its bearings, keeping the crop of the actual cut in Jars 1. The repeated light scuffs and applied handle roots on the shared vessel remain visible at that distance. The slip interior remains dark from the water. Work 3 isolates the bearing in shade and the [galley inspection](galleys.md) covers the inside supports.

## Round 4 · Landing, parapet and seaward toe

The views below cover the three residual subjects in [64](../LOG.md#64--the-landing-bays-and-the-two-arms). Compare [the seaward profile](../../refs/ref1.png), the edge of the basin in [6](../../refs/ref6.png) and the landing below the gate in [8](../../refs/ref8.png). The first neutral inspection still showed bare backing below the seaward rubble and small angular stones perched on broad faces. I carried the submerged facing down to the bed, added separate supporting courses under the lower steps, and made the placement test for smaller stones more selective. I also recut the top edge of each riser. The first close view showed a smooth transition into the tread where the stone should have broken away.

### Panel key

Read across and then down. Use the prefix `harbour-` on the named views in the [camera list](../../out/scratch/harbour-r4/views.tsv). The standard first four panels in the first three rows use the suffixes face, oblique, join and detail in that order. Water is the only three-column sheet. Every panel shows its whole frame.

| Label | Panel names and contacts | Evidence |
| --- | --- | --- |
| Steps · `harbour.steps` | steps 1–4, steps-wear, steps-nose. Quay landing in use, margins to the road, eroded lips and cheek returns | [Clay](../../out/scratch/harbour-r4/clay/steps.png) · [Colour](../../out/scratch/harbour-r4/colour/steps.png) |
| Moles · `harbour.moles` | moles 1–4, moles-band, moles-counter. Entrance, walked route, elbow, marker, fitted ends and staggered inner corner | [Clay](../../out/scratch/harbour-r4/clay/moles.png) · [Colour](../../out/scratch/harbour-r4/colour/moles.png) |
| Armour · `harbour.armour` | armour 1–4, armour-ledge, armour-shell. Rubble, pockets below the wall and calcareous growth on a face in the spray zone | [Clay](../../out/scratch/harbour-r4/clay/armour.png) · [Colour](../../out/scratch/harbour-r4/colour/armour.png) |
| Passage · Occupied arms and the water | moles-cap, moles-turn, moles-traffic, moles-stair, still 1 and still 8 | [Clay](../../out/scratch/harbour-r4/clay/passage.png) · [Colour](../../out/scratch/harbour-r4/colour/passage.png) |
| Dry · Stair and rock bearings | steps-seat, steps-shore, moles-stair, armour-seat, armour-wash, armour-foot. Terrain and harbour, exposed bed and no occupants | [Clay](../../out/scratch/harbour-r4/clay/dry.png) · [Colour](../../out/scratch/harbour-r4/colour/dry.png) |
| Water · Wet and dry contacts | Each row repeats steps-shore, armour-wash, armour-foot with sea and occupants at 0 and 1.47 s. Compare Dry 2, 5 and 6. Passage 4 matches Dry 3 | [Clay](../../out/scratch/harbour-r4/clay/water.png) · [Colour](../../out/scratch/harbour-r4/colour/water.png) |

### What bears on what

* The cheek stones have dressed beds and pitched faces. Short replacement covers break the run where boats scrape the ends. Sixty sections across each tread trace two footpaths through the projecting lip. Broken edges and recesses where shell inclusions were lost continue down the riser. The quay and mole landings retain their nominal walking lines and heights.
* The opposing quoins have a short tongue across the mitre at mid-width. The direction reverses on the next bed and the visible ends now meet close to flush. The wall has a recessed heart, irregular raised faces, pieces of split coping of different lengths, and repairs at the nose.
* Weak beds in the armour stones cut beneath harder brows. I projected the surfaces of the placed boulders onto a local grid at 197 mm intervals. A flake sits in a low pocket only where the surrounding heights and slope allow it. Shell clusters take their orientation from the local supporting triangle close to the water. The submerged outer facing follows the bottom contour. The stone pile is fitted by overlap. The dry views expose the bearing surfaces without claiming a stability calculation for every loose rock.

The first cuts for the shell recesses followed the quadrilateral edges too closely and looked square in clay. I kept each outside edge intact, moved the recess off centre and gave it a variable twelve-sided rim tapering to a separate floor. I reduced the number of recesses and staggered the shell bases. A second close inspection caught a missing triangle on each side of the new rim. The fan had reused the start vertex at the middle sector of each side. Connecting that sector to the far end restored 9,216 triangles across the flights. I checked the corrected lips in isolation before repeating the dry and occupied comparison.

### Channel and bearings

The [survey](../../out/scratch/harbour-r4/build.log) includes the submerged facing and stair bases. The western bound ends at X −30.4536 m with maximum Z 280.597 m. The eastern bound begins at X 35.360 m with maximum Z 263.423 m. The conservative width is 65.81 m. The platforms retain their 9 m width. Using the incoming ship's minimum X −40.7999 m and Z 340.628 m, projection on the same channel normal as in round 3 gives more than 8.1 m to the western bound for the transit. The eastern bound clears its maximum translated X by 31.33 m at 60 s. Reversing the same envelope on this course gives the same margins.

The [ship survey](../../out/scratch/harbour-r4/build.log) also reports 2.1235 m to the reserved cargo shelf, 8.584 and 7.972 m between the two evening boats and the nominal east arm line, and 3.436 m from that line to the vessel near the east landing. The inside design line excludes projecting work. These tests cover the entrance and vessel envelopes. The next camera pass checks the lens throughout the film.

### Repeat the comparison

The [harbour inventory](../../out/scratch/harbour-r4/solo.tsv) and [isolated build](../../out/scratch/harbour-r4/solo.log) have 1,125 meshes, 2,190,318 unique triangles and 101,543 placements. The [dry build](../../out/scratch/harbour-r4/bed.log) took 43.852 s and used [terrain and harbour](../../out/scratch/harbour-r4/bed.tsv) with `POLIS_DRY_BED=1`. Ordinary panels use the [full city](../../out/scratch/harbour-r4/labels.tsv). The development RTX A4500 rendered 936 × 527 whole frames, two indirect bounces, denoising and a centred 1/60 s shutter. Geometry seed `0x57a7e005`, ray seed 42. Clay used six samples per pixel at −0.81 EV and colour ten at 0 EV. Times are zero except the second water row. The individual frames remain in `build/harbour-r4` on the development pod. The renderer and full cache are frozen there as `render` and `city.bin`.

```sh
ops/remote --noslot 'b=build/harbour-r4
POLIS_DRY_BED=1 $b/render --only terrain,harbour --cache $b/section.bin --inventory $b/section.tsv'
ops/remote 'b=build/harbour-r4
$b/render --load $b/section.bin --w 936 --bounces 2 --clay --spp 6 --exposure -.81 --shot harbour-steps-shore,harbour-armour-wash,harbour-armour-foot --out $b/section'
ops/remote 'b=build/harbour-r4
$b/render --load $b/city.bin --w 936 --bounces 2 --spp 10 --time 1.47 --shot harbour-steps-shore,harbour-armour-wash,harbour-armour-foot --out $b/second'
```

The assembled build took 128.761 s. It contains 67,665,394 triangles across 33,700 meshes and 2,263,252 placements. [Clay timings](../../out/scratch/harbour-r4/clay.log) and [colour timings](../../out/scratch/harbour-r4/colour.log) separate scene loading, per-frame tracing, post-processing and total batch time. The sheets keep 396 px across each image and 448 px for Passage.

In the final Steps 4–5 the intact stone around the small recesses meets the wear channels. At the bend, Passage 1 shows the varying thickness and chipped ends of the cap above Moles 6. The outside run remains fairly regular between those changes. The water reaches the darkened bottom steps in both samples. The two wave positions expose different parts of the rock skirt and only the dry section shows the bottom of the submerged facing. In Armour 6 the hollow shells remain recognisable as clusters of three. The distant views chiefly show the shoulder of rock and the broken crest. The two fixed water samples do not establish continuity between them.
