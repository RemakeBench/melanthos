# ops — GPU pod access (set up by the operator; do not edit guard.py, rp.py or the pod scripts)

| command | what it does |
|---|---|
| `ops/remote '<cmd>'` | rsync the project (minus node_modules/, out/, .git/, ops/) to `/root/polis` on the pod, run `<cmd>` there holding one of 3 GPU slots (waits if all 3 are busy), then copy the pod's `out/` back into `./out/`. Exit code is the command's. |
| `ops/remote --noslot '<cmd>'` | same, without taking a GPU slot (installs, listings, ffmpeg) |
| `ops/pod_up` | ensure a pod exists and is set up (Node 22, Chrome, ffmpeg, GL libs). Run it when `ops/remote` says the pod is unreachable. |
| `ops/pssh '<cmd>'` | raw shell on the pod (no sync) |
| `cat ops/balance` | RunPod balance and spend so far against the $20 budget |

- First time on a pod: `ops/remote --noslot 'npm ci || npm install'` (node_modules are not synced).
- Long jobs (the final clip): start them detached on the pod so a dropped ssh does not kill them, e.g.
  `ops/remote --noslot 'nohup node tools/render-video.mjs ... > out/video.log 2>&1 &'`, then poll
  with `ops/remote --noslot 'tail -3 out/video.log'`. Make the frame renderer resumable (skip frames
  that already exist) — a pod can be terminated by the budget guard.
- Large out/ trees are copied back on every call; keep scratch renders small and delete stale ones on
  the pod (`ops/remote --noslot 'rm -rf out/scratch/*'`).
- Chrome on the pod: `executablePath '/usr/bin/google-chrome'`, `headless: 'new'`,
  args `['--no-sandbox','--ignore-gpu-blocklist','--use-angle=gl-egl']`. Measured: a 4K three.js frame
  with 20k instanced meshes and a 4096² shadow map renders in ~16 ms; a 4K PNG readback costs ~1.4 s.
- `ops/guard.py` terminates every `polis-` pod when spend reaches ~$19.50, when `ops/STOP` exists, or
  after 2 h without an `ops/remote` call.
