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

# Oil, fruit and shade · planting inspection 3

The [clay sheets](../../out/scratch/vegetation-r3/clay/) and [colour sheets](../../out/scratch/vegetation-r3/colour/) show the complete city, including the revised workshops, houses, flanks of the crag and planted margins. This round covers all broadleaf trees and the contacts and movement of their crowns. The cypress and pine structures remain as in inspection 2. There are [twelve placement labels](../../out/scratch/vegetation-r3/labels.tsv) for the trees, with no unlabelled effects. Each includes all its stems, roots, fruit and moving shoots. Use the [view ledger](../../out/scratch/vegetation-r3/views.tsv) for exact lenses.

## What changed

The [builder](../../src/world/vegetation.cpp) traces a single continuous surface over the fluted rootstock, trunk and heavy branch forks of the wild, workshop, hillside, yard, lane, plane and fig trees. The pith follows a different line in each branch. Girth swells at the crotches and narrow ridges turn along the axis. The surface meets thinner roots which follow the individual fall lines, loose soil at their margins and basal shoots in the watered beds. At old wounds the outer lip rolls back over the radial cracks in the wood. Broken limbs in scrub are less regularly cut. The grove and precinct trees keep their original structure.

The small half-moons at the old leaf seats have three bundle marks. Plane flower balls carry a dense cluster of seeds. The fig has a tapering neck and an eye in the gathered skin. Olive leaf pairs have a dark upper surface and a paler felt lining. The [material adjustment](../../src/gpu/materials.cuh) adds fine weathering to pale bark and more transmitted colour to the leaves. Check the nearby potted plants and conifers in the same light.

Start in the yard under the new forks, then look down the narrow streets and the two sides of the market approach. The [tree survey](../../out/scratch/vegetation-r3/survey.txt) counts 39 tall olive crowns in the house courts. Five further sites tested in the first assembly remain fig beds because of adjacent porticos or upper rooms. There are 22 additional olive trees in thin cuts between buildings and public ways. The low branches were pruned for headroom. Three small groups of these trees are visible at the southern edge of the city. The pavement at Z = 135.2 is a flight of steps with no space for roots. The longer stretches of uninterrupted eaves between the market and the slips still need more planted yards. Twelve lower trees fill gaps near the theatre and along the west edge of the square.

## Where to look

Read across two panels and then down unless otherwise specified. For each broadleaf sheet the camera names are formed with the exact prefix below and the endings `-face`, `-oblique`, `-join`, `-fork`, `-detail`, `-cut`, in that order. The first two views show each tree in place. Look for the supporting bed and soil in panel 3, the split into the principal branches in 4, a fruit or seed beside its leaf in 5, and the healed pruning wound in 6.

| Exact label | Camera prefix | Contact and use | Sheet and panel numbers | Numbered views |
| --- | --- | --- | --- | --- |
| `vegetation.plane` | vegetation-plane | Main fork and low spreading laterals shade the edge of the square. Follow the long thin seed stalk. | plane 1–6 | 1, 3, 7 |
| `vegetation.fig` | vegetation-fig | A low fork and compact crown against a gallery wall, with large hanging fruit. | fig 1–6 | 1, 7 |
| `vegetation.court` | vegetation-court | Asymmetric leaders above the street roof. Bark flares down into a stone ring. | court 1–6, bed 1–4 | 1, 7, 8 |
| `vegetation.lane` | vegetation-lane | A high divided leader in a narrow soil strip. See the clearance below the crown by the steps and harbour. | lane 1–6, south 1–4 | 1, 7, 8 |
| `vegetation.potter` | vegetation-potter | The western bough crosses the low parapet. The southern leader throws shade through its leaves and between them. | potter 1–6, wash 1–4, shadow, wind, leaf, cloth | 4 |
| `vegetation.wild` | vegetation-wild | Low gnarled scrub, exposed roots, storm damage and irregular shoulders. | wild 1–6, theatre 1–3 | 1, 5, 7 |
| `vegetation.hillside` | vegetation-hillside | A twisting mature limb extends over the west slope at the original overlook. | hillside 1–6, bough 2 | 7 vicinity |
| `vegetation.grove` | vegetation-grove | Open centre of a farmed tree, with waxy fruiting sprays. | grove 1–6 | 1, 5 |
| `vegetation.sacred` | vegetation-sacred | Point of attachment in a recessed bed and branch over the court. | sacred 1–6, passage 4–6 | 2 |
| `vegetation.pine` | vegetation-pine | Umbrella crown on the west spur and fine outer shoots. | conifers 1–2, bough 1 | 6, 7 |
| `vegetation.spire` | vegetation-spire | Thin cypress and short lateral growth. The northern group stays below the parapet in the reverse. | conifers 3–4, theatre 1–2 | 5, 7 |
| `vegetation.column` | vegetation-column | Broader upright cypress among the softened margins. | conifers 5–6 | 1, 7 |

| Sheet | Cameras from left to right, then down | Check |
| --- | --- | --- |
| coast | 1, 6, 7, 8 | Hills and branching silhouettes against roofs and water |
| town | 2, 3, 4, 5 | Temple, market crossing, workshop sight line and edge of theatre |
| skyline | 1, 7, 8 in a single column | Roofline, west spur, glint and eastern island |
| south | vegetation-landing, vegetation-flank, vegetation-harbour, vegetation-east | Market steps, narrow cuts beside the slips, lower workshop and harbour |
| theatre | vegetation-f1296, vegetation-f1314, vegetation-theatre, vegetation-town | Parapet, rear clusters and flanks of the hill |
| wash | vegetation-post, vegetation-lead, vegetation-steps, vegetation-step-shade | Bough approaching the line, low fruit, high southern leader and projected shade |
| cloth | cloth-stair-face, cloth-stair-bough, cloth-stair-reverse, cloth-stair-wind | Washing over the lane |
| passage | vegetation-f432, vegetation-f504, vegetation-f575, vegetation-olive-projection, vegetation-f1152, vegetation-f1259 | Eye moving through the workshop and beside the temple |
| bed | houses-garden-face, houses-garden-oblique, houses-garden-join, houses-garden-detail | Basal shoots beside soil and rim of the garden bed |
| bough | vegetation-west, vegetation-cushion | Pine beside the eye of 7 and leaf seat on the veteran olive |
| conifers | vegetation-pine-face, vegetation-pine-detail, vegetation-spire-face, vegetation-spire-detail, vegetation-column-face, vegetation-column-detail | Shared materials on earlier forms |
| other | understory-sage-face, understory-caper-face, understory-vine-face, understory-mastic-detail | Shared materials in the beds and at the workshop |
| shadow | 4 | Fixed street view |
| wind | vegetation-step-shade | Moving patches of light over the stair |
| leaf | vegetation-lead | Outer branches and tips |

Read the final three sheets in time order at 0.24, 0.93, 1.62, 2.31, 3.00 and 3.69 s. All other views use time 0, including film camera positions. This isolates the camera change on those panels.

## Contact measurements

The [footing test](../../out/scratch/vegetation-r3/foot.txt) found support under all 1,949 trunk centres including 66 beds in the houses. The largest gap from an origin down to the receiving surface was 0.7 mm. All three roots over patches labelled `terrain.seabed` were on dry ground at 1.539 to 1.716 m above the water. A ray through the centre cannot prove every peripheral root contact.

The [house test](../../out/scratch/vegetation-r3/court.txt) checks permanent wood, nearest cloth and nearby structures. The accompanying [survey](../../out/scratch/vegetation-r3/survey.txt) bounds the moving shoots, with the distance from each pivot and maximum wind angle. The 39 extended courts keep the upper crowns inside 2.50 m and lower ones inside 1.50 m below the 6.10 m threshold. The highest roof or fixture in the enlarged radius ends at 5.58 m or below to millimetre precision.

The [lane test](../../out/scratch/vegetation-r3/lanes.txt) covers the 22 additional trees, including projecting roof corners and the unoccupied interval around each root. Cloth bounds include shutter motion and are sampled every 10 ms over 5.40 s, longer than the slowest household gust. The two nearest lines by plan distance lie well below the first projecting limbs. At the slips the highest cloth within 3.1 m is at 2.378 m above the soil, the first broad fork at 6.794 m. In the eastern cut the heights are 3.098 and 8.094 m. Samples cannot establish every intermediate position.

At the workshop the [upper sprays](../../out/scratch/vegetation-r3/survey.txt) reach X = 100.806. Below Y = 25.05 the nearest edge stays at X = 102.707, and below Y = 24.60 it stays at X = 103.307. The south leader reaches Z = 19.743 above Y = 24.85. The roof and projecting wood below the new reach end by Y = 23.569, giving vertical clearance of at least 1.281 m. The fixed wood and moving shoot bounds stay at least 0.589 and 0.587 m respectively from the line and post centrelines. The checks use the post-to-post segment, extended vertically below the stated rope level for sag and the poles.

The [shadow test](../../out/scratch/vegetation-r3/shade.txt) covers a 20 mm grid at X = 100.08…103.90, Z = 11.51…19.49. The lower half repeats the prior grid. At 0.24 s the workshop olive is the first hit on rays toward the centre of the sun at 13,052 of the original test points, previously 7,592. A further 5,233 hits fall between Z = 15.51 and 19.49. Over the five time intervals there are 34,922 changes between direct sun and this tree's shadow on the enlarged grid. A point may change more than once. The test concerns geometry. In the rendered images the finite disc of the sun softens the edges.

In [the stair comparison](../../out/scratch/vegetation-r3/stair-comparison.png) the left panel is the original. The middle and right panels are the new shot in clay and colour. The [matched sample](../../out/scratch/vegetation-r3/crop.txt) measures 127.58 luma against 126.45 in the reference and 143.42 before the extra shade. The full image is still darker, 105.73 against 119.07. The roof line and cloth continue to cast straight shadows across the broken leaf shade.

The [parapet check](../../out/scratch/vegetation-r3/sight.txt) reaches the revetment first on all 513 rays at each of seven positions from frame 1296 through 1314. The [pine placements](../../out/scratch/vegetation-r3/branch.txt) still frame the high western eye in shot 7. The [terrain check](../../out/scratch/vegetation-r3/terrain.txt) records first hits in shots 3, 4, 7 and at 1296.

## Assembly and repeatability

The final assembly uses all 19 modules and seed `0x4f4c45415f4145` for the planting. The [build record](../../out/scratch/vegetation-r3/survey.txt) has 30,784 meshes, 51,007,157 unique triangles, 1,957,170 placements and 84 lamps. Construction took 114.756 s on dev. Keep a copy of the renderer with its one scene cache.

```sh
ops/remote --noslot '
set -e
d=build/vegetation-r3
o=out/scratch/vegetation-r3
mkdir -p "$d" "$o"
flock build/build.lock cmake --build build -j10
cp build/render "$d/orbit"
POLIS_BOTANY=1 "$d/orbit" --cache "$d/scene.bin" --inventory "$o/labels.tsv" \
    --list-cameras "$o/views.tsv" 2>"$d/scene.log"
grep -E "trees|Scene built|envelope|pruned|upper court|bole |theatre margin|olive bank|lane tree" \
    "$d/scene.log" >"$o/survey.txt"
for probe in foot court lanes shade
do
    g++ -std=c++20 -O3 -Isrc tests/vegetation_$probe.cpp build/libscene.a -o "$d/$probe"
    "$d/$probe" "$d/scene.bin" >"$o/$probe.txt"
done'
```

The director's [branch probe](../../out/scratch/director-r3/branch.cpp) and [sight probe](../../out/scratch/director-r3/sight.cpp) compile the same way with `build/libpipeline.a` before `build/libscene.a`. Pass the C++ source to the dev build directory as standard input, as the remote sync excludes the evidence directory. Use `build/terrain-r6/test --views build/vegetation-r3/scene.bin` for the [terrain check](terrain.md).

For each graphics batch run `build/vegetation-r3/orbit --load build/vegetation-r3/scene.bin --quality preview --seed 42 --bounces 3` in a regular GPU slot. Include the comma-separated `--shot` list from the tables, `--w` for the width, `--spp`, `--exposure`, `--time` and a separate `--out` directory. Use `--clay` for the first pass. Default shutter 1/60 s, denoising on. Use `build/analyze sheet FILE COLUMNS WIDTH INPUTS...` after rendering.

| Sheets | Resolution | Clay samples, EV | Colour samples, EV | Panel width |
| --- | --- | --- | --- | --- |
| Nine broadleaf sheets | 896 × 504 | 6, −0.70 | 12, 0 | 454 |
| conifers, other | 896 × 504 | 6, −0.70 | 12, 0 | 376 |
| bed, bough, passage | 896 × 504 | 6, −0.70 | 12, 0 | 440 |
| south, theatre, wash | 896 × 504 | 6, −0.70 | 12, 0 | 468, 490, 454 |
| Shaded studies below | 896 × 504 | 8, +0.47 | 16, +1.63 | As above |
| coast, town | 1152 × 648 | 6, −0.68 | 14, 0 | 662 |
| skyline, cloth | 1664 × 936 | 9, −0.68 | 18, 0 | 692, 402 |
| shadow, wind, leaf | 928 × 522 | 8, −0.63 | 16, 0 | 458, 498, 444 |
| stair-comparison | 1664 × 936 | 10, −0.68 | 18, 0 | 520 |

The shaded studies are fig 1–5, wild 3–6, plane 5–6, potter 3–4, hillside 4, court 5–6, bough 2, conifers 2 and bed 3. The crop at the stair uses `build/analyze crop INPUT OUTPUT 794 754 520 178` on reference 4, and `869 707 520 178` on both shot 4 passes. The [reference pairs](../../out/scratch/vegetation-r3/compare.png) place the original on the left and the corresponding 1664 px colour skyline views on the right at 655 px per panel. There is no other crop or per-panel colour correction.

## Comparison and limits

From the sea the groups at the slips and flanking the market stair break the eaves in 1 and 8. The inland roofs still repeat in bands. The tall, narrow trunks in the streets carry their first forks above the balconies and washing. Some exposed trunks look straight at this distance. In 7 the close pine needles overlap the low tail of the island. The two crests and the bright path on the water remain visible. The foreground and hillside are still dark. [Mean luma at 1664 px](../../out/scratch/vegetation-r3/skyline.txt) is 98.14 against 100.28 in the original for 1, 92.45 against 112.00 for 7 and 76.39 against 73.60 for 8. The [second set of measurements](../../out/scratch/vegetation-r3/full.txt) covers all eight shots at 1152 px.

In 4 the twig tips and shifting gaps in the shadow are easiest to follow in the [closer view of the steps](../../out/scratch/vegetation-r3/colour/wind.png). Movement in the [street view](../../out/scratch/vegetation-r3/colour/shadow.png) is subtle. The main limbs stay fixed. The six samples show changes in position, with no test of intermediate smoothness.

In close views light comes through the lobes of the fig and catches the pale undersides of the workshop olive. The outer edges of some leaves, wound rims and roots still show facets, especially on the plane and the hillside olive. The wild fruit close-up shows grain on the leaves. The shared materials leave the potted herbs, vines and mastic green. The cone behind the cypress foliage is difficult to see in deep shade.

# Wind on the western spur · planting inspection 4

This round covers the new low ledge olive in 7, the older uphill olive, and the low scrub including the growth across the market's sightline. Use the [clay](../../out/scratch/vegetation-r4/clay/) sheets first and the matching [colour](../../out/scratch/vegetation-r4/colour/) sheets second. The [labels](../../out/scratch/vegetation-r4/labels.tsv) and [views](../../out/scratch/vegetation-r4/views.tsv) include the entire city. The map in inspection 3 still applies to the ten unchanged labels. There are no separate effects under these trees.

## Structure and panels

The old stock at (−240,100.28,−154) puts most of its weight on the uphill side. Its buttresses follow the slope down to the lateral roots. The exposed arm forms a continuous surface around the forked pith, sampled more finely at the narrow junctions bearing the outermost twigs. Look along the top edge for the shoots and below for gaps between the sprays. The lower pine is still on the slope at (−237.55,60.39,−98.05).

The three forms share a separate set of olive sprays. The weathered blades curve across the vein. They have turned margins, a paler back and a drooping tip. The fruit hangs on a bent pedicel, with four calyx lobes around the attachment. The older bark has warmer tints and changes in relief along the pith. A broken rim curls over short splits entering the wood from one side. The shared material code is unchanged.

On each six-panel tree sheet, append `-face`, `-oblique`, `-join`, `-fork`, `-detail` and `-cut` to the listed camera prefix. Read in pairs from left to right, then down. The first two panels show the habit and site, the middle two show the roots and fork, and the last two show hanging olives and storm damage.

| Label | Camera prefix | Matched sheets and panels | Contact or use | Numbered view |
| --- | --- | --- | --- | --- |
| `vegetation.spur` | vegetation-spur | spur 1–6, branch 1 and 3–4, breeze 1–6, seven | Leaves frame the sunset above the water without crossing the island. Check the downhill foot and the light between the smaller branches. | 7 |
| `vegetation.hillside` | vegetation-hillside | hillside 1–6 | Exposed olive on the older, higher terrace above the new eye. | Above 7, outside the frame |
| `vegetation.wild` | vegetation-wild | wild 1–6, branch 2, market 1–2, city 1 and 3–4 | Scrub at the west gate and on the ledge below the temple. Keep the pediment and theatre edge clear. | 3 and reverse |

| Sheet | Camera order |
| --- | --- |
| branch | vegetation-spur-root, vegetation-scree, vegetation-elbow, vegetation-rim |
| market | 3 above vegetation-market |
| city | 3, 7, vegetation-f1296, vegetation-f1314 |
| seven | 7 |
| breeze | vegetation-rim at 0.24, 0.93, 1.62, 2.31, 3.00 and 3.69 seconds |

## Sightlines and support

The [market probe](../../out/scratch/vegetation-r4/access.txt) holds the eye at (−10,16.65,81.5) and aims at X = 85, Z = −80 and Y = 90…95 every 0.25 m. The tree at (62.6177,69.5155,−42.6618) was the source of the [464 blocked samples](../../out/scratch/acropolis-r3/access.txt). Its height limit is now 2.23 m including the reach of every shoot from its pivot. This preserves its foothold and the spacing of its neighbours. The 21 rays at time zero are clear. All 3,024 rays at frames 576 through 719 are clear. All 1,200 checks on the transverse steps fall within 14 mm of the treads.

In the [theatre test](../../out/scratch/vegetation-r4/sight.txt) the first hit is the revetment on all 513 rays at each shutter centre from 1296 through 1314. The largest deviation on 21 registered points is 0.173 px at 4K. The [root check](../../out/scratch/vegetation-r4/foot.txt) finds support under all 1,950 trunk centres, with a maximum gap of 0.7 mm. The three roots over patches named `terrain.seabed` are at least 1.538 m above the water.

The new olive carries 134 moving sprays. The [growth survey](../../out/scratch/vegetation-r4/survey.txt) bounds the outer vertices of those sprays by their maximum angular displacement from rest. The resulting range is X −242.719…−236.025, Y 102.035…106.305 and Z −156.311…−151.689 m. The inventory uses looser transformed boxes around each mesh. The [spur test](../../out/scratch/vegetation-r4/spur.txt) includes the fixed wood and roots in an expanded box from (−243,97,−156.70) to (−236,106.32,−151.30). The lens in 7 has 3.497 m to that box and the moving eye stays at least 41.238 m away at all 288 shutter centres from 1296 to 1583. This check applies to the new olive only. The neighbouring cypress remains closer to the lens.

The same test casts rays through a grid covering x .75–1, y 0–.42 in shot 7, at time zero and the six times on the breeze sheet. Of 33,969 rays per time, none touch the olive within the glint window x .88–1 and y .20–.42 or the island window x .895–1 and y .10–.1975. At time zero, first hits from the eye confirm both islands, the two moles, stage roof, orchestra, leader, chorus, gallery and deck. The branch appears along the ray to (−237.25,105.70,−154). The leftmost tip reaches x .819–.823 and the lowest tip y .145–.148. A grid of sample rays can miss thin edges and movement between the samples.

## Reproduction

The frozen city includes all 19 modules, the revised terrain and sky and the new western eye. The build on dev took 131.629 s for 31,125 meshes, 53,579,560 unique triangles, 2,029,596 placements and 84 lamps. Planting seed `0x4f4c45415f4145`, path tracing seed 42. The same geometry, default denoising and 1/60 s shutter apply throughout. All views use time zero except the breeze series, including the camera positions from the film.

```sh
ops/remote --noslot '
set -e
d=build/vegetation-r4
o=out/scratch/vegetation-r4
mkdir -p "$d" "$o"
flock build/build.lock cmake --build build -j10
cp build/render "$d/orbit"
POLIS_BOTANY=1 "$d/orbit" --cache "$d/scene.bin" --inventory "$o/labels.tsv" \
    --list-cameras "$o/views.tsv" 2>"$d/scene.log"
grep -E "trees|Scene built|acropolis scrub|envelope|tree (wild|hillside|spur)|bole (wild|hillside|spur)|annual growth" \
    "$d/scene.log" >"$o/survey.txt"
build/acropolis_check "$d/scene.bin" >"$o/access.txt"
build/sight_check "$d/scene.bin" >"$o/sight.txt"
for p in spur foot
do
    g++ -std=c++20 -O3 -Isrc tests/vegetation_$p.cpp build/libpipeline.a build/libscene.a -o "$d/$p"
    "$d/$p" "$d/scene.bin" >"$o/$p.txt"
done'
```

In a regular GPU slot run `build/vegetation-r4/orbit --load build/vegetation-r4/scene.bin --quality preview --seed 42 --bounces 3` with `--shot` and the comma-separated camera names. Set `--w`, `--spp`, `--exposure`, `--time` and `--out` for each batch. Use `--clay` in the first pass. Assemble panels with `build/analyze sheet FILE COLUMNS WIDTH INPUTS...`. No image crops or colour edits.

| Views | Resolution | Clay samples, EV | Colour samples, EV | Panel width |
| --- | --- | --- | --- | --- |
| spur, hillside, wild | 1016 × 572 | 8, −0.68 | 14, +0.05 | 572 |
| wild 3–6, hillside 4 | 1016 × 572 | 10, +0.22 | 18, +1.34 | 572 |
| branch, market 2 | 1016 × 572 | 8, −0.68 | 14, +0.05 | 596, 850 |
| city, market 1, seven | 1520 × 855 | 8, −0.68 | 16, 0 | 768, 850, 1520 |
| breeze | 832 × 468 | 8, −0.68 | 16, 0 | 532 |
| axil 1, 2 | 800 × 450 | 10, +0.30 and +2.72 | 18, +0.30 and +2.72 | 662 |

The additional `vegetation.wild` sheet **axil** shows `vegetation-wild-detail` with `--pos -238.527,27.937,37.480 --vfov 37` above `vegetation-wild-cut`. The turned lens shows the pedicel on the far side of the leaf that crosses this olive in wild 5. The raised exposure reveals the inner grain in deep shadow and washes out the clay around the wound. See wild 6 for the same cut at the lower exposure.

## Reference comparison

The [pairs](../../out/scratch/vegetation-r4/compare.png) place the originals at left with shot 3 above shot 7. [Mean luma](../../out/scratch/vegetation-r4/city.txt) is 119.59 against 119.44 for 3 and 112.82 against 112.00 for 7. The market is steeper than the original and the temple occupies less of the frame. The olive branch in 7 stays higher and the individual leaves read smaller against the bright water. The narrow lens in branch 4 and breeze includes extra ground to the right of 7, where the wood passes across part of the western island. Some grain remains in the shaded fork. Small lateral roots emerge among the rocks and disappear again. The support check cannot establish every concealed contact.

# Oil, fruit and shade · planting inspection 5

## Trees at the water gates

The [planting](../../src/world/vegetation.cpp) keeps the [new residential beds](../../out/scratch/houses-r3/new-trees.txt) and every earlier planting centre. The 20 new trees are the same 16 tall olives, two column cypresses at 142 and 228, one spire at 186 and the fig at 163. Seven older beds on the lower slopes now carry spreading oil trees. The broad courtyard crowns alternate a shorter pollarded table with later, taller growth, with small branches trained below the upper head. The eight [trimmed sites](../../out/scratch/houses-r3/bed.txt) still take narrower trees. No additional planting space is taken from the gates, landings, roofs or paths.

Street olives now grow from four different stocks. Each has its own lean, narrowing waist, fork height, lower lateral and apical shoots. The eastern uphill alley starts with two young trees between older specimens. At the summit a low crooked shoulder of the sacred olive feeds the wide west bough. Separate growths emerge from the returning leader over a height of almost two metres. One continuous surface follows the rootstock, ribs and major forks. The cut has a rolling and partly split lip. At the base of the older trees each clod rises over an individual root, with angular grit on its outside edge. The plane has a finer surface mesh, shallow patchy green and cream bark, thicker leaf bases and more edge samples on the lobes.

Read the [clay sheets](../../out/scratch/vegetation-r5/clay) first and the [colour sheets](../../out/scratch/vegetation-r5/colour) second. Use the [inventory](../../out/scratch/vegetation-r5/labels.tsv) and [camera ledger](../../out/scratch/vegetation-r5/views.tsv). Each of the four principal sheets is named after its subject. The camera names are `vegetation-<subject>-<view>`. Positions 1–6 are face, oblique, join, fork, detail and cut, reading left to right then down. The detail shows the fruit or seed head on the sprig. Additional sheets have the same reading order except for city, a single column. Numbers on the right identify the nearest numbered contexts.

| Label | Sheets and positions in both passes | Context |
| --- | --- | --- |
| `vegetation.plane` | plane 1–6, roots 1, shoulder 1–2, wind 7–8 | 3 |
| `vegetation.sacred` | sacred 1–6, roots 2, shoulder 3–4, wind 5–6 | 2 |
| `vegetation.lane` | lane 1–6, roots 3, steps 1–6, wind 3–4, shore 1–2 | 1, 7, 8 |
| `vegetation.court` | court 1–6, roots 4, beds 1–4, shore 1–4, city 1–4 | 1, 5, 7, 8 |
| `houses.garden`, gallery and planting contact | beds 1–4, court 3, roots 4 | 1, 8 |
| `vegetation.potter`, drying line and shade control | wind 1–2 and 9–10, passage 3 | 4 |
| `vegetation.spur`, theatre rim control | city 2, 4, passage 6 | 7, frame 1296 |

| Sheet | Camera order, with prefix vegetation- except for numbers and houses- |
| --- | --- |
| roots | plane-roots, sacred-roots, lane-roots, court-roots |
| shoulder | bifurcation, plane-rind, prunings, sacred-rind |
| steps | cross, cross-low, gate, landing, flank, forks |
| beds | lintel, houses-veranda-oblique, houses-shorebed-join, houses-shorebed-detail |
| shore | foreshore, east, terraces, wing |
| city | 1, 7, 8, f1296 |
| passage | 2, 3, 4, 5, 6, f1314 |
| wind | post, steps, then pairs at 0 and 1.67 s for lane-fork, olive-projection, plane-detail and step-shade |
| fruit | plane-detail with a closer lens, lane-detail from inside the spray |

## Contacts and controls

The [growth survey](../../out/scratch/vegetation-r5/survey.txt) includes every moving shoot at its maximum displacement from rest. A bounding sphere encloses each group of up to 56 triangles in the compiled mesh. The builder discards a group from the fit calculation only if the outside of its swept bound cannot tighten any clearance. It checks all vertices in the remaining groups and repeats the sweep in the finished pose. The bound allows the largest principal scale of the trunk in any direction, including for a vertically stretched tree.

* The [court check](../../out/scratch/vegetation-r5/vegetation_court.txt) covers all 62 tall courtyard olives. As in the housing survey, permanent features must clear the 0.51 m core and end below 3.50 m within 1.5 m and by 5.58 m within 2.5 m. The high foliage and tips reach 1.917–2.481 m from the bole. They stay within 1.483 m below 6.1 m above the bed. The lowest spray is at least 3.867 m above grade. The upper envelopes range from 9.544 m to 13.586 m above the beds. Lines and garments were sampled separately every 10 ms from 0 through 5.40 s, allowing for shutter motion, with at least 3.30 m plan clearance to the trunk.
* The [lane check](../../out/scratch/vegetation-r5/vegetation_lanes.txt) covers all 22 trees, including the new upper rooms and the workshop roof edges. The lowest moving growth ranges from 4.091 m to 8.003 m. At (−4.47,9.06,104.83) the taller wing reaches 5.524 m above the soil. The first broad branch starts at 6.307 m and moving growth clears 5.974 m. At (118.50,4.82,120.82) the tiles rise to 6.187 m against 8.007 m for the wood and 8.003 m for the foliage.
* On the workshop stair, the [conservative sweep](../../out/scratch/vegetation-r5/survey.txt) stays at least 0.587 m from the line. Permanent wood stays at least 0.5897 m away. The foliage also clears the hanging fabric box X 102.45–103.78, Y 22.39–24.15 and Z 16.02–16.62 by 0.2677 m or more. This last bound checks triangle boxes with wind allowance against the extent of the fabric, separate from the fixed line interval. The second wall line, beyond Z 25, lies well outside the crown ending at Z 19.743. In the [stair sample](../../out/scratch/vegetation-r5/vegetation_shade.txt) 26,193 transitions between workshop shadow and direct sun occurred over five intervals at 0.69 s spacing.
* All 1,970 [trunk centres](../../out/scratch/vegetation-r5/vegetation_foot.txt) have support, maximum sampled gap 0.7 mm. The [theatre test](../../out/scratch/vegetation-r5/sight_check.txt) hit the revetment on all 9,747 rays, frames 1296 through 1314. All 21 initial and 3,024 timed [approach rays](../../out/scratch/vegetation-r5/acropolis_check.txt) are clear. No ray through either [island or glint window](../../out/scratch/vegetation-r5/vegetation_spur.txt) hit the spur olive at any of the seven times.

## Reproduction

The full assembly froze on dev on December 16 at 21:05 UTC, including the renewed houses and both drying lines. It predates the later changes to slope ground cover. Scene build time 110.564 s for 33,164 meshes, 61,750,010 unique triangles, 2,064,836 placements and 84 lamps. Planting seed `0x4f4c45415f4145`. The only subsequent vegetation source change sets the eye and angle for the reverse view of the court root. The frozen proof uses the override below.

```sh
ops/remote --noslot '
set -e
d=build/vegetation-r5
o=out/scratch/vegetation-r5
mkdir -p "$d" "$o"
flock build/build.lock cmake --build build -j10
cp build/render "$d/orbit"
cp build/vegetation_{court,lanes,shade,spur,foot} build/acropolis_check build/sight_check "$d/"
POLIS_BOTANY=1 "$d/orbit" --cache "$d/scene.bin" --inventory "$o/labels.tsv" \
    --list-cameras "$o/views.tsv" 2>"$d/scene.log"
grep -E "trees|Scene built|envelope|wash box|upper court|lane tree|tree |bole (court|sacred|plane|lane)" \
    "$d/scene.log" >"$o/survey.txt"
for p in vegetation_foot vegetation_court vegetation_lanes vegetation_spur sight_check vegetation_shade acropolis_check
do
    "$d/$p" "$d/scene.bin" >"$o/$p.txt"
done'
```

Each pass used a regular GPU slot on dev with `build/vegetation-r5/orbit --load build/vegetation-r5/scene.bin --quality preview --seed 42 --bounces 3`, comma-separated camera names after `--shot`, and `--w`, `--spp`, `--exposure`, `--time` and `--out` for each batch. Clay first with `--clay`, then colour. Default denoising, shutter 1/60 s, time 0 unless specified. The two film lenses hold time at zero for the framing check. The separate sightline tests use the moving camera and timing. Assemble with `build/analyze sheet OUTPUT COLUMNS WIDTH INPUTS...` following the panel order above. No image processing beyond resizing and sheet assembly.

| Cameras | Width × height | Clay samples, EV | Colour samples, EV |
| --- | --- | --- | --- |
| 1–8, f1296, f1314 | 1296 × 729 | 7, −0.69 | 12, 0 |
| Four tree details, plane-cut and plane-rind, timed plane-detail | 884 × 497 | 10, +0.20 | 20, +1.18 |
| Roots 1–3 and beds 3–4 | 884 × 497 | 10, +0.88 | 20, +1.55 |
| Roots 4 with `--pos -121.18,17.60,60.56 --vfov 53` | 884 × 497 | 10, −0.36 | 20, +0.48 |
| Fruit 1 with `--vfov 20` | 900 × 506 | 11, +0.45 | 24, +2.16 |
| Fruit 2 with `--pos -81.85978,10.91535,134.44676 --vfov 42` | 884 × 497 | 10, −0.48 | 20, +0.24 |
| All others | 884 × 497 | 7, −0.69 | 12, +0.067 |

Panel widths in pixels are 438 for the four principal trees, 394 for roots, 396 for shoulder, 431 for steps and passage, 410 for beds, 459 for shore, 728 for city, 411 for wind and 498 for fruit. First five batch totals in the [clay](../../out/scratch/vegetation-r5/clay-times.txt) and [colour](../../out/scratch/vegetation-r5/colour-times.txt) logs include scene loading. Subsequent checks paired the shaded reverse views in higher exposure and inspected the closer lane fruit.

## Plane bark and timing

The [plane treatment](../../src/gpu/materials.cuh) selects a narrow green tint on bark. The [face count](../../out/scratch/vegetation-r5/vegetation_foot.txt) applies the same tint multiplication and material inheritance as the path tracer. Out of 3,981,318,187 instanced bark triangles it selects 1,101,613 in `vegetation.plane` and zero elsewhere. The [integrator resource report](../../out/scratch/vegetation-r5/registers.txt) from `cuobjdump --dump-resource-usage` shows 168 registers and a 1,248 byte stack before and after the change with `__launch_bounds__(128,3)`. On the RTX A4500 the [paired timing run](../../out/scratch/vegetation-r5/timing.txt) used the same final cache with the prior renderer, twice with the revised renderer and once more with the prior renderer. With `--w 992 --spp 10 --shot 1,vegetation-plane-join,vegetation-plane-fork,7,8` in colour the two five-view traces took 11.072 s in aggregate before and 11.084 s after. The difference of 0.11% is small relative to the single-view variation. Scene loading, denoising and PNG encoding are excluded from these two trace sums.

## Visual comparison and limits

Against the [earlier daylight view](../../out/scratch/assembly60/pair-1.png) and [late waterfront](../../out/scratch/assembly60/pair-8.png), the staggered heads are easiest to see above the two gate approaches, especially in steps 3–5. The first low crowns break up the roof line and cast separate patches of shade across the flags. The longer runs of similar roof pitches remain visible at sea and from the [higher shoulder](../../out/scratch/assembly60/pair-7.png). The taller olive by the eastern stair is still slender below its first fork. Some fine roots have abrupt facets on the shaded side of the shore bed. The larger plane seed head sits in partial shadow even with the tighter and brighter view on fruit. The olive appears behind an overlapping stem on that sheet. The wind samples demonstrate the direction and extent of change at two times. They cannot establish continuity through every frame. The support test checks each trunk centre, leaving some buried root and stone contacts hidden.

# Cypress and stone pine · planting inspection 6

The three conifers share the same sweep and soil treatment across the map. Four stocks of spire, three of column and four of stone pine carry independent annual shoots. At both kinds of cypress the tip of the leader curves, successive laterals fork at changing heights and the shoots above their elbows break into overlapping pairs of keeled scales. Each woody cone carries twelve shields with thick, curved lips and a small raised boss. The stone pine sends several unequal forks out below the highest whorl. Its new needles emerge in pairs from a common sheath on each candle. The cones have 55 spoon scales spiralling up a spindle. The first trial left sharp points on the cypress shield edges and lost the pine cone in the needles. The revised shields have 24 samples around each of nine sections from the stalk to the boss. Finer secondary facets round the upper half of the leaf scales.

Wind turns the whole terminal shoot about its living socket. The upper whorls take more of the gust, the sheltered courts less. Needles and scales ride their shoot. Heavy timber stays still. The rooted bole, collars, basal ribs, scored bark and earth disturbed by the buttresses use the existing broadleaf techniques. Roots on slopes take a separate affine tilt in the direction of the downhill fall under each root, with the inner attachment buried. The old lower pine on the spur keeps its location. The olive over the new higher eye is unchanged. For cypresses within five metres of this eye the placement step checks the full reach of moving shoots against a radius of 1.139 m, and for the domestic beds 1.473 m. The sweep includes the pivot radius multiplied by the full angular amplitude and the larger of horizontal and vertical growth.

## Panel key

Read the [clay sheets](../../out/scratch/vegetation-r6/clay/) first, then the [colour sheets](../../out/scratch/vegetation-r6/colour/). Read across rows in both sets. The [inventory](../../out/scratch/vegetation-r6/labels.tsv) and [lenses](../../out/scratch/vegetation-r6/views.tsv) come from the same assembly as the contact probes. The individual tree cameras use the prefix `vegetation-NAME-` with the name of the sheet.

| Label | Sheet | Camera suffixes and use |
| --- | --- | --- |
| `vegetation.spire` | spire | 1–2 face and oblique in the paved court, 3–4 join and fork, 5–6 junction and foot from the other side, 7–8 cut and detail |
| `vegetation.column` | column | Same order on sloping ground by the west gate |
| `vegetation.pine` | pine | Same order for the grove on the western slope |
| Planting, edges and sightlines | city | 1–4 stills 1, 5, 7 and 8, 5–6 `vegetation-f1296` and `vegetation-f1314`, 7–8 `vegetation-theatre` and `vegetation-town` |
| Shoot movement | wind | Rows 1–3 `vegetation-pine-spray`, `vegetation-spire-spray`, `vegetation-column-spray`, row 4 `vegetation-west` for the lower western pine in the landscape. Columns hold time at 0.24, 0.93, 1.62 and 2.31 s. |

## Contacts and camera registration

The [assembly survey](../../out/scratch/vegetation-r6/survey.txt) records 131 spires, 103 columns and 483 pines. New planting comprises 18 spires between terraces and at the ends of housing strips, plus 32 stone pines in seven hillside groups. Four outer roots on the unused ledge behind the theatre now step off the old rank, with two shorter columns among the spires. The four protected cypresses keep their original roots and height caps.

* [Root seats](../../out/scratch/vegetation-r6/vegetation_foot.txt) record 2,020 supported trunk centres with at most 0.6 mm from origin down to soil. The three shore origins above the `terrain.seabed` mesh sit at 1.7155, 1.5389 and 1.6292 m above sea level. The plane bark selector catches zero faces outside the plane.
* [Upper courts](../../out/scratch/vegetation-r6/vegetation_court.txt) and [street contacts](../../out/scratch/vegetation-r6/vegetation_lanes.txt) give 62 of 62 and 22 of 22 clear. At the workshop the permanent bough has 0.5897 m to the line and posts. These tests address the widened olive envelopes. The site selection for added cypresses tests the soil gap, nearby reservations, property limits and slope. It does not test every leaf against every roof edge.
* [Theatre](../../out/scratch/vegetation-r6/sight_check.txt) gives 9,747 first hits on the revetment over frames 1296–1314, with largest registration error 0.173 px. The [temple](../../out/scratch/vegetation-r6/acropolis_check.txt) stays visible across 3,024 rays. The [high olive](../../out/scratch/vegetation-r6/vegetation_spur.txt) leaves the glint and western island windows clear at seven times. Both islands and the stage remain visible from 7.

## Reproduction

Build with `flock build/build.lock cmake --build build -j10` and copy the renderer to `build/vegetation-r6/orbit`. In a CPU session set `d=build/vegetation-r6`, `o=out/scratch/vegetation-r6`, then run `POLIS_HOUSES_BED=1 POLIS_BOTANY=1 "$d/orbit" --cache "$d/scene.bin" --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv"`. The full build took 144.737 s. The six checks above take the cache as their only argument and use executable names matching the text files. They ran consecutively in 96 seconds.

In a graphics slot use `"$d/orbit" --load "$d/scene.bin" --quality preview --seed 42 --bounces 3` with comma-separated camera names after `--shot`, `--w`, `--spp`, `--exposure`, `--time` and `--out` set for each batch. Use `--clay` on the first pass. Denoising is on with a 1/60 s shutter. Time is zero except on wind. Assemble with `build/analyze sheet OUTPUT COLUMNS WIDTH INPUTS...`. Use two columns at 354 px on trees, two at 422 px on city and four at 222 px on wind.

| Shots | Raster | Clay spp and exposure | Colour spp and exposure |
| --- | --- | --- | --- |
| City, all 1–2, spire 3–6 | 772 × 434 | 7, −0.59 | 12, +0.06 |
| Other tree panels except pine 8 | 772 × 434 | 10, −0.13 | 18, +0.79 |
| Wind | 568 × 320 | 7, −0.21 | 11, +0.36 |
| Pine 8 | 720 × 405 | 10, +0.91 | 22, +2.86 |

Pine 8 uses the `vegetation-pine-detail` lens with `--pos -239.220627,29.104572,42.318642 --target -239.367920,29.104572,42.318642 --vfov 59`. Rays out from the first cone still met a dense tangle of needles. The lower cone shows the scales, stalk and needle section on the same tree. [Clay](../../out/scratch/vegetation-r6/clay-times.txt) and [colour](../../out/scratch/vegetation-r6/colour-times.txt) logs include scene loads for each batch. The second clay batch includes the original obstructed angle. [Final clay](../../out/scratch/vegetation-r6/cone-clay.txt) and [final colour](../../out/scratch/vegetation-r6/cone-colour.txt) on pine 8 took 6.654 and 8.529 seconds.

## Comparison and limits

Compared with the daylight [coast](../../out/scratch/assembly85/pair-1.png) and [dusk](../../out/scratch/assembly85/pair-8.png), the additional spires reach above the house fronts at the west return and beyond the theatre. Long runs of roofs are still exposed between groups of trees. The [performance](../../out/scratch/assembly85/pair-5.png) keeps the opening beyond the seats on the left. The [western view](../../out/scratch/assembly85/pair-7.png) retains the illuminated olive and both island summits. On the western slope the column cone and back of the trunk are in shadow, and some narrow laterals show their section. The root clods on the pine have sharp edges on the sunny side. The joint view from below the pine looks along one arm. The needle and scale motion is pronounced close to the camera and subtle across the whole western tree. The four wind samples cannot show continuity between times.

# Olive at the western fracture · planting inspection 7

## Placement and contact

The [first test](../../out/scratch/director-r5/spur-first.log) missed the bough. The old ground query under the new camera sampled earth below a thick limestone lens. A [survey](../../out/scratch/vegetation-r7/ledge.txt) sampled the top of the lens every 15 cm along both axes. The [survey source](../../out/scratch/vegetation-r7/ledge.cpp) takes the cache and horizontal coordinates `-224.29 -116.88`. The centre of the table is the level of the new trunk, Y 67.750046 m. Across this point the rock steps up to the west, from Y 67.53 m at X −224.59 m to Y 69.19 m at X −224.74 m. The roots and exposed soil follow the lower face with a surveyed 30 cm grid. The western roots extend into the fracture. Fallen leaves, grit and stone collect around the flares. The trunk enters the pocket once. Its axis leans out toward the open sky.

G48 looks from (−222, 74.5, −131) toward (−51, −21, 90) with 43° vertical field of view. The supporting knee of the main east arm sits at (−221.59, 74.26, −116.93), the elbow near (−220.248, 74.922, −116.66). The registration probe uses a 24 m local extent to include this more distant limb. Pruning limits measure the swept arc of each tip about the living socket. They bound the opening under the arm and leave its outer sprays free to hang down beyond the side of the window.

The three dry olive forms have twisting fork ridges, unequal burls, overgrown storm cuts and paired lateral roots. Their leaf blades curl away from the raised midrib. Two scales enclose a bud at a leaf axil. Fruit stalks split at the knee. This separates the fruit and joins both stems to a shared pedicel.

The [second test](../../out/scratch/director-r5/seven-colour.png) let the outer leaves cross the island crest. The last pass lifts that arm slightly and shortens drooping tips. The former ray to (−760, 8, 1700) would fall beyond the new frame at x 1.52. The revised [test](../../tests/vegetation_spur.cpp) casts to two points on the island now in view, (345, 8, 2350) and (470, 8, 2350). The tested region over the island extends left to x .75 from .895. The glint window remains x .88–1, y .20–.42.

The second test also found the lower end of the trunk from four rays starting below the upper rock. The axial root now bends west and narrows as the fracture closes. The soil and weathered shale above it form a solid tapered deposit, with chips below the side roots. The [theatre bank check](../../out/scratch/director-r5/seven-roots.log) found stone 0.48 m over the root at (−159.57, −92.73). A [second grid](../../out/scratch/vegetation-r7/bank-grid.txt) through that point located the next patch of bare earth to the east. This one spire moved to X −157.82, Z −93.06. The four height limits behind the theatre stay in place.

## Inspection order

Read [clay](../../out/scratch/vegetation-r7/clay/) before [colour](../../out/scratch/vegetation-r7/colour/), across rows in each sheet. Compare with the [earlier camera](../../out/scratch/assembly85/pair-7.png) and [original](../../refs/ref7.png). The [camera list](../../out/scratch/vegetation-r7/views.tsv) is in world metres, the [inventory](../../out/scratch/vegetation-r7/labels.tsv) includes the placed shoots and root meshes under each tree's label.

| Label or contact | Sheet | Camera names and panel order |
| --- | --- | --- |
| `vegetation.spur` | spur | 1–8 use `vegetation-spur-` and face, oblique, join, fork, ledge, reverse, cut, detail |
| `vegetation.hillside` | hillside | Same suffixes after `vegetation-hillside-` |
| `vegetation.wild` | wild | Same suffixes after `vegetation-wild-` |
| Spur and wild in use | scene | 7, vegetation-rim, vegetation-elbow, vegetation-scree, 3, vegetation-market |
| Root at the lens and `vegetation.spire` near the theatre | base | 1–4 vegetation-spur-root, vegetation-fissure, vegetation-belly, vegetation-underside. 5–6 vegetation-bank, vegetation-f1296 |
| Stone pocket and storm cuts | rind | 1 vegetation-spur-root with `--pos -222.917,69.26,-115.735 --target -223.605,68.291,-116.613 --vfov 50`. 2–4 vegetation-spur-rind, vegetation-hillside-rind, vegetation-wild-rind |
| Wind | wind | Rows use vegetation-spur-gust, vegetation-hillside-gust, vegetation-wild-gust and vegetation-elbow. Time by column is 0.24, 0.93, 1.62 and 2.31 s. |

## Reproduction

In a CPU session run `flock build/build.lock cmake --build build -j10` and copy the renderer to `build/vegetation-r7/orbit`. Set `d=build/vegetation-r7` and `o=out/scratch/vegetation-r7`. Generate the [survey](../../out/scratch/vegetation-r7/survey.txt) and cache using `POLIS_BOTANY=1 "$d/orbit" --cache "$d/scene.bin" --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv"`. The west root grid used `c++ -std=c++20 -O3 -Itests -Isrc "$o/ledge.cpp" build/libscene.a -o "$d/grade"`, then `"$d/grade" CITY -224.29 -116.88`. Use `-159.57 -92.73` for the theatre bank grid. Both grids looked through the same terrain before moving the trees.

For each graphics pass run `"$d/orbit" --load "$d/scene.bin" --quality preview --seed 42 --bounces 3` with comma-separated camera names after `--shot`. Set `--w`, `--spp`, `--exposure`, `--time` and `--out` per batch. Use `--clay` first, followed by colour. Default denoising on with a 1/60 s shutter. Time is zero except in wind. Use `build/analyze sheet OUTPUT COLUMNS WIDTH INPUTS...` in the order above.

| Panels | Image width | Clay samples, exposure | Colour samples, exposure |
| --- | --- | --- | --- |
| Wild 3–8 | 724 | 10, +0.09 | 18, +1.47 |
| Wind | 544 | 7, −0.33 | 12, +0.44 |
| Rind | 700 | 9, −0.56 | 16, +0.41 |
| All others | 764 | 8, −0.68 | 13, +0.12 |

Trees use two columns at 266 px, scene two at 292 px, base two at 254 px, rind two at 249 px and wind four at 174 px. The [clay times](../../out/scratch/vegetation-r7/clay-times.txt) and [colour times](../../out/scratch/vegetation-r7/colour-times.txt) include a cache load per batch. Rind has separate [clay](../../out/scratch/vegetation-r7/clay-extra.txt) and [colour](../../out/scratch/vegetation-r7/colour-extra.txt) timings. The full scene built in 136.994 s, with 73,251,079 unique triangles and 2,272,333 placements.

## Checks and limitations

The contact probes ran against this one cache in 95 s. Use the executable matching each text file with the cache as its only argument, except for banks and frame hits. For these two use the standalone `terrain` program compiled as in the [director's registration check](director.md).

* [Root supports](../../out/scratch/vegetation-r7/vegetation_foot.txt) found all 2,020 centres supported. The surface lies 0.012 mm below the new western origin. Of 2,592 rays toward the axial end from six heights, none saw bare wood at the end. This includes sightlines from inside the upper rock. [Banks](../../out/scratch/vegetation-r7/banks.txt) used `tests/terrain.cpp` with `--roots CITY`. The new cypress bank at (−157.82, 45.3401, −93.06) is 0.01 mm above the root, and no tree centre is more than 25 mm below the surface.
* [The west olive](../../out/scratch/vegetation-r7/vegetation_spur.txt) occupies 1,973–2,055 of 33,969 samples in the upper right. At seven times between 0 and 3.69 seconds, the leftmost leaf ranges from x .8075 to .8125 and the lowest point is at y .0725. The sampled branch misses the glint and island windows. A second ray through every branch hit also misses the actual island silhouette, including the crest above the rectangular window. The olive is at least 9.839 m from still 7 and 82.010 m from the sampled reverse. The [frame hits](../../out/scratch/vegetation-r7/frame-hits.txt) run with `terrain --views CITY` records 160 hits on the olive and 312 on the island at 224 × 126 for still 7.
* [Sight](../../out/scratch/vegetation-r7/sight_check.txt) retains all 9,747 first hits on the theatre trim at frames 1296–1314. The [market](../../out/scratch/vegetation-r7/acropolis_check.txt) has zero obstructed poses in the 144-frame sample. The [62 olive courts](../../out/scratch/vegetation-r7/vegetation_court.txt) and [22 lane trees](../../out/scratch/vegetation-r7/vegetation_lanes.txt) meet the tested clearances. Permanent wood at the workshop stays at least 0.5897 m from the line and posts.

The arm is thinner in 7 than the gnarled branch in the original, with a shorter hanging spray. The wall and roof line occupy more of the foreground than in the earlier camera. At the foot there are visible angular chips and smooth rock between the fingers. Thick shoulders obscure parts of the recessed cut on the spur and hillside, especially in rind 2–3. The wild cut is in deep shade. These views cannot establish the fit of roots inside solid rock. The four sampled wind positions show changes near the tips, with little change at the limb or when seen across the city. They do not establish continuity between samples.

# Fruit in reverse light · planting inspection 8

The [morning study](../../out/scratch/sky-r5/parts-L.png) looked straight at the underside of a crop at the workshop. The first four new inspection lenses use the same [absolute positions and angles](../../out/scratch/sky-r5/viewpoints.tsv). This keeps the leaf overlap in the west and the nose of the workshop olive in view when a twig or a stalk moves during construction. For the other angles the lens follows the actual fruit at rest. See the silver margins and the olive stems against bright sky in [2](../../refs/ref2.png), the broad roots and grazing light in [7](../../refs/ref7.png) and the canopy over the steps in [4](../../refs/ref4.png).

The oil olive now has a continuously shaded skin with 32 sectors and 19 intervals from the persistent calyx to the off-centre style. Both the dry and cultivated stock grow a forked pedicel, four calyx lobes and scaly axillary buds. Each leaf turns about its midrib through thirteen sections. The two cuticles follow a different profile and meet at the curled edge. A narrow vein stands proud underneath. The fruit, stalks, buds and leaves all move with their parent spray.

At a large break on an exposed olive, the bole surface now turns inward to make space for the split heartwood. A shallow lip of callus sits over it. Narrow lateral roots fork below the shoulder and bend with the grade. On the ledge, the bed of shale narrows more sharply toward the fissure and carries the same surveyed fall as the axial root. The high arm has more girth behind its bearing shoots. The plane branches at several heights with low, draping side sprays. Lane and court leaders vary in height, reach and the direction they seek light. The narrow cypress bears a second set of ascending fans and six tapering knots at the tip.

## Inspection sequence

Open [clay](../../out/scratch/vegetation-r8/clay/) before [colour](../../out/scratch/vegetation-r8/colour/). Read across each row. Except for numbered city views, add the prefix `vegetation-` to the names in the table. Labels use `vegetation.`.

| Sheet | Label and panel order |
| --- | --- |
| olive | 1–4 potter-day, potter-back, wild-back, sacred-back repeat P1–P4. 5–8 potter-stem, potter-sun, wild-stem, sacred-stem look along and across the stalks. |
| edge | Unscaled 184 × 99 regions of olive 2 and 3 at (318, 125) and (257, 114). Same rectangles as C8 and C9. |
| roots | 1–4 spur, 5–8 hillside. Each uses join, ledge, cut, rind. 9–10 belly and fissure look up and down at the spur root. |
| crowns | 1–4 plane-face, plane-oblique, plane-fork, bifurcation. 5–8 lane-face, forks, lane-fork, foreshore. 9–12 spire-face, spire-oblique, spire-fork, spire-crest. |
| street | 1–2 cross and gate show the lane and court canopies. 3–5 step-shade, post, 4 show the workshop. 6 western housing and wall at 108. 7–8 spur-face and hillside-face. |
| view | 1 frame 108, 2 still 7, 3 rim and 4 elbow on the upper arm of the spur. |
| breeze | Rows track spur, hillside, pine and spire. Columns give seconds 0, 0.5, 1, 1.5 and 2. Each camera stays fixed. |
| side | Same time grid, using the alternate sway lenses. |
| low | Same order and times as breeze. Looking up to trace the edges against the sky. |
| calyx | Rows show the wild and sacred olives, from the opposite ray to olive 3 and 4 and then two side angles 71 mm from the fruit. |
| seat | Additional reverse of sacred fruit and stalk against the water. |

## Repeating the inspection

The shared assembly used `POLIS_BOTANY=1` during the cache build. The city, production renderer and analyser live in `build/resume111`. On the studio host, use `POD=studio ops/remote --noslot` for compilation and the CPU checks. The [standalone test](../../tests/vegetation_wind.cpp) uses the same CUDA renderer as the stills. Build once with the command below. Pass `build/resume111/city.bin` to each separate check. Use GPU slots for both graphics invocations.

```sh
d=build/vegetation-r8
mkdir -p "$d"
flock build/build.lock g++ -std=c++20 -O2 -Wall -Isrc tests/vegetation_wind.cpp build/libpipeline.a build/libscene.a build/libimages.a -L/usr/local/cuda/lib64 -lcudart -o "$d/wind"
"$d/wind" build/resume111/city.bin "$d/clay" clay
"$d/wind" build/resume111/city.bin "$d/colour" colour
"$d/wind" build/resume111/city.bin "$d/clay-low" clay low
"$d/wind" build/resume111/city.bin "$d/colour-low" colour low
```

Seed 42, three indirect bounces, 1/60 s shutter and denoising throughout. Time zero except breeze, side and low. The frame 108 sample uses its camera and dawn illumination with the trees at zero for the spacing comparison. Crop the wall from that 1920 × 1080 render at (350, 245) with a 260 × 150 rectangle. Its field corresponds to the western wall in inspection 100 at half resolution. Use `analyze sheet OUTPUT COLUMNS WIDTH INPUTS...` in panel order above. Two columns for olive, edge, roots, crowns, street and view at 346, 184, 266, 256, 260 and 322 px respectively. Three for calyx at 216. Five for breeze at 170, side at 162 clay and 153 colour, low at 147. Seat uses the production renderer with `--shot vegetation-sacred-stem --pos 115.706,88.969,-54.718 --target 115.713,88.979,-54.674 --vfov 45` and a resize to 230 px.

| Source | Render width | Clay samples and EV | Colour samples and EV |
| --- | ---: | --- | --- |
| Olive, edge | 720 | 22, −0.75 | 56, 0 |
| Roots, rim and elbow | 672 | 8, −0.58 | 16, +0.26 |
| Crowns and street except 4 and wall | 608 | 7, −0.68 | 13, +0.13 |
| 108, wall | 1920 | 7, −0.70 | 15, 0 |
| 4 and 7 | 784 | 7, −0.70 | 15, 0 |
| Breeze and side | 416 | 6, −0.48 | 11, +0.28 |
| Low | 464 | 8, −0.23 | 14, +0.59 |
| Calyx | 560 | 16, −0.38 | 36, +0.56 |
| Seat | 384 | 26, −0.39 | 26, +0.38 |

On the shared A40 the main batches took 60.789 and 149.266 s. The [low clay](../../out/scratch/vegetation-r8/clay-low.txt) and [low colour](../../out/scratch/vegetation-r8/colour-low.txt) batches with calyx took 25.485 and 47.216 s. Seat took 8.306 and 8.232 s including loading.

The low angle separates the moving tips more clearly than the overhead view, especially on the pine. Calyx 1 shows the little cup over the stalk. A foreground blade masks most of the sacred fruit in the second row, hence the separate seat angle. The fruit stays dark against the sun, and a long sharp band marks the rib in olive 3. Several root shoulders are still angular, especially on the high side of the rock. The western housing crop retains a regular rhythm of similarly sized crowns. The seven framing checks only measure the protected regions at the specified times.

## Contact and motion readings

The [inventory](../../out/scratch/resume111/labels.tsv), [lenses](../../out/scratch/resume111/views.tsv) and [inputs](../../out/scratch/resume111/inputs.txt) belong to the shared assembly. It built in 206.088 s with 82,923,520 unique triangles, 35,516 meshes and 2,344,572 placements. The [swept bounds](../../out/scratch/vegetation-r8/survey.txt) include a margin for the full rotation at each pivot. The workshop foliage stays at least 0.587 m from the washing line and 0.2678 m from the cloth envelope.

* [Feet](../../out/scratch/vegetation-r8/vegetation_foot.txt) found support for 1,943 centres. Terrain and slope acceptance differ from inspection 7, which had 2,020. The upper ledge is 4.954 mm above the west root origin. None of 2,592 rays reached the lower end of the axial root. The three trees over the seabed mesh have positive bed heights of 1.54–1.72 m. The plane bark colour range occurs only on that species.
* [Court](../../out/scratch/vegetation-r8/vegetation_court.txt) checked 62 crowns and [lanes](../../out/scratch/vegetation-r8/vegetation_lanes.txt) checked 22 trees. Timber clears the line and posts by 0.5897 m, the roof under the southern canopy by 1.281 m or more. The [step survey](../../out/scratch/vegetation-r8/vegetation_shade.txt) counted 25,514 changes between sun and workshop olive shadow over five intervals.
* [View 7](../../out/scratch/vegetation-r8/vegetation_spur.txt) has 2,128–2,193 hits on the olive among 33,969 samples, across seven times. Its lowest point projects to y .0775. No glint, island window or terrain silhouette rays overlap the tree. [Theatre](../../out/scratch/vegetation-r8/sight_check.txt) has 9,747 first hits on the parapet, with a maximum error of 0.173 px for the 21 marks. [Market](../../out/scratch/vegetation-r8/acropolis_check.txt) has zero obstructed exposures of 144.
* The [clay log](../../out/scratch/vegetation-r8/clay-times.txt) and [colour log](../../out/scratch/vegetation-r8/colour-times.txt) track a terminal vertex on each shoot in world space at 120 Hz for two seconds. The farthest displacement from time zero is 330 mm at the spur, 348 mm on the hillside, 474 mm on the pine and 152 mm on the spire. The largest reported pivot drift is 0.070 mm after inversion of the scene transform. This measures the moving shoot relative to its socket. It does not measure cellular flex along a blade or sway of the entire tree in a gale.

# Torn limbs and rock sockets · planting inspection 9

The exposed olives carry traces of a lost limb. The bark curls away in short flakes. Inside its uneven rim the grain runs across a split with steep steps at each side. Pieces of the broken core project from the floor at different lengths and inclinations. In the [first clay study](../../out/scratch/vegetation-r9/pilot-clay.png) and [colour study](../../out/scratch/vegetation-r9/pilot-colour.png) the ledges inside the break still made parallel stripes. The final pass lowered them, opened the cleft, gave each splinter a broader heel and let the sockets weather differently. The pilots show the two cuts, the two bases and two sides of the wild olive spray. These used the terrain and vegetation modules at 496 px and eight samples, −0.62 and +0.12 EV. Do not use the pilots as final evidence.

At each of these two seats the tree builder now samples the available terrain triangles on a 73 × 73 local grid. The roots follow the measured grade with a small amount of smoothing across chips. At sharp changes in rock height the model limits deflection relative to the surveyed slope so a finger can pass under a lip. The lower branches of a root divide across the rock and dive into pockets of packed soil. Normals follow the local grade as well.

Each olive blade has a narrower rib, a changing twist and a swept centre line. The curve rolls away from the fruit. A stalk flares above the shallow hollow where the oil olive grows around the calyx. Four overlapping sepals curl down into the skin. Look for the streaks of pale light along the underside in [2](../../refs/ref2.png), the shade above and below the washing in [4](../../refs/ref4.png) and the arm against the island in [7](../../refs/ref7.png). The western approach puts the new shape of the pine tips and the courtyard crowns in the setting of [1](../../refs/ref1.png). The plane carries swellings along its low forks. Where the housing permits spread, the workshop has another pair of upright leaders and the courtyard trees include both pollards and tall, one-sided crowns. The cypress has new, shorter fans around the long leader. The paired stone pine needles have curved, unequal sections and longer sheaths. The two conifers vary their response to a gust by the length and orientation of the shoot.

## Final sheet order

Use [clay](../../out/scratch/vegetation-r9/clay/) and then [colour](../../out/scratch/vegetation-r9/colour/), reading across each row. These use the [shared city](../../out/scratch/life-r6/inputs.txt), [labels](../../out/scratch/life-r6/labels.tsv) and [lenses](../../out/scratch/life-r6/views.tsv). The label prefix is `vegetation.`. The lens prefix is `vegetation-` except for numbered city views. In the table, repeated suffixes are in panel order for each tree.

| Sheet | Subjects and panels | Columns and width |
| --- | --- | --- |
| break | 1–5 spur, 6–10 hillside. Each uses tear, cut, rind, grain and splinter. | 2 × 313 |
| seat | 1–4 spur, 5–8 hillside. Each uses bank, grip, ledge and join. 9–10 fissure and belly look into the spur base from above and below. | 2 × 273 |
| blade | 1–2 potter-day and potter-back, 3–4 wild-stem and wild-back, 5–6 sacred-stem and sacred-back. | 2 × 274 |
| fruit | 1–2 potter, 3–4 wild and 5–6 sacred. Each row shows two angles at the stalk, ordered as in the lens logs below. | 2 × 370 |
| court | 1–2 spur-face and hillside-face. 3–4 step-shade and post show the workshop. 5–8 plane-face, plane-oblique, plane-fork and bifurcation. 9–14 lane-face, forks, cross, gate, foreshore, court-face among houses. | 2 × 236 |
| fans | 1–6 pine, 7–12 spire. Each uses face, join, fork, sheath, tip and feather. | 3 × 238 |
| exterior | 1, f108, 7, rim, 4, 8. The fourth panel isolates the spur branch from the earlier eye at (−222, 74.5, −131). Panel 3 is the current registered 7. | 2 × 271 |
| wind | Spur, hillside, pine, spire by row. The five columns show 0, 0.5, 1, 1.5 and 2 seconds from below. | 5 × 169 |

## Reproduction

Build under the shared lock on studio, then save the full city with `POLIS_BOTANY=1` and the inventory and camera flags. These CPU jobs use `POD=studio ops/remote --noslot`. Use the same host with a GPU slot for each graphics pass. The private frozen renderer in `build/vegetation-r9/final` reads the shared `build/life-r6/city.bin` with `--load`. Render comma-separated `--shot` lists with `--quality preview --seed 42 --bounces 3`, default denoising and a 1/60 s shutter. Set `--w`, `--spp` and `--exposure` per row below. Use `--clay` on the first pass. All static tests use time zero. Wind uses the [standalone driver](../../tests/vegetation_wind.cpp) in low mode as in inspection 8. Use `build/analyze sheet OUTPUT COLUMNS WIDTH INPUTS...` with the preceding order.

| Sources | Width | Clay samples, EV | Colour samples, EV |
| --- | ---: | --- | --- |
| Break and seat | 724 | 10, −0.66 | 21, +0.24 |
| Blade and the last three angles per conifer | 640 | 14, −0.49 | 42, +0.29 |
| Fruit | 640 | 17, −0.52 | 40, +0.47 |
| Court, exterior and the first three angles per conifer | 672 | 7, −0.71 | 14, +0.02 |
| Wind | 464 | 8, −0.23 | 14, +0.59 |

## Looking through the foliage

The workshop and sacred olives have a blade across the stalk in several of the original views. The small [first](../../out/scratch/vegetation-r9/locate.png), [second](../../out/scratch/vegetation-r9/angles.png) and [third](../../out/scratch/vegetation-r9/orbit.png) clay surveys helped choose clear directions through the same leaves. They are framing studies. Use the fruit sheet above for the final close views. The [clay](../../out/scratch/vegetation-r9/clay-joint.txt) and [colour](../../out/scratch/vegetation-r9/colour-joint.txt) lens logs record the eye followed by the target in metres, at 49° vertical field of view. Each view uses the settings of that olive's stem camera with the new eye, target and angle. All meshes and lighting stay in place.

A [lower lens](../../out/scratch/vegetation-r9/close.png) brought the workshop calyx into view. The aim point of that camera is 13 mm below and 4 mm behind the target of potter-stem in world coordinates. The eye is 10 mm below that aim, on a circle of radius 26 mm in the XZ plane. For the wild and sacred olive the heights of the aim point relative to their stem cameras are −10 and −2 mm. The two lens files match byte for byte. To reproduce these poses with the standalone driver from inspection 8, insert this block just before the low mode branch. Feed the corresponding joint file on standard input. Compile a private copy under the same lock. Use the same shutter and a 640 × 360 film.

```cpp
    o.w=640; o.h=360; o.spp=clay?17:40; o.exposure=clay?-.52f:.47f;
    for(int j=0;j<6;j++) {
        char tag[32];
        std::string plant=j<2?"potter":j<4?"wild":"sacred";
        Camera c=*s.findCamera("vegetation-"+plant+"-stem");
        c.vfov=49;
        if(std::scanf("%31s%f%f%f%f%f%f",tag,&c.eye.x,&c.eye.y,&c.eye.z,
                      &c.target.x,&c.target.y,&c.target.z)!=7) return 2;
        s.addCamera(tag,c);
        take(tag,tag);
    }
    return 0;
```

## Locating the root ends

The centre-of-trunk survey does not establish the position of smaller roots. A second CPU probe uses the fact that a terminal ring has eight or more smooth bark triangles fanning out from its centre. The root builder places the nine meshes of individual buttresses just after the trunk. In each, the probe groups faces by first vertex and measures the height from each end centre to the uppermost terrain triangle. Coincident tips count once. The test measures vertical cover. It cannot decide if there is a hidden void under a lip of rock. Inspect the oblique views as well.

On studio, save this source in `build/vegetation-r9/ends.cpp`. Set `d=build/vegetation-r9` and compile with `flock build/build.lock g++ -std=c++20 -O2 -Itests -Isrc "$d/ends.cpp" build/libscene.a -o "$d/ends"`. Pass the city cache as the sole argument to this and the CMake checks.

```cpp
#include "vegetation_ray.hpp"
#include <array>
#include <map>
using namespace polis;
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    auto s=Scene::load(argv[1]);
    for(std::string name:{"vegetation.spur","vegetation.hillside"}) {
        int samples=0,roots=0,above=0;
        float least=1000;
        for(unsigned i=0;i<s.placementCount();i++) {
            if(s.label(i)!=name) continue;
            V3 base=s.placementPose(i).p;
            for(int j=1;j<=9;j++) {
                auto pose=s.placementPose(i+j);
                if(length(pose.p-base)>.001f) return 3;
                std::map<std::array<float,3>,unsigned> tips;
                auto walk=[&](auto&& self,unsigned n)->void {
                    auto& b=s.blas[n];
                    if(!b.count) {
                        self(self,b.first);self(self,b.first+1);return;
                    }
                    for(unsigned k=b.first;k<b.first+b.count;k++) {
                        auto& t=s.tris[k];
                        if(t.mat==BARK&&t.smooth!=NONE) ++tips[{t.a.x,t.a.y,t.a.z}];
                    }
                };
                walk(walk,s.placementInstance(i+j).root);
                ++roots;
                for(auto [a,count]:tips) if(count>=8) {
                    auto v=point(pose,{a[0],a[1],a[2]});
                    plant_test::Ray ray{v+V3{0,4,0},{.0000001f,-1,.0000001f}};
                    ray.cast(s,[](auto label){return label.starts_with("terrain.");});
                    float cover=4-ray.best;
                    ++samples;
                    if(cover<0) {
                        ++above;
                        std::printf("Exposed %u %.5f %.5f %.5f cover %.4f m\n",i+j,v.x,v.y,v.z,cover);
                    }
                    least=std::min(least,cover);
                }
            }
            break;
        }
        std::printf("%s roots %d, end centres %d, above bare terrain %d, minimum cover %.5f m\n",
            name.c_str(),roots,samples,above,least);
    }
}
```

## Inspection 9 readings

The [build survey](../../out/scratch/vegetation-r9/survey.txt) records 48,164 meshes, 87,171,912 unique triangles and 2,385,014 placements in the shared city. Assembly took 201.897 s. The [clay](../../out/scratch/vegetation-r9/clay-times.txt) batches for the two bases, foliage and context took 23.224, 36.436 and 19.976 s. Their [colour](../../out/scratch/vegetation-r9/colour-times.txt) counterparts took 45.867, 121.791 and 23.860 s on the shared A40. The [clay](../../out/scratch/vegetation-r9/clay-wind.txt) and [colour](../../out/scratch/vegetation-r9/colour-wind.txt) breeze batches took 25.481 and 30.770 s including the six preliminary lens checks. The times exclude rescans of the olive stalks.

* The [end survey](../../out/scratch/vegetation-r9/ends.txt) found 69 root end centres on each of the two olives. The least terrain cover was 106 mm on the spur and 143 mm on the hillside. [Support](../../out/scratch/vegetation-r9/vegetation_foot.txt) found bearing surfaces under 1,943 trunks. At the west olive the rock is 4.954 mm above the datum. None of 2,592 test rays reached the lower end of the axial root. The three trunks over the seabed mesh stand 1.54–1.72 m above sea level.
* All 62 [court](../../out/scratch/vegetation-r9/vegetation_court.txt) and 22 [lane](../../out/scratch/vegetation-r9/vegetation_lanes.txt) crowns cleared their surveyed surroundings. Workshop timber clears the line and posts by at least 0.5897 m. Including the moving leaves, the minimum clearance to the line is 0.587 m and to the wash box is 0.2679 m. The [step survey](../../out/scratch/vegetation-r9/vegetation_shade.txt) measured 25,995 transitions between direct light and olive shade over five intervals.
* [View 7](../../out/scratch/vegetation-r9/vegetation_spur.txt) has 3,451–3,725 hits on the olive in 33,969 rays across the upper right of the frame. At all seven times the branch stays above y .0875 and leaves the glint, island window and silhouette clear. [Theatre](../../out/scratch/vegetation-r9/sight_check.txt) kept 9,747 of 9,747 first hits on the parapet with 0.173 px maximum registration error. [Market](../../out/scratch/vegetation-r9/acropolis_check.txt) has zero blocked frames in 144.
* Sampling 241 poses at 120 Hz gave the greatest displacement from time zero as 330 mm on the spur shoot, 349 mm on the hillside, 423 mm on the pine and 198 mm on the spire. The largest step measured 8.769 mm and the four pivots stayed within 0.070 mm of their fixed positions. In the five illustrated poses the spire tip travels farthest in column 2 and the pine tip in column 4. This test covers a single shoot of each type over two seconds. It cannot establish motion of every needle, flex along a shoot or freedom from flicker through a continuous shot.

### What remains visible

The workshop stalk meets the fruit on its left in fruit 1. The leaf still hides the continuation of the stalk in the reverse view. A blade crosses almost the whole wild olive in blade 4. Fruit 3 and 4 show the socket from either side, with residual grain in the shade. The amber core at the spur reads through a deep horizontal cleft. The hillside break is narrower and turned into the shade. Some sharp facets survive where the bark lifts, and the underside view exposes daylight between the longest fingers and the ledge. Root end cover does not imply continuous contact along the whole arch.

The view 7 arm is still a narrow strip against the top edge. The leaves cast a loose shadow on the near steps in 4. The court row includes both low and taller crowns, especially in panels 9–11. Repeated spacing remains apparent along the walled street in panel 12. Needles near one another merge at the overview scale in 1 and the roof line still dominates the dusk frontage in 8. Use fans 4, 6, 10 and 12 for the shoot edges.

# Bearing on the western rocks · planting inspection 10

The lower left of seat 10 in inspection 9 showed long, unsupported strips crossing the rock. Tracing the rays through the two ledges identified roots 4 and 5 of `vegetation.spur`. The rock behind them belongs to `terrain.hills.lenses`. No change to terrain or to the earlier cameras was needed.

Both western olives now have fluted shoulders that run into a folded crest above the ground. A short root on the uphill side turns into the narrow fracture. The others spread with the dip of the slab. Each divides at least twice, following the changing grade as the sides thin and disappear into the soil. A continuous pocket of packed earth fills the joint, with loose flakes of rock pressed into the surface. The [pilot clay](../../out/scratch/vegetation-r10/pilot-clay.png) and [pilot colour](../../out/scratch/vegetation-r10/pilot-colour.png) showed bright chips and little of the forked growth between them. The second pass stained and sank the chips, lowered the bed and let the roots spread farther. The broken arms have a thicker roll of living bark around the older edge and a separate weathered surface across the grain. The fractures run back into a dark recess. Short, curved fibres remain in groups along either side.

## Inspection 10 sheets

Read [clay](../../out/scratch/vegetation-r10/clay/) before [colour](../../out/scratch/vegetation-r10/colour/), across each row then down. These are the final sheets. The pilots and earlier images are for comparison. Lens prefix `vegetation-`. Each sequence starts again at the second tree. The [inventory](../../out/scratch/vegetation-r10/labels.tsv), [lenses](../../out/scratch/vegetation-r10/views.tsv) and [survey](../../out/scratch/vegetation-r10/survey.txt) cover terrain, walls, vegetation and understory. City buildings, people and harbour structures are absent from these studies. The sea surface is visible beyond the walls.

| Sheet | Labels and views | Columns and width |
| --- | --- | --- |
| seat | 1–4 vegetation.spur, 5–8 vegetation.hillside. Bank, grip, ledge, join. Panels 9–10 return to the spur, fissure and belly. These ten lenses match the previous review. | 2 × 340 |
| clasp | 1–4 spur and 5–8 hillside. Clasp, fan, grit and crack at the bed surface. | 2 × 368 |
| break | 1–5 spur and 6–10 hillside. Tear, cut, rind, grain and splinter from the previous review. | 2 × 347 |
| profile | 1–2 spur-root and underside. 3–4 spur and 5–6 hillside. Fork and reverse. | 2 × 354 |
| setting | 1–2 spur and 3–4 hillside. Face and oblique. | 2 × 361 |

## Measuring the bearing

Run [vegetation_bearing.cpp](../../tests/vegetation_bearing.cpp) against the cache. On studio the command to compile the probe is `flock build/build.lock g++ -O2 -Wall -Wextra -std=c++20 -Isrc -Itests tests/vegetation_bearing.cpp build/libscene.a -o build/vegetation-r10/section`. The cache path is the sole argument. Use `POD=studio ops/remote --noslot` for these CPU checks. The [baseline](../../out/scratch/vegetation-r10/before.txt) is the earlier full assembly in `build/life-r6/city.bin`. The [current sections](../../out/scratch/vegetation-r10/section.txt) are from `build/vegetation-r10/scene.bin`.

The probe projects every bark, soil and stone triangle from the nine disjoint root meshes, including the lateral branches, onto a 481 × 481 grid at 12 mm spacing. It verifies that all wood lies within this grid. The 41 × 41 character maps group nearby samples. A zero denotes wood covered by soil or terrain. A one denotes a visible root. A two, three or four means there is a gap under the root exceeding 10, 50 or 100 mm respectively. A separate character map traces the lower left of the underside lens to the first visible tree or rock. It uses B for the bole, T for terrain and 1–9 for the nine root meshes with their beds.

The per-mesh counts include the central section inside the trunk. For the comparison below, take the union of projected root columns outside a fixed radius from the centre, 791 mm on the spur and 526 mm on the hillside. Each column counts once even where branches overlap. These counts depend on the projected wood footprint. The new roots are shorter on steep faces and thinner where they branch. On the spur, root 5 curls back inside the collar. All 332 of its columns are inside the radius. The remaining 17 meshes each extend beyond their corresponding collar. A vertical measurement compares the lowest wood with the uppermost soil or stone in that column. It cannot establish contact between sampling points, inside rock overhangs or along the entire thickness of the flared bole.

| Stock and version | Outer wood columns | Above bed | Gaps over 10 mm | Gaps over 50 mm | Largest gap |
| --- | ---: | ---: | ---: | ---: | ---: |
| Spur, 9 | 19,928 | 9,056 | 2,741 | 612 | 178.5 mm |
| Spur, 10 | 7,271 | 5,017 | 1 | 0 | 28.3 mm |
| Hillside, 9 | 8,814 | 6,444 | 2,571 | 813 | 258.6 mm |
| Hillside, 10 | 5,981 | 3,731 | 2 | 0 | 40.6 mm |

Each stock has 48 terminal centres on the nine meshes. The least bare terrain cover is 115 mm at the spur and 188 mm on the hillside. The early diagnostic files `pilot.txt` and `after.txt` rounded every vertex through city coordinates before projecting. That can separate the two sides of a shared edge by about 30 micrometres. With local coordinates the [pilot recheck](../../out/scratch/vegetation-r10/pilot-rows.txt) found no hole at the suspect hillside point X +0.108, Z +0.552 m. The final section there has packed earth at −0.47543 m and the upper root at −0.49398 m, a cover of 18.55 mm.

## Reproduction and limits of the views

The studio build used the shared build lock and a frozen copy of `build/render`. The CPU pass ran with `POLIS_BOTANY=1`, `--only terrain,walls,vegetation,understory`, `--cache` with `--inventory` and `--list-cameras`. It took 130.887 s to build 43,148,686 unique triangles in 21,323 meshes and 1,410,295 placements. The slotted GPU passes used `build/vegetation-r10/orbit --load build/vegetation-r10/scene.bin --seed 42 --bounces 3 --quality preview` with the comma-separated lens names, shutter 1/60 s, time zero and default denoising. Use `build/analyze sheet` with the order and widths above.

* The pilot used only terrain and vegetation at 624 px and 8 samples, −0.62 EV in clay and +0.12 in colour. Read bank, grip and join for each tree, then fissure and belly. These two batches took 4.588 and 4.614 s.
* Seat, clasp, break and setting used 768 × 432. The [clay](../../out/scratch/vegetation-r10/clay-times.txt) pass at −0.67 EV and 13 samples took 38.073 s. The [colour](../../out/scratch/vegetation-r10/colour-times.txt) pass at +0.18 EV and 30 samples took 105.092 s. Profile used 736 × 414, [12 samples](../../out/scratch/vegetation-r10/clay-profile.txt) at −0.69 EV then [24 samples](../../out/scratch/vegetation-r10/colour-profile.txt) at +0.16 EV. These passes took 6.783 and 11.092 s respectively.
* The [foot probe](../../out/scratch/vegetation-r10/foot.txt) found 1,821 supported stocks in this partial scene. No rays of 2,592 reached the buried axial end. The [spur window](../../out/scratch/vegetation-r10/spur.txt) still has 3,451–3,725 olive hits, preserving the island and glint at seven times. The partial assembly cannot establish sightlines to structures it omits.

The sagging strips are gone from seat 10. The bank still has a steep bare edge against the stone. Clasp 2, 3 and 5 show the longest exposed forks. Some turns in the bark appear sharply bent and the last angle is dark where the flare meets the slab. The pale grain of the broken interior now contrasts with the dark bark. The lips are still nearly continuous and the raised rim looks rather regular across the face in break 2 and 7.

# Olive buttresses and split limbs · planting inspection 11

The trees retain the same planting positions and crown attachments. The lower trunk now divides into a central rib and two shoulders above each main root. These grow from the same surface as the trunk. The broad part of the buttress extends below the ridge into the joint. The fine forks spread from unequal distances along the rib, influenced by the dip of each rock face. Each carries a low crest with longitudinal checks and loose bark above a buried edge. On the steeper hill the buttress grows farther downhill. The earth apron spreads into thicker pockets behind the roots, interrupted by runnels and eroded patches with angular grit.

The two scars have different axes in the wood. An oblique split in the ledge tree runs through a shoulder of retained bark. The hillside tree has a taller, narrower fault. The remaining wood is paler and greyer, with deep checks and groups of short fibres. The bark rolls in from one side and recedes on the other. Compare the weathering and deep shadows with [4](../../refs/ref4.png), [5](../../refs/ref5.png) and [7](../../refs/ref7.png). The references show no comparable view at the scale of a single cut.

## Inspection 11 sheets

Read [clay](../../out/scratch/vegetation-r11/clay/) before [colour](../../out/scratch/vegetation-r11/colour/). Read across each row then down. The label prefix is `vegetation.` and the camera prefix is `vegetation-`. Each camera sequence restarts at the second tree. Five sheets retain the earlier viewpoints in the same order. The rake sheet adds two views of the fall line at each stock.

| Sheet | Labels and lenses | Columns and width |
| --- | --- | --- |
| seat | 1–4 spur, 5–8 hillside. Bank, grip, ledge and join. 9 and 10 return to the spur, fissure and belly. | 2 × 313 |
| clasp | 1–4 spur, 5–8 hillside. Clasp, fan, grit and crack. | 2 × 345 |
| rake | 1–2 spur, 3–4 hillside. Splay and rake. | 2 × 355 |
| break | 1–5 spur, 6–10 hillside. Tear, cut, rind, grain and splinter. | 2 × 312 |
| profile | 1–2 spur-root and underside. 3–4 spur, 5–6 hillside. Fork and reverse. | 2 × 275 |
| setting | 1–2 spur, 3–4 hillside. Face and oblique. | 2 × 290 |

### Changes between studies

For the trials, a C++ driver on studio grew just the two stocks and their lateral roots on the terrain cache, using the trunk transforms and close lenses of inspection 10. These omit the crown sprays and the other modules. No trial image is in the final sheets. All trials used 8 samples, 3 bounces, −0.71 EV in clay and +0.11 EV in colour.

* [Pilot clay](../../out/scratch/vegetation-r11/pilot-clay.png) and [colour](../../out/scratch/vegetation-r11/pilot-colour.png) at 584 px show the first flares. Read clasp, fan and join for each stock, followed by fissure and belly. The early ribs made a sharp V on the trunk.
* [Scar clay](../../out/scratch/vegetation-r11/scar-clay.png) and [colour](../../out/scratch/vegetation-r11/scar-colour.png) at 548 px show the first revision of the pith. Read cut, grain and rind on each row. The angular sectors still left regular stripes at the lower edge.
* [Flare clay](../../out/scratch/vegetation-r11/flare-clay.png) and [colour](../../out/scratch/vegetation-r11/flare-colour.png) at 584 px repeat the first six pilot angles, followed by grit and crack for each tree. The final pass softened the divide, lowered the secondary ridge into its attachment and varied both the grain and the loose edges of the bark. The soil has finer relief and smaller chips across a wider area.

### Reproduction

The [labels](../../out/scratch/vegetation-r11/labels.tsv), [lenses](../../out/scratch/vegetation-r11/views.tsv) and [survey](../../out/scratch/vegetation-r11/survey.txt) belong to the partial assembly with terrain revision 13, walls, vegetation and understory. Use `POD=studio ops/remote --noslot` for the CPU build and the section tests. After a locked build with `flock build/build.lock`, use a frozen copy of the renderer. In this run the command was `POLIS_BOTANY=1 build/vegetation-r11/orbit --only terrain,walls,vegetation,understory --cache build/vegetation-r11/scene.bin --inventory out/scratch/vegetation-r11/labels.tsv --list-cameras out/scratch/vegetation-r11/views.tsv`. The unchanged section test from inspection 10 takes that binary cache as its sole argument.

Use a GPU slot for `build/vegetation-r11/orbit --load build/vegetation-r11/scene.bin --seed 42 --bounces 3 --quality preview --w 720` with the grouped comma-separated lenses and the default denoiser, time zero and 1/60 s shutter. The [clay batch](../../out/scratch/vegetation-r11/clay-times.txt) uses `--clay --spp 11 --exposure -.67` and the [colour batch](../../out/scratch/vegetation-r11/colour-times.txt) uses `--spp 23 --exposure .21`. Use `build/analyze sheet` in the order above.

### Section results

The same 12 mm grid sampled the [previous trees on terrain 13](../../out/scratch/vegetation-r11/before.txt) and the [new assembly](../../out/scratch/vegetation-r11/section.txt). The spur previously showed one gap over 10 mm, reaching 28.3 mm. The hillside showed two, reaching 40.6 mm. With broader flares and revised beds neither tree shows a positive gap in the sampled outer columns. More columns now intersect wood because the buttresses are wider.

| Stock | Outer radius threshold | Columns before → after | Wood above bed before → after | Terminal centres | Least cover before fill |
| --- | --- | --- | --- | --- | --- |
| Spur | 791 mm | 7,271 → 8,914 | 5,017 → 5,926 | 45 | 73.5 mm |
| Hillside | 526 mm | 5,981 → 8,152 | 3,731 → 4,940 | 44 | 236.8 mm |

All nine root meshes per tree contribute to the sections, including their side branches. Spur root 6 turns almost entirely inside the collar, with one outer column of its 698 total. The union compares the lowest wood in each vertical column with the highest terrain or fill. It cannot exclude pockets between samples or behind an overhang.

The [foot check](../../out/scratch/vegetation-r11/foot.txt) found support at 1,821 origins. The west seat is 4.954 mm below the terrain surface with zero exposed axial ends in 2,592 rays. At seven times from 0 to 3.69 s the [view 7 rays](../../out/scratch/vegetation-r11/spur.txt) hit the olive 3,451–3,725 times per 33,969 samples. The glint, island window and silhouette stayed clear.

### Review

The partial build took 135.386 s for 44,538,230 unique triangles and 1,415,187 placements. The 42 lenses took 23.099 s in clay and 48.662 s in colour on the A40. Seat 3 and 10 show the earthen edge from below. The new fold in rake 2 runs past the stone before dividing. The steep bed hides much of the uphill branching in clasp 7. Several chips are angular in close views and the small shoulder at clasp 8 is still round in shade. In break 3–5 the remaining rolled bark on the right is conspicuously scalloped in direct sun. The taller hillside fault sits in deeper shade, with the grain clearest in break 9. The wide views show warm reflected light and olive shadows over the rock against the cooler water as in 7. This partial build omits the rest of the city.
