// move.hpp - movement like a machine made of paper: steps, clicks, flaps, cranks. Every function gives a number for a time.
#pragma once
#include "core.hpp"
namespace ht {
namespace move {
// A wheel that jumps from tooth to tooth: n clicks while u goes 0..1. bite = part of each click in which it moves, the rest it stands still
inline float ratchet(float u, int n, float bite = .45f, float kick = .16f) { u = clamp(u) * n; float k = std::min((float)n, floorf(u)), f = u - k; if (k >= n) return 1; float a = clamp(f / bite); a = a < 1 ? a * a * (3 - 2 * a) + kick * sinf(PI * a) * a : 1 + kick * .35f * expf(-(f - bite) * 9) * sinf((f - bite) * 26); return (k + a) / n; }
// A piece is slapped down: height 1 (in the hand) .. 0 (on the table), with one small bounce of the paper
inline float slap(float u) { u = clamp(u); return u < .45f ? 1 - powf(u / .45f, 2.2f) : .13f * fabsf(sinf((u - .45f) / .55f * TAU)) * (1 - u) * 1.8f; }
// A hand that pushes something in and goes away again: 0 out .. 1 in .. 0 out. hold = share of the time it rests on the thing
inline float poke(float u, float hold = .25f) { u = clamp(u); float a = (1 - hold) * .5f; return u < a ? easeInOut(u / a) : u < a + hold ? 1 : 1 - easeInOut((u - a - hold) / a); }
// A flap on a paper hinge: 0 closed .. 1 open, falls the last bit and trembles
inline float flap(float u) { u = clamp(u); return u < .55f ? powf(u / .55f, 1.8f) : 1 - .10f * expf(-(u - .55f) * 9) * fabsf(sinf((u - .55f) * 22)); }
// Pendulum in degrees: swings and dies out. t in seconds
inline float swing(float t, float degrees = 10, float perSecond = 1.4f, float damp = 1.2f) { return t < 0 ? 0 : degrees * cosf(TAU * perSecond * t) * expf(-damp * t); }
// A piece hanging on one pin that is hit at time 0
inline float knock(float t, float degrees = 8, float perSecond = 3, float damp = 5) { return t < 0 ? 0 : degrees * sinf(TAU * perSecond * t) * expf(-damp * t); }
// Two wheels that touch: the second one turns the other way, by the ratio of their teeth
inline float geared(float turn, float teeth1, float teeth2, float phase = 0) { return -turn * teeth1 / teeth2 + phase; }
// Crank and rod: how far a slider is pushed when the crank stands at `deg` (0 = far out). r crank, l rod
inline float crank(float deg, float r, float l) { float a = deg * DEG, s = r * sinf(a); return r * cosf(a) + sqrtf(std::max(0.f, l * l - s * s)) - (l - r); }
// Which picture of a row is shown when n pictures change at `perSecond`: replacement animation, blinking, mouths
inline int swap(float t, int n, float perSecond = 8) { int k = (int)floorf(t * perSecond + 1e-3f) % std::max(1, n); return k < 0 ? k + n : k; }
// 0 before `at`, then jumps to 1: a thing that is suddenly there
inline float cut(float t, float at) { return t + 1e-4f >= at ? 1.f : 0.f; }
}  // namespace move
}  // namespace ht
