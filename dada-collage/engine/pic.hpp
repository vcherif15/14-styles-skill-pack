// pic.hpp - a printed picture before it is cut out: photos, rendered 3D subjects, engravings, newspaper, coloured paper, words.
// Everything is measured in page units (a 16:9 page is 1920 x 1080). x goes right, y goes down, 0,0 is the top left corner of the picture.
#pragma once
#include "solid.hpp"
#include "shape.hpp"
#include "screen.hpp"
namespace ht {

struct Ink { float r = 0, g = 0, b = 0; };  // 0..1
inline Ink hex(const char* s) { if (*s == '#') s++; unsigned v = (unsigned)strtoul(s, nullptr, 16); return {(v >> 16 & 255) / 255.f, (v >> 8 & 255) / 255.f, (v & 255) / 255.f}; }
inline Ink mix(Ink a, Ink b, float t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t)}; }
inline Ink operator*(Ink a, float s) { return {a.r * s, a.g * s, a.b * s}; }
inline Ink operator*(Ink a, Ink b) { return {a.r * b.r, a.g * b.g, a.b * b.b}; }
inline float grey(Ink a) { return .299f * a.r + .587f * a.g + .114f * a.b; }

// The colours of the film. Set them once at the top of main(), before the papers are made
struct Look {
  Ink paper = hex("#E9DDC3");   // good paper, aged
  Ink news = hex("#D6C8A8");    // cheap newsprint, more yellow
  Ink white = hex("#F4EEDF");   // the torn inside of paper
  Ink ink = hex("#1E1A18");     // printing black, never pure black
  Ink red = hex("#C4301F");     // the one loud colour
  Ink dull = hex("#6F8286");    // one quiet second colour
  Ink card = hex("#8C7B62");    // brown board, envelopes
  float grain = 1, boil = 1, flicker = 1;   // film grain, pieces laid again by hand, trembling lamp: 0 none, 1 normal
};
inline Look& look() { static Look l; return l; }

// Full path of a font that comes with the engine. See references/look.md for what each one is good for
inline string font(const string& name) { if (const char* e = getenv("HT_ENGINE")) return string(e) + "/fonts/" + name; string f = __FILE__; size_t k = f.find_last_of("/\\"); return (k == string::npos ? string(".") : f.substr(0, k)) + "/fonts/" + name; }
inline const Font& face(const string& n) {  // short names: fat slab block deco black west type news newsbold newsital serif
  static std::map<string, std::unique_ptr<Font>> m; static const std::map<string, string> f = {{"fat", "AbrilFatface-Regular.ttf"}, {"slab", "AlfaSlabOne-Regular.ttf"}, {"block", "Anton-Regular.ttf"}, {"deco", "Limelight-Regular.ttf"}, {"black", "UnifrakturMaguntia-Book.ttf"}, {"west", "Rye-Regular.ttf"}, {"type", "SpecialElite-Regular.ttf"}, {"typebold", "CourierPrime-Bold.ttf"}, {"news", "OldStandard-Regular.ttf"}, {"newsbold", "OldStandard-Bold.ttf"}, {"newsital", "OldStandard-Italic.ttf"}, {"serif", "DMSerifDisplay-Regular.ttf"}};
  auto& p = m[n]; if (!p) { auto i = f.find(n); p.reset(new Font(i == f.end() ? n : font(i->second))); } return *p;
}

namespace detail {
// exact edge coverage of an outline, in pixels: out(x, y, coverage)
template <class F> void coverage(const vector<vector<V2>>& L, int W, int H, F out) {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (auto& l : L) for (auto& p : l) { x0 = std::min(x0, p.x); y0 = std::min(y0, p.y); x1 = std::max(x1, p.x); y1 = std::max(y1, p.y); }
  int X0 = std::max(0, (int)floorf(x0)), Y0 = std::max(0, (int)floorf(y0)), X1 = std::min(W, (int)ceilf(x1) + 1), Y1 = std::min(H, (int)ceilf(y1) + 1), bw = X1 - X0, bh = Y1 - Y0; if (bw <= 0 || bh <= 0) return; vector<float> acc((size_t)(bw + 2) * bh, 0);
  auto edge = [&](V2 a, V2 b) {
    if (a.y == b.y) return; float dir = 1; if (a.y > b.y) { std::swap(a, b); dir = -1; } a.x -= X0; b.x -= X0; a.y -= Y0; b.y -= Y0; float m = (b.x - a.x) / (b.y - a.y), x = a.x; if (a.y < 0) x -= a.y * m; int ys = std::max(0, (int)floorf(a.y)), ye = std::min(bh, (int)ceilf(b.y));
    for (int y = ys; y < ye; y++) { float* r = &acc[(size_t)y * (bw + 2)]; float dy = std::min((float)y + 1, b.y) - std::max((float)y, a.y); if (dy <= 0) continue; float xn = x + m * dy, d = dy * dir, p = clamp(x, 0, (float)bw), q = clamp(xn, 0, (float)bw); x = xn; if (p > q) std::swap(p, q); float pf = floorf(p); int pi = (int)pf; float qc = ceilf(q); int qi = (int)qc;
      if (qi <= pi + 1) { float f = .5f * (p + q) - pf; r[pi] += d - d * f; r[pi + 1] += d * f; }
      else { float s1 = 1 / (q - p), f = p - pf, a0 = .5f * s1 * (1 - f) * (1 - f), g = q - qc + 1, am = .5f * s1 * g * g; r[pi] += d * a0; if (qi == pi + 2) r[pi + 1] += d * (1 - a0 - am); else { float a1 = s1 * (1.5f - f); r[pi + 1] += d * (a1 - a0); for (int i = pi + 2; i < qi - 1; i++) r[i] += d * s1; float a2 = a1 + (qi - pi - 3) * s1; r[qi - 1] += d * (1 - a2 - am); } r[qi] += d * am; } }
  };
  for (auto& l : L) for (size_t i = 0; i < l.size(); i++) edge(l[i], l[(i + 1) % l.size()]);
  for (int y = 0; y < bh; y++) { float c = 0; const float* r = &acc[(size_t)y * (bw + 2)]; for (int x = 0; x < bw; x++) { c += r[x]; float v = std::min(1.f, fabsf(c)); if (v > .002f) out(x + X0, y + Y0, v); } }
}
inline vector<vector<V2>> scaled(const Shape& s, float k) { auto L = s.loops; for (auto& l : L) for (auto& p : l) p = p * k; return L; }
// distance to the edge of a mask, in pixels: positive inside. Exact to a fraction of a pixel
inline vector<float> distance(const vector<float>& a, int w, int h) {
  const float INF = 1e12f; size_t n = a.size(); vector<float> o(n), i(n); for (size_t k = 0; k < n; k++) { float v = a[k]; o[k] = v >= .999f ? 0 : v <= .001f ? INF : powf(std::max(0.f, .5f - v), 2); i[k] = v >= .999f ? INF : v <= .001f ? 0 : powf(std::max(0.f, v - .5f), 2); }
  auto line = [](float* f, int n, int st, vector<float>& d, vector<int>& v, vector<float>& z) { v[0] = 0; z[0] = -1e20f; z[1] = 1e20f; int k = 0; auto F = [&](int q) { return f[(size_t)q * st]; }; for (int q = 1; q < n; q++) { float s; for (;;) { int p = v[k]; s = ((F(q) + (float)q * q) - (F(p) + (float)p * p)) / (2.f * (q - p)); if (s <= z[k] && k > 0) k--; else break; } if (s <= z[k]) { v[k] = q; z[k] = -1e20f; } else { k++; v[k] = q; z[k] = s; } z[k + 1] = 1e20f; } k = 0; for (int q = 0; q < n; q++) { while (z[k + 1] < q) k++; float dx = (float)(q - v[k]); d[q] = dx * dx + F(v[k]); } for (int q = 0; q < n; q++) f[(size_t)q * st] = d[q]; };
  // plain vectors on purpose: thread_local ones crash when threads end in Windows builds with g++
  auto both = [&](vector<float>& g) { rows(w, [&](int x) { vector<float> d(h + 2), z(h + 2); vector<int> v(h + 2); line(&g[x], h, w, d, v, z); }); rows(h, [&](int y) { vector<float> d(w + 2), z(w + 2); vector<int> v(w + 2); line(&g[(size_t)y * w], w, 1, d, v, z); }); };
  both(o); both(i); for (size_t k = 0; k < n; k++) o[k] = sqrtf(std::min(i[k], 1e10f)) - sqrtf(std::min(o[k], 1e10f)); return o;
}
inline void boxBlur(vector<float>& p, int w, int h, int r, int passes = 2) {
  if (r < 1) return; vector<float> t(p.size()); for (int k = 0; k < passes; k++) {
    rows(h, [&](int y) { float s = 0; const float* q = &p[(size_t)y * w]; auto g = [&](int x) { return q[std::min(w - 1, std::max(0, x))]; }; for (int x = -r; x <= r; x++) s += g(x); for (int x = 0; x < w; x++) { t[(size_t)y * w + x] = s / (2 * r + 1); s += g(x + r + 1) - g(x - r); } });
    rows(w, [&](int x) { float s = 0; auto g = [&](int y) { return t[(size_t)std::min(h - 1, std::max(0, y)) * w + x]; }; for (int y = -r; y <= r; y++) s += g(y); for (int y = 0; y < h; y++) { p[(size_t)y * w + x] = s / (2 * r + 1); s += g(y + r + 1) - g(y - r); } }); }
}
// the outline of a mask as closed polygons, in pixels
inline vector<vector<V2>> trace(const vector<float>& a, int w, int h) {
  auto A = [&](int x, int y) { return x < 0 || y < 0 || x >= w || y >= h ? 0.f : a[(size_t)y * w + x]; }; const float T = .5f; std::map<std::pair<int, int>, std::pair<int, int>> next; std::map<std::pair<int, int>, V2> at;
  auto H = [&](int x, int y) { float p = A(x, y), q = A(x + 1, y), f = (T - p) / (q - p); std::pair<int, int> k{2 * x + 1, 2 * y}; at[k] = {x + .5f + f, y + .5f}; return k; }; auto Vv = [&](int x, int y) { float p = A(x, y), q = A(x, y + 1), f = (T - p) / (q - p); std::pair<int, int> k{2 * x, 2 * y + 1}; at[k] = {x + .5f, y + .5f + f}; return k; };
  for (int y = -1; y < h; y++) for (int x = -1; x < w; x++) { int c = (A(x, y) > T) | (A(x + 1, y) > T) << 1 | (A(x + 1, y + 1) > T) << 2 | (A(x, y + 1) > T) << 3; if (c == 0 || c == 15) continue; auto t = [&] { return H(x, y); }; auto b = [&] { return H(x, y + 1); }; auto l = [&] { return Vv(x, y); }; auto r = [&] { return Vv(x + 1, y); };
    switch (c) { case 1: next[l()] = t(); break; case 2: next[t()] = r(); break; case 3: next[l()] = r(); break; case 4: next[r()] = b(); break; case 5: next[l()] = t(); next[r()] = b(); break; case 6: next[t()] = b(); break; case 7: next[l()] = b(); break; case 8: next[b()] = l(); break; case 9: next[b()] = t(); break; case 10: next[t()] = r(); next[b()] = l(); break; case 11: next[b()] = r(); break; case 12: next[r()] = l(); break; case 13: next[r()] = t(); break; case 14: next[t()] = l(); break; } }
  vector<vector<V2>> out; while (!next.empty()) { auto s = next.begin()->first, k = s; vector<V2> l; for (;;) { auto i = next.find(k); if (i == next.end()) break; l.push_back(at[k]); k = i->second; next.erase(i); if (k == s) break; } if (l.size() > 5) out.push_back(l); } return out;
}
// fewer corners, as scissors make: every point of the old outline stays within tol of the new one
inline vector<V2> fewer(const vector<V2>& p, float tol) {
  int n = (int)p.size(); if (n < 8) return p; int a = 0, b = 0; float best = -1; for (int i = 1; i < n; i++) { float d = len(p[i] - p[0]); if (d > best) { best = d; b = i; } } vector<char> keep(n, 0); keep[a] = keep[b] = 1;
  std::function<void(int, int)> go = [&](int i, int j) { if (j - i < 2) return; V2 A = p[i], B = p[j % n], e = B - A; float L = std::max(1e-6f, dot(e, e)), m = 0; int k = -1; for (int q = i + 1; q < j; q++) { V2 w = p[q % n] - A; float h = clamp(dot(w, e) / L), d = len(w - e * h); if (d > m) { m = d; k = q; } } if (m > tol && k > 0) { keep[k % n] = 1; go(i, k); go(k, j); } }; go(a, b); go(b, n);
  vector<V2> o; for (int i = 0; i < n; i++) if (keep[i]) o.push_back(p[i]); return o;
}
inline float area(const vector<V2>& p) { float s = 0; for (size_t i = 0; i < p.size(); i++) { V2 a = p[i], b = p[(i + 1) % p.size()]; s += a.x * b.y - b.x * a.y; } return .5f * s; }
}  // namespace detail

// Pixels per page unit for everything made from now on. 1.6 is right for wide shots; set 3 before you make the papers of a close-up
inline float& resolution() { static float r = 1.6f; return r; }

struct Words { string text; float x0, y0, x1, y1, size; };  // where readable text lies on a picture, for `film check`

struct Pic {
  int w = 0, h = 0; float res = 1.6f;   // pixels, and pixels per page unit
  vector<Ink> c; vector<float> a;       // colour, and 1 = belongs to the subject, 0 = background to be cut away
  vector<float> spot, z, bump;          // red parts of a 3D subject, its distance, relief of the paper in page units (may be empty)
  vector<Words> words; float gloss = .035f, clear = 0;   // shine of the surface, how much you see through it (tape, cellophane)
  int seed = 1;

  Pic() {}
  Pic(float W, float H, Ink bg = look().paper, float r = resolution()) : w(std::max(2, (int)(W * r + .5f))), h(std::max(2, (int)(H * r + .5f))), res(r), c((size_t)w * h, bg), a((size_t)w * h, 1) {}
  float W() const { return w / res; }
  float H() const { return h / res; }

  // ---- where pictures come from ------------------------------------------------------------------------------------
  // A photo or drawing (jpg, png), shown `width` page units wide. A see-through png keeps its cut-out shape
  static Pic image(const string& path, float width, float r = resolution()) {
    int W, H, n; unsigned char* d = stbi_load(path.c_str(), &W, &H, &n, 4); if (!d) { fprintf(stderr, "Picture not found or not readable: %s\n", path.c_str()); exit(2); }
    Pic p(width, width * H / W, Ink{}, r); const float k = (float)W / p.w; const int f = std::max(1, (int)k);
    auto px = [&](int x, int y, float* o) { const unsigned char* q = d + ((size_t)std::min(H - 1, std::max(0, y)) * W + std::min(W - 1, std::max(0, x))) * 4; for (int i = 0; i < 4; i++) o[i] = q[i] / 255.f; };
    rows(p.h, [&](int y) { for (int x = 0; x < p.w; x++) { float s[4] = {0, 0, 0, 0}, X = (x + .5f) * k - .5f, Y = (y + .5f) * k - .5f;
      if (f > 1) { for (int j = 0; j < f; j++) for (int i = 0; i < f; i++) { float o[4]; px((int)(x * k) + i, (int)(y * k) + j, o); for (int q = 0; q < 4; q++) s[q] += o[q] / (f * f); } }
      else { int x0 = (int)floorf(X), y0 = (int)floorf(Y); float u = X - x0, v = Y - y0; auto cub = [](float t, int i) { float x = fabsf(i - t); return x < 1 ? (1.5f * x - 2.5f) * x * x + 1 : x < 2 ? ((-.5f * x + 2.5f) * x - 4) * x + 2 : 0.f; }; for (int j = -1; j <= 2; j++) for (int i = -1; i <= 2; i++) { float o[4], g = cub(u, i) * cub(v, j); px(x0 + i, y0 + j, o); for (int q = 0; q < 4; q++) s[q] += o[q] * g; } }
      size_t q = (size_t)y * p.w + x; p.c[q] = {clamp(s[0]), clamp(s[1]), clamp(s[2])}; p.a[q] = clamp(s[3]); } });
    stbi_image_free(d); return p;
  }
  // A 3D subject from solid forms, parts or models, photographed in grey. floorShadow keeps the shadow under it
  static Pic solid(const Scene& S, const Cam& cam, const Light& L, float W, float H, float r = resolution(), bool floorShadow = false) {
    Render o; o.x = 0; o.y = 0; o.w = W; o.h = H; o.detail = std::min(1.25f, r) / quality(); Tone t = render(S, cam, L, o); Pic p(W, H, Ink{1, 1, 1}, r); p.spot.assign(p.c.size(), 0); p.z.assign(p.c.size(), 0); const float kx = (float)t.w / p.w, ky = (float)t.h / p.h;
    vector<float> there = t.a; for (size_t i = 0; i < there.size(); i++) if (!floorShadow && t.z[i] > 9e7f) there[i] = 0; vector<float> zz = t.z; for (size_t i = 0; i < zz.size(); i++) if (zz[i] > 1e7f) zz[i] = 0;
    rows(p.h, [&](int y) { for (int x = 0; x < p.w; x++) { size_t q = (size_t)y * p.w + x; float X = (x + .5f) * kx, Y = (y + .5f) * ky, g = 1 - clamp(sample(t.k, t.w, t.h, X, Y)); p.c[q] = {g, g, g}; p.a[q] = sample(there, t.w, t.h, X, Y); p.spot[q] = sample(t.s, t.w, t.h, X, Y); p.z[q] = zz[(size_t)std::min(t.h - 1, (int)Y) * t.w + std::min(t.w - 1, (int)X)]; } });
    return p;
  }
  // From a formula: fn(x, y) in page units gives the colour
  static Pic make(float W, float H, std::function<Ink(float, float)> fn, float r = resolution()) { Pic p(W, H, Ink{}, r); rows(p.h, [&](int y) { for (int x = 0; x < p.w; x++) p.c[(size_t)y * p.w + x] = fn((x + .5f) / r, (y + .5f) / r); }); return p; }

  // ---- change it ---------------------------------------------------------------------------------------------------
  Pic& each(std::function<Ink(float, float, Ink)> fn) { rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; c[q] = fn((x + .5f) / res, (y + .5f) / res, c[q]); } }); return *this; }
  Pic& crop(float x, float y, float W1, float H1) { Pic p(W1, H1, Ink{}, res); p.gloss = gloss; p.seed = seed; int X = (int)(x * res), Y = (int)(y * res); auto grab = [&](const vector<float>& s, vector<float>& d, float out) { if (s.empty()) return; d.assign(p.c.size(), out); for (int j = 0; j < p.h; j++) for (int i = 0; i < p.w; i++) if (X + i >= 0 && Y + j >= 0 && X + i < w && Y + j < h) d[(size_t)j * p.w + i] = s[(size_t)(Y + j) * w + X + i]; }; for (int j = 0; j < p.h; j++) for (int i = 0; i < p.w; i++) if (X + i >= 0 && Y + j >= 0 && X + i < w && Y + j < h) p.c[(size_t)j * p.w + i] = c[(size_t)(Y + j) * w + X + i]; grab(a, p.a, 0); grab(spot, p.spot, 0); grab(z, p.z, 0); grab(bump, p.bump, 0); *this = p; return *this; }
  Pic& mirror() { auto m = [&](auto& v) { if (!v.empty()) for (int y = 0; y < h; y++) std::reverse(v.begin() + (size_t)y * w, v.begin() + (size_t)(y + 1) * w); }; m(c); m(a); m(spot); m(z); m(bump); return *this; }
  // black and white with real blacks: finds the darkest and the lightest place itself. curve below 1 = lighter middle
  Pic& contrast(float curve = 1, float drop = .02f) { vector<float> q; for (size_t i = 0; i < c.size(); i += 11) if (a[i] > .5f) q.push_back(grey(c[i])); if (q.size() < 9) return *this; std::sort(q.begin(), q.end()); float lo = q[(size_t)(drop * q.size())], hi = q[(size_t)((1 - drop) * (q.size() - 1))]; for (auto& p : c) { float g = grey(p), n = powf(clamp((g - lo) / std::max(.02f, hi - lo)), curve), k = g > .002f ? n / g : 0; p = g > .002f ? Ink{clamp(p.r * k), clamp(p.g * k), clamp(p.b * k)} : Ink{n, n, n}; } return *this; }
  Pic& sharpen(float amount = .8f, float r = 6) { vector<float> g(c.size()), b; for (size_t i = 0; i < c.size(); i++) g[i] = grey(c[i]); b = g; detail::boxBlur(b, w, h, std::max(1, (int)(r * res * .5f))); for (size_t i = 0; i < c.size(); i++) { float d = amount * (g[i] - b[i]); c[i] = {clamp(c[i].r + d), clamp(c[i].g + d), clamp(c[i].b + d)}; } return *this; }
  // fills the place around the subject, for a rectangular photo: fn(x, y) is a grey 0..1
  Pic& backdrop(std::function<float(float, float)> fn) { rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; float g = fn((x + .5f) / res, (y + .5f) / res); c[q] = mix(Ink{g, g, g}, c[q], a[q]); a[q] = 1; } }); return *this; }

  // ---- print it: the picture becomes ink on old paper ------------------------------------------------------------------
  // Newspaper photo of about 1920: coarse dots, strong contrast, yellow paper. pitch 4 fine, 6 normal, 10 loud
  Pic& press(float pitch = 5.5f, float curve = 1, Ink paper = look().news, Ink ink = look().ink, float angle = 45) {
    vector<float> k = tones(curve, pitch); const float ca = cosf(angle * DEG) / pitch, sa = sinf(angle * DEG) / pitch, px = 1 / (pitch * res); const Ink red = look().red;
    rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; float X = (x + .5f) / res, Y = (y + .5f) / res, d = k[q] <= .025f ? 0 : k[q] >= .985f ? 1 : dotAt(Dot::Round, X * ca + Y * sa, Y * ca - X * sa, k[q], px * 1.25f); put(q, X, Y, d, paper, ink, red); } }); z.clear(); return *this;
  }
  // Wood or steel engraving: lines that swell in the dark and follow the form, crossed in the deepest shadow
  Pic& engrave(float pitch = 5, float angle = 24, float follow = 1, Ink paper = look().paper, Ink ink = look().ink) {
    vector<float> k = tones(1, pitch), g = k; if (!z.empty()) { float lo = 1e9f, hi = -1e9f; for (size_t i = 0; i < z.size(); i++) if (a[i] > .5f && z[i] > 0) { lo = std::min(lo, z[i]); hi = std::max(hi, z[i]); } for (size_t i = 0; i < z.size(); i++) g[i] = z[i] > 0 ? 2.2f * (z[i] - lo) / std::max(1e-4f, hi - lo) : 1.1f; } detail::boxBlur(g, w, h, (int)(pitch * res * 1.6f));
    const float ca = cosf(angle * DEG) / pitch, sa = sinf(angle * DEG) / pitch, cb = cosf((angle + 62) * DEG) / (pitch * 1.05f), sb = sinf((angle + 62) * DEG) / (pitch * 1.05f), px = 1 / (pitch * res); const Ink red = look().red;
    rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; float X = (x + .5f) / res, Y = (y + .5f) / res, wob = .16f * (noise(X * .02f, Y * .02f, 5) - .5f), v = Y * ca - X * sa + g[q] * follow * 6 + wob, v2 = Y * cb - X * sb + g[q] * follow * 4;
      float K = k[q], d = 0; if (K > .05f) { float b = K < .22f ? smooth(.42f, .5f, fabsf(fmodf(fabsf(X * ca + Y * sa) * .55f + floorf(v + .5f) * .37f, 1.f) - .5f) + (K - .05f) * 1.6f) : 1; d = dotAt(Dot::Line, 0, v, std::min(.80f, .07f + K * .86f) * (K < .22f ? .8f : 1), px * 1.3f) * b; } if (K > .52f) d = std::max(d, dotAt(Dot::Line, 0, v2, clamp((K - .52f) * 1.25f), px * 1.3f)); if (K > .955f) d = std::max(d, smooth(.955f, .985f, K)); put(q, X, Y, d, paper, ink, red); } }); z.clear(); return *this;
  }
  // A real photographic print: smooth, brown, a little shiny. For family pictures, evidence, the calm part of a page
  Pic& gelatin(Ink dark = hex("#241C17"), Ink light = hex("#E6D8BC"), float curve = 1) { vector<float> k = tones(curve, 3); const Ink red = look().red; rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; float X = (x + .5f) / res, Y = (y + .5f) / res, n = .03f * (noise(X * 1.1f, Y * 1.1f, seed) - .5f); Ink o = mix(light, dark, clamp(k[q] + n)); if (!spot.empty() && spot[q] > .5f) o = mix(o, red * mix(1.f, .35f, k[q]), .85f); c[q] = o; } }); gloss = .28f; z.clear(); return *this; }
  // Colour plate from an old book: keeps the colours, prints them slightly out of register with a fine grain
  Pic& litho(float fade = .25f, float slip = 1.2f, Ink paper = look().paper) { vector<Ink> o = c; int s = (int)(slip * res); rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; auto g = [&](int i, int j) { return o[(size_t)std::min(h - 1, std::max(0, y + j)) * w + std::min(w - 1, std::max(0, x + i))]; }; float X = (x + .5f) / res, Y = (y + .5f) / res; Ink v{g(s, 0).r, o[q].g, g(-s / 2, s).b}; float u = X * .29f + Y * .13f, t = Y * .29f - X * .13f, L = grey(v), th = .25f * (2 + cosf(TAU * u) + cosf(TAU * t)); float d = .10f * (th - .5f) * smooth(.05f, .3f, L) * smooth(.98f, .7f, L); v = {clamp(v.r + d), clamp(v.g + d), clamp(v.b + d)}; v = mix(v, Ink{L, L, L}, fade); float n = 1 - .10f * noise(X * .8f, Y * .8f, seed + 3); c[q] = {paper.r * (1 - (1 - v.r) * n), paper.g * (1 - (1 - v.g) * n), paper.b * (1 - (1 - v.b) * n)}; } }); return *this; }
  // One colour printed over everything: a red photo, a blue map
  Pic& tint(Ink k, float amount = 1) { for (auto& p : c) p = mix(p, p * k, amount); return *this; }
  // Water colour by hand inside a shape: uneven, a bit over the edge
  Pic& wash(const Shape& s, Ink k, float amount = .8f) { vector<float> m(c.size(), 0); detail::coverage(detail::scaled(s, res), w, h, [&](int x, int y, float v) { m[(size_t)y * w + x] = v; }); detail::boxBlur(m, w, h, std::max(1, (int)(1.2f * res))); rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; if (m[q] < .01f) continue; float X = (x + .5f) / res, Y = (y + .5f) / res, n = .62f + .55f * noise(X * .03f, Y * .03f, seed + 60) + .3f * smooth(.9f, .4f, m[q]) * smooth(.05f, .4f, m[q]); c[q] = mix(c[q], c[q] * k, clamp(m[q] * n * amount)); } }); return *this; }

  // ---- draw on it ----------------------------------------------------------------------------------------------------
  // flat printing ink with the small faults of old printing. wear 0 = perfect, 1 = tired wood type
  Pic& fill(const Shape& s, Ink k, float amount = 1, float wear = .4f) { const int sd = seed; detail::coverage(detail::scaled(s, res), w, h, [&](int x, int y, float v) { size_t q = (size_t)y * w + x; float X = (x + .5f) / res, Y = (y + .5f) / res; c[q] = mix(c[q], k, v * amount * worn(X, Y, wear, sd)); }); return *this; }
  Pic& line(const vector<V2>& p, float width, Ink k = look().ink, float wear = .3f) { return fill(shape::line(p, width), k, 1, wear); }
  Text text(const string& f, const string& s, float x, float y, const TextStyle& st, Ink k = look().ink, float wear = .5f) { Text t = layout(face(f), s, x, y, st); fill(t.all(), k, 1, wear); words.push_back({s, t.x0, t.y0, t.x1, t.y1, st.size}); return t; }
  // another picture glued flat on this one: middle at x, y
  Pic& paste(const Pic& o, float x, float y, float scale = 1, float turn = 0) { float cs = cosf(-turn * DEG) / scale, sn = sinf(-turn * DEG) / scale; float R = .5f * scale * hypotf(o.W(), o.H()); int y0 = std::max(0, (int)((y - R) * res)), y1 = std::min(h, (int)((y + R) * res) + 1), x0 = std::max(0, (int)((x - R) * res)), x1 = std::min(w, (int)((x + R) * res) + 1); rows(std::max(0, y1 - y0), [&](int j) { int Y = y0 + j; for (int X = x0; X < x1; X++) { float dx = (X + .5f) / res - x, dy = (Y + .5f) / res - y, u = (cs * dx - sn * dy + o.W() / 2) * o.res, v = (sn * dx + cs * dy + o.H() / 2) * o.res; if (u < 0 || v < 0 || u >= o.w || v >= o.h) continue; int iu = (int)u, iv = (int)v; size_t p = (size_t)iv * o.w + iu, q = (size_t)Y * w + X; c[q] = mix(c[q], o.c[p], o.a[p]); a[q] = std::max(a[q], o.a[p]); } }); return *this; }

  // ---- time: yellow edges, brown spots, folds ---------------------------------------------------------------------------
  Pic& old(float age = .5f) {
    const int sd = seed; const float WW = W(), HH = H(); struct Spot { float x, y, r, k; }; vector<Spot> sp; const int n = (int)(age * WW * HH / 21000); for (int i = 0; i < n; i++) { float gx = rnd(i, sd, 1), gy = rnd(i, sd, 2), q = rnd(i, sd, 3); if (noise(gx * WW * .004f, gy * HH * .004f, sd + 9) < .46f) continue; sp.push_back({gx * WW, gy * HH, 1.2f + 7 * q * q * q * q, .25f + .6f * rnd(i, sd, 4)}); }
    rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; float X = (x + .5f) / res, Y = (y + .5f) / res, u = X * .83f + Y * .55f, v = Y * .83f - X * .55f; float e = std::min(std::min(X, WW - X), std::min(Y, HH - Y)) + 46 * (noise(u * .012f, v * .012f, sd + 11) - .5f) + 16 * (noise(X * .04f, Y * .04f, sd + 10) - .5f), rim = expf(-std::max(0.f, e) / 42); float big = .65f * noise(u * .0055f, v * .0055f, sd + 12) + .35f * noise(X * .016f, Y * .016f, sd + 13); float y1 = age * (.36f * rim + .30f * (big - .30f)); float fox = 0; for (auto& s : sp) { float dy = Y - s.y; if (fabsf(dy) > s.r * 2.2f) continue; float d = hypotf(X - s.x, dy) / s.r; if (d < 2.2f) fox += s.k * expf(-d * d * 1.3f); }
      Ink p = c[q] * Ink{1 - .20f * y1, 1 - .40f * y1, 1 - .76f * y1}; p = mix(p, p * Ink{.78f, .60f, .42f}, clamp(fox * .75f * age)); c[q] = {clamp(p.r), clamp(p.g), clamp(p.b)}; } }); return *this; }
  // folded once: a line where the ink has cracked and the paper stands up a little
  Pic& fold(float x0, float y0, float x1, float y1, float depth = 1) { if (bump.empty()) bump.assign(c.size(), 0); V2 A{x0, y0}, d = V2{x1, y1} - A; float L = std::max(1e-4f, len(d)); d = d * (1 / L); const int sd = seed; rows(h, [&](int y) { for (int x = 0; x < w; x++) { V2 p = V2{(x + .5f) / res, (y + .5f) / res} - A; float s = dot(p, d); if (s < 0 || s > L) continue; float n = p.x * -d.y + p.y * d.x + 2.2f * (noise(s * .03f, 1, sd + 31) - .5f), g = fabsf(n); if (g > 40) continue; size_t q = (size_t)y * w + x; bump[q] += depth * (1.5f * expf(-g / 9) + .4f * expf(-g / 1.2f)); float crack = smooth(1.5f, .3f, g + 1.6f * noise(s * .5f, n * .7f, sd + 32) - .5f) * .75f * depth; c[q] = mix(c[q], look().white, clamp(crack)); } }); return *this; }
  // crumpled and smoothed again: many small facets
  Pic& crumple(float amount = 1, float size = 120) { if (bump.empty()) bump.assign(c.size(), 0); const int sd = seed; rows(h, [&](int y) { for (int x = 0; x < w; x++) { float X = (x + .5f) / res / size, Y = (y + .5f) / res / size, s = 0, k = 1, line = 0; for (int o = 0; o < 3; o++) { int I = (int)floorf(X * k), J = (int)floorf(Y * k); float d1 = 9, d2 = 9, id = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { float px = I + i + rnd(I + i, J + j, sd + o * 7), py = J + j + rnd(I + i, J + j, sd + o * 7 + 1), d = hypotf(X * k - px, Y * k - py); if (d < d1) { d2 = d1; d1 = d; id = rnd(I + i, J + j, sd + 3 + o); } else if (d < d2) d2 = d; } s += (d2 - d1) * size * .05f / k * (id > .5f ? 1 : -.7f); line = std::max(line, smooth(.05f, .0f, d2 - d1) * (o < 2 ? .5f : .25f)); k *= 2.1f; } size_t q = (size_t)y * w + x; bump[q] += amount * s; c[q] = mix(c[q], look().white, amount * line * .5f * noise(X * 14, Y * 14, sd)); } }); return *this; }

  // ---- cut the subject out of its background ----------------------------------------------------------------------------
  // Clears everything that looks like the border of the picture and touches it. tol .05 careful, .2 brave
  Pic& flood(float tol = .10f) { vector<int> st; vector<char> seen(c.size(), 0); vector<float> g(c.size() * 3); blurred(g, 1.2f); auto far = [&](size_t p, size_t q) { return fabsf(g[p * 3] - g[q * 3]) + fabsf(g[p * 3 + 1] - g[q * 3 + 1]) + fabsf(g[p * 3 + 2] - g[q * 3 + 2]); }; float m[3] = {0, 0, 0}; int n = 0; for (int x = 0; x < w; x += 3) for (int y : {0, h - 1}) { for (int k = 0; k < 3; k++) m[k] += g[((size_t)y * w + x) * 3 + k]; n++; } for (int y = 0; y < h; y += 3) for (int x : {0, w - 1}) { for (int k = 0; k < 3; k++) m[k] += g[((size_t)y * w + x) * 3 + k]; n++; } for (float& v : m) v /= n;
    auto ok = [&](size_t q) { return fabsf(g[q * 3] - m[0]) + fabsf(g[q * 3 + 1] - m[1]) + fabsf(g[q * 3 + 2] - m[2]) < tol * 7; }; auto push = [&](int x, int y) { size_t q = (size_t)y * w + x; if (!seen[q] && ok(q)) { seen[q] = 1; st.push_back((int)q); } }; for (int x = 0; x < w; x++) { push(x, 0); push(x, h - 1); } for (int y = 0; y < h; y++) { push(0, y); push(w - 1, y); }
    while (!st.empty()) { int q = st.back(); st.pop_back(); int x = q % w, y = q / w; const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1}; for (int k = 0; k < 4; k++) { int X = x + dx[k], Y = y + dy[k]; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; size_t p = (size_t)Y * w + X; if (!seen[p] && far(p, q) < tol && ok(p)) { seen[p] = 1; st.push_back((int)p); } } } for (size_t i = 0; i < c.size(); i++) if (seen[i]) a[i] = 0; return clean(); }
  // Clears one colour everywhere (sky, blue wall, white page)
  Pic& key(Ink k, float tol = .12f) { vector<float> g(c.size() * 3); blurred(g, 1); for (size_t i = 0; i < c.size(); i++) { float d = (fabsf(g[i * 3] - k.r) + fabsf(g[i * 3 + 1] - k.g) + fabsf(g[i * 3 + 2] - k.b)) / 3; a[i] = std::min(a[i], smooth(tol * .8f, tol * 1.2f, d)); } return clean(); }
  // Scissors: only what lies inside this outline stays (page units of the picture, see `film grid`)
  Pic& keep(const Shape& s) { vector<float> m(c.size(), 0); detail::coverage(detail::scaled(s, res), w, h, [&](int x, int y, float v) { m[(size_t)y * w + x] = v; }); for (size_t i = 0; i < a.size(); i++) a[i] = std::min(a[i], m[i]); return *this; }
  Pic& drop(const Shape& s) { detail::coverage(detail::scaled(s, res), w, h, [&](int x, int y, float v) { size_t q = (size_t)y * w + x; a[q] = std::min(a[q], 1 - v); }); return *this; }
  // A rough line around the subject; inside a band on both sides of it the program looks for the real edge
  Pic& lasso(const vector<V2>& pts, float band = 26) {
    vector<float> m(c.size(), 0); detail::coverage(detail::scaled(shape::poly(pts), res), w, h, [&](int x, int y, float v) { m[(size_t)y * w + x] = v; }); vector<float> d = detail::distance(m, w, h), g(c.size() * 3); blurred(g, 1.2f); const float B = band * res; vector<float> in(c.size(), 1e9f), out(c.size(), 1e9f); for (size_t i = 0; i < c.size(); i++) { if (d[i] > B) in[i] = 0; if (d[i] < -B) out[i] = 0; }
    auto relax = [&](vector<float>& D) { auto cost = [&](size_t p, size_t q, float s) { float e = fabsf(g[p * 3] - g[q * 3]) + fabsf(g[p * 3 + 1] - g[q * 3 + 1]) + fabsf(g[p * 3 + 2] - g[q * 3 + 2]); return s * (.02f + e * 6); }; for (int it = 0; it < 3; it++) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; if (D[q] == 0) continue; if (x) D[q] = std::min(D[q], D[q - 1] + cost(q, q - 1, 1)); if (y) D[q] = std::min(D[q], D[q - w] + cost(q, q - w, 1)); if (x && y) D[q] = std::min(D[q], D[q - w - 1] + cost(q, q - w - 1, 1.41f)); if (x + 1 < w && y) D[q] = std::min(D[q], D[q - w + 1] + cost(q, q - w + 1, 1.41f)); } for (int y = h - 1; y >= 0; y--) for (int x = w - 1; x >= 0; x--) { size_t q = (size_t)y * w + x; if (D[q] == 0) continue; if (x + 1 < w) D[q] = std::min(D[q], D[q + 1] + cost(q, q + 1, 1)); if (y + 1 < h) D[q] = std::min(D[q], D[q + w] + cost(q, q + w, 1)); if (x + 1 < w && y + 1 < h) D[q] = std::min(D[q], D[q + w + 1] + cost(q, q + w + 1, 1.41f)); if (x && y + 1 < h) D[q] = std::min(D[q], D[q + w - 1] + cost(q, q + w - 1, 1.41f)); } } };
    relax(in); relax(out); for (size_t i = 0; i < a.size(); i++) a[i] = std::min(a[i], d[i] > B ? 1.f : d[i] < -B ? 0.f : in[i] < out[i] ? 1.f : 0.f); return clean();
  }
  // Tidies the mask: only the biggest piece stays, holes smaller than `holes` (page units across) are closed, the edge gets smooth
  Pic& clean(float soft = 1.4f, float holes = 60, bool biggestOnly = true) { vector<int> id(a.size(), -1); auto islands = [&](bool inside, std::function<void(vector<int>&, bool border)> f) { std::fill(id.begin(), id.end(), -1); vector<int> st, all; for (size_t s = 0; s < a.size(); s++) { if (id[s] >= 0 || (a[s] > .5f) != inside) continue; all.clear(); st.push_back((int)s); id[s] = 1; bool bd = false; while (!st.empty()) { int q = st.back(); st.pop_back(); all.push_back(q); int x = q % w, y = q / w; if (!x || !y || x == w - 1 || y == h - 1) bd = true; const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1}; for (int k = 0; k < 4; k++) { int X = x + dx[k], Y = y + dy[k]; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; size_t p = (size_t)Y * w + X; if (id[p] < 0 && (a[p] > .5f) == inside) { id[p] = 1; st.push_back((int)p); } } } f(all, bd); } };
    if (biggestOnly) { size_t best = 0; islands(true, [&](vector<int>& q, bool) { best = std::max(best, q.size()); }); bool one = false; islands(true, [&](vector<int>& q, bool) { if (q.size() == best && !one) { one = true; return; } for (int i : q) a[i] = 0; }); } const float lim = holes * holes * res * res * .785f; islands(false, [&](vector<int>& q, bool bd) { if (!bd && q.size() < lim) for (int i : q) a[i] = 1; });
    if (soft > 0) { detail::boxBlur(a, w, h, std::max(1, (int)(soft * res)), 2); for (auto& v : a) v = smooth(.30f, .70f, v); } return *this; }
  // the outline of the subject as a Shape, with fewer corners the bigger tol is
  Shape outline(float border = 0, float tol = 2) const { vector<float> d = detail::distance(a, w, h), m(a.size()); for (size_t i = 0; i < d.size(); i++) m[i] = clamp(.5f + d[i] + border * res); Shape s; for (auto& l : detail::trace(m, w, h)) { if (fabsf(detail::area(l)) < 60 * res * res) continue; auto q = detail::fewer(l, tol * res); for (auto& p : q) p = p * (1 / res); if (q.size() > 2) s.loops.push_back(q); } return s; }

  // the small faults of ink on rough paper, 0..1
  static float worn(float X, float Y, float wear, int sd) { if (wear <= 0) return 1; float n = noise(X * .75f, Y * .75f, sd + 41), m = noise(X * .08f, Y * .08f, sd + 42), f = noise(X * 1.7f, Y * 1.7f, sd + 43); return clamp(1 - wear * (.16f * n + .10f * m) - smooth(1.18f - .30f * wear, 1.34f - .30f * wear, n + .55f * f * m) * .9f); }

 private:
  void blurred(vector<float>& g, float r) const { vector<float> t(c.size()); for (int k = 0; k < 3; k++) { for (size_t i = 0; i < c.size(); i++) t[i] = k == 0 ? c[i].r : k == 1 ? c[i].g : c[i].b; detail::boxBlur(t, w, h, std::max(1, (int)(r * res * .6f)), 1); for (size_t i = 0; i < c.size(); i++) g[i * 3 + k] = t[i]; } }
  // amount of ink, a bit soft and with stronger edges so that small shapes survive the dots
  vector<float> tones(float curve, float pitch) const { vector<float> k(c.size()), b, m; for (size_t i = 0; i < c.size(); i++) k[i] = 1 - powf(grey(c[i]), curve); 
    b.resize(k.size()); m = a; for (size_t i = 0; i < k.size(); i++) b[i] = k[i] * a[i]; int r = std::max(1, (int)(pitch * res * 1.1f)); detail::boxBlur(b, w, h, r); detail::boxBlur(m, w, h, r); for (size_t i = 0; i < k.size(); i++) { float bg = m[i] > .02f ? b[i] / m[i] : k[i]; k[i] = clamp(k[i] + .55f * (k[i] - bg) * smooth(.3f, .7f, m[i])); if (a[i] < .5f) k[i] = 0; } return k; }
  void put(size_t q, float X, float Y, float d, Ink paper, Ink ink, Ink red) { Ink p = paper; if (!spot.empty() && spot[q] > .35f) p = mix(p, red * p * 1.12f, smooth(.35f, .6f, spot[q]) * (.92f - .16f * noise(X * .5f, Y * .5f, seed + 9))); c[q] = mix(p, ink, d * (1 - .13f * noise(X * .7f, Y * .7f, seed + 1) - .06f * noise(X * .05f, Y * .05f, seed + 2))); }
};
}  // namespace ht
