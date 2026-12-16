# Picture sequence and mux checks

The [sequence tool](../../src/sequence.cpp) reads [film](film.md) frames directly with the project's PNG decoder. It takes the absolute frame range `[--start,--end)` and expected source dimensions `--w` and `--h`. Defaults are 0 through 1799 inclusive, 960 × 540. The [MP4 reader](../../src/sequence_mp4.cpp) takes the same arguments for the expected **encoded** dimensions and frame count. A subset starts at presentation time zero.

## Development check

Run on a configured pod with the [registered city cache](director.md) and the shared build lock. The separate `director_check` target builds the [camera clearance probe](../../tests/director.cpp), which needs a full cache matching the current cameras.

```sh
ops/remote --noslot 'flock build/build.lock cmake --build build -j10 --target sequence director_check'
ops/remote 'B=build/sequence-test && D=out/scratch/sequence-test &&
  mkdir -p "$B" "$D" &&
  ./build/film --load build/director-r2/registered.bin --out "$B/sample" \
    --start 1290 --end 1302 --w 320 --spp 2 --bounces 2 --seed 42 > "$D/render.log" 2>&1'
ops/remote --noslot 'set -eo pipefail
  B=build/sequence-test
  D=out/scratch/sequence-test
  ./build/sequence check "$B/sample" --w 320 --h 180 --start 1290 --end 1302 \
    > "$D/metrics.tsv" 2> "$D/check.log"
  ./build/analyze sheet "$D/cut.png" 6 196 "$B/sample"/*.png
  ./build/sequence yuv "$B/sample" --w 320 --h 180 --start 1290 --end 1302 | wc -c
  ./build/sequence yuv "$B/sample" --w 320 --h 180 --start 1290 --end 1302 --half | wc -c'
```

The [build](../../out/scratch/sequence-test/build.log) and [render](../../out/scratch/sequence-test/render.log) ran on the development RTX A4500. The 12 colour frames use denoising, 0 EV, seed 42 and a centred 1/60 s shutter. Read the [two rows](../../out/scratch/sequence-test/cut.png) left to right. Frames 1290–1295 show the bowl in noon light. Frames 1296–1301 show the golden reverse. The [check](../../out/scratch/sequence-test/check.log) found one planned cut, zero errors and zero frames for review. At 1296 the [mean absolute RGB difference](../../out/scratch/sequence-test/metrics.tsv) jumped from 1.34 to 65.27 and then fell to 10.17.

The [raw streams](../../out/scratch/sequence-test/yuv.log) measured [1,036,800 and 259,200 bytes](../../out/scratch/sequence-test/sizes.txt), exactly 12 × width × height × 3/2 at 320 × 180 and 160 × 90. For a [colour check](../../out/scratch/sequence-test/flat.txt), the top-left pixel of 1298 enlarged to 2 × 2 gave RGB (223, 211, 195). The stream contained four Y′ values of 198, Cb 120 and Cr 134.

In a separate directory, copies of 1290 replaced 1291 and 1294. Frame 1295 was absent, 1297 truncated to 32 bytes, 1298 cropped to one pixel and 1299 filled with that colour. The [failure log](../../out/scratch/sequence-test/errors.log) records all six errors. A misplaced harbour view from 1298 at 1292 triggered [jump, brightness and flash warnings](../../out/scratch/sequence-test/errors.tsv). The tool also rejected a PNG passed as an MP4, an odd output height and an empty frame range.

## Reading the report

Each row carries the frame, shot and cut flag from the [edit](../COMPOSITION.md), mean and standard deviation of display luma in 0–255 code values, signed change in mean luma and mean absolute change across all RGB bytes. A gap breaks the adjacent comparison. All frames are inspected even after a failed read. Missing, damaged, wrong-size, blank and repeated pictures cause a failing exit. A luma deviation below one counts as blank. Repeats require byte-for-byte RGB equality, including across nonadjacent frames.

The review column calls for visual inspection. A transition is compared to the median of up to four neighbouring transitions on each side in the same shot. The tool flags a large RGB change or brightness step and looks for consecutive opposite steps over two luma levels. At a planned cut it flags only a weak transition below two RGB levels. Extreme mean brightness and low contrast also merit review. Local shimmer and subtle motion problems may escape whole-frame measurements.

## Scored animatic

Use the following on the pod once the complete 960 × 540 frame directory is ready. Set `FRAMES` to that directory and `MOVIE` to the intended MP4 path. Inspect the TSV and warnings before encoding. Keep the raw pipe and the encoder in a shell with `pipefail` so any missing input fails the job.

```sh
./build/sequence check "$FRAMES" > build/animatic.tsv 2> build/animatic.log
```

```sh
set -eo pipefail
./build/sequence yuv "$FRAMES" |
  ffmpeg -f rawvideo -pixel_format yuv420p -video_size 960x540 -framerate 30 -i pipe:0 \
    -i audio/score.wav -map 0:v:0 -map 1:a:0 -c:v libx264 -crf 14 -preset slow \
    -colorspace bt709 -color_primaries bt709 -color_trc iec61966-2-1 -color_range tv \
    -chroma_sample_location center -c:a aac -b:a 320k -movflags +faststart "$MOVIE"
./build/sequence mp4 "$MOVIE"
```

The C++ conversion preserves the PNG's sRGB transfer, applies the BT.709 matrix and maps luma to 16–235 and chroma to 16–240. Each centred chroma sample averages a 2 × 2 block before rounding. For the preview **after stills approval**, `./build/sequence yuv "$FRAMES" --w 3840 --h 2160 --half` first integrates each 2 × 2 area in linear light using the project's [resizer](../../src/image.cpp). The resulting stream and MP4 use 1920 × 1080.

The container check expects a regular, unfragmented MP4 with one AVC or HEVC track and one 48 kHz stereo AAC-LC track. It verifies dimensions, movie and track durations, sample counts and sizes, decode intervals and any composition offsets. After subtracting the edit offset, the sorted video presentation times must hit every 1/30 s slot from zero. The AAC configuration and media clock must agree. The check allows up to 2,112 priming samples and less than one trailing AAC block around the expected 1,600 stereo pairs per picture. It reads metadata and checks the available media length. It does not decode either stream or establish visual quality.

### First complete mux

The [first encode](../../out/scratch/rough/encode.log) on `rough` produced a 104,542,632-byte file. The original check incorrectly assumed the AAC media header always includes encoder priming. In this file the decode time table (`stts`) spans 2,881,024 ticks, the edit list (`elst`) trims 1,024 ticks and the media header (`mdhd`) gives the exact edited duration of 2,880,000 ticks. The reader now accepts either the exact coded or exact presentation duration for AAC, checking the packet counts, cadence, priming and remaining coverage independently.

Rerunning `./build/sequence mp4 build/melanthos_animatic.mp4` on the unchanged file exited successfully. The movie and both tracks run 60,000 movie ticks at 1,000 Hz. The AVC track contains 1,800 pictures at 960 × 540 with 921,600 ticks at 15,360 Hz. After accounting for frame reordering, each slot from 0 through 1,799 appears exactly once at 30 fps. The 2,814 AAC-LC packets cover 2,880,000 stereo sample periods from zero at 48 kHz after priming. No trailing ticks remain in the table.
