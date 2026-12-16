# Round ships and the fish quay • first inspection

The [builder](../../src/world/ships.cpp) places **15 vessels**. Four cross the bay or the outer roads. Three round merchantmen unload or lie along the quay. Five fishing boats have lowered yards. Three open tenders have their sweeps on the thwarts. For the long oared vessels see the separate galley inspection.

The [inventory](../../out/scratch/ships-r1/labels.tsv) and [camera table](../../out/scratch/ships-r1/views.tsv) cover `--only terrain,harbour,ships`. This assembly includes the actual water, pier, landing, steps, posts, slipways and awnings. It omits the town, crew, galleys and practical lighting. The [dry inventory](../../out/scratch/ships-r1/ships.tsv) uses `--only ships`. It measures 64 compiled meshes, 1,750,578 unique triangles and 665 placements, including the shared props.

## What bears the load

- Each round ship has fifteen planked runs on either side. Curved frame timbers bear on floors crossing the keel. The shaped lower strakes turn up into the ends. Look for recessed seams, treenails set into the frames, the second rubbing rail, strapped laps at the cap rail, the returning stem and the pale stone eye. Dark pitch gives way to a scuffed red or blue band between light borders. The exact patterns are design choices. The [period notes](../PERIOD.md) discuss the bow eye.
- At the berth a break in the upper planking admits a slatted gangway. Its stringers rest on the deck at Y 1.38 m and on a tapered shoe at the edge of the pier at Y 1.50 m. The landing fits the X 122.7–125.5 m reservation. The ship rocks about an axis through the shipboard bearing. Its shore lines run from the two highest turns at X 133 and 112.65 m to cross-headed bitts. The shore ends and plank remain stationary. The small movement of the after and forward turns is taken inside the diameter of the line. The exposed bights have three wound strands.
- At sea, twin quarter oars turn in projecting bearings. At the cargo berth just the nearer one remains shipped. The long stocks have leaf blades, pins, an inboard tiller and seizing around the pivot. A covered hatch between transverse beams carries rows of plugged jars in reedwork. Ropes across the bales run to eyes in the lateral chocks. The smaller craft have a bank of thwarts, paired sweeps, a basket or jar and a corked net over the cap rail.
- The mast steps into the keelson. A pair of sloping knees braces its partners above deck. Shrouds terminate at blocks and belaying points. Lifts reach the spar from the head, and a parrel holds the scarfed poles against the mast. The travelling sail has eighteen curved long cloths with seams, ochre edging, brail rings and lower cringles running to the sheet tackle. At berth the wet bundle hangs in unequal bays between gaskets. The camera on the quay sees the tied ends against the sky.

## Panel map

Each row below gives an exact inventory label, sheet, row and camera stem. Across each row read the columns **face, oblique, join, detail**, in that order. Append `-face`, `-oblique`, `-join`, `-detail` to the stem for the four exact camera names. Rows start at 1. Clay and colour have matching panels.

| Label | Sheet / row | Camera stem | Construction or use | Numbered context |
| --- | --- | --- | --- | --- |
| `ships.inbound` | Trade 1 | `ships-inbound` | Leading round ship, high yard and open deck | 1, 7 |
| `ships.stair` | Trade 2 | `ships-stair` | Slow coastwise ship visible down the potters’ way | 4, 5 |
| `ships.roads` | Trade 3 | `ships-roads` | Smaller offshore vessel and blue rubbing band | 5, 7 |
| `ships.offing` | Trade 4 | `ships-offing` | Larger offshore vessel with a squarer yard | 4, 5, 7 |
| `ships.berth` | Berth 1 | `ships-berth` | Loading opening and high, returning stern | 6 |
| `ships.west` | Berth 2 | `ships-west` | Blue merchant alongside west quay | 1, 8 |
| `ships.east` | Berth 3 | `ships-east` | Smaller eastern trader with lowered yard | 1, 4 |
| `ships.plank` | Berth 4 | `ships-plank` | Deck bearing, rungs, stringers and shore shoe | 6 |
| `ships.left` | Boats 1 | `ships-left` | Larger fishing boat at the left of the evening frame | 8 |
| `ships.right` | Boats 2 | `ships-right` | Lower yard, blue livery, mooring point on return arm | 8 |
| `ships.fishing` | Boats 3 | `ships-fishing` | Tall mast stepped through a central thwart | 1, 8 |
| `ships.work` | Boats 4 | `ships-work` | Tender moored off the water steps | 1, 8 |
| `ships.freight` | Deck 1 | `ships-freight` | Pointed jar carried by a reed stand inside the battens | 6 |
| `ships.baskets` | Deck 2 | `ships-baskets` | Flat woven foot on a thwart, turned handles | 6, 8 |
| `ships.crates` | Deck 3 | `ships-crates` | Empty braced crate, runners and rope grip | 1, 6 |
| `ships.bales` | Deck 4 | `ships-bales` | Lashed stack, corner stitches and cross binding | 6 |
| `ships.furl` | Rig 1 | `ships-furl` | Gathered flax, tucked ends, parrel, ties | 6, 8 |
| `ships.canvas` | Rig 2 | `ships-canvas` | Set square sail, brails, seams and clew tackle | 1, 4, 5, 7 |
| `ships.net` | Rig 4 | `ships-net` | Weighted mesh over the gunwale, floats on its head | 8 |
| `ships.hawsers` | Ties 1 | `ships-hawsers` | Lead from three turns ashore to seized end on board | 6, 8 |
| `ships.rudders` | Ties 2 | `ships-rudders` | Quarter oar, pin, lashings and tiller | 1, 6 |
| `ships.coils` | Ties 3 | `ships-coils` | Belayed fall hanging from the crosspiece | 6, 8 |

| Sheet | Clay | Colour | Additional readings |
| --- | --- | --- | --- |
| Trade | [Clay](../../out/scratch/ships-r1/clay/trade.png) | [Colour](../../out/scratch/ships-r1/colour/trade.png) | The four active vessels. Check differences of yard rake and cut. |
| Berth | [Clay](../../out/scratch/ships-r1/clay/berth.png) | [Colour](../../out/scratch/ships-r1/colour/berth.png) | Vessels alongside, then both ends of the gangway. |
| Boats | [Clay](../../out/scratch/ships-r1/clay/boats.png) | [Colour](../../out/scratch/ships-r1/colour/boats.png) | The two dusk boats, then quay X −70 and −11.24. |
| Quay | [Clay](../../out/scratch/ships-r1/clay/quay.png) | [Colour](../../out/scratch/ships-r1/colour/quay.png) | Two pairs per row. Read `ships-quay11` through `ships-quay14`, each with `-face` then `-join`. The other fishing boats are at X 19.61 and 127.92, tenders at 46.38 and 100.77. |
| Deck | [Clay](../../out/scratch/ships-r1/clay/deck.png) | [Colour](../../out/scratch/ships-r1/colour/deck.png) | The same kit supplies the quay and vessel cargo. |
| Rig | [Clay](../../out/scratch/ships-r1/clay/rig.png) | [Colour](../../out/scratch/ships-r1/colour/rig.png) | Row 3, `ships-tackle`, shows `ships.berth` shrouds, masthead and sheave bearings. |
| Ties | [Clay](../../out/scratch/ships-r1/clay/ties.png) | [Colour](../../out/scratch/ships-r1/colour/ties.png) | Row 4, `ships-fleet`, surveys the assembled basin from two sides, then shows both evening boats and the landing from the pier. |
| Dry | [Clay](../../out/scratch/ships-r1/clay/dry.png) | [Colour](../../out/scratch/ships-r1/colour/dry.png) | `ships-below` shows the keel, afterpost and rudder with the ocean omitted. `ships-hold` looks through the ribs and beams to the mast heel. Both rows inspect `ships.berth`. |
| Numbered | [Clay](../../out/scratch/ships-r1/clay/context.png) | [Colour](../../out/scratch/ships-r1/colour/context.png) | Read 1 and 4, 5 and 6, 7 and 8. Compare the [sea references](../../refs/sea.md) and the numbered cameras in the TSV. |

## Motion and timing

The moving deck, rig and cargo share one clock. The ship at sea rolls through ±0.021 radians at 0.157 Hz, with heave of ±46 mm at full scale. The open canvas adds a 0.0034 radian pitch about the yard. A first-order combination of the two rotations approximates this movement. The roughly 35 mm of motion at the foot stays inside the cringles. The cloth keeps its cut and its belly over the shot. At the berth the roll is ±0.0057 radians. The other moored merchantmen roll ±0.008 radians and the smaller boats ±0.015, with rates and phases staggered by position.

A `crew-inbound` anchor marks each of three standing places per travelling merchant. Two `person` anchors mark the unloading deck. Each anchor carries the same motion as its deck with the pivot and axis already transformed to world space. Start with the rest pose and apply the carrier once. The other boats do not supply crew anchors.

Each travelling ship publishes one wake starting at the aftermost crossing of the keel stock with still water. Advance the initial origin by velocity and absolute shutter time. The [survey log](../../out/scratch/ships-r1/clearance.txt) prints these in launch order. Coordinates are world X and Z in metres with Y zero. Speeds are m/s.

| Ship | Centre at 0 s | Velocity | Stern at 0 s | Beam | Trail length |
| --- | --- | --- | --- | --- | --- |
| Inbound | −32, 350 | +0.45, −1.43 | −34.8034, 358.909 | 5.76 | 49 |
| Stair | 102, 218.2 | −0.036, −0.204 | 103.428, 226.293 | 5.0688 | 2.54 |
| Roads | −82, 614 | +0.18, −1.05 | −83.4044, 622.192 | 5.1264 | 36.2208 |
| Offing | 120, 576 | −0.42, −1.23 | 123.139, 585.192 | 5.9904 | 44.1908 |

These are stills at selected film times. Read each pair of panels left to right, top to bottom. Each `ships-film-N` uses `sampleFilm(N)` with `--time` set separately to N / 30 seconds. The named close views in the last row stay fixed in world space while time advances.

| Sheet | Clay | Colour | Frame numbers in reading order |
| --- | --- | --- | --- |
| Dawn | [Clay](../../out/scratch/ships-r1/clay/dawn.png) | [Colour](../../out/scratch/ships-r1/colour/dawn.png) | 0, 115, 215, 216, 244, 287. Check the moving wake and both sides of the cut. |
| Street | [Clay](../../out/scratch/ships-r1/clay/street.png) | [Colour](../../out/scratch/ships-r1/colour/street.png) | 360, 431, 504, 575, 864, 990. Check the trade sails against the water beyond the road and slope. |
| Dusk | [Clay](../../out/scratch/ships-r1/clay/dusk.png) | [Colour](../../out/scratch/ships-r1/colour/dusk.png) | 1296, 1583, 1584, 1618, 1655, 1656, 1764, 1799. Check the basin and both framing boats as the light falls. |
| Attachments | [Clay](../../out/scratch/ships-r1/clay/attachment.png) | [Colour](../../out/scratch/ships-r1/colour/attachment.png) | Rows 115, 244, 1799. Columns `ships-hawsers-detail`, `ships-plank-join`, `ships-net-join`, `ships-furl-detail`. |

## Clearance

`POLIS_SHIPS_AUDIT=1` enables the survey in the builder. It bounds the hull, steering gear, spars, lines aboard, furled bundles and open sails by taking the two extremes of rotation and padding the result by 8 mm for the arc. At 30 Hz from 0 to 60 s inclusive it compares the translated bounds with one another and with the reserved sweep of the long oared ship. It also tests the numbered camera eyes at time zero and film camera eyes at each of the 1,800 frames. Minimum distances measured in this assembly follow.

| Comparison | Smallest gap in metres | Vessel |
| --- | --- | --- |
| Full vessel to full vessel | 5.787 | Left to right fishing boats |
| Galley sweep X −115…12, Z 195…225 | 23.875 | Left |
| Pier X 112…141, Z 164…170 | 2.124 | Berth |
| Landing steps extending to Z 154 | 1.910 | Workboat at X −11.24 |
| Quay face at Z 150 | 1.874 | Fishing boat at X 19.61 |
| East arm | 3.453 | Stair |
| Bottom of low envelope to seabed | 1.359 | Berth |
| Camera eye to full vessel | 5.901 | Berth |

For the quay, pier and steps the survey uses the bounds of vertices below 5.23 m. The east arm value is a perpendicular distance to its nominal inside face for the three closest craft. The stair vessel is moving away from this face. Depth uses a 10 × 14 grid across the whole low envelope, sampled every second for travellers. The survey excludes cargo inside the hull outline, the shore lines and the gangway that intentionally bear on both structures. These are clearance estimates against known reservations. Roof corners, individual awning poles, ropes and nearby people still require a visual check in the populated assembly.

## Changes and remaining checks

- The mast heel had little bearing surface in the first inspection. Look for the new shouldered mast step and paired fastenings in Dry. For the bow eye, yard attachment, sheet tackle and steering gear on the travelling vessels, [short shutter clay](../../out/scratch/ships-r1/clay/short.png) and [short shutter colour](../../out/scratch/ships-r1/colour/short.png) freeze the motion. Read `ships-inbound-detail`, `ships-canvas-join`, `ships-canvas-detail` and `ships-stair-join`, left to right.
- [Earlier footboards](../../out/scratch/ships-r1/bilge.png) caught the sea plane between the thwarts. The Boats detail column now shows a continuous planked sole cut to the inner shell, sitting above the water on paired stringers. The closed holds still enclose part of the sea volume. For the otherwise hidden construction use the dry views. Under the closed deck the colour pass amplifies blue haze and noise at the high inspection exposure. The clay pass makes the framing easier to see.
- [Before and after](../../out/scratch/ships-r1/bow-test.png) show the forward seizing that stood above the sag of the hawser. The six turns now follow the position and tangent of the curved line on all 22 leads. See [clay](../../out/scratch/ships-r1/bow-clay.png) and [colour](../../out/scratch/ships-r1/bow-colour.png) at `--shot 6 --pos 115,2.8,172.1 --target 113.12,2.26,173.48 --vfov 18.5 --w 1280 --spp 14`.
- At the pier the second sail used to rise through the near stern curl. Moving the stair ship from Z 200 to 218.2 and slowing its approach preserved its place down the road and cleared the curl. The moored vessel turned slightly. The gaskets now differ in spacing, tail length and wrap, with deeper and shallower bays. In the additional [midway clay](../../out/scratch/ships-r1/midway-clay.png) and [midway colour](../../out/scratch/ships-r1/midway-colour.png) views the quay extends farther to camera right. Both use `--shot 6 --pos 138,3.17,168.9 --target 113,1.84,175.6 --vfov 40.5 --w 1920 --spp 14`. The supplementary bow and midway views use −0.85 EV in clay and 0 EV in colour.
- Watch the high tip of the yard at frame 287 where it meets the upper border in this camera pass. At 504 and 575 the nearer and farther travelling sails almost line up down the street. Recheck the small gap with buildings in place.
- The [paired daylight test](../../out/scratch/ships-r1/transmission.png) uses the two-sided physical cloth. The first row is the earlier rig with only the lower corner sunlit. The second has a yard angle of 0.747 radians, a shallower belly and subtler seam folds. Morning light now crosses the weathered fabric in view 1. The reverse faces remain very dark in views 4 and 5. The two surfaces of the cloth may shadow each other on transmitted paths. The angle change improves the front view but does not settle that lighting question.
- To test transmission against the same earlier geometry use `--load build/ships-r1/transmit-a.bin --shot 1,ships-canvas-face --w 1440 --spp 8` on the pod before and after the shader change. The two columns show the numbered view and a close view of the inbound sail. The bottom row used the same options with the revised rig in `build/ships-r1/scene.bin`, before the final footboard and seizing corrections. For a reverse view of that earlier stair sail use `--load build/ships-r1/transmit-a.bin --shot 4 --pos 102,10,173 --target 102,8,200 --vfov 30`.

## Reproduction

The gallery uses a geometry seed of `0x596f8cb3`, renderer seed 42, two indirect bounces, denoising and a centred 1/60 s shutter. Gallery time is zero. Lighting follows the camera in the TSV. The working files remain on the development pod. Each example below is the renderer portion of a slotted `ops/remote` command.

```sh
POLIS_SHIPS_AUDIT=1 ./build/render --only ships --inventory out/scratch/ships-r1/ships.tsv --cache build/ships-r1/dry.bin 2>&1 | tee out/scratch/ships-r1/clearance.txt
./build/render --only terrain,harbour,ships --inventory out/scratch/ships-r1/labels.tsv --list-cameras out/scratch/ships-r1/views.tsv --cache build/ships-r1/scene.bin
./build/render --load build/ships-r1/scene.bin --shot ships-berth-face,ships-berth-oblique,ships-berth-join,ships-berth-detail --w 1280 --clay --spp 8 --exposure -.68 --out build/ships-r1/clay
./build/render --load build/ships-r1/scene.bin --shot ships-film-244 --time 8.13333333 --w 1152 --spp 9 --out build/ships-r1/colour/f244
```

| Panels | Native size | Clay spp / EV | Colour spp / EV | Columns × cell width in pixels |
| --- | --- | --- | --- | --- |
| Trade through Ties | 1280 × 720 | 8 / −0.68 | 12 / 0 | 4 × 548 |
| Numbered | 1280 × 720 | 8 / −0.68 | 12 / 0 | 2 × 860 |
| Dry below | 1280 × 720 | 10 / +0.35 | 14 / +0.7 | 4 × 548 |
| Dry hold | 1280 × 720 | 12 / +4.6 | 14 / +9.8 | 4 × 548 |
| Dawn, Street and Dusk | 1152 × 648 | 6 / −0.68 | 9 / 0 | 2 × 708 |
| Attachments | 1152 × 648 | 6 / −0.68 | 9 / 0 | 4 × 490 |
| Short shutter 1/4,000 s | 1440 × 810 | 14 / −0.68 | 14 / 0 | 2 × 784 |

`./build/analyze sheet` combines native PNGs in panel order. Look in `build/ships-r1/<pass>/shot<camera>.png` for stills or `build/ships-r1/<pass>/f<N>/shot<camera>.png` for timed images. The numbered cameras and film samples are frozen in this cache. The integrated film may use revised poses.

# Second inspection • vessels in service

The second assembly includes the crew, shoreline and boats together. The village, monuments, galleys and practical lamps are absent. Refer to the full assembly for those contacts, distant landmarks and the final light. Use the second [inventory](../../out/scratch/ships-r2/labels.tsv), [camera table](../../out/scratch/ships-r2/views.tsv) and [ship labels](../../out/scratch/ships-r2/ships.tsv) with the pictures below. Earlier sheets above document construction changes and show the hidden framing.

## Second inspection panel index

The two passes share the same order and cameras. Each table entry lists the rows from top to bottom. For example, `inbound` means the inventory label `ships.inbound` and the camera stem `ships-inbound`. Parentheses identify an extra camera stem for a label. Across each row the four suffixes remain **-face, -oblique, -join, -detail**. The extra survey angles are listed separately.

| Subjects by row | Clay | Colour | Inspect |
| --- | --- | --- | --- |
| `inbound`, `stair`, `roads`, `offing` | [Trade](../../out/scratch/ships-r2/clay/trade.png) | [Trade](../../out/scratch/ships-r2/colour/trade.png) | Quarter oars, after deck, bow eye and rubbed borders |
| `berth`, `west`, `east`, `berth` (wear) | [Berth](../../out/scratch/ships-r2/clay/berth.png) | [Berth](../../out/scratch/ships-r2/colour/berth.png) | Stern curl, return of strakes into post, marks at water level, entry cut into rail |
| `left`, `right`, `fishing`, `work` | [Boats](../../out/scratch/ships-r2/clay/boats.png) | [Boats](../../out/scratch/ships-r2/colour/boats.png) | Yards, moorings, footboards and seats |
| `hawsers`, `coils`, `rudders`, `rudders` (steer) | [Ties](../../out/scratch/ships-r2/clay/ties.png) | [Ties](../../out/scratch/ships-r2/colour/ties.png) | Both ends of the leads, hanging fall, pin and bearing in port, helmsman at sea |
| `furl`, `berth` (tackle), `net`, `canvas` | [Rig](../../out/scratch/ships-r2/clay/rig.png) | [Rig](../../out/scratch/ships-r2/colour/rig.png) | Lashings, parrel, blocks, weighted edge of net, clew |
| `crates`, `crates` (case), `bales`, `freight` | [Cases](../../out/scratch/ships-r2/clay/cases.png) | [Cases](../../out/scratch/ships-r2/colour/cases.png) | Open and covered cases, woven roll ends, crossbars, chocks and central jar compartment |
| `freight` (rack), `freight` (ears), `baskets`, `left` with `freight` (tender) | [Cargo](../../out/scratch/ships-r2/clay/cargo.png) | [Cargo](../../out/scratch/ships-r2/colour/cargo.png) | Three jars beside the hold, paired lines threading six handles, tied basket, lone jar |
| `work` (seats), `left` with `hawsers` (lines), `plank`, fleet angles | [Edges](../../out/scratch/ships-r2/clay/edges.png) | [Edges](../../out/scratch/ships-r2/colour/edges.png) | Worn thwart, evening leads, gangway, basin from sea and west, both boats from the mole and landing from the pier |
| `left` with `freight` (hitch) | [Hitch](../../out/scratch/ships-r2/clay/hitch.png) | [Hitch](../../out/scratch/ships-r2/colour/hitch.png) | Bronze deck eyes, two turns and whipped end, profile of the jar on each side |

| Additional views | Clay | Colour | Panel order and camera names |
| --- | --- | --- | --- |
| Quay | [Clay](../../out/scratch/ships-r2/clay/quay.png) | [Colour](../../out/scratch/ships-r2/colour/quay.png) | Pairs of `-face` and `-join` for `ships-quay11` to `ships-quay14`. Fishing, work, work, fishing at the same four X coordinates as in the first inspection. |
| Holds | [Clay](../../out/scratch/ships-r2/clay/holds.png) | [Colour](../../out/scratch/ships-r2/colour/holds.png) | Rows 1–2 use `ships-manifest-`, 3–4 use `ships-quarter-`. Suffixes in each pair of rows are inbound, stair, roads, offing, berth, west, east, then quay or port respectively. |
| Numbered cameras | [Clay](../../out/scratch/ships-r2/clay/numbered.png) | [Colour](../../out/scratch/ships-r2/colour/numbered.png) | 1 and 4, 5 and 6, 7 and 8. The numbered contexts in the first inspection apply to the same vessels here. |
| Landing and dusk | [Clay](../../out/scratch/ships-r2/frames-clay.png) | [Colour](../../out/scratch/ships-r2/frames-colour.png) | 6 over 8, larger views for the rail in shadow and the position of the mast and yards against the horizon. |
| Helmsmen | [Clay](../../out/scratch/ships-r2/clay/helms.png) | [Colour](../../out/scratch/ships-r2/colour/helms.png) | `ships-hold0-`, `ships-hold1-`, `ships-hold2-` at 0, 1.59236 and 4.77707 s, with suffixes inbound, stair, roads and offing in each row. |
| Film cameras | [Clay](../../out/scratch/ships-r2/clay/film.png) | [Colour](../../out/scratch/ships-r2/colour/film.png) | `ships-film-N` at N / 30 seconds. Frames 0, 215, 216, 287, 1584, 1655, 1656, 1799. |
| Contact while rolling | [Clay](../../out/scratch/ships-r2/clay/contact.png) | [Colour](../../out/scratch/ships-r2/colour/contact.png) | Rows 216, 1655, 1799 at the same times as Film. Columns `ships-hitch-join`, `ships-ears-join`, `ships-lines-join`, `ships-furl-detail`. |

## What changed

- Sun and water have worn the border unevenly. Short scars open at pins, run with the grain and break through to a darker layer. Smaller, overlapping deposits trace the waterline and upper splash zone. The leading ship and the vessel at the pier have a separate scatter of shell and lime scars. The painted eyes vary in outline, depth of surround, iris diameter and position. The timber under the rubbing rail at the berth is lighter. The wet marks use the existing wet stone finish, tinted for timber and algae.
- The spare fall passes over the horn five or six times, with each turn displaced along its support. Curved leads now return into the binding, with a short seized end below it. The fishing gear has ties at the ends of the cork line and shorter cords retaining the rolled edge. The oars sit in lashings over the seats. The seats have rubbed and split ends.
- The cases contain six rolls of dyed wool on wooden cores, sometimes under a boarded cover. Two battens and ties to bronze eyes on fore and aft chocks secure each one. The holds carry different counts of cases and rows of freight. The three side jars have a separate timber rack and two cords led through the handles. The lone jars on the smaller craft have a rope collar at the neck and two stays leading down beside the handles, over the shoulder, through bronze eyes and back onto the standing part. The [earlier rack](../../out/scratch/ships-r2/check-colour.png) lost a length of cord into the shoulder. See panel 13 against Cargo rows 1–2. The [last construction trial](../../out/scratch/ships-r2/last-clay.png) led to offsetting the bridle along the normal to the jar wall at each change of slope.
- The left boat at dusk lies at (41.16, 0, 233.19), facing π/2 − 0.34 rad. Its mast is closer to the left edge than in the trial centred at (42, 0, 232.6). A high spar at local Y 6.40 m rises across the sky, and the other boat has a lower spar turned by 0.978 rad. The bitts on the mole are unchanged. Their lines meet different stations aboard the left boat to keep the fair leads open. The moving ships retain all four stern points, courses, speeds and wake inputs from the first inspection.

## Crew and clearances

The four moving ships now publish `crew-rudder`, then `crew-grip`, then the forward and middle `crew-inbound` stations. In local coordinates the feet are at (0.069, 1.38, −6.991) yawed π − 0.07 from the bow. The right palm is at (0.281, 1.38 + 1.29 / scale, −7.451) on a grip with tangent yaw −π/2. Both use the ship motion in world coordinates. This keeps the handle at 1.29 m above the deck irrespective of scale. The two landing crew anchors are unchanged. The [audit](../../out/scratch/ships-r2/clearance.txt) includes the life check, which reports 1.19 × 10⁻⁷ m maximum grip error in this assembly. That measures the target point. Finger placement and wrist shape still require inspection.

The bounds survey uses the same 30 Hz method as the first inspection. The minimum gap between vessels is 5.826 m, to the galley reservation 23.797 m, and to the arm 3.453 m for the coastal merchant. The two evening hulls each keep at least 7.97 m from that face. The minimum bed allowance is 0.973 m under the east merchant. The lowest net at full roll remains 0.153 m above the still sea plane. That comparison excludes individual wave crests.

The audit also samples 96 midpoints along each of the 22 sagging shore lines against every film eye. The minimum lens distance after subtracting the line radius is 3.873 m at post X 133. The minima at the evening boats are 4.717 m left and 4.395 m right. The greatest excursion of a belaying point under its fixed line is 11.12 mm within a rope of radius 25 mm. The survey approximates the loaded span by its centre curve and excludes protruding ends of seizings.

## Visual checks for the next assembly

- In the larger dusk still the left mast falls at about 5% of the width, the bow at 20%. The spar crosses clear sky. At frame 1656 the yard and stem are already visible but the mast lies just outside the left border. By 1799 the mast has come into view. Check this entrance if the final camera path changes.
- The sail beyond the landing clears the returning stern in view 6. The crew and gangway read above the red line, with the lower planks still very dark in the shadow under it. Some of the short chips have hard edges in the low close views. Compare Berth 13–16 with Holds 9–15 for the change under direct sun. The quarter views also show how similar the merchant hulls remain in outline, particularly at the stern.
- In Cargo, Hitch and Contact both ropes remain visible around the lone jar. The short tail and two turns bear above the eye. In the closest clay angle a faint join remains at the turn under the standing line. At the rack the cord runs through the handles and bends around the last shoulder onto the post. The oar retainers in Edges have a little slack over the wood. These are modelled turns moving with their supports. No rope tension or cloth deformation is solved at render time.
- At all three sampled times the fingers remain over the controls. The wrist bends sharply at the grip in each of the four close views. Review the hand shape with the next crew pass. These are selected samples of the motion. The water and wake review belongs with the sea pass.

## Second inspection settings

The cached assembly contains 18,849 meshes, 15,703,553 unique triangles and 480,685 placements. The [dry ship count](../../out/scratch/ships-r2/counts.txt) is 101 meshes, 2,985,000 unique triangles and 635 placements. The increase over round one includes the vessel-specific wear, hanging falls, cargo and extra bindings. Each pass has 196 panels on 16 sheets. Geometry seed, render seed, two indirect bounces and denoising follow the first inspection. The development renderer was copied into `build/ships-r2/render` before further surface work. The cache and native panels remain under `build/ships-r2`. These excerpts omit the slotted remote wrapper.

```sh
POLIS_SHIPS_AUDIT=1 POLIS_LIFE_CONTACTS=1 build/ships-r2/builder --only terrain,harbour,ships,life --inventory out/scratch/ships-r2/labels.tsv --list-cameras out/scratch/ships-r2/views.tsv --cache build/ships-r2/scene.bin
build/ships-r2/render --load build/ships-r2/scene.bin --shot ships-hitch-face,ships-hitch-oblique,ships-hitch-join,ships-hitch-detail --w 1120 --shutter .001 --clay --exposure -.65 --spp 6 --out build/ships-r2/clay
build/ships-r2/render --load build/ships-r2/scene.bin --shot ships-film-1655,ships-hitch-join,ships-ears-join,ships-lines-join,ships-furl-detail --w 1152 --time 55.16666667 --spp 10 --out build/ships-r2/colour/f1655
```

| Panels | Native size | Shutter in seconds | Clay spp / EV | Colour spp / EV | Columns × cell width in pixels |
| --- | --- | --- | --- | --- | --- |
| Trade through Hitch, Quay, Holds | 1120 × 630 | 1/1000 | 6 / −0.65 | 10 / 0 | 4 × 502 |
| Numbered | 1152 × 648 | 1/60 | 6 / −0.65 | 10 / 0 | 2 × 764 |
| Landing and dusk | 1856 × 1044 | 1/60 | 6 / −0.65 | 12 / 0 | 1 × 1420 |
| Helmsmen | 1152 × 648 | 1/1000 | 6 / −0.65 | 10 / 0 | 4 × 458 |
| Film cameras | 1152 × 648 | 1/60 | 6 / −0.65 | 10 / 0 | 2 × 684 |
| Contact while rolling | 1152 × 648 | 1/60 | 6 / −0.65 | 10 / 0 | 4 × 482 |

In the cached geometry the inspection eye at `ships-seats-detail` looked into the gunwale. Both passes of Edges panel 4 use `--pos -12.91598,.95095,156.77883` with the same target and field. This [new camera row](../../out/scratch/ships-r2/seat.tsv) supersedes that one position in the camera table. It is also the default for fresh builds.
