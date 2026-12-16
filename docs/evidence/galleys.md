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
