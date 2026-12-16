#pragma once

#include "../cameras.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <vector>

namespace crossing {

constexpr int rate = 48000;
constexpr int beat = polis::FILM_BEAT * rate / polis::FILM_FPS;
constexpr int length = polis::FILM_FRAMES * rate / polis::FILM_FPS;
constexpr double quarter = double(beat) / rate;
constexpr double tau = std::numbers::pi * 2;
static_assert(beat == 28800 && length == 100 * beat);

struct Pair {
    double l = 0, r = 0;
    Pair operator*(double x) const { return {l*x, r*x}; }
    Pair& operator+=(Pair rhs) { l+=rhs.l; r+=rhs.r; return *this; }
    Pair operator+(Pair rhs) const { return {l+rhs.l,r+rhs.r}; }
    double peak() const { return std::max(std::abs(l),std::abs(r)); }
    double power() const { return (l*l + r*r)*.5; }
};
using Audio = std::vector<Pair>;
inline double sq(double x) { return x*x; }
inline double ramp(double x) {
    x = std::clamp(x,0.,1.);
    return sq(x)*(3-2*x);
}
inline double db(double x) { return 20*std::log10(std::max(x,1.e-7)); }
inline double gain(double dB) { return std::pow(10.,dB/20); }
inline double pitch(double key) { return 440*std::exp2((key-69)/12); }

struct Dice {
    uint32_t state;
    double bipolar() {
        state ^= state<<13;
        state ^= state>>17;
        state ^= state<<5;
        return state*(1./2147483648.)-1;
    }
};

// All times in quarter notes measured from frame zero. Shape is a signed
// crescendo for sustained notes, or a multiplier on decay for struck notes.
enum Voice { Lyre, Reed, Bass, Bow, Soaring, Vowels, Drum, Edge, Earth,
             Seeds, Hands, Pot, Bronze, Air, Count };
struct Entry {
    Voice voice;
    double start, key, duration, intensity, seat;
    double shape=0, bend=0;
};
using Part = std::vector<Entry>;
struct Score {
    std::array<Part,Count> parts;
    void add(Entry e) { parts[e.voice].push_back(e); }
};

Score compose();
Audio play(const Part& music);
Audio mix(const Score& music);
void measure(const std::filesystem::path& file);

} // namespace crossing
