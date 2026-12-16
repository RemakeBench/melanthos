# Oil, fruit and shade · planting inspection 1

The [planting module](../../src/world/vegetation.cpp) reads the [slope survey](../../src/terrain.hpp), worked rows, court beds and tree pits before the understory and people are placed. One year’s growth ends in paired leaves and drupes on an olive, clusters of sheathed needles on a pine, or folded fans of scales on a cypress. The two broadleaf trees grow lobed leaves on petioles. The fig carries fruit in the axils, the plane has hanging seed heads. The distribution is conjectural, following the [period notes](../PERIOD.md) and [site plan](../../refs/README.md).

## Reading the sheets

Inspect the [clay set](../../out/scratch/vegetation-r1/clay/) and then its [colour pair](../../out/scratch/vegetation-r1/colour/). The [inventory](../../out/scratch/vegetation-r1/labels.tsv) includes all the adjoining buildings and terrain. This module owns the ten labels below. Each groups a bole with its roots, scars and limbs, and all the instanced living shoots borne by those limbs. There are no separate effects. The [camera ledger](../../out/scratch/vegetation-r1/views.tsv) gives the eye, aim, lens, focus and light.

Read left to right across two columns, then down. For each tree sheet the four panels are the full tree in use, another angle, contact at the foot and a close view at the tip. The fifth named view is on the separate pruning sheets. Inspect the roots where they dive into the soil, the change of direction at the trunk, the raised lips around the cut wood and the join of an annual shoot to the supporting twig. The last column identifies the nearest numbered scene, where individual stems can be much smaller than in the inspection.

| Placement label | Structure and use | Camera names in order | Sheets and panels in both passes | Context at 0 s |
| --- | --- | --- | --- | --- |
| `vegetation.grove` | Coppiced olive with an open crown. The farmed rows leave a track between the crop and the retaining wall. | vegetation-grove-face, vegetation-grove-oblique, vegetation-grove-join, vegetation-grove-detail, vegetation-grove-cut | grove 1–4, cuts1 1 | 1, 5, 7 |
| `vegetation.wild` | Lower spreading olive on a stony break. Older branches twist out over the ground. | vegetation-wild-face, vegetation-wild-oblique, vegetation-wild-join, vegetation-wild-detail, vegetation-wild-cut | wild 1–4, cuts1 2 | 1, 7, 8 |
| `vegetation.sacred` | Fruiting olive in a raised square bed. A gap between upper and lower boughs opens onto the long temple flank. | vegetation-sacred-face, vegetation-sacred-oblique, vegetation-sacred-join, vegetation-sacred-detail, vegetation-sacred-cut | sacred 1–4, cuts1 3 | 2 |
| `vegetation.potter` | Narrow orchard tree at the workshop wall, with a spreading leader over the wash post. | vegetation-potter-face, vegetation-potter-oblique, vegetation-potter-join, vegetation-potter-detail, vegetation-potter-cut | potter 1–4, cuts1 4 | 4 |
| `vegetation.hillside` | Veteran on the northwest lip. One sweeping limb carries hanging sprays across the sunset view. | vegetation-hillside-face, vegetation-hillside-oblique, vegetation-hillside-join, vegetation-hillside-detail, vegetation-hillside-cut | hillside 1–4, cuts1 5 | 7 |
| `vegetation.spire` | Narrow cypress at the edge of the sacred court and in protected domestic plots. A single tall leader supports steep ranks of lateral shoots. | vegetation-spire-face, vegetation-spire-oblique, vegetation-spire-join, vegetation-spire-detail, vegetation-spire-cut | spire 1–4, cuts1 6 | 1, 3, 5, 7, 8 |
| `vegetation.column` | Broader cypress with a changing spread along its height. Look for the small cones among the green shoots. | vegetation-column-face, vegetation-column-oblique, vegetation-column-join, vegetation-column-detail, vegetation-column-cut | column 1–4, cuts2 1 | 1, 3, 5, 7, 8 |
| `vegetation.pine` | Umbrella pine with a high canopy above a bare shaft. Paired needles surround the candles and large scaly cones. | vegetation-pine-face, vegetation-pine-oblique, vegetation-pine-join, vegetation-pine-detail, vegetation-pine-cut | pine 1–4, cuts2 2 | 1, 5, 6, 7 |
| `vegetation.fig` | Yard crop grown through the stone ring. Look for pale new fruit beside purple figs and the heavy lobes on the leaves. | vegetation-fig-face, vegetation-fig-oblique, vegetation-fig-join, vegetation-fig-detail, vegetation-fig-cut | fig 1–4, cuts2 3 | 1, 7 |
| `vegetation.plane` | Shade trees at the edge of the market. Deeply divided leaves and round seed heads hang over the walk. | vegetation-plane-face, vegetation-plane-oblique, vegetation-plane-join, vegetation-plane-detail, vegetation-plane-cut | plane 1–4, cuts2 4 | 1, 3, 7 |

## Place and movement

| Sheet | Cameras in reading order | What to check |
| --- | --- | --- |
| coast | vegetation-study1, vegetation-study6, vegetation-study7, 8 | The town from the bay, trees beyond the ships, the lip above the return wall and the dusk silhouette. |
| town | vegetation-study2, 3, 4, vegetation-study5 | The olive stays at the edge of the temple, the frieze remains clear from the market, the potter's tree leaves room for washing and the sail, the trees sit beyond the theatre approaches. |
| country | vegetation-rows-face, vegetation-rows-oblique, vegetation-hills, vegetation-slope | Compare the regular oil terraces, land left to the low vines and scattered trees in pockets of soil. The last panel shows the foot of the crag. |
| near | vegetation-town, vegetation-quay, vegetation-stoa, vegetation-theatre | Courts, both sides of the stair arriving at the quay, the plane by the market walk and the upper margins of the seating. |
| wind | vegetation-study7, vegetation-study2, vegetation-potter-face, vegetation-grove-detail | Each row repeats the same still lens at 0.24 and 0.93 seconds. Watch the shoot tips move against fixed wood. |
| stair | vegetation-f504, vegetation-f575, vegetation-f576, vegetation-f698, vegetation-f864, vegetation-f990 | Start and end of the downhill view, the market crossing, then the two ends of the upward move at the theatre. |
| summit | vegetation-f1116, vegetation-f1152, vegetation-f1206, vegetation-f1259, vegetation-f1295, vegetation-f1296 | Gateway clearance, three positions along the temple flank, the bronze bowl and the reverse across the town. |
| water | vegetation-f192, vegetation-f1512, vegetation-f1656, vegetation-f1764 | Distant foliage at dawn, sunset and the last two twilight positions. |

The numbered studies use the preferred framings in [Handover](../HANDOVER.md) for 1, 2, 5, 6 and 7. The study cameras have zero aperture. Cameras 3, 4 and 8 retain their registered lenses. Motion panels are individual stills at frame / 30 seconds with the [film lenses](../../src/world/cameras.cpp), including velocity. All use a centred 1/60 s exposure. The first four sheets in the table use time zero.

## The planting survey

[Build measurements](../../out/scratch/vegetation-r1/survey.txt) cover 1,947 trees. Their 273,996 moving shoots bring the module to 275,943 placements. The 32 trunk and branch meshes and 95 shoot meshes total 3,523,050 unique triangles. The repeated geometry represents 7,181,108,674 triangles. Seeds vary the arrangement, age, reach, bark and foliage. The same branch and leaf meshes apply at all distances.

| Form | Trees | Moving shoots |
| --- | ---: | ---: |
| Grove | 284 | 42,600 |
| Wild | 807 | 91,998 |
| Sacred | 1 | 180 |
| Potter | 1 | 116 |
| Hillside | 1 | 159 |
| Spire | 149 | 17,135 |
| Column | 131 | 17,423 |
| Pine | 526 | 102,570 |
| Fig | 44 | 1,320 |
| Plane | 3 | 495 |

The [acropolis](acropolis.md), [theatre](theatre.md) and [agora](agora.md) supply 11, 8 and 6 `tree` points. The 66 [house](houses.md) and 9 [workshop](potters.md) `tree-court` points take 44 figs, 15 narrow cypresses, 15 broad cypresses and one olive. Outside these beds the crowns avoid plots and circulation paths. Nine additional trees fit into the unworked corners around the theatre at plan radii beyond 46 m. The closest allowed approach to the end of the rising camera path at (−155,−87) is 4.7 m. See the fourth panels of town and near, and the last two panels of stair.

In the worked fields each tree draws its centre from an `olive-row` path with small variations, a pitch close to 6 m and occasional planting gaps. The mixed woodland follows patches of suitable slope, with further families growing into the west-facing draws. The stone faces, farm road, vineyards and the breaks between stands remain open. Each root outside a supplied bed uses `ground(x,z)`. The downstream `tree-root` anchors carry the root centre at finished ground height and its yaw. Each reserves a square of half-width 0.351–0.600 m. The survey logs the inspected specimens, domestic trees and theatre margins. It omits individual woodland roots.

- The ordinary domestic crowns use bounds from horizontal sections of each shoot, enlarged by the maximum angular travel and trimmed to a 1.485 m radius.
- The [workshop](potters.md) olive stands at (105.73,20.374,15.554). Its wind envelope spans X 102.781…106.711 and Z 14.622…16.450. Below Y 24.60 the minimum X is 103.350. The outside limits there are X 102.70 above and 103.30 below. Each moving vertex was tested against the vertical sheet below the wash line, including its angular displacement allowance. The smallest measured separation was 0.406 m. The allowance on the scene inventory bounds is looser because it includes the corners of transformed boxes.
- The [sacred olive](acropolis.md) stands at (115,84.119,−57). Its wind envelope spans X 112.329…117.783 and Z −60.136…−54.397. The longest shoots reach 3.391 m radially under this conservative test, beyond the suggested 2.7 m.
- The veteran above the theatre grows at (−264.84,119.073,−165.21) on the slope beside the lookout. The sunset study looks from (−262,126.5,−166) toward (−139,25,68) with 52° vertical field.

The two special envelopes above include all vertices of each moving shoot, enlarged by an upper bound on arc length across its rotational amplitude. This is a sampling check at vertices. It does not test individual triangle interiors against flexible laundry. The line, ties and garments still need a joint inspection once the cloth is installed.

The sea breeze carries phase across the ground along (−0.47,−0.88). Most tips move near 0.35 Hz, with faster responses at 0.63–0.97 Hz. Each shoot flexes about its attachment, carrying leaves, stalks and fruit together. Leaves within a single shoot have fixed shapes. Shaded courts receive 0.53 times the base amplitude and exposed heights 1.14 times. Cypress moves less. For turned olives the [leaf material](../../src/gpu/materials.cuh) lifts the blue-rich tints where the blue component exceeds 0.8 and is above green by more than 0.003.

## Additional branch views

The bough sheet shows the fork of the hillside olive, the fruiting tips over the sea, the extension above the wash post and the lower leaders of the sacred olive. The hillside cut in cuts1 panel 5 is partly swallowed by the bark. Bough panel 1 shows the exposed wood of a second cut higher up. In both passes use these inspection overrides at time zero with the registered lighting and zero aperture.

| Bough panel | Label | Camera | `--pos` | `--target` | `--vfov` |
| --- | --- | --- | --- | --- | ---: |
| 1 | vegetation.hillside | vegetation-hillside-cut | -263.50,121.63,-164.37 | -264.29,121.19,-164.69 | 39 |
| 2 | vegetation.hillside | vegetation-hillside-face | -263.78,126.81,-164.84 | -262.56,126.29,-163.27 | 49 |
| 3 | vegetation.potter | vegetation-potter-face | 101.33,24.38,16.5 | 103.73,24.6,15.27 | 49 |
| 4 | vegetation.sacred | vegetation-sacred-face | 117.21,85.49,-55.31 | 114.83,86.4,-56.8 | 47 |

## Reproduction

Run on the development pod through `ops/remote`, with the GPU slot held for rendering. Use `flock build/build.lock cmake --build build -j10` for the shared build. Set the planting seed to `0x4f4c45415f4145` as in the source. The command below writes a reusable cache, the inventories and the underlying survey.

```sh
d=build/vegetation-r1
o=out/scratch/vegetation-r1
mkdir -p "$d" "$o/clay" "$o/colour"
POLIS_BOTANY=1 ./build/render \
  --only terrain,walls,acropolis,temple,sculpture,theatre,agora,harbour,ships,galleys,houses,potters,market,vegetation \
  --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv" \
  --cache "$d/final.bin" 2>"$d/survey"
```

For each panel run `./build/render --load build/vegetation-r1/final.bin --quality preview --seed 42 --bounces 3` with `--shot`, `--w`, `--spp`, `--exposure`, `--time` and `--out` set from the tables. Keep denoising on. Add `--clay` for the first pass. Motion time is rounded to six decimals. The clay and colour directories have identical sheet names with a `.png` extension. Assemble in the given reading order with `./build/analyze sheet OUTPUT 2 WIDTH INPUTS...` using the last column. The frames are uncropped.

| Views | Frame pixels | Clay samples and EV | Colour samples and EV | Panel width |
| --- | --- | --- | --- | ---: |
| Tree and cut views except the two groups below | 992 × 558 | 8, −0.72 | 16, 0 | 752 |
| fig-face, fig-oblique, plane-detail, potter-face | 992 × 558 | 10, −0.10 | 20, +0.90 | 752 |
| fig-join, fig-cut, column-join, column-cut, column-detail, pine-detail, spire-detail, potter-join, potter-cut | 992 × 558 | 13, +1.02 | 24, +2.13 | 752 |
| bough | 992 × 558 | 10, −0.15 | 19, +0.72 | 752 |
| coast, town, country, near | 1408 × 792 | 6, −0.80 | 18, 0 | 896 |
| wind | 1008 × 567 | 8, −0.52 | 15, 0 | 720 |
| stair, summit, water | 912 × 513 | 6, −0.72 | 11, 0 | 704 |

This build of 14 modules took 40.846 s and yielded a 2.6 GB cache, 23,735 meshes, 27,414,305 unique triangles and 1,320,168 placements. On the shared RTX A4500 the colour panels for 1 through 8 took 5.864, 2.077, 2.211, 1.405, 3.234, 2.047, 10.541 and 2.791 seconds respectively including PNG output. These are concurrent preview measurements. They exclude loading and renderer setup.

## Comparison and open work

The [measurements](../../out/scratch/vegetation-r1/stats.txt) compare the whole frame to each [reference](../../refs/README.md). They include water, roofs, masonry and sky. In order from 1 to 8 the mean luma values are 92.05, 142.14, 97.72, 86.76, 129.75, 128.51, 104.63 and 70.00. The corresponding references give 100.28, 134.91, 119.44, 119.07, 134.93, 128.78, 112.00 and 73.60.

- The revised stands leave visible limestone and tracks around the western hill in 1. The residential core retains some long roof bands and the vines and low scrub are still absent. The bare spaces between olive rows are intentional. Trees beyond the ship in 6 read mainly in silhouette.
- The still for 2 brackets the temple with separated upper and lower sprays. In the film samples the three high leaders run nearly parallel across the frieze in frames 1206–1259. The reverse in 7 regains the bough and hanging tips in the preferred still, while the two old film poses at 1296 and 1512 miss it. Revisit these leaders and framings together.
- The open washing area and sail are legible in 4. The workshop and tree remain much darker than in the reference. In 5 the added trees sit beyond the seats and the stage ends stay visible. In 8 the west hill shows a broken tree line against the light.
- Some shoulders at the roots and pruned forks show facets at inspection distance, especially the steep downhill roots of the veteran tree and where the plane trunk divides above the market walk. The broad leaves also show the major angular folds. The inside of the broad cypress crown and the fig trunk remain dark. Wind is sampled at two times in fixed views and at the selected film frames. The stills cannot establish motion smoothness or temporal noise across the whole sequence.
- The understory, animals, people, additional cloth, lamps and smoke lie outside this build. Recheck the shaded beds, approach routes and laundry against those additions.
