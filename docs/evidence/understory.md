# Understory • round 1

[Source](../../src/world/understory.cpp) · [Inventory](../../out/scratch/understory-r1/labels.tsv) · [Camera table](../../out/scratch/understory-r1/views.tsv) · [Planting survey](../../out/scratch/understory-r1/survey.txt)

## Planting and clearances

At the ends of five vineyard rows, nested fans of leek leaves occupy narrow watering beds. Some plants have bolted and started to shed seed. The 48 row guides from terrain carry 2,591 low vines, including intact runs, small gaps and variable spacing. A stake supports the waist of each stock. The branches spread from a thickened head with pruning cuts and 27,727 new shoots coming off individual eyes. Those eyes also bear 7,221 bunches with small connecting stems, blue and purple skins, and a dried scar at the end of each berry. The canopy has toothed, folded leaves with branching veins. It follows the summer of the trained vines supplied by houses. The passage down each terrace remains open.

The survey includes 85 new bowls on `planter` anchors. Each vessel has a ring foot of at most 249 mm diameter, two returned handles, a turned lip and a load of soil. On the potters’ stair the two front pairs combine a new handled pot of sage with flowering caper falling from an existing `pot` anchor. The caper starts at the soil level in that vessel. Silver-leaved everlastings share these two pots. Along the base of the wall the plants root within the outer 16 mm of the steps at eighteen seams between Z 12.25 and 18.54. The central steps, wash posts, shop and house thresholds and the landing for the donkey are left free. People have their own space at Z 24.58.

Mastic bushes, dry oats and everlasting flowers follow patches of exposed ground and rock. Coarse outer stems shelter the smaller leaves. Each grass clump includes spent seed heads at different heights, curled blades and the swollen joints where the next leaves start. Small flowering plants share the trampled margins of the farm road. The goats and their own fodder occupy the short bank north of its centreline. The planting excludes Z offsets −4.6 to +1.6 m at X −229…−217, with an additional radius allowance. Above the gate a warmer band of straw follows the broken shelves below the framing olive.

Candidate sites use an 8 m grid of roots, standing places, path samples and potentially overhanging rock. Margins reserve the street network, walls and housing blocks. A second pass uses the actual footprints at the two shed flanks and the broken banks around the theatre. The vertical probe starts at `ground(x,z)` and tests transformed triangles of the relevant rock and stair placements. In this build 46,150 wild plants take root more than 21 mm above the bare ground on those rock surfaces. The sample roots under the named roadside plants hit bare ground at Y 18.187, 18.402 and 18.378 m. Hand-sited seam plants use the tread directly. This measures contact under the main stem. On broken ledges the outer leaves can run into the slope or neighbouring foliage.

## Reproduction

Build with `ops/remote --noslot 'flock build/build.lock cmake --build build -j10'`. The slotted cache build used the following selection on the development pod.

```sh
ops/remote 'd=build/understory-r1; o=out/scratch/understory-r1; mkdir -p $d $o; POLIS_UNDERSTORY=1 ./build/render --only terrain,walls,acropolis,temple,sculpture,theatre,agora,harbour,ships,galleys,houses,potters,market,vegetation,understory,animals --cache $d/cache.bin --inventory $o/labels.tsv --list-cameras $o/views.tsv 2>$d/build.log'
```

The module uses planting seed `0x434150504152`, 1,903,282 unique triangles and 232,528 placements. The 16-module study built in 44.930 s, with 30,271,209 triangles across 23,832 meshes, 1,552,888 instances and no practical lamps. Cloth, people, effects and some street activity are absent from this selection. The measurements below use preview rendering, seed 42, default denoising, three indirect bounces and a centred 1/60 s shutter. The same cache supplies both passes. Clay uses the morning light and `--clay`. Colour follows the camera table. Exposure adjustments are for inspection only. Static views use time zero.

| Sheets | Source dimensions | Clay spp and EV | Colour spp and EV | Panel width |
| --- | --- | --- | --- | --- |
| vine, soil, shoots, grapes, field, mastic, oats, everlasting, leek | 1056 × 594 | 9, −0.76 | 17, +0.42 | 704 |
| pot, caper, sage, near, joints | 1056 × 594 | 10, +0.17 | 20, +1.26 | 704 |
| context, cities, look, countryside, land, quay, stone | 1216 × 684 | 6, −0.74 | 16, 0 | 768 |
| steps, summit | 896 × 504 | 6, −0.72 | 11, 0 | 672 |
| return | 896 × 504 | 6, −0.72 | 11, 0 | 896 |
| wind | 896 × 504 | 6, −0.72 | 11, 0 | 656 |
| bank | 1024 × 576 | 5, −0.74 | 11, 0 | 960 |

For instance, the first soil panel can be regenerated with the following command. Use the camera names and render parameters below for the other panels. Sheets use `./build/analyze sheet` with two columns, read across and then down. Bank and return use one column. All paths below are relative to [clay](../../out/scratch/understory-r1/clay/) and [colour](../../out/scratch/understory-r1/colour/). Original panels stay under the corresponding pass in `build/understory-r1`. The first explorations under `tests/` predate the revisions.

```sh
ops/remote './build/render --load build/understory-r1/cache.bin --quality preview --w 1056 --spp 9 --bounces 3 --clay --exposure -0.76 --shot understory-soil-face --out build/understory-r1/clay'
```

## Label and camera map

The four named views in each row correspond exactly to panels 1–4 of the given PNG in **both** passes. Each row covers one inventory label and its instance count. The last column identifies a numbered view at 0 s for the wider setting. The separate study views and planting sheets locate small objects which do not resolve individually in those panoramas.

| Label | Count | In-use geometry and contacts | Exact camera names in panel order | Both passes | Setting |
| --- | ---: | --- | --- | --- | --- |
| `understory.vine` | 2,591 | Whole vine, stake behind the cup, exposed roots and crossed tie with a bound waist | understory-vine-face, understory-vine-oblique, understory-vine-join, understory-vine-detail | vine.png 1–4, field.png 1–2 | 7 |
| `understory.soil` | 2,934 | Hand-dug watering basin below vine or leek, retaining lip meeting grade, clods and straw | understory-soil-face, understory-soil-oblique, understory-soil-join, understory-soil-detail | soil.png 1–4, field.png 1–3 | 7 |
| `understory.shoots` | 27,727 | Canopy from spurs, leaf axis, branching veins and tendril | understory-shoots-face, understory-shoots-oblique, understory-shoots-join, understory-shoots-detail | shoots.png 1–4, vine.png 1–2 | 7 |
| `understory.grapes` | 7,221 | Tapered bunches suspended under leaves, stalk to spur and variation in ripeness | understory-grapes-face, understory-grapes-oblique, understory-grapes-join, understory-grapes-detail | grapes.png 1–4, vine.png 1–2 | 7 |
| `understory.leek` | 343 | Leaf fans, shank in damp soil, seed umbel and spent spathe | understory-leek-face, understory-leek-oblique, understory-leek-join, understory-leek-detail | leek.png 1–4, field.png 3 | 7 |
| `understory.pot` | 85 | Planted bowl, wall thickness, foot on coping and handle lugs | understory-pot-face, understory-pot-oblique, understory-pot-join, understory-pot-detail | pot.png 1–4, near.png 1–4 | 4 |
| `understory.sage` | 82 | Stems rising from soil, paired leaves, late flowers and dry calyces | understory-sage-face, understory-sage-oblique, understory-sage-join, understory-sage-detail | sage.png 1–4, near.png 1–4 | 4 |
| `understory.caper` | 4 | Long stems across the coping, rooting in the supplied vessel, buds and protruding stamens | understory-caper-face, understory-caper-oblique, understory-caper-join, understory-caper-detail | caper.png 1–4, near.png 1–3 | 4 |
| `understory.mastic` | 53,124 | Low branching bush with paired leathery leaflets, branched stock at grade and fruit | understory-mastic-face, understory-mastic-oblique, understory-mastic-join, understory-mastic-detail | mastic.png 1–4, land.png 1–3 | 1, 7 |
| `understory.oats` | 116,048 | Nodding panicles, curled leaves, culms rooted on the bank and paired husks | understory-oats-face, understory-oats-oblique, understory-oats-join, understory-oats-detail | oats.png 1–4, look.png 1–3 | 7 |
| `understory.everlasting` | 22,369 | A flowering mat on the verge, foot in soil and bracts enclosing the heads | understory-everlasting-face, understory-everlasting-oblique, understory-everlasting-join, understory-everlasting-detail | everlasting.png 1–4, joints.png 1–4 | 4, 7 |

### Context, both passes

| Sheet | Cameras from panel 1 to 4 | Check |
| --- | --- | --- |
| field.png | understory-rows, understory-path, understory-beds, understory-fields | Ground between stocks, planting path, leek bed and mixed terraces |
| countryside.png | understory-wild, understory-farms, understory-eastern, understory-western | Upland cover, worked valley and two offshore islands |
| land.png | understory-west, understory-east, understory-road, understory-verge | Wall margins, open gates, farm road and the grazing clearance |
| stone.png | understory-spur, understory-crown, understory-north, understory-theatre | Limestone seams and bare stone, approaches and backstage slope |
| quay.png | understory-shore, understory-sheds, understory-landing, 8 | Both sides of boatsheds, stair landing through the bank and twilight skyline |
| near.png | understory-potter, understory-street, understory-wall, understory-court | Planted coping, opposite wall, caper over masonry and household bowl |
| joints.png | understory-crack, understory-sill, understory-verdurous, understory-socket | Tread ends, growth below pots and post supports |
| context.png | understory-study1, 3, 4, understory-study5 | Sea approach, agora and stair, potters’ view and skene against the sea |
| look.png | understory-lookout, understory-lip, understory-study7, 7 | Dry bank, edge detail, preferred framing and original numbered pose |
| cities.png | 1, 2, 5, 6 | Other numbered cameras, including the theatre floor and port |

The preferred study 7 is from (−262,126.5,−166) to (−139,25,68) at 52° vertical. The numbered 7 remains the registered camera. Study 1 and study 5 also use alternate framings, recorded in the camera table. The views of the courtyard, altar and port are context checks. Small plants lie outside some of these frames.

The three panels in `bank.png` use `understory-study7` with the sole override `--pos -262,Y,-166`. Read down with Y set to 123.6, 122.2 and 121.7 m. Lowering the eye gives the sunlit oats more height but hides the wall and loses the framing bough. In the original numbered 7 the nearby olive crosses much of the right side. The preferred study 7 keeps the bough and shows the wall, with a smaller foreground than the reference.

### Time samples, both passes

The following are individual renders using `sampleFilm` with the registered velocities and `--time` at frame number divided by 30. No clip was produced.

| Sheet | Cameras in panel order | Time in seconds |
| --- | --- | --- |
| steps.png | understory-f504, understory-f575, understory-f576, understory-f864 | 16.8, 19.166667, 19.2, 28.8 |
| summit.png | understory-f990, understory-f1080, understory-f1296, understory-f1512 | 33, 36, 43.2, 50.4 |
| return.png | understory-f1764 | 58.8 |

In `wind.png` the two columns are 0.26 and 1.12 seconds. Rows use `understory-vine-face` (panels 1–2), `understory-oats-detail` (3–4), `understory-everlasting-detail` (5–6) and `understory-caper-face` (7–8). The rooted axes have related phases along the breeze with local variation in timing and amplitude. Shoots sway at individual spur sockets and the bunches have a smaller excursion. The planter, vine stock, stake and watering basin stay fixed. A single grass tuft, bush or hanging caper moves as a unit. Individual leaf flutter and collisions between stems are outside this motion model.

## Checks and remaining differences

The first clay and colour studies led to deeper root flares and trunk ridges, a tighter crossed tie, more support below the crops and a longer fall of caper over the wall. In the next studies the radial facets of the soil lip were conspicuous, some roots landed on the amphora display and the hill planting fell below the sunset frame. The submitted sheets use an irregular smooth grid for the basin, smaller angular clods, lower exposed roots, additional caper branches, tread-only sampling at the stair edge and broader runs of sunlit straw on the hillside. The [joints](../../out/scratch/understory-r1/colour/joints.png) show plants between the flag ends and the wall. In [soil](../../out/scratch/understory-r1/colour/soil.png) a tonal seam remains between recently turned soil and the terrace. Bark ridges are conspicuously regular at close range. Leaves overlap within the canopy, so the attachment of individual bunches reads best from the side in panel 3 of grapes.

The [native potters’ view](../../out/scratch/understory-r1/street.png) shows the sail through the posts with greenery framing both sides. At 504 and 575 the path to the pack animal stays clear. Recheck the shadows and the sail with laundry, people and moving effects. The [native sunset study](../../out/scratch/understory-r1/lookout.png) shows the amber stems below the gate, bare patches and the more distant vineyard. At this distance individual glumes are small and the wall and theatre subtend less of the frame than in reference 7. The flowers and through-light of the reference stair are brighter. The [measurements](../../out/scratch/understory-r1/stats.txt) include source and rendered luma on a 0–255 scale. The mean in shot 4 was 84.80 against a target of 119.07 and the median was 63 against 117. The preferred sunset study was closer at 103.60 against 112.00, median 102 against 104.

[Frame timings](../../out/scratch/understory-r1/timing.txt), [motion timings](../../out/scratch/understory-r1/motion.txt) and [bank tests](../../out/scratch/understory-r1/bank.txt) include PNG output on the shared RTX A4500. Ignore the `-first` directories for current timing. At the settings above the vine face took 0.634 s in clay and 1.532 s in colour. Shot 4 took 0.846 and 2.342 s. The preferred sunset study took 1.159 and 7.979 s. Colour frames 504 and 575 took 1.250 and 1.364 s. Slot sharing varied during these tests. Cache loading, timber preparation and encoding a film are outside those times. The three shared CTest suites passed on the remote build.

# Understory • round 2

[Generator](../../src/world/understory.cpp) · [First assembly survey](../../out/scratch/understory-r2/survey.txt) · [Clay sheets](../../out/scratch/understory-r2/clay/) · [Colour sheets](../../out/scratch/understory-r2/colour/)

## Growing points and cultivation

The 48 guides now carry 2,579 supported stocks. Low basins have an interrupted rim, a spill downhill, uneven clods and straw and occasional grass at their edge. Five continuous beds follow the ground across each of the three leek drills. The shanks emerge from ridges separated by shallow channels. Alternating height, occasional losses and seed umbels break the parallel lines. In `beds.png` the upper panels show the open paths between vines. The lower pair follows the first leek bed along the wall.

A twisting foot, buttressed collar and widening forks feed the vine spurs. The cane and the fruiting stalk start inside the wood of the same eye, each with its own pivot. Leaves have asymmetric lobes, folds, teeth and branching ribs. The tendril starts at a swollen joint, forks and coils. The weight of each finger of fruit bends a lateral off the main stalk. Its smaller stems end inside the individual berries. The first trial showed a smooth, uniform skin and sharp facets near the foot of the vine. The next pass gave the skin a slant, shallow dimples and areas of bloom. After checking the side light, I staggered the rings around the fruit and reduced the local contrast of the bloom.

The woody roots of mastic, sage and everlasting now vary in section around their collars. Sage bears irregularly spaced two-lipped flowers. The yellow everlasting has three overlapping tiers of 7, 6 and 5 scales, opening to expose small florets. Each group of wild oats has a sheathed heel, jointed culms, drooping branches, parted husks and fine, sometimes broken awns. The stems in the first pot on the right of the street grow out of potting earth at Y 21.445 m. The caper trails from the adjacent maker’s jar at Y 21.283 m, beside the fixed drying post.

## Reading the sheets

Read across, then down. The exact four camera names in each row of **Label and camera map** above apply again to the same stem in both round 2 directories. For example, `understory.vine` occupies panels 1–4 of `vine.png`, shot with `understory-vine-face`, `understory-vine-oblique`, `understory-vine-join` and `understory-vine-detail`. The revised counts and additional contact views follow. All extra camera names below have the prefix `understory-` except numbered views.

| Label | Placements | Matched sheets and panels |
| --- | ---: | --- |
| understory.soil | 2,584 | soil 1–4, beds 1–4, parts 3 |
| understory.vine | 2,579 | vine 1–4, stock 1, stem 1, wind 1–8 |
| understory.shoots | 25,568 | shoots 1–4, stem 1–2, wind 1–8 |
| understory.grapes | 6,963 | grapes 1–4, stem 3, wind 1–8 |
| understory.leek | 343 | leek 1–4, beds 3–4, parts 3 |
| understory.oats | 90,008 | oats 1–4, stock 3, parts 2, hill 1–3, wind 9–12 |
| understory.mastic | 38,769 | mastic 1–4, stock 2, hill 1–2 |
| understory.everlasting | 18,576 | everlasting 1–4, stock 4, parts 1, ledge and shore 1–4, wind 17–20 |
| understory.pot | 85 | pot 1–4, town 1–2, sage 1–3 |
| understory.sage | 82 | sage 1–4, stem 4, town 1 |
| understory.caper | 4 | caper 1–4, parts 4, wind 13–16 |

| Sheet | Camera suffixes or numbered views in panel order |
| --- | --- |
| beds.png | rows, path, beds, drill |
| stock.png | vine-heel, mastic-stock, oats-stock, everlasting-stock |
| stem.png | spur-join, node, shoulder, sage-spike |
| parts.png | everlasting-disk, oats-awn, cut, caper-runner |
| ledge.png | shale, shale-join, cliff, cliff-join |
| shore.png | coast, coast-join, island, island-join |
| town.png | 4, court, theatre, 3 |
| hill.png | dry, glint, 7, 1 |

## Terrain and visibility

The survey starts at the exact bare ground, then tests a vertical line against placed rock triangles. A plant rooted on stone follows part of the local grade. Tall shrubs need a broader, flatter seat than flowering plants. The survey rejected 13,703 sites by slope and another 42,796 by excessive lift or an unstable lip. Of the wild sites, 9,239 had stone more than 21 mm above grade. In the summit box this was 590 of 2,650, on the flanking coasts 2,344 of 38,362, on the islands 360 of 8,698 and elsewhere 5,945 of 89,628. The paired ledge and shore views follow single plants to their seat. The seat elevations over bare grade were 509, 264, 260 and 313 mm in that order.

The [hill test](../../out/scratch/understory-r2/spur.txt) found no olive hits over the glint or island at seven wind samples. The [theatre sightline](../../out/scratch/understory-r2/sight.txt) returned 9,747 of 9,747 rays with a maximum registration error of 0.173 px. The [court check](../../out/scratch/understory-r2/acropolis.txt) found all 1,200 tread samples within 14 mm and no obstruction in 3,024 rays over 144 frames. These checks used the first complete assembly. The subsequent changes affect berry surfaces and four inspection cameras.

## R2 capture and motion

[Final inventory](../../out/scratch/understory-r2/review-labels.tsv) · [Final cameras](../../out/scratch/understory-r2/review-views.tsv) · [Final survey](../../out/scratch/understory-r2/review-survey.txt)

Use the round 1 build command, then freeze the current assembly. The following commands reproduce the grape detail in each pass.

```sh
ops/remote --noslot 'd=build/understory-r2; mkdir -p $d; cp build/render $d/final; POLIS_UNDERSTORY=1 $d/final --cache $d/review.bin --inventory $d/labels.tsv --list-cameras $d/views.tsv'
ops/remote 'd=build/understory-r2; $d/final --load $d/review.bin --shot understory-grapes-detail --w 752 --spp 7 --bounces 3 --clay --exposure -0.43 --out $d/check-clay.png'
ops/remote 'd=build/understory-r2; $d/final --load $d/review.bin --shot understory-grapes-detail --w 752 --spp 13 --bounces 3 --exposure 0.42 --out $d/check-colour.png'
```

The complete assemblies took 111.363 and 108.919 s to build on dev. Each held 61,843,996 triangles in 33,164 meshes, 2,025,587 placements and 84 lamps. Understory accounts for 2,489,462 unique triangles and 185,561 placements. The first assembly uses `build/understory-r2/revised` and `cache.bin`. The last uses `final` and `review.bin`. Default seed 42, 1/60 s shutter and denoising apply to both passes. The numbered cameras retain the lighting recorded in the table. The other close views use light 1 except for dry and glint, which use 7. Panels use `analyze sheet`, two columns at 386 px wide unless noted.

| Capture | Cache | Dimensions | Bounces | Clay spp, EV | Colour spp, EV |
| --- | --- | --- | --- | --- | --- |
| grapes, stem, shore, shoots, vine, soil, beds | review.bin | 752 × 423 | 3 | 7, −0.43 | 13, +0.42 |
| other fixed sheets | cache.bin | 752 × 423 | 3 | 7, −0.69 | 13, +0.14 |
| wind, four columns at 344 px | cache.bin | 640 × 360 | 2 | 7, −0.69 | 11, +0.14 |
| proof, four columns at 288 px | early three-module trial | 544 × 306 | 2 | 5, −0.55 | 8, +0.13 |

The fixed-camera [clay wind](../../out/scratch/understory-r2/clay/wind.png) and [colour wind](../../out/scratch/understory-r2/colour/wind.png) have columns at 0, 0.58, 1.16 and 1.74 seconds. Rows follow vine-face, shoots-wind, oats-awn, caper-runner and everlasting-disk. The sampled shoot turns about its spur at 0.334 Hz with a 0.107 rad amplitude. The hanging caper pivots at the soil at 0.673 Hz with a 0.094 rad amplitude. The post, tie and coping remain fixed. The seed heads cross the frame against the stationary bank and the low flowers nod on the slope. A shoot, tuft or whole caper moves as a unit. Their leaves can overlap. No per-leaf flutter or collision response was added.

The historical `proof.png` sheets used only terrain, potters and understory. Their rows show vine-face, vine-join, soil-oblique, soil-detail / rows, beds, drill, cut / grapes-face, grapes-detail, axil, shoulder / shoots-join, node, shoots-detail, shoots-wind / mastic-join, mastic-detail, everlasting-face, everlasting-detail / oats-join, oats-detail, sage-join, sage-detail. The `water.png` scouting views used the old [camera table](../../out/scratch/understory-r2/views.tsv) in shore order, with eye overrides (−600.29,14.04,173.39), (−600.21,13.59,173.39), (−692.76,34.98,1635.34), (−692.68,34.15,1635.45). The clay-only edge scout put the third eye behind the shelf. Its other views informed the revised coastal placements.

The final [hill](../../out/scratch/understory-r2/review-spur.txt), [theatre](../../out/scratch/understory-r2/review-sight.txt) and [court](../../out/scratch/understory-r2/review-acropolis.txt) reports matched the first complete assembly byte for byte. The [grape detail](../../out/scratch/understory-r2/colour/grapes.png) took 0.263 s in clay and 0.596 s in colour, the vine face 0.262 and 0.606 s. On the first assembly shot 4 took 0.300 and 0.580 s, shot 7 took 0.571 and 1.323 s. These shared A4500 times include PNG output. The first timing logs are `clay.log`, `colour.log`, `wind-clay.txt` and `wind-colour.txt`. The later `review-clay.log` and `review-colour.log` supersede the seven groups redrawn above.

The [street](../../out/scratch/understory-r2/colour/town.png) retains the sail, animal, two sightlines past the posts and low plants at the walls. Like the assembled animatic, it has a deeper shadow at left than reference 4. The [high framing](../../out/scratch/understory-r2/colour/hill.png) uses the current registered eye at (−235.77,105.6,−160.19). Runs of straw alternate with open seams, with individual heads resolving mainly in panels 1–2. The shelf reads stonier and less golden than reference 7. The roots in the coast views are deep in shade and read more clearly in [clay](../../out/scratch/understory-r2/clay/shore.png). The rock survey measures the central stem. Side branches and blades can enter the neighbouring rock or other leaves.
