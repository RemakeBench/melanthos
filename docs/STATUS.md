# The Last Crossing · Melanthos

[Watch the scored animatic](../out/final/melanthos_animatic.mp4) · [Original stereo score](../audio/score.wav) · [Eight views](../out/scratch/closing/eight.png) · [Film frames](../out/scratch/shutter-cut/arc-colour.png) · [Review log](LOG.md)

## Blocked before step 7

**Three of eight complete views reached 4/5 in both passes. Five remain at 3/5 in colour.** Independent close inspections also find gaps in stone supports, unconvincing joints and stiff gestures. Several actions cannot be identified at the distance shown. The [gate](PROMPT.md#process) requires a reference match and at least 4/5 in every area. The minimum for visibility is still 0. The minimum for the eight entire compositions is 3. The film’s visual arc scored 4.

The operator’s production clock ends at **00:49 PST on 17 December 2026**. With under six minutes remaining, the work still requires changes to the city, new assemblies, repeated clay and colour reviews, an updated rehearsal and verification. For scale, the last full assembly took 130 seconds, the last camera sweep took 429 seconds and the full rehearsal render took 1,306 seconds on the closing host. A new sweep alone would overrun the remaining time. The approval wait has never started.

The entry in `out/final/` is the **60.000 s, 960 × 540, 30 fps scored animatic**. The 1920 × 1080 stills below are review studies. No approval set was issued to `out/stills/`. There is no 4K film or 1080p release. The [cinematic brief](CINEMATIC.md) reserves those for after approval. The isolated UHD exposures are performance tests.

## Match to the eight references

Read each linked pair with the [original](../refs/README.md) on the left. [Review 146](LOG.md#146--eight-views-of-melanthos) scored the compositions in clay before colour. The columns on the right report mean luma and standard deviation in code values from 0 to 255. See the [full measurements](../out/scratch/closing/stats.txt). The close agreement in brightness leaves visible differences in the forms, especially the hillsides.

| Comparison | Clay | Final | Reference | Study | Main difference |
| --- | ---: | ---: | ---: | ---: | --- |
| [1 Landfall](../out/scratch/closing/pair-1.png) | 3 | 3 | 100.3 ± 47.1 | 98.5 ± 44.0 | The long, straight quay and rows of roofs obscure the market approach. |
| [2 Painted eaves](../out/scratch/closing/pair-2.png) | 4 | 4 | 134.9 ± 54.6 | 135.3 ± 53.1 | The painted order and altar read well. Clean paving and little visible smoke. |
| [3 Market day](../out/scratch/closing/pair-3.png) | 4 | 3 | 119.4 ± 60.5 | 116.5 ± 59.2 | The cliff crowds the temple. Goods are smooth and bright, gestures posed. |
| [4 Potters’ stair](../out/scratch/closing/pair-4.png) | 4 | 4 | 119.1 ± 53.4 | 117.7 ± 54.9 | The working lane reads clearly. Plaster and openings are too straight and clean. |
| [5 Before the chorus](../out/scratch/closing/pair-5.png) | 3 | 3 | 134.9 ± 52.7 | 129.2 ± 49.8 | Too much sea behind the stage, repeated seating and gestures. |
| [6 Unloading](../out/scratch/closing/pair-6.png) | 4 | 4 | 128.8 ± 61.3 | 126.6 ± 60.6 | Rigging, planks and load supports read. Little wear and an empty opposite shore. |
| [7 Last sun](../out/scratch/closing/pair-7.png) | 3 | 3 | 112.0 ± 53.6 | 112.8 ± 48.1 | The near wall dominates the slope. Little scrub and a hidden orchestra floor. |
| [8 Lights on the quay](../out/scratch/closing/pair-8.png) | 3 | 3 | 73.6 ± 39.1 | 74.3 ± 37.4 | Small distant boats, compressed stairs and a quiet waterfront. |

## What to watch

The 25-bar score follows a day on the water and the work carried ashore. Every quarter note spans 18 frames at 30 fps. See the [camera plan](COMPOSITION.md) and [cue sheet](../audio/score_map.md) for the lenses, marks and shutter timing.

| Time | Picture and music |
| --- | --- |
| 0–12 s | Follow an arriving sail, cut to a taut line and travel alongside an oared ship. The plucked melody gathers a reed and low drum. |
| 12–19.2 s | Carry the silhouette of a sealed transport jar to the workshop at 14.4 s. Paired clay taps change sides. Open out to the stepped lane and donkey. |
| 19.2–33.6 s | Pass between the stalls. A raised palm at 24 s becomes the caller’s hand. The two groups answer the skin drum. Rise over the tiers and hold for one beat. |
| 33.6–43.2 s | Climb through the gateway as the wordless voices enter. Keep the corner of the painted order in place at 38.4 s. Descend to the bronze. At 42 s cut close to the bowl. |
| 43.2–52.8 s | The shape of the dish opens into the theatre on a low F and drum. The rising camera reveals the whole harbour. |
| 52.8–60 s | Return to linen and rigging, align two masts at 55.2 s, settle between the bows at 58.8 s and let the lower lyre phrase decay. |

The [C++ score](../src/score/) uses generated partials, filtered noise, resonant percussion and a synthetic room. The original 48 kHz stereo PCM24 master is 2,880,000 sample pairs long. The [measurements](../out/score/measure.txt) give −16.20 LUFS and −1.80 dBTP. The loudest pair, 2,074,148, falls in frame 1296, 548 samples after the bar begins. The mix and picture timing were checked numerically. There was no listening test.

## The current edit

The movie uses the frozen city from `968af6d` with the camera work in `a4a04ae` and `fbf51ca` and the shutter change in `4b08a3a`. Nineteen C++ modules produce 48,820 meshes, 92,450,269 unique triangles, 2,450,214 placements, 94 lights, 54 smoke plumes and five wakes. The [placement index](COVERAGE.md) covers 340 distinct names. A name can represent many objects.

* At 24 seconds the [cut to the chorus](LOG.md#150--from-the-lane-to-the-reply) earned 4. The camera lifts after the goods and cart register, putting the palm against the ground. The gait and companions earned 3.
* During the [descent](LOG.md#152--the-descent-to-the-bowl) at frames 1152–1259 the exposure shortens from 1/60 to 1/90 second. The bronze stands fully in frame over the beat at 1224. Its wrist, dish and sandal now read more clearly in motion samples. The orbit and the match into the bowl earned 4. The figure on its pedestal earned 3. The [native base detail](../out/scratch/shutter-cut/colour/supports.png) still exposes open paving joints under a very regular block, graded 2.
* The 180° shutter at the gateway retains motion blur over the nearest stone. [Native crops](LOG.md#153--matched-details-in-both-exposures) of a shrub at 1008 and a patch of wall at 1188 remain at 1. A different crop at 1008 shows the supported gateway clearly at 4. The grades describe those particular views.
* The [full camera sweep](../out/scratch/market-cut/director_check.log) passed all eight fixed lenses, all 1,800 frame centres, 15 moves, two holds and 51 gateway rays. The minimum moving clearance was 0.7521 m. The wider shutter was used for the clearance bound.
* The [source check](../out/scratch/shutter-cut/checks.log) found zero errors and four brightness warnings at frames 1049, 1058, 1062 and 1070. [Consecutive frames](../out/scratch/cadence/colour-1040.png) show the shaded gate passing in front of the lit court. [All 58 independent rerenders](../out/scratch/shutter-cut/crosscheck.log) matched their source PNGs byte for byte.
* [Review 154](LOG.md#154--continuity-through-the-three-passages) inspected all 180 frames of three passages in both clay and colour. No obvious flash, teleport or unintended cut was visible. The greeting, gate and first two parts of the turn reached 4. The final push reached 3 because the profile merges with the columns and the drapery looks rigid.
* The [container check](../out/scratch/shutter-cut/movie.txt) found 1,800 H.264 frames and 2,880,000 sample periods of stereo AAC after trimming. The [SHA-256](../out/scratch/shutter-cut/signature.txt) matched after transfer. Verification covered the source sequence and MP4 timing tables. The encoded tracks were not decoded for a playback test. The master regenerated byte for byte.

## Why the local scores matter

The [review history](LOG.md) records clay before colour, caps final scores at clay and takes the minimum. The following are individual unresolved observations. Each score belongs to the cited review and field of view. The [handover](HANDOVER.md) tracks subsequent changes and the full label inventory.

| Study | Score | Visible limit |
| --- | ---: | --- |
| Stair support, 132 | 2 | The third landing looks undercut in Seat C. The [contact test](../out/scratch/closing/acropolis_check.log) found 143 direct bearing pairs out of 145. Each miss had two nearby hits. This cannot rule out the visible gap. |
| Houses, 130 | 2 | The earthen core behind broken lime, thickness of inner reveals and access to the upper rooms remain hard to read. |
| Workshop, 137 | 2 | The stream ends in angular chips and flat pools. Its path into the earth is unclear. |
| Cliff and ground, 129 | 2 | Smooth planes, ledges and narrow furrows remain evident at close range. The earlier approach scored 1 at 1008. Review 133 gave the new staging 4 and noted that the cliff was soft. |
| Olives, 134 | 3 | Both trees reach 4 in the landscape. Their wounds, bark and flares still show regular folds or joins. |
| Theatre, 131 | 3 | Aisles and benches read, with repeated notches at stair ends and an angular opening at the upper crossing. |
| Freight, 135 | 3 | The loaded quay jars reach 4 in the moving compositions. The native crop shows a faceted tie and an abrupt handle root. |
| Bronze, 136 | 3 | The bowl and gesture score 4. The index root and little finger still distract under magnification. |
| Installation of clay stock, 138 | 3 | Wider views show the trestle feet, but the pots look too similar and the house drain’s fall is unclear. |
| East mole, 139 | 1 | The boats frame the water, but the handoff disappears against the moored boat and stalls. |
| Chorus, 140 | 3 | Groups read at 4 in still 5. The reply still has stiff elbows and rounded fingers, with little palm compression. |
| Defensive circuit, 141 | 3 | The tower and curtain reached 4. Hardware, the gap above the sill and vertical seams in the parapet remain visible. |
| Distant cast, 143 | 0 | The people at the summit in 1, along the stage wall in 5, on the tiers in 7 and in both transfers in 8 cannot be identified on the reduced boards. The handoff reaches 3 and the grip 2 in the close studies. |
| Offering, 144 | 3 | The selected path holds the full figure at 4 for the beat. In the push the wrist briefly crosses a painted stripe. |

Other outstanding studies include temple carvings (98), water striking the basin (105), harbour stonework (86), open water and wakes (113), oarsmen’s shoulders and tunics (126), working grips (124), wind in stall cloth (119), laundry (71), animals (106), ground cover (73) and fire and smoke (120). Earlier unseen contacts retain their original scores in the log.

## Time and cost

All pods are stopped. The operator’s balance shows **$12.37 spent** out of $20, leaving **$7.13** before the $19.50 stop. The final build passed [five CTests](../out/scratch/shutter-cut/compile.log). The [22-pose estimate](HANDOVER.md#4k-estimate-for-the-current-edit) at 3840 × 2160, 36 samples, three indirect bounces and denoising gives **5.05 RTX 4090 GPU-hours** for 1,800 frames. At the measured $0.89 per hour this is $4.49 for tracing and postprocessing.

With five equivalent pods in parallel, promptly releasing each worker, the projection for an approved film is **82–92 minutes and $5.61–6.35**. With six it is 72–82 minutes and $5.83–6.72. Both assume 15–25 minutes of overhead per worker. Provisioning delays, transport of full-size frames and serial encoding can exceed that allowance. Neither projection funds further art changes, repeated reviews or the eight stills. The operator deadline prevents completing that work.

The [production handover](HANDOVER.md#market-and-offering-in-the-scored-animatic) records versions, hashes, shot ranges and review evidence. Git tracks the C++/CUDA sources, score, references and documents. The local `out/` directory is ignored by Git. Keep it with the checkout for the movie and linked image evidence. The pod caches were disposable.
