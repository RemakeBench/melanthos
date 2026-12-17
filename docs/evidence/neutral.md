# Reversible storage of clay proofs

The [standalone checker](../../tests/neutral.cpp) tested 1,671 existing PNG proofs from a backup on the light pod. It kept the originals intact and staged smaller copies separately. This check covers file storage only. It does not change rendering or judge image quality.

| Measurement | Result |
| --- | ---: |
| Accepted files | 1,610 |
| Files with unequal channels | 61 |
| Pixels compared across accepted files | 1,471,081,622 |
| Original bytes for accepted files | 1,107,405,104 |
| Packed bytes | 694,766,535 |
| Bytes saved if substituted | 412,638,569 (37.26%) |

Each accepted pixel has three identical 8-bit samples. A greyscale PNG stores that value once, with the same width, height and sRGB rendering intent. The checker uses the [project codec](../../src/image.cpp) for Paeth filtering, DEFLATE and PNG chunks. It rereads each staged file, compares every decoded RGB byte and both dimensions, then uses `writePNG` to reconstruct the original. It accepts a smaller file only after the reconstruction matches the source byte for byte. A new output directory and hard links prevent replacement of existing files.

A [second pass](../../out/scratch/neutral/roundtrip.txt) ran the standalone expansion command on all 1,610 accepted files. Every reconstruction passed `cmp` against the corresponding backup. The command rejected RGB input and refused to replace an existing test file. All 1,671 source hashes still matched the uploaded manifest after both passes.

See the [accepted paths](../../out/scratch/neutral/accepted.txt), [skipped paths and totals](../../out/scratch/neutral/summary.txt), [original hashes](../../out/scratch/neutral/original.sha256) and [packed hashes](../../out/scratch/neutral/packed.sha256). Paths in both SHA-256 lists are relative to the root of the corresponding tree.

## Reproduction

Compile the checker as a standalone C++20 program on the pod. To reconstruct a proof offline, pass the packed PNG and a fresh output path to the same executable. The reverse operation needs only the packed file and this version of the project codec.

```sh
c++ -O3 -std=c++20 -Isrc tests/neutral.cpp -o build/neutral
build/neutral --expand PACKED.png NEW_RGB.png
cmp ORIGINAL.png NEW_RGB.png
```

For a batch, supply the source root, a text file with one relative `out/scratch/` PNG path per line and an unused destination directory. The manifest of accepted files is written to `accepted.txt` in that directory. This example uses the uploaded backup on the light pod and a fresh destination.

```sh
POD=light ops/remote --noslot 'build/neutral --pack build/neutral-backup build/neutral-backup/build/neutral.txt build/neutral-recheck'
```

## Inventory after recovery

The storage interruption left a mix of RGB and greyscale files in the working directory. On recovery, the [315 smaller files](../../out/scratch/neutral/verified-packed.sha256) matched the packed hashes and the [remaining 1,356](../../out/scratch/neutral/verified-original.sha256) matched the original hashes. This accounts for all 1,671 paths. The larger batch described above was tested on the development host. Only the 315 recovered copies are in greyscale as a result of this experiment. The original score and rehearsal also retained their signatures.

To check these two lists in the project directory, run the following commands. A regenerated RGB proof should be checked against the original hash, even if the installed copy was smaller at the time of this audit.

```sh
shasum -a 256 --check --status out/scratch/neutral/verified-packed.sha256
shasum -a 256 --check --status out/scratch/neutral/verified-original.sha256
```
