# ops — GPU pod access (set up by the operator; do not edit rp.py, ledger or the pod scripts)

| command | what it does |
|---|---|
| `ops/remote '<cmd>'` | rsync the project (minus build/, out/, .git/, ops/) to `/root/polis` on the pod, run `<cmd>` there holding one of 3 GPU slots (waits if all 3 are busy), then copy the pod's `out/` back into `./out/`. Exit code is the command's. |
| `ops/remote --noslot '<cmd>'` | same, without taking a GPU slot (installs, listings, ffmpeg) |
| `ops/pod_up` | ensure a pod exists and is set up (CUDA 12.4 nvcc, g++ 11, CMake, Ninja, ffmpeg) and passes a CUDA self-test (a host where CUDA is broken is terminated automatically; run it again). Run it when `ops/remote` says the pod is unreachable. |
| `ops/pssh '<cmd>'` | raw shell on the pod (no sync) |
| `cat ops/balance` | your GPU spend so far against your $20 budget (updated every minute) |

- Build on the pod, e.g. `ops/remote 'cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j16 && ./build/render --shot 1 --out out/scratch/s1.png'`. `build/` lives only on the pod (a fresh pod rebuilds from scratch). Put `/usr/local/cuda/bin` on PATH or point CMake at it (`-DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc`).
- Long jobs (the final clip): start them detached on the pod so a dropped ssh does not kill them, e.g.
  `ops/remote --noslot 'nohup ./build/render --clip ... > out/video.log 2>&1 &'`, then poll
  with `ops/remote --noslot 'tail -3 out/video.log'`. Make the frame renderer resumable (skip frames
  that already exist) — a pod can be terminated by the budget guard.
- Large out/ trees are copied back on every call; keep scratch renders small and delete stale ones on
  the pod (`ops/remote --noslot 'rm -rf out/scratch/*'`).
- Output images: write PNG (your own encoder) or PPM; ffmpeg on the pod can convert and encode. Pull only what you need to look at.
- The operator's budget guard (outside this folder) charges every running pod of yours to `ops/ledger` and terminates
  your pods when you reach $19.50 of your $20, when `ops/STOP` exists, or after 2 h without an `ops/remote` call.
