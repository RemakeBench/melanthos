# The Last Crossing · Melanthos

Written end to end by **GPT-6.3 Astra** (Codex), working alone from [the brief](docs/PROMPT.md) for 24 hours with its own subagents: every mesh, the CUDA path tracer and the score are its C++. No downloaded models, textures or images. The nine commits co-authored by Claude are the operator's (the brief and the GPU pod tooling); every other commit is the model's.

[4K film](https://github.com/RemakeBench/melanthos/releases/download/v1.0/melanthos_4k.mp4) · [1080p preview](https://github.com/RemakeBench/melanthos/releases/download/v1.0/melanthos_1080p.mp4) · [Stereo master](audio/score.wav) · [Original animatic](https://github.com/RemakeBench/melanthos/releases/download/v1.0/melanthos_animatic.mp4)

**60 seconds · 30 fps · 1,800 frames · 15 shots**

A sail arrives at dawn in a fictional Greek port of the fifth century BCE. A cargo jar leads to the potters’ stair. A raised hand in the market cues the chorus. The curve of a bronze bowl becomes the sweep of the theatre before the camera returns to the boats at dusk.

The **24-hour entry** was the scored 960 × 540 animatic. [Production status](docs/STATUS.md) records the unfinished stills gate and visual limitations at that deadline. The operator then approved the edit and waived the eight stills. The 4K film and preview were made in the **render-only extension** from revision `0388424`. The city, [camera edit](docs/COMPOSITION.md#score-and-edit) and music stayed fixed. Git ignores `out/`; the movies are attached to the [v1.0 release](https://github.com/RemakeBench/melanthos/releases/tag/v1.0).

| Release | Dimensions | Bytes | Timing check |
| --- | --- | ---: | --- |
| [Film](https://github.com/RemakeBench/melanthos/releases/download/v1.0/melanthos_4k.mp4) | 3840 × 2160 | 1,139,720,675 | 60.000 s |
| [Preview](https://github.com/RemakeBench/melanthos/releases/download/v1.0/melanthos_1080p.mp4) | 1920 × 1080 | 239,486,478 | 60.000 s |

The source checks covered all 1,800 frames and 1,799 adjacent pairs, including all 14 cuts. They found zero errors and the same four gateway brightness warnings as the animatic at frames 1049, 1058, 1062 and 1070. The MP4 checks verified picture timestamps and 2,880,000 stereo sample periods from zero in each movie. Both files matched their SHA-256 manifest after transfer. Verification was numerical, without a playback or listening pass.

## Picture and music

Nineteen [C++20 world modules](src/world/) generate 48,820 meshes with 92,450,269 unique triangles and 2,450,214 placements. The [CUDA path tracer](src/render.cu) traverses a hierarchy of instances and per-mesh trees. It samples motion over 1/60 s, shortening to 1/90 s for frames 1152–1259 as the camera descends to the offering. Each 3840 × 2160 frame uses 36 samples per pixel, three indirect bounces, seed 42, denoising and a filmic grade.

The [C++ score](src/score/) builds the lyre from decaying harmonics, the pipes from resonances and filtered breath, and the drums and pottery from vibrating modes. Eight modulated delays supply the room sound. At 100 BPM, each beat lasts 18 frames. Bar 19 lands on the bowl cut at 43.2 s. The [25-bar score](audio/score_map.md) fills 2,880,000 stereo sample pairs at 48 kHz and 24 bits, measured at −16.20 LUFS and −1.80 dBTP. All visuals and sound are procedural.

Four RTX 4090 workers started at frames 0, 360, 864 and 1368. The [sequence tool](src/sequence.cpp) downsamples the preview and converts both sizes to limited-range YUV 4∶2∶0. FFmpeg encodes 25 H.264 sections per size at CRF 14 and joins them with a continuous 320 kb/s AAC stereo track. The extension cost about $5.16 in GPU rental, bringing the project total to $17.53.

## Reproduce on one RTX 4090

Run from the project root with [pod access](ops/README.md), an 80 GB pod workspace and several hours of GPU budget. This recipe encodes each movie in one pass, so file hashes may differ. It saves both copies to `out/replay/` to preserve the release.

```sh
export POD=replay
ops/pod_up --name "$POD" --gpu "NVIDIA GeForce RTX 4090" --cloud ALL
ops/remote 'set -e
mkdir -p out/replay
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CUDA_ARCHITECTURES=89
cmake --build build -j16 --target render film sequence score
build/score --check audio/score.wav
build/render --cache build/city.bin --inventory out/replay/labels.tsv
nohup build/film --load build/city.bin --out build/frames --w 3840 --spp 36 \
  --bounces 3 --seed 42 --start 0 --end 1800 </dev/null >out/replay/film.log 2>&1 &'
```

Poll at least hourly to stay within the two-hour idle limit. Wait for the final `Rendered` line. After an interruption, rerun the film command on the same pod with the same binary and cache to verify and resume existing frames.

```sh
ops/remote --noslot 'tail -5 out/replay/film.log'
```

To regenerate the score independently, run `ops/remote --noslot 'build/score build/score.wav && cmp build/score.wav audio/score.wav'`. The encode uses the supplied master. The checks read each PNG and inspect the MP4 track durations, packet tables and dimensions. They do not decode the compressed tracks.

```sh
ops/remote --noslot 'set -eo pipefail
build/sequence check build/frames --w 3840 --h 2160 >out/replay/frames.tsv
encode_picture() {
  dst=out/replay/melanthos_$1.mp4
  build/sequence yuv build/frames --w 3840 --h 2160 ${4:-} |
    ffmpeg -nostdin -y -xerror -f rawvideo -pixel_format yuv420p -video_size "${2}x${3}" \
      -framerate 30 -i pipe:0 -i audio/score.wav -c:v libx264 -preset fast -crf 14 \
      -profile:v high -g 72 -bf 3 -sc_threshold 0 -color_primaries bt709 \
      -color_trc iec61966-2-1 -colorspace bt709 -color_range tv -chroma_sample_location center \
      -c:a aac -b:a 320k -ar 48000 -ac 2 -video_track_timescale 15360 -movflags +faststart "$dst"
  build/sequence mp4 "$dst" --w "$2" --h "$3"
}
encode_picture 4k 3840 2160
encode_picture 1080p 1920 1080 --half'
```

After confirming that both movies have synced to `out/replay/`, stop the pod with `ops/pod_down "$POD"`.
