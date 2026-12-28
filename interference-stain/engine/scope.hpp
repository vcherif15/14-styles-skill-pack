// scope.hpp - the microscope. Light comes from BEHIND, through the specimen, into the lens. For every pixel it adds up
//   how much longer the light path is (thickness times refractive index): its slope along one direction makes the relief, and
//   how much of each dye the light has to cross: that makes the colour.
// Nothing here has a lit side. What looks like a shadow is the slope of the thickness. All sizes are in micrometres (um).
#pragma once
#include "page.hpp"
#include "solid.hpp"
#include <functional>
#include <memory>
namespace ht {

// ---------- dyes: how strongly red, green and blue light are swallowed, worked out from the wavelengths a real dye absorbs
struct Dye { string name; float r = 0, g = 0, b = 0;
  struct Peak { float nm, width, strength; };
  static Dye peaks(const string& n, std::initializer_list<Peak> p) { Dye d; d.name = n; const float c[3] = {605, 540, 462}, w[3] = {34, 32, 28}; float* o[3] = {&d.r, &d.g, &d.b}; for (int k = 0; k < 3; k++) { float s = 0, a = 0; for (float l = 390; l < 720; l += 3) { float q = expf(-(l - c[k]) * (l - c[k]) / (2 * w[k] * w[k])), e = 0; for (auto& x : p) e += x.strength * expf(-(l - x.nm) * (l - x.nm) / (2 * x.width * x.width)); s += q * e; a += q; } *o[k] = s / a; } float m = std::max(d.r, std::max(d.g, d.b)); d.r /= m; d.g /= m; d.b /= m; return d; }
};
namespace dye {  // what each one is used for stands in modelling.md
inline Dye eosin() { return Dye::peaks("eosin Y", {{517, 15, 1}, {490, 17, .4f}}); }                                  // pink-red: cytoplasm, protein
inline Dye methyleneBlue() { return Dye::peaks("methylene blue", {{664, 22, 1}, {612, 26, .62f}, {560, 30, .10f}}); }  // blue: nuclei, bacteria, acid mucus. Also on living cells
inline Dye haematoxylin() { return Dye::peaks("haematoxylin", {{575, 48, 1}, {435, 40, .42f}}); }                      // blue-violet: nuclei, chromosomes
inline Dye safranin() { return Dye::peaks("safranin O", {{522, 32, 1}, {480, 30, .35f}}); }                           // red: wood, thick cell walls, nuclei of plants
inline Dye fastGreen() { return Dye::peaks("fast green FCF", {{624, 28, 1}, {425, 22, .22f}}); }                      // blue-green: thin cellulose walls, plasma
inline Dye lugol() { return Dye::peaks("iodine on starch", {{590, 70, 1}, {450, 60, .45f}}); }                        // blue-black, only on starch
inline Dye iodine() { return Dye::peaks("iodine", {{395, 55, 1}, {470, 40, .55f}}); }                                 // yellow-brown: everything else that Lugol touches
inline Dye carmine() { return Dye::peaks("acetocarmine", {{532, 32, 1}, {568, 22, .55f}}); }                          // deep red: chromosomes
inline Dye crystalViolet() { return Dye::peaks("crystal violet", {{590, 32, 1}, {548, 26, .55f}}); }                  // violet: bacteria (Gram)
inline Dye neutralRed() { return Dye::peaks("neutral red", {{530, 36, 1}, {470, 34, .35f}}); }                        // cherry red: food vacuoles of living cells
inline Dye toluidineBlue() { return Dye::peaks("toluidine blue", {{630, 34, 1}, {590, 30, .5f}}); }                   // blue; purple on mucus and cartilage
inline Dye chlorophyll() { return Dye::peaks("chlorophyll (own colour)", {{436, 24, 1}, {470, 18, .5f}, {664, 16, .75f}, {620, 26, .22f}}); }  // not a dye: the green of living plants and algae
inline Dye carotene() { return Dye::peaks("carotene (own colour)", {{450, 26, 1}, {482, 20, .85f}, {505, 14, .25f}}); }                         // orange: eyespots, oil of some algae
inline Dye none() { return Dye(); }
}  // namespace dye

// ---------- what things are made of, per micrometre of thickness
struct Stuff { float path = 0, a = 0, b = 0, c = 0, dark = 0;  // path: refractive index minus that of what is around it. a, b: first and second dye. c: own pigment. dark: swallows all light (soot, sand, a pigment spot)
  Stuff operator*(float k) const { return {path * k, a * k, b * k, c * k, dark * k}; } Stuff operator+(const Stuff& o) const { return {path + o.path, a + o.a, b + o.b, c + o.c, dark + o.dark}; }
  Stuff dyed(float x, float y = 0, float own = 0) const { Stuff s = *this; s.a = x; s.b = y; s.c = own; return s; } };
namespace stuff {  // index differences to water (or to the plasma for things inside a cell), ordinary textbook values
inline Stuff plasma() { return {.030f}; }  inline Stuff nucleus() { return {.012f}; }  inline Stuff nucleolus() { return {.030f}; }  inline Stuff chromosome() { return {.060f}; }
inline Stuff membrane() { return {.060f}; }  inline Stuff wall() { return {.080f}; }  inline Stuff mucus() { return {.006f}; }  inline Stuff vacuole() { return {-.028f}; }  // watery hole in the plasma
inline Stuff oil() { return {.120f}; }  inline Stuff starch() { return {.150f}; }  inline Stuff silica() { return {.100f}; }  inline Stuff crystal() { return {.180f}; }  inline Stuff hair() { return {.070f}; }  // hair: cilia, flagella
}  // namespace stuff

// ---------- how the picture is taken
struct Optics {
  Dye first = dye::eosin(), second = dye::methyleneBlue(), own = dye::chlorophyll();
  Ink light = hex("#FFF6DE");    // the empty background
  float relief = 1;              // how raised things look. 0 = plain bright field, 2 = strong
  float from = 135;              // where the bright edges point to, degrees: 135 = upper left. Keep it for the whole film
  float bias = .105f;            // grey tone of the relief, in um of path. Smaller = harder, darker background
  float colour = .35f;           // interference colours on steep slopes: 0 none, 1 loud
  float dyeStrength = 1;
  float uneven = 1, dust = 1, grain = 1, vignette = 1;
  float see = 1;
};
struct View { float x = 0, y = 0, high = 100, turn = 0, focus = 0; };  // middle of the picture and height of the field in um; focus: which depth z is sharp

class Slide {
 public:
  View view; float depth = 2.5f;  // depth of field in um: things within this distance of view.focus are sharp
  float blur = .55f;              // how fast things get soft outside it: um of blur per um of distance
  Page& page; float t = 0;
  Slide(Page& p, int ss) : page(p), SS(ss), W(p.W * ss), H(p.H * ss) {}
  float um() const { return page.h / view.high; }                              // page units per um
  V2 toPage(V q) const { float x = q.x - view.x, y = q.y - view.y, c = cosf(view.turn * DEG), s = sinf(view.turn * DEG); return {page.w / 2 + (c * x - s * y) * um(), page.h / 2 - (s * x + c * y) * um()}; }
  V fromPage(float X, float Y) const { float x = (X - page.w / 2) / um(), y = -(Y - page.h / 2) / um(), c = cosf(view.turn * DEG), s = sinf(view.turn * DEG); return {view.x + c * x + s * y, view.y - s * x + c * y, 0}; }

  // ---- round things and threads. The z of a thing decides how sharp it is
  void bead(V c, float r, const Stuff& s, float soft = 0) { dabs.push_back({c, c, r, r, s, soft, 0}); }                                  // grain, drop, vacuole, round nucleus
  void strand(const vector<V>& q, const std::function<float(float)>& r, const Stuff& s) { group++; for (size_t i = 0; i + 1 < q.size(); i++) dabs.push_back({q[i], q[i + 1], r((float)i / (q.size() - 1)), r((float)(i + 1) / (q.size() - 1)), s, 0, group}); }  // thread, cilium, fibre, chromosome
  void strand(const vector<V>& q, float r, const Stuff& s) { strand(q, [r](float) { return r; }, s); }
  void ring(V c, float r, float width, const Stuff& s, float squeeze = 1, float turn = 0) { vector<V> q; for (int i = 0; i <= 48; i++) { float a = TAU * i / 48, x = r * cosf(a), y = r * squeeze * sinf(a), k = cosf(turn * DEG), m = sinf(turn * DEG); q.push_back(c + V{k * x - m * y, m * x + k * y, 0}); } strand(q, width / 2, s); }
  // ---- a closed form (functions of solid.hpp, Tube, melted parts): thickness along the light, with a skin of its own
  void body(std::function<float(V)> form, V lo, V hi, const Stuff& inside, const Stuff& skin = {}, float skinWidth = 0, std::function<Stuff(V front, float thick, float x, float y)> extra = {}) { bodies.push_back({std::move(form), lo, hi, inside, skin, skinWidth, std::move(extra)}); }
  // ---- a flat field: fn(x, y) in um gives path (um) and dyes directly. For tissue, prints, crystals, diatom patterns, films
  void field(std::function<Stuff(float x, float y)> fn, float x0, float y0, float x1, float y1, float z = 0) { fields.push_back({std::move(fn), x0, y0, x1, y1, z}); }
  // a flat plate with a slanted edge: crystals, scales, cover-glass splinters. outline in um
  void plate(const vector<V2>& outline, float thick, float bevel, const Stuff& s, float z = 0) { float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (auto& p : outline) { x0 = std::min(x0, p.x); y0 = std::min(y0, p.y); x1 = std::max(x1, p.x); y1 = std::max(y1, p.y); } field([=](float x, float y) { float d = -solid::outline({x, y}, outline); return d <= 0 ? Stuff{} : s * (thick * std::min(1.f, d / std::max(1e-3f, bevel))); }, x0, y0, x1, y1, z); }
  // an air bubble under the glass: a thick black rim and a bright middle, because air bends the light away
  void airBubble(V c, float r) { field([=](float x, float y) { float d = hypotf(x - c.x, y - c.y) / r; if (d >= 1) return Stuff{}; Stuff s; s.dark = 3.2f * smooth(.66f, .86f, d) * smooth(1.f, .97f, d); s.path = -.05f * r * sqrtf(1 - d * d); return s; }, c.x - r, c.y - r, c.x + r, c.y + r, c.z); }

  // ---- life. Everything depends only on t
  // The jitter of a small grain in water. amp in um: about .5 for a grain of 1 um, less for bigger ones
  static V brown(int id, float t, float amp = .4f) { V o{}; float f = .37f, a = 1; for (int k = 0; k < 6; k++) { o = o + V{sinf(TAU * (f * t + rnd(id, k, 1))) - sinf(TAU * rnd(id, k, 1)), sinf(TAU * (f * 1.13f * t + rnd(id, k, 2))) - sinf(TAU * rnd(id, k, 2)), sinf(TAU * (f * .91f * t + rnd(id, k, 3)))} * a; f *= 1.93f; a *= .62f; } return o * (amp * .5f); }
  // One cilium at time t: quick straight stroke along `beat`, slow curved way back close to the surface. phase shifts neighbours (waves run over the row)
  void cilium(V base, V out, V beat, float length, float phase, const Stuff& s, float width = .28f) {
    phase -= floorf(phase); const float e = phase < .32f ? phase / .32f : 0, q = phase < .32f ? 0 : (phase - .32f) / .68f; out = norm(out); beat = norm(beat - out * dot(beat, out)); const V side = cross(out, beat); vector<V> p; V at = base; const int n = 9; for (int i = 0; i <= n; i++) { p.push_back(at); float u = (i + .5f) / n, ang, swing; if (phase < .32f) { ang = mix(-62, 60, easeInOut(e)) - 16 * sinf(PI * e) * u; swing = 0; } else { ang = mix(60, -62, clamp(q * 1.5f - .5f * u)) + 46 * sinf(PI * q) * (u - .35f); swing = 38 * sinf(PI * q); } V d = rotAxis(rotAxis(out, side, ang), beat, swing); at = at + d * (length / n); }
    strand(p, [=](float u) { return width * .5f * (1 - .45f * u); }, s); }
  // a whip that swims: waves run from the root to the tip
  void flagellum(V base, V dir, float length, float amp, float waves, float hz, const Stuff& s, float width = .32f, float phase = 0) { vector<V> p; dir = norm(dir); V n = norm(V{-dir.y, dir.x, 0}); const int m = 40; for (int i = 0; i <= m; i++) { float u = (float)i / m, a = TAU * (waves * u - hz * t + phase); p.push_back(base + dir * (length * u * (1 - .10f * amp * amp / std::max(1.f, length))) + n * (amp * sinf(a) * smooth(0, .25f, u)) + V{0, 0, amp * .5f * cosf(a) * u}); } strand(p, width / 2, s); }
  // loose things in the water at every depth: most are out of focus, which makes the picture deep. drift: um per second
  void debris(int count, int seed = 1, V drift = {.6f, .15f, 0}, float size = 1, const Stuff& s = {.045f, .004f, .012f}) { const float w = view.high * page.w / page.h * 1.3f, h = view.high * 1.3f; for (int i = 0; i < count; i++) { float z = (rnd(i, seed, 1) - .5f) * 40 * depth, par = 1 + .3f * z / (20 * depth); float x = rnd(i, seed, 2) * w + drift.x * t * par, y = rnd(i, seed, 3) * h + drift.y * t * par; x -= w * floorf(x / w); y -= h * floorf(y / h); V c{view.x - w / 2 + x, view.y - h / 2 + y, view.focus + z}; float r = view.high * .0016f * size * (1 + 5 * powf(rnd(i, seed, 4), 6)); bead(c + brown(i + seed * 977, t, r * .5f), r, s * (.5f + rnd(i, seed, 5))); } }

  struct Dab { V a, b; float ra, rb; Stuff s; float soft; int group; }; struct Body { std::function<float(V)> f; V lo, hi; Stuff in, skin; float wide; std::function<Stuff(V, float, float, float)> extra; }; struct Field { std::function<Stuff(float, float)> f; float x0, y0, x1, y1, z; };
  vector<Dab> dabs; vector<Body> bodies; vector<Field> fields; int SS, W, H, group = 0;
};

namespace detail {
struct Film5 { int w = 0, h = 0, f = 1; bool used = false; vector<float> v; void init(int W, int H, int F) { f = F; w = (W + F - 1) / F; h = (H + F - 1) / F; } void need() { if (!used) { used = true; v.assign((size_t)w * h * 5, 0); } } };
constexpr int LEVELS = 7;
}  // namespace detail

// Look through the microscope. scene(s, t) puts everything on the slide for the moment t
inline void observe(Page& page, float t, const std::function<void(Slide&, float)>& scene, const Optics& o = {}) {
  using namespace detail; const int SS = quality() < .9f || page.keep ? 1 : 2; Slide S(page, SS); S.t = t; scene(S, t);
  const int W = S.W, H = S.H; const float px = W / page.w * S.um(), ct = cosf(S.view.turn * DEG), st = sinf(S.view.turn * DEG);  // px: picture points per um
  auto X = [&](V q) { float x = q.x - S.view.x, y = q.y - S.view.y; return V2{W * .5f + (ct * x - st * y) * px, H * .5f - (st * x + ct * y) * px}; }; auto back = [&](float a, float b) { float x = (a - W * .5f) / px, y = -(b - H * .5f) / px; return V2{S.view.x + ct * x + st * y, S.view.y - st * x + ct * y}; };
  // seven films, each softer than the one before. A thing between two of them goes onto both, so nothing jumps while the focus moves
  const float unit = W / page.w; float rad[LEVELS] = {0, 1.6f * unit, 3.6f * unit, 8 * unit, 17 * unit, 34 * unit, 64 * unit}; Film5 F[LEVELS]; for (int i = 0; i < LEVELS; i++) { const int f[LEVELS] = {1, 1, 1, 2, 4, 6, 8}; F[i].init(W, H, std::max(1, std::min(f[i] * SS, (int)(rad[i] / 4)))); }
  auto level = [&](float z) { float d = std::max(0.f, fabsf(z - S.view.focus) - S.depth) * S.blur * px * .5f; int i = 0; while (i + 2 < LEVELS && rad[i + 1] < d) i++; return i + clamp((d - rad[i]) / (rad[i + 1] - rad[i])); }; const float farthest = (float)LEVELS - 1.02f;

  // ---- beads and strands
  struct D { V2 a, b; float ra, rb, soft; Stuff s; int g; }; vector<vector<D>> list(LEVELS);
  for (auto& d : S.dabs) { V m = (d.a + d.b) * .5f; float l = std::min(farthest, level(m.z)); int i = (int)l; float u = l - i; V2 a = X(d.a), b = d.group ? X(d.b) : a; const float R = std::max(d.ra, d.rb) * px + 4; if (std::max(a.x, b.x) < -R || std::min(a.x, b.x) > W + R || std::max(a.y, b.y) < -R || std::min(a.y, b.y) > H + R) continue; for (int k = 0; k < 2; k++) { float w = k ? u : 1 - u; if (w < .01f) continue; list[i + k].push_back({a, b, d.ra * px, d.rb * px, d.soft * px, d.s * w, d.group}); } }
  for (int L = 0; L < LEVELS; L++) { auto& q = list[L]; if (q.empty()) continue; Film5& f = F[L]; f.need(); const float k = 1.f / f.f; const int band = 32, nb = (f.h + band - 1) / band; vector<vector<int>> bin(nb); vector<D> e = q; for (size_t i = 0; i < e.size(); i++) { D& d = e[i]; d.a = d.a * k; d.b = d.b * k; d.ra *= k; d.rb *= k; d.soft *= k; float R = std::max(d.ra, d.rb) + d.soft + 2; int a = std::max(0, (int)((std::min(d.a.y, d.b.y) - R) / band)), b = std::min(nb - 1, (int)((std::max(d.a.y, d.b.y) + R) / band)); for (int j = a; j <= b; j++) bin[j].push_back((int)i); }
    std::atomic<int> nx{0}; auto work = [&] { vector<int> tag((size_t)f.w * band, 0); vector<float> best((size_t)f.w * band); int b; while ((b = nx++) < nb) { std::fill(tag.begin(), tag.end(), 0); const int y0 = b * band, y1 = std::min(f.h, y0 + band); for (int i : bin[b]) { const D& d = e[i]; const float um1 = 2 / (px * k); auto addTo = [&](size_t j, float v) { float* p = &f.v[j * 5]; p[0] += d.s.path * v; p[1] += d.s.a * v; p[2] += d.s.b * v; p[3] += d.s.c * v; p[4] += d.s.dark * v; };
        if (!d.g) { const float R = sqrtf(d.ra * d.ra + d.soft * d.soft + .35f), amp = d.ra * d.ra / (R * R) * d.ra * um1 * (R > d.ra ? d.ra / R + (1 - d.ra / R) * .6f : 1), iv = 1 / (R * R); const bool sf = d.soft > d.ra * .25f; for (int y = std::max(y0, (int)floorf(d.a.y - R)); y < y1 && y <= d.a.y + R; y++) { float dy = y + .5f - d.a.y, c0 = 1 - dy * dy * iv; if (c0 <= 0) continue; float hw = sqrtf(c0) * R; for (int x = std::max(0, (int)floorf(d.a.x - hw - .5f)); x < f.w && x <= d.a.x + hw; x++) { float dx = x + .5f - d.a.x, c = c0 - dx * dx * iv; if (c <= 0) continue; float v = sf ? c * c * 1.2f : sqrtf(c) * std::min(1.f, c * 6); addTo((size_t)y * f.w + x, v * amp); } } }
        else { const float ra = sqrtf(d.ra * d.ra + .42f), rb = sqrtf(d.rb * d.rb + .42f), m = std::max(ra, rb) + 1; V2 v = d.b - d.a; const float l2 = dot(v, v) + 1e-9f, il = 1 / l2, sa = d.ra / ra, sb = d.rb / rb; for (int y = std::max(y0, (int)floorf(std::min(d.a.y, d.b.y) - m)); y < y1 && y <= std::max(d.a.y, d.b.y) + m; y++) for (int x = std::max(0, (int)floorf(std::min(d.a.x, d.b.x) - m)); x < f.w && x <= std::max(d.a.x, d.b.x) + m; x++) { V2 p{x + .5f - d.a.x, y + .5f - d.a.y}; float u = clamp(dot(p, v) * il), qx = p.x - v.x * u, qy = p.y - v.y * u, r = mix(ra, rb, u), c = 1 - (qx * qx + qy * qy) / (r * r); if (c <= 0) continue; float h = sqrtf(c) * std::min(1.f, c * 5) * mix(d.ra * sa, d.rb * sb, u) * um1; size_t j = (size_t)(y - y0) * f.w + x; if (tag[j] != d.g) { tag[j] = d.g; best[j] = 0; } if (h <= best[j]) continue; float dv = h - best[j]; best[j] = h; addTo((size_t)y * f.w + x, dv); } } } } };
    vector<std::thread> th; int nt = std::min(threads(), nb); for (int i = 1; i < nt; i++) th.emplace_back(work); work(); for (auto& x : th) x.join(); }

  // ---- fields and closed forms
  auto region = [&](float x0, float y0, float x1, float y1, float z, const std::function<Stuff(float, float)>& fn) { float l = std::min(farthest, level(z)); int i = (int)l; float u = l - i; for (int k = 0; k < 2; k++) { float w = k ? u : 1 - u; if (w < .01f) continue; Film5& f = F[i + k]; f.need(); V2 c[4] = {X({x0, y0, 0}), X({x1, y0, 0}), X({x0, y1, 0}), X({x1, y1, 0})}; float ax = 1e9f, ay = 1e9f, bx = -1e9f, by = -1e9f; for (auto& q : c) { ax = std::min(ax, q.x); ay = std::min(ay, q.y); bx = std::max(bx, q.x); by = std::max(by, q.y); } const int X0 = std::max(0, (int)(ax / f.f) - 1), X1 = std::min(f.w - 1, (int)(bx / f.f) + 1), Y0 = std::max(0, (int)(ay / f.f) - 1), Y1 = std::min(f.h - 1, (int)(by / f.f) + 1); if (X0 > X1 || Y0 > Y1) continue; rows(Y1 - Y0 + 1, [&](int r) { int y = Y0 + r; for (int x = X0; x <= X1; x++) { V2 g = back((x + .5f) * f.f, (y + .5f) * f.f); if (g.x < x0 || g.x > x1 || g.y < y0 || g.y > y1) continue; Stuff s = fn(g.x, g.y); float* p = &f.v[((size_t)y * f.w + x) * 5]; p[0] += s.path * w; p[1] += s.a * w; p[2] += s.b * w; p[3] += s.c * w; p[4] += s.dark * w; } }); } };
  for (auto& q : S.fields) region(q.x0, q.y0, q.x1, q.y1, q.z, q.f);
  for (auto& b : S.bodies) { const float eps = .25f / px, zspan = b.hi.z - b.lo.z; region(b.lo.x, b.lo.y, b.hi.x, b.hi.y, (b.lo.z + b.hi.z) * .5f, [&, eps, zspan](float x, float y) {
      // march down through the form and add up the parts of the way that lie inside; the same for the form without its skin
      float z = b.hi.z, zp = z, dp = b.f({x, y, z}), T = 0, U = 0, inT = 0, inU = 0, front = 0; bool a = dp < 0, c = dp < -b.wide; if (a) inT = front = z; if (c) inU = z; auto cross = [&](float z0, float z1, float d0, float d1, float at) { float g0 = d0 + at, g1 = d1 + at; for (int k = 0; k < 6; k++) { float q = clamp(g0 / (g0 - g1), .04f, .96f), m = mix(z0, z1, q), g = b.f({x, y, m}) + at; if (fabsf(g) < eps * .02f) return m; if ((g < 0) == (g1 < 0)) { z1 = m; g1 = g; } else { z0 = m; g0 = g; } } return mix(z0, z1, clamp(g0 / (g0 - g1))); };
      for (int it = 0; it < 160 && z > b.lo.z; it++) { float near = fabsf(dp); if (b.wide > 0) near = std::min(near, fabsf(dp + b.wide)); z = std::max(b.lo.z, z - std::max(eps * 1.2f + zspan * .002f, near * .82f)); float d = b.f({x, y, z}); bool a1 = d < 0, c1 = d < -b.wide; if (a1 != a) { float m = cross(zp, z, dp, d, 0); if (a1) { inT = m; if (T == 0) front = m; } else T += inT - m; a = a1; } if (b.wide > 0 && c1 != c) { float m = cross(zp, z, dp, d, b.wide); if (c1) inU = m; else U += inU - m; c = c1; } zp = z; dp = d; }
      if (a) T += inT - b.lo.z; if (c && b.wide > 0) U += inU - b.lo.z; if (T <= 0) return Stuff{}; Stuff s = b.wide > 0 ? b.in * U + b.skin * (T - U) : b.in * T; if (b.extra) s = s + b.extra({x, y, front}, T, x, y); return s; }); }

  // ---- out-of-focus films are softened, then everything is laid on one another
  vector<float> P((size_t)W * H, 0), D4((size_t)W * H * 4, 0); double soft = 0, sharp = 0; for (int L = 0; L < LEVELS; L++) { Film5& f = F[L]; if (!f.used) continue; vector<float> c((size_t)f.w * f.h); for (int k = 0; k < 5; k++) { bool any = false; for (size_t i = 0; i < c.size(); i++) { c[i] = f.v[i * 5 + k]; any = any || c[i] != 0; } if (!any) continue; if (L) soften(c, f.w, f.h, rad[L] / f.f); if (!k) for (size_t i = 0; i < c.size(); i += 7) (L > 1 ? soft : sharp) += fabsf(c[i]);
      rows(H, [&](int y) { for (int x = 0; x < W; x++) { float v = f.f == 1 ? c[(size_t)y * W + x] : sample(c, f.w, f.h, (x + .5f) / f.f, (y + .5f) / f.f); if (v == 0) continue; size_t i = (size_t)y * W + x; if (!k) P[i] += v; else D4[i * 4 + k - 1] += v; } }); } vector<float>().swap(f.v); }

  // ---- light: background, dyes, then the interference of two rays that pass a hair apart
  const float dx = cosf(o.from * DEG), dy = -sinf(o.from * DEG), step = std::max(1.f, 1.25f * unit), um2 = 2 * step / px, shear = .30f * o.relief; const float nm[3] = {.605f, .540f, .462f}; const float lim = mix(.085f, .26f, clamp(o.colour)); float flat[3]; for (int k = 0; k < 3; k++) { float q = sinf(PI * o.bias / nm[k]); flat[k] = 1 / (q * q); }
  const Ink bg = o.light; const Dye A = o.first, B = o.second, C = o.own; vector<float> out((size_t)page.W * page.H * 3, 0); vector<float> keepR, keepD; if (page.keep) { keepR.assign((size_t)W * H, 0); }
  std::atomic<long> steep{0}, black{0}, thing{0};
  rows(page.H, [&](int Y) { vector<float> lamp(page.W); for (int x = 0; x < page.W; x++) { const float nx = (x + .5f) / page.W - .5f, ny = (Y + .5f) / page.H - .5f, u = (x + .5f) * page.w / page.W, w = (Y + .5f) * page.w / page.W; lamp[x] = 1.02f - .26f * o.vignette * (nx * nx + ny * ny) + o.uneven * (.030f * (noise(u * .0021f, w * .0021f, 61) - .5f) + .016f * (noise(u * .009f, w * .009f, 62) - .5f) + .020f * (nx * .7f - ny * .5f)) - (o.dust > 0 ? o.dust * .010f * smooth(.70f, .95f, noise(u * .03f, w * .03f, 63)) : 0); }
    for (int s = 0; s < SS; s++) { const int y = Y * SS + s; for (int x = 0; x < W; x++) { const size_t i = (size_t)y * W + x; auto at = [&](float a, float b) { a = clamp(a, 0, W - 1.001f); b = clamp(b, 0, H - 1.001f); int I = (int)a, J = (int)b; float u = a - I, v = b - J; const float* p = &P[(size_t)J * W + I]; return mix(mix(p[0], p[I + 1 < W], u), mix(p[J + 1 < H ? W : 0], p[(J + 1 < H ? W : 0) + (I + 1 < W)], u), v); };
      float g = (at(x - dx * step, y - dy * step) - at(x + dx * step, y + dy * step)) / um2 * shear; const float raw = fabsf(g); g = lim * tanhf(g / lim);
      const float* d = &D4[i * 4]; auto sat = [&](float v) { v = std::max(0.f, v) * o.dyeStrength; return 2.9f * (1 - expf(-v / 2.9f)); }; const float a = sat(d[0]), b = sat(d[1]), c = sat(d[2]), k = std::max(0.f, d[3]); const float lum = lamp[x / SS], cr = a + b + c + k;
      float v[3] = {bg.r * lum, bg.g * lum, bg.b * lum}; if (cr > 1e-4f) { v[0] *= expf(-(A.r * a + B.r * b + C.r * c + k)); v[1] *= expf(-(A.g * a + B.g * b + C.g * c + k)); v[2] *= expf(-(A.b * a + B.b * b + C.b * c + k)); } for (int j = 0; j < 3; j++) { float e = o.bias + g; float q = sinf(PI * e / nm[j]); float I = q * q * flat[j]; if (e <= 0) I = std::min(I, .25f); I = I > 1 ? 1 + .72f * (1 - expf(-(I - 1) * .85f)) : mix(.16f, 1.f, I); v[j] *= I; v[j] = v[j] > .86f ? .86f + .135f * (1 - expf(-(v[j] - .86f) / .135f)) : v[j]; }
      float* O = &out[((size_t)Y * page.W + x / SS) * 3]; for (int j = 0; j < 3; j++) O[j] += v[j]; if (page.keep) { keepR[i] = .5f + g / (2 * lim); if (fabsf(P[i]) > 1e-3f || a + b + c > .02f) { thing++; steep += raw > lim * 1.6f; black += v[0] + v[1] + v[2] < .30f; } } } } });
  const float iv = 1.f / (SS * SS); const int fr = page.frame; rows(page.H, [&](int y) { for (int x = 0; x < page.W; x++) { float* q = &page.C[((size_t)y * page.W + x) * 3]; const float* s = &out[((size_t)y * page.W + x) * 3]; float n = (rnd(x, y, 3 + fr) + rnd(x, y, 503 + fr) - 1) * .014f * o.grain; for (int k = 0; k < 3; k++) q[k] = mix(q[k], clamp(s[k] * iv + n * (k == 2 ? 1.3f : 1.f)), o.see); } });
  if (page.keep) { auto pass = [&](const char* n, const std::function<float(size_t)>& fn, int ch, Ink tint) { Pass p{n, W, H, ch, vector<float>((size_t)W * H * ch), 0, 0, page.w, page.h}; for (size_t i = 0; i < (size_t)W * H; i++) { float v = fn(i); if (ch == 1) p.v[i] = v; else { p.v[i * 3] = expf(-v * tint.r); p.v[i * 3 + 1] = expf(-v * tint.g); p.v[i * 3 + 2] = expf(-v * tint.b); } } page.passes.push_back(std::move(p)); }; float m = 1e-4f; vector<float> sv; for (size_t i = 0; i < P.size(); i += 37) sv.push_back(fabsf(P[i])); std::nth_element(sv.begin(), sv.begin() + sv.size() * 97 / 100, sv.end()); m = std::max(m, sv[sv.size() * 97 / 100]); pass("light path (thickness)", [&](size_t i) { return clamp(.5f + .5f * P[i] / m); }, 1, {}); pass("relief", [&](size_t i) { return keepR[i]; }, 1, {}); pass(("dye 1: " + A.name).c_str(), [&](size_t i) { return D4[i * 4] * o.dyeStrength; }, 3, {A.r, A.g, A.b}); pass(("dye 2: " + B.name).c_str(), [&](size_t i) { return D4[i * 4 + 1] * o.dyeStrength; }, 3, {B.r, B.g, B.b}); pass("own colour and dark things", [&](size_t i) { return D4[i * 4 + 2] + D4[i * 4 + 3]; }, 3, {C.r + .3f, C.g + .3f, C.b + .3f});
    char b[220]; if (thing > (long)(W * H / 300)) { if (steep > thing * .22) { snprintf(b, 220, "relief too hard: on %d%% of the subject the edges are at their limit. Lower Optics::relief or the path of the stuff", (int)(100 * steep / thing)); page.notes.push_back(b); } if (black > thing * .25) { snprintf(b, 220, "too much dye: %d%% of the subject is nearly black. Lower Optics::dyeStrength or the dye of the thickest body", (int)(100 * black / thing)); page.notes.push_back(b); } } bool racking = false; { Page small(16, 9, page.w, page.h); Slide later(small, 1); later.t = t + .25f; scene(later, t + .25f); racking = fabsf(later.view.focus - S.view.focus) > .4f; } if (!racking && sharp < soft * .04) page.notes.push_back("hardly anything is in focus. Set View::focus to the z of the subject"); }
}

// ---------- things that belong to a microscope picture
// A bar whose length is true, with its number. um: 1, 2, 5, 10, 20, 50, 100 .. pick one that is a tenth to a fifth of the picture
inline void scaleBar(Page& p, const Font& f, float um, float fieldHigh, float x, float y, Ink k = hex("#2B2620"), float u = 1, float size = 44) { const float L = um * p.h / fieldHigh * easeInOut(u); if (u <= 0) return; p.fill(shape::rect(x, y, L, size * .18f), k); char b[40]; if (um >= 1000) snprintf(b, 40, "%g mm", um / 1000); else snprintf(b, 40, "%g \xC2\xB5m", um); TextStyle st; st.size = size; if (u > .5f) p.textIn(f, b, x, y - size * .42f, st, (u - .5f) * 2, k); }
// the paper label at the end of a glass slide. lines: name, stain, date .. in that order
inline void slideLabel(Page& p, const Font& f, const vector<string>& lines, float x, float y, float size = 46, Ink paper = hex("#F7F2E4"), Ink ink = hex("#2B2620"), float turn = -1.2f) { TextStyle st; st.size = size; st.turn = 0; float w = 0; for (auto& l : lines) w = std::max(w, layout(f, l, 0, 0, st).width()); const float pad = size * .7f, H = lines.size() * size * 1.32f - size * .32f + 2 * pad - size * .25f, W = w + 2 * pad; const float c = cosf(turn * DEG), s = sinf(turn * DEG); auto R = [&](Shape q) { q.turn(turn, x, y); return q; }; p.fill(R(shape::rect(x + size * .08f, y + size * .10f, W, H)), hex("#8C7F63"), .35f); p.fill(R(shape::rect(x, y, W, H)), paper); p.fill(R(shape::rect(x + size * .22f, y + size * .22f, W - size * .44f, size * .05f)), hex("#B4452F")); p.fill(R(shape::rect(x + size * .22f, y + H - size * .27f, W - size * .44f, size * .05f)), hex("#B4452F")); for (size_t i = 0; i < lines.size(); i++) { float lx = pad, ly = pad + size * .72f + i * size * 1.32f; st.turn = turn; p.text(f, lines[i], x + c * lx - s * ly, y + s * lx + c * ly, st, ink); } }

// ---------- cells side by side: gives for a place the cell it lies in and how far the wall is
struct Tissue { vector<V2> seed; float x0 = 0, y0 = 0, x1 = 0, y1 = 0, cell = 1, wide = 1; int nx = 0, ny = 0; vector<vector<int>> grid; vector<vector<float>> cuts; vector<int> first;
  struct At { int id = -1, next = -1; float wall = 0; V2 mid; };
  static Tissue from(vector<V2> s) { Tissue t; t.seed = std::move(s); t.x0 = t.y0 = 1e9f; t.x1 = t.y1 = -1e9f; for (auto& p : t.seed) { t.x0 = std::min(t.x0, p.x); t.y0 = std::min(t.y0, p.y); t.x1 = std::max(t.x1, p.x); t.y1 = std::max(t.y1, p.y); } t.cell = std::max(1e-3f, sqrtf((t.x1 - t.x0) * (t.y1 - t.y0) / std::max<size_t>(1, t.seed.size()))); t.nx = (int)((t.x1 - t.x0) / t.cell) + 1; t.ny = (int)((t.y1 - t.y0) / t.cell) + 1; t.grid.resize((size_t)t.nx * t.ny); for (size_t i = 0; i < t.seed.size(); i++) t.grid[t.cellAt(t.seed[i])].push_back((int)i); return t; }
  static Tissue loose(float x0, float y0, float x1, float y1, float size, float jitter = .7f, int seed = 1) { vector<V2> s; int j = 0; for (float y = y0 - size; y < y1 + size; y += size * .87f, j++) { int i = 0; for (float x = x0 - size + (j & 1) * size * .5f; x < x1 + size; x += size, i++) s.push_back({x + (rnd(i, j, seed) - .5f) * jitter * size, y + (rnd(i, j, seed + 1) - .5f) * jitter * size}); } return from(s); }  // skin of an onion, leaf surface, animal tissue
  // cells in long rows, as in a root tip or in wood: straight side walls, cross walls at different heights
  static Tissue files(float x0, float y0, float x1, float y1, float wide, float lengthMin, float lengthMax, int seed = 1) { Tissue t; t.x0 = x0 - wide; t.wide = wide; vector<V2> s; int i = 0; for (float x = x0 - wide; x < x1 + wide; x += wide, i++) { t.first.push_back((int)s.size()); vector<float> cut; float y = y0 - lengthMax * (1 + rnd(i, seed)); int j = 0; cut.push_back(y); while (y < y1 + lengthMax) { float l = mix(lengthMin, lengthMax, rnd(i, j, seed + 3)); s.push_back({x + wide / 2, y + l / 2}); y += l; j++; cut.push_back(y); } t.cuts.push_back(std::move(cut)); } t.seed = std::move(s); return t; }
  At at(float x, float y) const { At a;
    if (!cuts.empty()) { const float bent = wide * .10f * (sinf(y * 2.1f / wide * .35f + 1) + .5f * sinf(y * 5.3f / wide * .35f)), f = (x + bent - x0) / wide; const int i = (int)floorf(f); if (i < 0 || i >= (int)cuts.size()) return a; const auto& c = cuts[i]; const float yy = y + wide * .05f * sinf(f * 9 + i * 2.f); size_t j = std::upper_bound(c.begin(), c.end(), yy) - c.begin(); if (!j || j >= c.size()) return a; const float side = std::min(f - i, i + 1 - f) * wide, end = std::min(yy - c[j - 1], c[j] - yy), k = wide * .16f; a.id = first[i] + (int)j - 1; a.wall = side < k && end < k ? std::max(0.f, k - hypotf(k - side, k - end)) : std::min(side, end); a.mid = seed[a.id]; return a; }
    float d1 = 1e18f; int cx = (int)floorf((x - x0) / cell), cy = (int)floorf((y - y0) / cell); auto each = [&](int r, auto fn) { for (int j = cy - r; j <= cy + r; j++) for (int i = cx - r; i <= cx + r; i++) if (i >= 0 && j >= 0 && i < nx && j < ny) for (int k : grid[(size_t)j * nx + i]) fn(k); }; each(2, [&](int k) { float dx = seed[k].x - x, dy = seed[k].y - y, d = dx * dx + dy * dy; if (d < d1) { d1 = d; a.id = k; } }); if (a.id < 0) return a; a.mid = seed[a.id]; V2 p{x, y}; float w = 1e9f; each(3, [&](int k) { if (k == a.id) return; V2 v = seed[k] - a.mid; float l = len(v); if (l < 1e-5f) return; float d = dot(a.mid + v * .5f - p, v * (1 / l)); if (d < w) { w = d; a.next = k; } }); a.wall = w; return a; }
 private: size_t cellAt(V2 p) const { int i = std::min(nx - 1, std::max(0, (int)((p.x - x0) / cell))), j = std::min(ny - 1, std::max(0, (int)((p.y - y0) / cell))); return (size_t)j * nx + i; } };
}  // namespace ht
