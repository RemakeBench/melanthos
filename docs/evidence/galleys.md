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
