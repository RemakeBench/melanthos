# Shared construction kit

## Placing the parts

Construct one `polis::arch::Kit kit(w.s)` per module. Use its [four methods](../../src/architecture.hpp) with an `Affine`, the module's exact inventory label and a settings aggregate. Shared meshes are built on first use. Seeds select firing batches, repairs and plank variation. The kit has no world registration. Consumers provide the finished walls, column beams, placement clearances, named views and numbered context frames.

| Method | Reference point and dimensions in metres |
| --- | --- |
| `roof` | Centre the plan at eave wall top. Length follows the ridge along X, depth follows Z. Use the exterior wall dimensions before overhang. The outer 0.20 m of each wall carries a plate. Pitch is rise divided by run. A lean-to drains to +Z and needs the −Z support higher by depth × pitch. Use `gable=INHERIT` for exposed end framing. |
| `door`, `window` | Cut the entire width × height hole. Start at bottom centre on the exterior face. Thickness goes into −Z. A sill, jambs and lintel fit inside the hole with projecting rims. Left and right angles run from zero to π/2 as viewed from outside. Doors swing inward, shutters outward. A single leaf pivots on the left. |
| `post` | Set the stone foot on the finished floor. Height ends at the underside of the supplied X beam. Brace reach is measured from the shaft centre. Set either reach to zero at a free end. |

## Round 3 · Post bearings, sill and wall joint

[Review 03](../LOG.md#03--joinery-after-fitting) identified faceted feet, missing knee housings, scallops in the threshold and regular apron edges. The [kit](../../src/world/architecture.cpp) now cuts the bearing ledge and mortise into each occupied side of the shaft. At the nominal 180 mm post width a 20 mm housing takes the flat heel. A narrower tongue extends into the mortise and a wedged wooden pin crosses the joint. Seven pairs of limestone courses have flat beds, with varying chamfers and local edge losses. The packing runs across the grain of the shaft. The door sill has one shallow worn track between undisturbed side beds. A pressed apron with a turned drip and side roll meets a hand-laid fillet along the high wall. Keep `back=0` for this wall joint. The public interface is unchanged.

### Round 3 evidence

The [standalone fixture](../../tests/architecture.cpp) uses the seven kit labels in the [inventory](../../out/scratch/architecture-r3/labels.tsv) and one temporary support label. No city module is loaded. The [camera list](../../out/scratch/architecture-r3/views.tsv) records every pose. All 40 views used lighting 1, seed 42, time 0 s, centred 1/60 s shutter, 1280 × 720, 24 samples per pixel and three indirect bounces. The two passes share one cache. Each sheet has four uncropped 640 × 360 panels from left to right.

| Sheet | A | B | C | D |
| --- | --- | --- | --- | --- |
| [Clay 1](../../out/scratch/architecture-r3/clay/1.png) · [Colour 1](../../out/scratch/architecture-r3/colour/1.png) | a-face | b-oblique | c-eave | d-course |
| [Clay 2](../../out/scratch/architecture-r3/clay/2.png) · [Colour 2](../../out/scratch/architecture-r3/colour/2.png) | e-door | h-grip | zf-sill | f-shutter |
| [Clay 3](../../out/scratch/architecture-r3/clay/3.png) · [Colour 3](../../out/scratch/architecture-r3/colour/3.png) | n-closed | zc-reverse | zd-shoe | ze-bolt |
| [Clay 4](../../out/scratch/architecture-r3/clay/4.png) · [Colour 4](../../out/scratch/architecture-r3/colour/4.png) | g-pivot | m-arm | zh-pivot | zi-shutter |
| [Clay 5](../../out/scratch/architecture-r3/clay/5.png) · [Colour 5](../../out/scratch/architecture-r3/colour/5.png) | i-porch | j-brace | k-foot | zj-knee |
| [Clay 6](../../out/scratch/architecture-r3/clay/6.png) · [Colour 6](../../out/scratch/architecture-r3/colour/6.png) | l-ridge | o-end | p-tiles | y-side |
| [Clay 7](../../out/scratch/architecture-r3/clay/7.png) · [Colour 7](../../out/scratch/architecture-r3/colour/7.png) | z-seat | zg-plate | za-apron | zb-closure |
| [Clay 8](../../out/scratch/architecture-r3/clay/8.png) · [Colour 8](../../out/scratch/architecture-r3/colour/8.png) | q-bay | s-ties | t-purlin | v-ridge |
| [Clay 9](../../out/scratch/architecture-r3/clay/9.png) · [Colour 9](../../out/scratch/architecture-r3/colour/9.png) | r-scarf | u-foot | w-tenon | x-heel |
| [Clay 10](../../out/scratch/architecture-r3/clay/10.png) · [Colour 10](../../out/scratch/architecture-r3/colour/10.png) | zk-bearing | zl-housing | zm-track | zn-fillet |

| Inventory label | What to inspect | Panels | Visual references |
| --- | --- | --- | --- |
| `test.post` | One- and two-sided braces, cut shoulders, pins with driven wedges, stepped beds, timber packing, ground contact | 5A–D, 8A, 10A–B | 4, 5, 6 |
| `test.open` | Inward swing and pull, hewn jambs, central traffic hollow, pivot beds | 1A, 2A–C, 10C | 4 |
| `test.lean` | Rear ledge and stone return under the plate, lapped apron, turned drip, wall bedding | 5A, 6C–D, 7A–D, 10D | 4, 5 |
| `test.closed` | Shut leaves against the stops, removable bar in sockets, lower pivot and strap | 3A–D, 4A–B | 5 |
| `test.shutter` | Swing clearance, through-fastened battens and pivot straps | 1A, 2D, 4C–D | 4 |
| `test.gable` | Supported eaves, pan and cover laps, bossed ridge, closed workshop end and exposed upper frame | 1A–D, 6A–B, 6D | 2, 3, 4 |
| `test.bay` | Open truss, spanning ties, ridge seat, plate lap, truss foot, tenon, purlin and heel | 8A–D, 9A–D | 3, 6 |
| `test.support` | Ground plane, supporting beams and cut wall openings | 1A, 5A–B, 6D, 7A, 8A | Fixture only |

Native 1280 × 720 views show the [foot in clay](../../out/scratch/architecture-r3/native/clay-foot.png) and [colour](../../out/scratch/architecture-r3/native/colour-foot.png), and the [knee in clay](../../out/scratch/architecture-r3/native/clay-knee.png) and [colour](../../out/scratch/architecture-r3/native/colour-knee.png). The numbered references indicate the intended context. Consumer modules own the corresponding street, court and harbour frames.

The morning grade places fittings deep in shade. A [supplementary +1.5 EV exposure](../../out/scratch/architecture-r3/native/door-ev1.5.png) shows `h-grip`, `zc-reverse`, `zd-shoe` and `ze-bolt` in reading order. It uses the same four cameras and sky, with `--exposure 1.5` and `build/analyze sheet OUTPUT.png 2 864`. Panels 2B and 3B–D retain the standard exposure.

### Round 3 checks

The fixture samples the transformed triangles of 24 posts spanning 155–245 mm in width with zero, one or two braces. The ground plane and paired horizontal bearing faces agree within 0.01 mm at **384 footing points and 48 knee points**. At 180 mm shaft width the smallest measured flat top areas of the two stone courses are 0.100742 m² and 0.0621162 m². The checks sample geometry only. They do not calculate load capacity. The three-direction closed-door test again found **zero open sightlines in 5,907,816 probes**.

| Scene | Meshes | Unique triangles | Effective triangles | Placements |
| --- | ---: | ---: | ---: | ---: |
| 256 plots, seed 71384, four of each assembly per plot | 354 | 520,254 | 162,210,778 | 176,869 |
| 40-view fixture including supports | 129 | 174,387 | 707,997 | 740 |

The RTX A4500 took 14.707 s for all 40 clay views and 15.137 s for the matching colour views, including scene upload and PNG output. The supplementary exposure took 1.507 s. These timings cover the small test fixture on the shared pod. They exclude compilation, sheet assembly and file transfer.

Build the isolated checker from the same CMake objects as the renderer.

```sh
ops/remote --noslot 'mkdir -p build/architecture-r3 out/scratch/architecture-r3 &&
  flock build/build.lock cmake --build build -j10 &&
  flock build/build.lock g++ -O2 -std=c++20 -Wall -Wextra -Isrc tests/architecture.cpp \
    build/CMakeFiles/render.dir/src/world/{architecture,geom}.cpp.o build/libscene.a -o build/architecture-r3/check &&
  build/architecture-r3/check && build/architecture-r3/check build/architecture-r3/kit.bin &&
  build/render --load build/architecture-r3/kit.bin --inventory out/scratch/architecture-r3/labels.tsv \
    --list-cameras out/scratch/architecture-r3/views.tsv'
```

Use `ops/remote` for the GPU passes. Run `build/render --load build/architecture-r3/kit.bin --quality preview --w 1280 --h 720 --spp 24 --bounces 3 --seed 42` with `--shot` followed by the comma-separated camera names in sheet order. Use `--clay --out build/architecture-r3/clay` first, then `--out build/architecture-r3/colour`. Assemble each sheet with `build/analyze sheet OUTPUT.png 4 640` followed by its four `shotNAME.png` files.

## Round 2 · Construction revisions

The [round 1 assessment](../LOG.md) identified an unsealed doorway, unclear high-side bearing and light roof ties. The [fixture](../../tests/architecture.cpp) now shows a stepped wall supporting the porch below a second roof, with an open gallery behind the closed door for the reverse views. The 9.2 m open bay has 275 mm deep ties, sloped seats at their shoulders, tenons through the plates, transverse pins, and saddles at the purlins and ridge. Both hinged leaves close against stops and a lapped meeting strip. With both door leaves shut, a removable timber bar sits in two pegged jamb sockets. The open workshop shows the threshold worn down across its centre.

The kit API is unchanged. For a lean-to against a higher wall, set `back=0`, continue the wall above the rear ledge and keep the front 0.20 m of that ledge clear for the plate. The fired apron overlaps the channel ends. For a free high edge, allow a rear overhang. Both use the same tiles. A closed door needs 0.18 m behind the inside face for the bar and catches.

### Round 2 evidence

This independent fixture uses no city modules. The [inventory](../../out/scratch/architecture-r2/labels.tsv) contains seven kit labels and a separate test support. The [camera table](../../out/scratch/architecture-r2/views.tsv) gives all 36 views. Rendered on RTX A4500 at 1280 × 720, 18 samples per pixel, three indirect bounces, lighting 1, time 0 s, centred shutter 1/60 s, render seed 42. The [clay](../../out/scratch/architecture-r2/clay/) and [colour](../../out/scratch/architecture-r2/colour/) directories use identical numbers and order. Each sheet has four uncropped 640 × 360 panels A–D from left to right.

| Sheet | A | B | C | D |
| --- | --- | --- | --- | --- |
| [Clay 1](../../out/scratch/architecture-r2/clay/1.png) · [Colour 1](../../out/scratch/architecture-r2/colour/1.png) | a-face | b-oblique | c-eave | d-course |
| [Clay 2](../../out/scratch/architecture-r2/clay/2.png) · [Colour 2](../../out/scratch/architecture-r2/colour/2.png) | e-door | h-grip | zf-sill | f-shutter |
| [Clay 3](../../out/scratch/architecture-r2/clay/3.png) · [Colour 3](../../out/scratch/architecture-r2/colour/3.png) | n-closed | zc-reverse | zd-shoe | ze-bolt |
| [Clay 4](../../out/scratch/architecture-r2/clay/4.png) · [Colour 4](../../out/scratch/architecture-r2/colour/4.png) | g-pivot | m-arm | zh-pivot | zi-shutter |
| [Clay 5](../../out/scratch/architecture-r2/clay/5.png) · [Colour 5](../../out/scratch/architecture-r2/colour/5.png) | i-porch | j-brace | k-foot | zj-knee |
| [Clay 6](../../out/scratch/architecture-r2/clay/6.png) · [Colour 6](../../out/scratch/architecture-r2/colour/6.png) | l-ridge | o-end | p-tiles | y-side |
| [Clay 7](../../out/scratch/architecture-r2/clay/7.png) · [Colour 7](../../out/scratch/architecture-r2/colour/7.png) | z-seat | zg-plate | za-apron | zb-closure |
| [Clay 8](../../out/scratch/architecture-r2/clay/8.png) · [Colour 8](../../out/scratch/architecture-r2/colour/8.png) | q-bay | s-ties | t-purlin | v-ridge |
| [Clay 9](../../out/scratch/architecture-r2/clay/9.png) · [Colour 9](../../out/scratch/architecture-r2/colour/9.png) | r-scarf | u-foot | w-tenon | x-heel |

| Label | Construction and use | Panels | Reference views |
| --- | --- | --- | --- |
| `test.gable` | Clay mouths and projecting eaves, fascia pegs, battered rafter ends, closed and open ends, ridge bedding | 1A–D, 6A–B, 6D | 2, 3, 4 |
| `test.open` | Two inward angles, drawn ring with a worn sleeve, dished sill and stop | 1A, 2A–C | 4 |
| `test.shutter` | Outward swing, driven pegs, strap hinge and lower ledge | 1A, 2D, 4C–D | 4 |
| `test.closed` | Seated leaves, inside bar, lower cup and pin, jamb catch, upper strap | 3A–D, 4A–B | 5 |
| `test.post` | Head and cut knees, chipped stone pad, transverse packing and pegged tenons | 5A–D, 8A | 5, 6 |
| `test.lean` | Porch, upper wall, projecting bearing and key, apron drip and packing under the lip | 5A, 6C–D, 7A–D | 4, 5 |
| `test.bay` | Full span, exposed truss, purlin and ridge, plate lap, heel, post tenon and return | 8A–D, 9A–D | 3, 6 |
| `test.support` | Fixture ground, wall returns, beams under the plates | 1A, 5A–B, 6D, 7A, 8A | Fixture only |

### Round 2 checks

The fixture was rebuilt from the CMake objects with the updated material enumeration. A fresh no-argument run tested the closed door without a wall behind it. The 1 mm probe grid covers 972 × 2,026 mm at the stiles. **Zero of 5,907,816 sightlines were open** across the straight and two oblique directions. This tests those three directions only. The 256-plot run passed the mesh orientation, label and resource checks with 316 shared meshes, 373,884 unique triangles, 139,063,444 effective triangles and 174,821 placements. The separate camera fixture used 105 meshes, 95,172 unique triangles and 721 placements.

Use the build command below with `architecture-r2` in place of `architecture-r1` and `build/architecture-r2/check` as the fixture executable. Render the camera table from the new cache with `--quality preview --w 1280 --h 720 --spp 18 --bounces 3 --seed 42` and matching `--clay` and colour passes. For each row run `build/analyze sheet OUTPUT.png 4 640` with the four named images from that pass.

## Round 1 · Inspection

The [standalone scene](../../tests/architecture.cpp) places the parts on temporary supports. All `test.*` labels belong only to this scene. This is an isolated construction check. The numbered views below identify visual references for the modules using the kit. Integrated frames belong in the corresponding module reports.

Render settings were 1024 × 576, 12 spp, two indirect bounces, lighting 1, seed 42, time 0 s, centred shutter 1/60 s, identical cameras in clay and colour. The [inventory](../../out/scratch/architecture-r1/labels.tsv) and [camera positions](../../out/scratch/architecture-r1/views.tsv) accompany five sheets. Each sheet has clay above colour and four columns, left to right. In panel numbers, the first digit is the sheet and the second is its column.

| Label | Construction to inspect | Cameras | Panels | Reference |
| --- | --- | --- | --- | --- |
| `test.gable` | Closed wall end, hewn rafters, fascia, flared lips, pan and cover overlap, bedded ridge and pressed end | a-face, b-oblique, c-eave, d-course, l-ridge, o-end | 11–14, 34, 43 | 2, 3, 4 |
| `test.open` | Recessed inward-opening leaves, threshold and free ring in a fixed eye | e-door, h-grip | 21, 24 | 4 |
| `test.shutter` | One leaf swung out, opposite leaf closed, through pegs and exterior ledges | a-face, f-shutter | 11, 22 | 4 |
| `test.closed` | Rear ledges and upper pivot in daylight, front handles and deep jambs | g-pivot, m-arm, n-closed | 23, 41, 42 | 5 |
| `test.post` | Two-course stone foot, timber seat, cut knees and beam bearing | i-porch, j-brace, k-foot, q-bay | 31–33, 51 | 5, 6 |
| `test.lean` | Raised back plate and single fall across a porch | i-porch, p-tiles | 31, 44 | 4, 5 |
| `test.bay` | Open gable, plate lap, principal rafters, ties, diagonal struts and intermediate purlins | q-bay, r-scarf, s-ties, t-purlin | 51–54 | 3, 6 |
| `test.support` | Fixture ground, wall cutouts and test beams | a-face, i-porch, q-bay | 11, 31, 51 | Fixture only |

[1 · Eaves](../../out/scratch/architecture-r1/kit1.png) · [2 · Openings](../../out/scratch/architecture-r1/kit2.png) · [3 · Supports and ridge](../../out/scratch/architecture-r1/kit3.png) · [4 · Pivot, door and roof ends](../../out/scratch/architecture-r1/kit4.png) · [5 · Open bay](../../out/scratch/architecture-r1/kit5.png)

The [first ridge crop](../../out/scratch/architecture-r1/before.png) at 960 × 540 and 8 spp showed crossing tile ends and air under the cap. Panel 34 shows the revised bedding and end piece. The open bay revealed that the diagonal struts needed principal rafters aligned with the ties. Panels 51–54 show that load path. The timber grain still looks broader and cleaner than the worn boards in reference 4.

### Round 1 reproduction and cost

With the shared build configured, compile the fixture and write its cache on the pod.

```sh
ops/remote --noslot 'mkdir -p build/architecture-r1 &&
  flock build/build.lock cmake --build build -j10 &&
  flock build/build.lock g++ -O2 -std=c++20 -Isrc tests/architecture.cpp \
    build/CMakeFiles/render.dir/src/world/{architecture,geom}.cpp.o build/libscene.a -o build/architecture &&
  build/architecture && build/architecture build/architecture-r1/kit.bin'
```

Use `build/render --load build/architecture-r1/kit.bin --quality preview --w 1024 --h 576 --spp 12` through `ops/remote`. Pass the camera names from the TSV to `--shot` as a comma-separated list, first with `--clay`, then in colour. Assemble each successive group of four cameras with `build/analyze sheet OUTPUT.png 4 576` followed by the clay and colour images in order.

The no-argument test uses seed 71384 for 256 plots, each with four roofs, four posts, four doors and four shutters. It checks caller labels, triangle validity, smooth-normal orientation and resource limits. On the development pod it used **293 shared meshes, 364,484 unique triangles and 114,777 placements** for 118,375,444 effective triangles. The separate camera fixture used 74 meshes, 69,932 unique triangles and 406 placements.
