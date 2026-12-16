# The Last Crossing · production handover

The current scope is in [PROMPT](PROMPT.md), [CINEMATIC](CINEMATIC.md) and the [pod instructions](../ops/README.md). The approval package comprises eight 3840 × 2160 stills, an original 48 kHz stereo score, the entire scored low-resolution animatic and the status report. The operator reviews these before the full 4K film. Check `cat ops/balance` for both time and rental limits. Waiting at the gate is excluded from the production clock.

## Integration

| Delivery | Evidence or dependency |
| --- | --- |
| Site and references | [Plan](../refs/README.md), eight independent PNGs and their prompts in [sea](../refs/sea.md), [hill](../refs/hill.md) and [civic](../refs/civic.md). Only the comparisons use these files. |
| Engine | Run the three CTest suites on the pod. The [art bible](ART_BIBLE.md) uses the reference statistics from the C++ analyzer. |
| City | Assemble registered C++ modules per [contract](CONTRACT.md). Start with the terrain cuts and common joinery, roof and cargo libraries. Check each producer's anchors with its consumers. |
| Film | Camera samples in `src/world/cameras.cpp` share 25 four-beat bars at 100 BPM with the score. One frame spans 1,600 audio samples. Check cuts, collisions, motion, payloads and the change to golden light at frame 1,296. |
| Review | Each visible asset family needs identified clay and colour panels, plus an inventory check. Fresh independent judges see only evidence and rubric. Rebuild the weakest subjects, regenerate the evidence and repeat. |

## Timing baseline

An RTX A4500 rendered the synthetic test scene with 1,183,798 unique triangles and 181,384 placements. Three 3840 × 2160 views at 64 samples per pixel and three indirect bounces took 6.401, 7.572 and 7.668 seconds each including PNG output, with 23.093 seconds elapsed on the pod including startup. The 16-sample, two-bounce establishing angle took 1.679 seconds. The measurements are reproducible with `--benchmark --shot 1,2,8 --quality final --spp 64 --bounces 3`.

Use actual city measurements for scheduling. Budget for 1,800 frames, encoding and transfer. Recheck available GPUs and prices before the approved final run. Keep the source, local results and evidence here because pod storage is disposable.

## Independent reviews

The first city round is pending. No calibration scene receives an asset score. Each round in [LOG](LOG.md) must state the minimum, the three weakest subjects, coverage and remaining corrections. Every subject must reach at least four out of five, with the clay verdict as its upper bound.
