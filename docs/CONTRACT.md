# Melanthos world modules

Use the [Tier 1 plan and sections](../refs/README.md) for dimensions, the [composition](COMPOSITION.md) for camera clearances and the eight photographs for appearance. Use [period notes](PERIOD.md) for construction and use. All scene assets originate in C++20. The build uses the standard library and CUDA only. References stay outside the renderer. Follow the [tools and compute rules](PROMPT.md) throughout.

## Add a module

Own `src/world/<name>.cpp` and `docs/evidence/<name>.md`. Put any private helpers in your own namespace or an anonymous namespace. The renderer directly links every `src/world/*.cpp` through CMake's configure-dependent glob. Declare a single registrar in that file. This example illustrates the interface and leaves the actual modelling to the builder.

```cpp
#include "world.hpp"
#include "geom.hpp"

namespace polis {
namespace {
void build(World& w) {
    // Build reusable local meshes and place them through w.s.
    // Publish finished support points in world coordinates.
    w.anchors.push_back({"vendor", {-13,15,78}, PI/2});
    w.occupy(-14,76,-11.5f,81);
    w.view("market-stall-join", {-11,17,78}, {-12,17,78}, 36);
}
const WorldModule module{"market",80,build};
} // namespace
} // namespace polis
```

`buildWorld` registers the director's numbered views, then runs the requested modules by ascending order and, on ties, name. A missing `--only` selects the whole city. `--only terrain,harbour,ships` runs exactly those builders, once each, regardless of list order. Include any providers you need for a particular test. Unknown names, empty list elements and duplicate registrations are errors. `--benchmark` or `--only calibration` runs a separate synthetic scene.

### Ownership and order

| Order | Name | Builds and publishes |
| ---: | --- | --- |
| 10 | `terrain` | Bare land and seabed, sea interface, crag, public site cuts, ridges, islands, terraced fields with retaining work, farm road and planting rows. Owns `src/terrain.hpp`. |
| 20 | `walls` | Land curtains, towers, land gates and freestanding harbour gate. Leave the inner quay open. |
| 30 | `acropolis` | Summit curtain, court paving, gateway, sacred way from the agora edge, two shrines and altar. |
| 35 | `temple` | Main temple including its steps, roof, carved metopes, painted work and pediment seats. |
| 36 | `sculpture` | Sculptures fitted into both pediments and two bronze dedications on stone plinths. |
| 40 | `theatre` | Bowl, retaining structures, orchestra, aisles, side entrances, stage and seats. |
| 50 | `agora` | Entire precinct surface, stoas, fountain house, waterworks, council house, stall sites. |
| 60 | `harbour` | Quays, moles, slipways, sheds, cargo berth and decking, bollards, cargo, nets and quay awnings. |
| 65 | `ships` | Merchant and fishing craft with fitted rigging, oars, sails, mooring lines, gangways and wakes. |
| 66 | `galleys` | Triremes including rigging, oars, steering, shore fixings, slip supports and wakes. |
| 70 | `houses` | Plots, pads, homes, streets, market approach up from the harbour and garden sites outside the potters' strip. |
| 71 | `potters` | Both rows of houses, workshops, display and stair along the potters’ strip. |
| 80 | `market` | Agora stalls, goods, weighing gear and moving awnings. |
| 90 | `vegetation` | Trees, including olive groves, cypresses, umbrella pines and courtyard trees. |
| 91 | `understory` | Field crops, vines, planters, herbs, scrub and verge growth. |
| 99 | `animals` | Donkeys, panniers and harness, goats and seabirds. Publish the handler and lead positions. |
| 100 | `life` | People and carried loads. Coordinate poses and facing with support owners. |
| 102 | `cloth` | Washing and banners with supports and fixings. |
| 110 | `effects` | Hearth and forge smoke, lamps, fire, supports and emitters at agreed sites. |

The optional shared construction kit (`src/architecture.hpp`, `src/world/architecture.cpp`) supplies tiled roofs, shutters, doors and post assemblies. The props kit (`src/props.hpp`, `src/world/props.cpp`) supplies vessels, baskets, crates, sacks and dressing. Kit authors own their APIs. Libraries never register modules or place independent scenery. Consumers own locations, placement labels and inspection views for every kit asset used.

### Specialist interfaces

Keep these related builds separate so their makers can check joins in isolation and again together. Add the consumer to `--only` to see the completed work.

| Producer | Consumer | Connection |
| --- | --- | --- |
| `acropolis` 30 | `sculpture` 36 | Finish the two paving sites at Y = 84. Sculpture supplies both plinths, bronzes and the bowl. Keep the first bowl centre fixed at (101,86.1,−76). |
| `temple` 35 | `sculpture` 36 | Publish the clear width, height, depth, sill centre and facing of each gable. The temple supplies the recessed grounds, edge mouldings, carved metopes and finials. Sculpture fits the freestanding figures on both ledges. |
| `harbour` 60 | `ships` 65, `galleys` 66 | Harbour supplies shore supports and ties. Ships owns the cargo and fishing craft, galleys the long oared craft. Ship builders run lines to published fixing points and place the gangways. Keep the eastbound sweep and its wake clear for the whole minute. |
| `houses` 70 | `potters` 71 | Reserve X = 86…118, Z = 4…124. Potters builds the whole central 4 m stair and both rows of houses in that strip. Houses connects the lane ends to the city and owns the rise from the harbour to the market. Count occupied courtyards across both modules. |
| `market`, `potters`, other sites | `animals` 99, `life` 100, `cloth` 102 | Life owns people and carried objects, animals owns donkeys with their loads, goats and birds. Cloth owns washing and banners. Canopies and sail cloth belong to the respective structure or vessel. |

Make one `arch::Kit` and one `props::Kit` per consuming module. Use the grip centres in `src/props.hpp` to place hands on handles. Use a transport jar in its stand (`Freight`) for the rack on the quay, and a footed `DryJar` or `DryJug` on the potter’s shelf. Check that the landing really supports the stand and that the shelf carries the vessel base. Repeat the handle silhouette across the cut at frame 432.

The director owns `src/cameras.hpp`, `src/world/cameras.cpp` and `addCameras(Scene&)`. The geometry owner maintains `src/geom.hpp` and `src/world/geom.cpp`. The engine and integration owners handle `world.hpp/.cpp`, scene, core, GPU code, materials, CLI, CMake, final output and judging log. Agree changes at shared boundaries before modifying another owner's files.

## Placement protocol

One `polis::World` exists for one scene build. `w.s` is the shared `Scene&`. The driver builds the TLAS after all builders finish. The temporary placement records below support downstream assembly. Only the resulting scene, cameras, motions and labels live in the scene cache.

- Use world metres with X east, Y up, −Z north. Plan pairs are (X,Z). Sea level is zero. `translate(p)*rotY(yaw)` takes local +Z toward +X at yaw π/2. Angles are radians except vertical camera FOV in degrees.
- The terrain owner exposes `float polis::ground(float x,float z)` in `terrain.hpp`. It returns the bare bed including cuts and seabed, independent of whether `terrain` is selected. Use the same height function and breaklines for tessellation and queries. Sample contact points and both ends of long walls. Use published finished heights for feet, furniture and cargo.
- Publish coarse rectangles with `w.occupy(xMin,zMin,xMax,zMax)`. `w.occupied(...)` tests positive-area overlap for a candidate rectangle. Edges may touch. Check the whole footprint including overhang and any required clearance. Break angled work into short spans. The list is linear, so reserve plots and structures at this scale and handle dense scattering locally. Intentional sites inside a reservation use specific anchors. Respect fixed reservations even when a neighbouring builder is omitted.
- Append `Anchor{tag,p,yaw}` to `w.anchors` and `Path{tag,points,width}` to `w.paths`. Points are absolute, ordered along the route. Width is full usable width. Publish tread and landing heights at each level change. A washing line uses its two elevated fixings and width zero. The records are optional and repeatable. Iterate in publication order, skip missing tags and keep indices or copies if appending to the same vector.

| Producer | Anchor or path tags | Meaning and consumer |
| --- | --- | --- |
| Terrain | paths `farm-road`, `olive-row`, `vine-row` | Surface centre lines for life and planting. Leave the road and paths between rows clear. |
| Buildings, stairs, quays | paths `lane`, `steps`, `quay` | Centre lines on finished walking surfaces for life. |
| Agora, market | anchors `stall`, `vendor`, `buyer` | Stall centre facing the aisle, then standing spots at actual feet facing the exchange. |
| Theatre, buildings, ships | anchors `seat`, `person`, `porter` | Seat surface at the hips, or standing foot contact and facing. Agree ship motion for attached crew. |
| Harbour | anchors `bollard` | Actual line attachment for ships, with a clear lead to deck. |
| Houses, precincts | anchors `tree`, `tree-court` | Tree root centres at finished soil height. Keep courtyard crowns within 1.5 m of their centres except for the high boughs specified below. |
| Vegetation | anchors `tree-root` | Actual trunk centres at ground level. Avoid the root flares when placing vines, pots and movement paths. |
| Houses, precincts | anchors `pot`, `planter` | The first gives soil height in an existing vessel. At the second supply both vessel and plant on the pavement. |
| Houses, workshops | paths `washing` | Two elevated attachment points on opposite supports. Cloth supplies line, fittings and laundry. |
| Buildings, quays | anchors `lamp`, `hearth`, `forge` | Support surface for a lamp, or origin of smoke at an open vent. |
| Houses | anchor `lamp-window` | Interior of the sill at an open shutter. Keep a small clay light clear of the leaves and behind the outer edge. |
| Harbour | anchors `slip` | Centre of each way at local t = 0, point on top of haul timbers, yaw down the ramp towards the water. Record the pitch and rear stop in harbour evidence. |
| Ships, galleys | anchors `crew-inbound`, `crew-galley` | Standing foot contact at time zero on the moving merchant and eastbound galley. On moored craft use `person` for stationary crew. The galley builder owns seated rowers moving with the oars. |
| Ships | pair `crew-rudder`, `crew-grip` | Publish the helmsman before the two other hands on each of the four travelling ships. First anchor gives feet, facing and carrier. Second gives the right-hand contact at rest in world coordinates and yaw along the horizontal tiller. |
| Theatre | anchors `chorus` | Standing foot positions in the two rehearsal groups. Keep the camera tracks and a route into the wings clear. |
| Potters, agora | anchors `donkey` | Centre between the four feet on a level landing. Reserve space for the body, panniers, ears and handler. |
| Animals | paired anchors `handler`, `handler-grip` | Handler's feet and yaw, then the contact centre of the right palm on the lead, in world coordinates. Keep the contact fixed through the animal's cycle. |
| Buildings, walls | paths `banner` | Two ends of the edge fastened to a real staff or support. Width is the hanging length. |

Use the same sea breeze throughout the shot sequence. In plan the downwind direction is (−0.47,−0.88), as in the short waves. Give smoke, sail belly, trailing hems and leaves different responses. A shaded court is more sheltered than the mole. Vary the phase of the folds while keeping all seams and attachment points together.

The lead merchant's crew and wake travel at (0.45,0,−1.43) m/s. The other three travelling merchants publish the same `crew-inbound` tag with [their individual velocities](evidence/ships.md#motion-and-timing). The two people on the unloading deck use `person` with deck motion. The galley crew and wake travel at (1.2,0,0). Publish anchors in their original positions. Apply the translation once with `Motion::velocity`. Where the oar arc controls a rower's grip, the vessel builder owns that whole seated figure and the oar pivot. Keep the two standing `crew-galley` positions separate. The steersman's right grip lies (+0.41,+0.89,+0.26) from his feet in world axes at rest. See the [blade paths](evidence/galleys.md#blade-contact-lower-to-upper) for the stroke and the [water probes](evidence/sea.md) for the first lamp test.

An optional fourth field, `Anchor::carrier`, holds the support's complete rigid motion. For a crew position on a moving or rocking vessel, convert the ship's local pivot and axis to **world space** in the rest pose before publishing. Include velocity, amplitude, phase, angle and rate. On the receiving end, convert the world pivot and axis to **each rigid attachment's local coordinates** with the inverse of its rest pose. Translation and oscillation amplitude remain world vectors throughout. Use uniform scales on those attachments. Copy the other fields unchanged. The default carrier is stationary. Keep boarding figures off moving hinges and verify sole, bundle and deck contacts at both extremes of the roll.

On each trading ship under way allow a palm-width of served grip 1.29 m above the deck, 0.40–0.55 m ahead and 0.14–0.24 m to the right of the helmsman. The [rest coordinates](evidence/ships.md#crew-and-clearances) include the individual hull scale. Preserve a natural wrist angle between the elbow and the grip. Check reach, head clearance, heel room and sightline with both steering oars fitted. Apply the deck movement once to the whole pose.

Use `geo::Rng` with a fixed seed per module and stable substreams per plot, row or assembly. Avoid time-dependent generation, unordered iteration and seeds derived from placement IDs. Use absolute time in seconds, stills at zero, frame time `frame/30.f`, centred full exposure 1/60 s. `Motion` applies a local pivot rotation, then a world translation. Match the velocity, oscillation and phase of attached parts. Keep ship wake origins at time zero. Check the swept volume against neighbours and camera paths.

For articulated motion on a moving support, build local poses for one cycle and use [sampled animation](evidence/motion.md). Give all linked parts the same phase, expressed in radians, and frequency in cycles per second. Each key maps from the mesh's coordinates into the rest frame of its placement. The carrier moves this frame. Omitting the duplicated endpoint keeps the time step uniform across the seam.

```cpp
auto id = w.s.place(mesh, rest, INHERIT, WHITE, carrier, label);
w.s.animate(id, keys, 1.f / 2.4f, phase);
```

The scene copies the keys and saves them in version 3 caches. Version 2 remains readable. Verify hand contacts and foot plants between key times and where the cycle wraps. Shutter blur tracks the velocity of the mesh origin. Position this origin near the moving mass. Orientation stays fixed during each exposure.

Build each reusable `Mesh` near a local origin with CCW exterior winding, real material thickness and bevels where light catches. Model the fastenings, bearings, openings, support, wear and access needed for the object to function. Call `w.s.addMesh(label,std::move(mesh))` once per variant, then `w.s.place(id,pose,INHERIT,WHITE,motion,label)` as needed. Use `geo::batch` for small fixed repeats inside a shared assembly. A tint is a **linear** RGB multiplier. Leave scene-wide material response to look development.

## Site interfaces

The [site plan](../refs/README.md) gives full profiles, counts and tolerances. All heights below refer to the **finished top**. Terrain keeps the bare bed 0.12 m lower under the flat court, agora, orchestra, apron, potters' stair and market approach, with deeper cuts for flights, seating, drainage and slips as needed. The receiving owner supplies the visible surface, fills under the steps and returns the exposed edges into the ground. Carry finished surfaces flush across ownership changes. Give each interface one top face.

- **Terrain and walls.** Follow the Tier 1 wall polyline. Open the two land gates on Z = 48 and connect the west gate to the farm road. Place three layered northern ridges, nearest beyond Z = −650. Reserve rocky flanks beyond X = ±220 and islands near (−760,1700) and (470,2350). Align olive and vine rows with the worked terraces. Preserve the upper olive terrace at (−264,−170) on Y = 123.3. Leave the eye at (−220.9,74.67,−121.6) clear of the slope for view 7. Check the supporting surface against the actual mesh.
- **Summit and temple.** Reserve X = 22…140, Z = −126…−48 and 15–23 m of broken flanks. Court Y = 84. Recess the south curtain to `summitRecess` at Z = −69.25 from X = 55…104, return both ends and cap the inset at Y = 85. Keep a processional path on Z = −71. Match the market sightline cuts in the [site plan](../refs/README.md) in the rock. Centre the east-facing 50 × 22 m, 6 × 13 temple at (73,−91). Leave shot 2 open at (123,88.1,−57), altar near (110,−79) and votives near (101,−76) and (110,−84). The nearer votive offers a bowl toward the southeast at (101,86.1,−76).
- **Sacred way.** The agora hands off at (34,42), Y = 15. Reserve X = 34…54, Z = 26…44 for the turn and two approach flights to (48,26), Y = 21. Keep X = 38…58, Z = −48…26 for the main stair, porch and returns. Use the [exact stair cut](../refs/README.md#stair-section), including the 0.5 m minimum clearance beneath the lower flight profile. Gate at (48,−48), east eave no farther than X = 54.5. Keep X = 46.8…49.2, Z = −64…−42 clear through the gate to Y = 89.
- **Theatre.** Reserve X = −173…−81, Z = −91…−18. Centre (−127,−45), orchestra Y = 34, outer radius 42 m, upper seats Y = 49 and stage house near Z = −29. Cut the slope behind the seating. Check the steps and seats near the shot 5 eye (−142.3,47.5,−75.6) and the beginning of the crane move at (−147,50.6,−81). The [upper approach](evidence/theatre.md#round-7--from-the-uphill-street-to-the-theatre) extends the theatre reservation to the lane at (−135.8,46.207,−94.035). Keep the 2.85 m wide diagonal rock cut to (−131.5,49.934,−86.32) clear for the steps, side walls and sill.
- **Approach and agora.** Centre the 9 m wide rise on X = −10 from Z = 136, Y = 1.5 to Z = 82, Y = 15. The harbour gate at the south end clears 6 m across and 4.5 m above the way. The level agora spans X = −60…34 and Z = 14…82. Keep the north stoa's east passage and the centre open. Keep the central 3 m open to Z = 69, then follow the diagonal to (30,42).
- **Market sightline.** At Z = 76…81 flank shot 3 with awnings. Left fabric spans X = −14…−11.5. From (−10.85,16.65,81.1) the ray to (85,90,−80) crosses Z = 78.3 near X = −9.18 and Y = 17.92. Keep right fabric on X = −7.4…−5 with its inner eave at Y = 18.2, and right uprights at X ≥ −7.3 and Z ≥ 78.4. Low goods can extend to X = −8.5.
- **Housing.** Aim for 250–290 occupied plots inside the walls, typically 12 × 13 m on a 14.5 × 15.5 m pitch. Reserve the 4 m stair at X = 100…104 from Z = 4…124. Check eye (101.2,23.65,7), the potter's recessed doorway by (104,10.5), display at the east edge near (103.6,9.7), overhead laundry at Z = 16 and donkey farther down at Z = 24. Keep the sightline to a sail near (102,200).
- **Harbour.** Quay X = −150…150, Z = 136…150, Y = 1.5. Give the bank of sheds X = −145…−84, Z = 99…150. Cut the apron and ground to the parallel channels in the [slipway study](../refs/sea.md#camera-and-slipway-study). Use the Tier 1 mole centrelines and 9 m widths. Return cargo decking west from the east mole over X = 112…141, Z = 164…170 at quay height. Keep shot 6 clear at X = 136…140, Z = 168.7…169.8. Place a jar rack near (132.5,168.4), tie post at (133,169.6) and 18–20 m merchant hull centred (120,176), furled yard near Y = 8. Keep seabed and supporting piles clear of keel, steering gear and motion throughout the berth. Check hull clearance in section.
- **Bay.** At time zero place the inbound merchant at (−32,350), heading (0.30,−0.954), sail 15–18 m wide on a 15–17 m mast. Keep this vessel clear from (−3,41.4,451) in shot 1 and along the opening run from (−35,44,464) towards (2,36.65,418). Start the eastbound trireme at (−86,210) moving 1.2 m/s. Clear the 33 mm arc from (−44,7,227) towards (−68,8,245). Frame shot 8 between the boats by the east mole. Keep the line from (54.45,3.65,243.29) to (14.82,8.65,145) open.

### Gates and street approaches

Keep house projections at least 6.25 m inside the land wall centre lines, measured normal to each segment. The tower and stair envelopes fit inside this setback. At Z = 48 the west portal centre is X = −201.134 and the east X = 197.536. Both centres cross the ground at Y = 17.50. Preserve at least a 3.2 m wide passage at ground level for six metres either side along X. Carry the lanes onward to the neighbourhoods inside the walls. The farm road continues west.

At X = −10, Z = 136 reserve X = −16…−4 and Z = 133.7…140.3 for the harbour gate. The open leaves turn south onto the level quay. Keep the passage clear of furniture. The wall builder supplies the gate and flanking supports. Houses carries the walking surface up the 9 m market approach from the edge of the quay to the south lip of the square, joining the two without another surface on top. Stop side copings outside the gate box. Check the rise through the gate against the sectors swept by the doors.

### The theatre, market and adjacent streets

Leave the approaches to the stage on both flanks open near X = −150 and −104, Z = −41…−37, Y = 34. The theatre supplies twelve `chorus` positions in two groups, five west and seven east. The western leader takes the raised-arm cue at (−131,34,−43.32). Keep the 0.53 m radius around each mark free of raised stones and check each foot at the six accents. Five `seat` positions face the stage, with two `person` sites on the stage at Y = 35. Check the chorus at the start of bar 11 in the [score map](../audio/score_map.md).

The north colonnade extends to X = 20.8, its bottom step to Z = 28.45. The west steps end at X = −45.5. The council house occupies X = 10…32, Z = 57…79. The fountain house occupies X = −42…−28, Z = 70…81. The approach at X = −14.5…−5.5 meets the square at Z = 82, the sacred way at X = 34, Z = 40…44. Both arrive flush at Y = 15.

Use the published `stall` anchors. All are at Y = 15, in the following order.

| Station | X | Z | Facing | Clearance |
| --- | --- | --- | --- | --- |
| South pair | −12.75, −6.2 | 78.5 | +X, −X | Follow the [market camera study](COMPOSITION.md#houses-market-agora-and-life) for both inner edges. |
| West | −41 | 36, 43, 51, 58 | +X | 5 m wide, 3.2 m deep with a metre of space each side along the facing axis. |
| North | −34, −26, −14, −5, 5, 14 | 32 | +Z | Same dimensions as the west row. |

Market owns the cart in X = −8.5…−3, Z = 70…76. The square supplies a donkey site near (−4,15,58), yaw 1.7. The animal builder publishes the lead and handler position for the people builder. Keep these clear of the central crossing and the diagonal passage to the stair.

### Potters’ district

The residential stair runs down X = 100…104. Houses joins the northern edge at Z = 4, Y = 22.8571, rising to a turnaround at Y = 24.90. Its southern continuation drops from Z = 124, Y = 4.00 to the quay at Z = 136, Y = 1.50. Potters supplies the stair between these ends. Keep the central 4 m clear of posts and furniture except for the specified display at the edge.

The two gates link through an east–west passage over the stair. Potters supplies the full width Z = 46.4…49.6 from X = 86 to 118. Both ends meet the housing lanes at Y = 17.84. Step down twice on each side to meet the full central landing at Y = 17.50. Respect the surveyed high side of the bare bed on the approach to each step. The landing and both directions of travel share a single surface.

### Neighbourhood foundations

The [residential survey](../src/houses.hpp) indexes the building strips by northing. The terrain surface and `ground()` both include the cuts, even when houses are omitted from the inspection. The houses module supplies the stone beds, slopes, side steps, upper rooms and cross streets above them. Check the southern edge of the square at Z = 82 and both sides of the market stair with the housing in place. Leave the potters' strip clear from Z = 4 to 124. At the hearths in the yards the anchor is the top of an ash bed. Place smoke at a selection of these without introducing another vessel.

### Waterfront handoffs

All horizontal walking surfaces finish at Y = 1.50 m. A `bollard` point marks the **lead off the turns**, at Y = 1.91 m. The harbour includes the turns on a 155 mm radius post. The vessel builder starts each mooring line at that point.

| Use | Plan positions or working clearance |
| --- | --- |
| Cargo ship | Leads at (133,169.785) and (112.65,169.785). Keep the plank landing inside X = 122.7…125.5, Z = 167…170. Pilings stop by Z = 169.96. The quay lane runs along Z = 167.4 behind the landing. |
| Quay craft | Leads on Z = 149.785 at X = −76, −64, −46, −35, −18, −5, 14, 26, 41, 52, 72, 83, 95, 106, 121 and 134. Leave open water between groups. |
| East mole boats | Left pair X = 45 and 50, right pair X = 59 and 67. Each lies on Z = 226 + (145 − X) × 24/102 − 4.29. Preserve the separate line leads and hull clearances. |
| Quay lamps | Bases at Z = 149, X = −58, −24, 0, 32, 35, 58, 91 and 127. Deck light at (114.8,169), clear of the coil. Test post, rope and hull shadows on the water. |
| Vessel repairs | Keep X = 94.1…98.1 and Z = 137.5…139.5 on the inner apron at Y = 1.50 for the small bronze workshop. The charcoal sits at (95.8,2.15,138.5). Leave clearance on the southeast side for an attendant at (96.66,1.50,139.21) facing −2.05 radians. Preserve a clear route out from the foot of the potters’ stair on the east side. |

For slip index i = 0…5, local s = 3.1 + 6.2 i. Start at (−130,150), step s metres along (cos 15°,−sin 15°) then t horizontal metres along (sin 15°,cos 15°). The timberway is at Y = 0.05 − 0.085 t for −41 ≤ t ≤ 15. Leave the stop at −40.5 clear. Each bay has 5.64 m clear width. The middle run is 0.50 m wide with 5.90 m headroom. The two 0.34 m side runs lie 1.95 m either side of it, with at least 5.45 m headroom. Unstep the mast and ship long gear before hauling under the roof. Verify actual hull clearance and bearing from below.

## Build, render and inspect

Edit locally. Run all compilation, rendering and image processing through `ops/remote` on the pod. Every call syncs the project and retrieves `out/`. Renamed or deleted source files can leave stale copies on the pod. Check your own files there after a rename. Coordinate the shared build with the same lock. File descriptor 9 holds the GPU slot throughout a slotted call. Leave it open. Use the first command on a fresh pod or to refresh configuration after additions, then the second for routine builds.

```sh
ops/remote --noslot 'mkdir -p build && flock build/build.lock cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release'
ops/remote --noslot 'mkdir -p build && flock build/build.lock cmake --build build -j10'
```

Use a unique module and round directory. The example assumes the harbour builder registered the four named views. Substitute names from `--list-cameras`. The first call builds and caches a scene without rendering. Recreate that cache after any geometry, placement or camera change. Render clay first, then the identical selection in colour. For new rounds change the directory so old frames never enter the sheet.

```sh
ops/remote 'mkdir -p build/harbour-r1 out/scratch/harbour-r1 &&
  ./build/render --only terrain,harbour,ships --cache build/harbour-r1/scene.bin \
    --inventory out/scratch/harbour-r1/labels.tsv --list-cameras out/scratch/harbour-r1/views.tsv'

ops/remote './build/render --load build/harbour-r1/scene.bin --quality preview --clay \
  --shot harbour-berth-face,harbour-berth-oblique,harbour-berth-join,harbour-berth-detail \
  --out build/harbour-r1/clay'

ops/remote './build/render --load build/harbour-r1/scene.bin --quality preview \
  --shot harbour-berth-face,harbour-berth-oblique,harbour-berth-join,harbour-berth-detail \
  --out build/harbour-r1/colour &&
  ./build/analyze sheet out/scratch/harbour-r1/berth.png 4 640 \
    build/harbour-r1/clay/shot*.png build/harbour-r1/colour/shot*.png'

ops/remote './build/render --load build/harbour-r1/scene.bin --shot 6 --compare \
  --out build/harbour-r1/quay.png &&
  ./build/analyze resize build/harbour-r1/quay.compare.png out/scratch/harbour-r1/compare.png 1600 &&
  ./build/analyze stats refs/ref6.png build/harbour-r1/quay.png'
```

For the integrated comparison omit `--only` and rebuild the cache. Use `--quality draft` for exploratory views. For uncertain details retrieve a full panel or crop with `./build/analyze crop INPUT.png OUTPUT.png X Y WIDTH HEIGHT` on the pod, origin upper left. Inspect native pixels. Keep large originals and caches under `build/` on the pod and retain the relevant evidence under `out/` locally. Delete only your own stale pod artifacts after retrieval. A pod can disappear, so keep sources, settings and results needed to repeat a round in the project.

### Resource envelope

- The **entire city** starts with about 25 million unique triangles and fewer than 2 million placements. Effective triangles after instancing can be much higher. Check scene totals on stderr and counts by placement label in the inventory. Factor in TLAS, BLAS, normal buffers, temporary vectors, frame buffers and caches. Batch repeated parts by assembly before cutting detail.
- The shared pod has about 31 GB of host memory and 20 GB of GPU memory across **all** active jobs. The three render slots are concurrency limits. Check `df -h .` and `nvidia-smi` on the pod. The initial volume is 60 GB. Coordinate large builds, full city caches and 4K renders to avoid overlapping peaks. Keep GPU jobs in regular slotted calls.
- Check `cat ops/balance` locally. The $20 rental budget includes the final film and the guard stops the pod at $19.50 or after two hours without a remote call. Report measured frame costs, including output time, before committing to a final schedule.

## Evidence and review

Name placements `module.object` or `module.object.part`. A mesh name becomes the placement label by default. Explicitly label shared kit instances at the call site. Distinguish functional assemblies and variants that need separate inspection. The inventory groups equal labels and reports counts, effective triangles and world bounds including shutter motion.

Register `module-object-face`, `-oblique`, `-join` and `-detail` via `w.view(name,eye,target,vfov,lighting)` for each inspection subject. Use the face to show the complete object in use, an oblique to explain depth and supports, a join to expose contact with its neighbour, and a close view to resolve fittings, wear and material thickness. Add angles for hidden parts and show movement at meaningful times. Keep people far enough away to judge pose, clothing and work without close-up faces. Use the same geometry and camera in both passes. A numbered view establishes context. It rarely resolves how a joint works.

In `docs/evidence/<name>.md`, record round, build selection, seed, time, shutter, resolution, samples, camera list, inventory path and sheet order. Map every owned inventory label, including kit assets, to actual panels. Include effects without placement labels separately.

| Inventory label | Object and use | Construction or contact to check | Camera names | Clay / colour paths and panels | Numbered context |
| --- | --- | --- | --- | --- | --- |
| One exact label per row | What bears a load or moves | Where pieces lock, bear or fasten | Exact names from camera TSV | Include crop coordinates if used | Shot and time |

Check the sheets against both TSVs. The glob example sorts each row alphabetically by camera name. A tiny or hidden subject needs another view. The coordinator gives a fresh independent judge only the renders, references and rubric. Score each subject 0–5 for recognisability, construction and use. Clay limits the score, unseen assets fail, and the minimum sets the round score. Record every round and its worst three in `docs/LOG.md`. Builders revise and resubmit. At the stills gate all areas need at least 4 and the eight shots must match their references. Follow [PROMPT](PROMPT.md) and [CINEMATIC](CINEMATIC.md) for the eight 4K stills, status, original C++ score and scored preview animatic. Stop for operator approval before the full-resolution film.

### Plants, line and animals on the potters’ stair

Keep the olive rooted at (105.73,20.374,15.554) within its 4.27 × 4.09 m court. The high sprays of this `tree-court` may reach X = 100.8 above Y = 25.05. Between Y = 24.6 and 25.05 the overhang may reach X = 102.7, below that height X = 103.3. At Y = 24.85 and above, the crown may extend south to Z = 19.75 to cast moving shade on the stair. Check it against both roofs, their projecting brackets and the positions of the washing throughout the wind cycle. Keep at least 0.50 m clear of the line. Let the leaves cross the upper left of shot 4 without obscuring the sail. Copings have 0.39 m available for planters. Keep bases within 0.34 m diameter.

In selected residential courts an olive can spread out above the roofs. Where all adjacent roofs, lines and other fixtures within a 2.5 m radius end by 5.58 m above the root bed, allow limbs and leaves above 6.1 m to reach that radius. Check this house and its neighbours, including the moving laundry. Keep the lower branches inside the usual 1.5 m radius.

The two 111 × 103 mm posts at X = 99.902 and 104.098 carry the wash line at Y = 24.40, Z = 16.35. Tie round both. Concentrate the laundry at X = 102.4…103.84 and check both the still and the moving eye below it. The donkey stands at (101.55,19.36,24), yaw 0.08 radians on a level pad X = 100…104, Z = 22.1…26.1. Leave room on the east side for the handler. The other donkey is in the market, clear of the [exchange positions](evidence/market.md#people-and-passage).

In each pair publish the handler before the grip. At the hand allow a straight length of lead for the fingers to wrap around. Use the second anchor's yaw to give the tangent direction in plan. Keep this section horizontal and strain the rest of the rope towards the muzzle only when the animal turns away. Carry the slack below the hand. When checking the joint show the entire animal and handler together as well as the contact in isolation.

In the handler frame, the palm centre is (−0.285,1.03,0.365). The people builder fits a leather stop at (−0.360,1.03,0.365), running along X for 14 mm on either side. Its 12 mm outer radius increases to 15 mm at the raised lip. The animal builder leads the cord of 8 mm radius tangentially into this sleeve along +X. Check both donkeys through the turn of the head.

Houses supplies trained vines on timber shades in the small courtyards. Match their late summer fruit and leaves to the field vines. The fruit is deep purple-blue with variation by ripeness. Use yellow-green foliage in sun, shelter the crown under some folds, and leave narrow windows through the trellises.

### Interfaces checked in the assembled town

* **Drying lines.** The house builder owns the stud, plate, seat and bronze eye of `houses.hook`. Centre the ring 108 mm from its support. Its centreline radius is 31 mm with 6.5 mm section radius. Shape the shank smoothly into the far edge of the ring and keep the inside surface clear of the 10.2 mm rope. Cloth owns the turns, compression and whipping. The potters own the two stair posts. Keep their pins and gap fixed unless all pieces are checked through the wind cycle. Preserve the sightline to the sails from the street.
* **Tower cloth.** Wall builders own the plates, brace, stem and eye of `walls.eyes` on three towers. Keep the pair of centres 1.52 m apart, 512 mm off the stone. The 62 mm centreline radius and 13 mm section radius leave a 98 mm bore, taking the 90 mm staff from the cloth builder. Check the stay joint with the staff fitted, the clearance against the face through a full cycle and the end hardware in profile.
* **Lens checks.** Use [the east mole camera](COMPOSITION.md#eight-fixed-views) at dusk. The 28 mm lens moves from (44.4,6.35,240) to (54.45,3.65,243.29). Align the crossing of yard and mast on the cargo ship at 1655 with the crossing on `ships.left` at 1656. Recheck `ships.left` and `ships.right` for heel, yaw, clearance under the net and support under the stowed gear. Keep both bows clear of the temple crest. Match still 8 from 1764 onward. Protect the inner quay leads at X = −46 and −35 for `ships.west` and −18 and −5 for `ships.work`.
* **Court.** Check the market window again after changes to the ground, masonry, temple and planting. The [terrain survey](../tests/terrain.cpp) tests the published line on the rock, access works and dwellings. Check the moving cloth from the market eye to both (85,90,−80) and (85,95,−80). The lower point is the [composition mark](COMPOSITION.md#theatre-terrain-planting-acropolis-and-temple). Look through the stall awnings in the complete assembly to verify the gap beside the top landing.
* **Market crossing.** At the [end of the approach](../out/scratch/director-r3/square-a-colour.png) the wheel and table still show at the edges of panel 6. Reserve room for a party of three crossing at Y = 15, Z ≈ 67 and X = −14…−9 at 24 s. Let a second pair walk in the middle distance near (−7,15,64). The people builder checks them against the changing lens and the stall anchors. Keep them at least 10 m from the eye. Leave a clear view of the pack animal and keep the 3 m entrance lane clear through Z = 69.
* **Cloth at the cut.** Keep the madder mantle around the raised arm at both ends of the cut. The [right hand marks](../tests/director.cpp) at frames 719 in the square and 720 in the theatre coincide near (.437903,.526618). Hold the market lens at 22 mm for two beats, then ease to 28 mm. Preserve the open space beside the hands as the eye tracks toward the second group.
* **Temple corner.** Protect the point (97.55,96.25,−80.45) at the southeast corner for the cut from the court at 1151 into the upper order at 1152. Keep the two screen positions within half a pixel at 4K. The 35 mm lens starts at (84,91,−61). Check clearance against the curtain on the descent and keep the bowl centred at (100.98,86.125,−75.963) across the change to 180 mm at frame 1260.
* **Theatre rim.** Four cypresses just north of the theatre at Z = −92.5 cross the lit bowl in the [projection study](../out/scratch/director-r3/projection-a.txt). Keep their tops within 7, 7.5, 8.6 and 9 m of the ground respectively at X = −128, −119, −111 and −147. Recheck frame 1296 before introducing any taller planting there.
* **Hillside trees.** Keep the [lower pine](../out/scratch/director-r3/branch.txt) at (−237.55,60.39,−98.05). Frame the nearer tower in view 7 with an olive rooted in the [rock cleft](../out/scratch/director-r5/ledge.txt) at (−224.29,67.75005,−116.88). Sample the exposed rock triangles for the bedding under the roots. The bare terrain runs several metres below this ledge. Preserve the branch at the top right while keeping the sun path clear at x .88–1, y .20–.42 through the wind cycle. Recheck the sightlines with `build/vegetation_spur`, `build/sight_check` and `build/acropolis_check`, each with the assembled cache filename. The latter test covers the wild olive below the court by the gateway.
