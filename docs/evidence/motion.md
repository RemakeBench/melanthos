# Sampled motion, round 1

The scene engine now accepts a repeating local animation for any placement.
For a vessel, the local samples can describe a rower's arm while the placement
and its existing `Motion` carry that arm with the rolling, moving deck.

```cpp
uint32_t placement = scene.place(mesh, rest, INHERIT, WHITE, carrier, label);
scene.animate(placement, samples, 1.f / 2.4f, phase);
```

Pass two or more evenly spaced affine samples for one period. Omit the repeated
endpoint. The scene copies them. A second call replaces the cycle. Rebuild or
update the scene after editing. Frequency is positive in cycles per second.
Phase is in radians. Sample zero is active when `time * hz + phase / TAU` is
an integer, including at negative times.

Each sample maps mesh coordinates into the placement's rest frame. The transform
order is `world translation * rest * carrier pivot rotation * sampled pose`.
Translation, signed scale and shear interpolate linearly. Rotations use the
shortest arc between unit quaternions. This keeps rigid parts rigid even at
half-turns. All samples must be invertible and have the same handedness. A
mirrored rest pose is supported.

The GPU still traces a single orientation per exposure. Translation blur uses
the object's origin velocity. For a sampled placement this includes the local
origin's displacement across the shutter, the carrier's angular contribution
at frame centre and its world velocity. Large rotations about a fixed origin
therefore have no angular blur at the extremities.

The version 3 cache appends a sample table after the cameras. A motion index
ties each entry to its placement. Static placements keep the previous layout
and skip sampling. The reader accepts version 2 with either the current material
count or the count before the appended dry clay material.

## Development pod verification

The release build and all three CTest targets passed. The BVH test checks 2,304
ray comparisons against brute force and 10,000 packed normals. The added
animation tests cover invalid parameters, copied and replaced samples, positive
and negative times, phase offsets, the last-to-first seam, carrier motion,
reflection, shear, a half-turn, 15 ray contacts over centred shutters, version 2
and 3 caches and deterministic refits after loading. The synthetic stress case
used 1,048,576 triangles and 200,000 moving placements. GPU scene arrays occupied
118,977,472 bytes. The measured refit took 12.8 ms.

```sh
ops/remote --noslot 'flock build/build.lock cmake --build build -j10 &&
  ctest --test-dir build --output-on-failure && ./build/bvh_test --stress'
```

The pre-existing version 2 harbour cache loaded at −0.125 s with a 1/60 s
shutter in 0.648 s. It contained 16,403 meshes, 13,412,891 unique triangles and
421,185 placements.

```sh
ops/remote 'mkdir -p build/motion &&
  ./build/render --load build/coord-tide/port.bin --time -0.125 --shutter 0.016666667 \
    --inventory build/motion/legacy.tsv --list-cameras build/motion/legacy-cameras.tsv'
```

The galley test used the module's own seed and the default 1/60 s shutter.
The scene contained 63 meshes, 561,880 unique triangles and 3,291 placements.
The inventory from the cache advanced to 0.6 s was byte-identical to the fresh
build at 0.6 s. Across the 170 oar placements the minimum swept Y changed from
−0.450 m at time zero to −0.164 m at 0.6 s. These are bounding box measurements.
The galley module's camera studies cover the visual check of blade immersion
and hand contacts. This engine test generated no images.

```sh
ops/remote 'mkdir -p build/motion &&
  ./build/render --only galleys --time 0 --cache build/motion/cycle.bin \
    --inventory build/motion/start.tsv &&
  ./build/render --load build/motion/cycle.bin --time 0.6 --inventory build/motion/reloaded.tsv &&
  ./build/render --only galleys --time 0.6 --inventory build/motion/fresh.tsv &&
  cmp build/motion/reloaded.tsv build/motion/fresh.tsv'
```
