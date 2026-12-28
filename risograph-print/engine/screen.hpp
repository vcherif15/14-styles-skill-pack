// screen.hpp - turns an amount of ink (0..1) into dots, lines or squares.
#pragma once
#include "core.hpp"
namespace ht {

// Grain  the "grain touch" of a Risograph: fine random specks that never make a pattern. The normal choice. Pitch 2 to 4
// Round  classic newspaper screen: dots in the light, a checkerboard in the middle, paper holes in the dark
// Disc   clean circles that grow until they touch (pop, loud). Same look as dots that fly around
// Line   parallel lines that get thicker (engraving, harder mood)
// Square blocks (posters, numbers, machines)
// Cross  two crossing line screens (fabric, heavy shadow)
// Ring   circles around one point (cx, cy): focus, sound, impact
enum class Dot { Grain, Round, Disc, Line, Square, Cross, Ring };

struct Screen {
  float pitch = 2.4f;            // size of one grain, or the distance between dots, in page units
  float angle = 45;              // degrees, only for dots and lines. Two inks with dots need different angles (45, 75, 15)
  Dot shape = Dot::Grain;
  static Screen grain(float size = 2.4f) { Screen s; s.pitch = size; return s; }
  static Screen dots(float pitch = 14, float angle = 45, Dot shape = Dot::Round) { Screen s; s.pitch = pitch; s.angle = angle; s.shape = shape; return s; }
  static Screen lines(float pitch = 10, float angle = 30) { return dots(pitch, angle, Dot::Line); }
  float cx = pageSize().x / 2, cy = pageSize().y / 2;      // centre, only for Ring
  float ox = 0, oy = 0;          // slides the grid. Leave at 0: the grid stands still and the picture moves under it
  float lightEnd = .008f, darkEnd = .992f;  // less ink than lightEnd prints nothing, more than darkEnd prints solid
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
// Grain touch: a tile of random numbers without clumps and without a pattern (blue noise), made once at the start.
// 256 x 256 grains, two samples per grain, every value between 0 and 1 is equally frequent
struct GrainTile {
  static constexpr int N = 256, M = 512; vector<float> t;
  static void rank(vector<float>& v) { vector<uint32_t> o(v.size()); for (size_t i = 0; i < o.size(); i++) o[i] = (uint32_t)i; std::sort(o.begin(), o.end(), [&](uint32_t a, uint32_t b) { return v[a] < v[b]; }); for (size_t i = 0; i < o.size(); i++) v[o[i]] = (i + .5f) / o.size(); }
  static vector<float> soft(const vector<float>& v, int n, float c) { vector<float> a(v.size()), b(v.size()); for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) a[(size_t)y * n + x] = c * v[(size_t)y * n + x] + (1 - c) * .5f * (v[(size_t)y * n + (x + 1) % n] + v[(size_t)y * n + (x + n - 1) % n]); for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) b[(size_t)y * n + x] = c * a[(size_t)y * n + x] + (1 - c) * .5f * (a[(size_t)((y + 1) % n) * n + x] + a[(size_t)((y + n - 1) % n) * n + x]); return b; }
  GrainTile() { vector<float> v((size_t)N * N); for (size_t i = 0; i < v.size(); i++) v[i] = rnd((uint32_t)i * 7 + 3); for (int k = 0; k < 6; k++) { auto b = soft(soft(v, N, .4f), N, .4f); for (size_t i = 0; i < v.size(); i++) v[i] -= b[i]; rank(v); }
    t.resize((size_t)M * M); for (int y = 0; y < M; y++) for (int x = 0; x < M; x++) t[(size_t)y * M + x] = v[(size_t)(y / 2) * N + x / 2]; t = soft(t, M, .5f); for (size_t i = 0; i < t.size(); i++) t[i] += .02f * rnd((uint32_t)i); rank(t); }
  float at(float u, float v) const { u *= 2; v *= 2; int X = (int)floorf(u), Y = (int)floorf(v); float a = u - X, b = v - Y; auto g = [&](int x, int y) { return t[(size_t)(y & (M - 1)) * M + (x & (M - 1))]; }; return mix(mix(g(X, Y), g(X + 1, Y), a), mix(g(X, Y + 1), g(X + 1, Y + 1), a), b); }
};
inline const GrainTile& grainTile() { static GrainTile g; return g; }
inline float look(const float* T, float x) { x = clamp(x) * 1024; int i = (int)x; return mix(T[i], T[i + 1], x - i); }
}  // namespace detail

inline float discRadius(float c) { return detail::look(detail::tables().disc, c); }  // in cells

// u, v: position in cells. c: ink 0..1. px: how many cells one output pixel covers (for clean edges)
inline float dotAt(Dot shape, float u, float v, float c, float px) {
  using namespace detail; px = std::max(px, 1e-4f);
  auto edge = [&](float d) { return clamp(.5f + d / px); };  // d: signed distance in cells, positive inside the ink
  switch (shape) {
    case Dot::Grain: { float th = grainTile().at(u, v), w = .12f + .55f * px; return clamp(.5f + (c * (1 + w) - .5f * w - th) / w); }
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
