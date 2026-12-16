# Shared construction kit · round 1

## Placing the parts

Construct one `polis::arch::Kit kit(w.s)` per module. Use its [four methods](../../src/architecture.hpp) with an `Affine`, the module's exact inventory label and a settings aggregate. Shared meshes are built on first use. Seeds select firing batches, repairs and plank variation. The kit has no world registration. Consumers provide the finished walls, column beams, placement clearances, named views and numbered context frames.

| Method | Reference point and dimensions in metres |
| --- | --- |
| `roof` | Centre the plan at eave wall top. Length follows the ridge along X, depth follows Z. Use the exterior wall dimensions before overhang. The outer 0.20 m of each wall carries a plate. Pitch is rise divided by run. A lean-to drains to +Z and needs the −Z support higher by depth × pitch. Use `gable=INHERIT` for exposed end framing. |
| `door`, `window` | Cut the entire width × height hole. Start at bottom centre on the exterior face. Thickness goes into −Z. A sill, jambs and lintel fit inside the hole with projecting rims. Left and right angles run from zero to π/2 as viewed from outside. Doors swing inward, shutters outward. A single leaf pivots on the left. |
| `post` | Set the stone foot on the finished floor. Height ends at the underside of the supplied X beam. Brace reach is measured from the shaft centre. Set either reach to zero at a free end. |

## Inspection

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

## Reproduction and cost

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
