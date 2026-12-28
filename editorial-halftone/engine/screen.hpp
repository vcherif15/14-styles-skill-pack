// screen.hpp - turns an amount of ink (0..1) into dots, lines or squares.
#pragma once
#include "core.hpp"
namespace ht {

// Round  classic newspaper screen: dots in the light, a checkerboard in the middle, paper holes in the dark
// Disc   clean circles that grow until they touch (pop, loud). Same look as dots that fly around
// Line   parallel lines that get thicker (engraving, harder mood)
// Square blocks (posters, numbers, machines)
// Cross  two crossing line screens (fabric, heavy shadow)
// Ring   circles around one point (cx, cy): focus, sound, impact
enum class Dot { Round, Disc, Line, Square, Cross, Ring };

struct Screen {
  float pitch = 10;              // distance between dots in page units. Smaller = more detail
  float angle = 45;              // degrees. 45 hides the grid best. A second ink needs its own angle (75 or 15)
  Dot shape = Dot::Round;
  float cx = pageSize().x / 2, cy = pageSize().y / 2;      // centre, only for Ring
  float ox = 0, oy = 0;          // slides the grid. Leave at 0: the grid stands still and the picture moves under it
  bool through = false;          // true: between the dots you see what is already on the page (a veil of dots)
  float lightEnd = .02f, darkEnd = .985f;  // less ink than lightEnd prints nothing, more than darkEnd prints solid
  // Change the ink per place: gets page x, y and the ink amount, gives back the new amount. For sweeps, waves, reveals
  std::function<float(float, float, float)> mod;
};

namespace detail {
struct Tables {
  float round[1026], disc[1026];
  Tables() {
    const int N = 256; vector<float> s; s.reserve(N * N);
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) s.push_back(.25f * (2 + cosf(TAU * (i + .5f) / N) + cosf(TAU * (j + .5f) / N)));
    std::sort(s.begin(), s.end());
    for (int i = 0; i <= 1024; i++) round[i] = s[std::min(s.size() - 1, (size_t)((double)i / 1024 * s.size()))];
    // disc: radius for a coverage, including the overlap of neighbours
    auto cover = [](float r) { if (r <= .5f) return PI * r * r; float a = acosf(.5f / r); return std::min(1.f, PI * r * r - 4 * (r * r * a - .5f * sqrtf(r * r - .25f))); };
    float r = 0; for (int i = 0; i <= 1024; i++) { float c = i / 1024.f; while (r < .7072f && cover(r) < c) r += .0002f; disc[i] = r; }
    round[1025] = round[1024]; disc[1025] = disc[1024];
  }
};
inline const Tables& tables() { static Tables t; return t; }
inline float look(const float* T, float x) { x = clamp(x) * 1024; int i = (int)x; return mix(T[i], T[i + 1], x - i); }
}  // namespace detail

inline float discRadius(float c) { return detail::look(detail::tables().disc, c); }  // in cells

// u, v: position in cells. c: ink 0..1. px: how many cells one output pixel covers (for clean edges)
inline float dotAt(Dot shape, float u, float v, float c, float px) {
  using namespace detail; px = std::max(px, 1e-4f);
  auto edge = [&](float d) { return clamp(.5f + d / px); };  // d: signed distance in cells, positive inside the ink
  switch (shape) {
    case Dot::Round: {
      float s = .25f * (2 + cosf(TAU * u) + cosf(TAU * v)), th = look(tables().round, 1 - c), g = .25f * TAU * sqrtf(sinf(TAU * u) * sinf(TAU * u) + sinf(TAU * v) * sinf(TAU * v));
      return clamp(.5f + (s - th) / std::max(g * px, .006f)); }
    case Dot::Disc: { float a = u - floorf(u + .5f), b = v - floorf(v + .5f), r = discRadius(c); a = fabsf(a); b = fabsf(b);
      float d = r - sqrtf(a * a + b * b); d = std::max(d, r - sqrtf((1 - a) * (1 - a) + b * b)); d = std::max(d, r - sqrtf(a * a + (1 - b) * (1 - b))); return edge(d); }
    case Dot::Line: case Dot::Ring: { float a = fabsf(v - floorf(v + .5f)); return edge(c * .5f - a); }
    case Dot::Square: { float a = fabsf(u - floorf(u + .5f)), b = fabsf(v - floorf(v + .5f)); return edge(sqrtf(c) * .5f - std::max(a, b)); }
    case Dot::Cross: { float w = 1 - sqrtf(1 - clamp(c)), a = fabsf(u - floorf(u + .5f)), b = fabsf(v - floorf(v + .5f)); return edge(w * .5f - std::min(a, b)); }
  }
  return 0;
}

// Ready-made changes for Screen::mod -----------------------------------------------------------------
namespace sweep {
// The picture prints itself along a direction (degrees). u 0..1 is the progress, soft the width of the front in page units
inline std::function<float(float, float, float)> across(float u, float dir = 0, float soft = 260, float W = pageSize().x, float H = pageSize().y) {
  float c = cosf(dir * DEG), s = sinf(dir * DEG), R = .5f * (fabsf(W * c) + fabsf(H * s));
  return [=](float x, float y, float k) { float d = (x - W / 2) * c + (y - H / 2) * s, f = mix(-R - soft, R, u); return k * smooth(f + soft, f, d); };
}
// A circle opens from (cx, cy)
inline std::function<float(float, float, float)> iris(float u, float cx, float cy, float R = 1200, float soft = 200) {
  return [=](float x, float y, float k) { float d = hypotf(x - cx, y - cy), f = mix(-soft, R, u); return k * smooth(f + soft, f, d); };
}
// All dots grow together, each one with its own small delay
inline std::function<float(float, float, float)> grow(float u, float pitch = 40, int seed = 1) {
  return [=](float x, float y, float k) { float d = .5f * noise(x / (pitch * 3), y / (pitch * 3), seed); return k * easeOut((u * 1.5f - d)); };
}
// A ring of bigger dots runs outwards (impact, sound, a heartbeat)
inline std::function<float(float, float, float)> ripple(float t, float cx, float cy, float speed = 900, float width = 90, float power = .5f) {
  return [=](float x, float y, float k) { float d = (hypotf(x - cx, y - cy) - speed * t) / width; float w = expf(-d * d) * expf(-1.4f * t); return clamp(k + (k > .01f ? power * w : 0)); };
}
}  // namespace sweep
}  // namespace ht
