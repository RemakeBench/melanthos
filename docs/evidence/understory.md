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
