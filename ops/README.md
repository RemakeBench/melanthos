# ops — GPU pod access (set up by the operator; do not edit these scripts, `tag` or `ledger`)

| command | what it does |
|---|---|
| `ops/remote '<cmd>'` | rsync the project (minus build/, out/, .git/, ops/) to `/root/polis` on the pod, run `<cmd>` there holding one of 3 GPU slots (waits if all 3 are busy), then copy the pod's `out/` back into `./out/`. Exit code is the command's. |
| `ops/remote --noslot '<cmd>'` | same, without taking a GPU slot (installs, listings, ffmpeg) |
| `ops/pod_up` | ensure the default pod `dev` exists and is set up (nvcc, g++ 11, CMake, Ninja, ffmpeg) and passes a CUDA self-test (a host where CUDA is broken is terminated automatically; run it again). Creates the cheapest working community GPU. Run it when `ops/remote` says the pod is unreachable. |
| `ops/pod_up --name <n> --gpu "<gpu id>" [--cloud COMMUNITY\|SECURE\|ALL] [--count k]` | create (or reuse) pod `<n>` on any GPU type, e.g. `--gpu "NVIDIA RTX PRO 6000 Blackwell Server Edition" --cloud ALL`. Several pods may run at once. Scarce GPUs are often only on SECURE/ALL. |
| `POD=<n> ops/remote '<cmd>'` | run on pod `<n>` instead of `dev` (same for `ops/pssh`, `ops/psync`) |
| `ops/pod_down [<n>\|--all]` | terminate a pod (stops its charges); default `dev` |
| `ops/gpus [min_gb]` | GPU types with lowest on-demand $/hr, VRAM and stock |
| `ops/pssh '<cmd>'` | raw shell on the pod (no sync) |
| `cat ops/balance` | your GPU spend so far against your $20 budget, and the time left of your 20 hours (updated every minute) |

- Build on the pod, e.g. `ops/remote 'cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j16 && ./build/render --shot 1 --out out/scratch/s1.png'`. `build/` lives only on the pod (a fresh pod rebuilds from scratch). Put `/usr/local/cuda/bin` on PATH or point CMake at it (`-DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc`).
- Long jobs (the final clip): start them detached on the pod so a dropped ssh does not kill them, e.g.
  `ops/remote --noslot 'nohup ./build/render --clip ... > out/video.log 2>&1 &'`, then poll
  with `ops/remote --noslot 'tail -3 out/video.log'`. Make the frame renderer resumable (skip frames
  that already exist) — a pod can be terminated by the budget guard.
- Large out/ trees are copied back on every call; keep scratch renders small and delete stale ones on
  the pod (`ops/remote --noslot 'rm -rf out/scratch/*'`).
- Output images: write PNG (your own encoder) or PPM; ffmpeg on the pod can convert and encode. Pull only what you need to look at.
- The operator's guard (outside this folder) charges every running pod of yours to `ops/ledger` and terminates
  all your pods when you reach $19.50 of your $20, when `ops/STOP` exists, after 2 h without an `ops/remote`
  call, or when your 20 hours are up (it then also stops your session).
- Pods are named `<tag><name>` (tag in `ops/tag`); only pods with your tag are yours and charged to you.
