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

## Third inspection • bearings, sailcloth and cargo

This inspection uses the hulls, cargo, crew, quay and water in a common cache. It omits the upper town, galleys and practical lighting. Check the distant view down the street and the relative scale against the city in the integrated assembly. The [ship inventory](../../out/scratch/ships-r3/ships.tsv), [combined inventory](../../out/scratch/ships-r3/labels.tsv), [cameras](../../out/scratch/ships-r3/views.tsv) and [clearance survey](../../out/scratch/ships-r3/clearance.txt) accompany the panels.

### Panel guide

Each pass uses the same camera order. In the first table read four columns **face, oblique, join, detail**. For a bare name such as `inbound`, the inventory label is `ships.inbound` and the camera stem is `ships-inbound`. Parentheses give an alternate camera stem for the preceding label. The names in each row of the table run from the first to the fourth row of the corresponding sheet.

| Subjects | Clay | Colour | Construction and contact |
| --- | --- | --- | --- |
| `inbound`, `stair`, `roads`, `offing` | [Trade](../../out/scratch/ships-r3/clay/trade.png) | [Trade](../../out/scratch/ships-r3/colour/trade.png) | Yard lift and angle, after deck, sheer, eye and rubbed paint |
| `berth`, `west`, `east`, `berth` (wear) | [Berth](../../out/scratch/ships-r3/clay/berth.png) | [Berth](../../out/scratch/ships-r3/colour/berth.png) | Returns, lower yard at the east quay, paint loss, steering oar and waterline |
| `left`, `right`, `fishing`, `work` | [Boats](../../out/scratch/ships-r3/clay/boats.png) | [Boats](../../out/scratch/ships-r3/colour/boats.png) | Differing bow and stern heights, forward coils, sweeps and seats |
| `hawsers`, `coils`, `hawsers` (leads), `berth` (tackle) | [Ties](../../out/scratch/ships-r3/clay/ties.png) | [Ties](../../out/scratch/ships-r3/colour/ties.png) | Shore contacts, pin and hanging bights, bow and after moorings aboard, shroud blocks and sheave |
| `rudders` from four sets (rudders, stays, blades, steer) | [Steering](../../out/scratch/ships-r3/clay/steering.png) | [Steering](../../out/scratch/ships-r3/colour/steering.png) | Berth, both bearings at sea, blade shoulders at the landing, foot and hand placement at sea |
| `furl`, `canvas`, `canvas` (reef), `net` | [Rig](../../out/scratch/ships-r3/clay/rig.png) | [Rig](../../out/scratch/ships-r3/colour/rig.png) | Gaskets and folded hem, head and foot, seams and reef points, netting on the rail |
| `crates` (crates, case, binding), `bales` | [Cases](../../out/scratch/ships-r3/clay/cases.png) | [Cases](../../out/scratch/ships-r3/colour/cases.png) | Loaded cases, closed lid, return through the eye, whipped ends and curved bale ties |
| `freight` (freight, rack, ears, cells) | [Cargo](../../out/scratch/ships-r3/clay/cargo.png) | [Cargo](../../out/scratch/ships-r3/colour/cargo.png) | Hatch rack, older side rack, cord through the handles, corner posts and braces |
| `work` (seats), `left` with `hawsers` (lines), `plank`, fleet angles | [Edges](../../out/scratch/ships-r3/clay/edges.png) | [Edges](../../out/scratch/ships-r3/colour/edges.png) | Oar retainers, leads against the evening quay, loaded end and shore end of the plank, basin and landings |

| Survey | Clay | Colour | Reading order |
| --- | --- | --- | --- |
| Additional `fishing` and `work` hulls, `baskets` and `freight` | [Quay](../../out/scratch/ships-r3/clay/quay.png) | [Quay](../../out/scratch/ships-r3/colour/quay.png) | First two rows alternate face and join for ships-quay11 to ships-quay14 in order. Last two rows use baskets and tender with the four columns above. |
| Cargo and after quarters | [Holds](../../out/scratch/ships-r3/clay/holds.png) | [Holds](../../out/scratch/ships-r3/colour/holds.png) | Rows 1–2 use ships-manifest, rows 3–4 use ships-quarter. In each pair of rows read inbound, stair, roads, offing, berth, west, east, then quay or port respectively. |
| Numbered cameras | [Clay](../../out/scratch/ships-r3/clay/numbered.png) | [Colour](../../out/scratch/ships-r3/colour/numbered.png) | 1 and 4, 5 and 6, 7 and 8. Use the numbered context from the first inspection. |
| Fixed eyes | [Motion](../../out/scratch/ships-r3/clay/motion.png) | [Motion](../../out/scratch/ships-r3/colour/motion.png) | Columns at 0, 1.59236, 3.18471, 4.77707, 6.36943 s. Rows use ships-voyage-face, ships-voyage-oblique, ships-berth-face, ships-plank-join, ships-coils-join and ships-furl-detail. |
| Helmsmen | [Clay](../../out/scratch/ships-r3/clay/helms.png) | [Colour](../../out/scratch/ships-r3/colour/helms.png) | Ships-hold0, hold1 and hold2 at 0, 1.59236 and 4.77707 s, each with suffixes inbound, stair, roads and offing. These cameras follow the grip. |
| Film stills | [Clay](../../out/scratch/ships-r3/clay/film.png) | [Colour](../../out/scratch/ships-r3/colour/film.png) | Two columns. Each ships-film-N uses sampleFilm(N) at N / 30 s for frames 0, 215, 216, 287, 1584, 1655, 1656 and 1799. |
| Working contacts | [Clay](../../out/scratch/ships-r3/clay/contact.png) | [Colour](../../out/scratch/ships-r3/colour/contact.png) | Fixed eyes ships-cells-join, ships-binding-oblique, ships-leads-face and ships-tackle-detail at the times of frames 216, 1655 and 1799. |
| Bearings, collars and hem | [Detail](../../out/scratch/ships-r3/clay/macro.png) | [Detail](../../out/scratch/ships-r3/colour/macro.png) | Two columns. Steering 6–7, Steering 11–12, Rig 4 and 3 enlarged from the same native panels. |

### Construction changes

- A steering oar is retained against a padded bearing at the end of the after thwart. Two shaped cheeks and headed pins take the turns that pass over the wound stock. The line doubles back along the side of the cheek. The smaller seizing follows the shape of both strands. The blade widens gradually beyond a closely bound shoulder. Look for both captive stocks at sea and the one empty socket on the quay side of the unloading ship. The travellers keep the same hand and foot contacts. The tillers stay at a fixed heading as the ships roll.
- Each case tie runs continuously across a crowned batten, round the shoulders, through bronze eyes on both sides of the chocks and back around the standing line. The close views show three strands bearing around the tight bends, two turns and a whipped end. Cases differ in whether they have a lid, the height of the carrying handle and their position on deck. The bale ties arch from their chocks over the load. The central hatch carries pegged frames for one to four jars per run. Each column has retaining lines through its handles, uprights, braces where the span permits and crosspieces near the base and belly. The rank breaks differently on each ship. Compare the full hatch of inbound with two short columns and two bare positions on east.
- The hull uses the same waterline and the same rolling motion. Roads has a short open scroll, offing a higher afterpost and tight return, east a lower capped post and a newly set yard. The left and right framing boats have different scrolls and carry spare line forward. Each fall takes its own seat on a projecting pin. Below the rail the bights fan apart under the smaller binding turns. Lines from the shore lead tangentially onto the bitts and return under a close seizing.
- Three continuous strips now meet on common edges along the sheer. Worn fragments have tapered curved ends, with denser marks at the oar bearing and at the gangway. The eyes have more segments, with pits in the stone and small losses at the iris. Pegged cleats and the outer beams of the gangway show wear. Lashings pass over the walkway and around its underside. Each retained sweep bears under two lines on each of two seats.
- The travelling sail is cut from eighteen cloths with bias creases, edge draws, seam slack, reefing tails, rings and boltrope. Broad warm discolouration follows the foot and irregular patches higher up. The cloth remains thick and uses the shared sail shader. Wind at the foot is approximated with a second small oscillation around the actual yard, applied to the seams, brails and reefing points as a unit. The furled sail has different depths and widths of gather, overlapping flaps, gaskets with straight portions between yard and cloth, and whipped tails.
- In the first clay trial the rope wrapped round the paired ends on the pins like a loose cylinder and the lower hem crossed the folded sail. The next trial showed a broken seam above the rolled overlap and angular turns on the steering pad. After rounding the pad, reshaping the doubled seizing and tightening the blade collars, a close inspection showed small triangular edges under the upper fold. Placing the folded edge on the matching row of the underlying sail and closing the gap with a rolled lip isolated the problem to a tightly curved area under grazing light. The last pass softens that crease and samples the exposed flap at 43 intervals across the fold. See the Detail pair beside Steering and Rig.

### Motion and clearance

The four wakes, courses, hull pivots and crew positions still use the preceding handoff. At 0.157 Hz the first travelling ship completes a roll in 6.36943 s. The first two rows of Motion show it passing two stationary cameras. Rows 3–6 use the same times on the moored ship, where motion is smaller and slower. A 0.391 Hz secondary pitch at the head of the set sail adds at most 0.00173 rad, about 19 mm at the foot. The survey pads the sail bounds by an extra 24 mm for this movement. Both upper and lower attachment regions accommodate the resulting travel. The sail keeps its billowed shape as it moves. No per-thread simulation is involved.

The survey found **5.826 m** minimum hull and rig separation, **23.797 m** from the galley reservation, **3.455 m** minimum clearance to the east arm and **0.844 m** minimum bed allowance under east. At the landing, the conservative gap to the quay support shelf is **2.124 m**. The fixed plank reaches onto the deck. Against all film cameras the least loaded-line clearance is **3.873 m** at the landing. The forward lead on the left framing boat moves most against its belaying pin, by **13.27 mm** within the 25 mm rope radius. The survey compares the curved span with the eye and excludes free tail fibres. Crew checks report a maximum grip error of **1.19 × 10⁻⁷ m**. The grip check measures the target point.

### Repeating this inspection

The [dry count](../../out/scratch/ships-r3/counts.txt) is 119 meshes, 4,483,136 unique triangles and 789 placements including shared cargo. Three common assemblies supply the tackle on shrouds, yard and clews. Four distant tenders use painted runs shared with matching hulls. The cached assembly contains 19,279 meshes, 18,337,043 unique triangles and 625,997 placements. The frozen builder and the surface inspection renderer are separate binaries. Native panels remain on the development pod in `build/ships-r3`. The examples below omit the slotted remote wrapper.

```sh
d=build/ships-r3
o=out/scratch/ships-r3
POLIS_SHIPS_AUDIT=1 POLIS_LIFE_CONTACTS=1 $d/builder --only terrain,harbour,ships,life --inventory $o/labels.tsv --list-cameras $o/views.tsv --cache $d/scene.bin
$d/render --load $d/scene.bin --shot ships-stays-face,ships-stays-oblique,ships-stays-join,ships-stays-detail --w 1088 --shutter .001 --clay --exposure -.65 --spp 6 --out $d/clay
$d/render --load $d/scene.bin --shot ships-film-216,ships-cells-join,ships-binding-oblique,ships-leads-face,ships-tackle-detail --w 1152 --time 7.2 --shutter .016667 --spp 10 --out $d/colour/f216
```

The renderer is a copy of `build/surfaces-r4/checked`. Both passes use seed 42, two indirect bounces, denoising and the camera lighting in the TSV. Geometry seed remains `0x596f8cb3`. Clay uses six samples per pixel at −0.65 EV, colour ten at 0 EV. Each pass contains 244 distinct renders and six enlarged details, arranged onto 17 sheets.

| Sheets | Native size | Shutter in seconds | Columns × cell width in pixels |
| --- | --- | --- | --- |
| Trade, Berth, Boats, Rig, Cargo, Edges, Quay, Holds | 1088 × 612 | 0.001 | 4 × 346 |
| Ties, Steering, Cases | 1088 × 612 | 0.001 | 4 × 398 |
| Detail | 1088 × 612 | 0.001 | 2 × 666 |
| Numbered | 1152 × 648 | 0.016667 | 2 × 576 |
| Motion | 1152 × 648 | 0.001 | 5 × 310 |
| Helmsmen | 1152 × 648 | 0.001 | 4 × 340 |
| Film | 1152 × 648 | 0.016667 | 2 × 520 |
| Working contacts | 1152 × 648 | 0.016667 | 4 × 340 |

### Reading the results

- At camera 1 the folds and darker panel edges remain visible behind the stays. Broad warm marks are clearer in Trade and Rig. The cloth still has recognisable repeated vertical seams and the narrower running lines merge in the wide view.
- At camera 6 the curled post has a clear outline against the sky. The loaded tie to shore, the steering oar and the plate of the raised eye remain distinct. The dark side loses much of its fine wear under the overhang. Compare the sunlit sides in Trade and the shaded waterline in Berth.
- In Detail 1–4 the serving bears against the shaft, the smaller turns enclose the paired ends and the three lower collars meet the taper. In Detail 5 the mast shadow crosses an uninterrupted fold on the left of the gasket. The near face of the roll is smoother here than the deeper creases below it. The two cords hanging below the gasket are whipped ends.
- Cases 9–12 show the bend from batten to chock and both sides of the return. The closer brace view in Cargo 14 shows the diagonal below the upper rail. The first camera of Working contacts looks low past that rail and shows the reed basket above it. The sides of the larger cases share a pattern, and adjacent jars in the central frame still use the same basic shape.

After changing the lip and curvature at the landing, I re-rendered 35 views per pass with the same renderer and settings. These were the four furl, tackle and berth views, quarter-berth, manifest-berth, fleet-face, fleet-oblique, fleet-detail, quay14-face, numbered 6, both fixed berth-face and furl-detail sequences, film frames 216, 287, 1584 and 1655, and the two tackle details at 216 and 1655. The other panels retain the preceding renders. The correction is confined to the furled yard at the landing.

## Round 4 · From the stern sweep to the forward thwart

These are targeted proofs of the cloth, sweep and timber findings in [review 48](../LOG.md#48--the-landed-sail-and-the-steering-sweeps), with the added foreground equipment in 8 and the landing interface from review 64. See the previous round for the other ship labels. Use the [clay](../../out/scratch/ships-r4/clay/) and [colour](../../out/scratch/ships-r4/colour/) directories with the same key below. Read across, then down.

### Panel key

Camera names take the prefix `ships-` except numbered 6 and 8. A group of four indicated by a stem uses `-face`, `-oblique`, `-join`, `-detail` in that order. See [camera coordinates](../../out/scratch/ships-r4/views.tsv), [assembly inventory](../../out/scratch/ships-r4/labels.tsv) and [ship inventory](../../out/scratch/ships-r4/ships.tsv).

| Sheet | Cameras in panel order |
| --- | --- |
| cloth | 1–4 furl, 5–8 swags, 9 fore-face, 10 neck-face, 11 neck-oblique, 12 neck-detail, 13 fore-join, 14 tail-oblique, 15 tail-join, 16 tail-detail |
| steering | 1–4 scarf, 5–8 stays, 9 steer-face, 10 steer-oblique, 11 rudders-face, 12 steer-detail |
| bearings | 1 blades-face, 2 blades-oblique, 3 steer-join, 4 stays-oblique, 5 seats-face, 6 rubs-join, 7 crush-join, 8 crush-oblique |
| wood | 1 seats-detail, 2 crush-face, 3 crush-detail, 4 rubs-detail, 5 rubs-face, 6 rubs-oblique, 7 wear-detail, 8 inbound-detail, 9–12 heel, 13–16 plank |
| roll | Each row uses furl-detail, swags-join, fore-face, heel-join, plank-detail. Fixed eyes at 0, 1.47 and 4.41 s. |
| quay | 1 numbered 6, 2 film-1584, 3 numbered 8, 4 film-1656, 5 film-1799, 6 fore-detail |

| Label | Test | Read with |
| --- | --- | --- |
| ships.furl | Multiple laps, folded edges, pinch and binding below the yard on the merchant and left tender | cloth 1–8, roll columns 1–2, quay 1–5 |
| ships.rudders | Lower scarf, helical line, seized ends and both bearing pins. Loaded pair on inbound, single sweep retained on berth. | steering 1–12, bearings 1–4, quay 1 |
| ships.inbound | Stock through the outer cheeks, tiller at crew grip and worn bow cap | steering 5–10,12 and wood 8 |
| ships.work | Wear hollows, chocks and retaining pins beside the oars. Dented rail and cleat. | wood 1–6, bearings 5–8 |
| ships.berth | Wear through the landing gap below the steering thwart | wood 7,9–11 and steering 11 |
| ships.plank | Deck heel to quay, bearing shoes, through-pin, boards and lashings | wood 9–16, roll columns 4–5, quay 1 |
| ships.left | Forward thwart, rail and bitt on the left foreground hull | cloth 9–16, roll column 3, quay 3–6 |
| ships.coils | Spare warp from the forward bitt over the cap, down to the trailing end | cloth 9,12–16 and quay 6 |
| ships.freight | Two thrown water jars of different profiles, handles, seats, pegs and breast ties | cloth 9–13, roll column 3, quay 3–5 |

### Construction and motion

* Each bay hangs from two gasket stations. The lower laps incline independently on the line between those bindings. Their folded hems move with them. Roll column 1 shows the changing lower lip and the effect of heel on the yard. The two close rigs have a second stationary overlap on the exposed face. I replaced a first trial where the upper selvedge disappeared into a ridge of the lower one. The support stays and yard remain rigid to the hull. No cloth simulation or transfer of the sail's weight from one tie to another is implied.
* The stern sweep has a feathered build-up on both sides of the lower stock. One four-turn line follows the shoulder, comes back over the turns and is stopped to its other end. Steering 5 and 6 look at the opposed supports. Steering 12 checks the served tiller and fingers on the moving hull. The operating hand, travelling anchors, hull rolls and velocities are unchanged. The sweeps retain a set heading.
* On the workboat the oar seats are cut hollows in the top surface. The raised chocks are pinned through them. A new angle exposed a short loom ending aft of the forward restraint. The loom now passes through both restraints and ends in a projecting grip. The rail and upper strakes lose material along the corners near the loading gap and the thole pins. Wear on submerged planks still comes from the common material and existing shell deposits.
* Deck-mounted cheeks receive the transverse spindle through all four stringers. The plank stays on its shore bedding. The merchant rolls ±0.0057 rad about (−2.05,1.72) in its transverse section. The bearing centre (−2.16,1.456) stays within 1.7 mm of the centre of the pin. Roll columns 4–5 show the opposed limits and the shore shoe. This is a fitted clearance at the hinge. No passenger walks the plank in this test.
* A spare warp passes round the left tender's forward bitt and over the cap in five hanging bights. The return crosses the outside of the group. A first trial intersected the bights on this last crossing. The two water jars have different heights and handle counts. Pegs, three turns under the foot and a breast tie carry them on the thwart. Local lashing and hemp strands compress into one another at the bearing surfaces.

### Reproduction

The [audit](../../out/scratch/ships-r4/clearance.txt) and [counts](../../out/scratch/ships-r4/counts.txt) use the dev pod. The four-module assembly took 54.468 s and has 19,659 meshes, 20,052,090 unique triangles and 843,102 placements. Ships alone took 5.143 s and has 174 meshes, 4,778,440 unique triangles and 851 placements. This proof includes the quay, sea, terrain and crew and omits the other city modules. In particular, the white slope behind the boats occupies the position of the climb through the town. There are no town lamps in this cache. The previous full assembly remains the context for the rest of the frame.

`build/ships-r4/builder` built `build/ships-r4/scene.bin`. The frozen `build/ships-r4/render` is a copy of `build/sea-r6/locked`. Geometry seed 0x596f8cb3, sampling seed 42, camera lighting from the TSV, two indirect bounces, denoised. All sources are 1088 × 612. Clay uses 6 spp and −0.65 EV, colour 10 spp and 0 EV. Release camera samples use 52.8 s for 1584, 55.2 s for 1656, 59.966667 s for 1799 and 0.016667 s shutter. The other panels use 0.001 s shutter and time 0 apart from the indicated rows in Roll.

Sample commands inside the remote wrapper. Build and inventory run CPU-only. Use a slotted call for each render batch.

```sh
d=build/ships-r4
o=out/scratch/ships-r4
POLIS_SHIPS_AUDIT=1 POLIS_LIFE_CONTACTS=1 $d/builder --only terrain,harbour,ships,life --inventory $o/labels.tsv --list-cameras $o/views.tsv --cache $d/scene.bin
$d/builder --only ships --inventory $o/ships.tsv
$d/render --load $d/scene.bin --shot ships-furl-detail,ships-swags-join,ships-fore-face,ships-heel-join,ships-plank-detail --w 1088 --clay --exposure -.65 --spp 6 --time 1.47 --shutter .001 --out $d/clay/heel1
$d/render --load $d/scene.bin --shot ships-film-1656 --w 1088 --spp 10 --time 55.2 --shutter .016667 --out $d/colour/f1656
```

The clearance survey includes both heel limits, 48 mm extra for the loose hems and each numbered and film eye through frame 1799. Between the two framing hull envelopes the minimum gap is 5.826 m. Left and right clear the inside of the east arm by 8.584 and 7.973 m. The camera stays at least 8.148 m outside their envelopes. The separate line checks give a lower bound of 4.416 m from the four leads to the camera. These are conservative bounds for the enclosing geometry. They do not resolve individual rope fibres.

### Render times and observations

The final batches ran on the dev RTX A4500. Times include loading the cache and writing the PNGs. The base batch includes inspection angles beyond the sheet selections.

| Batch | Clay seconds | Colour seconds |
| --- | ---: | ---: |
| Base | 16.907 | 27.062 |
| 1.47 s | 2.838 | 4.364 |
| 4.41 s | 2.936 | 4.231 |
| Frame 1584 | 1.979 | 2.186 |
| Frame 1656 | 1.991 | 2.492 |
| Frame 1799 | 1.939 | 2.160 |

Sheet columns and cell widths in pixels are cloth 4 × 372, steering 4 × 391, bearings 4 × 318, wood 4 × 350, roll 5 × 321 and quay 2 × 477. The full proof folder occupies 13.3 MiB. At the cut into 1656 the left edge crops most of the spare warp. More of the loops return by frame 1799. The handles read more clearly in cloth 9–13 than in the dusk views. The pressed lips show a fine light edge in cloth 4 and 7, and the shadows on the lower lap change with heel. The far jaw and restraint remain partly in shade in steering 6. The swell crosses the blade just below the scarf.

During an earlier ships-only cache trial I left out the inventory option. The resulting default camera 1 render ran during the unslotted CPU call and wrote `out/scratch/shot1.png`. It took 0.076 s including PNG. I reported this to the coordinator and left that shared path alone. All subsequent CPU builds explicitly requested inventory, and all proof renders used the regular remote GPU slots.

## Round 5 · Cloth under tension and load on the thwarts

The ship geometry in `768034f` responds to [82](../LOG.md#82--aboard-the-merchantmen-and-workboat), [104](../LOG.md#104--what-the-light-reveals) and [108](../LOG.md#108--the-occupied-harbour-and-the-ascent). I used reference 6 for the short, pinched folds, weight towards the middle, steering shaft and narrow plank shadow. Reference 8 sets the bow and yard silhouettes at dusk. I compared the previous detail sheets with assembly 111, its time samples, the director's cameras and the registered eyes in the harbour.

### Construction and visual checks

* **Lowered yards.** Nine ties divide the merchant's sail into eight unequal bays. Each has its own fall, pull towards a tie, twist and depth. The left and right boats use different seven-tie plans. A tight gathered core carries overlapping layers. Folds radiate out of each compressed throat. Two or three turns bind the cloth to the yard and end in whipped tails of unequal length. A heavier cord, spliced beneath a turned seam, weighs down the mobile lip. There is darkening beside the ropes, damp discolouration along the hems and a stitched repair cut to the local cloth surface. In an early trial the core broke through under one fold and the repair had a sharp edge. I drew the core in, changed the lap and fitted the repair to the same grid. Sail 5–8 show the result at the berth. Contact 1–3 compare the low right yard with the higher one at left.
* **Stowed sweeps.** The curved bed is cut to each shaft's taper at the two thwarts. The leather turns over the shoulders of a pegged block let into the seat. A loop takes the crown of the loom between two pins. Frapping pulls the sides of the loop together. A continuous shaft runs into the rounded grip and broad, tapered blade. The ends of the turns around the leather collars tuck beneath their neighbours. Oars 5–8 repeat the four older eyes. The shaft hides part of the seat at 7. The side views in 5–6 and 9–10 show the bed more clearly.
* **Forward cargo.** The two water jars have different firing and smoke patterns, worn slip beneath their ropes, interrupted mineral bands on either side, irregular rim losses, and one or two loop handles with thickened roots. Each jar has its own local material frame. In Load 5–8 the light patches along the chipped mouths are much stronger than the rubbed bands on the body. These are the two jars carried by the left boat. The public quay's rack cargo is separate.
* **Boarding.** The retained spindle passes through the four runners into the two deck bearings. The quay end has a tapered bedding strip, oak pegs and a narrow wet edge against the stone. Both metal ends are dulled. Contact 4 shows the second cheek and its fastenings, 5–6 the planks above and the bed below, 9 the runner shadows. The camera from the water in Water 3 still sees shade under the plank. The bearing is easier to examine from deck level in Load 10. The hauler's marks, raised deck and opening remain at the original positions.
* **Below the waterline.** Water 1–2 follow the retained steering shaft down through its scarf. A first pass with the above-water exposures gave almost black silhouettes below the surface. I increased exposure only for Water 4–6. The two sides, lower tip and face pins can now be seen against the bottom.

### Panel key

The [neutral sheets](../../out/scratch/ships-r5/clay/) precede the [colour sheets](../../out/scratch/ships-r5/colour/). Both use the same views in row order from the upper left. The columns and cell widths are given below. Camera stems take the prefix `ships-`. A four-view group runs face, oblique, join, detail. See the [exact cameras](../../out/scratch/ships-r5/views.tsv), [ship inventory](../../out/scratch/ships-r5/ships.tsv), [assembled inventory](../../out/scratch/ships-r5/labels.tsv) and [clearance and contact checks](../../out/scratch/ships-r5/audit.txt).

| Sheet | Columns × pixels | Panels |
| --- | --- | --- |
| sail | 4 × 336 | 1–4 furl, 5–8 fold, 9 swags-face, 10 swags-join, 11 throat-oblique, 12 throat-join |
| oars | 4 × 332 | 1 seats-face, 2 rests-face, 3 rests-oblique, 4 crush-face, 5 crush-detail, 6 rubs-detail, 7 crush-join, 8 crush-oblique, 9 rests-join, 10 rests-detail, 11 loom-oblique, 12 loom-detail |
| load | 4 × 316 | 1 fore-face, 2 neck-face, 3 neck-oblique, 4 neck-detail, 5–8 slipware, 9 plank-face, 10 heel-join, 11 shoe-oblique, 12 shoe-detail |
| water | 3 × 280 | 1 rudders-face, 2 scarf-join, 3 heel-oblique, 4 immersed-face, 5 immersed-oblique, 6 immersed-join |
| contact | 3 × 248 | 1–2 right-face with the two lens overrides below, 3 throat-face, 4 heel-detail, 5 shoe-face, 6 shoe-join, 7 loom-join, 8 loom-face, 9 plank-detail |
| route | 2 × 381 | 1 shot 6, 2 `life-f252`, 3–5 film-1584, film-1620, film-1655, 6 shot 8, 7–8 film-1656 and film-1799 |
| motion | 3 × 290 | Columns fold-join, furl-detail, heel-join. Rows at frames 1584, 1620 and 1655, all with fixed eyes and daylight |

| Inventory label | Where to inspect |
| --- | --- |
| `ships.furl` | Sail 1–12, Contact 1–3, Route 1–8, Motion columns 1–2 |
| `ships.work` | Oars 1–12 and Contact 7–8. Round 4 Wood 3–4 and Bearings 7–8 recur at Oars 5–8 |
| `ships.freight` | Load 1–8, Route 6–8 at the left margin |
| `ships.plank` | Load 9–12, Water 3, Contact 4–6 and 9, Motion column 3, Route 1–2 |
| `ships.rudders` | Water 1–2 and 4–6, Route 1–2 |
| `ships.berth` | Sail 1–8, Load 9–10, Water 1–3 and Route 1–5 |
| `ships.left`, `ships.right` | Left in Sail 9–12, Contact 3 and Load 1–4. Right in Contact 1–2. Both in Route 6–8 |
| `ships.fishing` | Shares the sweep and bed geometry in Oars. See earlier rounds for the rest of the fishing outfit |
| `ships.coils` | Existing forward warp in Load 1–4 and Route 6–8 |

### Replay and limits

The A40 on studio holds `build/ships-r5/render`, `build/ships-r5/analyze` and `build/ships-r5/scene.bin`. The frozen cache includes terrain, harbour, ships and life. It took 74.290 s to build, with 20,481 meshes, 21,435,113 unique triangles, 906,775 placements and 116 people. The [ships-only count](../../out/scratch/ships-r5/counts.txt) is 174 meshes, 5,093,100 unique triangles and 851 placements in 6.537 s. There are no lamps in this selection. Use the full city for architecture, lamps, galleys and background composition.

The two contact overrides use `--shot ships-right-face` with the following arguments in order.

```
--pos 54.15,3.47,233.97 --target 58,4.14,229.66 --vfov 43
--pos 57.68,4.2,231.74 --target 58.76,4.21,230.36 --vfov 29
```

All views were rendered at 1040 × 585 with two indirect bounces, default denoising, seed 42 and geometry seed `0x596f8cb3`. Clay uses 6 samples per pixel at −0.53 EV and colour uses 10 at 0 EV. Water 4–6 use +4.65 EV for clay and +2.85 for colour. Untimed views use 0 s and a 0.001 s shutter. The six film samples use 30 fps and a 0.0166667 s shutter. The registered shots carry their camera lighting. Motion keeps daylight constant to separate the movement from the change of light. Timings include cache load, additional angles in the batches and PNG output. The saved set including tables occupies 9.50 MiB.

| Batch | Time in scene, s | Clay, s | Colour, s |
| --- | ---: | ---: | ---: |
| Base | 0 | 13.683 | 21.982 |
| Immersed, increased exposure | 0 | 3.415 | 4.890 |
| Contact 1 | 0 | 2.892 | 2.971 |
| Contact 2 | 0 | 2.924 | 2.699 |
| 252 | 8.4 | 2.876 | 3.079 |
| 1584 | 52.8 | 4.308 | 3.936 |
| 1620 | 54 | 3.278 | 3.820 |
| 1655 | 55.1666667 | 2.956 | 4.034 |
| 1656 | 55.2 | 3.039 | 3.458 |
| 1799 | 59.9666667 | 2.857 | 3.610 |

The dry survey includes both heel extrema and a further 78 mm allowance on the mobile laps. The two framing envelopes stay 5.826 m apart. Left and right clear the eastern arm by 8.584 and 7.973 m and the lens by 8.634 and 8.748 m respectively. The depth margins are 2.490 and 2.172 m. The four separate leads at these boats stay at least 4.598 m from the lens. The life check reports maximum planted sole displacement 0.000000239 m, grip error 0.000000120 m and load grip error 0.000000969 m.

At 1584–1655 the outline distinguishes a short gathered end, deep middle fold and rising sections against the pink sky. The small repairs and seam staining are more legible in daylight. The frame crops much of each gunwale at 1656. Each loose lip has its own phase and 24 angular keys about the yard, while the turns follow the hull. The motion at the tuck is small. These samples show selected instants of authored movement. They cannot establish continuous cloth behaviour, pressure under the wraps or steering travel under load.

## Round 6 · Fractions of a metre at the waterline

[Review 118](../LOG.md#118--across-the-thwarts) identified a real wave crossing the floor in round 5 Load 3–4. The working sole reaches 93 mm in the mould loft. After scale and heel the local crest can stand substantially higher. In `b365e10` the new [shared offsets](../../src/small_boats.hpp) place the water boundary in the planking of each of the eight open boats. The registration, scale, heel, crew anchors and whole fleet of larger ships retain their original values.

### How the cut works

* A ray must first converge on the continuous ocean. Only the two strips of moorings need a second check. The module supplies four merchant wakes when present. This keeps other scene selections clear of invisible hulls. A candidate at the fish quay or the east mole is tested against just one nearby open boat.
* The intersection is transformed back to boat coordinates with the same roll, frequency, phase and off-centre pivot used in the scene. The rotation uses the shutter centre because the renderer evaluates the hull that way. Waves use the actual sample time. In the local section, a search between plank edges finds the immersed half-breadth after longitudinal taper and keel rise. The boundary sits half a plank thickness inwards, measured normal to the plank in that section. I packed the short butt seams with tar as well as the horizontal seams.
* An interior crossing leaves the previous solid hit alone. This works for incident, shadow and reflected rays. Since the false interface never reaches shading, it cannot initiate a false refracted path on the floor. Water outside the hull still shades with the ordinary wave normal and transmits into the submerged planking.

### Measured at every frame

The [CUDA check](../../tests/ships.cu) reconstructs the production soundings on the frozen four-module cache. At all 1,800 frame centres it compares the analytic surface with the rolled sole on 32 longitudinal stations and seven transverse positions per boat. Two further columns at local X ±1.472 m lie outside each hull. The probe asks the sea solver directly, bypassing any solid that could hide a bad crossing. Rays travel from above and below. A changed or absent exterior root beyond 0.11 mm fails the check. An interior hit above the sole fails it too.

[Results](../../out/scratch/ships-r6/crests.tsv) cover 3,225,600 interior points and 921,600 exterior points. Without the hull, the surface overtops 69,548 sampled positions. With the cut there are zero interior overtops and zero missing or displaced exterior roots in the test. These are spatial samples of the four-module scene. The full city adds another wake. The probe does not integrate all shutter times or every oblique path.

The independent CPU audit rasterizes both sides of the actual shell at 4.5 mm longitudinal by 5.8 mm vertical spacing, through the full wave range. On each side 468,408 positive-width samples remained inside the wood's outer face. Minimum unscaled lateral reserves were 11.95 and 14.00 mm. [Audit text](../../out/scratch/ships-r6/audit.txt) also reports a minimum 5.826 m between the framing hull envelopes, maximum sole displacement 0.000000239 m, grip error 0.000000123 m and load grip error 0.000000969 m.

| Crests panels | Boat at X in m | Frame | Highest sampled surface above sole, mm | Exposed samples before cut |
| --- | --- | ---: | ---: | ---: |
| 1–2 | left 41.16 | 1233 | 190.48 | 36,940 |
| 3–4 | right 58.29 | 511 | 176.42 | 20,805 |
| 5–6 | fishing −70.00 | 579 | 25.42 | 329 |
| 7–8 | work −11.24 | 27 | 59.24 | 4,559 |
| 9–10 | fishing 19.61 | 566 | 25.64 | 364 |
| 11–12 | work 46.38 | 316 | 55.44 | 3,666 |
| 13–14 | work 100.77 | 1103 | 42.63 | 2,769 |
| 15–16 | fishing 127.92 | 913 | 19.78 | 116 |

The standalone compilation on studio used the matching scene library and a CPU slot. Run the second command with a regular GPU slot.

```sh
/usr/local/cuda/bin/nvcc -std=c++20 --use_fast_math -O3 -arch=sm_86 -I src tests/ships.cu build/libscene.a -o build/ships-r6/crest
build/ships-r6/crest build/ships-r6/scene.bin
```

### Contact and wear

In the first trial a circular cap at the end of a strap reached through the inner neck. I replaced those caps with flared oval footprints following the actual shoulder and neck profiles, starting 1.9 mm inside the outer surface. The strap is pulled away from these two beds and builds to a rounded loop. Freight 8 looks back into the jar. There is no longer a dark spike. The rolled lip now has several small changes in section across its upper face. Slip wear follows the mouth and the rope contact, with a darker interior.

The collars carry a compact yarn beneath three twisted strands. Each turn follows the leather with a changing pitch. The second-to-last turn rises to let the line pass back under it. The short end bears across the other turns, whipped behind the tips. The ends are most visible in Oars 8 and 10. A small ridge between the individual plies remains visible under extreme magnification in 12.

### Round 6 panel key and timings

The [clay sheets](../../out/scratch/ships-r6/clay/) and [matched colour sheets](../../out/scratch/ships-r6/colour/) use the same row order, counted across from the upper left. Camera names below take `ships-` except numbered views. Groups of four run face, oblique, join, detail. See [camera parameters](../../out/scratch/ships-r6/views.tsv), [ship inventory](../../out/scratch/ships-r6/ships.tsv), [ship counts](../../out/scratch/ships-r6/ships.txt) and [combined inventory](../../out/scratch/ships-r6/labels.tsv).

| Sheet | Columns × pixels | Labels and cameras |
| --- | --- | --- |
| freight | 4 × 349 | `ships.freight` on `ships.left`. 1 fore-face, 2 neck-face, 3 neck-oblique, 4 neck-detail, 5–8 slipware, 9–12 strap. The first eight match round 5 Load 1–8 |
| oars | 4 × 327 | `ships.work`. 1 seats-face, 2 rests-face, 3 rests-join, 4 crush-detail, 5–8 loom, 9–12 ferrule. Round 5 Oars 11–12 return at 6 and 8, Contact 7–8 at 7 and 5 |
| crests | 4 × 265 | `ships.left`, `ships.right`, `ships.fishing`, `ships.work` in the order of the crest table above. Each pair uses bilge-N then ashore-N, with N from 0 through 7 |
| edges | 3 × 287 | `ships.left` and `ships.freight` with fixed daylight eyes neck-oblique, float-join, float-face. Rows at frames 0, 1233, 1656 and 1799 |
| comparison | 4 × 246 | `ships.left` and `ships.freight`. 1–2 neck-oblique, 3–4 neck-detail at frame 0. 5–6 bilge-0, 7–8 float-join at 1233. Each pair uses the **same new cache**, with the frozen round 5 renderer first and round 6 renderer second |
| route | 2 × 340 | 1 view 6 and 2 view 8 at 0 s, 3 film-1656, 4 film-1799, 5 neck-face and 6 neck-detail at 1233. Registration of the landing and framing vessels |

Comparison 5 and 7 show the earlier through-water view of the inner boards and foam. In 6 and 8 the floor is dry. The shadow on the floor is deep at this hour and the correction is much less apparent in clay. The outside views in Crests and Edges still show the raised water, refraction against the immersed strakes and changing reflections. The dark hollow below the turn in Oars 8 is the passage for the returning tail. The flared foot catches a highlight in Freight 9–10. Its join is easier to see looking across the surface in 11.

The private `build/ships-r6/scene.bin` on studio contains terrain, harbour, ships and life, with 20,507 meshes, 21,687,077 unique triangles and 906,827 placements. Construction took 71.099 s. Ships alone took 11.061 s, with 174 meshes, 5,239,004 unique triangles and 851 placements. This selection omits the lit city backdrop, galleys and other modules. The comparison uses `build/ships-r5/render` for odd panels only. All other views use `build/ships-r6/render`. The matching sheet tool is `build/ships-r6/analyze`.

Studio A40, 1040 × 585, two indirect bounces, default denoising, seed 42, geometry seed `0x596f8cb3`. Clay uses 6 spp at −0.53 EV and colour 10 spp at 0 EV. Frame 0 has a 0.001 s shutter. All other shots use seconds equal to frame divided by 30, with a 0.0166667 s shutter. The [saved set](../../out/scratch/ships-r6/) occupies 8.31 MiB. Batch times in seconds include cache read, additional inspection angles and PNG output.

| Batch | Clay | Colour |
| --- | ---: | ---: |
| Base | 11.301 | 17.834 |
| 1233 | 5.267 | 7.071 |
| 511 | 2.890 | 3.245 |
| 579 | 3.201 | 2.867 |
| 27 | 3.192 | 3.528 |
| 566 | 3.130 | 2.923 |
| 316 | 2.522 | 2.987 |
| 1103 | 2.820 | 3.273 |
| 913 | 2.935 | 3.105 |
| 1656 | 3.865 | 4.833 |
| 1799 | 3.786 | 4.837 |
| Old renderer at 0 | 3.045 | 3.400 |
| Old renderer at 1233 | 3.005 | 3.498 |
