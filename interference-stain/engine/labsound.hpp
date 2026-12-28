// labsound.hpp - sounds of a laboratory, made in code like the rest: machine hum, beep, relay, counter ticks, belt, notes, water under glass.
// All of them are quiet on purpose. Start with gain 1.
#pragma once
#include "sound.hpp"
namespace ht {
namespace sfx {
// a machine that is on: transformer hum and a little air
inline Clip hum(float seconds = 4, float strength = .6f, float hz = 50, int seed = 0) {
  Dice d(seed, 31); Clip c = blank(seconds); const float a[7] = {.5f, 1, .25f, .42f, .10f, .16f, .05f}; for (int k = 0; k < 7; k++) { double ph = d.u(); float f = hz * (k + 1); for (size_t i = 0; i < c.l.size(); i++) { float t = i / (float)RATE, w = 1 + .05f * sinf(TAU * .23f * t + k); float s = sinf((float)(ph - floor(ph)) * TAU) * a[k] * .12f * w; ph += f / RATE; c.l[i] += s; c.r[i] += s; } }
  flow(c, 0, seconds, .8f, d, [&](float t, float) { return Air{420, .6f, .020f + .006f * rough(t, .6f, seed), 0}; });
  c = finish(c, -40 + hard(strength), 0, 0, 1800, 40); return c.fade(std::min(.4f, seconds * .2f), std::min(.5f, seconds * .2f));
}
// one clean beep, as when a picture is taken
inline Clip beep(float pitch = 1, float seconds = .16f, float strength = .6f) { Clip c = blank(seconds + .25f); ring(c, T0, 1046 * pitch, 8, .5f, 0, .006f, 1, .02f, seconds, .05f); ring(c, T0, 2093 * pitch, 6, .08f, 0, .006f, 1, .02f, seconds, .04f); return finish(c, -31 + hard(strength), .18f, .12f, 5200); }
// the heavy switch of the tube, then it is quiet
inline Clip relay(float strength = .6f, int seed = 0) { Dice d(seed, 32); Clip c = blank(.5f); for (int k = 0; k < 2; k++) { float t = T0 + k * .034f, v = k ? .5f : 1; body(c, t, 240, {{1, 1, .06f}, {1.9f, .6f, .05f}, {3.3f, .35f, .035f}}, .35f * v, d); hiss(c, t, .0004f, .016f, .12f * v, 900, 5200, d); } return finish(c, -25 + hard(strength), .2f, .14f, 6500); }
// counter ticks, spread by chance like real counts. rate(u) = how many per second
inline Clip counts(float seconds, const std::function<float(float)>& rate, float strength = .6f, int seed = 0) { Dice d(seed, 33); Clip c = blank(seconds + .1f); for (float t = .01f; t < seconds;) { float r = std::max(.5f, rate(t / seconds)); hiss(c, t, .0002f, .004f, .22f * d.in(.6f, 1), 1400, 6200, d, d.in(-.2f, .2f)); ring(c, t, d.in(2100, 2500), .012f, .10f, 0, .0003f); t += -logf(1 - d.u() * .999f) / r; } return finish(c, -37 + hard(strength), .10f, .08f, 6500); }
// a belt on rollers with its motor
inline Clip belt(float seconds = 3, float strength = .6f, int seed = 0) { Dice d(seed, 34); Clip c = blank(seconds); flow(c, 0, seconds, .7f, d, [&](float t, float) { return Air{260 + 40 * rough(t, 3, seed), 1.2f, .05f, 0}; }); flow(c, 0, seconds, .7f, d, [&](float t, float) { float b = fmodf(t * 3.1f, 1); return Air{900, 2, .012f + .020f * expf(-b * 9), .3f * sinf(t)}; }); c = finish(c, -36 + hard(strength), .06f, .1f, 3200, 60); return c.fade(std::min(.3f, seconds * .2f), std::min(.4f, seconds * .2f)); }
// one struck string. midi 60 = middle C; seconds: when the damper falls
inline Clip note(int midi = 60, float seconds = 1.2f, float strength = .6f, int seed = 0) { Dice d(seed, 35); const float f = midiHz((float)midi), B = .00035f * powf(2, (midi - 60) / 12.f), T = clamp(9 - (midi - 48) * .12f, 1.5f, 10); Clip c = blank(seconds + 1.0f); for (int k = 1; k <= 12; k++) { float h = f * k * sqrtf(1 + B * k * k), a = .34f * powf((float)k, -1.15f) * expf(-k * .10f * (1.4f - strength)) * (k == 7 ? .3f : 1); for (float e : {-.6f, .7f}) ring(c, T0, h * powf(2, e / 1200), T / (1 + .35f * k), a * .55f, clamp((midi - 64) / 40.f, -.6f, .6f), .0016f, 1, .02f, seconds, .18f); } hiss(c, T0, .001f, .03f, .035f, 200, 1800, d); ring(c, T0, 98, .08f, .06f, 0, .002f); return finish(c, -25 + hard(strength), .26f, .32f, 6000, 40); }
// under water, very close: a soft low room with small bubbles far away. Lay it under a microscope film
inline Clip underwater(float seconds = 8, float strength = .6f, int seed = 0) { Dice d(seed, 36); Clip c = blank(seconds); flow(c, 0, seconds, .85f, d, [&](float t, float) { return Air{130 + 60 * rough(t, .35f, seed), .8f, .07f + .03f * rough(t, .5f, seed + 1), .3f * sinf(t * .4f)}; }); flow(c, 0, seconds, .85f, d, [&](float t, float) { return Air{360 + 160 * rough(t, .5f, seed + 2), 2.4f, .018f, -.3f * sinf(t * .3f)}; }); for (float t = d.in(.4f, 1.6f); t < seconds - .3f; t += d.in(.7f, 2.6f)) { float h = d.in(330, 720), p = d.in(-.6f, .6f); ring(c, t, h, .10f, d.in(.010f, .028f), p, .006f, .72f, .03f); } c = finish(c, -40 + hard(strength), .2f, .4f, 1500, 40); return c.fade(std::min(.6f, seconds * .2f), std::min(.7f, seconds * .2f)); }
// many tiny hairs beating: a soft flutter
inline Clip flutter(float seconds = 1, float hz = 24, float strength = .6f, int seed = 0) { Dice d(seed, 37); Clip c = blank(seconds); flow(c, 0, seconds, .7f, d, [&](float t, float u) { float b = .5f + .5f * sinf(TAU * hz * t + 2 * rough(t, 3, seed)); return Air{520 + 260 * b, 1.6f, .09f * b * b * arc(u), .3f * sinf(t * 2)}; }); return finish(c, -36 + hard(strength), .12f, .2f, 2600, 90); }
// something springs back under water: a quick rubbery snap
inline Clip snap(float pitch = 1, float strength = .6f, int seed = 0) { Dice d(seed, 38); Clip c = blank(.5f); ring(c, T0, 300 * pitch, .14f, .5f, 0, .002f, 2.2f, .018f); ring(c, T0, 610 * pitch, .07f, .16f, 0, .002f, 1.9f, .014f); hiss(c, T0, .001f, .028f, .06f, 500, 2600, d); return finish(c, -26 + hard(strength), .22f, .2f, 4200); }
// a drop of glass on glass: the cover slip is laid down, the slide moves in its clip
inline Clip glass(float pitch = 1, float strength = .6f, int seed = 0) { Dice d(seed, 39); Clip c = blank(.6f); for (int k = 0; k < 2; k++) body(c, T0 + k * .045f, 3100 * pitch, {{1, 1, .10f}, {1.52f, .6f, .07f}, {2.27f, .3f, .05f}}, .14f * (k ? .45f : 1), d, .1f); hiss(c, T0, .0006f, .02f, .03f, 1500, 6000, d); return finish(c, -31 + hard(strength), .25f, .2f, 7500); }
}  // namespace sfx
}  // namespace ht
