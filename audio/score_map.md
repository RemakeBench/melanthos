# The Last Crossing · Original score

The [stereo master](score.wav) runs for exactly 60 seconds. Start it at frame zero. The lyre's **A–D–E–F–E–D** rises with the sail, gathers other players and returns an octave lower between the spars at dusk. The high F lasts three eighth notes. At the harbour reverse, the same notes take on a different colour as a low F replaces the opening D.

The POLIS composer wrote the music, performances, synthesis, room, mix and PCM writer in C++20 for this cut. All instruments and ambience come from the [score source](../src/score/). There are no recordings, sample banks, external sound engines or generated audio assets. The bowed sections, sung vowels and harmony are contemporary scoring choices for a story set in antiquity.

## Cue sheet

The [camera clock](../src/cameras.hpp) supplies 30 frames per second. At 100 BPM in 4/4 each quarter note is 18 frames or 28,800 stereo sample pairs. Each bar lasts 72 frames. The 25 bars fill all 1,800 frames of the [edit](../docs/COMPOSITION.md#score-and-edit). Bar and beat numbers below start at one. Frame and sample indices start at zero.

| Bar.beat | Frame | Seconds | Music and picture |
| --- | --- | --- | --- |
| 1.1 | 0 | 0.0 | Inbound sail. Plucked melody over open D and A. A bowed drone rises under the strings, then a reed answers. |
| 4.1 | 216 | 7.2 | The stay comes into view on a low drum stroke. |
| 5.1 | 288 | 9.6 | Oars. Plucked eighth notes take up the pulse. |
| 6.1 | 360 | 12.0 | Cargo jars. A–D–E–F against two resonant clay taps and a lighter third. |
| 7.1 | 432 | 14.4 | Potters’ board. Repeat the taps with shorter decays and switch sides. |
| 8.1 | 504 | 16.8 | Down the stair. B natural brightens the tune. The seeds enter under the reed. |
| 9.1 | 576 | 19.2 | Agora. Three strokes divide each bar into 3 + 3 + 2 eighths. A second pipe answers. |
| 11.1 | 720 | 24.0 | Theatre. Two groups clap in answer to the skin. Main accents at frames 720, 747, 774, 792, 819 and 846. |
| 13.1 | 864 | 28.8 | Rising over the seats. The bass moves B flat–C–D as the upper voices open out. |
| 14.4 | 990 | 33.0 | One beat without attacks. The last reflection dies away over the stationary view. |
| 15.1 | 1008 | 33.6 | Sacred way. Low B flat, then bowed sections and the first wordless voices. |
| 16.1 | 1080 | 36.0 | The camera levels. The high line leaps from G to D as the eye reaches the gate. |
| 17.1 | 1152 | 38.4 | Painted eaves. A rising bass carries the voices into a suspension. |
| 18.3 | 1260 | 42.0 | Bronze hand. Two ringing pitches hang above the falling bass level. The lyre picks up D–E. |
| 19.1 | 1296 | 43.2 | Cut from the bronze bowl to the curve of the theatre, then rise over the harbour. Deep F and drum start at pair 2,073,600. Bowed strings, plucked strings and reed share the opening phrase. A second climb reaches A5. |
| 23.1 | 1584 | 52.8 | Furled sail. Back to D, single reed, quiet strokes and a thinning drone. |
| 24.1 | 1656 | 55.2 | Between the spars. The melody returns low on the lyre. |
| 25.3 | 1764 | 58.8 | Fixed view. Only the last plucks and their reflections remain. |

## From notes to sound

[The parts](../src/score/cut.cpp) specify note lengths, dynamics, pitch inflections, ornaments and seats. Seeded variations change each player's timing, vibrato, pressure and tuning. The key cut accents stay on the camera clock.

[The instruments](../src/score/instruments.cpp) give each plucked string slightly stretched partials whose amplitudes depend on the point of contact. Upper modes decay first. A second, weaker vibration beats against the first. The pipes use a bore spectrum, pitch scoops and filtered breath. Bowed players have independent phases, resonances, bow positions and vibrato. Two sets of harmonic amplitudes let the tone brighten with pressure. Broader peaks in the vowel parts suggest an open mouth.

The low drum, frame drum centre and rim excite different combinations of membrane modes. The skin falls in pitch immediately after a blow. Small impacts in pairs of modes suggest metal. Damped modes suggest pottery. Filtered bursts supply the claps and seeds. Slower independent swells on either side of the scene suggest moving air.

[The mix](../src/score/mix.cpp) sends each part to early reflections and eight moving delay lines. The late return rises as the harbour opens. The low end stays near the centre. Linked gain control preserves the stereo position of loud hits. [The writer](../src/score/main.cpp) adds triangular dither and writes 24-bit little-endian PCM.

## Reproduce and verify

From the project root with the development pod running, build and produce the master. The render command rereads and measures the PCM file. A separate check can run against an existing copy.

```sh
ops/remote --noslot 'mkdir -p build out/score &&
  flock build/build.lock cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release &&
  flock build/build.lock cmake --build build --target score -j4 &&
  ./build/score out/score/score.wav > out/score/measure.txt'
cp out/score/score.wav audio/score.wav
ops/remote --noslot './build/score --check audio/score.wav'
```

The [independent PCM reader](../src/score/measure.cpp) checks sample rate, depth, channels, size, loudness, reconstructed peak, stereo correlation, the peak frame and both quiet holds. Its spectrum and pitch estimates use the decoded samples. These are signal checks. Listening in sync with the animatic remains part of editorial review.

| Measurement | Result |
| --- | --- |
| Duration | 2,880,000 stereo sample pairs at 48,000 Hz |
| Integrated loudness | −16.20 LUFS, gated K weighting |
| Peak | −1.85 dBFS at pair 2,074,148 on frame 1296. Estimated −1.80 dBTP with 4× interpolation |
| Channel balance | Left 0.16 dB above right, correlation +0.75 |
| RMS through the theatre, rest, ascent and bronze detail | −18.49, −48.27, −17.39 and −19.97 dBFS |
| RMS through the reverse, furled sail, lamps and final hold | −15.01, −19.90, −23.94 and −45.96 dBFS |
| Opening six pitches in Hz | 440.50, 586.83, 659.00, 697.71, 660.50, 587.33 |
| Dusk return in Hz | 219.50, 293.67, 329.38, 349.23, 329.88, 293.42 |

Repeated renders on the development pod matched byte for byte. The local master has 17,280,044 bytes and SHA-256 `a42bcb32f92b22347601714136e320a14ad80207088a15d303f603bd59fe2c28`.
