# POLIS — build prompt

You are building this project alone, end to end. You may spawn your own subagents (same model) for
parallel work and for judging, but no other model or person writes code here.

## The goal

A **photorealistic 4K cinematic clip** (3840×2160, 30 fps, ~40 s) of an ancient Greek city at its height,
built entirely in code with three.js and rendered offline on a rented GPU.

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

## Tech stack (same approach as the reference project below)

- three.js r186 as zero-build ES modules (import map in `index.html`); Node 22 tools;
  `puppeteer-core` driving headless Chrome for rendering; `pngjs` if useful. No other runtime
  dependencies.
- **Zero external assets.** Every mesh, texture, shader and effect is generated in code. Canvas
  textures drawn in code are fine. No downloaded models, textures, HDRIs or images in the scene.
- An **offline renderer**: many jittered sub-frames accumulated per output frame (anti-aliasing,
  soft shadows, motion blur, depth of field), linear HDR lighting, a physically based sky and sun,
  aerial perspective, clouds, AgX or similar filmic tone mapping, bloom and a restrained grade.
  Real-time speed does not matter; final quality does.
- Persistent render session (build the world once, render many cameras/variants) so iteration is
  fast. Deterministic time; seeded randomness.

## Reference project — method only

`/Users/harrymapodile/Library/Application Support/Claude/scratch-workspaces/8d3cd328-bb1f-42c6-a05f-561cdd36a846/c867d1b3-8e58-4dbd-b0a6-7a5404da58ae/scratch-2026-12-08-eeaccb/ref_athenaion_dl/athenaion`
is a public MIT project that built a fantasy Greek world this way (read its `README.md` and `docs/`
for the process: art bible, module contract, composition doc, parallel specialist agents,
reference comparison and colour statistics, frame-by-frame video render). **Learn the method; do not
copy its `src/` code.** Your world, engine and modules are your own. Read-only: never write there.

## Process

1. **Reference pack.** Generate 8 original reference images with your image tool: establishing shot
   from the sea, acropolis and temple, agora at street level, a residential street, theatre, harbour,
   hillside view over the roofs at golden hour, one night or dusk shot. First write one layout plan
   (where everything is) so the references agree with each other; regenerate any that contradict it.
   Save to `refs/`. These are your bar for composition, materials and colour.
2. **Engine and harness first**: renderer, sky/atmosphere, shadows, accumulation, tone mapping,
   render CLI (`--shot`, `--quality`, `--spp`, `--w/--h`, `--out`, side-by-side comparison against
   the reference), crop and colour-statistics tools.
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
8. **The clip** (after approval): render frame by frame at 3840×2160, 30 fps, ~40 s, slow cinematic
   camera moves through the city, impressive from the first frame, no text, no audio. Encode a
   high-bitrate H.264 or H.265 MP4 to `out/final/polis_4k.mp4`, plus a 1080p preview. Write `README.md`
   (what is in it, numbers, how to run, how it was made).

## Compute and budget — hard rules

- **Never render on this Mac.** No local Chrome/WebGL renders, no heavy local builds. Edit code
  locally; render only on the GPU pod via `ops/remote '<command>'` (see `ops/README.md`).
- The pod has an RTX 3090 (or similar), Node 22, Chrome, ffmpeg. Chrome must be launched with
  `executablePath: '/usr/bin/google-chrome'`, `headless: 'new'` and args
  `['--no-sandbox', '--ignore-gpu-blocklist', '--use-angle=gl-egl']` — otherwise it silently falls
  back to software rendering. Log `UNMASKED_RENDERER_WEBGL` at startup and refuse to render if it is
  SwiftShader/llvmpipe.
- The **total GPU budget is $20** and it also has to pay for the final clip render. `cat ops/balance`
  shows the spend so far (updated every minute). `ops/guard.py` (already running, do not stop or edit it) terminates the
  pod at the budget cap or after 2 hours with no `ops/remote` call; `ops/pod_up` brings a fresh one
  back. Everything on the pod is disposable: keep all source and results in this folder.
- Work only inside this project folder (plus read-only access to the reference project).

## Deliverables

`out/final/polis_4k.mp4`, `out/stills/*.png` (4K), `refs/`, `docs/` (art bible, contract,
composition, LOG with every round's scores, STATUS), `README.md`, and the full source.
