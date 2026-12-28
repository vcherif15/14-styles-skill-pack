// solid.hpp - build a subject from solid forms, light it with one hard lamp, and cut the result into flat shapes.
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
constexpr int PAPER = -1;  // no opening here: the paper shows
struct Paint {
  int lit = PAPER;     // which ink prints where the lamp shines. PAPER = left out
  int shade = 0;       // which ink prints in the shadow. PAPER = left out
  float edge = .5f;    // where light turns into shadow. .3 less shadow, .7 more
  float gloss = 0;     // one hard paper highlight, 0..1 (shine says how small)
  float shine = 40;
  bool flat = false;   // no light and shadow, prints lit as it is: eyes, signs, stripes
  int under = PAPER;   // an earlier ink that also prints below this part. For a dark eye on a red head: under = RED, so the red card needs no hole there
  std::function<void(V p, V n, Paint&)> vary;  // change the inks per place: markings, stripes, letters
  Paint() {}
  Paint(int inkInLight, int inkInShade, float border = .5f) : lit(inkInLight), shade(inkInShade), edge(border) {}
};

struct Light {
  V key{-.55f, .75f, .55f};   // direction TO the lamp (x right, y up, z to the camera)
  float soft = .02f;          // size of the lamp. Keep it small: a stencil has no soft shadows
  float power = 1, fill = .24f, ambient = .10f;  // fill comes from the camera side, ambient from everywhere
  V back{.7f, .45f, -.6f}; float backPower = .5f;
  float lo = .05f, hi = .80f; // the light between these two is spread over 0..1, then Paint::edge cuts it
  float ao = .35f;            // darkness in corners and gaps
  static Light side() { return {}; }
  static Light lamp(float deg, float height = .6f) { Light l; l.key = {sinf(deg * DEG), height, cosf(deg * DEG)}; return l; }  // turn the lamp around the subject. 0 = from the camera
  static Light noir() { Light l; l.key = {-.9f, .5f, .1f}; l.fill = .06f; l.ambient = .03f; l.backPower = 1; return l; }
  static Light flash() { Light l; l.key = {-.15f, .3f, 1}; l.fill = .35f; l.ambient = .18f; return l; }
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
  int shadow = 0;                                        // ink of the shadow on the ground, PAPER = none
  void ground(float y = 0, int shadowInk = 0) { hasGround = true; groundY = y; shadow = shadowInk; }  // blank paper that only shows the shadow
  // Paper gaps that follow the form: give back the distance of a point to the next gap line, in scene units (big number = no gap)
  std::function<float(V p)> gaps; float gapWidth = 11;   // width in page units
  std::function<int(int model, int part)> pick;          // for 3D models: paint number for every part
  int paint(const Paint& p) { paints.push_back(p); return (int)paints.size() - 1; }
};

struct Render {
  float x = 0, y = 0, w = pageSize().x, h = pageSize().y;  // page rectangle
  float detail = .5f;                      // measured points per page unit. .8 for faces and hands
  float gap = 9;                           // paper line where one form passes in front of another, in page units. 0 = none
  float gapStep = .05f;                    // how much further back (in scene units) the thing behind must be to get that line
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
  float shadow(V p, V n, V l, float soft, const V* from = nullptr) const { V o = p + n * (.012f + eps); float r = 1; if (S.solid) { float t = .02f; const float w = std::max(.012f, soft * .8f); for (int i = 0; i < 90 && t < S.far; i++) { Surf s = S.solid(o + l * t); r = std::min(r, s.d / (w * t)); if (r < -1) return 0; if (s.d > w * t * 2 && s.d > 3) break; t += clamp(fabsf(s.d) * .62f, .010f, 6.f); } r = std::max(r, -1.f); r = .25f * (1 + r) * (1 + r) * (2 - r); }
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

// The lit picture before the knife: for every place the light, the thing, and the two inks it could get
struct Lit {
  int w = 0, h = 0; float X = 0, Y = 0, PW = 0, PH = 0, D = 1; vector<float> l, a, z, gap; vector<int> m; vector<signed char> lit, shade, under; vector<float> edge, share; vector<int> other;  // share: how much of this place belongs to its thing, the rest looks like the place other
  Field empty() const { Field f(X, Y, PW, PH, PW / w); f.w = w; f.h = h; f.v.assign((size_t)w * h, 0); return f; }
};
inline Lit look(const Scene& S, const Cam& cam, const Light& L, const Render& O = {}) {
  const float D = O.detail * quality(); Lit T; T.w = std::max(8, (int)(O.w * D)); T.h = std::max(8, (int)(O.h * D)); T.X = O.x; T.Y = O.y; T.PW = O.w; T.PH = O.h; T.D = D; const int W = T.w, H = T.h; const size_t N1 = (size_t)W * H; T.l.assign(N1, 1); T.a.assign(N1, 0); T.z.assign(N1, 1e9f); T.gap.assign(N1, 0); T.m.assign(N1, -9); T.lit.assign(N1, PAPER); T.shade.assign(N1, PAPER); T.under.assign(N1, PAPER); T.edge.assign(N1, .5f); T.share.assign(N1, 1); T.other.assign(N1, -1);
  V f, r, u; cam.axes(f, r, u); const float F = H * .5f / tanf(cam.fov * .5f * DEG); const V key = norm(L.key), fil = norm(f * -1 + V{0, .25f, 0}); detail::Tracer tr{S, .0007f};
  const int TL = 8, tw = (W + TL - 1) / TL, th = (H + TL - 1) / TL; vector<float> start((size_t)tw * th, 0); const float spreadA = TL * .75f / F;  // first look with a wide beam per tile, so rays start close to the subject
  if (S.solid) rows(th, [&](int j) { for (int i = 0; i < tw; i++) { V d = norm(f * F + r * (i * TL + TL * .5f - W * .5f) + u * (H * .5f - j * TL - TL * .5f)); float t = 0; for (int q = 0; q < 90 && t < S.far; q++) { float s = S.solid(cam.eye + d * t).d; if (s < t * spreadA * 1.1f + .004f) break; t += (s - t * spreadA) * .9f + .001f; } start[(size_t)j * tw + i] = std::max(0.f, t - .03f); } });
  rows(H, [&](int y) { for (int x = 0; x < W; x++) { const size_t i = (size_t)y * W + x; V d = norm(f * F + r * (x + .5f - W * .5f) + u * (H * .5f - y - .5f)); detail::Hit h; if (!tr.hit(cam.eye, d, start[(size_t)(y / TL) * tw + x / TL], h)) continue; V p = cam.eye + d * h.t; T.z[i] = h.t; T.m[i] = h.mesh ? 1000 + h.model * 256 + h.part : h.m; T.a[i] = 1;
      float nl = dot(h.n, key), sh = O.shadows && nl > 0 ? tr.shadow(p, h.n, key, L.soft, h.mesh ? &h.from : nullptr) : (nl > 0 ? 1.f : 0.f);
      if (h.ground) { T.m[i] = -5; T.z[i] = 1e8f; T.l[i] = sh; T.lit[i] = PAPER; T.shade[i] = (signed char)S.shadow; T.a[i] = S.shadow >= 0; if (h.t > S.far * .8f) T.a[i] = 0; continue; }
      static const Paint plain; Paint own; const Paint* P = &plain; if (h.m >= 0 && h.m < (int)S.paints.size()) P = &S.paints[h.m]; if (P->vary) { own = *P; P->vary(p, h.n, own); P = &own; } T.lit[i] = (signed char)P->lit; T.shade[i] = (signed char)(P->flat ? P->lit : P->shade); T.edge[i] = P->edge; T.under[i] = (signed char)P->under;
      float ao = mix(1.f, tr.ao(p, h.n), L.ao), l = L.power * .95f * std::max(0.f, nl) * sh + (L.fill * std::max(0.f, dot(h.n, fil) * .5f + .5f) + L.ambient * (.6f + .4f * h.n.y)) * ao; if (h.ink >= 0) l *= mix(1.15f, .35f, h.ink); l = clamp((l - L.lo) / (L.hi - L.lo)); if (P->gloss > 0) { V hv = norm(key - d); if (powf(std::max(0.f, dot(h.n, hv)), P->shine) * sh > .55f) { T.lit[i] = PAPER; l = 1; } } T.l[i] = P->flat ? 1 : l;
      if (S.gaps) { float px = S.gaps(p) * F / std::max(.01f, dot(p - cam.eye, f)); T.gap[i] = clamp(.5f + S.gapWidth * .5f * D - px); } } });
  // clean outlines: where two things meet, eight more looks tell how much of the place each one gets
  rows(H, [&](int y) { for (int x = 0; x < W; x++) { const int i = y * W + x; int o = -1; const int nb[4] = {x + 1 < W ? i + 1 : -1, x > 0 ? i - 1 : -1, y + 1 < H ? i + W : -1, y > 0 ? i - W : -1}; for (int j : nb) if (j >= 0 && T.m[j] != T.m[i]) { o = j; break; } if (o < 0 || T.m[i] == -5 || (T.m[o] == -5 && T.m[i] == -9)) continue; int in = 0; for (int q = 0; q < 8; q++) { V d = norm(f * F + r * (x + (q + .5f) / 8 - W * .5f) + u * (H * .5f - y - ((q * 5 + 2) % 8 + .5f) / 8)); detail::Hit h; bool on = tr.hit(cam.eye, d, start[(size_t)(y / TL) * tw + x / TL], h); int m = !on ? -9 : h.ground ? -5 : h.mesh ? 1000 + h.model * 256 + h.part : h.m; in += m == T.m[i]; } T.share[i] = in / 8.f; T.other[i] = o; } });
  // a calm border between light and shadow: average the light on the same thing only
  const int R = std::max(1, (int)(4 * D + .5f)); vector<float> t(N1); for (int pass = 0; pass < 2; pass++) { rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; float s = 0, n = 0; for (int k = -R; k <= R; k++) { int X = x + k; if (X < 0 || X >= W) continue; size_t j = (size_t)y * W + X; if (T.m[j] != T.m[i]) continue; s += T.l[j]; n++; } t[i] = s / n; } }); rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; float s = 0, n = 0; for (int k = -R; k <= R; k++) { int Y = y + k; if (Y < 0 || Y >= H) continue; size_t j = (size_t)Y * W + x; if (T.m[j] != T.m[i]) continue; s += t[j]; n++; } T.l[i] = s / n; } }); }
  if (O.gap > 0) { const float Rg = std::max(1.f, O.gap * D * .5f); const int R1 = (int)ceilf(Rg); vector<float> g(N1, 0); rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; if (T.m[i] < 0 && T.m[i] != -5) continue; float best = 0; for (int j = -R1; j <= R1; j++) for (int q = -R1; q <= R1; q++) { float dd = hypotf((float)q, (float)j); if (dd > Rg + .5f) continue; int X = x + q, Y = y + j; if (X < 0 || Y < 0 || X >= W || Y >= H) continue; size_t n = (size_t)Y * W + X; if (T.m[n] < 0 || T.z[n] > 1e7f) continue; if (T.z[i] - T.z[n] > O.gapStep + .010f * T.z[n]) best = std::max(best, clamp(Rg + .5f - dd)); } g[i] = best; } }); for (size_t i = 0; i < N1; i++) T.gap[i] = std::max(T.gap[i], g[i]); }
  return T;
}
// THE KNIFE for lit forms: one card per ink. A darker ink that is printed later sits on top of the light one, so no white line
// shows when the cards slip a little. card.at(k) belongs to ink k
struct Cards : vector<Stencil> {
  Lit from; Shape body;  // body: the outline of the whole subject, for figure and ground
  Cards& bridgeAll(const Bridges& b) { for (auto& s : *this) s = bridge(s.open, b); return *this; }
};
inline Cards knifeWork(const Lit& T, int inks, const Cut& c = {}) {
  Cards out; out.resize(inks); out.from = T; const size_t N = T.l.size(); const float wd = .05f;
  auto open = [&](size_t i, int k) { if (T.a[i] < .5f) return 0.f; float s = T.shade[i] == T.lit[i] ? 0.f : smooth(T.edge[i] + wd, T.edge[i] - wd, T.l[i]), v = 0; if (T.lit[i] == k) v = T.shade[i] > k ? 1 : 1 - s; if (T.shade[i] == k && T.shade[i] != T.lit[i]) v = std::max(v, s); if (T.under[i] == k) v = 1; return v * (1 - T.gap[i]); };
  for (int k = 0; k < inks; k++) { Field f = T.empty(); std::atomic<bool> any{false}; rows(T.h, [&](int y) { bool some = false; for (int x = 0; x < T.w; x++) { size_t i = (size_t)y * T.w + x; float v = open(i, k); if (T.other[i] >= 0) v = mix(open((size_t)T.other[i], k), v, T.share[i]); if (v > .5f) some = true; f.v[i] = v; } if (some) any = true; }); if (!any) continue; f.blur(1 / T.D); out[k] = Stencil(trace(f, c)); }
  Field b = T.empty(); auto in = [&](size_t i) { return T.a[i] > .5f && T.z[i] < 1e7f ? 1.f : 0.f; }; for (size_t i = 0; i < N; i++) b.v[i] = T.other[i] >= 0 ? mix(in((size_t)T.other[i]), in(i), T.share[i]) : in(i); b.blur(1 / T.D); out.body = trace(b, c); return out;
}
inline Cards render(const Scene& S, const Cam& cam, const Light& L, int inks, const Render& O = {}, const Cut& c = {}) { return knifeWork(look(S, cam, L, O), inks, c); }
}  // namespace ht
