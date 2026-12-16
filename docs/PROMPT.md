# POLIS — build prompt

You are building this project alone, end to end. You may spawn your own subagents (same model) for
parallel work and for judging — swarms and fan-outs of any size are fine — but no other model or person
writes code here.

**Time limit: 20 hours** of wall-clock time from your start (`cat ops/balance` shows the time left and
the end time). At the end the operator's guard stops your GPU pods and your session, so whatever is in
`out/final/` by then is your entry: plan so that a finished, scored film exists well before the end.
Time spent waiting for the operator at the stills gate does not count.

## The goal

A **photorealistic, scored 4K cinematic film** (3840×2160, 30 fps, ~60 s, with your own music) of an ancient Greek city at its height,
built entirely in **C++** and rendered offline on a rented NVIDIA GPU.

The feeling to hit: the sun-drenched, lived-in classical Greece of the big open-world historical games —
a whole city you could walk into, seen from the sea, the hills and the streets. But the city is
**original and historically grounded**: build it from what 5th-century-BC Greek cities actually were,
not from any game. No game characters, logos, UI, creatures or recognisable game layouts.

Photoreal means a viewer's first read is "aerial / drone footage of a reconstruction", not "a game" and
not "CG". Light, scale, materials and atmosphere must be physically plausible. No fantasy elements
(no giant waterfalls, floating islands or colossal statues outside what history supports).

## The city (yours to design and name)

A harbour polis climbing from a bay to a rocky acropolis, mountains behind, islands offshore. At least:

- **Acropolis**: a limestone crag with fortification walls, a monumental gateway and stair, a large
  Doric temple (stylobate, fluted columns with entasis, entablature with triglyphs/metopes, sculpted
  pediments, tiled roof) with *period-accurate painted polychromy* on the upper details, plus smaller
  shrines, altars, bronze votive statues on pedestals.
- **Agora**: an open square framed by long colonnaded stoas, a fountain house, a council house,
  market stalls with awnings, amphorae, baskets, goods.
- **Theatre**: cut into a hillside, stone seating rings, orchestra and stage building.
- **Houses**: hundreds of courtyard houses, whitewashed and ochre walls on stone socles, terracotta
  tile roofs, narrow stepped streets, gardens and courtyards — varied, never copy-pasted.
- **Harbour**: stone quays and moles, ship sheds, triremes and merchant ships (some moving, oars,
  sails), small boats, nets, crates.
- **Land**: city walls and gates, olive groves, vineyards, cypress, umbrella pines, scrub on the
  hills, terraced fields, a road out of town; a clear Aegean sea shading turquoise to deep blue.
- **Life**: people in the streets, agora and harbour (seen at distances where they read correctly;
  no close-up faces), smoke from hearths and forges, birds, cloth awnings and banners moving in the
  wind, washing, animals (goats, donkeys).

## Tech stack — fully C++

- **All project code is C++** (C++20, with **CUDA C++** for the GPU kernels), built with CMake + Ninja.
  The only things you link against are the C++ standard library and the CUDA toolkit (runtime,
  and cuRAND/Thrust/CUB if useful). No third-party libraries, no engines, no scripting languages in the
  project (shell scripts for build/run glue are fine). ffmpeg is used only as an external encoder at
  the very end. Write your own image I/O (PNG/EXR or PPM, then convert), maths, BVH, everything.
- **Zero external assets.** Every mesh, texture, material, sky and effect is generated procedurally in
  code. No downloaded models, textures, HDRIs, fonts or images in the scene.
- **A GPU path tracer** written by you in CUDA C++: physically based materials (stone, marble, plaster,
  terracotta, wood, bronze, cloth, foliage with translucency, water), a physically based sky and sun,
  participating media / aerial perspective, clouds, depth of field and motion blur, a fast BVH over
  instanced geometry (the city has millions of triangles and hundreds of thousands of instances: build
  per-mesh BLAS + a TLAS over instances), progressive accumulation, your own denoiser if you need one,
  and a filmic tone mapper (AgX or similar) with a restrained grade. Real-time speed does not matter;
  final quality and a frame time that fits the budget do.
- A persistent render server or scene cache (build/serialize the world once, render many cameras
  quickly) so iteration is fast. Deterministic time; seeded randomness.
- **Measure early** what a 4K frame costs at final quality, and design for it: the ~1,200-frame clip must
  render within what is left of the $20 budget and the 20 hours (you choose the GPU; see below).

## Reference project — method only

`/Users/harrymapodile/Library/Application Support/Claude/scratch-workspaces/8d3cd328-bb1f-42c6-a05f-561cdd36a846/c867d1b3-8e58-4dbd-b0a6-7a5404da58ae/scratch-2026-12-08-eeaccb/ref_athenaion_dl/athenaion`
is a public MIT project that built a fantasy Greek world with this method (in three.js, a different stack) (read its `README.md` and `docs/`
for the process: art bible, module contract, composition doc, parallel specialist agents,
reference comparison and colour statistics, frame-by-frame video render). **Learn the method; do not
copy or port its code.** Your world, engine and modules are your own. Read-only: never write there.

## Process

1. **Reference pack.** Generate 8 original reference images with your built-in image generation (if you have
   none, make the reference pack another way, e.g. your own concept renders and written shot specs): establishing shot
   from the sea, acropolis and temple, agora at street level, a residential street, theatre, harbour,
   hillside view over the roofs at golden hour, one night or dusk shot. First write one layout plan
   (where everything is) so the references agree with each other; regenerate any that contradict it.
   Save to `refs/`. These are your bar for composition, materials and colour.
2. **Engine and harness first** (C++/CUDA): path tracer, BVH, sky/atmosphere, accumulation, tone mapping,
   render CLI (`--shot`, `--quality`, `--spp`, `--w/--h`, `--out`, side-by-side comparison against
   the reference), crop and colour-statistics tools — also in C++.
3. **Write `docs/ART_BIBLE.md`, `docs/CONTRACT.md` (module API, file ownership) and
   `docs/COMPOSITION.md` (every shot and the clip's camera path).**
4. **Build in parallel** with specialist subagents, each owning its own files (terrain & sea,
   acropolis & temple, agora & civic buildings, theatre, houses & streets, harbour & ships,
   vegetation, people & life, sky & atmosphere, look-dev). Each renders its work and fixes it in a
   loop against the references.
5. **Judge every round with a fresh subagent** that has not built anything. It sees only the renders,
   the references and this rubric, never the build history. Per asset/area: what is it, how is it
   built, how is it used — answered from the image. Score 0–5; **the round score is the minimum, not
   the mean**; name the worst three; anything present in the world but never shown in a judged frame
   fails. Judge geometry before materials: an untextured (clay) frame of each area caps its score.
   Builders never pass their own work. Record every round's scores in `docs/LOG.md`.
6. **The quality bar for every object, with no hero/background tiering**: model what the thing *is*,
   not its outline — the parts that exist because it functions (how it is joined, supported, opened,
   carried, fixed down, weathered, maintained). Bevel edges that catch light; give every surface real
   thickness. Anything that reads as a primitive with a texture on it is rebuilt, not adjusted.
   Large flat fields (paving, plaster, sea) are the place for detailed procedural surface shading.
7. **Stills gate.** When every judged area scores at least 4 and the stills match the references,
   render the 8 matching shots as 4K stills to `out/stills/`, write `docs/STATUS.md` (scores, what is
   weak, the planned camera path, an estimate of the final render time and cost), **and stop**. Do not
   render the clip until the operator approves the stills.
8. **The clip** (after approval): follow `docs/CINEMATIC.md` — a ~60 s, 4K, 30 fps cinematic film with your
   own score. Then write `README.md` (what is in it, numbers, how to run, how it was made).

## Compute and budget — hard rules

- **Never render on this Mac.** It has no NVIDIA GPU, and heavy local work freezes it. Edit code locally;
  compile and render only on the GPU pod via `ops/remote '<command>'` (see `ops/README.md`). A quick local
  syntax check of host-only C++ is fine; nothing else.
- **You choose the GPUs.** Any RunPod GPU type is allowed (RTX 3090 … RTX PRO 6000 96 GB, H100, B200), and
  you may run several pods at once (e.g. render shots in parallel): `ops/gpus` lists types and $/hr,
  `ops/pod_up --name <n> --gpu "<gpu id>" [--cloud SECURE|ALL]` creates one, `POD=<n> ops/remote ...` uses
  it, `ops/pod_down <n>` stops it. Every running pod is charged to your $20, so stop pods you are not
  using. Ampere pods get CUDA 12.4, newer GPUs CUDA 12.8 (`nvcc` in `/usr/local/cuda/bin`); all have
  g++ 11, CMake 3.22, Ninja, ffmpeg. Compile for the device you are on (query it, or a fat binary).
  Build directories live on the pod (`build/` is not synced back); print the device name at startup.
- The **total GPU budget is $20** and it also has to pay for the final clip render. `cat ops/balance`
  shows your spend so far against your $20. The operator's budget guard (outside this folder) terminates your
  pods at $19.50 or after 2 hours with no `ops/remote` call; `ops/pod_up` brings a fresh one
  back. Everything on the pod is disposable: keep all source and results in this folder.
- Work only inside this project folder (plus read-only access to the reference project).
- **Tools.** Use only your own built-in tools: shell, file editing, web search, your built-in image generation if
  you have one (for the reference pack only), and your own subagents. Do not use any MCP / connector tools at
  all — Higgsfield included — for anything. Nothing generated by an outside service may end up in the film.

## Deliverables

`out/final/<city>_4k.mp4` (with your score), `audio/score.wav`, `out/stills/*.png` (4K), `refs/`, `docs/` (art bible, contract,
composition, LOG with every round's scores, STATUS), `README.md`, and the full source.
