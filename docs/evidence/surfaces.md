# Surface trials · round 1

The [material evaluator](../../src/gpu/materials.cuh) owns no placements. These are colour comparisons of existing assemblies. The [architecture](architecture.md), [props](props.md) and [terrain](terrain.md) builders supply construction views, clay and inventories for review. The comparisons below freeze the fixtures at the time of the shader trial, including the first version of the post foot. Later geometry changes belong to the builder's evidence.

## Same-camera comparisons

Read each row left to right, earlier pass then revised pass. Frames use 1280 × 720, six samples per pixel, two indirect bounces, seed 42, time 0 s, full shutter 1/60 s, denoising on, no exposure adjustment. Lighting 1 throughout except the golden-hour hill detail with lighting 7. The sheets use two 396-pixel columns.

| Sheet | Rows in order | Earlier pass and change to inspect |
| --- | --- | --- |
| [Coastal terrain](../../out/scratch/surfaces-r1/hills.png) | `1`, `terrain-ridges-face`, `terrain-hills-face`, `terrain-headlands-oblique`, `terrain-hills-detail` | First scrub pass left white flecks like snow and smooth ground close to the camera. The revision exposes less limestone, warms the bare soil, darkens the inland ranges before haze and adds fine gravel. Compare refs 1 and 7. |
| [Rock and earth](../../out/scratch/surfaces-r1/rock.png) | `terrain-spur-face`, `terrain-spur-detail`, `terrain-terraces-detail` | The earlier grid of dark pits gave way to oblique mineral beds, intermittent fissures, grain and irregular grit. Compare the coarse spur with the wall stones in refs 1, 5 and 7. |
| [Construction](../../out/scratch/surfaces-r1/construction.png) | `c-eave`, `d-course`, `f-shutter`, `k-foot`, `h-grip`, `r-scarf` | Original wood and wall shaders at left. Check end cuts against the hewn length, white salts on tile shoulders, loss of limewash, limestone bedding and the patinated disc behind the iron pull. Compare refs 2, 4, 5 and 6. A [native preview crop](../../out/scratch/surfaces-r1/end.png) from the second wood trial shows the radial splits at (275,12), 710 × 520. |
| [Goods](../../out/scratch/surfaces-r1/goods.png) | `cargo-a-face`, `water-a-face`, `clay-a-face`, `linen-a-face`, `linen-c-knot`, `case-d-cord` | Earlier fixture already includes the new timber but retains the older ceramic shader and uniform dry clay. The revision separates iron-rich freight jars, burnished slip and powdery throwing lines. Check alternating threads, staining and the strand surfaces on the crate grip against refs 3, 4 and 6. |

The [road and seabed sheet](../../out/scratch/surfaces-r1/verge.png) uses the same settings and a later terrain build. All six panels show the revision. Read across each row then down. The first three are `terrain-road-oblique`, `terrain-road-join`, `terrain-road-detail`. The worn track follows the shared `farmRoadZ` cut, blending into scrub through the drain. The last three are `terrain-seabed-detail`, `terrain-seabed-face`, `terrain-headlands-detail`. The refracted sand carries continuous growth patches and cross ripples, and the irregular splash line darkens the rock. The low road detail sees the lip of the crown. The join shows the full transition.

## Reproduction

Use the locked build in [the contract](../CONTRACT.md). The following caches were selected with `--load` on the development pod. For a fresh pod regenerate them via the listed builders. Rebuild fixtures that predate the appended `DRY_CLAY` material, as the scene header checks the material count.

| Selection | Geometry and saved camera record | Placement inventory |
| --- | --- | --- |
| `build/surfaces-r1/terrain.bin` | `--only terrain`, 6,508,573 triangles, [views](../../out/scratch/surfaces-r1/terrain.tsv) | [189,129 placements](../../out/scratch/surfaces-r1/terrain-labels.tsv) |
| `build/terrain-r2/inc.bin` | `--only terrain`, 6,999,047 triangles, [views](../../out/scratch/surfaces-r1/inc.tsv) | [188,041 placements](../../out/scratch/surfaces-r1/inc-labels.tsv) |
| `build/surfaces-r1/kit.bin` | `tests/architecture.cpp` round 1, 69,932 triangles, [views](../../out/scratch/surfaces-r1/kit.tsv) | [406 placements](../../out/scratch/surfaces-r1/kit-labels.tsv) |
| `build/surfaces-r1/fixture.bin` | `tests/props.cpp` round 2, 317,860 triangles, [views](../../out/scratch/surfaces-r1/props.tsv) | [184 placements](../../out/scratch/surfaces-r1/props-labels.tsv) |

For each fixture use `--quality preview --spp 6 --shot` with the corresponding comma-separated names. Assemble with `build/analyze sheet OUTPUT.png 2 396` and the two images of each named view in the order above. The initial construction cache, `kit-old.bin`, used the old material count with the same assembly and cameras. All larger source frames stay under `build/surfaces-r1/`.

## Native 4K and cost

The RTX A4500 rendered the following isolated views with `--quality final` at 3840 × 2160, 16 samples per pixel and two indirect bounces. Times are seconds per image. The last time includes postprocessing, download and PNG output, excluding startup. A complete city needs its own timing.

| View | Trace | PNG | Frame with PNG | Mean display luma ± SD |
| --- | ---: | ---: | ---: | ---: |
| `k-foot` original | 1.195 | 0.249 | 1.459 | 136.03 ± 45.01 |
| `k-foot` revised | 1.211 | 0.244 | 1.479 | 134.67 ± 47.98 |
| `linen-c-knot` revised | 0.988 | 0.294 | 1.299 | 183.37 ± 21.34 |

The [post crops](../../out/scratch/surfaces-r1/post-4k.png) are (1760,484), 624 × 472, original then revised. Display luma changes from 126.35 ± 18.33 to 99.77 ± 23.20. The [linen crop](../../out/scratch/surfaces-r1/linen-4k.png) is (1540,793), 721 × 496. All three frames measured 0.000% of pixels with all channels at or above 252. [Full statistics](../../out/scratch/surfaces-r1/stats.txt) include preview ridges, shutter and pots. The first 4K trial revealed soft fibres at this magnification. The reported rerun includes a filtered sub-millimetre layer.

Timber uses mesh-local +Y grain. Reused meshes take their variation from placement tint, so a change to placement indices cannot reseed the pattern. The instance transform carries model-space slopes into lighting space. A batch of identical meshes with identical tints can still repeat. Cloth weave and rope fibres are solid projections. They have no per-thread or per-knot UV coordinates. The close-ups use static fixture geometry. Sail motion, sculptural bronze and polished marble still need inspection in their consuming scenes.
