# Galleys · round 1

The departing trireme passes the shipsheds under oars. All three banks work, with 27, 27 and 31 seats on each side. The lower sweeps pass through leathered ports. The middle bank bears on the wale and the upper on a braced outrigger. A narrow raised passage connects the two planked end decks. The paired steering oars are shipped, with the port tiller secured. The square linen sail is gathered under its overlapping yard and tied in unequal folds. The other three hulls lie stern first in the sheds with their long gear removed. The eye inlay, red bands and timber curls are reconstruction choices. The dimensions come from the harbour plan.

## Motion and water handoff

- The time-zero origin is (−86, 0, 210), positive local X forward and positive Z to starboard. The origin translates by (1.2, 0, 0) m/s and reaches X −73.04 at 10.8 seconds. No roll. The hull, rig, benches and fixed legs all have the same translation. The upper bodies pivot inside the folds at the belt. Each stroke has 48 poses. Both hands follow the loom, and inverse kinematics sets the bend at each elbow from the wrist and shoulder positions. The scene interpolator carries each pose with the parent velocity. The source checks reach for all three statures and samples clearance between adjacent tiers at 96 phases. Adjacent blade centre lines must clear 193 mm, slightly more than the full width of a blade.
- There are two `crew-galley` standing anchors at time zero. The helm is at (−100.84, 2.32, 210.273) facing yaw π/2 − .186. The free grip of the starboard tiller lies (+.41, +.89, +.26) from the feet. The lookout stands at (−71.16, 2.32, 210.273), yaw π/2 − .145. Both carry the vessel velocity. Standing crew belong to `life` and are absent from these tests.
- The stern wake begins at the aftermost crossing of the wearing shoe and mean water. The world-space initial point is approximately (−102.446, 0, 210), beam 3.016 m, trail length 27.2 m. The solver advances it at the same velocity. No wake is placed on the covered ways. The shader's outer test radius stays below 14.72 m at the very end of the trail.
- The scene currently has a moving stern wash. The water owner can use the port positions and phases below for individual blade wash. The rendered waterline has optical wave motion and fixed geometric height. There are no added mesh splashes.

### Blade contact, lower to upper

Row index i increases toward the bow. Use d = +1 on the starboard side and −1 on the port side. All measurements are metres.

| k | i inclusive | x stagger | pivot Y h | pivot half-breadth r | outer length L | toe half-breadth at entry and exit | peak toe depth |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | −13…13 | .413 | .430 | 1.596 | 3.06 | 4.510 | .140 |
| 1 | −13…13 | .103 | 1.035 | 2.042 | 3.18 | 4.933 | .319 |
| 2 | −15…15 | −.207 | 1.655 | 2.565 | 3.34 | 5.346 | .479 |

The pitch is .858 m. Each cycle lasts 2.4 s. At phase zero the blade is halfway through the drive with .750 m below water. Its last .775 m forms the blade. At 0.6 s it leaves the water .828 m aft of the pivot. At 1.2 s it feathers and clears the surface by .228 m at the toe. At 1.8 s it re-enters .828 m ahead of the pivot. The offset below shifts these events by at most 24 ms. The film shot covers one cycle from frame 288 through 359. The corresponding nominal exit, recovery and catch are frames 306, 324 and 342.

The following analytic centreline matches the sampled poses in [galleys.cpp](../../src/world/galleys.cpp). The small roll about the blade axis leaves this line fixed. P is the pivot. D runs to the toe. A centreline meets still water at P + D × h / (h + plunge) only during the drive when plunge is nonnegative. The toe line is exact at the stored keys and interpolated in between.

```cpp
float a = TAU * time / 2.4f + .0017f*i + .007f*d
        + .029f*sinf(3.1f*i + 5.2f*k + 1.33f*d);
float c = cosf(a), depth = .75f*h/(L-.75f);
float plunge = .5f*c*((depth+.228f) + (depth-.228f)*c);
V3 P{-86 + 1.2f*time + stagger + .858f*i, h, 210 + d*r};
V3 D{-.828f*sinf(a), -h-plunge, 0};
D.z = d*sqrtf(L*L-D.x*D.x-D.y*D.y);
```

## Bearing and clearance

The swept hull and rig fit X −103.7…3.7, Z 203.77…216.23 through 60 seconds. The builder tests 5,375 bed points on a half-metre grid in that lane, including the two end sections, requiring 0.60 m of clearance under the 1.02 m keel draft. The registration also checks the moving lens at every frame of the crossing. The closest camera remains more than 25 m beyond the yardarm in Z. The nearest northern working boats end before Z 164, and the eastern boats stay east of X 34. The inbound merchant remains south of this lane through the minute. The moving wake starts well east of the western mole and runs away from it.

The occupied bays are indices 0, 2 and 4, on the [harbour owner's ways](harbour.md). The centres at the keel shoe fall at t = −19.28, −21.16 and −18.96. Each vessel is pitched by −atan(.085) from the horizontal along the way. The bearing check transforms three transverse positions at five sections back into the way frame with 0.1 mm tolerance. The shoe is .213 m wide over the .50 m way. Seven pairs of shore feet .301 m wide bear on the .34 m ways at ±1.95 m. The sloping heads bear flush against the fifth strake and the feet are chocked and pinned. The paired stern falls run from quarter pins to the stop posts at t = −41.18 and s ± .88. The stern ends clear the stop at −40.52 by at least 1.8 m. The widest fixed assembly spans 5.33 m in 5.64 m. The highest curl rises less than 5.74 m vertically over the sloping centre way with 5.90 m available. The mast and yard remain off these hulls.

The lowest bank now sits at Y .239 with a long leg reach to separate sandal battens at Y .039. Close-fitted inner boards rise from Y .018 over the bilge and keep the geometric sea out of sight. The ends follow the upward sweep of the shoe. The three unoccupied vessels retain their cushions, foot rests and mast partners.

## Inspection set

Use the [inventory](../../out/scratch/galleys-r1/labels.tsv) and [cameras](../../out/scratch/galleys-r1/views.tsv) for the selection `--only terrain,harbour,ships,galleys`. The [isolated inventory](../../out/scratch/galleys-r1/dry.tsv) is from `--only galleys`. Each pair of sheets uses the same geometry, lens, time, shutter and seed. All panels read left to right, top to bottom in two columns. The main sheets have four panels in the order face, oblique, join and detail. Dimensions and settings follow the panel map.

| Inventory label | Object, use and contact | Camera order for panels 1–4 | Matched sheets | Numbered context |
| --- | --- | --- | --- | --- |
| `galleys.hull` | Departing ship, stock to shoe, staggered shell planks, rubbed stripes, plank fasteners, inlaid eye and end decks | galleys-hull-face, galleys-hull-oblique, galleys-hull-join, galleys-hull-detail | [Clay](../../out/scratch/galleys-r1/clay/hull.png) · [Colour](../../out/scratch/galleys-r1/colour/hull.png) | 1, 5, 7 |
| `galleys.banks` | Three staggered working levels, stepped support frames, bearing knees, tholes, strops and copper tacks securing a hide cuff at each through port | galleys-banks-face, galleys-banks-oblique, galleys-banks-join, galleys-banks-detail | [Clay](../../out/scratch/galleys-r1/clay/banks.png) · [Colour](../../out/scratch/galleys-r1/colour/banks.png) | 1 |
| `galleys.steering` | Twin quarter rudders, outboard bearing blocks, retaining cord and tiller through the head | galleys-steering-face, galleys-steering-oblique, galleys-steering-join, galleys-steering-detail | [Clay](../../out/scratch/galleys-r1/clay/steering.png) · [Colour](../../out/scratch/galleys-r1/colour/steering.png) | 1 |
| `galleys.rig` | Stepped mast, stays, falling lines through blocks, joined yard and folded sail below individual ties | galleys-rig-face, galleys-rig-oblique, galleys-rig-join, galleys-rig-detail | [Clay](../../out/scratch/galleys-r1/clay/rig.png) · [Colour](../../out/scratch/galleys-r1/colour/rig.png) | 1, 5 |
| `galleys.rowers` | 170 seated figures, padded seat contact, tunics over hips, both hands on each grip | galleys-rowers-face, galleys-rowers-oblique, galleys-rowers-join, galleys-rowers-detail | [Clay](../../out/scratch/galleys-r1/clay/rowers.png) · [Colour](../../out/scratch/galleys-r1/colour/rowers.png) | 1 |
| `galleys.oars` | Three ranks of working sweeps, blade reach, lashings and working surfaces at the tholes | galleys-oars-face, galleys-oars-oblique, galleys-oars-join, galleys-oars-detail | [Clay](../../out/scratch/galleys-r1/clay/oars.png) · [Colour](../../out/scratch/galleys-r1/colour/oars.png) | 1 |
| `galleys.hauled` | Three unoccupied hulls under cover. The bow projects over the running plank and the flat of the shoe bears farther in | galleys-hauled-face, galleys-hauled-oblique, galleys-hauled-join, galleys-hauled-detail | [Clay](../../out/scratch/galleys-r1/clay/hauled.png) · [Colour](../../out/scratch/galleys-r1/colour/hauled.png) | 1, 6, 8 |
| `galleys.shores` | Paired shores under the rounded hull, angled timber pad, chocks either side of the shoe, pinned heel on an outer timber | galleys-shores-face, galleys-shores-oblique, galleys-shores-join, galleys-shores-detail | [Clay](../../out/scratch/galleys-r1/clay/shores.png) · [Colour](../../out/scratch/galleys-r1/colour/shores.png) | 1, 6 |

### Hidden contacts, wake and timing

| Scope | Camera order and panel contents | Matched sheets |
| --- | --- | --- |
| Haul fixings with the shed present | galleys-hauled-aft, galleys-shores-line, galleys-shores-pin, galleys-shores-post. Panels 1 and 2 show both leads, 3 the quarter pin and seizing, 4 the turns round the actual rear stop | [Clay](../../out/scratch/galleys-r1/clay/lines.png) · [Colour](../../out/scratch/galleys-r1/colour/lines.png) |
| Clearer inspection of the same rigging and paired supports with the shed omitted | galleys-shores-line, galleys-shores-pin, galleys-shores-oblique, galleys-shores-detail. The stop post and timbers are intentionally absent throughout this sheet | [Clay](../../out/scratch/galleys-r1/clay/exposed.png) · [Colour](../../out/scratch/galleys-r1/colour/exposed.png) |
| Three dry hulls without the shed | galleys-hauled-overhead, galleys-hauled-seats, galleys-hauled-bilge, galleys-hauled-frames. Inspect empty rows, padding, planking, frames and the cut through to the port | [Clay](../../out/scratch/galleys-r1/clay/frame.png) · [Colour](../../out/scratch/galleys-r1/colour/frame.png) |
| Keel and blade shapes without water, then loaded blocks and feet inside the moving hull | galleys-hull-keel, galleys-oars-water, galleys-rig-tackle, galleys-rowers-floor | [Clay](../../out/scratch/galleys-r1/clay/load.png) · [Colour](../../out/scratch/galleys-r1/colour/load.png) |
| Unlabelled translating stern wake and blade contact | galleys-hull-stern, galleys-hull-wake, galleys-oars-blades at 0 then galleys-oars-blades at 1.2 s. Inspect the actual stern wake in colour panel 2. Water is opaque and unshaded in clay | [Clay](../../out/scratch/galleys-r1/clay/wake.png) · [Colour](../../out/scratch/galleys-r1/colour/wake.png) |
| Contact through a cycle | galleys-oars-cycle on the left, galleys-rowers-cycle on the right. Rows at 0, 0.6, 1.2 and 1.8 s show mid-drive, release, feather and catch | [Clay](../../out/scratch/galleys-r1/clay/stroke.png) · [Colour](../../out/scratch/galleys-r1/colour/stroke.png) |
| Arrested motion at 0 s | galleys-oars-join, galleys-rowers-face, galleys-rowers-oblique, galleys-rowers-join. Inspect the bearing and the shoulders, hands and seat without exposure blur | [Clay](../../out/scratch/galleys-r1/clay/freeze.png) · [Colour](../../out/scratch/galleys-r1/colour/freeze.png) |
| Four `sampleFilm` poses | galleys-film-288, galleys-film-306, galleys-film-324, galleys-film-342. Times are 9.6, 10.2, 10.8 and 11.4 s | [Clay](../../out/scratch/galleys-r1/clay/film.png) · [Colour](../../out/scratch/galleys-r1/colour/film.png) |
| Native recovery crop | galleys-film-324 at 10.8 s. A single 1480 × 878 pixel panel starting at (1180,744) in the 3840 × 2160 frame | [Clay](../../out/scratch/galleys-r1/clay/native.png) · [Colour](../../out/scratch/galleys-r1/colour/native.png) |
| Harbour context and end of the crossing | 1, 5, 6, 7, 8 at 0 s then galleys-film-359 at 11.96666667 s. The fifth and seventh cameras show the reverse of the galley. The sixth and eighth look towards the far sheds | [Clay](../../out/scratch/galleys-r1/clay/context.png) · [Colour](../../out/scratch/galleys-r1/colour/context.png) |

### Settings

The geometry seed is `0xacedcc31`, render seed 42. Time is zero except where a panel specifies otherwise. The shutter is centred, 1/60 s except for the stationary inspection settings below. The two caches on the development pod are `build/galleys-r1/scene.bin` and `build/galleys-r1/dry.bin`. Use the isolated cache for the frame and exposed sheets and panels 1 and 2 of load. Every other view uses the harbour cache. The regular panels use 1280 × 720, two indirect bounces, 8 samples per pixel in clay and 12 in colour. The sheets present these at 640 × 360. All film panels are independent poses, each sampled at the indicated frame divided by 30.

| Panels | Exposure in EV, clay / colour | Other overrides |
| --- | --- | --- |
| Default, including film, stroke, wake, frame and context | −.76 / 0 | None |
| Hull, oars and steering panel 4 | −.76 / 0 | Zero shutter |
| Banks panel 3, rowers panel 4 and rig panel 4 | +.62 / +1.14 | Zero shutter |
| Banks panel 4, load panel 4 | +1.82 / +3.21 | Zero shutter |
| Hauled panels 2–4 | +.40 / +1.38 | None |
| Shores panels 1–4 | +3.44 / +5.34 | 36 spp and three indirect bounces in each pass |
| Lines panels 1–4 | +4.28 / +6.16 | 36 spp and three indirect bounces in each pass |
| Exposed panels 1–4 | +.62 / +1.14 | 12 spp in each pass |
| Load panels 1–2 | +.07 / +.85 | None |
| Freeze panels 1–4 | −.76 / 0 | Zero shutter, 1440 × 810 at 14 spp, presented at 720 × 405 |
| Native | −.76 / 0 | 3840 × 2160 at 16 spp |

### Reproduction

The isolated scene has 77 meshes, 698,436 unique triangles and 3,333 placements. After a locked build per the [contract](../CONTRACT.md#build-render-and-inspect), run the following on the development pod. Use a fresh round directory for revisions. The commands demonstrate the hull sheet and the full resolution crop. For the other sheets substitute the exact camera list, time and overrides above.

```sh
ops/remote 'set -e
b=build/galleys-r1
o=out/scratch/galleys-r1
mkdir -p "$b"/{clay,colour} "$o"/{clay,colour}
./build/render --only galleys --cache "$b/dry.bin" --inventory "$o/dry.tsv"
./build/render --only terrain,harbour,ships,galleys --cache "$b/scene.bin" \
  --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv"
for pass in clay colour; do
  args=(--load "$b/scene.bin" --exposure 0)
  spp=12
  if [ "$pass" = clay ]; then
    args=(--load "$b/scene.bin" --clay --exposure -.76)
    spp=8
  fi
  ./build/render "${args[@]}" --w 1280 --spp "$spp" --out "$b/$pass" \
    --shot galleys-hull-face,galleys-hull-oblique,galleys-hull-join
  ./build/render "${args[@]}" --w 1280 --spp "$spp" --out "$b/$pass" \
    --shot galleys-hull-detail --shutter 0
  ./build/analyze sheet "$o/$pass/hull.png" 2 640 \
    "$b/$pass"/shotgalleys-hull-{face,oblique,join,detail}.png
  ./build/render "${args[@]}" --quality final --time 10.8 \
    --shot galleys-film-324 --out "$b/$pass/native.png"
  ./build/analyze crop "$b/$pass/native.png" "$o/$pass/native.png" 1180 744 1480 878
done'
```

### Observations

The [paired comparison](../../out/scratch/galleys-r1/compare.png) shows photographs on the left with matching numbered views on the right in order 1, 5, 6, 7 and 8. The long dark ship in shot 1 sits behind the west mole and in front of the shed mouths. Its position is farther left than in the photograph because the site plan fixes the departure lane. Shots 5 and 7 show the opposite side of the moving hull. In shot 6 the sheds are much smaller and partially obscured at right. The inspection sheets above resolve the hulls inside. At the rear of the shed, lifting the exposure reveals the paths to both posts, with visible sampling noise in the darkest corners. The exposed sheet isolates the fastenings there.

The [whole-frame statistics](../../out/scratch/galleys-r1/stats.txt) include the open terrain where the rest of the city will appear. Shot 1 has mean luma 105.15 and standard deviation 38.34 against 100.28 and 47.12 in the photograph. Shot 6 has similar mean luma to the photograph, 126.71 against 128.78, with stronger average saturation of 42.98% against 33.16%. Keep these differences in view when assessing the assembled city, planting, standing crew and evening lights.

For the harbour selection on the shared RTX A4500, the frame 324 native colour test traced in 11.109 seconds and took 11.491 seconds with readback and PNG, 12.437 seconds including startup. The corresponding clay frame took 5.084 seconds with readback and PNG, 5.912 seconds including startup. The native panel shows the waist overlap and the raised blades. Check the sole and foot braces in load panel 4 and the working grips in freeze panels 2–4.

# Galleys · round 2

The hull, crew positions, steering blade axes, wake origin and sweep paths are retained. Current sea optics and displacement belong to the [water assembly](sea.md). For the working parts in the following panels, the revision replaces the earlier cut of the linen, steering heads, support timbers and seated crew.

- **Long gear.** Eleven hanging sections share pinched cross sections at twelve gaskets, with one to three turns, seized ends and a braided foot rope. The upper returns roll back out over the next layer on each face. Follow the header up over the yard, the interrupted seams and the free hem. The end view shows the edge of the roll and the clew loop.
- **Steering.** A broad lever shoulder bears against the inner face of a square eye in the rudder head. A reduced tail passes through and takes a tapered key on the far side. A smaller transverse pin keeps the key in place. Two cheeks on a projecting beam retain the leather sleeve near the point of rotation. The helm grip still passes through world point (−100.43, 3.21, 210.533) at time zero. The steering shaft between local (−14.12, 3.211, ±1.526) and (−16.19, −.772, ±2.385) has its old rake and the same intersection with mean water.
- **Hands, bodies and oars.** Each seated figure now has one of twelve outfits and an independently chosen head. Twenty head variants differ in growth, parting, length, curls, facial hair and ties. Tunics bunch and return over the girdle. Each hand closes four shaped digits and a thumb at a fixed station along a rubbed section of the loom. The load turns in the fingers during feathering. Per-person reach, height, build, shoulder rotation, elbow plane, grip span, gaze, wrist rotation and lag vary within the common beat. The head turns at the neck while partly countering the lean of the trunk. At long reach the rower leans a little sooner to keep both elbows bent.
- **Supports.** Five different cuts of timber share the same lower and upper bearing planes. The broad cut foot sits on the narrow running timber. Tapered cross keys retain each transverse pin. Arched cheeks contain the thrust. At the head the hewn saddle and its replaceable leather packing follow the slope of the fifth strake. Short checks in the wood and rubbed faces concentrate along the grain and at the hammered ends.

## Motion and sea interface after displacement

There are 72 stored samples around the 2.4 second cycle with the endpoint omitted. This is one per film frame before individual phase shifts. The scene builder checks the shoulder–elbow and elbow–palm reach and both grip stations at each stored pose for all 170 active men. It tests adjacent blade spacing at 144 phases on both sides and rejects less than .193 m between blade centre lines. Positions between stored keys are interpolated by the existing scene sampler. All components translate at 1.2 m/s as before. The [blade equations](#blade-contact-lower-to-upper) still apply.

Wave geometry now moves above and below the old mean-water plane. The sole is raised 24 mm to Y .042 and the lower footrests to .063. The lower heel is moved back 24 mm to keep it clear of the seat ahead. The water solver can use the following conservative interior test at a converged sea hit. This is an interface description for the water owner. The vessel does not modify the shader.

Relative to the origin above, the planking begins to rise and narrow 12 m either side of amidships. The local unpitched plank profile is piecewise linear between the edge heights in the source. The plank is 54 mm thick. Leave 19 mm of shell outside the exclusion, measured after scaling for the ends, with the margin inside the outer plank face. Restrict the test to the region above Y .026, 16 mm below the sole. With the sole following max(.042, rise − .400), water below h −.425 is also hidden. The deepest side at the keel projects 1.02 m below still water. The shoe reaches mean water at local X approximately −16.446 and +17.14.

```cpp
// For a moving rowing wake w, after root convergence at p and ray time time.
float x=p.x-w.stern.x-w.velocity.x*time-16.446f;
float z=fabsf(p.z-w.stern.z);
float u=saturate((fabsf(x)-12.f)/5.24f);
float h=p.y-u*u*u*(x<0?1.67f:1.082f);
float b=1-u*u*(1.52f-.556f*u);
float r=h<-.404f?mix(1.167f,1.346f,(h+.587f)/.183f)
       :h<-.195f?mix(1.346f,1.457f,(h+.404f)/.209f)
       :h< .034f?mix(1.457f,1.517f,(h+.195f)/.229f)
       :h< .254f?mix(1.517f,1.559f,(h-.034f)/.220f)
                :mix(1.559f,1.633f,(h-.254f)/.352f);
bool interior=fabsf(x)<17.15f && p.y>=.026f && h>=-.425f && z<r*b-.019f;
```

## Round 2 inspection map

The [isolated inventory](../../out/scratch/galleys-r2/dry.tsv), [harbour inventory](../../out/scratch/galleys-r2/harbour.tsv) and [city inventory](../../out/scratch/galleys-r2/labels.tsv) agree on the count, effective triangles and shutter bounds of each galley label. The [harbour cameras](../../out/scratch/galleys-r2/hviews.tsv) and [assembled cameras](../../out/scratch/galleys-r2/views.tsv) include the named shots below. The isolated selection contains 112 meshes, 1,157,148 unique triangles and 3,549 placements, including 1,530 parts for 170 working rowers. Rig, steering, rowers and shores are the four revised assemblies. The other labels are shown where the new pieces bear on them. The standing crew belong to `life`.

Read left to right, then down, in both passes. Each [clay](../../out/scratch/galleys-r2/clay/) panel has the same lens, seed, geometry, time and shutter in [colour](../../out/scratch/galleys-r2/colour/). The main four pairs show the face, oblique, join and detail in that order.

| Label | Two-column panel order | Checks | Numbered context |
| --- | --- | --- | --- |
| `galleys.rig` | [Rig clay](../../out/scratch/galleys-r2/clay/rig.png) · [colour](../../out/scratch/galleys-r2/colour/rig.png) · galleys-rig-face, galleys-rig-oblique, galleys-rig-join, galleys-rig-detail | Standing and running lines, mast and yard attachment, uneven brailing from aft | 1 |
| `galleys.rig` | [Cloth clay](../../out/scratch/galleys-r2/clay/cloth.png) · [colour](../../out/scratch/galleys-r2/colour/cloth.png) · galleys-rig-linen, galleys-rig-fold, galleys-rig-gasket, galleys-rig-clew | Opposite face, return folds, seized ends and edge of the rolled sail | 1 |
| `galleys.steering` | [Steering clay](../../out/scratch/galleys-r2/clay/steering.png) · [colour](../../out/scratch/galleys-r2/colour/steering.png) · galleys-steering-face, galleys-steering-oblique, galleys-steering-join, galleys-steering-detail | Rudders, braced beam, lashings and through joint | 1 |
| `galleys.steering` | [Helm clay](../../out/scratch/galleys-r2/clay/helm.png) · [colour](../../out/scratch/galleys-r2/colour/helm.png) · galleys-steering-key, galleys-steering-pad, galleys-steering-collar, galleys-steering-grip | Outer key, jaw, chafe sleeve and the lever in use | 1 |
| `galleys.hull` and `galleys.steering` against `life.helm` | [Contact clay](../../out/scratch/galleys-r2/clay/contact.png) · [colour](../../out/scratch/galleys-r2/colour/contact.png) · galleys-hull-stern, galleys-steering-detail, galleys-steering-grip, life-helm-detail | Follow the right hand back through the lever to the shaft on the starboard quarter | 1 |
| `galleys.rowers` | [Rowers clay](../../out/scratch/galleys-r2/clay/rowers.png) · [colour](../../out/scratch/galleys-r2/colour/rowers.png) · galleys-rowers-face, galleys-rowers-oblique, galleys-rowers-join, galleys-rowers-detail | Assembly, varied postures, seat and wrist, fingers closing on the loom | 1 |
| `galleys.rowers` against `galleys.hull` and `galleys.banks` | [Posture clay](../../out/scratch/galleys-r2/clay/posture.png) · [colour](../../out/scratch/galleys-r2/colour/posture.png) · galleys-rowers-catch, galleys-rowers-collar, galleys-rowers-water, galleys-rowers-sandal | Fore and aft of the mast, the lowest board and the toes against the stretcher | 1 |
| `galleys.banks` and `galleys.oars` | [Bearings clay](../../out/scratch/galleys-r2/clay/bearings.png) · [colour](../../out/scratch/galleys-r2/colour/bearings.png) · galleys-banks-face, galleys-banks-join, galleys-oars-join, galleys-oars-detail | Rowing stations, frames, leathered shaft and thole | 1 |
| `galleys.shores` | [Shores clay](../../out/scratch/galleys-r2/clay/shores.png) · [colour](../../out/scratch/galleys-r2/colour/shores.png) · galleys-shores-face, galleys-shores-oblique, galleys-shores-join, galleys-shores-detail | Through the shed, shoe to centre way and full prop on the side way | 1, 6 |
| `galleys.shores` | [Pads clay](../../out/scratch/galleys-r2/clay/pads.png) · [colour](../../out/scratch/galleys-r2/colour/pads.png) · galleys-shores-foot, galleys-shores-bolt, galleys-shores-seat, galleys-shores-loaded | Cheeks, pin, angled saddle and a second prop one station back | 1, 6 |
| `galleys.shores` | [Bare clay](../../out/scratch/galleys-r2/clay/bare.png) · [colour](../../out/scratch/galleys-r2/colour/bare.png) · galleys-shores-foot, galleys-shores-bolt, galleys-shores-seat, galleys-shores-underside | Same details without the shed and way, plus the underside showing how the foot pins go down into the running timber | 1, 6 |
| `galleys.hauled` and `galleys.shores` | [Ways clay](../../out/scratch/galleys-r2/clay/ways.png) · [colour](../../out/scratch/galleys-r2/colour/ways.png) · galleys-hauled-face, galleys-hauled-join, galleys-shores-face, galleys-shores-loaded | View in from sea to the bowed keel and its bearings | 1, 6 |

### Paired phases, crops and assembled views

| Labels or subject | Panel order, timing and framing | Pair |
| --- | --- | --- |
| `galleys.rowers`, `galleys.oars` | galleys-backs-0, galleys-blades-0, galleys-backs-1, galleys-blades-1, galleys-backs-2, galleys-blades-2, galleys-backs-3, galleys-blades-3. Rows at 0, .3, .6 and .9 s cover the end of the drive, release and initial recovery. The lenses follow the same rowing stations throughout. | [Drive clay](../../out/scratch/galleys-r2/clay/drive.png) · [colour](../../out/scratch/galleys-r2/colour/drive.png) |
| `galleys.rowers`, `galleys.oars` | galleys-backs-4, galleys-blades-4, galleys-backs-5, galleys-blades-5, galleys-backs-6, galleys-blades-6, galleys-backs-7, galleys-blades-7. Rows at 1.2, 1.5, 1.8 and 2.1 s cover the return, catch and first pull. | [Return clay](../../out/scratch/galleys-r2/clay/return.png) · [colour](../../out/scratch/galleys-r2/colour/return.png) |
| `galleys.rowers`, `galleys.banks`, `galleys.hull` | galleys-bottom-0, galleys-feet-0, galleys-bottom-2, galleys-feet-2, galleys-bottom-4, galleys-feet-4, galleys-bottom-6, galleys-feet-6. Rows at 0, .6, 1.2 and 1.8 s show the lower bench, hands and stretcher. | [Feet clay](../../out/scratch/galleys-r2/clay/feet.png) · [colour](../../out/scratch/galleys-r2/colour/feet.png) |
| Water contact under the rowers | galleys-feet-6 at 1.8 s, 1088 × 418 crop from (170,302) in the preceding eighth panel. Light reflected along the wet boards to either side of the cleat reveals the wave intruding at this phase. Retest this view after changing the water solver. | [Sole clay](../../out/scratch/galleys-r2/clay/sole.png) · [colour](../../out/scratch/galleys-r2/colour/sole.png) |
| Entire assembled crossing | galleys-film-288, galleys-film-306, galleys-film-324, galleys-film-342, galleys-film-359 at 9.6, 10.2, 10.8, 11.4, 11.96666667 s. Panel 6 shows numbered view 1 at time zero. | [Film clay](../../out/scratch/galleys-r2/clay/film.png) · [colour](../../out/scratch/galleys-r2/colour/film.png) |
| `galleys.rowers`, `galleys.oars`, `galleys.banks` | galleys-film-324 at 10.8 s, a single 1480 × 878 crop from (1180,744) in the full 3840 × 2160 image. Check release height, elbow and hand position, clothing at the waist. | [Native clay](../../out/scratch/galleys-r2/clay/native.png) · [colour](../../out/scratch/galleys-r2/colour/native.png) |
| Assembled city | 1, 6, galleys-steering-face, galleys-rig-oblique at 0 s. The passing and stowed hulls are on the west side of the harbour. The berth in 6 is on the opposite side. | [Port clay](../../out/scratch/galleys-r2/clay/port.png) · [colour](../../out/scratch/galleys-r2/colour/port.png) |

### Round 2 capture settings

Geometry seed `0xacedcc31`, render seed 42. All measurements use a centred shutter. Time zero unless given above. The stationary checks use a zero-width shutter. The port, film, native, bare, shores and pads sheets use 1/60 s, as do panels 3 and 4 of ways. All use the registered camera's light and optics. Clay forces the neutral morning sky. Denoising is on. Read 704 × 396 panels in rows of two except the two crops and the reference comparison.

| Panel | Width × height, indirect bounces | Samples per pixel, clay / colour | EV, clay / colour |
| --- | --- | --- | --- |
| Standard face, oblique and detail unless specified below | 1280 × 720, 2 | 9 / 15 | −.70 / 0 |
| Rowers 4, contact 4, bearings 2, ways 2 | 1280 × 720, 2 | 18 / 18 | +.15 / +.70 |
| Posture 3 and 4 | 1280 × 720, 2 | 20 / 20 | +.95 / +2.02 |
| Bare | 1280 × 720, 2 | 16 / 16 | +.91 / +2.39 |
| Shores, pads, ways 3 and 4 | 1280 × 720, 3 | 32 / 32 | +3.31 / +5.22 |
| Feet and sole | 1280 × 720, 2 | 9 / 15 | +.95 / +2.02 |
| Drive and return | 1152 × 648, 2 | 9 / 15 | −.70 / 0 |
| Port and film except film 3 | 1440 × 810, 2 | 9 / 15 | −.70 / 0 |
| Film 3 and native | 3840 × 2160, 2 | 16 / 16 | −.70 / 0 |

The frozen renderer has SHA-256 `6250ec1660c550ee6f1f73b19f3e31c755523128b56bc33a5f335fe37816329d`. Files on the development pod are under `build/galleys-r2/`. Use `dry.bin` from `--only galleys` for bare, `city.bin` with all modules for port, film and native, and `harbour.bin` from `--only terrain,harbour,ships,galleys,life` for all other panels except the three steering sheets below. The city cache has 39,512,554 unique triangles, 1,690,163 placements and 84 lamps. The harbour selection has 16,935,803 triangles and 484,312 placements.

The first assembled close view exposed a groove where the curved lever met the straight palm grip. I replaced this transition with one contoured length, leaving the steering axis and grip centre fixed. The steering, helm and contact sheets use the updated harbour selection `helm.bin` for both passes. [Final inventory](../../out/scratch/galleys-r2/helm.tsv) · [final isolated inventory](../../out/scratch/galleys-r2/helm-dry.tsv) · [helm cameras](../../out/scratch/galleys-r2/helmviews.tsv). The last fitting adds 898 unique triangles to the galley total, now 1,158,046 with unchanged placement count. The moving hull, rowers, shore supports, sail and blade paths are identical. The standing actors reflect the contemporaneous life build. The city and main harbour sheets precede that final adjustment under the wrapping.

After a locked build, the following reproduces the water check on current sources. For the other panels use the selections, overrides, exact names and times recorded above.

```sh
ops/remote 'set -e
b=build/galleys-r2-check
o=out/scratch/galleys-r2-check
mkdir -p "$b" "$o"
cp build/render "$b/render"
"$b/render" --only terrain,harbour,ships,galleys,life --cache "$b/harbour.bin" \
    --inventory "$o/harbour.tsv" --list-cameras "$o/hviews.tsv"
for pass in clay colour; do
    opts=(--clay --spp 9 --exposure .95)
    if [ "$pass" = colour ]; then opts=(--spp 15 --exposure 2.02); fi
    "$b/render" --load "$b/harbour.bin" "${opts[@]}" --time 1.8 --shutter 0 \
        --shot galleys-bottom-6,galleys-feet-6 --w 1280 --out "$b/$pass"
    ./build/analyze crop "$b/$pass/shotgalleys-feet-6.png" "$o/$pass.png" 170 302 1088 418
done'
```

### What the assembled views show

The [side-by-side comparison](../../out/scratch/galleys-r2/comparison.png) places references 1 and 6 at left and the city selections at right, in that order. In view 1 the moving vessel crosses the water behind the western mole with the sheds directly beyond. Its position remains farther left than in the reference. At the berth the right side of the frame hides much of the sheds behind other boats and the awnings. The large gathered sail at this berth belongs to the merchant. Compare its reference folds against the galley's own cloth sheet. The [whole-frame statistics](../../out/scratch/galleys-r2/stats.txt) give mean luma 98.81 against 100.28 in view 1 and 123.10 against 128.78 in view 6. Saturation averages 40.74% against 40.60% in 1 and 37.63% against 33.16% in 6.

In drive, follow the man in the light tunic and blue sash as his shoulders move back. The man to his right carries his elbow and chin lower on the return. The seats and foot braces stay fixed in the ship. In contact panel 4 the tiller enters the bindings continuously and the right fingers wrap its reduced section. The current sea intrudes above the inner boards at 1.8 s, shown in sole. The current marine wear also places some blue-green staining too high along the central passage and the painted rail. The X-grain mesh has local X directed down, so a wear calculation using height in the timber frame should reverse that component here. Both observations have been passed to the coordinator for the respective shader work.

On the shared development RTX A4500, the full-city native colour test at frame 324 traced in 16.948 s and took 17.329 s with readback and PNG. The corresponding clay test took 8.228 s with readback and PNG. The shuttered film panels and the fixed-phase samples leave continuous motion between those instants for the next assembled rehearsal.

## Round 3 · the catch, the port quarter and the loaded ways

I retained the [blade clock](#blade-contact-lower-to-upper), both steering axes, the two crew anchors and all three way transforms. The unchanged sail, active strakes, steering grip on the starboard quarter, bench frames and oars have their detailed panels in rounds 1 and 2. The added work is confined to the seated figures, the port assembly and the hauled vessels and their removable kit.

- The lap hangs over each thigh and sags down the middle. A 3.8 mm return, a turned rim and a sewn line follow the changing length of the open front edge. The formerly closed end concealed a 22 mm gap below the sitter. The seat now carries the flattened return at 1.5 mm above the bench datum on a cushion whose crown reaches 2–6 mm. See the bench-height view below.
- Each tier on each side draws from a separate shuffle of 32 heads, without replacement in that tier. Jaw, nose, cheek, brow, eyelid, ear and mouth profiles vary along with the cut and tie of the hair. Centre of gaze, rock, shoulder reach, the timing of the turn, elbow lead, muscle volume and hand spacing vary separately. A garment or head can recur on another tier or across the hull.
- The shoulder advances as the reach approaches its limit. The elbow folds outward at the finish and the heel of the hand turns with the approaching forearm. The fingers keep their station on the grip as the shaft feathers. The whole upper body pivots above the loaded hips. The lap and the planted feet remain with the seat.
- At the port pivot a replaceable leather liner follows the inner face of each jaw. Grease marks collect on the turning sleeve between the edge seizings. A short, tensioned keeper runs off the wrapping on the idle lever to the horn aft. The starboard grip stays in the helmsman's hand.
- The dry hull has worn lines on the side of its shoe where the ends of the removable blocks meet it. The tapered cheeks fit the shoe and leave the centre bearing on the half-metre timber. They have a compressed liner with grease at the edges. At each lateral shore the leather between saddle and strake meets the actual plane of the fifth plank, thickens at its free edges and carries small irregular beads of grease. The base remains flat on the side run at 1.95 m off centre.

### Checks between poses

At every one of the 72 keys, the arm ends must coincide with elbow and wrist, and each hand station with the loom, to within 0.01 mm. A trial between keys exposed a pole reversal in the folded elbow. The corrected elbow plane travels with the reach. The forearm uses the same plane so it cannot twist around a near-parallel shaft. The build also checks the half-step through every interval, including the one crossing the seam. For each fixed-length lever the maximum departure from its straight chord at the midpoint of a circular arc is half the chord length times the tangent of one quarter the angle. The joint centre moves linearly between keys. The wrist bound sums both contributions there. The measured maxima over 24,480 arm intervals were 0.543 mm at the elbow, 0.458 mm at the wrist and 0.232 mm at the centre of the grip. The retained checks reject more than 0.75, 0.75 and 0.31 mm respectively. This checks centre positions. The sheets show finger surfaces and fabric clearance at selected times.

### Bearing in the sheds

A line of shadow under a cheek in keel panel 4 warranted a check against the surface triangles of the harbour timbers. Their upper faces include shallow cuts and three deeper irregular checks running lengthwise. The shoe and blocks are dressed to the nominal plane. The trial found a small clearance on the hand-worked surfaces. I added tallow under the shoe, lateral feet and keyed blocks at compressed thicknesses of 3.5, 2.9 and 1.7 mm. Each lies directly on the underside of its load. The deep checks remain partly open.

The [contact log](../../out/scratch/galleys-r3/contacts.txt) records the perpendicular distance from the underside of the wood to the actual running face in millimetres. Set `POLIS_GALLEYS_AUDIT=1` on an uncached build of the world for this check. The probe intersects the individual `harbour.slip` triangles in vessel coordinates. It samples 11 stations 72 mm apart at each of the seven pairs of shores, plus five offsets across the shoe and the width of each foot. It also samples three offsets on each keyed block. A count indicates how many of these sites lie within the thickness of the dressing. The other sites are over deeper scores. These are point samples, so the counts do not give a percentage of surface area in contact.

| Slip | Shoe, part 0 | Side feet, part 1 | Blocks, part 2 |
| --- | --- | --- | --- |
| 0 | 0.439–8.548 mm, 358/385 | 0.048–10.373 mm, 677/770 | 0.037–2.587 mm, 125/132 |
| 2 | 0.422–11.743 mm, 376/385 | 0.061–11.412 mm, 709/770 | 0.078–2.727 mm, 117/132 |
| 4 | 0.544–9.392 mm, 367/385 | 0.012–10.477 mm, 728/770 | 0.054–2.494 mm, 129/132 |

### Round 3 panel key

All panels read left to right in rows of two. Use the [clay sheets](../../out/scratch/galleys-r3/clay/) before the [colour sheets](../../out/scratch/galleys-r3/colour/). The [camera list](../../out/scratch/galleys-r3/views.tsv), [assembled inventory](../../out/scratch/galleys-r3/labels.tsv) and [isolated inventory](../../out/scratch/galleys-r3/isolated.tsv) are for this revision. The inventory is at time zero. Views 1 and 6 are the context throughout.

| Inventory label | Panel numbers and contact |
| --- | --- |
| `galleys.rowers` | Rowers 1–4, seat 1–4, lap 1–4 and grip 1–4. Follow the same upper bank groups across catch and drive 1–8, then the low row in boards 1, 3 and 5. |
| `galleys.steering` | Rudder 1–4 to bearing 1–4 to lever 1–4. Follow the port blade up to the idle lever. |
| `galleys.hauled` | Enter 1–4, isolated 1–4, props 1–4, keel 1–4, bedding 1–2 and lining 1–2. |
| `galleys.shores` | Isolated 1–6, props 1–4, lining 1–4, keel 2–4 and bedding 1–2. |
| `galleys.hull` | Rudder 1–4, bearing 1–2, lever 3–4, boards 2, 4 and 6, sole. |
| `galleys.banks` | Seat 1–4, rowers 1–3, lap 4, boards 1–6, sole and film 1–4. |
| `galleys.oars` | Grip 1–4, lap 4, all panels of catch, drive, lift and film. |
| `galleys.rig` | The lower stays, mast and tackle in film 1–4, blocks in the right column of catch and drive. The full sail and attachments are unchanged from round 2. |
| Water and motion | Boards 1–6, sole, rudder 1–2, lift 1–4 and film 1–4. Water geometry and shading belong to the [water owner](sea.md). |

| Matched sheets | Cameras in order | What to inspect |
| --- | --- | --- |
| [town clay](../../out/scratch/galleys-r3/clay/town.png) · [colour](../../out/scratch/galleys-r3/colour/town.png) | 1, 6 | All assemblies in context at zero. Look behind the west mole in 1. The merchant alongside the landing hides the distant slips in 6. |
| [enter clay](../../out/scratch/galleys-r3/clay/enter.png) · [colour](../../out/scratch/galleys-r3/colour/enter.png) | harbour-slip-angle, harbour-slip-enter, galleys-channel-east, galleys-channel-west | Six bays and three loaded slipways. Follow the outer skids to the bows in bays 4 and 0. |
| [isolated clay](../../out/scratch/galleys-r3/clay/isolated.png) · [colour](../../out/scratch/galleys-r3/colour/isolated.png) | galleys-side-west, galleys-side-east, galleys-shores-oblique, galleys-shores-seat, galleys-shores-bolt, galleys-shores-foot | The two outside hulls with the sheds and rails removed for inspection. Peg ends, faces, wedges and fitted pads. |
| [props clay](../../out/scratch/galleys-r3/clay/props.png) · [colour](../../out/scratch/galleys-r3/colour/props.png) | galleys-shores-face, galleys-shores-oblique, galleys-heel-east, galleys-heel-west | Looking aft along the starboard rail of bay 4, then the forward struts from port in bay 4 and starboard in bay 0. |
| [keel clay](../../out/scratch/galleys-r3/clay/keel.png) · [colour](../../out/scratch/galleys-r3/colour/keel.png) | galleys-keel-fall, galleys-keel-pair, galleys-keel-block, galleys-keel-key | Run of the wearing shoe. Lateral and keel support together. Loaded block and rails from either side. |
| [bedding clay](../../out/scratch/galleys-r3/clay/bedding.png) · [colour](../../out/scratch/galleys-r3/colour/bedding.png) | galleys-keel-edge, galleys-keel-scarf | Close along the transverse ledge of the central runner at bay 0. |
| [lining clay](../../out/scratch/galleys-r3/clay/lining.png) · [colour](../../out/scratch/galleys-r3/colour/lining.png) | galleys-pad-east, galleys-pad-west, galleys-shores-foot, galleys-shores-bolt | Opposite pads on two different hulls. Peg through base and retaining key through the horizontal bolt. |
| [rudder clay](../../out/scratch/galleys-r3/clay/rudder.png) · [colour](../../out/scratch/galleys-r3/colour/rudder.png) | galleys-port-face, galleys-port-oblique, galleys-port-span, galleys-port-path | Whole immersed steering oar, brace, pivot and lever from outboard and abeam. |
| [bearing clay](../../out/scratch/galleys-r3/clay/bearing.png) · [colour](../../out/scratch/galleys-r3/colour/bearing.png) | galleys-port-low, galleys-port-join, galleys-port-flank, galleys-port-lining | Lower support under the jaws, inclined shaft, horn, compression and lubrication. |
| [lever clay](../../out/scratch/galleys-r3/clay/lever.png) · [colour](../../out/scratch/galleys-r3/colour/lever.png) | galleys-port-detail, galleys-port-head, galleys-port-tail, galleys-port-horn | Port through-key and mortise, sweep of tiller, keeper and terminal wraps. |
| [rowers clay](../../out/scratch/galleys-r3/clay/rowers.png) · [colour](../../out/scratch/galleys-r3/colour/rowers.png) | galleys-rowers-face, galleys-rowers-oblique, galleys-rowers-join, galleys-rowers-detail | Assembled benches from both ends, belt and hand contact. |
| [seat clay](../../out/scratch/galleys-r3/clay/seat.png) · [colour](../../out/scratch/galleys-r3/colour/seat.png) | galleys-rowers-oblique, galleys-rowers-join, galleys-rowers-seat, galleys-rowers-sash | Upper bank, seat over cushion and folded return beneath moving sash. |
| [catch clay](../../out/scratch/galleys-r3/clay/catch.png) · [colour](../../out/scratch/galleys-r3/colour/catch.png) | galleys-reach-4, galleys-backs-4, galleys-reach-5, galleys-backs-5, galleys-reach-6, galleys-backs-6, galleys-reach-7, galleys-backs-7 | Each row tracks two groups from 1.2 to 2.1 s in .3 s steps. The third row is the catch. |
| [drive clay](../../out/scratch/galleys-r3/clay/drive.png) · [colour](../../out/scratch/galleys-r3/colour/drive.png) | galleys-reach-0, galleys-backs-0, galleys-reach-1, galleys-backs-1, galleys-reach-2, galleys-backs-2, galleys-reach-3, galleys-backs-3 | Same seats after the loop. Rows at 0, .3, .6 and .9 s. The third row is the finish. |
| [grip clay](../../out/scratch/galleys-r3/clay/grip.png) · [colour](../../out/scratch/galleys-r3/colour/grip.png) | galleys-hands-0, galleys-hands-2, galleys-hands-4, galleys-hands-6 | Fixed hand stations at 0, .6, 1.2 and 1.8 s. Watch the changing wrist to forearm angle. |
| [lap clay](../../out/scratch/galleys-r3/clay/lap.png) · [colour](../../out/scratch/galleys-r3/colour/lap.png) | galleys-knees-2, galleys-knees-4, galleys-knees-6, galleys-thumb-2 | Open hem over the thighs at .6, 1.2 and 1.8 s. Opposing thumbs on the handle at .6 s. |
| [boards clay](../../out/scratch/galleys-r3/clay/boards.png) · [colour](../../out/scratch/galleys-r3/colour/boards.png) | galleys-bottom-6, galleys-feet-6 | Both cameras in each row at 1.7, 1.8 and 1.9 s. Advance of the ship relative to the still camera, braces and dry boards. |
| [sole clay](../../out/scratch/galleys-r3/clay/sole.png) · [colour](../../out/scratch/galleys-r3/colour/sole.png) | galleys-feet-6 | Centre row right from boards. Crop at (170,302), 1088 × 418 at 1.8 s. |
| [lift clay](../../out/scratch/galleys-r3/clay/lift.png) · [colour](../../out/scratch/galleys-r3/colour/lift.png) | galleys-oars-cycle, galleys-blades-3 | Same two cameras at .85 then .92 s. Liquid release and separation from the surfaces. |
| [film clay](../../out/scratch/galleys-r3/clay/film.png) · [colour](../../out/scratch/galleys-r3/colour/film.png) | galleys-film-288, galleys-film-306, galleys-film-324, galleys-film-342 | Registered film poses at 9.6, 10.2, 10.8 and 11.4 s as the vessel passes the sheds. |

### Round 3 capture settings

A locked build on the development pod produced the frozen executable `build/galleys-r3/frozen`, SHA-256 `558dc25db993318f4c89c9ea53a0651758947b5853f27b84118a174c9067b4d5`. The geometry seed is `0xacedcc31` and the render seed is 42. The isolated selection used `--only galleys` directly and contains 126 meshes, 1,538,862 triangles and 3,564 placements. The full build in `build/galleys-r3/city.bin` includes 31,187 meshes, 54,483,950 triangles, 2,052,400 placements and 84 lamps. Only the three vessels in the sheds take the new shoe dressing. The moving vessel has no additional underwater geometry.

Use the exact camera names above, time zero except for the listed phases, zero shutter except for film at 1/60 s, default optics and light, and denoising on. Generate clay with `--clay` and colour with the same view and time. The sheets use `analyze sheet` with two columns of 576 × 324 panels. Sole retains native pixels. Unless overridden in the table, frames use 1088 × 612, 2 indirect bounces, 9 samples per pixel and −0.62 EV in clay, 14 samples and +0.10 EV in colour.

| Sheets | Selection | Changes in clay / colour |
| --- | --- | --- |
| Catch, drive, grip, lap and seat | Isolated | Defaults |
| Isolated | Isolated | Panel 1 at +0.44 / +1.24 EV, 2 at defaults, 3–6 at +1.44 / +2.99 EV |
| Town, rudder, bearing, lever, rowers | Full city | Defaults except colour at +1.08 EV for rudder 1–3, bearing 1, 2 and 4, lever 1 and rowers 4 |
| Enter | Full city | Panel 1 at defaults, 2–4 at 13 samples, +0.86 / +2.80 EV |
| Props, keel, bedding and lining | Full city | 3 indirect bounces, 24 samples, +3.22 / +5.12 EV. For props 4, keel 3 and bedding 1–2 use 38 samples at +6.88 EV in colour. Lining panel 2 uses 32 samples at +4.83 / +6.76 EV |
| Boards and sole | Full city | 1280 × 720, 13 samples, +1.01 / +2.15 EV |
| Lift | Full city | 12 samples |
| Film | Full city | 1536 × 864, 1/60 s |

### Observations from the assembled views

The earlier incursion across the foot brace is absent in boards at 1.7, 1.8 and 1.9 s. The same crop as in round 2 shows continuous grain, fitting shadows and light on the boards. The raised edge of the stretcher hides the toes. On the lift, the streams visible in clay at .85 s separate into drops by .92 s. In colour the reflected light on the blades is stronger than the small transparent drops against the wash. The [water study in clay](../../out/scratch/sea-r5/clay/drain.png) and [colour](../../out/scratch/sea-r5/colour/drain.png) has tighter coverage.

The first colour trial exposed skin through a fold below the thigh. The revised lap now follows the envelope of the bent leg and the seam stays visible at all three sampled positions. Each tier shares the oar rhythm. In the left column of catch, the man in blue reaches with the near shoulder while his neighbours carry their elbows at different heights. At the finish the man at the right has his head tilted back and the near hand curled farther round the shaft. The repeated motion is still periodic over 2.4 seconds.

The dark side of the hull in [reference 6](../../refs/ref6.png) shows a lit rim at the pivot. The port lever and jaw in this assembly catch direct light at their top edges. The idle lever is tied off on this side, with the active steering hand on the far rail. The low eye in enter follows the approach from the west basin. Bright columns at the edges of the frame lose some highlight detail in the exposures for the shadowed hull. In the ship interiors and under the ways these are inspection exposures. The numbered and moving views retain the normal balance. The three vessels in the sheds and the working ship remain farther west than the group visible in [reference 1](../../refs/ref1.png).

## Round 4 · From the bench to the greased way

The lower stop was 14.5 mm inside the tip of the sandal. I moved its working face aft, cut a rebate in the footboard and passed two wedged pegs down through the shoulders. A cross peg holds each dowel. The dipped facing folds over the stop where each foot bears. Sandals have two courses of sole, seated strap ends and individual toes. In the lowest tier the 21 mm board lands on the inner sole at 42 mm and takes the sandal at 63 mm above the water datum. In the other tiers the 51 mm board lands on the extended bearers 439 mm below the seat. At each toe the leather gives slightly around the turned edge of the sole.

One continuous return of the tunic now follows the weight on the cushion, the rise of both thighs and the hollow between them. A gathered fold below the girdle takes 54% of the pitch, 48% of the roll and 51% of the turn of the upper body. It shortens as the man bends. A shallower deltoid meets an asymmetric slope between neck and shoulder. The arm solver, individual timing, oar axes, seat centres and blade trajectories remain those of round 3. The 170 additional moving placements are the short gathered folds. The only other changes aboard are the sandal, board and support details described above.

The dry cradle now has a sloping key on a leather washer in place of a level crosspiece above the cheek. The lining turns onto the way, with a short return at each exposed end. A feathered lip follows each arris of the shoe alongside the compressed film under its centre. The load still bears along the long straight part of the shoe. The removable cheeks hold it laterally.

### One set of timbers in three builds

The open-air study keeps all six ways and the ordinary ships. Set `POLIS_GALLEYS_OPEN_WAYS=1` only when building with `--only harbour,galleys` for this study. It selects the harbour's `harbour.slip` placements before ship construction, retaining the original triangle data, normals, transforms, labels, material assignments and tints. Using the original placement pose avoids a second inverse calculation. An initial test that reconstructed poses from inverse transforms changed a gap extremum by 0.078 mm. The figure below uses the original poses. Ordinary builds leave the full harbour in place.

The [open](../../out/scratch/galleys-r4/open.tsv), [roofed](../../out/scratch/galleys-r4/closed.tsv) and [whole city](../../out/scratch/galleys-r4/labels.tsv) inventories each contain 8,518 slip placements with 3,245,448 instanced triangles. With `POLIS_GALLEYS_AUDIT=1` the [open](../../out/scratch/galleys-r4/open.txt), [roofed](../../out/scratch/galleys-r4/closed.txt) and [city](../../out/scratch/galleys-r4/city.txt) distances and counts agree at the precision printed in all nine rows. The recorded positions and limits are those in [Bearing in the sheds](#bearing-in-the-sheds). In the three ways 358, 376 and 367 of the 385 shoe probes reach wood through the dressing. The deeper scores interrupt contact locally. The counts describe the sampled bearing faces only.

### Round 4 panel key

Read across each row, then down. The [clay sheets](../../out/scratch/galleys-r4/clay/) and [colour sheets](../../out/scratch/galleys-r4/colour/) have identical order. Names in this key take the prefix `galleys-` except for `harbour-slip-enter`. See the [camera survey](../../out/scratch/galleys-r4/views.tsv). Numbered context at time zero is [1](../../out/scratch/assembly60/pair-1.png) for the view across the arms and [6](../../out/scratch/assembly60/pair-6.png) for the line of sheds behind the landing. The third row of the [first overview](../../out/scratch/rough/animatic-1.png) places the departing galley in the sequence.

| Label | Sheet and panel order | Points to inspect |
| --- | --- | --- |
| `galleys.rowers` | [Men clay](../../out/scratch/galleys-r4/clay/men.png) · [colour](../../out/scratch/galleys-r4/colour/men.png). neck-0, waist-0, neck-2, waist-2, neck-4, waist-4, neck-6, waist-6 | Two fixed positions relative to the vessel. Rows at 0, .6, 1.2 and 1.8 s. Shoulder lead at left and compression at the belt at right. |
| `galleys.rowers` | [Drape clay](../../out/scratch/galleys-r4/clay/drape.png) · [colour](../../out/scratch/galleys-r4/colour/drape.png). rowers-seat, rowers-sash, knees-6, reach-6 | First row at zero, last at 1.8 s. Seat return, gathered fold, rolled edge and reach of adjacent men. |
| `galleys.banks` | [Stop clay](../../out/scratch/galleys-r4/clay/stop.png) · [colour](../../out/scratch/galleys-r4/colour/stop.png). stop-wide, stop-front, stop-board, stop-peg, stop-toe, stop-heel | Bottom tier in the assembled city at 1.8 s. Check board, housing and sole in 3, peg and rubbing in 4 and toe against the folded facing in 5–6. |
| `galleys.hauled` | [Ways clay](../../out/scratch/galleys-r4/clay/ways.png) · [colour](../../out/scratch/galleys-r4/colour/ways.png). way-full, harbour-slip-enter, way-span, way-seat, way-sides, way-foot | Cutaway. The intact loaded hull, harbour work panel 3, then closer inside the same bay. Sleeper, king plank, both running surfaces and lateral prop. |
| `galleys.shores` | [Bed clay](../../out/scratch/galleys-r4/clay/bed.png) · [colour](../../out/scratch/galleys-r4/colour/bed.png). way-peg, way-end, way-nose, way-key, way-sole, way-gap | Cutaway. Foot and fasteners, low end angle, end grain beside the lining, key and seat, then opposite returns onto the central way. |
| `harbour.slip` | [Shed clay](../../out/scratch/galleys-r4/clay/shed.png) · [colour](../../out/scratch/galleys-r4/colour/shed.png). harbour-slip-enter, way-span, way-seat, way-sides, way-foot, way-peg | Under the shed roof. Same views as Ways 2–6 and Bed 1. |
| `galleys.shores` | [Bearing clay](../../out/scratch/galleys-r4/clay/bearing.png) · [colour](../../out/scratch/galleys-r4/colour/bearing.png). way-end, way-nose, way-key, way-sole | Under the roof. Same views as Bed 2–5. |
| `galleys.rowers` | [Film clay](../../out/scratch/galleys-r4/clay/film.png) · [colour](../../out/scratch/galleys-r4/colour/film.png). film-324 and crop from x 432, y 336, width 640, height 360 | At 10.8 s with the moving eye, normal exposure and shutter. The wider view contains the loaded slips and the oared vessel. |
| `galleys.banks` and `galleys.shores` | [Ends clay](../../out/scratch/galleys-r4/clay/ends.png) · [colour](../../out/scratch/galleys-r4/colour/ends.png). banks-join and banks-detail with the eye overrides below, way-edging, way-gap | First row shows the stop housing and heel from each side of the upper footboard. Second row follows the dressed edge clear of the keys, then the end return under cover. |

### Round 4 settings and observations

Development pod, frozen `build/galleys-r4/frozen`, SHA-256 `18be075d57753a6b0ab8e05573ce764ccbbf60b18ac759cd5b86794431888438`. Scene seed `0xacedcc31`, render seed 42. The open study `build/galleys-r4/open.bin` built in 4.459 s. The covered control `closed.bin` used the same module pair with the cutaway disabled and built in 4.490 s. The city `city.bin` used the default selection and built in 119.180 s. Its 33,663 meshes contain 64,756,068 unique triangles in 2,190,710 placements. The camera defaults apply throughout except for Ends 1–2. Time is zero except where listed. Shutter is zero except for Film at 1/60 s. Denoising is enabled. Panels are 352 × 198, assembled with `analyze sheet` in two columns.

| Panels | Cache | Render size | Indirect bounces | Samples per pixel, clay / colour | EV, clay / colour |
| --- | --- | --- | --- | --- | --- |
| Men and Drape | Open | 960 × 540 | 2 | 10 / 15 | −0.49 / +0.24 |
| Ways 1–2 and 5 | Open | 864 × 486 | 2 | 9 / 15 | −0.54 / +0.25 |
| Ways 3 and 6 | Open | 864 × 486 | 2 / 3 | 9 / 24 | −0.54 / +3.18 |
| Ways 4 and Bed 1 | Open | 864 × 486 | 2 | 9 / 15 | +0.50 / +1.27 |
| Bed 2, 3 and 5 | Open | 864 × 486 | 3 | 13 / 31 | +2.21 / +5.22 |
| Bed 4 and 6, Ends 3 | Open | 864 × 486 | 3 | 13 / 23 | +2.21 / +3.88 |
| Ends 1 | Open | 864 × 486 | 3 | 16 / 16 | +0.47 / +1.21 |
| Ends 2 | Open | 864 × 486 | 3 | 16 / 16 | +0.29 / +1.02 |
| Shed 1–2 | City | 864 × 486 | 3 | 15 / 24 | +1.19 / +3.64 |
| Shed 3–6 | City | 864 × 486 | 3 | 19 / 27 | +2.45 / +5.52 |
| Bearing and Ends 4 | City | 864 × 486 | 3 | 21 / 35 | +3.88 / +6.87 |
| Stop | City | 960 × 540 | 2 | 16 / 21 | +1.32 / +2.46 |
| Film | City | 1536 × 864 | 2 | 10 / 15 | −0.62 / +0.10 |

Ends 1 uses eye (−86.59, 1.365, 212.132), target (−86.427, 1.259, 211.832), vertical field 32°. Ends 2 uses eye (−85.97, 1.364, 211.695), target (−86.403, 1.263, 211.813), vertical field 31°.

The initial side view into the bay hit a shed support. Moving inside the column line gives the same load path at two scales in Ways and Shed. The left sill and column lose highlights in Shed 1 as exposure rises for the interior. In Bed 3 the end grain of the block meets a return that sits on the way. Bed 4 shows the key over the washer. Ends 3 separates the long bearing line from the keys. The lighting remains grainier inside the building, particularly at the shaded end of the rail.

At the catch, the lower sole remains dry and the foot bears through the leading edge of the sandal. The peg and the change of level are clearest from outside the foot in Stop 3–5. At the finish in Men 3–4, the raised arm brings the clasp forward and the returning cloth compresses above the thigh. At 1.8 s in Men 7–8 the shoulders reach forward and the loose return under the belt settles against the lap. Some narrow fold intersections remain visible in the tight views. At the scale of Film the alternating silhouettes, shoulder line and blade spacing carry the movement.

On the RTX A4500 the two Film panels came from a single frame per pass, 1.710 s in clay and 3.433 s in colour including PNG output after scene loading. The Stop 5 close view took 2.114 and 1.453 s respectively. Bearing 4 took 0.611 and 1.656 s. Timings are for individual shots on a shared device. The first trial sheets in the parent directory predate the final geometry or camera edits. Use the paired sheets in the two pass directories for this round.

## Round 5 · Recovery and the supported hull

The [first rehearsal board](../../out/scratch/rehearsal/colour-1.png) shows a parallel line of nearly identical backs in its third row. The revised camera passes from the bow quarter towards the broadside. At 324 the eye is at (−52.0625, 7.5, 237.875) aimed at (−68.4937, 2.215, 210), 34.114° vertical. Both ends of the hull fit. The lens test now checks a box moving with the entire ship, including the ends of both yards and the oar sweep. The box extends 19 m fore and aft, 8 m either side and 13 m above sea level.

Each of the 170 rowers has a separate head drawn without replacement. A moving span from the clavicle to the upper arm follows the advance of each shoulder. The clasp sits closer to the neck, with a sewn edge as the cloth turns over the shoulder. The cloth takes a diagonal pull from the tucked side of the waist towards the thigh. Its underside flattens into the tied cushion. The rear of each sandal now has a folded and pinned heel strap. The main variations in the return stroke are the time at which the man pitches forward again, the advance of either shoulder, wrist roll, elbow spread and whether he looks down the rank or out across the sweep. The 72 keys still run over 2.4 s. The checks on the grip, joint centres, hull clearance and blade separation still run as part of scene construction. I kept the pin, angle, phase and blade envelope of every oar. Six different lengths or positions of serving and paint, and differences in wood colour, break up the regularity of the ranks.

In the sheds the outer 26 mm of the 92 mm shoe form a series of sacrificial lengths. These sit centrally on the way between the lined cheeks. Each lateral foot now has four hooked oak dogs. Two cross pins pass through the rail, with washers and tapered keepers projecting out of the dogs. There is a second, smaller peg through the upper shoulder of each hook. Marks on the outer faces run with the grain. Curved grease marks follow the loaded pivot collars. The dry hull retains the original bearing elevation. The [probe log](../../out/scratch/galleys-r5/contact.txt) matches the three round 4 sets, including the remaining gaps in deep scores.

### Inspection cuts

The stepped sections use the actual assembled placements in occupied bay 4. They clip triangles to the station and close each pair of crossings at the cut, using the material of the intersected lower edge. The plane steps by millimetres so adjacent pieces still separate in clay. All vertical and lateral positions are unchanged. In the first cut, X in vessel coordinates is 10.017 m at the hull, 10.035 m at the removable fittings, 10.054 m at the rail and 10.081 m at the sleeper. That exposes the pair of cheek pegs and the end of a lateral foot. The second cut advances all four planes by 307 mm to pass through the middle of the inclined prop. As a result the first cut omits the body of the prop and leaves the tip of its axle above the base. The second cut shows the whole load path. Overlapping solids can conceal the internal pin faces in this section. See Locks for the outside keepers.

Use `--only harbour,galleys` and `POLIS_GALLEYS_OPEN_WAYS=1` for the open scene from round 4. Also set `POLIS_GALLEYS_SECTION=1` for the first section, or `=2` for the middle of the prop. These switches are for the inspection caches alone.

### Round 5 panel key

See the [camera register](../../out/scratch/galleys-r5/views.tsv). Each name in the table takes the prefix `galleys-`. Read the matched [clay](../../out/scratch/galleys-r5/clay/) and [colour](../../out/scratch/galleys-r5/colour/) sheets across each row of two. Numbered context is still 1 and 6. See the completed waterfront at [1](../../out/scratch/assembly111/pair-1.png) and from the landing at [6](../../out/scratch/assembly111/pair-6.png) for the scale and location. The focused departure study omits the surrounding city buildings.

| Label | Sheet and camera order | Construction and action |
| --- | --- | --- |
| `galleys.rowers` | Draw · load-0, waist-0, load-2, waist-2, load-4, waist-4, load-6, waist-6 | Each row is the same pair of eyes fixed relative to the vessel. Times 0, .6, 1.2 and 1.8 s. Shoulder advance and hand purchase at left, compressing drape at right. |
| `galleys.rowers` | Work · neck-2, neck-6, rowers-seat, knees-6, pull-0, pull-4 | Shoulder at .6 and 1.8 s, cushion at 0 and lap at 1.8 s, adjacent grips at 0 and 1.2 s. |
| `galleys.oars` | Stroke · ride-0, wake-0, ride-2, wake-2, ride-4, wake-4, ride-6, wake-6 | Same row times as Draw. Body recovery, draw and shoulder lead at left, shaft angles, immersion and wake at right. |
| `galleys.banks` | Heels · heel-grip, heel-sole, heel-lock, heel-step | Rear strap, leather against timber, housed stop and loaded board on its bearers. |
| `galleys.hauled` | Section · cut-load, cut-span, cut-keel, cut-core, cut-yoke, cut-heel | Mid-prop section in 1, 2 and 6. Section at forward cheek fasteners in 3–5. Check the broad central wearing piece and the liner on both sides. |
| `galleys.shores` | Locks · clamp-pair, clamp-face, clamp-pin, clamp-thrust, clamp-return, clamp-lock, clamp-foot, clamp-sole | Both sides, end view of the driven keeper and through pin, other heel, interior pivot and sole at the centre. |
| `harbour.slip` | Shed · way-span, way-seat, clamp-pair, clamp-face, clamp-sole, way-nose | Inside the covered berth, down the line of supports, then Locks 1, 2 and 8 under the roof and a closer end angle. |
| `galleys.rowers` | Track · film-288, film-324, crop from film-324, film-342 | Director eyes at 9.6, 10.8 and 11.4 s. Crop from (478, 397), width 704, height 396. |

### Round 5 settings and observations

Studio A40, C++20 release build. The private renderer `build/galleys-r5/frozen` has SHA-256 `7430be7fa32bd84f98a89e382f76726c52020694e245760c6cd59d916fb0c5f6`. The final inspection cut builder `section` has SHA-256 `fc9327627684a354dcc2fad02c2aee4488c691a63976d6542b8e95c811dead1e`. The latter adds the second cutting plane option and steps the sleeper forward. The hull geometry, postures, surface assignments and cameras in the ordinary scene are unchanged between these builds.

The [covered](../../out/scratch/galleys-r5/joint.tsv) cache `joint.bin` uses `--only harbour,galleys`. The [open](../../out/scratch/galleys-r5/open.tsv) cache `open.bin` keeps the actual ways without the surrounding port. The two clipped studies are [profile.bin](../../out/scratch/galleys-r5/cut.tsv) and [yoke.bin](../../out/scratch/galleys-r5/yoke.tsv). The [departure cache](../../out/scratch/galleys-r5/departure.tsv) `departure.bin` uses `--only terrain,harbour,galleys,ships,life` to include the water, architectural setting of the six slips and both standing crew. It [built in 71.488 s](../../out/scratch/galleys-r5/departure.txt). The first study left the blades out of water by omitting terrain. The submitted stroke samples all use the departure scene. The early trial images outside the two pass directories are superseded.

Geometry seed `0xacedcc31`, render seed 42. Use the camera defaults with denoising on, time zero unless specified in the panel key and zero shutter except for Track at 1/60 s. Read the settings in clay / colour order.

| Sheet | Cache | Pixels | Indirect | Samples | EV | Panel width |
| --- | --- | --- | --- | --- | --- | --- |
| Draw | Departure | 944 × 531 | 2 | 11 / 16 | −0.54 / +0.21 | 352 |
| Work, Stroke | Departure | 944 × 531 | 2 | 11 / 16 | −0.54 / +0.21 | 336 |
| Track | Departure | 1664 × 936 | 2 | 9 / 14 | −0.62 / +0.10 | 384 |
| Heels | Open | 864 × 486 | 2 | 10 / 16 | +0.37 / +1.41 | 352 |
| Section | Yoke for 1, 2, 6 and Profile for 3–5 | 864 × 486 | 2 | 11 / 17 | −0.29 / +0.59 | 352 |
| Locks 1–4, 6 | Open | 864 × 486 | 2 | 11 / 17 | +1.53 / +3.17 | 336 |
| Locks 5 | Open | 864 × 486 | 2 | 11 / 17 | −0.48 / +0.26 | 336 |
| Locks 7–8 | Open | 864 × 486 | 2 / 3 | 10 / 21 | +1.72 / +4.51 | 336 |
| Shed 1–4 | Covered | 864 × 486 | 3 | 21 / 29 | +2.63 / +5.71 | 336 |
| Shed 5–6 | Covered | 864 × 486 | 3 | 24 / 34 | +3.92 / +6.87 | 336 |

Including PNG after loading, frame 324 took .736 / 1.728 s, Stroke 6 took .541 / 2.526 s, Section 4 took .053 / .165 s, and Shed 6 took .529 / 2.425 s. These are shared-device inspection timings.

The near clasp falls partly behind the arm as it advances. See Draw 7 to follow the fingertips through that part of the stroke. In Work 2 the crop loses the grip. A few sharp creases remain at the tucked edge. Stroke 6 shows the exposed paddles mid-return and Stroke 8 their next entry. Their intervals remain regular because they rotate from fixed tholes. In Section 4 the small dark slots under the lighter wearing piece line up with checks in the runner. The diagonal struts and their pins stand out better on the sunlit side in Locks 5 than inside the shed. At the latter inspection exposure the shaded planks still show some grain.
