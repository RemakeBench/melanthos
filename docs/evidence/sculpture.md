# Pediments and bronze dedications · Round 1

The east scene shows a winged messenger bringing an olive wreath to a seated elder. A bull enters at the left. At the right a seated celebrant extends a phiale. In the west a seven-string lyre sets the measure for two pairs of dancers passing folded cloth between them. The reclining witnesses and the small curling waves at the ends put the gatherings on the shore. Both narratives and all portraits are original to Melanthos. The distribution of pigment and the particular dedications are conjectural.

The two bronzes stand on separate marble plinths let into the court at Y 84. The first carries a 32 cm embossed bowl centred at (101, 86.1, −76). Its underside, raised central boss and inner surface share a continuous section. Four tenons pass through each bronze footplate into the stone cap. On the other plinth at (110, −84), an olive branch with fruit passes through the fingers of a standing youth in a short belted chiton.

The [module](../../src/world/sculpture.cpp) adds 64 meshes, 1,213,938 unique triangles and 75 instances across 18 [inventory labels](../../out/scratch/sculpture-r1/labels.tsv). The [temple frame](../../src/temple.hpp) gives each group a 1.24 m deep ledge at Y 97.10. During assembly every gable triangle, including those of repeated heads, is checked against the front, back, ledge and sloping soffit with 2 mm tolerance.

## Inspection panels

Use the same letters on the [clay](../../out/scratch/sculpture-r1/clay/) and [colour](../../out/scratch/sculpture-r1/colour/) sheets. Read A through D from left to right in the upper row and E through H in the lower row. The sheet number is the PNG filename. All images show complete frames. For the exact [camera IDs and poses](../../out/scratch/sculpture-r1/views.tsv), join each stem below to its ending with a hyphen.

| Sheet | Camera stem | A, B, C, D | E, F, G, H |
| --- | --- | --- | --- |
| 1 · [clay](../../out/scratch/sculpture-r1/clay/1.png) / [colour](../../out/scratch/sculpture-r1/colour/1.png) | `sculpture-libation` | face, oblique, join, detail | reverse, portrait, under, macro |
| 2 · [clay](../../out/scratch/sculpture-r1/clay/2.png) / [colour](../../out/scratch/sculpture-r1/colour/2.png) | `sculpture-spray` | face, oblique, join, detail | grip, reverse, then `sculpture-libation-1260` and `sculpture-libation-1295` |
| 3 · [clay](../../out/scratch/sculpture-r1/clay/3.png) / [colour](../../out/scratch/sculpture-r1/colour/3.png) | `sculpture-east` | face, oblique, join, detail | left, right, crown, bull |
| 4 · [clay](../../out/scratch/sculpture-r1/clay/4.png) / [colour](../../out/scratch/sculpture-r1/colour/4.png) | `sculpture-west` | face, oblique, join, detail | left, right, strings, veil |
| 5 · [clay](../../out/scratch/sculpture-r1/clay/5.png) / [colour](../../out/scratch/sculpture-r1/colour/5.png) | `sculpture-libation`, then `sculpture-spray` | face and oblique at 46° vertical, then face and oblique at 52° vertical | One row of wider plinth views |

Shot 2 at 0 s shows both bronzes with the altar, the temple steps and the eastern group. See [context in clay](../../out/scratch/sculpture-r1/clay/context.png), [context in colour](../../out/scratch/sculpture-r1/colour/context.png) and [reference 2 beside the precinct](../../out/scratch/sculpture-r1/context-compare.png). The western group faces away from shot 2. Panels 4A and 4B give the reverse views.

| Inventory label | Use and visible connections | Clay and colour panels | Numbered context |
| --- | --- | --- | --- |
| `sculpture.libation.base` | Court bedding, stepped cap and tenoned footplate under the offering bearer | 1A–C, 5A–B | 2 |
| `sculpture.libation` | Pinned shoulder folds, chignon, forearm bracelets, open palm and sandals | 1A–H, 2G–H | 2 |
| `sculpture.libation.phiale` | Rolled lip, petalled exterior and inner boss, bowl to thumb and finger pads | 1D, 1F–H, 2G–H | 2 |
| `sculpture.spray.base` | Square stone shaft, bronze plate, four pin heads and sandal contact | 2A–C, 5C–D | 2 |
| `sculpture.spray` | Hand to breast, clasped olive stem, short chiton, girdle and striding ankles | 2A–F | 2 |
| `sculpture.spray.olive` | Leaf pairs and fruit joined by petioles to the branch held high | 2A–B, 2D–E | 2 |
| `sculpture.east.throne` | Seated elder, chair stiles and seat rail, floral staff on its foot | 3A–D, 3G | 2 |
| `sculpture.east.victory` | Messenger balancing the wreath, lifted robe, overlapping rows of flight feathers | 3A–B, 3D, 3G | 2 |
| `sculpture.east.procession` | Garlanded bull and attendant, lifted foreleg, split hooves and hanging ribbons | 3A–B, 3E, 3H | 2 |
| `sculpture.east.offering` | Bowl presented from a chair, raised hand of the companion, feet on plinths | 3A–D, 3F | 2 |
| `sculpture.east.elder` | Listener turning toward the offering from a low seat | 3A–B, 3F | 2 |
| `sculpture.east.shore` | Reclining witnesses at both corners resting on an arm among curling waves | 3A, 3E–F | 2 |
| `sculpture.west.lyre` | Seven strings drawn over a bridge to the bound crosspiece, fingers at the strings | 4A–D, 4G | Reverse of 2 |
| `sculpture.west.dance` | Central dancers shift weight toward the music and lift the ends of the cloth | 4A–D, 4H | Reverse of 2 |
| `sculpture.west.chorus` | Outer pair catches the returning folds at the two handholds | 4A–B, 4E–F, 4H | Reverse of 2 |
| `sculpture.west.listeners` | Two seated figures answer the music with raised hands | 4A–B, 4E–F | Reverse of 2 |
| `sculpture.west.deer` | Deer in profile on narrow beds, lifted forefeet and the stag’s paired tines | 4A, 4E–F | Reverse of 2 |
| `sculpture.west.shore` | Witnesses turned toward the lyre at the outer ends, waves under the eaves | 4A, 4E–F | Reverse of 2 |

## Reproduction

Build on the dev pod through `ops/remote` with `flock build/build.lock cmake --build build -j10`. Initial fitting used `--only temple,sculpture` and `--only terrain,temple,sculpture`. The proof sheets use the intact temple and finished court. The pod cache and full frames are in `build/sculpture-r1`. Retained sheets, views and inventory are in `out/scratch/sculpture-r1`.

```sh
./build/render --only terrain,acropolis,temple,sculpture \
  --cache build/sculpture-r1/precinct.bin \
  --inventory out/scratch/sculpture-r1/labels.tsv \
  --list-cameras out/scratch/sculpture-r1/views.tsv
```

All panels use preview settings with 14 samples per pixel, three indirect bounces, denoising, seed 42, scene time 0 and a centred 1/60 s shutter. Geometry is static. The 1280 × 720 inspections use the camera presets in the TSV. Panels 2G and 2H sample the eye, focus and velocities at the first and last frames of the bowl move in the inspection build. Panel 1H is an independent 6.44° study of the grip from (103.46, 85.94, −74.30), with a 3 m focus distance and 16 mm aperture radius. The numbered still is rendered at 1600 × 900 and reduced to 1120 × 630. Assemble the other sheets with `./build/analyze sheet OUTPUT.png 4 568` followed by the eight full PNGs in panel order.

Run `--clay` first, then repeat the same cameras in colour. The west gable faces away from the morning sun. Its clay inspection uses +1.2 EV to reveal the shadowed cuts and its colour inspection uses western light preset 7 at −0.52 EV. All other views retain zero exposure compensation.

## What the checks changed

The first clay pass exposed a flat crown on the bronze head and folds that broke into ridges at the hip. The hair now follows continuous arcs into the chignon. The mantle hangs from the shoulder across the thighs. The camera close to the vessel exposed daylight over the palm. The new [grip study](../../out/scratch/sculpture-r1/grip.png) shows the raised palm, separated fingertips curved under the bowl and a finer 256-sided rim. Sheet 5 widens the views to include the full bedding stones. Use the same render settings with `--vfov 46` for the libation, `--vfov 52` for the olive bearer and four input panels for this sheet.

In the east, fitting checks identified an arm extending in front of the ledge, a chair entering the ground and waves penetrating the sill. Repositioning the bodies and giving the waves a bed cleared all three. The seated knees are now carved in the mantle with only the ankles emerging. The same tests include the west group.

The 1600 × 900 partial precinct view has a mean luma of 139.96 and HSV saturation of 41.04%, compared with 134.91 and 42.85% in reference 2. Its mean red minus blue is −6.11 against +20.83. More sky is open, the west and north shrines are visible, and the future foreground olive, visitors and smoke are absent. At the specified life size the two bronzes occupy less of the frame than in the reference. The 14-sample colour view took 0.721 s including PNG on the RTX A4500, with the scene already loaded. These measurements apply to the four-module selection.

## Round 2 · Weight, gesture and contact

The [sculpture module](../../src/world/sculpture.cpp) now has 1,494,966 unique triangles, 64 meshes and 75 placements. The [18 labels](../../out/scratch/sculpture-r2/labels.tsv), two bronze dedications, paired narratives, bowl centre at (101, 86.1, −76) and 32 cm mouth are unchanged. The registered [inspection views](../../out/scratch/sculpture-r2/views.tsv) include the live camera poses and optics at both ends of the bowl move and the frames immediately either side. Those four registrations call `sampleFilm` directly, including eye and target velocities. The sculpture stays still throughout.

### Changes checked in the proofs

- The olive bearer shifts onto one sandal. The pelvis and shoulders now turn in opposite directions. An early clay view showed a ball-like right knee under the hem. A single cut from thigh to ankle now carries the kneecap, offset calf, shin crest and heel tendon. The same construction follows the dancers' different stances. The forearm taper, outside of each elbow and twists into the hands follow the new gestures.
- A close view of the dedication exposed a material boundary across the wrist and a gap at a finger pad. The burnished area now continues back under the bracelet. The hand rises through the heel of the palm, the thumb spreads and the fingers follow separate curves into the embossed underside. The little finger curls lower than the index. The ribs keep a thin gilded finish with dark recesses. The lip, central boss, inclination and camera path through frame 1295 have the same geometry as in round 1.
- The mantle gathers at the shoulder. Creases open over the bent knee and fork below the belt. The transverse folds of the seated figures respond to the offset of their shins. The lower return of the thigh cloth begins at 0.421 m in figure coordinates and beds into the 0.4325 m high cushion. The witnesses at the four ends lean onto individual folded lengths of cloth. The first fit caught a hand at the west soffit and the roots of the new wave crests under the sill. Reposing the hand and changing the section of the crests cleared the vertex checks against the ledge, front, back and soffit in both pediments.
- On the east the bull steps forward against a rein threaded through the attendant's hand. The brisket drops below the rib cage, the dewlap folds into the neck, and the shoulder and haunches narrow into elbows and hocks. The first profile angle nearly hid the planted forefoot behind the lifted one. The revised stance and panel 4E separate all four hooves. The west stag lifts one forefoot as the other animal reaches down on four planted feet.
- Each garment, mounting, implement, animal and cluster of figures remains three-dimensional. Small-scale details such as the fingers, locks and individual cloth layers overlap within a carving. The seated bodies use the mantle to define the thighs and covered knees. Some seated hands and chair backs overlap in the frontal view, so use the side views to inspect the supports.

### Round 2 panel key

Read each sheet across the first row and then across the second. Eight-panel sheets run A–D over E–H. Six-panel sheets 5 and 9 run A–C over D–F. Combine the camera prefix with the suffix below using a hyphen. The map applies equally to both passes.

| Sheet | Camera prefix | Top row | Bottom row |
| --- | --- | --- | --- |
| 1 · [clay](../../out/scratch/sculpture-r2/clay/1.png) / [colour](../../out/scratch/sculpture-r2/colour/1.png) | `sculpture-libation` | face, oblique, join, stance | reverse, robe, portrait, elbow |
| 2 · [clay](../../out/scratch/sculpture-r2/clay/2.png) / [colour](../../out/scratch/sculpture-r2/colour/2.png) | `sculpture-spray` | face, oblique, join, stance | detail, breast, grip, step |
| 3 · [clay](../../out/scratch/sculpture-r2/clay/3.png) / [colour](../../out/scratch/sculpture-r2/colour/3.png) | `sculpture-east` | face, oblique, join, detail | king, lap, crown, gesture |
| 4 · [clay](../../out/scratch/sculpture-r2/clay/4.png) / [colour](../../out/scratch/sculpture-r2/colour/4.png) | `sculpture-east` | l-inner, l-mid, l-outer, bull | hooves, rein, l-shore, l-surf |
| 5 · [clay](../../out/scratch/sculpture-r2/clay/5.png) / [colour](../../out/scratch/sculpture-r2/colour/5.png) | `sculpture-east` | r-inner, r-mid, r-outer | r-shore, r-surf, right |
| 6 · [clay](../../out/scratch/sculpture-r2/clay/6.png) / [colour](../../out/scratch/sculpture-r2/colour/6.png) | `sculpture-west` | face, oblique, join, detail | strings, veil, pleat, arms |
| 7 · [clay](../../out/scratch/sculpture-r2/clay/7.png) / [colour](../../out/scratch/sculpture-r2/colour/7.png) | `sculpture-west` | l-inner, l-mid, l-seat, l-outer | hind, l-shore, l-surf, left |
| 8 · [clay](../../out/scratch/sculpture-r2/clay/8.png) / [colour](../../out/scratch/sculpture-r2/colour/8.png) | `sculpture-west` | r-inner, r-mid, r-seat, r-outer | heel, r-shore, r-surf, right |
| 9 · [clay](../../out/scratch/sculpture-r2/clay/9.png) / [colour](../../out/scratch/sculpture-r2/colour/9.png) | `sculpture` | libation-detail, libation-under, libation-wrist | libation-macro, spray-hips, spray-reverse |

The [clay context](../../out/scratch/sculpture-r2/clay/context.png) and [colour context](../../out/scratch/sculpture-r2/colour/context.png) use numbered shot 2. The [clay cut](../../out/scratch/sculpture-r2/clay/cuts.png) and [colour cut](../../out/scratch/sculpture-r2/colour/cuts.png) run 1259, 1260 above 1295, 1296. Prefix all four frame numbers with `sculpture-libation-` for the registered names. The reverse of 2 is the side of the temple turned away from this view. The complete west gable is visible in 6A and 6B.

| Inventory label | Check | Matching clay and colour panels | Numbered context |
| --- | --- | --- | --- |
| `sculpture.libation.base` | Cap, buried pins, junction of plinth with pavement | 1A–C | 2, 1259 |
| `sculpture.libation` | Supporting leg, mantle, grip, bracelet and palm | 1A–H, 9A–D | 2, 1259–1260, 1295 |
| `sculpture.libation.phiale` | Bowl mouth, central dimple and finger pressure | 1G–H, 9A–D | 2, 1260, 1295 |
| `sculpture.spray.base` | Four pin heads, footplate and sandals | 2A–D, 2H | 2 |
| `sculpture.spray` | Opposed shoulder and hip axes, free knee and raised hands | 2A–H, 9E–F | 2 |
| `sculpture.spray.olive` | Stem through clasped fingers, fruit and leaf stems | 2A–B, 2E–G | 2 |
| `sculpture.east.throne` | Staff on bed, lap bearing on seat, crossed drapery | 3A–G, 4A | 2 |
| `sculpture.east.victory` | Garment under tension, wings and grip on wreath | 3B, 3D, 3G, 4A | 2 |
| `sculpture.east.procession` | Attendant's hand, rein, ring, neck folds and split toes | 4B–F | 2 |
| `sculpture.east.offering` | Bowl over palm, turned torso and signalling hand | 3D, 3H, 5A–B | 2 |
| `sculpture.east.elder` | Tucked feet, seat and raised hand in profile | 5B–C, 5F | 2 |
| `sculpture.east.shore` | Forearms bearing on beds, folded lengths of cloth, waves | 4G–H, 5D–F | 2 |
| `sculpture.west.lyre` | Hand position at bridge, upright and strings | 6A–E, 7A, 8A | Reverse of 2 |
| `sculpture.west.dance` | Opposing gestures across lyrist, two veil grips and planted feet | 6D, 6F–H, 7A, 8A | Reverse of 2 |
| `sculpture.west.chorus` | Return folds caught by outer hands, free arm against bodice | 6F, 6H, 7A–B, 8A–B | Reverse of 2 |
| `sculpture.west.listeners` | Seat rails, lower folds, hands lifted in time | 7B–C, 7H, 8B–C, 8H | Reverse of 2 |
| `sculpture.west.deer` | Reaching neck at left, raised leg and paired tines at right | 7C–E, 7H, 8C–E, 8H | Reverse of 2 |
| `sculpture.west.shore` | Free hand at lips or aloft, extended supporting hand and waves | 7F–H, 8F–H | Reverse of 2 |

### Render conditions and timings

The [round 2 evidence](../../out/scratch/sculpture-r2/) uses seed 42, three indirect bounces, denoising and a centred 1/60 s shutter. Each selection ran first in clay and then in colour with the same poses. The clay renderer uses the morning sun for all views. Colour uses the registered light, including dawn on 3E and 3H and late afternoon on the west gable. Times are elapsed seconds on the shared RTX A4500 pod. Batch timings include loading, preparation and PNG output, so they do not predict dedicated film throughput.

| Panels | Cached scene | Source dimensions | Samples per pixel, clay / colour | Exposure compensation in EV, clay / colour | Seconds, clay / colour |
| --- | --- | --- | --- | --- | --- |
| 1, 2, 9 | Full assembly | 1216 × 684 | 16 / 16 | −0.15 / 0 | 22.109 / 23.589 for 22 views |
| 3–5 | Temple and sculpture | 1168 × 657 | 15 / 15 | +0.25 / +0.04 | Clay total unrecorded / 9.819 for 22 views |
| 6–8 | Temple and sculpture | 1168 × 657 | 15 / 15 | +1.73 / −0.56 | 9.231 / 10.896 for 24 views |
| Shot 2 | Full assembly | 1440 × 810 | 9 / 18 | −0.38 / 0 | 5.450 / 6.647 |
| 1259 | Full assembly | 1440 × 810 | 9 / 18 | −0.38 / 0 | 5.509 / 6.307 |
| 1260 | Full assembly | 1440 × 810 | 9 / 18 | −0.38 / 0 | 6.688 / 7.220 |
| 1295 | Full assembly | 1440 × 810 | 9 / 18 | −0.38 / 0 | 6.436 / 6.946 |
| 1296 | Full assembly | 1440 × 810 | 9 / 18 | −0.38 / 0 | 6.838 / 8.138 |
| Native 1295 | Full assembly | 3840 × 2160 | 14 / 48 | −0.38 / 0 | 16.899 / 48.518 |

Sheet and still times are 0 s. Each cut frame uses scene time equal to its frame number divided by 30. Frame 1259 holds the figure against the colonnade. The rim stays clear of the dark paint band through 1260–1295. At the edit its lower arc gives way to the outer curve of the theatre. As a separate check, `build/sight_check build/sculpture-r2/full.bin` sent 9,747 rays to the revetment on frames 1296–1314, all of which reached it. Maximum displacement at the 21 registration marks was 0.173 px at 3840 × 2160. This test checks the theatre side of the edit.

The [native clay](../../out/scratch/sculpture-r2/clay/native.png) and [native colour](../../out/scratch/sculpture-r2/colour/native.png) details take 918 × 532 original pixels starting at (1672, 1040) from frame 1295. They include the contact shadows at the thumb and the index finger and the concave space under the central boss. Compared with the third panel of the [earlier dense sample](../../out/scratch/cost/native-dense.png), the gilding makes the raised ribs lighter. Small dark spots still show through the recesses and the fluting is soft at this lens setting. [Shot 2 before revision](../../out/scratch/assembly60/pair-2.png) and the [earlier assembly in motion](../../out/scratch/rough/animatic-3.png) show why the bronzes need a separate close view. At life size the figures are small against the colonnade and the hand occupies very few pixels until the cut at 1260.

### Repetition on the dev pod

Build with the shared lock as in round 1. The render executable was copied to `build/sculpture-r2/render` after the build. The sculpture-only scene built in 1.814 s. The full assembly took 105.925 s with 31,316 meshes, 55,865,688 unique triangles, 2,054,915 placements and 84 lamps. This is the complete city at the time of inspection. Concurrent work on other modules can change those totals.

```sh
d=build/sculpture-r2
o=out/scratch/sculpture-r2
mkdir -p "$d" "$o/clay" "$o/colour"
cp build/render "$d/render"
"$d/render" --only sculpture --inventory "$o/labels.tsv" --list-cameras "$o/views.tsv"
"$d/render" --only temple,sculpture --inventory "$d/isolated.tsv" --cache "$d/partial.bin"
"$d/render" --inventory "$d/all.tsv" --list-cameras "$d/allviews.tsv" --cache "$d/full.bin"
build/sight_check "$d/full.bin"
```

Use `ops/remote --noslot` for those CPU steps. Run GPU batches in normal `ops/remote` slots with the corresponding `--load` path, comma-separated `--shot` list, `--quality preview`, `--w`, `--spp`, `--exposure`, `--time` and `--bounces 3` as tabulated. Add `--clay` to the first pass. Use `--quality final` for the native comparison. Keep originals under `build/sculpture-r2`. Feed the indicated order to `build/analyze sheet`, using 512 px per panel in 1, 2 and 9, 528 px in 3–8, 912 px in shot 2 and 672 px in the two-column cut sheets. Use `build/analyze crop` for the native details.

## Round 3 panel key

LOG 67 and 97 concern the contacts in the carvings and the very short view of the bronze. The [assembly at 2](../../out/scratch/assembly85/pair-2.png) gives their scale. Row 4 of the previous [lens test](../../out/scratch/optics/colour-lens.png) shows how the thumb lost its contour against the fluted bowl. The [first trial](../../out/scratch/sculpture-r3/P.png) gave the nail a conspicuous closed outline. The revised cuticle fades toward the fingertip. Each nail, lateral fold and knuckle crease belongs to the same surface as the finger. Wider palm tissue joins the roots. The four pads approach the bowl at different angles, with darker gilding on the hand and rubbed edges on the flutes. The bowl centre, rim, film camera and aperture remain fixed.

See the [neutral sheets](../../out/scratch/sculpture-r3/clay/) first, then [matching colour](../../out/scratch/sculpture-r3/colour/). Numbers run across each sheet from the top left. Prefix [labels](../../out/scratch/sculpture-r3/labels.tsv) with `sculpture.` and [camera names](../../out/scratch/sculpture-r3/views.tsv) with `sculpture-`. The earlier [round 2 map](#round-2-panel-key) applies to the bases, throne, victory, offering, lyre and wide views of the dance. P and Q in the parent folder are earlier experiments.

| Label | Panels | Contact and form |
| --- | --- | --- |
| libation, libation.phiale | A1, B1–3, thumb, pad | Film framing, thumb, underside of palm and far-side wrist against bowl |
| spray | A2, B4–5, eye | Lid over inset eye, raised brow, opposing fingers |
| spray.olive | A2, B4–6 | Thumb wraps the curved stem, twisted leaf blades with midribs and hanging fruit |
| east.procession | C1–3 | Shoulder into neck, hoof clearance, broad split toes and foliage under belly, lead to hand |
| east.elder | C4–5 | Mantle from back of chair over knees, seat seen from side |
| east.shore | C6–10 | Reclining pair, elbow loads, free hand on oblique folds and open crests |
| west.deer | D1–4 | Lowered and raised necks, haunch to hock, hooves and branched stone supports |
| west.shore | D5, D10–11 | Three curls of foam, palms, hips and lifted hands at opposite ends |
| west.listeners | D6–9 | Forward and backward lean, continuous cloth resting on cushion from either side |
| west.chorus, west.dance | D12–15 | Veils between figures, gathered corners beyond the pinch. D13 shows the left outer hand, D15 the right inner hand |

The [first carved study](../../out/scratch/sculpture-r3/Q.png) shows the wider support under each animal. A branching laurel stock runs from the bed into the belly. Along each hind leg an asymmetric section follows the haunch, bend of the hock and narrower pastern into paired toes with a flattened sole. The raised forefeet on the bull and stag have daylight beneath them. On the chairs one continuous cloth surface runs from the underside of each bent thigh over the knees and down to the feet. The shoulders of the listeners turn away from their hips. At the ends of the gables fingers spread over the stone bed. C7 and C9 show the elbow and the hand on the drapery. The fingertips on the bed extend outside these crops. The four reclining figures share the same underlying anatomy and vary in gesture and drape.

| Sheet | Columns × panel width in pixels | Camera order |
| --- | --- | --- |
| A | 2 × 406 | libation-1295, spray-detail |
| B | 3 × 294 | libation-carving, libation-under, libation-wrist, spray-thumb, spray-knuckle, spray-tip |
| C | 5 × 291 | east-l-outer, east-hooves, east-rein, east-elder, east-chair, east-l-edge, east-l-support, east-r-edge, east-r-support, east-r-crest |
| D | 5 × 289 | west-l-outer, west-hind, west-r-outer, west-heel, west-r-crest, west-l-seat, west-l-chair, west-r-seat, west-r-chair, west-l-edge, west-r-edge, west-l-mid, west-l-gather, west-r-mid, west-r-gather |

The paired [clay thumb](../../out/scratch/sculpture-r3/clay/thumb.png) and [colour thumb](../../out/scratch/sculpture-r3/colour/thumb.png) use libation-1291 at left and libation-1295 at right, scene time equal to frame divided by 30. They show 448 × 254 source pixels at (1640, 1305). The pad pair uses 280 × 166 at (2130, 1370). The eye uses spray-detail at 2800 pixels wide, cropped to 320 × 185 at (1031, 753). The hand stays in contact across both samples. A little grain persists in the shadow and the first crease still catches a strong reflection. The film lens softens individual finger edges. B2 separates them more clearly. Side views reveal the lower chair contacts. Internal dowels and the back of the wrapped cloth stay hidden.

### Round 3 reproduction

The dev build used the shared build lock and a frozen copy at `build/sculpture-r3/render`. Sculpture alone took 1.875 s for 64 meshes, 1,622,472 unique triangles and 75 placements. All 18 labels remain. The gable check accepts up to 2 mm of penetration. With `--only acropolis,temple,sculpture --inventory build/sculpture-r3/labels.tsv --cache build/sculpture-r3/close.bin` the 1,136 meshes, 5,796,922 unique triangles and 71,234 placements took 5.929 s. All new views use this subset. It includes the pavement and temple for reflection and shadow. Other city reflections can change in full assembly.

Use the round 2 batch method with this cache, three indirect bounces, seed 42 and denoising. A–D and eye are static at time zero. For each row the clay pass preceded colour. Native pairs use the final quality preset. Other views use preview. Elapsed times on shared dev include setup and output.

| Panels | Source | Samples, clay / colour | EV, clay / colour | Seconds, clay / colour |
| --- | --- | --- | --- | --- |
| A–C | 944 × 531 | 12 / 18 | −0.10 / −0.11 | 5.577 / 6.797 |
| D | 944 × 531 | 12 / 18 | +1.58 / −0.62 | 3.949 / 6.681 |
| eye | 2800 × 1575 | 12 / 18 | −0.10 / +0.27 | 1.432 / 1.819 |
| 1291 | 3840 × 2160 | 12 / 48 | −0.70 / 0 | 4.294 / 18.264 |
| 1295 | 3840 × 2160 | 12 / 48 | −0.70 / 0 | 4.183 / 20.434 |

## Round 4 panel key

The [second rehearsal](../../out/scratch/rehearsal/colour-rims.png) puts the wrist and brow of the thumb against a pale column. At that scale the outer fingers merged. In this version the forearm continues through the bracelets into the palm as a single carved surface. The thumb rises earlier, and the first and second fingertips take the bowl at different distances from the wrist. The little finger drops and turns up again. The first underside test revealed a projecting end in the web. The web now broadens from the root of the thumb itself. The vessel, its centre at (101, 86.1, −76), its lip and the lenses are unchanged.

Use [clay](../../out/scratch/sculpture-r4/clay/) first, then [colour](../../out/scratch/sculpture-r4/colour/). The loose images in the parent folder are trials. Numbers run left to right across rows. Prefix [placement names](../../out/scratch/sculpture-r4/labels.tsv) with `sculpture.` and [view names](../../out/scratch/sculpture-r4/views.tsv) with `sculpture-`.

| Placement | Panels | What to inspect |
| --- | --- | --- |
| libation | Cut 1–3, Grip 2–6, Thumb and Profile pairs | Whole gesture, wrist and returning fingertips |
| libation.phiale | Cut 1–3, Grip 1–5, Thumb and Profile pairs | Opening over the central boss, support under the flutes, thumb against rib |
| libation.base | Cut 1, Grip 6 | Scale and setting. Corner pins and footplate in round 2, 1A–C |
| east.elder | East 1–3 | Front and side of knees, resting hand, shift from calf to seat |
| east.shore | East 4–6 and 7–9 | Two complete poses, planted hand, turn of free wrist, stretched cloth and overhanging water |
| west.listeners | West 1–3 and 4–6 | Hands and twist over low chairs, the bearing on each seat and the hollow between the knees |
| west.shore | West 7–9 and 10–12 | Opposite gestures, support at the elbow, undercut crest and mantle pulled over a raised knee |

The other placements retain the inspection views in [round 3](#round-3-panel-key) and [round 2](#round-2-panel-key). The gables face in opposite directions. [The earlier assembly in view 2](../../out/scratch/assembly111/pair-2.png) establishes their scale. Only the east end faces this lens.

| Placement | Prior matched sheets | Contact |
| --- | --- | --- |
| spray | Round 3 A2, B4–5, eye | Stem in hand, socket under brow |
| spray.olive | Round 3 A2, B4–6 | Curved branch, fruit and leaves |
| spray.base | Round 2 2A–D, 2H | Plate and fasteners under feet |
| east.throne | Round 2 3A–G, 4A | Chair, lap and staff |
| east.victory | Round 2 3B, 3D, 3G, 4A | Wreath and wings |
| east.procession | Round 3 C1–3 | Rein, hooves and bracing foliage |
| east.offering | Round 2 3D, 3H, 5A–B | Dish over palm |
| west.lyre | Round 2 6A–E, 7A, 8A | Strings and bridge |
| west.dance | Round 3 D12–15 | Low and raised hands, suspended cloth |
| west.chorus | Round 3 D12–15 | Caught ends of veils |
| west.deer | Round 3 D1–4 | Necks, legs and carved supports |

| Sheet | Columns × panel width in pixels | Order |
| --- | --- | --- |
| Cut | 2 × 529 | Frames 1259, 1260, 1295, 1296 |
| Profile | 2 × 724 | Frames 1291, 1295. Crop 1816 × 730 at (1030, 1142) before reduction |
| Thumb | 2 × 444 | Frames 1291, 1295. Native 444 × 302 at (1554, 1173) |
| Grip | 3 × 388 | libation-inside, libation-profile, libation-carving, libation-under, libation-wrist, libation-oblique |
| East | 3 × 324 | east-elder, east-chair, east-sit, east-l-surf, east-l-foam, east-l-bank, east-r-surf, east-r-cloth, east-r-crest |
| West | 3 × 322 | west-l-seat, west-l-chair, west-l-sit, west-r-seat, west-r-chair, west-r-sit, west-l-surf, west-l-crest, west-l-bank, west-r-surf, west-r-cloth, west-r-foam |

In the [clay profile](../../out/scratch/sculpture-r4/clay/profile.png) and [colour profile](../../out/scratch/sculpture-r4/colour/profile.png) the thumb maintains contact and a sliver of the background separates the lower fingers. A small triangular crease catches the reflection at the index root. The film lens softens the nail edge and the contact shadow is still deep under the boss. Grip 3 and 4 expose the underside. [Cut](../../out/scratch/sculpture-r4/colour/cut.png) shows the dramatic change of scale at 1260 and the correspondence with the theatre at 1296. The bowl occupies little space at 1259. These are sampled instants.

The low chairs now use separate guides for cloth passing over the shin and knee and cloth running down behind the calf into the compressed seat. The mantle falls into the space between the knees. Incised borders still step on portions of the lap. At the ends a continuous carved bed runs from each arm under the hip into the troughs. Broad masses thin into curling lips with unequal reaches. The shoulder wraps, raised knees and catch of the hem vary between sides. The roof throws a deep shadow into the hollows of the water. Chair tenons and undersides of beds remain concealed.

### Round 4 reproduction

The studio build used the shared lock, refreshed the sculpture source timestamp on the pod and copied `render`, `film` and `analyze` to `build/sculpture-r4`. The isolated inventory took 2.702 s for 64 meshes, 2,027,028 unique triangles and 75 placements across the 18 labels. All gable vertices passed the existing 2 mm tolerance. Building `--only acropolis,temple,sculpture` with `--inventory` and `--cache build/sculpture-r4/proof.bin` took 8.584 s for 1,119 meshes, 6,722,436 unique triangles and 70,378 placements. This subset includes the temple and paving but omits activity in the court and more distant reflections. **Frame 1296 alone uses the earlier full assembly in `build/steps/city.bin`** with the same frozen film executable. It establishes the reverse side of the cut.

Run the static batches with `render --load`, `--quality preview` and comma-separated `--shot` names from the table. Use `film --load` with `--frames` for both cut rows and both native details. Equivalent view registrations are libation-1259, libation-1260, libation-1291, libation-1295 and libation-1296. Frame times are 41.9667, 42, 43.0333, 43.1667 and 43.2 s respectively. The bronze and carvings are static. Inspection time is zero. Seed 42, three indirect bounces, denoising, a centred 1/60 s shutter and a clay pass before each colour pass apply throughout. Assemble in the order above with `analyze crop` and `analyze sheet`. Shared A40 batch times include setup and writing PNGs.

| Panels | Source dimensions | Samples per pixel, clay / colour | EV, clay / colour | Seconds, clay / colour |
| --- | --- | --- | --- | --- |
| Grip and East | 1152 × 648 | 16 / 20 | −0.12 / −0.08 | 6.180 / 19.184 |
| West | 1152 × 648 | 16 / 20 | +1.56 / −0.58 | 4.809 / 15.826 |
| Cut 1–3 | 1440 × 810 | 14 / 22 | −0.22 / 0 | 2.317 / 3.034 |
| Cut 4 | 1440 × 810 | 14 / 22 | −0.22 / 0 | 16.537 / 14.512 |
| Thumb and Profile | 3840 × 2160 | 16 / 48 | −0.55 / 0 | 21.117 / 22.451 |
