# Pediments and bronze dedications · Round 1

The east scene shows a winged messenger bringing an olive wreath to a seated elder. A bull enters at the left. At the right a seated celebrant extends a phiale. In the west a seven-string lyre sets the measure for two pairs of dancers passing folded cloth between them. The reclining witnesses and the small curling waves at the ends put the gatherings on the shore. Both narratives and all portraits are original to Melanthos. The distribution of pigment and the particular dedications are conjectural.

The two bronzes stand on separate marble plinths let into the court at Y 84. The first carries a 32 cm embossed bowl centred at (101, 86.1, −76). Its underside, raised central boss and inner surface share a continuous section. Four tenons pass through each bronze footplate into the stone cap. On the other plinth at (110, −84), an olive branch with fruit passes through the fingers of a standing youth in a short belted chiton.

The [module](../../src/world/sculpture.cpp) adds 64 meshes, 1,213,938 unique triangles and 75 instances across 18 [inventory labels](../../out/scratch/sculpture-r1/labels.tsv). The [temple frame](../../src/temple.hpp) gives each group a 1.24 m deep ledge at Y 97.10. During assembly every gable triangle, including those of repeated heads, is checked against the front, back, ledge and sloping soffit with 2 mm tolerance.

## Inspection panels

Use the same letters on the [clay](../../out/scratch/sculpture-r1/clay/) and [colour](../../out/scratch/sculpture-r1/colour/) sheets. Read A through D from left to right in the upper row and E through H in the lower row. The sheet number is the PNG filename. All images show complete frames. For the exact [camera IDs and poses](../../out/scratch/sculpture-r1/views.tsv), join each stem below to its ending with a hyphen.

| Sheet | Camera stem | A, B, C, D | E, F, G, H |
| --- | --- | --- | --- |
| 1 · [clay](../../out/scratch/sculpture-r1/clay/1.png) / [colour](../../out/scratch/sculpture-r1/colour/1.png) | `sculpture-libation` | face, oblique, join, detail | reverse, portrait, under, macro |
| 2 · [clay](../../out/scratch/sculpture-r1/clay/2.png) / [colour](../../out/scratch/sculpture-r1/colour/2.png) | `sculpture-spray` | face, oblique, join, detail | grip, reverse, then `sculpture-libation-1260` and `sculpture-libation-1295` |
| 3 · [clay](../../out/scratch/sculpture-r1/clay/3.png) / [colour](../../out/scratch/sculpture-r1/colour/3.png) | `sculpture-east` | face, oblique, join, detail | left, right, crown, bull |
| 4 · [clay](../../out/scratch/sculpture-r1/clay/4.png) / [colour](../../out/scratch/sculpture-r1/colour/4.png) | `sculpture-west` | face, oblique, join, detail | left, right, strings, veil |
| 5 · [clay](../../out/scratch/sculpture-r1/clay/5.png) / [colour](../../out/scratch/sculpture-r1/colour/5.png) | `sculpture-libation`, then `sculpture-spray` | face and oblique at 46° vertical, then face and oblique at 52° vertical | One row of wider plinth views |

Shot 2 at 0 s shows both bronzes with the altar, the temple steps and the eastern group. See [context in clay](../../out/scratch/sculpture-r1/clay/context.png), [context in colour](../../out/scratch/sculpture-r1/colour/context.png) and [reference 2 beside the precinct](../../out/scratch/sculpture-r1/context-compare.png). The western group faces away from shot 2. Panels 4A and 4B give the reverse views.

| Inventory label | Use and visible connections | Clay and colour panels | Numbered context |
| --- | --- | --- | --- |
| `sculpture.libation.base` | Court bedding, stepped cap and tenoned footplate under the offering bearer | 1A–C, 5A–B | 2 |
| `sculpture.libation` | Pinned shoulder folds, chignon, forearm bracelets, open palm and sandals | 1A–H, 2G–H | 2 |
| `sculpture.libation.phiale` | Rolled lip, petalled exterior and inner boss, bowl to thumb and finger pads | 1D, 1F–H, 2G–H | 2 |
| `sculpture.spray.base` | Square stone shaft, bronze plate, four pin heads and sandal contact | 2A–C, 5C–D | 2 |
| `sculpture.spray` | Hand to breast, clasped olive stem, short chiton, girdle and striding ankles | 2A–F | 2 |
| `sculpture.spray.olive` | Leaf pairs and fruit joined by petioles to the branch held high | 2A–B, 2D–E | 2 |
| `sculpture.east.throne` | Seated elder, chair stiles and seat rail, floral staff on its foot | 3A–D, 3G | 2 |
| `sculpture.east.victory` | Messenger balancing the wreath, lifted robe, overlapping rows of flight feathers | 3A–B, 3D, 3G | 2 |
| `sculpture.east.procession` | Garlanded bull and attendant, lifted foreleg, split hooves and hanging ribbons | 3A–B, 3E, 3H | 2 |
| `sculpture.east.offering` | Bowl presented from a chair, raised hand of the companion, feet on plinths | 3A–D, 3F | 2 |
| `sculpture.east.elder` | Listener turning toward the offering from a low seat | 3A–B, 3F | 2 |
| `sculpture.east.shore` | Reclining witnesses at both corners resting on an arm among curling waves | 3A, 3E–F | 2 |
| `sculpture.west.lyre` | Seven strings drawn over a bridge to the bound crosspiece, fingers at the strings | 4A–D, 4G | Reverse of 2 |
| `sculpture.west.dance` | Central dancers shift weight toward the music and lift the ends of the cloth | 4A–D, 4H | Reverse of 2 |
| `sculpture.west.chorus` | Outer pair catches the returning folds at the two handholds | 4A–B, 4E–F, 4H | Reverse of 2 |
| `sculpture.west.listeners` | Two seated figures answer the music with raised hands | 4A–B, 4E–F | Reverse of 2 |
| `sculpture.west.deer` | Deer in profile on narrow beds, lifted forefeet and the stag’s paired tines | 4A, 4E–F | Reverse of 2 |
| `sculpture.west.shore` | Witnesses turned toward the lyre at the outer ends, waves under the eaves | 4A, 4E–F | Reverse of 2 |

## Reproduction

Build on the dev pod through `ops/remote` with `flock build/build.lock cmake --build build -j10`. Initial fitting used `--only temple,sculpture` and `--only terrain,temple,sculpture`. The proof sheets use the intact temple and finished court. The pod cache and full frames are in `build/sculpture-r1`. Retained sheets, views and inventory are in `out/scratch/sculpture-r1`.

```sh
./build/render --only terrain,acropolis,temple,sculpture \
  --cache build/sculpture-r1/precinct.bin \
  --inventory out/scratch/sculpture-r1/labels.tsv \
  --list-cameras out/scratch/sculpture-r1/views.tsv
```

All panels use preview settings with 14 samples per pixel, three indirect bounces, denoising, seed 42, scene time 0 and a centred 1/60 s shutter. Geometry is static. The 1280 × 720 inspections use the camera presets in the TSV. Panels 2G and 2H sample the eye, focus and velocities at the first and last frames of the bowl move in the inspection build. Panel 1H is an independent 6.44° study of the grip from (103.46, 85.94, −74.30), with a 3 m focus distance and 16 mm aperture radius. The numbered still is rendered at 1600 × 900 and reduced to 1120 × 630. Assemble the other sheets with `./build/analyze sheet OUTPUT.png 4 568` followed by the eight full PNGs in panel order.

Run `--clay` first, then repeat the same cameras in colour. The west gable faces away from the morning sun. Its clay inspection uses +1.2 EV to reveal the shadowed cuts and its colour inspection uses western light preset 7 at −0.52 EV. All other views retain zero exposure compensation.

## What the checks changed

The first clay pass exposed a flat crown on the bronze head and folds that broke into ridges at the hip. The hair now follows continuous arcs into the chignon. The mantle hangs from the shoulder across the thighs. The camera close to the vessel exposed daylight over the palm. The new [grip study](../../out/scratch/sculpture-r1/grip.png) shows the raised palm, separated fingertips curved under the bowl and a finer 256-sided rim. Sheet 5 widens the views to include the full bedding stones. Use the same render settings with `--vfov 46` for the libation, `--vfov 52` for the olive bearer and four input panels for this sheet.

In the east, fitting checks identified an arm extending in front of the ledge, a chair entering the ground and waves penetrating the sill. Repositioning the bodies and giving the waves a bed cleared all three. The seated knees are now carved in the mantle with only the ankles emerging. The same tests include the west group.

The 1600 × 900 partial precinct view has a mean luma of 139.96 and HSV saturation of 41.04%, compared with 134.91 and 42.85% in reference 2. Its mean red minus blue is −6.11 against +20.83. More sky is open, the west and north shrines are visible, and the future foreground olive, visitors and smoke are absent. At the specified life size the two bronzes occupy less of the frame than in the reference. The 14-sample colour view took 0.721 s including PNG on the RTX A4500, with the scene already loaded. These measurements apply to the four-module selection.
