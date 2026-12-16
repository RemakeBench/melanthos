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

# Oil, fruit and shade · planting inspection 2

Read the [clay sheets](../../out/scratch/vegetation-r2/clay/) before their [colour pairs](../../out/scratch/vegetation-r2/colour/). The [inventory](../../out/scratch/vegetation-r2/labels.tsv) covers the assembled city. The [views](../../out/scratch/vegetation-r2/views.tsv) include the numbered stills and the auxiliary lenses. All panels use the complete frame. Read across two columns, then down.

The [planting module](../../src/world/vegetation.cpp) places 1,910 trees. Each label groups a bole, separately bedded roots, permanent limbs and articulated growing tips. Root flares spread into the grade and each downhill root takes the fall line through its tip. A wider collar surrounds the beginning of a leader. Where a branch changes direction, the second segment seats inside the incoming wood. The fruit and the leaves on each shoot share a wind pivot. No separate effect labels belong to the trees.

## Label and panel map

Each row gives the exact sheet name without its PNG extension in both directories. Each has six panels in the same order. The first two show use and habit. Panel 3 covers ground contact. Panel 4 shows the fork. Panel 5 shows the crop or cone near the tip. Panel 6 looks at the overgrown pruning cut. The numbered contexts include distant plantings that may be small.

| Label | Use and construction | Camera names in panel order | Sheet and panels | Numbered contexts at 0 s |
| --- | --- | --- | --- | --- |
| `vegetation.grove` | Low, open oil trees planted in rows. Check the pollard, twigs and hanging olives. | vegetation-grove-face, vegetation-grove-oblique, vegetation-grove-join, vegetation-grove-fork, vegetation-grove-detail, vegetation-grove-cut | grove 1–6 | 1, 5, 7 |
| `vegetation.wild` | Irregular lateral growth across a stony slope. | vegetation-wild-face, vegetation-wild-oblique, vegetation-wild-join, vegetation-wild-fork, vegetation-wild-detail, vegetation-wild-cut | wild 1–6 | 1, 7, 8 |
| `vegetation.sacred` | Court olive with staggered leaders and two fruiting sprays over the east flags. | vegetation-sacred-face, vegetation-sacred-oblique, vegetation-sacred-join, vegetation-sacred-fork, vegetation-sacred-detail, vegetation-sacred-cut | sacred 1–6, pine-spur 4 | 2 |
| `vegetation.potter` | The long bough arches over the wash line. A lower lateral grows beside the post. | vegetation-potter-face, vegetation-potter-oblique, vegetation-potter-join, vegetation-potter-fork, vegetation-potter-detail, vegetation-potter-cut | potter 1–6, wash 1–4 | 4 |
| `vegetation.hillside` | Veteran tree on the old western overlook. A tapering limb twists towards the sea. | vegetation-hillside-face, vegetation-hillside-oblique, vegetation-hillside-join, vegetation-hillside-fork, vegetation-hillside-detail, vegetation-hillside-cut | hillside 1–6, pine-spur 3 | The former overlook for 7 is now a separate study. |
| `vegetation.spire` | Thin cypress with short cone-bearing laterals. Kept low near the theatre. | vegetation-spire-face, vegetation-spire-oblique, vegetation-spire-join, vegetation-spire-fork, vegetation-spire-detail, vegetation-spire-cut | spire 1–6, cut 1–2 | 1, 2, 5, 7 |
| `vegetation.column` | Broader cypress on the slope. Check how each root enters the soil. | vegetation-column-face, vegetation-column-oblique, vegetation-column-join, vegetation-column-fork, vegetation-column-detail, vegetation-column-cut | column 1–6 | 1, 5, 7 |
| `vegetation.pine` | Umbrella crown with paired, sheathed needles. The separate spur study shows the pine framing the reverse. | vegetation-pine-face, vegetation-pine-oblique, vegetation-pine-join, vegetation-pine-fork, vegetation-pine-detail, vegetation-pine-cut | pine 1–6, pine-spur 1–2 | 1, 6, 7 |
| `vegetation.fig` | Fig trained through a garden ring. Fleshy fruit is carried beside the lobed leaves. | vegetation-fig-face, vegetation-fig-oblique, vegetation-fig-join, vegetation-fig-fork, vegetation-fig-detail, vegetation-fig-cut | fig 1–6 | 1, 7 |
| `vegetation.plane` | Market shade with raised collars, three spreading upper leaders and hanging seed balls. | vegetation-plane-face, vegetation-plane-oblique, vegetation-plane-join, vegetation-plane-fork, vegetation-plane-detail, vegetation-plane-cut | plane 1–6, near 3 | 1, 3, 7 |
| `vegetation.court` | Tall oil trees in 30 house yards. The heads spread above the eaves, leaving the lower floors clear. | vegetation-court-face, vegetation-court-oblique, vegetation-court-join, vegetation-court-fork, vegetation-court-detail, vegetation-court-cut | court 1–6, near 1 | 1, 7 |

| Sheet | Camera order | Purpose |
| --- | --- | --- |
| coast | 1, 6, 7, 8 | Hills beyond town, distant grove behind the ships, branches over the eastern horizon and dusk silhouettes. |
| town | 2, 3, 4, 5 | Temple flank, square, stair and planted edges of the theatre. |
| country | vegetation-rows-face, vegetation-rows-oblique, vegetation-hills, vegetation-slope | Working rows and their tracks. Distribution on the west slope and the crag. |
| near | vegetation-town, vegetation-quay, vegetation-stoa, vegetation-theatre | Planted cuts in the housing, stair landing at the quay, market shade and slopes outside the upper rim. |
| pine-spur | vegetation-west, vegetation-west-root, vegetation-ridge, vegetation-olive-projection | Western pine and its seat, veteran olive, upper sprays of the precinct olive. |
| wash | vegetation-post, vegetation-lead, vegetation-shadow, vegetation-f504 | View down to the line, low fork, broken shade on the steps and view along the lane. |
| cut | vegetation-f1296, vegetation-f1314, vegetation-f1152, vegetation-f1259 | Parapet at the opening of the reverse and two stages of the temple pass. |
| wind | 4, vegetation-shadow, vegetation-lead, vegetation-grove-detail | One camera per row. Left panels at 0.24 s, right at 0.93 s. |

## Measurements

- In the [seat test](../../out/scratch/vegetation-r2/foot.txt) a ray cast from 27 cm above each origin found the receiving surface no more than 2.8 mm below it. This tests the central ground connection. Roots extend underground. The three seats on patches named `terrain.seabed` are on dry land at Y = 1.539 to 1.716. The lowest of all 1,910 origins is at 1.50 m.
- For the 30 high courtyard olives, the [clearance test](../../out/scratch/vegetation-r2/court.txt) compares the permanent wood to neighbouring placements. Core, middle and outer report the highest neighbouring surfaces within radii 0.51, 1.5 and 2.5 m, relative to the bed. The three bole values are radii on triangles reaching below 3.5 m, below 6.1 m and anywhere respectively. Whole transformed mesh boxes bound neighbours, with a finer triangle check under the trunk for the terrain. The middle maximum is 3.33 m and the outer maximum 5.58 m. The nearest cloth placement is 3.836 m away horizontally at time zero. House washing is in separate courts. These measurements include line fixtures and roofs.
- The [growth survey](../../out/scratch/vegetation-r2/survey.txt) includes a conservative displacement allowance for rotation in the wind. Courtyard foliage stays within 1.002 m up to 6.1 m above its bed and within 2.322 m overall. The lowest leaf or growing tip is at least 4.577 m above its bed. At the workshop the corresponding minimum X values are 103.307 below Y = 24.60, 102.707 below 25.05 and 100.806 overall. The minimum vertex clearance from the drying line is 0.308 m and the added overhang clears it by at least 0.884 m. The test extends the line downwards in the plane of the laundry.
- The [shade check](../../out/scratch/vegetation-r2/shade.txt) starts on the paving at 2 cm intervals across the lower part of the view in 4. At 0.24 s and 0.93 s respectively, 7,592 and 7,634 rays meet the olive first on the way to the centre of the sun. There are 1,482 switches between this state and direct sunlight. This is a geometric shadow measurement. Translucency and penumbra soften the visible change in the render.
- The [rim test](../../out/scratch/vegetation-r2/sight.txt) checks frame 1296 and every third frame through 1314 with the scene updated to film time. In 3,591 of 3,591 probes the first triangle belongs to the revetment. The [branch test](../../out/scratch/vegetation-r2/branch.txt) finds the previously surveyed pine and the same nine spray origins to 1 cm in the upper right of still 7. Individual hit counts changed with needle thickness and bark contour.

## Inspection 2 reproduction

Use the development pod. Freeze the renderer with the complete 19-module build and keep the planting seed `0x4f4c45415f4145`. This assembly took 72.016 s and contained 27,898 meshes, 38,950,254 unique triangles, 1,689,667 placements and 84 lamps.

```sh
d=build/vegetation-r2
o=out/scratch/vegetation-r2
mkdir -p "$d" "$o/clay" "$o/colour"
flock build/build.lock cmake --build build -j10
cp build/render "$d/study"
POLIS_BOTANY=1 "$d/study" --cache "$d/scene.bin" \
    --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv" 2>"$d/scene.log"
grep -E 'trees|Scene built|envelope|pruned|upper court' "$d/scene.log" >"$o/survey.txt"
for probe in foot court shade
do
    g++ -std=c++20 -O3 -Isrc "tests/vegetation_$probe.cpp" build/libscene.a -o "$d/$probe"
    "$d/$probe" "$d/scene.bin" >"$o/$probe.txt"
done
for probe in sight branch
do
    g++ -std=c++20 -O3 -Isrc "out/scratch/director-r3/$probe.cpp" \
        build/libpipeline.a build/libscene.a -o "$d/$probe"
    "$d/$probe" "$d/scene.bin" >"$o/$probe.txt"
done
```

The [footing](../../tests/vegetation_foot.cpp), [courtyard](../../tests/vegetation_court.cpp) and [shadow](../../tests/vegetation_shade.cpp) checks are standalone programs. The first and third borrow the director’s [first-hit method](../../out/scratch/director-r3/sight.cpp). If the azimuth or elevation of the sun in lighting preset 4 changes, update the centre ray in the shadow test.

With a regular GPU slot use `"$d/study" --load "$d/scene.bin" --quality preview --seed 42 --bounces 3`. Set `--shot` to a comma-separated list from the tables and choose `--w`, `--spp`, `--exposure`, `--time` and `--out` for each batch. Add `--clay` for the first pass. Denoising stays on, shutter 1/60 s. All times are 0 s except the wind pairs. In particular the film lenses in wash and cut show the positions at their named frames, with motion held at 0 s to isolate the sight lines. Assemble with `./build/analyze sheet OUTPUT 2 WIDTH INPUTS...` in the panel order above. No crop or per-panel postprocessing.

| Panels | Frame pixels | Clay samples and EV | Colour samples and EV | Sheet panel width |
| --- | --- | --- | --- | ---: |
| Eleven trees, except shaded studies below | 1024 × 576 | 7, −0.78 | 14, 0 | 752 |
| Shaded studies | 1024 × 576 | 10, +0.24 | 18, +1.21 | 752 |
| coast, town, country, near, pine-spur, wash, cut | 1280 × 720 | 6, −0.73 | 15, 0 | 864 |
| wind | 1088 × 612 | 8, −0.65 | 18, +0.08 | 784 |

Shaded studies cover wild 3–6, potter 1 and 4, hillside 4, spire 5, column 5, pine 4–5, fig 1–6, plane 5 and court 6.

## Reference check and limits

The [whole-frame statistics](../../out/scratch/vegetation-r2/stats.txt) pair all eight [references](../../refs/README.md) and the eight matching colour views at the settings above. Reproduce with `./build/analyze stats refs/ref{1..8}.png "$d"/colour/shot{1..8}.png`. These values include masonry, sea, sky, people and all other modules.

| Shot | Reference mean luma | Render mean luma |
| --- | ---: | ---: |
| 1 | 100.28 | 98.99 |
| 2 | 134.91 | 137.28 |
| 3 | 119.44 | 117.30 |
| 4 | 119.07 | 119.54 |
| 5 | 134.93 | 140.19 |
| 6 | 128.78 | 123.04 |
| 7 | 112.00 | 92.68 |
| 8 | 73.60 | 75.17 |

The tree that frames 7 is now the pine. Its fine needles cross a short stretch of the low tail of the island. Both higher crests and the bright water remain open. The reverse is darker than the target. In 4 the upper fork still leaves the top of the frame earlier than the reference branch. Look at the wash sheet to follow its full reach and the wind pairs to distinguish its shadow from the posts. Dark leaf interiors, wine-coloured fruit and the silvery undersides are easiest to separate in the close views. Individual olives are difficult to distinguish from the temple lens.

The root test covers each trunk centre. It cannot establish every concealed contact. Close views show edges at some of the overlapping collars and at the cut lips, particularly where the plane divides and where the thinner right-hand fig leader turns. At the west terrace margin a green-to-earth material break crosses the ground in column panel 2. The wind pairs sample two instants and cannot establish smoothness between them.
