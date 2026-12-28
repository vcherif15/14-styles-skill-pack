// solid.hpp - describe a form with maths: a function that says how far a point is from the surface. Negative = inside.
#pragma once
#include "picture.hpp"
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
// distance to an open line of points, without the closing piece from the last point to the first
inline float path(V2 p, const vector<V2>& v) { float d = 1e18f; for (size_t i = 0; i + 1 < v.size(); i++) { V2 e = v[i + 1] - v[i], w = p - v[i], b = w - e * clamp(dot(w, e) / std::max(1e-12f, dot(e, e))); d = std::min(d, dot(b, b)); } return sqrtf(d); }
// turned on a lathe: bells, eggs, vessels, wheels. Outline as (radius, height), start and end on the axis (radius 0). The axis itself is not a wall
inline float lathe(V p, const vector<V2>& prof, float round = 0) { V2 q{hypotf(p.x, p.z), p.y}; float s = outline(q, prof); if (prof.size() > 2 && prof.front().x < 1e-4f && prof.back().x < 1e-4f) { float d = path(q, prof); s = s < 0 ? -d : d; } return s - round; }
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

// A turned form that is asked very often (bodies of cells, thousands of rays): the outline is measured once on a grid, the exact line only close to the surface.
// static Turned bell; bell.build(profile); then bell(p) instead of solid::lathe(p, profile)
class Turned {
 public:
  Turned() {} explicit Turned(vector<V2> profile, int res = 90) { build(std::move(profile), res); }
  void build(vector<V2> profile, int res = 90) { prof = std::move(profile); float r = 0, y0 = 1e9f, y1 = -1e9f; for (auto& p : prof) { r = std::max(r, p.x); y0 = std::min(y0, p.y); y1 = std::max(y1, p.y); } c = std::max(r, y1 - y0) / res; lo = {0, y0 - 3 * c}; nx = (int)(r / c) + 5; ny = (int)((y1 - y0) / c) + 8; g.resize((size_t)nx * ny); for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) g[(size_t)j * nx + i] = solid::lathe({i * c, lo.y + j * c, 0}, prof); }
  float operator()(V p) const { float r = hypotf(p.x, p.z), a = r / c, b = (p.y - lo.y) / c; float ax = clamp(a, 0, nx - 1.001f), by = clamp(b, 0, ny - 1.001f), out = hypotf(a - ax, b - by) * c; int i = (int)ax, j = (int)by; float u = ax - i, v = by - j; const float* q = &g[(size_t)j * nx + i]; float d = mix(mix(q[0], q[1], u), mix(q[nx], q[nx + 1], u), v); if (out > 0) return std::max(out, d - out); return fabsf(d) > 1.6f * c ? d - (d > 0 ? .5f : -.5f) * c : solid::lathe(p, prof); }
 private: vector<V2> prof; vector<float> g; V2 lo; float c = 1; int nx = 0, ny = 0;
};

struct Cam {
  V eye{0, 1, 8}, at{0, 1, 0}; float fov = 28, roll = 0;  // fov 20-30 = long lens, calm. 50+ = wide, dramatic
  bool flat = false;  // true = parallel rays, no perspective: nothing gets smaller with distance (technical views, belt scanners)
  static Cam orbit(V at, float dist, float yaw, float pitch, float fov = 28, float roll = 0) { V d{sinf(yaw * DEG) * cosf(pitch * DEG), sinf(pitch * DEG), cosf(yaw * DEG) * cosf(pitch * DEG)}; return {at + d * dist, at, fov, roll}; }
  void axes(V& f, V& r, V& u) const { f = norm(at - eye); V up = fabsf(f.y) > .999f ? V{0, 0, 1} : V{0, 1, 0}; r = norm(cross(f, up)); u = cross(r, f); float c = cosf(roll * DEG), s = sinf(roll * DEG); V r2 = r * c + u * s; u = u * c - r * s; r = r2; }
  // where a 3D point lands inside a page rectangle: for labels and arrows that stick to a thing
  V2 project(V p, float x = 0, float y = 0, float w = pageSize().x, float h = pageSize().y) const { V f, r, u; axes(f, r, u); V q = p - eye; float z = flat ? len(at - eye) : std::max(1e-4f, dot(q, f)), F = h * .5f / tanf(fov * .5f * DEG); return {x + w / 2 + F * dot(q, r) / z, y + h / 2 - F * dot(q, u) / z}; }
};

}  // namespace ht
