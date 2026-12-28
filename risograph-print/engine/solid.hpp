// solid.hpp - build a subject from solid forms, light it like a photographer, get a Tone to print.
// A form is a function that says how far a point is from the surface (a signed distance). Negative = inside.
#pragma once
#include "tone.hpp"
#if __has_include("mesh.hpp") && !defined(HT_NO_MESH)
#include "mesh.hpp"
#define HT_MESH 1
#endif
namespace ht {

struct Surf { float d = 1e9f; int m = -1; };  // distance and paint number

// ---------- forms. All sizes in your own units; keep the whole subject about 2 to 4 units tall
namespace solid {
inline float sphere(V p, float r) { return len(p) - r; }
inline float ellipsoid(V p, V r) { float k0 = len(V{p.x / r.x, p.y / r.y, p.z / r.z}), k1 = len(V{p.x / (r.x * r.x), p.y / (r.y * r.y), p.z / (r.z * r.z)}); return k1 > 1e-6f ? k0 * (k0 - 1) / k1 : -std::min(r.x, std::min(r.y, r.z)); }
inline float box(V p, V half, float round = 0) { V q = vabs(p) - half + V{round, round, round}; V m{std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)}; return len(m) + std::min(std::max(q.x, std::max(q.y, q.z)), 0.f) - round; }
inline float cylinder(V p, float r, float halfH, float round = 0) { float a = hypotf(p.x, p.z) - r + round, b = fabsf(p.y) - halfH + round; return std::min(std::max(a, b), 0.f) + hypotf(std::max(a, 0.f), std::max(b, 0.f)) - round; }  // stands on y
inline float torus(V p, float R, float r) { return hypotf(hypotf(p.x, p.z) - R, p.y) - r; }  // lies flat
inline float cone(V p, float r1, float r2, float halfH) { float q = hypotf(p.x, p.z), y = p.y, dr = r2 - r1; float cax = q - std::min(q, y < 0 ? r1 : r2), cay = fabsf(y) - halfH, t = clamp(((r2 - q) * -dr * -1 + (halfH - y) * 2 * halfH) / (dr * dr + 4 * halfH * halfH)); float cbx = q - r2 + dr * t, cby = y - halfH + 2 * halfH * t; float s = (cbx < 0 && cay < 0) ? -1.f : 1.f; return s * sqrtf(std::min(cax * cax + cay * cay, cbx * cbx + cby * cby)); }  // r1 below, r2 on top
inline float rod(V p, V a, V b, float ra, float rb) { V pa = p - a, ba = b - a; float h = clamp(dot(pa, ba) / std::max(1e-9f, dot(ba, ba))); return len(pa - ba * h) - mix(ra, rb, h); }  // a limb, thicker at one end
inline float plane(V p, float y = 0) { return p.y - y; }
// distance to a closed outline (2D), for turned and cut-out forms
inline float outline(V2 p, const vector<V2>& v) { float d = 1e18f, s = 1; size_t n = v.size(); for (size_t i = 0, j = n - 1; i < n; j = i++) { V2 e = v[j] - v[i], w = p - v[i], b = w - e * clamp(dot(w, e) / std::max(1e-12f, dot(e, e))); d = std::min(d, dot(b, b)); bool c1 = p.y >= v[i].y, c2 = p.y < v[j].y, c3 = e.x * w.y > e.y * w.x; if ((c1 && c2 && c3) || (!c1 && !c2 && !c3)) s = -s; } return s * sqrtf(d); }
// turned on a lathe: bottles, vases, bells, lamps, wheels. Outline as (radius, height), start and end on the axis (radius 0)
inline float lathe(V p, const vector<V2>& prof, float round = 0) { return outline({hypotf(p.x, p.z), p.y}, prof) - round; }
// cut from a board: gears, letters, signs, leaves. Outline in x, y; thickness along z
inline float board(V p, const vector<V2>& shape, float halfThick, float round = 0) { float a = outline({p.x, p.y}, shape) + round, b = fabsf(p.z) - halfThick + round; return std::min(std::max(a, b), 0.f) + hypotf(std::max(a, 0.f), std::max(b, 0.f)) - round; }

// joining and cutting
inline float melt(float a, float b, float k) { float h = std::max(k - fabsf(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }     // soft join, like clay
inline float cut(float a, float b) { return std::max(a, -b); }                                                                             // a without b
inline float cutSoft(float a, float b, float k) { return -melt(-a, b, k); }
inline float shell(float d, float t) { return fabsf(d) - t; }                                                                             // hollow
inline V mirrorX(V p) { p.x = fabsf(p.x); return p; }
inline V twist(V p, float degPerUnit) { return rotY(p, degPerUnit * p.y); }
inline V around(V p, int n) { float a = atan2f(p.z, p.x), s = TAU / n; a -= s * floorf(a / s + .5f); float r = hypotf(p.x, p.z); return {r * cosf(a), p.y, r * sinf(a)}; }  // n copies around y, build one on +x
}  // namespace solid
inline void add(Surf& s, float d, int paint) { if (d < s.d) { s.d = d; s.m = paint; } }
inline void addMelt(Surf& s, float d, int paint, float k) { int m = d < s.d ? paint : s.m; s.d = solid::melt(s.d, d, k); s.m = m; }

// A bent tube with changing thickness: arms, tentacles, ropes, cables, branches, snakes. Build once per frame, ask often
class Tube {
 public:
  Tube() {}
  Tube(const vector<V>& pts, float r0, float r1, int per = 6) { vector<V> q; int n = (int)pts.size(); for (int i = 0; i + 1 < n; i++) { V a = pts[std::max(0, i - 1)], b = pts[i], c = pts[i + 1], d = pts[std::min(n - 1, i + 2)]; for (int k = 0; k < per; k++) { float t = (float)k / per, t2 = t * t, t3 = t2 * t; q.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * t2 + (b * 3 - a - c * 3 + d) * t3) * .5f); } } q.push_back(pts.back());
    vector<float> r; for (size_t i = 0; i < q.size(); i++) r.push_back(mix(r0, r1, (float)i / (q.size() - 1))); set(q, r); }
  void set(const vector<V>& p, const vector<float>& r) { P = p; R = r; g.clear(); for (int a = 0; a + 1 < (int)P.size(); a += 4) { int b = std::min((int)P.size() - 1, a + 4); V c{}; for (int i = a; i <= b; i++) c = c + P[i]; c = c * (1.f / (b - a + 1)); float rad = 0; for (int i = a; i <= b; i++) rad = std::max(rad, len(P[i] - c) + R[i]); g.push_back({c, rad, a, b}); } }
  float operator()(V p, float far = 1e9f, float* along = nullptr) const { float best = far; float w = 0; for (auto& q : g) { float dB = len(p - q.c) - q.r; if (dB >= best) continue; for (int i = q.a; i < q.b; i++) { V pa = p - P[i], ba = P[i + 1] - P[i]; float h = clamp(dot(pa, ba) / std::max(1e-9f, dot(ba, ba))), d = len(pa - ba * h) - mix(R[i], R[i + 1], h); if (d < best) { best = d; w = (i + h) / (P.size() - 1); } } } if (along) *along = w; return best; }
  V at(float u) const { float x = clamp(u) * (P.size() - 1); int i = std::min((int)P.size() - 2, (int)x); return mix(P[i], P[i + 1], x - i); }
  V dir(float u) const { float x = clamp(u) * (P.size() - 1); int i = std::min((int)P.size() - 2, (int)x); return norm(P[i + 1] - P[i]); }
  // How much a point near the tube lies on one side: 1 exactly there, 0 beside, -1 opposite. For suckers, belly scales, treads: facing(p, along, {0,-1,0}) > .5f
  float facing(V p, float u, V side) const { V d = dir(u), q = p - at(u); q = q - d * dot(q, d); side = side - d * dot(side, d); return dot(norm(q), norm(side)); }
  float radius(float u) const { float x = clamp(u) * (P.size() - 1); int i = std::min((int)P.size() - 2, (int)x); return mix(R[i], R[i + 1], x - i); }
  vector<V> P; vector<float> R;
 private:
  struct G { V c; float r; int a, b; }; vector<G> g;
};

// Rolls the end of an arm, a tail or a fern into a spiral: gives the points for a Tube. axis is the line it rolls around
inline vector<V> rolled(vector<V> pts, V axis, float radius, float turns) {
  V p = pts.back(), d = norm(p - pts[pts.size() - 2]); axis = norm(axis - d * dot(axis, d)); int n = std::max(3, (int)(turns * 14)); for (int i = 1; i <= n; i++) { float r = radius * mix(1, .22f, (float)i / n), st = turns * TAU / n; d = rotAxis(d, axis, st / DEG); p = p + d * (r * st); pts.push_back(p); } return pts;
}

// Makes a slow form fast: measures it once per frame on a grid in the box lo..hi and asks the exact form only near its surface.
// static Fast f; f.build([](V p) { return slowDistance(p); }, {-2, 0, -1}, {2, 3, 1}); then use f(p) in Scene::solid
class Fast {
 public:
  void build(std::function<float(V)> exact, V lo_, V hi_, int res = 56) {
    fn = exact; lo = lo_; V s = hi_ - lo_; c = std::max(s.x, std::max(s.y, s.z)) / res; nx = (int)(s.x / c) + 2; ny = (int)(s.y / c) + 2; nz = (int)(s.z / c) + 2; hi = lo + V{(nx - 1) * c, (ny - 1) * c, (nz - 1) * c}; g.assign((size_t)nx * ny * nz, 0);
    rows(nz, [&](int z) { for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) g[((size_t)z * ny + y) * nx + x] = fn(lo + V{x * c, y * c, z * c}); });
  }
  float operator()(V p) const {
    V q{clamp(p.x, lo.x, hi.x), clamp(p.y, lo.y, hi.y), clamp(p.z, lo.z, hi.z)}; float out = len(p - q); V r = (q - lo) * (1 / c); int X = std::min(nx - 2, (int)r.x), Y = std::min(ny - 2, (int)r.y), Z = std::min(nz - 2, (int)r.z); float u = r.x - X, v = r.y - Y, w = r.z - Z; auto a = [&](int i, int j, int k) { return g[((size_t)(Z + k) * ny + Y + j) * nx + X + i]; };
    float d = mix(mix(mix(a(0, 0, 0), a(1, 0, 0), u), mix(a(0, 1, 0), a(1, 1, 0), u), v), mix(mix(a(0, 0, 1), a(1, 0, 1), u), mix(a(0, 1, 1), a(1, 1, 1), u), v), w);
    if (out > 0) return std::max(out, d - out) * .98f; return d > 1.8f * c ? d - .87f * c : fn(p); }
 private:
  std::function<float(V)> fn; V lo, hi; float c = 1; int nx = 0, ny = 0, nz = 0; vector<float> g;
};

// ---------- paint
struct Paint {
  Inks lit;             // recipe where the lamp shines
  Inks shade;           // recipe in the shadow. The engine moves softly from one to the other
  float hard = 0;      // 0 soft grain between light and shadow, 1 two flat areas with a clean border
  float gloss = 0;     // blank paper highlight, 0..1
  float shine = 40;    // small and sharp (200) or wide and soft (10)
  float rim = 0;       // light edge from behind, lifts dark things off a dark page
  bool flat = false;   // no light and shadow, prints lit as it is: small graphic parts, signs, eyes, buttons
  bool floor = false;  // only shows the shadow that falls on it: things stand on blank paper
  std::function<void(V p, V n, Paint&)> vary;  // change lit and shade per place: stripes, spots, labels
  Paint() {}
  Paint(Inks inLight, Inks inShade, float glossy = 0, float hardEdge = 0) : lit(inLight), shade(inShade), hard(hardEdge), gloss(glossy) {}
};

struct Light {
  V key{-.55f, .75f, .55f};   // direction TO the lamp (x right, y up, z to the camera)
  float soft = .12f;          // size of the lamp: 0 knife-sharp shadows, .3 cloudy day
  float power = 1, fill = .24f, ambient = .10f;  // fill comes from the camera side, ambient from everywhere
  V back{.7f, .45f, -.6f}; float backPower = .5f;
  float lo = .08f, hi = .78f; // under lo a place prints Paint::shade, over hi Paint::lit, between them grain
  float ao = 1;               // darkness in corners and gaps
  static Light side() { return {}; }
  static Light lamp(float deg, float height = .6f) { Light l; l.key = {sinf(deg * DEG), height, cosf(deg * DEG)}; return l; }  // turn the lamp around the subject. 0 = from the camera
  static Light noir() { Light l; l.key = {-.9f, .5f, .1f}; l.fill = .06f; l.ambient = .03f; l.soft = .04f; l.backPower = 1; return l; }
  static Light flash() { Light l; l.key = {-.15f, .3f, 1}; l.fill = .35f; l.ambient = .18f; l.soft = .03f; return l; }
  static Light below() { Light l; l.key = {-.25f, -.8f, .6f}; l.fill = .10f; l.ambient = .05f; return l; }
};

struct Cam {
  V eye{0, 1, 8}, at{0, 1, 0}; float fov = 28, roll = 0;  // fov 20-30 = long lens, calm. 50+ = wide, dramatic
  static Cam orbit(V at, float dist, float yaw, float pitch, float fov = 28, float roll = 0) { V d{sinf(yaw * DEG) * cosf(pitch * DEG), sinf(pitch * DEG), cosf(yaw * DEG) * cosf(pitch * DEG)}; return {at + d * dist, at, fov, roll}; }
  void axes(V& f, V& r, V& u) const { f = norm(at - eye); V up = fabsf(f.y) > .999f ? V{0, 0, 1} : V{0, 1, 0}; r = norm(cross(f, up)); u = cross(r, f); float c = cosf(roll * DEG), s = sinf(roll * DEG); V r2 = r * c + u * s; u = u * c - r * s; r = r2; }
  // where a 3D point lands inside a page rectangle: for labels and arrows that stick to a thing
  V2 project(V p, float x = 0, float y = 0, float w = pageSize().x, float h = pageSize().y) const { V f, r, u; axes(f, r, u); V q = p - eye; float z = std::max(1e-4f, dot(q, f)), F = h * .5f / tanf(fov * .5f * DEG); return {x + w / 2 + F * dot(q, r) / z, y + h / 2 - F * dot(q, u) / z}; }
};

struct Scene {
  std::function<Surf(V)> solid;  // your subject
  vector<Paint> paints;
#ifdef HT_MESH
  vector<Placed> models;         // free 3D models. mat = paint number, or -1 for the model's own light and dark
#endif
  float far = 40;
  bool hasGround = false; float groundY = 0;
  Inks shadow = ink(0, .8f);      // the recipe of the shadow on the ground. It prints over what is already there
  void ground(float y = 0) { hasGround = true; groundY = y; }  // blank paper that only shows the shadow. Better than a plane in solid
  void ground(float y, Inks shadowInk) { hasGround = true; groundY = y; shadow = shadowInk; }
  std::function<int(int model, int part)> pick;  // for 3D models: paint number for every part
  int paint(const Paint& p) { paints.push_back(p); return (int)paints.size() - 1; }
};

struct Render {
  float x = 0, y = 0, w = pageSize().x, h = pageSize().y;  // page rectangle
  float detail = .62f;                     // tone pixels per page unit. 1 for very small features
  float line = 0;                          // outline where one form passes in front of another, in page units (2 to 5)
  int lineDrum = -1;                       // which drum prints it, -1 = the darkest
  float gap = 0;                           // the same as a blank paper line (cut-out look)
  bool shadows = true;
};
inline float& quality() { static float q = 1; return q; }  // drafts render with less

namespace detail {
struct Hit { float t = 1e9f; int m = -1, part = 0, model = 0; V n{}; float ink = -1; bool ground = false, mesh = false; V from{}; float gloss = .25f; };
struct Tracer {
  const Scene& S; float eps;
  float march(V o, V d, float t, float tmax, int& m) const { if (!S.solid) return 1e9f; for (int i = 0; i < 128 && t < tmax; i++) { Surf s = S.solid(o + d * t); if (s.d < eps * (1 + .3f * t)) { m = s.m; return t; } t += s.d * .92f; } return 1e9f; }
  V normal(V p, float e) const { const V a{1, -1, -1}, b{-1, -1, 1}, c{-1, 1, -1}, d{1, 1, 1}; return norm(a * S.solid(p + a * e).d + b * S.solid(p + b * e).d + c * S.solid(p + c * e).d + d * S.solid(p + d * e).d); }
  bool hit(V o, V d, float t0, Hit& h) const { int m = -1; float t = march(o, d, t0, S.far, m); if (t < S.far) { h.t = t; h.m = m; h.n = normal(o + d * t, std::max(.0008f, .0006f * t)); }
#ifdef HT_MESH
    for (size_t i = 0; i < S.models.size(); i++) { auto& q = S.models[i]; MeshHit mh; V n; float ink; if (ht::hit(q, o, d, std::min(h.t, S.far), mh, n, ink) && mh.t < h.t) { h.t = mh.t; h.m = S.pick ? S.pick((int)i, mh.part) : q.mat; h.part = mh.part; h.model = (int)i; h.n = n; h.ink = ink; h.mesh = true; h.from = shadowPoint(q, mh, n); h.gloss = q.mesh->parts.empty() ? .25f : .8f * q.mesh->parts[mh.part].gloss; } }
#endif
    if (S.hasGround && d.y < -1e-4f) { float t = (S.groundY - o.y) / d.y; if (t > 0 && t < h.t && t < S.far) { h.t = t; h.m = -1; h.n = {0, 1, 0}; h.ground = true; } }
    return h.t < S.far; }
  float shadow(V p, V n, V l, float soft, const V* from = nullptr) const { V o = p + n * (.012f + eps); float r = 1; if (S.solid) { float t = .02f; const float w = std::max(.012f, soft * .8f); for (int i = 0; i < 90 && t < S.far; i++) { Surf s = S.solid(o + l * t); bool fl = s.m >= 0 && s.m < (int)S.paints.size() && S.paints[s.m].floor; if (!fl) r = std::min(r, s.d / (w * t)); if (r < -1) return 0; if (s.d > w * t * 2 && s.d > 3) break; t += clamp(fabsf(s.d) * .62f, .010f, 6.f); } r = std::max(r, -1.f); r = .25f * (1 + r) * (1 + r) * (2 - r); }
#ifdef HT_MESH
    if (!S.models.empty() && r > 0) { V a = norm(cross(fabsf(l.y) < .9f ? V{0, 1, 0} : V{1, 0, 0}, l)), b = cross(l, a); int n0 = soft > .02f ? 7 : 1; float s = 0; for (int i = 0; i < n0; i++) { float an = i * 2.39996f, ra = i ? soft * .5f * sqrtf(i / (float)n0) : 0; V dd = norm(l + a * (cosf(an) * ra) + b * (sinf(an) * ra)); bool bl = false; for (auto& q : S.models) if (ht::blocked(q, from ? *from : o, dd, S.far)) { bl = true; break; } if (!bl) s += 1; } r *= s / n0; }
#endif
    return clamp(r); }
  float ao(V p, V n, bool ground = false) const { float o = 0; if (S.solid) { float w = 1, s = 0; for (int i = 1; i <= 5; i++) { float h = .022f * i * i; s += (h - std::min(h, std::max(0.f, S.solid(p + n * h).d))) * w / h; w *= .72f; } o = s / 3.4f; }
#ifdef HT_MESH
    if (!S.models.empty()) { V a = norm(cross(fabsf(n.y) < .9f ? V{0, 1, 0} : V{1, 0, 0}, n)), b = cross(n, a); float s = 0; const int N = ground ? 26 : 10; for (int i = 0; i < N; i++) { float an = i * 2.39996f + .3f, u = (i + .5f) / N, ra = sqrtf(u); V dd = norm(a * (cosf(an) * ra) + b * (sinf(an) * ra) + n * sqrtf(1 - u)); for (auto& q : S.models) if (ht::blocked(q, p + n * .012f, dd, .25f + .85f * ((i * 7) % N) / N)) { s += 1; break; } } o = 1 - (1 - clamp(o)) * (1 - .9f * s / N); }
#endif
    return clamp(1 - o); }
};
}  // namespace detail

// Light it and work out how much of every ink each place needs. page.print() turns that into grain
inline Tone render(const Scene& S, const Cam& cam, const Light& L, const Render& O = {}) {
  const float D = O.detail * quality(); Tone T(std::max(8, (int)(O.w * D)), std::max(8, (int)(O.h * D)), 0); T.at(O.x, O.y, O.w, O.h); const int W = T.w, H = T.h; const size_t N1 = T.a.size(); T.z.assign(N1, 1e9f); T.l.assign(N1, 1); for (int d = 0; d < DRUMS; d++) T.on(d); vector<int> M(N1, -9);
  V f, r, u; cam.axes(f, r, u); const float F = H * .5f / tanf(cam.fov * .5f * DEG); const V key = norm(L.key), bk = norm(L.back), fil = norm(f * -1 + V{0, .25f, 0}); detail::Tracer tr{S, .0007f};
  // first look with a wide beam per tile, so rays start close to the subject
  const int TL = 8, tw = (W + TL - 1) / TL, th = (H + TL - 1) / TL; vector<float> start((size_t)tw * th, 0); const float spreadA = TL * .75f / F;
  if (S.solid) rows(th, [&](int j) { for (int i = 0; i < tw; i++) { V d = norm(f * F + r * (i * TL + TL * .5f - W * .5f) + u * (H * .5f - j * TL - TL * .5f)); float t = 0; for (int q = 0; q < 90 && t < S.far; q++) { float s = S.solid(cam.eye + d * t).d; if (s < t * spreadA * 1.1f + .004f) break; t += (s - t * spreadA) * .9f + .001f; } start[(size_t)j * tw + i] = std::max(0.f, t - .03f); } });
  struct Px { Inks c; float a, z, l; int m; };
  auto shade = [&](float X, float Y) { Px q{{}, 0, 1e9f, 1, -9}; V d = norm(f * F + r * (X - W * .5f) + u * (H * .5f - Y)); detail::Hit h; float t0 = start[(size_t)std::min(th - 1, (int)Y / TL) * tw + std::min(tw - 1, (int)X / TL)]; if (!tr.hit(cam.eye, d, t0, h)) return q;
    V p = cam.eye + d * h.t; static const Paint plain(blankPaper(), ink(0, .9f)); Paint own; const Paint* P = &plain; if (h.m >= 0 && h.m < (int)S.paints.size()) P = &S.paints[h.m]; const bool floor = h.ground || P->floor;
    if (!floor && P->vary) { own = *P; P->vary(p, h.n, own); P = &own; } q.z = h.t; q.m = h.m; if (h.mesh) q.m = 1000 + h.model * 256 + h.part;
    if (!floor && P->flat) { q.c = P->lit; q.a = 1; return q; }
    float nl = dot(h.n, key), sh = O.shadows && nl > 0 ? tr.shadow(p, h.n, key, L.soft, h.mesh ? &h.from : nullptr) : (nl > 0 ? 1.f : 0.f);
    if (floor) { float dark = (1 - sh) * .9f, ao = tr.ao(p, h.n, true); dark = std::max(dark, powf(1 - ao, 1.5f) * .95f * L.ao); dark *= smooth(S.far * .9f, S.far * .3f, h.t); q.c = S.shadow * dark; q.l = 1 - dark; q.a = dark > .035f; q.z = 1e8f; q.m = -5; return q; }
    float ao = mix(1.f, tr.ao(p, h.n), L.ao), l = L.power * .95f * std::max(0.f, nl) * sh + (L.fill * std::max(0.f, dot(h.n, fil) * .5f + .5f) + L.ambient * (.6f + .4f * h.n.y)) * ao * ao; if (h.ink >= 0) l *= mix(1.15f, .35f, h.ink);
    float s = smooth(L.lo, L.hi, l); s *= 1 - .85f * smooth(.55f, .05f, ao); if (P->hard > 0) s = mix(s, smooth(.47f, .53f, s), P->hard);
    float fr = powf(1 - fabsf(dot(h.n, d)), 3); float rl = std::max(P->rim, L.backPower * .25f) * fr * 2.2f * smooth(0, .5f, dot(h.n, bk)); s = std::max(s, clamp(rl) * .9f); q.c = mix(P->shade, P->lit, s);
    if (P->gloss > 0) { V hv = norm(key - d); float sp = powf(std::max(0.f, dot(h.n, hv)), P->shine) * sh; q.c = q.c * (1 - .97f * P->gloss * smooth(.3f, .62f, sp)); } q.l = s; q.a = 1; return q; };
  auto keep = [&](size_t i, const Px& q) { for (int d = 0; d < DRUMS; d++) T.c[d][i] = q.c.a[d]; T.a[i] = q.a; T.z[i] = q.z; T.l[i] = q.l; M[i] = q.m; };
  rows(H, [&](int y) { for (int x = 0; x < W; x++) keep((size_t)y * W + x, shade(x + .5f, y + .5f)); });
  // cleaner edges: look again, four times, where the picture changes
  vector<unsigned char> ed(N1, 0); rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; for (int s = 0; s < 4 && !ed[i]; s++) { int X = x + (s == 0) - (s == 1), Y = y + (s == 2) - (s == 3); if (X < 0 || Y < 0 || X >= W || Y >= H) continue; size_t j = (size_t)Y * W + X; bool diff = M[i] != M[j] || fabsf(T.a[i] - T.a[j]) > .5f || fabsf(T.z[i] - T.z[j]) > .03f * std::min(T.z[i], T.z[j]); for (int d = 0; d < DRUMS && !diff; d++) diff = fabsf(T.c[d][i] - T.c[d][j]) > .22f; if (diff) ed[i] = 1; } } });
  Tone T2 = T; rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; if (!ed[i]) continue; Inks s; float a = 0; for (int q = 0; q < 4; q++) { Px p = shade(x + .25f + .5f * (q & 1), y + .25f + .5f * (q >> 1)); for (int d = 0; d < DRUMS; d++) s.a[d] += p.c.a[d] * p.a; a += p.a; } if (a > 0) for (int d = 0; d < DRUMS; d++) T2.c[d][i] = s.a[d] / a; T2.a[i] = a / 4; } }); std::swap(T, T2);
  auto lines = [&](float width, bool nearSide) { vector<float> e(N1, 0); float R = std::max(1.f, width * D * .5f); int R1 = (int)ceilf(R); rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; if (M[i] == -9 && nearSide) continue; bool on = false; for (int j = -R1; j <= R1 && !on; j++) for (int q = -R1; q <= R1; q++) { if (q * q + j * j > R * R + .3f) continue; int X = x + q, Y = y + j; if (X < 0 || Y < 0 || X >= W || Y >= H) continue; size_t n = (size_t)Y * W + X; float dz = nearSide ? T.z[n] - T.z[i] : T.z[i] - T.z[n]; if (dz > .06f + .012f * std::min(T.z[i], T.z[n])) { on = true; break; } } if (on) e[i] = 1; } }); vector<float> o = e; rows(H, [&](int y) { for (int x = 0; x < W; x++) { auto g = [&](int a, int b) { return e[(size_t)std::min(H - 1, std::max(0, b)) * W + std::min(W - 1, std::max(0, a))]; }; o[(size_t)y * W + x] = .5f * g(x, y) + .125f * (g(x - 1, y) + g(x + 1, y) + g(x, y - 1) + g(x, y + 1)); } }); return o; };
  if (O.gap > 0) { vector<float> e = lines(O.gap, false); for (size_t i = 0; i < e.size(); i++) for (int d = 0; d < DRUMS; d++) T.c[d][i] *= 1 - smooth(.2f, .6f, e[i]); }
  T.tidy(); T.spread(3); if (O.line > 0) { T.e = lines(O.line, true); T.lineDrum = O.lineDrum; }
  return T;
}
}  // namespace ht
