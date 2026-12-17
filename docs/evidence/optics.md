# Resolving the quay beyond the jar

These are isolated 3840 × 2160 still tests of the moving camera on the
`a0c169ed82150c3e` city cache. Both passes use the same film clock, 1/60 s
centred shutter, three indirect bounces and seed 42. The clay tests use
12 samples per pixel and −0.7 EV. Colour uses 48 samples and 0 EV. For a
control with independent sampling, the original executable used 384 samples
and seed 703. It retains the normal bounce denoiser. It still contains some
sampling error, particularly in specular details.

## Where to look

Read the [clay overview](../../out/scratch/optics/overview-clay-A.png)
across each row. The sampled frame numbers are absolute positions in the
[camera edit](../../src/world/cameras.cpp).

| Left | Centre | Right |
| --- | --- | --- |
| 427, sealed jars | 431, end of move | 432, cut to open pots |
| 436, workshop | 1291, bronze hand | 1295, last view of the bowl |
| 108, roofs | 1296, seats | 1764, buildings along the quay |

The three pairs 427 and 431, 432 and 436, 1291 and 1295 are each four
frames apart. They test two times in each setup. The intervening motion
and any flicker between these instants remain untested.

Inspect the clay sheets first. All details below retain the original
pixels. The [colour overview](../../out/scratch/optics/overview-colour-C.png)
uses the same order as the clay overview.

| Sheet | Panel order | Crop origins, x and y from top left |
| --- | --- | --- |
| [Lens in clay](../../out/scratch/optics/clay-lens.png) and [colour](../../out/scratch/optics/colour-lens.png) | Original and revised at equal sampling in both. A third column in colour gives the 384-sample control. Down the sheet are the post behind the rear stopper at 431, the open lip at 432, then the metal rim and thumb at 1295. | 448 × 254 at (1632,410), (1580,786), (1026,795), (1640,1305) |
| [Pairs in clay](../../out/scratch/optics/clay-motion.png) and [colour](../../out/scratch/optics/colour-motion.png) | Revised. Near tie and cork at 427 and 431. Handle and shaded wall at 432 and 436. Bearing under bowl at 1291 and 1295. | 280 × 166 at (1550,736), (2730,743), (2130,1370) |
| [Wide in clay](../../out/scratch/optics/clay-wide.png) and [colour](../../out/scratch/optics/colour-wide.png) | Roof tiles at 108, seats and shadow at 1296, waterfront at 1764. Identical before and after the lens change. | 390 × 216 at (746,535), (2170,1020), (1430,1030) |

Use [the harbour](../../out/scratch/assembly85/pair-6.png),
[the workshop street](../../out/scratch/assembly85/pair-4.png) and
[the temple](../../out/scratch/assembly85/pair-2.png) for context.
The upper stopper only enters the foot of the first detail. Follow the
nearer tie in the pairs. There is less speckle on the pillars and water
behind the jars. A few isolated points remain on the light transitions.
The thumb still has a broad highlight and soft contact with the bowl, also
visible at 384 samples. Fine stair steps remain on roof and seat edges.

## Separation by focus

The camera samples the same aperture, time and view as before. For each
primary ray the [integrator](../../src/render.cu) records the true first
hit before any reflection depth adjustment. The projected blur radius in
pixels is lens radius in metres times focal length in pixels times
`abs(1 / axialDepth − 1 / focus)`. Each sample contributes zero spread
at and below 1.5 px, rising linearly to full spread at 9.5 px. A sharp
strand against the quay therefore reduces the reconstruction width even
when a few rays hit distant water.

The [film pass](../../src/gpu/film.cuh) uses the second moment of direct
RGB and the existing bounce moment to estimate local sampling variance.
The usual indirect filter runs unchanged. A 9 × 9 neighbourhood then
combines the resolved linear light, stopping at changes in spread and
colour differences beyond the estimated noise. Gaussian sigma reaches
2 px at full spread. Focused pixels skip the neighbourhood. There is no
history, new random draw or change of grade. Single samples and
`--no-denoise` bypass reconstruction.

A C++ check evaluated the actual [camera sampler](../../src/world/cameras.cpp)
at [all 1,800 shutter centres](../../out/scratch/optics/gates.txt) at both
3840 × 2160 and 960 × 540. **No shot changes pass selection internally.**
At either size only 360–431, 432–503 and 1260–1295 inclusive enable it,
180 frames in total when denoising two or more samples. The smallest
enabled far-field radius is 4.883 px at 960. The largest disabled one is
1.185 px at 4K. This conservative selection leaves very near foreground
objects in deep views alone, even if closer than half the focus distance.

## Independent sampling check

The [original](../../out/scratch/optics/inputs-A.txt) is A. A first trial B
filtered only direct light. See the [clay](../../out/scratch/optics/pilot-clay.png)
then [colour](../../out/scratch/optics/pilot-colour.png) post and bowl edge.
The [error at the posts](../../out/scratch/optics/error-B.txt) only fell
from 5.04 to 4.39. C is the [combined pass](../../out/scratch/optics/inputs-C.txt)
shown in the sheets. Compare each output to the
[431 and 1295](../../out/scratch/optics/control.log) and
[432](../../out/scratch/optics/control432.log) controls, marked R.

| Region | A RMS | C RMS | RGB channel values unchanged from A to C |
| --- | ---: | ---: | ---: |
| 431 full | 3.492 | 1.823 | 58.18% |
| Posts | 5.040 | 2.084 | 20.68% |
| Near knot | 2.234 | 1.957 | 90.94% |
| Weave | 1.952 | 1.951 | 99.78% |
| 432 full | 1.550 | 1.302 | 82.02% |
| Pot lip | 1.594 | 1.497 | 98.66% |
| 1295 full | 2.663 | 1.225 | 54.56% |
| Metal rim | 4.661 | 2.148 | 52.62% |
| Bowl contact | 1.296 | 1.261 | 95.45% |

[Measurements](../../out/scratch/optics/error-C.txt) use every RGB code
value, 0 to 255, in the listed boxes. RMS is the square root of mean
squared channel difference, MAE the mean absolute difference. HP measures
the difference from the mean of the pixel above and the one to the left.
The 8 suffix compares means in complete 8 × 8 patches. Pixel error falls
at the bowl flutes, but RMS for the block means rises from .426 to .457.
Some smoothing remains. Resolution and threshold choices are fixed for
this camera edit.

## Cost and reproducibility

On one RTX 4090 the nine isolated 4K colour frames took
[110.254 s before](../../out/scratch/optics/colour-A.log) and
[110.896 s after](../../out/scratch/optics/colour-C.log) including PNGs
in the loop. The difference is 0.58% for these samples. Frames 431, 432
and 1295 took 9.438, 8.174 and 10.794 s in A and 9.507, 8.250 and
10.903 s in C including download. The corresponding clay loops took
[22.185 s](../../out/scratch/optics/clay-A.log) and
[22.311 s](../../out/scratch/optics/clay-C.log). Both CUDA variants
use 168 registers. The deep variant retains the original 1,264-byte
stack, the close variant uses 1,296 bytes and 63.3 MiB for 4K statistics.
The [wide controls](../../out/scratch/optics/unchanged.txt) matched
byte for byte between A and C.

[Changing job order](../../out/scratch/optics/order-error.txt) exposed
an earlier dependency on the initial scene pose. Reversing 431, 432 and
1295 changed the full-frame RMS at 431 by .252 in A and .098 in C. The
[same order](../../out/scratch/optics/order.txt) reproduced all three
C files exactly. For the [final build D](../../out/scratch/optics/inputs-D.txt)
both [still](../../src/main.cpp) and [film](../../src/film.cpp) drivers
initialise one-time lookups at time zero and the default shutter, then
upload the requested pose. D uses the same CUDA source as C.

With D the native 48-sample tests of 431, 432 and 1295 produced
[byte-identical files](../../out/scratch/optics/final.txt) in
[forward](../../out/scratch/optics/colour-D.log) and
[reverse](../../out/scratch/optics/colour-reverse-D.log) order.
The [independent still](../../out/scratch/optics/still431.log)
also matched. Against the images in the sheets, D differs from C
by [.0724, .0005 and .0003 RMS](../../out/scratch/optics/error-D.txt)
respectively. D measures 2.086 against the dense control at the posts
and 1.261 at the bowl contact. The first pose upload costs .019 s
after one-time setup in the forward run. All five [project tests](../../out/scratch/optics/tests.txt)
passed. The pose check is specific to the same frozen cache.

To repeat the check with the final executables on the pod, give each
invocation a fresh output directory.

```sh
build/film --load build/city.bin --w 3840 --spp 48 --bounces 3 --frames 431,432,1295 --out build/forward
build/film --load build/city.bin --w 3840 --spp 48 --bounces 3 --frames 1295,432,431 --out build/reverse
build/render --load build/city.bin --w 3840 --spp 48 --bounces 3 --shot harbour-frame-431 --time 14.36666679 --out build/independent.png
cmp build/independent.png build/forward/0431.png
cmp build/reverse/0431.png build/forward/0431.png
cmp build/reverse/0432.png build/forward/0432.png
cmp build/reverse/1295.png build/forward/1295.png
```
