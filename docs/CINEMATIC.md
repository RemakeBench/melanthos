# The clip — cinematic brief (supersedes step 8 of PROMPT.md where they differ)

You are the creative director. The final deliverable is a **cinematic, scored short film** of your city —
not a showreel of camera moves, but a piece that feels like a film or a trailer: a deliberate arc with
build-up and payoff, purposeful camera work, and cuts and key moments that land with the music.
The story, shots, pacing, time of day, lenses and grade are all your decisions.

## Format
- About **60 s**, **3840×2160**, **30 fps**, with **music**. If your measured frame cost cannot fit the
  budget at 60 s, shorten it (not below 45 s) — never drop the 4K resolution.
- Encode H.265 or high-bitrate H.264 video with AAC stereo audio to `out/final/<city>_4k.mp4`, plus a 1080p
  preview.

## Music — you make it
- Compose and produce an **original score yourself, in code, as part of this project** (C++, like everything
  else): your own synthesis, instruments, arrangement and mix. The zero-external-assets rule applies to sound
  too: no samples, no downloaded audio, no music or sound-generation models or services. Any sound design
  (ambience, whooshes, impacts) follows the same rule and is optional.
- Deliver `audio/score.wav` (48 kHz stereo) and write how it was made in the README. ffmpeg may be used to
  encode and mux.

## Stills gate (step 7) — add the cut
At the stills gate, alongside the 4K stills, also deliver the score and a **low-resolution animatic of the
whole clip with the music** (e.g. 960×540, low samples) so the operator approves the film, not just the
frames, before the 4K render.
