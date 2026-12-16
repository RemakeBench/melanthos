# The Last Crossing · frame rendering

The [driver](../../src/film.cpp) reads a frozen city cache and produces numbered PNGs on the pod. The [film clock](../../src/cameras.hpp) and [camera edit](../../src/world/cameras.cpp) set the time, eye, aim, both velocities, lens and lighting. The frame centre is `frame / 30.f` seconds, with a centred 1/60 s shutter. At 48 kHz each frame spans 1,600 stereo pairs. Start picture and [score](../../audio/score_map.md) together at zero.

## Reproduce the isolated checks

On a configured development pod, build under the shared lock. Keep full frames on the pod under `build/`. The [stills gate](../CINEMATIC.md) requires the scored animatic for approval before the full 4K cut.

```sh
ops/remote --noslot 'flock build/build.lock cmake --build build -j10 &&
  flock build/build.lock ctest --test-dir build --output-on-failure'
ops/remote 'C=build/cloth-r1/scene.bin
  B=build/film-check
  ./build/film --load "$C" --out "$B/sample" --frames 0,324,1296,1799 \
    --w 320 --spp 2 --bounces 2 --seed 42 &&
  ./build/render --load "$C" --shot galleys-film-324 --time 10.8 --w 320 --spp 2 \
    --out "$B/oars.png" &&
  ./build/render --load "$C" --shot life-f1296 --time 43.2 --w 320 --spp 2 \
    --out "$B/reverse.png" &&
  cmp "$B/oars.png" "$B/sample/0324.png" &&
  cmp "$B/reverse.png" "$B/sample/1296.png" &&
  ./build/film --load "$C" --out "$B/sample" --start 1799 --end 1800 --h 180'
```

Use the indicated 18-module cache to reproduce these measurements. A new scene or changed edit needs a fresh comparison against the corresponding still cameras. The code in both executables shares one build of the camera sampler and CUDA tracer. [CTest](../../out/scratch/film-r1/ctest.log) passed the BVH, PNG, geometry, architecture and prop tests in 3.46 s. The separate `build/market_check` executable compiled. It takes an [agora and market cache](market.md) and runs separately.

## Selecting and resuming frames

- Give either `--frames` with distinct indices in render order, or both `--start` and `--end` for a half-open range. Index 1799 is the last frame. The filenames use absolute indices from `0000.png` to `1799.png`, including for subsets. The driver does no encoding or muxing.
- Defaults are 960 × 540, two samples per pixel, two indirect bounces, denoising, colour and zero EV compensation. Supply `--w` or `--h` for a rounded 16∶9 size, or both to specify exact dimensions. Override sampling with `--spp` and `--bounces`. The renderer uses the same per-pixel sample sequence on every frame, seeded by `--seed` (default 42). Diagnostics can use `--clay`, `--exposure` in EV and `--no-denoise`.
- Keep the cache and executable fixed for a run. Invoke the executable by path. Use a dedicated output directory per pass and give simultaneous workers disjoint frame ranges. Preserve its `.resume/` directory. Each record identifies the cache and executable by content, plus the frame, settings, PNG length and checksum of the original RGB. Both PNG and record are published by rename after close.
- Repeat the same command after a stop. The driver checks the record, decodes the PNG, checks dimensions, CRCs and Adler checksum, and compares RGB against the record. It replaces missing, stale, incomplete and damaged frames. An entirely verified batch exits before scene allocation and GPU setup. A changed executable, cache or setting invalidates affected frames when requested again. A subset run leaves unrelated indices untouched.

## Development result

The [four panels](../../out/scratch/film-r1/panels.png) show isolated camera checks at 320 × 180, two samples, two indirect bounces, seed 42, colour, denoising and 0 EV. Read across each row. The 3,409,463,807-byte cloth cache contained 25,017 meshes, 34,082,966 unique triangles, 1,561,815 instances, 3,113,479 TLAS nodes, five wakes and no lamps or plumes. The tests used fixed copies of both executables under `build/film-r1/` while shader work continued.

| Frame | Time in seconds | Light | GPU render and download | PNG and record |
| ---: | ---: | --- | ---: | ---: |
| 0 | 0 | Dawn | 0.088 s | 0.004 s |
| 324 | 10.8 | Morning | 0.065 s | 0.003 s |
| 1296 | 43.2 | Golden | 0.096 s | 0.004 s |
| 1799 | 59.967 | Dusk | 0.049 s | 0.003 s |

On the shared RTX A4500 the [first invocation](../../out/scratch/film-r1/frames.log) spent 0.712 s checking inputs, 1.584 s loading, 1.171 s preparing the renderer and uploading, and 0.732 s in the frame loop, 4.198 s overall. The cache already held frame zero. Each later refit took 0.207–0.212 s and upload 0.016–0.017 s. After the initial upload, the GPU renders the current frame while the CPU refits the next pose and writes the previous image. These times overlap. Recheck the full scene and target settings before estimating production cost.

[Independent still renders](../../out/scratch/film-r1/still.log) at 324 and 1296 matched the corresponding film PNGs byte for byte. See the [SHA-256 values](../../out/scratch/film-r1/baseline.txt). [Repeating the list in reverse](../../out/scratch/film-r1/resume.log) verified and skipped all four. A range of `[1799,1800)` verified just the last frame.

The [recovery check](../../out/scratch/film-r1/recovery.log) changed six bytes inside 0324, truncated 1296 to 32 bytes and removed the record for 1799. All three rendered again in reverse order, 0000 stayed intact and every original SHA-256 matched. A [separate copy](../../out/scratch/film-r1/variants.log) of 0324 regenerated for clay at −0.7 EV, one sample, one bounce, seed 43 and no denoise. Changing just the width to 160 then regenerated it at 160 × 90. The [argument checks](../../out/scratch/film-r1/errors.log) rejected duplicate and out-of-range frames, an empty list element, an empty interval, mixed selection methods, zero samples, zero width and a non-finite exposure.
