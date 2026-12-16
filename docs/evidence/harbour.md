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
