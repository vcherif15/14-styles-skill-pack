// form.hpp - closed surfaces. A ray must be able to go in and come out again, so every form here is watertight.
// Sizes are in centimetres: then the absorption numbers of the materials are true.
#pragma once
#include "solid.hpp"
#include "shape.hpp"
#include "mesh.hpp"
#include <deque>
#include <unordered_map>
namespace ht {

// Where a thing is and how it is turned. Read a chain from left to right: At().move({0,10,0}).turnY(30) = go there, then turn on the spot
struct At {
  V x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, p;
  V dir(V q) const { return x * q.x + y * q.y + z * q.z; }
  V operator()(V q) const { return dir(q) + p; }
  At operator*(const At& o) const { return {dir(o.x), dir(o.y), dir(o.z), (*this)(o.p)}; }
  At move(V q) const { At a; a.p = q; return *this * a; }
  At move(float a, float b, float c) const { return move(V{a, b, c}); }
  At turnX(float d) const { At a; a.y = rotX(a.y, d); a.z = rotX(a.z, d); return *this * a; }
  At turnY(float d) const { At a; a.x = rotY(a.x, d); a.z = rotY(a.z, d); return *this * a; }
  At turnZ(float d) const { At a; a.x = rotZ(a.x, d); a.y = rotZ(a.y, d); return *this * a; }
  At turn(V axis, float d) const { At a; a.x = rotAxis(a.x, axis, d); a.y = rotAxis(a.y, axis, d); a.z = rotAxis(a.z, axis, d); return *this * a; }
  At size(float s) const { return size(V{s, s, s}); }
  At size(V s) const { At a; a.x = a.x * s.x; a.y = a.y * s.y; a.z = a.z * s.z; return *this * a; }
  At inverse() const { V a = cross(y, z), b = cross(z, x), c = cross(x, y); float d = 1 / dot(x, a); a = a * d; b = b * d; c = c * d; At r; r.x = {a.x, b.x, c.x}; r.y = {a.y, b.y, c.y}; r.z = {a.z, b.z, c.z}; r.p = -r.dir(p); return r; }
  // stands between two points: its y axis goes from a to b. For screws, bolts, bones, handles
  static At between(V a, V b, V side = {0, 0, 1}) { At r; r.y = norm(b - a); V s = side - r.y * dot(side, r.y); if (len(s) < 1e-4f) s = fabsf(r.y.x) < .9f ? V{1, 0, 0} - r.y * r.y.x : V{0, 0, 1} - r.y * r.y.z; r.z = norm(s); r.x = cross(r.y, r.z); r.p = a; return r; }
};

struct Form {
  vector<V> P, N; vector<uint32_t> T; string name; bool sheet = false;  // sheet: an open surface (cloth, leaf, foil). Only its wall counts
  int open = 0;                                                         // edges without a neighbour: a ray can slip out there
  void tri(uint32_t a, uint32_t b, uint32_t c) { T.push_back(a); T.push_back(b); T.push_back(c); }
  float volume() const { double v = 0; for (size_t i = 0; i < T.size(); i += 3) v += dot(P[T[i]], cross(P[T[i + 1]], P[T[i + 2]])); return (float)(v / 6); }  // cubic centimetres
  void box(V& lo, V& hi) const { lo = {1e9f, 1e9f, 1e9f}; hi = {-1e9f, -1e9f, -1e9f}; for (V p : P) { lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; } }
  Form& normals() & { N.assign(P.size(), V{}); for (size_t i = 0; i < T.size(); i += 3) { V n = cross(P[T[i + 1]] - P[T[i]], P[T[i + 2]] - P[T[i]]); for (int k = 0; k < 3; k++) N[T[i + k]] = N[T[i + k]] + n; } for (auto& n : N) n = norm(n); return *this; }
  Form& outward() & { if (volume() < 0) for (size_t i = 0; i < T.size(); i += 3) std::swap(T[i + 1], T[i + 2]); return normals(); }
  Form& place(const At& a) & { bool flip = dot(a.x, cross(a.y, a.z)) < 0; for (V& p : P) p = a(p); if (flip) for (size_t i = 0; i < T.size(); i += 3) std::swap(T[i + 1], T[i + 2]); return normals(); }
  Form& bend(const std::function<V(V)>& fn) & { for (V& p : P) p = fn(p); return normals(); }                                      // move every point: warp, twist, squash
  Form& add(const Form& o, const At& a = {}) & { uint32_t k = (uint32_t)P.size(); Form q = o; q.place(a); P.insert(P.end(), q.P.begin(), q.P.end()); N.insert(N.end(), q.N.begin(), q.N.end()); for (auto t : q.T) T.push_back(t + k); sheet = sheet || o.sheet; return *this; }
  Form& hollow(float wall) & { size_t n = P.size(), m = T.size(); for (size_t i = 0; i < n; i++) { P.push_back(P[i] - N[i] * wall); N.push_back(-N[i]); } for (size_t i = 0; i < m; i += 3) tri(T[i] + (uint32_t)n, T[i + 2] + (uint32_t)n, T[i + 1] + (uint32_t)n); return *this; }  // a real inner surface. For round forms without sharp corners
  Form& call(const string& s) & { name = s; return *this; }
  // the same on a form that was only just made: form::box(1, 2, 3).bend(..).call("lid")
  Form normals() && { normals(); return std::move(*this); }
  Form outward() && { outward(); return std::move(*this); }
  Form place(const At& a) && { place(a); return std::move(*this); }
  Form bend(const std::function<V(V)>& fn) && { bend(fn); return std::move(*this); }
  Form add(const Form& o, const At& a = {}) && { add(o, a); return std::move(*this); }
  Form hollow(float wall) && { hollow(wall); return std::move(*this); }
  Form call(const string& s) && { call(s); return std::move(*this); }
};

namespace form {
inline Form grid(int nu, int nv, bool wrapU, const std::function<V(int, int)>& at) {  // rows of points joined to a surface, with flat caps at the first and last row when wrapU
  Form f; for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) f.P.push_back(at(i, j)); const int m = wrapU ? nu : nu - 1;
  for (int j = 0; j + 1 < nv; j++) for (int i = 0; i < m; i++) { uint32_t a = j * nu + i, b = j * nu + (i + 1) % nu, c = a + nu, d = b + nu; f.tri(a, c, b); f.tri(b, c, d); }
  if (wrapU) for (int e = 0; e < 2; e++) { int j = e ? nv - 1 : 0; V c{}; for (int i = 0; i < nu; i++) c = c + f.P[j * nu + i] * (1.f / nu); uint32_t q = (uint32_t)f.P.size(); f.P.push_back(c); for (int i = 0; i < nu; i++) { uint32_t a = j * nu + i, b = j * nu + (i + 1) % nu; e ? f.tri(a, q, b) : f.tri(a, b, q); } }
  if (wrapU) return f.outward(); f.sheet = true; return f.normals();
}
inline Form ellipsoid(V r, int n = 40) { const int k = n / 2; return grid(n, k, true, [=](int i, int j) { float a = TAU * i / n, b = PI * ((j + .5f) / k - .5f); return V{r.x * cosf(a) * cosf(b), r.y * sinf(b), r.z * sinf(a) * cosf(b)}; }); }
inline Form sphere(float r, int n = 40) { return ellipsoid({r, r, r}, n); }
// width, height, depth, and how round the edges are
inline Form box(float w, float h, float d, float round = .02f, int n = 24) { round = std::min(round, .49f * std::min(w, std::min(h, d))); const V q{w / 2 - round, h / 2 - round, d / 2 - round}; const int k = n / 2; return grid(n, k, true, [=](int i, int j) { float a = TAU * (i + .5f) / n, b = PI * ((j + .5f) / k - .5f); V s{cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)}; return V{(s.x > 0 ? q.x : -q.x) + s.x * round, (s.y > 0 ? q.y : -q.y) + s.y * round, (s.z > 0 ? q.z : -q.z) + s.z * round}; }); }
// turned on a lathe: (radius, height) from bottom to top. A profile that goes up outside and down inside gives a real hollow vessel
inline Form lathe(const vector<V2>& q, int n = 56) { Form f = grid(n, (int)q.size(), true, [&](int i, int j) { float a = TAU * i / n; return V{q[j].x * cosf(a), q[j].y, q[j].x * sinf(a)}; }); return f; }
inline Form cylinder(float r, float h, float round = .02f, int n = 40) { round = std::min(round, .45f * std::min(r, h)); return lathe({{r - round, 0}, {r, round}, {r, h - round}, {r - round, h}}, n); }   // stands on y = 0
inline Form cone(float r1, float r2, float h, int n = 40) { return lathe({{r1, 0}, {r2, h}}, n); }
inline Form pipe(float r, float wall, float h, int n = 44) { Form f; const V2 q[4] = {{r, 0}, {r, h}, {r - wall, h}, {r - wall, 0}}; for (auto& c : q) for (int i = 0; i < n; i++) f.P.push_back({c.x * cosf(TAU * i / n), c.y, c.x * sinf(TAU * i / n)}); for (int j = 0; j < 4; j++) for (int i = 0; i < n; i++) { uint32_t a = j * n + i, b = j * n + (i + 1) % n, c = (j + 1) % 4 * n + i, d = (j + 1) % 4 * n + (i + 1) % n; f.tri(a, c, b); f.tri(b, c, d); } return f.outward(); }  // open at both ends
// a round thing along points: wire, rope, handle, stem, finger. r may change: pass a function of 0..1
inline Form tube(const vector<V>& q, const std::function<float(float)>& r, bool ring = false, int n = 12) {
  Form f; const int k = (int)q.size(); V up{.31f, .87f, .38f}; for (int j = 0; j < k; j++) { V t = norm(ring ? q[(j + 1) % k] - q[(j + k - 1) % k] : q[std::min(k - 1, j + 1)] - q[std::max(0, j - 1)]); if (fabsf(dot(norm(up), t)) > .98f) up = {t.y, t.z, t.x}; V x = norm(cross(up, t)); up = cross(t, x); float R = r(k > 1 ? (float)j / (k - 1) : 0); for (int i = 0; i < n; i++) { float a = TAU * i / n; f.P.push_back(q[j] + (x * cosf(a) + up * sinf(a)) * R); } }
  for (int j = 0; j < (ring ? k : k - 1); j++) for (int i = 0; i < n; i++) { uint32_t a = j * n + i, b = j * n + (i + 1) % n, c = (j + 1) % k * n + i, d = (j + 1) % k * n + (i + 1) % n; f.tri(a, b, c); f.tri(b, d, c); }
  if (!ring) for (int e = 0; e < 2; e++) { int j = e ? k - 1 : 0; uint32_t c = (uint32_t)f.P.size(); f.P.push_back(q[j]); for (int i = 0; i < n; i++) e ? f.tri(j * n + i, j * n + (i + 1) % n, c) : f.tri(j * n + (i + 1) % n, j * n + i, c); } return f.outward();
}
inline Form tube(const vector<V>& q, float r, bool ring = false, int n = 12) { return tube(q, [r](float) { return r; }, ring, n); }
inline vector<V> smoothPath(const vector<V>& q, int per = 8) { vector<V> o; int n = (int)q.size(); for (int i = 0; i + 1 < n; i++) { V a = q[std::max(0, i - 1)], b = q[i], c = q[i + 1], d = q[std::min(n - 1, i + 2)]; for (int k = 0; k < per; k++) { float t = (float)k / per, t2 = t * t, t3 = t2 * t; o.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * t2 + (b * 3 - a - c * 3 + d) * t3) * .5f); } } o.push_back(q.back()); return o; }
inline Form torus(float R, float r, int n = 48, int k = 12) { vector<V> q; for (int i = 0; i < n; i++) q.push_back({R * cosf(TAU * i / n), 0, R * sinf(TAU * i / n)}); return tube(q, r, true, k); }  // lies flat
inline Form spring(float R, float wire, float turns, float h, int per = 22) { vector<V> q; int n = std::max(4, (int)(turns * per)); for (int i = 0; i <= n; i++) { float u = (float)i / n, a = u * turns * TAU; q.push_back({R * cosf(a), h * u, R * sinf(a)}); } return tube(q, wire, false, 8); }
// cut from a board, y goes UP. Holes: use extrude() with a Shape
inline Form extrude(const Shape& s, float depth, float up = -1) {  // up = -1: page shapes and letters, where y goes down. Holes work when their outline runs the other way round (letters and shape::ring do)
  Form f; const float d = depth / 2; for (auto& l : s.loops) { uint32_t b = (uint32_t)f.P.size(), n = (uint32_t)l.size(); if (n < 3) continue; for (int e = 0; e < 4; e++) for (auto& p : l) { f.P.push_back({p.x, p.y * up, e & 1 ? d : -d}); f.N.push_back({}); }
    for (uint32_t i = 0; i < n; i++) { uint32_t j = (i + 1) % n; f.tri(b + i, b + j, b + n + i); f.tri(b + j, b + n + j, b + n + i); if (i > 0 && j > 0) { f.tri(b + 2 * n, b + 2 * n + j, b + 2 * n + i); f.tri(b + 3 * n, b + 3 * n + i, b + 3 * n + j); } } }  // the lids are signed fans: pieces that lie outside the outline cancel out exactly
  float v = f.volume(); if (v < 0) for (size_t i = 0; i < f.T.size(); i += 3) std::swap(f.T[i + 1], f.T[i + 2]); size_t at = 0; for (auto& l : s.loops) { size_t n = l.size(); if (n < 3) continue; for (size_t i = 0; i < n; i++) { V2 a = l[(i + n - 1) % n], c = l[(i + 1) % n]; V t = norm(V{c.x - a.x, (c.y - a.y) * up, 0}); V nn{t.y, -t.x, 0}; f.N[at + i] = f.N[at + n + i] = nn; f.N[at + 2 * n + i] = {0, 0, -1}; f.N[at + 3 * n + i] = {0, 0, 1}; } at += 4 * n; } return f;
}
inline Form board(const vector<V2>& outline, float depth) { return extrude(Shape{{outline}}, depth, 1); }
inline Form letters(const Font& f, const string& s, float size, float depth) { TextStyle st; st.size = size; st.align = Align::Center; return extrude(layout(f, s, 0, 0, st).all(), depth); }  // solid words, for example lead letters on a film
inline Form gear(float r, int teeth, float depth, float hole = 0, float tooth = .16f) { vector<V2> q; for (int i = 0; i < teeth * 4; i++) { float a = TAU * (i + .5f) / (teeth * 4), R = i % 4 < 2 ? r : r * (1 - tooth); q.push_back({R * cosf(a), R * sinf(a)}); } Shape s{{q}}; if (hole > 0) { Shape h = shape::circle(0, 0, hole); std::reverse(h.loops[0].begin(), h.loops[0].end()); s.add(h); } return extrude(s, depth, 1); }
// a screw with a real thread. Head at the top (y = 0), tip at y = -length. head: 0 countersunk, 1 round
inline Form screw(float r, float length, int head = 0) {
  const float pitch = r * .62f; const int n = 24, m = std::max(24, (int)(length / pitch * 10)); Form f = grid(n, m, true, [=](int i, int j) { float y = -length + length * j / (m - 1), a = TAU * i / n, tip = smooth(-length, -length + r * 2.6f, y), w = y / pitch - a / TAU; w -= floorf(w); float R = r * (.72f + .28f * (1 - fabsf(2 * w - 1))) * mix(.12f, 1, tip); if (y > -length * .22f) R = mix(R, r * .86f, smooth(-length * .22f, -length * .16f, y)); return V{R * cosf(a), y, R * sinf(a)}; });
  f.add(head ? lathe({{r * 1.9f, 0}, {r * 1.8f, r * .7f}, {r * 1.1f, r * 1.25f}, {0, r * 1.4f}}, 28) : lathe({{r * .8f, -r * .9f}, {r * 1.95f, 0}, {r * 1.95f, r * .22f}, {0, r * .22f}}, 28)); return f; }
inline Form nail(float r, float length) { return lathe({{0, -length}, {r, -length + r * 3}, {r, -r * .5f}, {r * 2.2f, 0}, {r * 2.2f, r * .6f}, {0, r * .6f}}, 20); }
// open surface from a formula, u and v 0..1: cloth, leaves, petals, foil, paper. Its thickness comes from Mat::thin()
inline Form sheet(const std::function<V(float, float)>& fn, int nu = 40, int nv = 40) { return grid(nu, nv, false, [&](int i, int j) { return fn((float)i / (nu - 1), (float)j / (nv - 1)); }); }

// Any form from solid.hpp as a closed surface (surface nets). lo, hi: a box around it. res: cells along the longest side, 60 to 200
inline Form solid(const std::function<float(V)>& d, V lo, V hi, int res = 96) {
  V s = hi - lo; const float c = std::max(s.x, std::max(s.y, s.z)) / res; lo = lo - V{c, c, c} * 1.5f; hi = hi + V{c, c, c} * 1.5f; s = hi - lo; const int nx = (int)(s.x / c) + 2, ny = (int)(s.y / c) + 2, nz = (int)(s.z / c) + 2; const size_t sx = 1, sy = nx, sz = (size_t)nx * ny; vector<float> g(sz * nz);
  rows(nz, [&](int z) { for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) { bool rim = !x || !y || !z || x == nx - 1 || y == ny - 1 || z == nz - 1; float v = d(lo + V{x * c, y * c, z * c}); g[z * sz + y * sy + x] = rim ? std::max(v, c * .5f) : v; } });
  Form f; vector<int> id(g.size(), -1); const int cx[8] = {0, 1, 0, 1, 0, 1, 0, 1}, cy[8] = {0, 0, 1, 1, 0, 0, 1, 1}, cz[8] = {0, 0, 0, 0, 1, 1, 1, 1}, ea[12] = {0, 2, 4, 6, 0, 1, 4, 5, 0, 1, 2, 3}, eb[12] = {1, 3, 5, 7, 2, 3, 6, 7, 4, 5, 6, 7};
  for (int z = 0; z + 1 < nz; z++) for (int y = 0; y + 1 < ny; y++) for (int x = 0; x + 1 < nx; x++) { size_t q = z * sz + y * sy + x; float v[8]; int in = 0; for (int k = 0; k < 8; k++) { v[k] = g[q + cx[k] * sx + cy[k] * sy + cz[k] * sz]; in += v[k] < 0; } if (!in || in == 8) continue; V p{}; int n = 0; for (int e = 0; e < 12; e++) { int a = ea[e], b = eb[e]; if ((v[a] < 0) == (v[b] < 0)) continue; float t = v[a] / (v[a] - v[b]); p = p + V{mix((float)cx[a], (float)cx[b], t), mix((float)cy[a], (float)cy[b], t), mix((float)cz[a], (float)cz[b], t)}; n++; } id[q] = (int)f.P.size(); f.P.push_back(lo + (V{(float)x, (float)y, (float)z} + p * (1.f / n)) * c); }
  auto quad = [&](size_t a, size_t b, size_t e, size_t h, bool flip) { uint32_t A = id[a], B = id[b], C = id[e], D = id[h]; if (flip) std::swap(B, D); f.tri(A, B, C); f.tri(A, C, D); };
  for (int z = 1; z + 1 < nz; z++) for (int y = 1; y + 1 < ny; y++) for (int x = 1; x + 1 < nx; x++) { size_t q = z * sz + y * sy + x; bool i0 = g[q] < 0; if (i0 != (g[q + sx] < 0)) quad(q - sy - sz, q - sz, q, q - sy, !i0); if (i0 != (g[q + sy] < 0)) quad(q - sx - sz, q - sx, q, q - sz, !i0); if (i0 != (g[q + sz] < 0)) quad(q - sx - sy, q - sy, q, q - sx, !i0); }
  // two steps onto the true surface, normals from the formula
  f.N.resize(f.P.size()); const float e = c * .25f; rows((int)f.P.size(), [&](int i) { auto n = [&](V p) { return norm(V{d(p + V{e, 0, 0}) - d(p - V{e, 0, 0}), d(p + V{0, e, 0}) - d(p - V{0, e, 0}), d(p + V{0, 0, e}) - d(p - V{0, 0, e})}); }; V p = f.P[i], m = n(p); for (int k = 0; k < 2; k++) { p = p - m * clamp(d(p), -c * .6f, c * .6f); m = n(p); } f.P[i] = p; f.N[i] = m; });
  if (f.volume() < 0) for (size_t i = 0; i < f.T.size(); i += 3) std::swap(f.T[i + 1], f.T[i + 2]); return f;
}

// Repairs a surface that comes from a file: joins equal points, turns every closed piece to the outside (holes inside a piece stay holes), counts open edges
inline Form& repair(Form& f) {
  V lo, hi; f.box(lo, hi); const float e = std::max(1e-6f, len(hi - lo) * 1e-5f); struct K { int64_t a, b, c; bool operator==(const K& o) const { return a == o.a && b == o.b && c == o.c; } }; struct H { size_t operator()(const K& k) const { return (size_t)(k.a * 73856093ll ^ k.b * 19349663ll ^ k.c * 83492791ll); } };
  std::unordered_map<K, uint32_t, H> at; at.reserve(f.P.size()); vector<uint32_t> to(f.P.size()); vector<V> P; for (size_t i = 0; i < f.P.size(); i++) { V p = f.P[i]; K k{(int64_t)llroundf(p.x / e), (int64_t)llroundf(p.y / e), (int64_t)llroundf(p.z / e)}; auto r = at.insert({k, (uint32_t)P.size()}); if (r.second) P.push_back(p); to[i] = r.first->second; }
  vector<uint32_t> T; for (size_t i = 0; i + 2 < f.T.size(); i += 3) { uint32_t a = to[f.T[i]], b = to[f.T[i + 1]], c = to[f.T[i + 2]]; if (a != b && b != c && a != c) { T.push_back(a); T.push_back(b); T.push_back(c); } } f.P = P; f.T = T;
  vector<uint32_t> up(P.size()); for (size_t i = 0; i < up.size(); i++) up[i] = (uint32_t)i; std::function<uint32_t(uint32_t)> root = [&](uint32_t i) { while (up[i] != i) i = up[i] = up[up[i]]; return i; }; for (size_t i = 0; i < T.size(); i += 3) { uint32_t a = root(T[i]); up[root(T[i + 1])] = a; up[root(T[i + 2])] = a; }
  struct Piece { double v = 0; V lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; }; std::unordered_map<uint32_t, Piece> ps; for (size_t i = 0; i < T.size(); i += 3) { auto& q = ps[root(T[i])]; V a = P[T[i]], b = P[T[i + 1]], c = P[T[i + 2]]; q.v += dot(a, cross(b, c)); for (V p : {a, b, c}) { q.lo = {std::min(q.lo.x, p.x), std::min(q.lo.y, p.y), std::min(q.lo.z, p.z)}; q.hi = {std::max(q.hi.x, p.x), std::max(q.hi.y, p.y), std::max(q.hi.z, p.z)}; } }
  std::unordered_map<uint32_t, bool> flip; for (auto& q : ps) { if (q.second.v >= 0) continue; bool inside = false; if (ps.size() < 400) for (auto& o : ps) if (o.first != q.first && o.second.v > 0) { V a = q.second.lo - o.second.lo, b = o.second.hi - q.second.hi; if (a.x > 0 && a.y > 0 && a.z > 0 && b.x > 0 && b.y > 0 && b.z > 0) { inside = true; break; } } flip[q.first] = !inside; }
  for (size_t i = 0; i < f.T.size(); i += 3) { auto q = flip.find(root(f.T[i])); if (q != flip.end() && q->second) std::swap(f.T[i + 1], f.T[i + 2]); }
  std::unordered_map<uint64_t, int> edge; edge.reserve(f.T.size()); for (size_t i = 0; i < f.T.size(); i += 3) for (int k = 0; k < 3; k++) { uint64_t a = f.T[i + k], b = f.T[i + (k + 1) % 3]; edge[a < b ? a << 32 | b : b << 32 | a] += a < b ? 1 : -1; } f.open = 0; for (auto& q : edge) f.open += q.second != 0; return f.normals();
}
// A free 3D model (or one part of it, by name) as a form. Scale it to centimetres first: mesh.fit(17) for something 17 cm big
inline Form from(const Mesh& m, const string& part = "") { Form f; f.name = part.empty() ? m.name : part; vector<int> to(m.P.size(), -1); for (size_t t = 0; t < m.T.size() / 3; t++) { if (!part.empty() && m.parts[m.triPart[t]].name.find(part) == string::npos) continue; for (int k = 0; k < 3; k++) { uint32_t i = m.T[t * 3 + k]; if (to[i] < 0) { to[i] = (int)f.P.size(); f.P.push_back(m.P[i]); } f.T.push_back((uint32_t)to[i]); } } if (f.T.empty()) fprintf(stderr, "Note: no part called \"%s\" in %s. mesh.info() lists the names.\n", part.c_str(), m.name.c_str()); return repair(f); }
}  // namespace form
}  // namespace ht
