// sheet.hpp - a picture cut or torn out: real paper with thickness, white torn fibres, wrinkles and a back side.
#pragma once
#include "pic.hpp"
namespace ht {

// Knife     clean and exact
// Scissors  short straight cuts with small corners, as hands do it
// Torn      white fibres along the edge, a little wild
// Ripped    torn in a hurry: broad white core on one side, deep bites
enum class Edge { Knife, Scissors, Torn, Ripped };

struct Cut {
  Edge edge = Edge::Scissors;
  float border = 7;          // white paper left around the subject, page units (only when a subject was cut out of its background)
  float rough = 1;           // 0 calm .. 2 wild
  float thick = .5f;         // thickness of the paper: .4 newspaper, .8 photo, 3 cardboard
  float wrinkle = 1;         // glue wrinkles, 0 flat .. 3 badly glued
  float life = 1;            // how much edges and corners stand up from the table by themselves
  int seed = 1;
  float tearFrom = 200;      // Ripped: the direction (degrees) in which the white side looks
  Cut(Edge e = Edge::Scissors, float border_ = 7, int seed_ = 1) : edge(e), border(border_), seed(seed_) {}
  Cut& stiff(float t = 3) { thick = t; wrinkle = 0; life = .15f; return *this; }   // cardboard, wheels, levers
  Cut& wild(float r) { rough = r; return *this; }
  Cut& loose(float l) { life = l; return *this; }
  Cut& flat() { wrinkle = 0; life = 0; return *this; }
  Cut& paper(float t, float w = 1) { thick = t; wrinkle = w; return *this; }
};

struct Sheet {
  struct Level { int w = 0, h = 0; vector<unsigned char> c; vector<short> n; };  // colour + coverage, slope of the surface
  struct Data { vector<Level> mip; float W = 0, H = 0, res = 1; float gloss = .06f, clear = 0, thick = .5f, life = 1; Ink back; int seed = 1; bool lit = true; vector<Words> words; float inside = 1; vector<unsigned char> coarse; int cw = 0, ch = 0; };
  std::shared_ptr<Data> d;
  float W() const { return d ? d->W - 2 * d->inside : 0; }   // size of the picture, without the loose fibres around it
  float H() const { return d ? d->H - 2 * d->inside : 0; }
  Sheet copy() const { Sheet s; s.d = std::make_shared<Data>(*d); return s; }
  Sheet& back(Ink k) { d->back = k; return *this; }      // colour of the back side
  Sheet& gloss(float g) { d->gloss = g; return *this; }
};

namespace detail {
struct Lut { float lin[256]; unsigned char enc[4097]; Lut() { for (int i = 0; i < 256; i++) { float s = i / 255.f; lin[i] = s <= .04045f ? s / 12.92f : powf((s + .055f) / 1.055f, 2.4f); } for (int i = 0; i <= 4096; i++) { float l = i / 4096.f, s = l <= .0031308f ? l * 12.92f : 1.055f * powf(l, 1 / 2.4f) - .055f; enc[i] = (unsigned char)clamp(s * 255 + .5f, 0, 255); } } };
inline const Lut& lut() { static const Lut l; return l; }
inline float toLin(float s) { return s <= .04045f ? s / 12.92f : powf((s + .055f) / 1.055f, 2.4f); }
}  // namespace detail

// Cuts a picture. The outline comes from the subject itself (after flood, lasso, keep, solid ...) or from a shape in the units of the picture.
inline Sheet cut(const Pic& p, const Cut& k = {}, const Shape* form = nullptr) {
  using namespace detail; const int w = p.w, h = p.h; const float res = p.res; const size_t n = (size_t)w * h; const int sd = k.seed * 97 + 5; bool all = true; for (size_t i = 0; i < n && all; i++) all = p.a[i] > .5f;
  // 1. outline -> distance to the edge, in page units. A picture without a cut-out uses its own rectangle
  const int pad = (int)ceilf((form || all ? 8.f + 14 * k.rough * (k.edge >= Edge::Torn) : k.border + 8 + 14 * k.rough * (k.edge >= Edge::Torn)) * res); const int Wp = w + 2 * pad, Hp = h + 2 * pad; vector<float> m((size_t)Wp * Hp, 0), subj;
  Shape S; if (form) S = *form; else if (all) S = shape::rect(0, 0, w / res, h / res);
  if (!S.loops.empty()) { if (k.edge == Edge::Scissors) S = shape::cut(S, 2.2f * k.rough, sd); auto L = S.loops; for (auto& l : L) for (auto& q : l) q = q * res + V2{(float)pad, (float)pad}; coverage(L, Wp, Hp, [&](int x, int y, float v) { m[(size_t)y * Wp + x] = v; }); }
  else { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) m[(size_t)(y + pad) * Wp + x + pad] = p.a[(size_t)y * w + x]; subj = distance(m, Wp, Hp); float b = k.border * res; if (k.edge == Edge::Scissors) b += 2.5f * res * k.rough; for (size_t i = 0; i < m.size(); i++) m[i] = clamp(.5f + subj[i] + b);
    if (k.edge == Edge::Scissors || k.edge == Edge::Knife) { float tol = (k.edge == Edge::Knife ? .5f : 2.6f * k.rough) * res; vector<vector<V2>> L; for (auto& l : trace(m, Wp, Hp)) { if (fabsf(area(l)) < 40 * res * res) continue; auto q = fewer(l, tol); if (q.size() > 2) L.push_back(q); } std::fill(m.begin(), m.end(), 0.f); coverage(L, Wp, Hp, [&](int x, int y, float v) { m[(size_t)y * Wp + x] = v; }); } }
  vector<float> d = distance(m, Wp, Hp); for (auto& v : d) v /= res; const bool torn = k.edge == Edge::Torn || k.edge == Edge::Ripped, rip = k.edge == Edge::Ripped; const V2 tf{cosf(k.tearFrom * DEG), sinf(k.tearFrom * DEG)};
  // 2. wrinkles: a few soft ridges where the glue was wet
  struct Ridge { V2 a, b; float amp, wid; }; vector<Ridge> R; const float area1 = (w / res) * (h / res); const int nr = (int)(k.wrinkle * clamp(area1 / 45000, 1, 16)); for (int i = 0; i < nr; i++) { float x = rnd(i, sd, 1) * w / res, y = rnd(i, sd, 2) * h / res, an = (rnd(i, sd, 3) - .5f) * 2.4f + (rnd(i, sd, 7) > .5f ? 1.57f : 0), l = mix(40, 200, rnd(i, sd, 4)); R.push_back({{x, y}, {x + l * cosf(an), y + l * sinf(an)}, mix(.35f, 1.1f, rnd(i, sd, 5)) * std::min(1.5f, k.wrinkle), mix(3, 9, rnd(i, sd, 6))}); }
  // 3. colour, coverage and height
  Sheet out; out.d = std::make_shared<Sheet::Data>(); auto& D = *out.d; D.W = Wp / res; D.H = Hp / res; D.res = res; D.gloss = p.gloss; D.clear = p.clear; D.thick = k.thick; D.life = k.life; D.seed = sd; D.back = mix(look().paper, look().card, .18f); D.words = p.words; for (auto& q : D.words) { q.x0 += pad / res; q.x1 += pad / res; q.y0 += pad / res; q.y1 += pad / res; }
  D.mip.reserve(8); D.mip.emplace_back(); auto& T = D.mip[0]; T.w = Wp; T.h = Hp; T.c.assign((size_t)Wp * Hp * 4, 0); T.n.assign((size_t)Wp * Hp * 2, 0); vector<float> H((size_t)Wp * Hp, 0); const Ink white = look().white, stock = all || form ? white : mix(white, look().paper, .35f); const float bevel = std::max(.7f, k.thick * .5f);
  rows(Hp, [&](int y) { for (int x = 0; x < Wp; x++) { size_t q = (size_t)y * Wp + x; float X = (x + .5f) / res, Y = (y + .5f) / res, e = d[q]; if (e < -22 - 20 * k.rough) continue; float al, pr = 1, hh;
    int sx = x - pad, sy = y - pad; bool in = sx >= 0 && sy >= 0 && sx < w && sy < h; size_t s = in ? (size_t)sy * w + sx : 0;
    if (torn) { float r = k.rough, u = X * .86f + Y * .51f, v = Y * .86f - X * .51f, big = noise(u * .013f, v * .013f, sd) - .5f, low = noise(X * .037f, Y * .037f, sd + 1) - .5f, mid = noise(v * .105f, u * .105f, sd + 40) - .5f, fine = noise(X * .33f, Y * .33f, sd + 2) - .5f, hair = noise(u * 1.3f, v * 1.3f, sd + 3) - .5f; e += r * ((rip ? 30 : 13) * big + (rip ? 15 : 7) * low + (rip ? 6 : 4) * mid + 2.4f * fine) - (rip ? 7 : 3) * r; al = clamp(.5f + (e + 1.5f * hair) * res * .8f);
      float side = 1; if (rip) { int x1 = std::min(Wp - 1, x + 4), x0 = std::max(0, x - 4), y1 = std::min(Hp - 1, y + 4), y0 = std::max(0, y - 4); V2 g{d[(size_t)y * Wp + x1] - d[(size_t)y * Wp + x0], d[(size_t)y1 * Wp + x] - d[(size_t)y0 * Wp + x]}; float gl = len(g); side = gl > 1e-4f ? clamp(.5f - .9f * dot(g, tf) / gl) : .3f; side = .10f + 1.5f * side; }
      else { int x1 = std::min(Wp - 1, x + 4), x0 = std::max(0, x - 4), y1 = std::min(Hp - 1, y + 4), y0 = std::max(0, y - 4); V2 g{d[(size_t)y * Wp + x1] - d[(size_t)y * Wp + x0], d[(size_t)y1 * Wp + x] - d[(size_t)y0 * Wp + x]}; float gl = len(g), an = rnd(sd, 3) * TAU; side = gl > 1e-4f ? .30f + 1.15f * clamp(.5f - .8f * dot(g, V2{cosf(an), sinf(an)}) / gl) : .5f; }
      float band = (rip ? 15 : 6.5f) * mix(1, r, .5f) * side * (.30f + 1.1f * noise(u * .021f, v * .021f, sd + 4) + .5f * noise(X * .08f, Y * .08f, sd + 41)) + 1.4f * (noise(X * .4f, Y * .4f, sd + 5) - .3f); pr = smooth(-.5f, .5f, e - band + 1.1f * (noise(X * .9f, Y * .9f, sd + 6) - .5f)); hh = k.thick * (.45f * smooth(-.4f, band * .7f + .6f, e) + .55f * smooth(band - .5f, band + .9f, e)) + (1 - pr) * (.42f * noise(X * .7f, Y * .7f, sd + 7) + .22f * noise(X * 1.9f, Y * 1.9f, sd + 8)); }
    else { al = m[q]; hh = k.thick * smooth(-.2f, bevel, e); }
    float inside = in ? p.a[s] : 0; if (all && in) inside = 1; Ink base = stock * (1 - .05f * noise(X * .5f, Y * .5f, sd + 20) - .05f * noise(X * .02f, Y * .02f, sd + 21)); Ink col = in ? mix(base, p.c[s], (all || form) ? inside : smooth(.25f, .75f, inside)) : base; if (torn) { float fb = noise(X * .9f, Y * .22f, sd + 9); col = mix(white * (.93f + .09f * fb), col, pr); }
    float cutLine = (!torn && k.thick > 1.2f) ? smooth(bevel * 1.2f, 0, e) : 0; col = col * (1 - .10f * cutLine);
    float fib = .030f * noise(X * .8f, Y * .25f, sd + 30) + .030f * noise(X * .22f, Y * .9f, sd + 31) + .05f * noise(X * .35f, Y * .35f, sd + 32); hh += fib; for (auto& g : R) { V2 a{X - pad / res, Y - pad / res}, ba = g.b - g.a, pa = a - g.a; float t = clamp(dot(pa, ba) / dot(ba, ba)); float ds = len(pa - ba * t) + 3 * (noise(X * .06f, Y * .06f, sd + 33) - .5f); if (fabsf(ds) < g.wid * 4) hh += g.amp * sinf(PI * t) * expf(-ds * ds / (g.wid * g.wid)); } if (in && !p.bump.empty()) hh += p.bump[s];
    H[q] = hh; unsigned char* o = &T.c[q * 4]; o[0] = (unsigned char)clamp(col.r * 255 + .5f, 0, 255); o[1] = (unsigned char)clamp(col.g * 255 + .5f, 0, 255); o[2] = (unsigned char)clamp(col.b * 255 + .5f, 0, 255); o[3] = (unsigned char)clamp(al * 255 + .5f, 0, 255); } });
  rows(Hp, [&](int y) { for (int x = 0; x < Wp; x++) { size_t q = (size_t)y * Wp + x; if (!T.c[q * 4 + 3]) continue; auto g = [&](int i, int j) { return H[(size_t)std::min(Hp - 1, std::max(0, y + j)) * Wp + std::min(Wp - 1, std::max(0, x + i))]; }; float gx = (g(1, 0) - g(-1, 0)) * .5f * res, gy = (g(0, 1) - g(0, -1)) * .5f * res; T.n[q * 2] = (short)clamp(gx * 8192, -32000, 32000); T.n[q * 2 + 1] = (short)clamp(gy * 8192, -32000, 32000); } });
  // 4. smaller copies for views from far away, averaged as light
  auto& L = lut(); for (int lv = 0; lv < 4; lv++) { const Sheet::Level& A = D.mip.back(); if (A.w < 32 || A.h < 32) break; Sheet::Level B; B.w = A.w / 2; B.h = A.h / 2; B.c.resize((size_t)B.w * B.h * 4); B.n.resize((size_t)B.w * B.h * 2); rows(B.h, [&](int y) { for (int x = 0; x < B.w; x++) { float s[4] = {0, 0, 0, 0}, nx = 0, ny = 0; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { size_t q = (size_t)(2 * y + j) * A.w + 2 * x + i; float al = A.c[q * 4 + 3] / 255.f + 1e-4f; for (int c = 0; c < 3; c++) s[c] += L.lin[A.c[q * 4 + c]] * al; s[3] += al; nx += A.n[q * 2]; ny += A.n[q * 2 + 1]; } size_t o = (size_t)y * B.w + x; for (int c = 0; c < 3; c++) B.c[o * 4 + c] = L.enc[(int)clamp(s[c] / s[3] * 4096, 0, 4096)]; B.c[o * 4 + 3] = (unsigned char)clamp(s[3] / 4 * 255 + .3f, 0, 255); B.n[o * 2] = (short)(nx / 4); B.n[o * 2 + 1] = (short)(ny / 4); } }); D.mip.push_back(std::move(B)); }
  // a coarse map for quick questions (what lies under what)
  D.cw = std::max(1, (int)(D.W / 8)); D.ch = std::max(1, (int)(D.H / 8)); D.coarse.resize((size_t)D.cw * D.ch); for (int y = 0; y < D.ch; y++) for (int x = 0; x < D.cw; x++) { int X = std::min(Wp - 1, (int)((x + .5f) * D.W / D.cw * res)), Y = std::min(Hp - 1, (int)((y + .5f) * D.H / D.ch * res)); D.coarse[(size_t)y * D.cw + x] = T.c[((size_t)Y * Wp + X) * 4 + 3] > 127; }
  D.inside = pad / res; return out;
}
inline Sheet cut(const Pic& p, const Shape& form, const Cut& k = {}) { return cut(p, k, &form); }

// The two halves of a sheet torn along a line. Use them when a picture is ripped during the shot
inline std::pair<Pic, Pic> split(const Pic& p, const vector<V2>& line) { Pic a = p, b = p; vector<V2> L = line, Q = line; V2 s = line.front(), e = line.back(); const float W = p.W(), H = p.H(); bool vert = fabsf(e.y - s.y) > fabsf(e.x - s.x); if (vert) { L.insert(L.end(), {{-9999, H * 3}, {-9999, -H * 2}}); Q.insert(Q.end(), {{9999, H * 3}, {9999, -H * 2}}); } else { L.insert(L.end(), {{W * 3, -9999}, {-W * 2, -9999}}); Q.insert(Q.end(), {{W * 3, 9999}, {-W * 2, 9999}}); } a.keep(shape::poly(L)); b.keep(shape::poly(Q)); return {a, b}; }
}  // namespace ht
