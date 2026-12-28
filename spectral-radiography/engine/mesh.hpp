// mesh.hpp - loads free 3D models (.glb .gltf .obj .stl .ply) and lets a ray hit them. No libraries needed.
//   Mesh bust = Mesh::load("models/bust.glb"); bust.fit(2); printf("%s", bust.info().c_str());
//   Placed p{&bust, {0, 0, 0}, {0, 35, 0}};  MeshHit h; V n; float ink;  if (hit(p, eye, dir, 100, h, n, ink)) { ... }
// Load once before the film starts, not in every frame. After that rays only read, so all threads may ask at the same time.
// Shadow: blocked(p, shadowPoint(p, h, n), light, 100), light = direction to the light with length 1.
#pragma once
#include "core.hpp"
#include "picture.hpp"
#include <exception>
#include <map>
#include <utility>
namespace ht {

struct MeshHit { float t = 1e30f; int tri = -1, part = 0; float u = 0, v = 0; };  // u, v = share of corner 2 and corner 3 of the triangle

struct Mesh {
  vector<V> P, N; vector<V2> UV;               // points, normals, picture positions (same length; y of UV goes down)
  vector<uint32_t> T; vector<int> triPart;     // three points per triangle; the part (material) of every triangle
  vector<float> C;                             // ink of every point, only when the file has point colours
  struct Part {
    string name; float ink = .5f;              // average darkness of the base colour: 0 white .. 1 black. No colour in the file = .5
    float gloss = 0;                           // 0 matt .. 1 polished metal
    vector<float> tex; int tw = 0, th = 0;     // the colour picture as ink 0..1, empty = one flat ink
    vector<uint8_t> hole;                      // 1 = cut out by the picture (leaves, fences), empty = solid
    int wrapU = 0, wrapV = 0;                  // outside the picture: 0 repeat, 1 hold the edge, 2 mirror
    bool points = false; int tris = 0;         // points: the ink comes from C. tris: how many triangles use this part
    float at(V2 uv) const; bool open(V2 uv) const;
  };
  vector<Part> parts; V lo, hi; string name;
  static inline int maxTexture = 1024;         // bigger pictures are made smaller while loading: less flicker, less memory

  static Mesh load(const string& path);        // stops with a clear message when a file cannot be used
  Mesh& fit(float size = 2);                   // centre on x and z, stand on y = 0, biggest side = size
  Mesh& upright(char axis);                    // the axis that is "up" in the file: 'z' for models that lie on their back (most .stl). Twice = head down
  Mesh& smoothNormals(float angleDeg = 40);    // edges sharper than this stay sharp: 0 = flat facets, 180 = all round
  Mesh& paint(const string& part, float ink);  // one flat ink for all parts with this text in the name, "" = everything
  Mesh& drop(const string& part);              // throw away all parts with this text in the name (floors, backgrounds, glass)
  bool hit(V o, V d, float tmax, MeshHit& h) const { return walk(o, d, tmax, &h); }  // closest hit. d has length 1. h is only changed by a hit
  bool blocked(V o, V d, float tmax) const { return walk(o, d, tmax, nullptr); }     // is anything in the way?
  V normal(const MeshHit& h) const { const uint32_t* q = &T[(size_t)h.tri * 3]; return norm(N[q[0]] * (1 - h.u - h.v) + N[q[1]] * h.u + N[q[2]] * h.v); }
  V faceNormal(const MeshHit& h) const;        // of the flat triangle, without smoothing
  V2 uvAt(int tri, float u, float v) const { const uint32_t* q = &T[(size_t)tri * 3]; return UV[q[0]] * (1 - u - v) + UV[q[1]] * u + UV[q[2]] * v; }
  float inkAt(const MeshHit& h) const {
    const Part& p = parts[h.part]; if (!p.tex.empty()) return p.at(uvAt(h.tri, h.u, h.v)); if (!p.points || C.empty()) return p.ink;
    const uint32_t* q = &T[(size_t)h.tri * 3]; return clamp(C[q[0]] * (1 - h.u - h.v) + C[q[1]] * h.u + C[q[2]] * h.v);
  }
  void build();                                // the search tree. load() calls it; call it yourself only after changing P or T by hand
  string info() const;                         // size, triangles and parts with their names

 private:
  struct Node { float box[6]; uint32_t a, n; };         // 32 bytes. n > 0: triangles a .. a+n-1, n = 0: two children, a and a+1
  struct Tri { float a[3], b[3], c[3]; uint32_t id; };  // in tree order: neighbours in space are neighbours in memory
  vector<Node> nodes; vector<Tri> tris; bool holes = false, righted = false; float fitted = 0;
  bool walk(V o, V d, float tmax, MeshHit* h) const;
  template <class F> void move(F f);
  void bounds() { lo = {1e30f, 1e30f, 1e30f}; hi = {-1e30f, -1e30f, -1e30f}; for (auto i : T) { V p = P[i]; lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; } }
};

// A model put into the scene. turn is in degrees, first around x, then y, then z. scale 1 = as big as fit() made it
struct Placed { const Mesh* mesh; V pos{0, 0, 0}; V turn{0, 0, 0}; float scale = 1; int mat = -1; };  // mat -1 = use the model's own ink

// ---------- pictures on the surface
namespace meshio {
inline int wrap(int i, int n, int mode) { if (mode == 0) { i %= n; return i < 0 ? i + n : i; } return i < 0 ? 0 : i >= n ? n - 1 : i; }
inline float wrap(float x, int mode) { if (mode == 1) return clamp(x); if (mode == 2) { x -= 2 * floorf(x / 2); return x > 1 ? 2 - x : x; } return x - floorf(x); }
inline V lower(V a, V b) { return {a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z}; }
inline V upper(V a, V b) { return {a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z}; }
inline float axis(V p, int k) { return k == 0 ? p.x : k == 1 ? p.y : p.z; }
inline V unit(V a) { float m = std::max(fabsf(a.x), std::max(fabsf(a.y), fabsf(a.z))); if (!(m > 0)) return {0, 1, 0}; a = a * (1 / m); return a * (1 / len(a)); }  // also for very small triangles
}  // namespace meshio
inline float Mesh::Part::at(V2 uv) const {
  float x = meshio::wrap(uv.x, wrapU) * tw - .5f, y = meshio::wrap(uv.y, wrapV) * th - .5f; int X = (int)floorf(x), Y = (int)floorf(y); float fx = x - X, fy = y - Y;
  int x0 = meshio::wrap(X, tw, wrapU), x1 = meshio::wrap(X + 1, tw, wrapU); const float *a = &tex[(size_t)meshio::wrap(Y, th, wrapV) * tw], *b = &tex[(size_t)meshio::wrap(Y + 1, th, wrapV) * tw];
  return mix(mix(a[x0], a[x1], fx), mix(b[x0], b[x1], fx), fy);
}
inline bool Mesh::Part::open(V2 uv) const { return !hole.empty() && hole[(size_t)meshio::wrap((int)(meshio::wrap(uv.y, wrapV) * th), th, 1) * tw + meshio::wrap((int)(meshio::wrap(uv.x, wrapU) * tw), tw, 1)]; }

// ---------- rays. The triangle test is watertight (Woop, Benthin, Wald 2013): no pinholes between neighbours
inline bool Mesh::walk(V O, V D, float tmax, MeshHit* h) const {
  if (nodes.empty()) return false;
  const float o[3] = {O.x, O.y, O.z}, d[3] = {D.x, D.y, D.z}; float r[3]; for (int k = 0; k < 3; k++) r[k] = fabsf(d[k]) > 1e-18f ? 1 / d[k] : (d[k] < 0 ? -1e18f : 1e18f);
  const int nx = r[0] < 0 ? 3 : 0, ny = r[1] < 0 ? 4 : 1, nz = r[2] < 0 ? 5 : 2, fx = 3 - nx, fy = 5 - ny, fz = 7 - nz;  // which side of a box comes first
  const float ax = fabsf(d[0]), ay = fabsf(d[1]), az = fabsf(d[2]); const int kz = ax > ay ? (ax > az ? 0 : 2) : (ay > az ? 1 : 2), kx = kz == 2 ? 0 : kz + 1, ky = kx == 2 ? 0 : kx + 1;
  if (d[kz] == 0) return false;
  const float sz = 1 / d[kz], sx = d[kx] * sz, sy = d[ky] * sz, ox = o[kx], oy = o[ky], oz = o[kz]; float best = tmax; bool found = false;
  auto enter = [&](const Node& b) {  // distance to a box, 2e30 = missed
    float a0 = (b.box[nx] - o[0]) * r[0], a1 = (b.box[ny] - o[1]) * r[1], a2 = (b.box[nz] - o[2]) * r[2], b0 = (b.box[fx] - o[0]) * r[0], b1 = (b.box[fy] - o[1]) * r[1], b2 = (b.box[fz] - o[2]) * r[2];
    a0 = a0 > a1 ? a0 : a1; a2 = a2 > 0 ? a2 : 0; a0 = a0 > a2 ? a0 : a2; b0 = b0 < b1 ? b0 : b1; b2 = b2 < best ? b2 : best; b0 = b0 < b2 ? b0 : b2; return a0 <= b0 * 1.000001f ? a0 : 2e30f;
  };
  struct Wait { uint32_t node; float t; } stack[104]; int sp = 0; uint32_t at = 0; if (enter(nodes[0]) > 1e30f) return false;
  for (;;) {
    const Node& b = nodes[at];
    if (b.n) {
      for (uint32_t i = b.a, e = b.a + b.n; i < e; i++) {
        const Tri& q = tris[i]; const float Az = q.a[kz] - oz, Bz = q.b[kz] - oz, Cz = q.c[kz] - oz;
        const float Ax = q.a[kx] - ox - sx * Az, Ay = q.a[ky] - oy - sy * Az, Bx = q.b[kx] - ox - sx * Bz, By = q.b[ky] - oy - sy * Bz, Cx = q.c[kx] - ox - sx * Cz, Cy = q.c[ky] - oy - sy * Cz;
        const float a = Cx * By - Cy * Bx, bb = Ax * Cy - Ay * Cx, c = Bx * Ay - By * Ax;  // which side of the three edges
        if ((a < 0 || bb < 0 || c < 0) && (a > 0 || bb > 0 || c > 0)) continue;
        const float det = a + bb + c; if (det == 0) continue;
        const float inv = 1 / det, t = (a * Az + bb * Bz + c * Cz) * inv * sz; if (!(t > 0 && t < best)) continue;
        if (holes) { const Part& p = parts[triPart[q.id]]; if (!p.hole.empty() && p.open(uvAt((int)q.id, bb * inv, c * inv))) continue; }
        if (!h) return true;
        best = t; found = true; h->t = t; h->tri = (int)q.id; h->u = bb * inv; h->v = c * inv;
      }
    } else {
      uint32_t c1 = b.a, c2 = b.a + 1; float t1 = enter(nodes[c1]), t2 = enter(nodes[c2]); if (t2 < t1) { std::swap(c1, c2); std::swap(t1, t2); }  // the closer one first
      if (t1 < 1e30f) { if (t2 < 1e30f) stack[sp++] = {c2, t2}; at = c1; continue; }
    }
    do { if (!sp) { if (found) h->part = triPart[h->tri]; return found; } sp--; } while (stack[sp].t > best);
    at = stack[sp].node;
  }
}
inline V Mesh::faceNormal(const MeshHit& h) const { const uint32_t* q = &T[(size_t)h.tri * 3]; return meshio::unit(cross(P[q[1]] - P[q[0]], P[q[2]] - P[q[0]])); }

namespace meshio {
struct Turned { V turn, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}; };
inline const Turned& turned(const Placed& p) {  // the turned axes; every thread remembers the last ones, because sin and cos are slow
  static thread_local Turned keep[16]; Turned& k = keep[(size_t)&p / sizeof(Placed) % 16];
  if (k.turn.x != p.turn.x || k.turn.y != p.turn.y || k.turn.z != p.turn.z) { auto f = [&](V a) { return rotZ(rotY(rotX(a, p.turn.x), p.turn.y), p.turn.z); }; k.x = f({1, 0, 0}); k.y = f({0, 1, 0}); k.z = f({0, 0, 1}); k.turn = p.turn; }
  return k;
}
}  // namespace meshio
inline bool hit(const Placed& p, V o, V d, float tmax, MeshHit& h, V& normalWorld, float& ink) {
  if (!p.mesh || !(p.scale > 0)) return false;
  const auto& R = meshio::turned(p); const float s = 1 / p.scale; V q = (o - p.pos) * s, e = {dot(R.x, d), dot(R.y, d), dot(R.z, d)}; q = {dot(R.x, q), dot(R.y, q), dot(R.z, q)};
  if (!p.mesh->hit(q, e, tmax * s, h)) return false;
  V n = p.mesh->normal(h), f = p.mesh->faceNormal(h); if (dot(n, f) * dot(f, e) > 0) n = -n;  // seen from the back or from inside
  if (float away = dot(n, e); away > 0) n = norm(n - e * (away * 1.001f));  // a smooth normal at the rim must not look away from us
  h.t *= p.scale; normalWorld = R.x * n.x + R.y * n.y + R.z * n.z; ink = p.mesh->inkAt(h); return true;
}
inline bool blocked(const Placed& p, V o, V d, float tmax) {
  if (!p.mesh || !(p.scale > 0)) return false;
  const auto& R = meshio::turned(p); const float s = 1 / p.scale; V q = (o - p.pos) * s; return p.mesh->blocked({dot(R.x, q), dot(R.y, q), dot(R.z, q)}, {dot(R.x, d), dot(R.y, d), dot(R.z, d)}, tmax * s);
}
// Where a shadow ray should start (world space, a little above the surface). A round shape made of big flat triangles gets dark
// triangles when the ray starts at the flat hit point, so this lifts it towards the round shape (Hanika 2021). n = normalWorld of hit()
inline V shadowPoint(const Placed& p, const MeshHit& h, V n) {
  const Mesh& m = *p.mesh; const auto& R = meshio::turned(p); const uint32_t* q = &m.T[(size_t)h.tri * 3]; const float w[3] = {1 - h.u - h.v, h.u, h.v};
  const V k = {dot(R.x, n), dot(R.y, n), dot(R.z, n)}, d = m.hi - m.lo; const float side = dot(k, m.normal(h)) < 0 ? -1.f : 1.f, size = std::max(d.x, std::max(d.y, d.z)); V x, up;
  for (int i = 0; i < 3; i++) x = x + m.P[q[i]] * w[i];
  for (int i = 0; i < 3; i++) { V a = m.N[q[i]] * side; up = up + a * (w[i] * std::max(0.f, -dot(x - m.P[q[i]], a))); }
  const float l = len(up), most = .008f * size; if (l > most) up = up * (most / l);  // not more, or small shadows get lost
  x = (x + up + k * (.0008f * size)) * p.scale; return p.pos + R.x * x.x + R.y * x.y + R.z * x.z;
}

// ---------- the search tree: split every box where a ray has the least work afterwards (SAH with bins)
inline void Mesh::build() {
  using namespace meshio;
  struct Ref { V lo; uint32_t id; V hi; uint32_t pad; }; struct Bin { V lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f}; uint32_t n = 0; void add(V a, V b, uint32_t k) { lo = lower(lo, a); hi = upper(hi, b); n += k; } }; struct Job { uint32_t node, a, b; int depth; };
  nodes.clear(); tris.clear(); vector<Ref> r; r.reserve(T.size() / 3); Bin all; holes = false; for (auto& p : parts) holes = holes || !p.hole.empty();
  for (size_t i = 0; i + 2 < T.size(); i += 3) { V a = P[T[i]], b = P[T[i + 1]], c = P[T[i + 2]], x = cross(b - a, c - a); if (x.x == 0 && x.y == 0 && x.z == 0) continue; Ref q{lower(a, lower(b, c)), (uint32_t)(i / 3), upper(a, upper(b, c)), 0}; all.add(q.lo, q.hi, 1); r.push_back(q); }
  if (r.empty()) return;
  auto area = [](const Bin& b) { V d = b.hi - b.lo; return d.x * d.y + d.y * d.z + d.z * d.x; }; auto put = [&](const Bin& b) { nodes.push_back({{b.lo.x, b.lo.y, b.lo.z, b.hi.x, b.hi.y, b.hi.z}, 0, 0}); };
  nodes.reserve(r.size()); put(all); vector<Job> todo{{0, 0, (uint32_t)r.size(), 0}};
  while (!todo.empty()) {
    const Job j = todo.back(); todo.pop_back(); const uint32_t n = j.b - j.a; const int K = n < 24 ? 8 : 16; Bin mid, bin[3][16], L, R; int bestK = -1, bestB = 0; float bestCost = 1e30f, scale[3];
    for (uint32_t i = j.a; i < j.b; i++) { V c = r[i].lo + r[i].hi; mid.add(c, c, 1); }
    for (int k = 0; k < 3; k++) { float w = axis(mid.hi, k) - axis(mid.lo, k); scale[k] = w > 0 ? std::min(K * .99999f / w, 1e30f) : 0; }
    auto which = [&](const Ref& q, int k) { int b = (int)((axis(q.lo, k) + axis(q.hi, k) - axis(mid.lo, k)) * scale[k]); return b < 0 ? 0 : b >= K ? K - 1 : b; };
    if (n > 1 && j.depth < 60) {
      for (uint32_t i = j.a; i < j.b; i++) for (int k = 0; k < 3; k++) bin[k][which(r[i], k)].add(r[i].lo, r[i].hi, 1);
      for (int k = 0; k < 3; k++) if (scale[k] > 0) {
        float right[16]; Bin s; for (int b = K - 1; b > 0; b--) { s.add(bin[k][b].lo, bin[k][b].hi, bin[k][b].n); right[b] = s.n ? area(s) * s.n : 1e30f; }
        s = Bin(); for (int b = 0; b + 1 < K; b++) { s.add(bin[k][b].lo, bin[k][b].hi, bin[k][b].n); float c = s.n ? area(s) * s.n + right[b + 1] : 1e30f; if (c < bestCost) { bestCost = c; bestK = k; bestB = b; } }
      }
    }
    Node& me = nodes[j.node]; Bin box; box.lo = {me.box[0], me.box[1], me.box[2]}; box.hi = {me.box[3], me.box[4], me.box[5]};
    if (n <= 8 && (bestK < 0 || bestCost + 2 * area(box) >= area(box) * n)) { me.a = (uint32_t)j.a; me.n = n; continue; }
    uint32_t m; if (bestK >= 0) m = (uint32_t)(std::partition(r.begin() + j.a, r.begin() + j.b, [&](const Ref& q) { return which(q, bestK) <= bestB; }) - r.begin()); else m = j.a;
    if (m > j.a && m < j.b) { for (int b = 0; b < K; b++) (b <= bestB ? L : R).add(bin[bestK][b].lo, bin[bestK][b].hi, bin[bestK][b].n); }
    else { m = j.a + n / 2; for (uint32_t i = j.a; i < j.b; i++) (i < m ? L : R).add(r[i].lo, r[i].hi, 1); }  // all in one place: just take halves
    const uint32_t kids = (uint32_t)nodes.size(); me.a = kids; put(L); put(R); todo.push_back({kids + 1, m, j.b, j.depth + 1}); todo.push_back({kids, j.a, m, j.depth + 1});
  }
  tris.resize(r.size()); for (size_t i = 0; i < r.size(); i++) { const uint32_t* q = &T[(size_t)r[i].id * 3]; V a = P[q[0]], b = P[q[1]], c = P[q[2]]; tris[i] = {{a.x, a.y, a.z}, {b.x, b.y, b.z}, {c.x, c.y, c.z}, r[i].id}; }
}

// ---------- size, direction, normals, ink
template <class F> void Mesh::move(F f) {  // for shifts, sizes and quarter turns: the tree stays right, so no new build
  auto two = [&](V a, V b, V& l, V& h) { a = f(a); b = f(b); l = meshio::lower(a, b); h = meshio::upper(a, b); }; for (auto& p : P) p = f(p); two(lo, hi, lo, hi);
  for (auto& b : nodes) { V l, h; two({b.box[0], b.box[1], b.box[2]}, {b.box[3], b.box[4], b.box[5]}, l, h); b.box[0] = l.x; b.box[1] = l.y; b.box[2] = l.z; b.box[3] = h.x; b.box[4] = h.y; b.box[5] = h.z; }
  for (auto& t : tris) for (float* q : {t.a, t.b, t.c}) { V p = f(V{q[0], q[1], q[2]}); q[0] = p.x; q[1] = p.y; q[2] = p.z; }
}
inline Mesh& Mesh::fit(float size) {
  V d = hi - lo; float big = std::max(d.x, std::max(d.y, d.z)); if (!(big > 0)) return *this;
  const float s = size / big; const V o = {-(lo.x + hi.x) / 2 * s, -lo.y * s, -(lo.z + hi.z) / 2 * s}; move([=](V p) { return p * s + o; }); fitted = size; return *this;
}
inline Mesh& Mesh::upright(char a) {
  auto f = [a](V p) { return a == 'z' || a == 'Z' ? V{p.x, p.z, -p.y} : a == 'x' || a == 'X' ? V{-p.y, p.x, p.z} : p; };
  move(f); for (auto& n : N) n = f(n); righted = true;
  return fitted > 0 ? fit(fitted) : *this;
}
inline Mesh& Mesh::paint(const string& part, float ink) {
  for (auto& p : parts) if (p.name.find(part) != string::npos) { p.ink = clamp(ink); p.points = false; if (p.hole.empty()) { p.tex.clear(); p.tw = p.th = 0; } else std::fill(p.tex.begin(), p.tex.end(), p.ink); }  // cut-outs stay
  return *this;
}
inline Mesh& Mesh::drop(const string& part) {
  size_t k = 0, n = triPart.size(); vector<char> out(parts.size()); for (size_t i = 0; i < parts.size(); i++) out[i] = parts[i].name.find(part) != string::npos; for (int p : triPart) k += !out[p];
  if (!k || k == n) { fprintf(stderr, "Note, model %s: drop(\"%s\") %s\n", name.c_str(), part.c_str(), k ? "found no part with this name, see info()" : "would leave nothing, so it is ignored"); return *this; }
  k = 0; for (size_t t = 0; t < n; t++) { if (out[triPart[t]]) continue; for (int c = 0; c < 3; c++) T[k * 3 + c] = T[t * 3 + c]; triPart[k++] = triPart[t]; } T.resize(k * 3); triPart.resize(k); for (size_t i = 0; i < parts.size(); i++) if (out[i]) parts[i].tris = 0;
  bounds(); build(); return fitted > 0 ? fit(fitted) : *this;
}

namespace meshio {
constexpr uint32_t NONE = 0xffffffffu;
// New normals for the triangles in need[]. A point gets one normal per smooth group, so sharp edges stay sharp
inline void crease(Mesh& m, float deg, const vector<char>& need) {
  const size_t nt = m.T.size() / 3, nv = m.P.size(); const float limit = deg > 179.9f ? -2.f : cosf(deg * DEG) - 1e-4f; const bool col = !m.C.empty();
  size_t cap = 16; while (cap < nv * 2) cap *= 2; vector<uint32_t> slot(cap, NONE), place(nv), start(nv + 1, 0), list;  // same position = same place
  auto bits = [](float f) { f += 0.f; uint32_t u; memcpy(&u, &f, 4); return u; };
  for (size_t v = 0; v < nv; v++) { V p = m.P[v]; size_t h = hashu(bits(p.x) ^ hashu(bits(p.y) ^ hashu(bits(p.z) + 7))) & (cap - 1); while (slot[h] != NONE) { V q = m.P[slot[h]]; if (q.x == p.x && q.y == p.y && q.z == p.z) break; h = (h + 1) & (cap - 1); } if (slot[h] == NONE) slot[h] = (uint32_t)v; place[v] = slot[h]; }
  vector<V> face(nt); vector<float> weight(nt * 3, 0);
  for (size_t t = 0; t < nt; t++) if (need[t]) {
    V a[3]; for (int k = 0; k < 3; k++) { a[k] = m.P[m.T[t * 3 + k]]; start[place[m.T[t * 3 + k]] + 1]++; } V x = cross(a[1] - a[0], a[2] - a[0]); face[t] = unit(x); float size = len(x);
    for (int k = 0; k < 3; k++) weight[t * 3 + k] = size * acosf(clamp(dot(unit(a[(k + 1) % 3] - a[k]), unit(a[(k + 2) % 3] - a[k])), -1, 1));  // big faces count more, so flat areas stay flat
  }
  for (size_t v = 0; v < nv; v++) start[v + 1] += start[v];
  list.resize(start[nv]); { vector<uint32_t> pos(start.begin(), start.end() - 1); for (size_t i = 0; i < nt * 3; i++) if (need[i / 3]) list[pos[place[m.T[i]]]++] = (uint32_t)i; }
  vector<V> P, N; vector<V2> U; vector<float> C; vector<uint32_t> first(nv, NONE), next, same(nv, NONE); P.reserve(nv); N.reserve(nv); U.reserve(nv); next.reserve(nv);
  auto add = [&](uint32_t v, V n) { P.push_back(m.P[v]); N.push_back(n); U.push_back(m.UV[v]); if (col) C.push_back(m.C[v]); next.push_back(NONE); return (uint32_t)P.size() - 1; };
  for (size_t i = 0; i < nt * 3; i++) {
    const uint32_t v = m.T[i]; if (!need[i / 3]) { if (same[v] == NONE) same[v] = add(v, m.N[v]); m.T[i] = same[v]; continue; }
    const uint32_t q = place[v], a = start[q], b = start[q + 1], step = (b - a) / 256 + 1; V f = face[i / 3], s = f * weight[i];
    for (uint32_t k = a; k < b; k += step) if (list[k] != i && dot(f, face[list[k] / 3]) >= limit) s = s + face[list[k] / 3] * weight[list[k]];
    s = weight[i] > 0 || dot(s, s) > 0 ? unit(s) : f;
    uint32_t c = first[q]; while (c != NONE && !(dot(N[c], s) > .99995f && U[c].x == m.UV[v].x && U[c].y == m.UV[v].y && (!col || C[c] == m.C[v]))) c = next[c];
    if (c == NONE) { c = add(v, s); next[c] = first[q]; first[q] = c; } m.T[i] = c;
  }
  m.P.swap(P); m.N.swap(N); m.UV.swap(U); m.C.swap(C);
}

// ---------- files, numbers and messages
using Bytes = vector<uint8_t>;
[[noreturn]] inline void stop(const string& path, const string& why) { fflush(stdout); fprintf(stderr, "\nCannot use the model %s\n%s\n", path.c_str(), why.c_str()); exit(2); }
inline void note(const string& path, const string& what) { fprintf(stderr, "Note, model %s: %s\n", path.c_str(), what.c_str()); }
inline bool readFile(const string& path, Bytes& b) {
  FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; b.clear(); size_t n = 0, got; do { b.resize(n + std::max((size_t)65536, n / 2)); got = fread(&b[n], 1, b.size() - n, f); n += got; } while (got > 0); fclose(f); b.resize(n); return n > 0;
}
inline string folder(const string& p) { size_t i = p.find_last_of("/\\"); return i == string::npos ? "" : p.substr(0, i + 1); }
inline string leaf(const string& p) { size_t i = p.find_last_of("/\\"); return i == string::npos ? p : p.substr(i + 1); }
inline string lowerCase(string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c + 32); return s; }
inline bool readNear(const string& dir, string file, Bytes& b) {  // files often name a folder of another computer, so also look right here
  for (auto& c : file) if (c == '\\') c = '/';
  for (const string& p : {dir + file, dir + leaf(file), dir + "textures/" + leaf(file), dir + "../textures/" + leaf(file)}) if (readFile(p, b)) return true;
  return false;
}
inline double number(const char*& p, const char* e) {  // fast, and the same in every language setting of the computer
  static const double ten[] = {1, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
  while (p < e && (*p == ' ' || *p == '\t')) p++;
  bool neg = false, dot = false, any = false; if (p < e && (*p == '-' || *p == '+')) neg = *p++ == '-'; uint64_t m = 0; int x = 0;
  for (; p < e; p++) { if (*p >= '0' && *p <= '9') { any = true; if (m < 100000000000000000ull) { m = m * 10 + (uint64_t)(*p - '0'); x -= dot; } else x += !dot; } else if (*p == '.' && !dot) dot = true; else break; }
  if (!any) { while (p < e && (unsigned char)*p > ' ') p++; return 0; }  // nan, inf or a word
  if (p < e && (*p == 'e' || *p == 'E')) { const char* q = p + 1; bool n = false; if (q < e && (*q == '-' || *q == '+')) n = *q++ == '-'; if (q < e && *q >= '0' && *q <= '9') { int k = 0; for (; q < e && *q >= '0' && *q <= '9'; q++) if (k < 9999) k = k * 10 + *q - '0'; x += n ? -k : k; p = q; } }
  double v = (double)m; if (x) v = x < 0 ? (x >= -22 ? v / ten[-x] : v * pow(10., x)) : (x <= 22 ? v * ten[x] : v * pow(10., x)); return neg ? -v : v;
}
inline float finite(double x) { return x > -1e18 && x < 1e18 ? (float)x : 0; }

// Colour to ink. lin: from a picture value to light; inkOf: from light to ink, as the eye sees it (mid grey = .5)
inline float lin(float s) { return s <= .04045f ? s / 12.92f : powf((s + .055f) / 1.055f, 2.4f); }
inline float inkOf(V light) { float y = clamp(light.x * .2126f + light.y * .7152f + light.z * .0722f); return 1 - (y <= .0031308f ? y * 12.92f : 1.055f * powf(y, 1 / 2.4f) - .055f); }
struct Img { int w = 0, h = 0; unsigned char* d = nullptr; Img() {} Img(const Img&) = delete; Img& operator=(const Img&) = delete; ~Img() { clear(); } void clear() { if (d) stbi_image_free(d); d = nullptr; }
  string read(const uint8_t* p, size_t n) {  // empty = worked, otherwise the reason
    clear(); if (n >= 12 && !memcmp(p, "RIFF", 4) && !memcmp(p + 8, "WEBP", 4)) return "webp"; if (n >= 12 && !memcmp(p + 1, "KTX ", 4)) return "ktx2"; if (n >= 12 && !memcmp(p + 4, "ftypavif", 8)) return "avif"; if (n >= 4 && !memcmp(p, "DDS ", 4)) return "dds";
    int c; if (n && n < 0x7fffffff) d = stbi_load_from_memory(p, (int)n, &w, &h, &c, 4); if (d) return ""; const char* why = stbi_failure_reason(); return string("damaged or unknown picture") + (why ? string(" (") + why + ")" : ""); } };
// Colour picture -> ink picture. cut >= 0: places with less alpha than this become holes
inline void inkPicture(Mesh::Part& p, const Img& im, V tint, float alpha, float cut) {
  static const vector<float> L = [] { vector<float> l(256); for (int i = 0; i < 256; i++) l[i] = lin(i / 255.f); return l; }(); const float* lut = L.data();
  int f = 1; while (std::max(im.w, im.h) / f > std::max(1, Mesh::maxTexture)) f++;
  p.tw = std::max(1, im.w / f); p.th = std::max(1, im.h / f); p.tex.assign((size_t)p.tw * p.th, 0); p.hole.assign(cut >= 0 ? p.tex.size() : 0, 0); const int tw = p.tw;
  rows(p.th, [&](int y) { for (int x = 0; x < tw; x++) { V a, b; float A = 0; for (int j = 0; j < f; j++) for (int i = 0; i < f; i++) { const unsigned char* q = im.d + ((size_t)std::min(im.h - 1, y * f + j) * im.w + std::min(im.w - 1, x * f + i)) * 4; V c = {lut[q[0]], lut[q[1]], lut[q[2]]}; float al = q[3] / 255.f; a = a + c * al; b = b + c; A += al; }
    size_t k = (size_t)y * tw + x; if (cut < 0 || A <= 0) p.tex[k] = inkOf(b * (1.f / (f * f)) * tint); else p.tex[k] = inkOf(a * (1 / A) * tint); if (cut >= 0) p.hole[k] = A / (f * f) * alpha < cut; } });
  size_t open = 0; for (auto h : p.hole) open += h; if (!open || open == p.hole.size()) p.hole.clear();  // see-through everywhere is glass: that stays solid
}

// Cut a polygon with any number of corners into triangles, also when it is not convex (letters, floor plans)
template <class F> void polygon(const vector<V>& P, const vector<uint32_t>& q, F tri) {
  const int n = (int)q.size(); if (n < 3) return; if (n == 3) { tri(q[0], q[1], q[2]); return; }
  V s; for (int i = 0; i < n; i++) s = s + cross(P[q[i]] - P[q[0]], P[q[(i + 1) % n]] - P[q[0]]); V a = vabs(s); int k = a.x > a.y ? (a.x > a.z ? 0 : 2) : (a.y > a.z ? 1 : 2); const float dir = axis(s, k) < 0 ? -1.f : 1.f;
  auto side = [&](uint32_t A, uint32_t B, uint32_t C) { return axis(cross(P[B] - P[A], P[C] - P[A]), k) * dir; }; vector<uint32_t> r = q;
  while (r.size() > 3) {
    const int m = (int)r.size(); int ear = -1; float bestEar = -1e30f; if (n <= 400) for (int i = 0; i < m; i++) {
      uint32_t A = r[(i + m - 1) % m], B = r[i], C = r[(i + 1) % m]; float w = side(A, B, C); if (w <= 0) continue; bool ok = true;
      for (int j = 0; j < m && ok; j++) { uint32_t D = r[j]; if (D != A && D != B && D != C && side(A, B, D) >= 0 && side(B, C, D) >= 0 && side(C, A, D) >= 0) ok = false; }
      float good = w / (1e-30f + dot(P[C] - P[A], P[C] - P[A])); if (ok && good > bestEar) { bestEar = good; ear = i; if (m > 40) break; }
    }
    if (ear < 0) { for (size_t i = 1; i + 1 < r.size(); i++) tri(r[0], r[i], r[i + 1]); return; }
    tri(r[(ear + m - 1) % m], r[ear], r[(ear + 1) % m]); r.erase(r.begin() + ear);
  }
  tri(r[0], r[1], r[2]);
}

// ---------- JSON, the text part of glTF
struct J {
  char t = 0; double n = 0; string s; vector<J> a; vector<string> k;  // t: 0 nothing, b yes/no, n number, s text, a list, o object (names in k, values in a)
  static const J& none() { static const J j{}; return j; }
  const J& operator[](const char* key) const { if (t == 'o') for (size_t i = 0; i < k.size(); i++) if (k[i] == key) return a[i]; return none(); }
  const J& operator[](int i) const { return i >= 0 && (size_t)i < a.size() ? a[(size_t)i] : none(); }
  explicit operator bool() const { return t != 0; }
  float f(float d = 0) const { return t == 'n' ? finite(n) : d; }
  int i(int d = 0) const { return t == 'n' && n > -2e9 && n < 2e9 ? (int)n : d; }
  size_t u() const { return t == 'n' && n > 0 && n < 1e12 ? (size_t)n : 0; }
  int size() const { return (int)a.size(); }
  V v(V d) const { return a.size() >= 3 ? V{a[0].f(), a[1].f(), a[2].f()} : d; }
};
struct JsonReader {
  const char *p, *e; bool ok = true;
  void space() { while (p < e && (unsigned char)*p <= ' ') p++; }
  bool take(char c) { space(); if (p < e && *p == c) { p++; return true; } return false; }
  static void utf8(string& o, unsigned c) { if (c < 0x80) o += (char)c; else if (c < 0x800) { o += (char)(0xC0 | c >> 6); o += (char)(0x80 | (c & 63)); } else { o += (char)(0xE0 | c >> 12); o += (char)(0x80 | (c >> 6 & 63)); o += (char)(0x80 | (c & 63)); } }
  string text() {
    string o; if (!take('"')) { ok = false; return o; }
    while (p < e && *p != '"') {
      const char* q = p; while (q < e && *q != '"' && *q != '\\') q++; o.append(p, (size_t)(q - p)); p = q; if (p >= e || *p != '\\') continue; if (++p >= e) break; char c = *p++;
      if (c == 'u') { unsigned x = 0; for (int i = 0; i < 4 && p < e; i++, p++) { char h = (char)(*p | 32); x = x * 16 + (unsigned)(h >= '0' && h <= '9' ? h - '0' : h >= 'a' && h <= 'f' ? h - 'a' + 10 : 0); } utf8(o, x); }
      else o += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'b' || c == 'f' ? ' ' : c;
    }
    if (p < e) p++; else ok = false; return o;
  }
  J value(int depth = 0) {
    J v; space(); if (p >= e || depth > 96) { ok = false; return v; }  // glTF is never this deep, a broken file can be
    if (*p == '{' || *p == '[') {
      const bool o = *p++ == '{'; const char end = o ? '}' : ']'; v.t = o ? 'o' : 'a'; if (take(end)) return v;
      while (ok) { if (o) { v.k.push_back(text()); if (!take(':')) ok = false; } if (ok) v.a.push_back(value(depth + 1)); if (!ok || take(end)) break; if (!take(',')) ok = false; }
    } else if (*p == '"') { v.t = 's'; v.s = text(); }
    else if (*p == '-' || (*p >= '0' && *p <= '9')) { v.t = 'n'; v.n = number(p, e); }
    else { string w; while (p < e && *p >= 'a' && *p <= 'z' && w.size() < 6) w += *p++; if (w == "true" || w == "false") { v.t = 'b'; v.n = w == "true"; } else if (w != "null") ok = false; }
    return v;
  }
};

// ---------- glTF and glb
struct M34 { V x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, t; V dir(V p) const { return x * p.x + y * p.y + z * p.z; } V point(V p) const { return dir(p) + t; } M34 operator*(const M34& b) const { return {dir(b.x), dir(b.y), dir(b.z), point(b.t)}; }
  bool mirror() const { return dot(cross(unit(x), unit(y)), unit(z)) < 0; } V normal(V n) const { V a = unit(x), b = unit(y), c = unit(z); float la = len(x), lb = len(y), lc = len(z), s = mirror() ? -1.f : 1.f; return unit(cross(b, c) * (n.x * s * lb * lc) + cross(c, a) * (n.y * s * lc * la) + cross(a, b) * (n.z * s * la * lb)); } };
inline M34 trs(V t, const float* q, V s) { float x = q[0], y = q[1], z = q[2], w = q[3], l = x * x + y * y + z * z + w * w, k = l > 0 ? 2 / l : 0; return {V{1 - k * (y * y + z * z), k * (x * y + w * z), k * (x * z - w * y)} * s.x, V{k * (x * y - w * z), 1 - k * (x * x + z * z), k * (y * z + w * x)} * s.y, V{k * (x * z + w * y), k * (y * z - w * x), 1 - k * (x * x + y * y)} * s.z, t}; }

struct Gltf {
  const string path, dir; Mesh& m; vector<char>& need; Bytes file; size_t bin = 0, binN = 0; J j; vector<Bytes> store; vector<char> got;
  struct Tex { int id = -1, set = 0; float ox = 0, oy = 0, turn = 0, sx = 1, sy = 1; }; struct Mat { Tex colour, rough; V tint{1, 1, 1}; float alpha = 1, cut = -1, r = 1, metal = 1; bool gone = false, used = false; }; vector<Mat> mats;
  Img last; int lastId = -1; int skipped = 0, bad = 0, resting = 0;
  struct Span { const uint8_t* p = nullptr; size_t n = 0; };
  Gltf(const string& f, Mesh& mesh, vector<char>& nd) : path(f), dir(folder(f)), m(mesh), need(nd) {}
  [[noreturn]] void damaged(const string& what) const { stop(path, "The file is damaged or not finished (" + what + "). Download it again."); }

  bool fetch(const string& uri, Bytes& out) const {
    if (uri.compare(0, 5, "data:")) { string f; for (size_t i = 0; i < uri.size(); i++) { if (uri[i] == '%' && i + 2 < uri.size()) { f += (char)strtol(uri.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; } else f += uri[i]; } return readNear(dir, f, out) || readNear(dir, uri, out); }
    size_t i = uri.find(','); if (i == string::npos) return false; uint32_t v = 0; int b = 0; out.clear(); out.reserve(uri.size() * 3 / 4);
    for (i++; i < uri.size(); i++) { char c = uri[i]; int d = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' || c == '-' ? 62 : c == '/' || c == '_' ? 63 : -1; if (d < 0) continue; v = v << 6 | (uint32_t)d; b += 6; if (b >= 8) { b -= 8; out.push_back((uint8_t)(v >> b)); } }
    return true;
  }
  Span view(int id) {
    const J &v = j["bufferViews"][id], &b = j["buffers"][v["buffer"].i(-1)]; const int i = v["buffer"].i(-1); if (!v || !b) damaged("a data block is missing"); const string& uri = b["uri"].s; Span s;
    if (uri.empty()) {
      if (i != 0 || !binN) { if (v["extensions"]["EXT_meshopt_compression"] || v["extensions"]["KHR_meshopt_compression"]) stop(path, "The shape is packed with meshopt compression, which this small reader cannot open.\nFix: run  npx @gltf-transform/cli copy in.glb out.glb  (needs Node.js) and use out.glb,\nor open it in a 3D program that can read it, for example Blender, and export it as glb without compression."); damaged("the data is not in the file"); }
      s = {&file[bin], binN};
    } else { if (!got[i]) { got[i] = 1; if (!fetch(uri, store[i])) stop(path, "Its data file is missing: " + uri.substr(0, 120) + "\nFix: keep the .bin file and the textures folder next to the .gltf file, or download the .glb version (everything in one file)."); } s = {store[i].data(), store[i].size()}; }
    size_t o = v["byteOffset"].u(), n = v["byteLength"].u(); if (o > s.n || n > s.n - o) damaged("a data block is cut off"); return {s.p + o, n};
  }
  static size_t bytes(int comp) { return comp == 5120 || comp == 5121 ? 1 : comp == 5122 || comp == 5123 ? 2 : comp == 5125 || comp == 5126 ? 4 : 0; }
  static double one(const uint8_t* p, int c, bool norm) {
    switch (c) { case 5126: { float f; memcpy(&f, p, 4); return f; } case 5125: { uint32_t v; memcpy(&v, p, 4); return v; } case 5123: { uint16_t v; memcpy(&v, p, 2); return norm ? v / 65535. : v; } case 5122: { int16_t v; memcpy(&v, p, 2); return norm ? std::max(-1., v / 32767.) : v; } case 5121: return norm ? *p / 255. : *p; default: { int8_t v; memcpy(&v, p, 1); return norm ? std::max(-1., v / 127.) : v; } }
  }
  // All values of an accessor, want numbers per item (missing ones are 0). count tells how many items there are
  template <class X> vector<X> read(const J& id, int want, size_t& count) {
    count = 0; vector<X> o; const J& a = j["accessors"][id.i(-1)]; if (!a) return o;
    const int comp = a["componentType"].i(); const string& ty = a["type"].s; const size_t c = ty == "SCALAR" ? 1 : ty == "VEC2" ? 2 : ty == "VEC3" ? 3 : ty == "VEC4" ? 4 : ty == "MAT4" ? 16 : 0, cs = bytes(comp), item = c * cs, n = a["count"].u(); const bool norm = a["normalized"].n != 0;
    if (!item || !n) return o;
    if (n > 400000000u) damaged("impossible size");
    auto copy = [&](const J& from, size_t off, size_t n2, bool strided, const vector<uint32_t>* to) {
      const J& bv = j["bufferViews"][from.i(-1)]; Span s = view(from.i(-1)); size_t st = strided ? bv["byteStride"].u() : 0; if (!st) st = item; if (st > 4096 || off > s.n || (n2 - 1) * st + item > s.n - off) damaged("a list is cut off");
      const uint8_t* p = s.p + off; for (size_t i = 0; i < n2; i++, p += st) { size_t q = to ? (*to)[i] : i; if (q < n) for (size_t k = 0; k < c && k < (size_t)want; k++) o[q * want + k] = (X)one(p + k * cs, comp, norm); }
    };
    const J& sp = a["sparse"]; if (!a["bufferView"] && !sp) return o;
    if (a["bufferView"] ? n > view(a["bufferView"].i(-1)).n : n > 50000000u) damaged("a list is cut off");  // before any memory is taken
    o.assign(n * want, X(0)); if (a["bufferView"]) copy(a["bufferView"], a["byteOffset"].u(), n, true, nullptr);
    if (size_t k = sp["count"].u()) {
      const J &I = sp["indices"], &W = sp["values"]; const int ic = I["componentType"].i(); const size_t is = bytes(ic), off = I["byteOffset"].u(); Span s = view(I["bufferView"].i(-1)); if (!is || k > n || off > s.n || k * is > s.n - off) damaged("a list is cut off");
      vector<uint32_t> to(k); for (size_t i = 0; i < k; i++) to[i] = (uint32_t)one(s.p + off + i * is, ic, false); copy(W["bufferView"], W["byteOffset"].u(), k, false, &to);
    }
    count = n; return o;
  }
  static Tex tex(const J& t) { Tex r; if (!t) return r; r.id = t["index"].i(-1); const J& x = t["extensions"]["KHR_texture_transform"]; r.set = x["texCoord"].i(t["texCoord"].i(0)); r.ox = x["offset"][0].f(0); r.oy = x["offset"][1].f(0); r.sx = x["scale"][0].f(1); r.sy = x["scale"][1].f(1); r.turn = x["rotation"].f(0); return r; }
  bool picture(int id, bool tell) {  // opens picture number id into last. Says why when it cannot
    if (id < 0) return false;
    if (id == lastId) return last.d != nullptr;
    lastId = id; last.clear(); const J& t = j["textures"][id]; const J* src = &t["source"]; if (!*src) for (const J& x : t["extensions"].a) if (x["source"]) src = &x["source"];
    const J& im = j["images"][src->i(-1)]; string why = "it is missing"; if (im["bufferView"]) { Span s = view(im["bufferView"].i()); why = last.read(s.p, s.n); } else if (im["uri"]) { Bytes b; if (fetch(im["uri"].s, b)) why = last.read(b.data(), b.size()); else why = "file not found: " + im["uri"].s.substr(0, 120); }
    if (why.empty()) return true;
    if (!tell) return false;
    string fix = why == "ktx2" ? "a ktx2 picture cannot be opened here. Fix: npx @gltf-transform/cli ktxdecompress in.glb out.glb" : why == "webp" || why == "avif" ? "a " + why + " picture cannot be opened here. Fix: npx @gltf-transform/cli png --formats \"*\" in.glb out.glb" : "a picture cannot be opened: " + why;
    note(path, fix + ". For now this part gets one flat ink."); return false;
  }
  void materials() {
    for (const J& a : j["materials"].a) {
      Mat t; Mesh::Part p; const J &pbr = a["pbrMetallicRoughness"], &old = a["extensions"]["KHR_materials_pbrSpecularGlossiness"], &f = old ? old["diffuseFactor"] : pbr["baseColorFactor"];
      t.tint = f.v({1, 1, 1}); t.alpha = f[3].f(1); t.colour = tex(old ? old["diffuseTexture"] : pbr["baseColorTexture"]); t.r = old ? 1 - old["glossinessFactor"].f(1) : pbr["roughnessFactor"].f(1); t.metal = old ? 0 : pbr["metallicFactor"].f(1); if (!old) t.rough = tex(pbr["metallicRoughnessTexture"]);
      if (t.colour.id < 0 && inkOf(t.tint) > .98f && a["emissiveTexture"]) { t.colour = tex(a["emissiveTexture"]); t.tint = a["emissiveFactor"].v({1, 1, 1}); }  // models that only glow
      const string& mode = a["alphaMode"].s; if (mode == "MASK") t.cut = a["alphaCutoff"].f(.5f); if (mode == "BLEND") { t.cut = .3f; t.gone = t.alpha < .04f; t.alpha = 1; }
      p.name = a["name"].s; p.ink = inkOf(t.tint); mats.push_back(t); m.parts.push_back(p);
    }
  }
  void pictures() {
    auto side = [&](const Tex& t, const char* k) { int w = j["samplers"][j["textures"][t.id]["sampler"].i(-1)][k].i(); return w == 33071 ? 1 : w == 33648 ? 2 : 0; };
    for (size_t i = 0; i < mats.size(); i++) if (mats[i].used) {
      Mat& t = mats[i]; Mesh::Part& p = m.parts[i];
      if (picture(t.colour.id, true)) { inkPicture(p, last, t.tint, t.alpha, t.cut); p.wrapU = side(t.colour, "wrapS"); p.wrapV = side(t.colour, "wrapT"); }
      if (t.rough.id >= 0 && !picture(t.rough.id, false)) t.r = std::min(t.r, .6f); else if (t.rough.id >= 0) { double g = 0, b = 0, n = 0; for (int y = 0; y < last.h; y += 4) for (int x = 0; x < last.w; x += 4) { const unsigned char* q = last.d + ((size_t)y * last.w + x) * 4; g += q[1]; b += q[2]; n++; } t.r *= (float)(g / n / 255); t.metal *= (float)(b / n / 255); }
      p.gloss = clamp((1 - t.r) * mix(.6f, 1, t.metal));
    }
  }
  void draw(const J& mesh, const M34& M, const vector<M34>& bones) {
    for (const J& pr : mesh["primitives"].a) {
      const int mode = pr["mode"].i(4); if (mode < 4 || mode > 6) { skipped++; continue; } const J& at = pr["attributes"]; size_t n, k;
      if (pr["extensions"]["KHR_draco_mesh_compression"] && !j["accessors"][at["POSITION"].i(-1)]["bufferView"]) stop(path, "The shape is packed with Draco compression, which this small reader cannot open.\nFix: open it in Blender (free) and export it as glb with Compression switched off,\nor run  npx @gltf-transform/cli copy in.glb out.glb  (needs Node.js) and use out.glb.");
      if (pr["targets"].size()) resting++;
      const vector<float> P = read<float>(at["POSITION"], 3, n); if (!n) continue; int part = pr["material"].i(-1); if (part < 0 || part >= (int)mats.size()) part = -1; if (part >= 0 && mats[part].gone) continue;
      if (part < 0) { for (size_t i = mats.size(); i < m.parts.size(); i++) part = (int)i; if (part < 0) { part = (int)m.parts.size(); m.parts.push_back({}); m.parts.back().name = "no material"; } } else mats[part].used = true;
      const Mat plain, &mt = part < (int)mats.size() ? mats[part] : plain; const Tex& tx = mt.colour;
      vector<float> N = read<float>(at["NORMAL"], 3, k); if (k != n) N.clear(); vector<float> U = read<float>(at[("TEXCOORD_" + std::to_string(tx.set)).c_str()], 2, k); if (k != n) U.clear(); vector<float> K = read<float>(at["COLOR_0"], 3, k); if (k != n) K.clear();
      vector<float> W, B; if (!bones.empty()) { W = read<float>(at["WEIGHTS_0"], 4, k); if (k != n) W.clear(); B = read<float>(at["JOINTS_0"], 4, k); if (k != n) W.clear(); }
      if (m.P.size() + n > 1000000000u) damaged("impossible size");
      const uint32_t base = (uint32_t)m.P.size(); const float c = cosf(tx.turn), s = sinf(tx.turn), flat = m.parts[part].ink; bool mirror = M.mirror(); if (!K.empty()) m.parts[part].points = true;
      for (size_t i = 0; i < n; i++) {
        M34 G = M; if (!W.empty()) { M34 g{{}, {}, {}, {}}; float sum = 0; for (int q = 0; q < 4; q++) { float w = W[i * 4 + q]; size_t b = (size_t)std::max(0.f, B[i * 4 + q]); if (!(w > 0) || b >= bones.size()) continue; const M34& o = bones[b]; g.x = g.x + o.x * w; g.y = g.y + o.y * w; g.z = g.z + o.z * w; g.t = g.t + o.t * w; sum += w; } if (sum > 0) { G = {g.x * (1 / sum), g.y * (1 / sum), g.z * (1 / sum), g.t * (1 / sum)}; if (!i) mirror = G.mirror(); } }
        m.P.push_back(G.point({P[i * 3], P[i * 3 + 1], P[i * 3 + 2]})); m.N.push_back(N.empty() ? V{} : G.normal({N[i * 3], N[i * 3 + 1], N[i * 3 + 2]}));
        V2 t; if (!U.empty()) { float x = finite(U[i * 2]) * tx.sx, y = finite(U[i * 2 + 1]) * tx.sy; t = {c * x + s * y + tx.ox, -s * x + c * y + tx.oy}; } m.UV.push_back(t);
        m.C.push_back(K.empty() ? flat : inkOf(V{finite(K[i * 3]), finite(K[i * 3 + 1]), finite(K[i * 3 + 2])} * mt.tint));
      }
      size_t ni; vector<uint32_t> I = read<uint32_t>(pr["indices"], 1, ni); if (!ni) { if (pr["indices"]) continue; I.resize(n); for (size_t i = 0; i < n; i++) I[i] = (uint32_t)i; ni = n; }
      auto tri = [&](uint32_t a, uint32_t b, uint32_t d) { if (a >= n || b >= n || d >= n) { bad++; return; } if (mirror) std::swap(b, d); m.T.insert(m.T.end(), {base + a, base + b, base + d}); m.triPart.push_back(part); need.push_back(N.empty()); };
      if (mode == 4) for (size_t i = 0; i + 2 < ni; i += 3) tri(I[i], I[i + 1], I[i + 2]); else if (mode == 5) for (size_t i = 0; i + 2 < ni; i++) tri(I[i], I[i + 1 + i % 2], I[i + 2 - i % 2]); else for (size_t i = 1; i + 1 < ni; i++) tri(I[0], I[i], I[i + 1]);
    }
  }
  void load(Bytes&& data) {
    file.swap(data); const char* p = (const char*)file.data(); size_t n = file.size(); auto u32 = [&](size_t o) { uint32_t v; memcpy(&v, &file[o], 4); return (size_t)v; };
    if (n >= 20 && !memcmp(p, "glTF", 4)) {
      if (u32(4) != 2) stop(path, "This is the old glTF " + std::to_string(u32(4)) + " format.\nFix: look for a newer download of the model, or open it in a 3D program and export it as glb (glTF 2.0).");
      if (u32(8) > n) damaged(std::to_string(n) + " of " + std::to_string(u32(8)) + " bytes arrived");
      size_t c = 12, tn = 0; const char* text = nullptr; while (c + 8 <= n) { size_t l = u32(c), type = u32(c + 4); if (l > n - c - 8) damaged("a block is cut off"); if (type == 0x4E4F534A && !text) { text = p + c + 8; tn = l; } if (type == 0x004E4942 && !binN && l) { bin = c + 8; binN = l; } c += 8 + (l + 3) / 4 * 4; if (c > n) break; }
      if (!text) damaged("no description inside");
      p = text; n = tn;
    } else if (n >= 3 && !memcmp(p, "\xEF\xBB\xBF", 3)) { p += 3; n -= 3; }
    JsonReader r{p, p + n}; j = r.value(); if (!r.ok || j.t != 'o') damaged("the description cannot be read, near letter " + std::to_string(r.p - p));
    const string ver = j["asset"]["version"].s; if (j["meshes"].t == 'o' || ver.compare(0, 2, "1.") == 0) stop(path, "This is the old glTF 1 format.\nFix: look for a newer download of the model, or open it in a 3D program and export it as glb (glTF 2.0).");
    store.resize((size_t)j["buffers"].size()); got.assign(store.size(), 0); materials();
    const J &nodes = j["nodes"], &scenes = j["scenes"]; const int nn = nodes.size(); vector<M34> G((size_t)nn); vector<char> seen((size_t)nn, 0), child((size_t)nn, 0); vector<int> order; struct Item { int node; M34 M; bool show; }; vector<Item> todo;
    auto walk = [&] { while (!todo.empty()) { Item it = todo.back(); todo.pop_back(); if (it.node < 0 || it.node >= nn || seen[it.node]) continue; const J& a = nodes[it.node]; const J &mx = a["matrix"], &q = a["rotation"]; seen[it.node] = 1;
      M34 L; if (mx.size() == 16) { auto col = [&](int k) { return V{mx[k * 4].f(), mx[k * 4 + 1].f(), mx[k * 4 + 2].f()}; }; L = {col(0), col(1), col(2), col(3)}; } else { float r4[4] = {q[0].f(0), q[1].f(0), q[2].f(0), q[3].f(1)}; L = trs(a["translation"].v({0, 0, 0}), r4, a["scale"].v({1, 1, 1})); }
      const J& vis = a["extensions"]["KHR_node_visibility"]["visible"]; const bool show = it.show && !(vis && vis.n == 0); G[it.node] = it.M * L; if (show) order.push_back(it.node); const J& kids = a["children"]; for (int k = kids.size() - 1; k >= 0; k--) todo.push_back({kids[k].i(-1), G[it.node], show}); } };
    const J& roots = scenes[j["scene"].i(0)]["nodes"]; for (int k = roots.size() - 1; k >= 0; k--) todo.push_back({roots[k].i(-1), M34(), true}); walk();
    for (const J& a : nodes.a) for (const J& c : a["children"].a) { int k = c.i(-1); if (k >= 0 && k < nn) child[k] = 1; }
    const bool noScene = order.empty(); for (int k = nn - 1; k >= 0; k--) if (!child[k]) todo.push_back({k, M34(), noScene}); walk();  // bones may stand outside the scene
    for (int k : order) {
      const J& a = nodes[k]; const J& mesh = j["meshes"][a["mesh"].i(-1)]; if (!mesh) continue; vector<M34> bones; size_t c;
      const J& skin = j["skins"][a["skin"].i(-1)]; if (skin) { resting++; vector<float> b = read<float>(skin["inverseBindMatrices"], 16, c); for (int i = 0; i < skin["joints"].size(); i++) { M34 I; if ((size_t)i < c) { const float* f = &b[(size_t)i * 16]; I = {{f[0], f[1], f[2]}, {f[4], f[5], f[6]}, {f[8], f[9], f[10]}, {f[12], f[13], f[14]}}; } int q = skin["joints"][i].i(-1); bones.push_back(q >= 0 && q < nn ? G[q] * I : I); } }
      const J& in = a["extensions"]["EXT_mesh_gpu_instancing"]["attributes"]; if (!in) { draw(mesh, G[k], bones); continue; }
      size_t ct, cr, cs; vector<float> t = read<float>(in["TRANSLATION"], 3, ct), q = read<float>(in["ROTATION"], 4, cr), s = read<float>(in["SCALE"], 3, cs); c = std::max(ct, std::max(cr, cs)); const float unitQ[4] = {0, 0, 0, 1};
      for (size_t i = 0; i < c; i++) draw(mesh, G[k] * trs(i < ct ? V{t[i * 3], t[i * 3 + 1], t[i * 3 + 2]} : V{}, i < cr ? &q[i * 4] : unitQ, i < cs ? V{s[i * 3], s[i * 3 + 1], s[i * 3 + 2]} : V{1, 1, 1}), bones);
    }
    if (!nn) for (const J& mesh : j["meshes"].a) draw(mesh, M34(), {});
    pictures(); if (skipped) note(path, std::to_string(skipped) + " pieces are only lines or points and are left out."); if (bad) note(path, std::to_string(bad) + " broken triangles are left out.");
    if (resting) note(path, "it can move by itself (bones or shape keys). It is used in its rest pose.");
  }
};

// ---------- text formats
struct Line {  // reads one line of an .obj or .mtl file word by word. A \ at the end joins two lines
  const char *&p, *e;
  void space() { for (;;) { while (p < e && (unsigned char)*p <= ' ' && *p != '\n') p++; const char* q = p; if (q < e && *q == '\\') { q++; if (q < e && *q == '\r') q++; if (q < e && *q == '\n') { p = q + 1; continue; } } return; } }
  bool more() { space(); return p < e && *p != '\n' && *p != '#'; }
  string word() { space(); const char* a = p; while (p < e && (unsigned char)*p > ' ') p++; return string(a, (size_t)(p - a)); }
  string rest() { space(); const char* a = p; while (p < e && *p != '\n' && *p != '\r') p++; const char* b = p; while (b > a && (unsigned char)b[-1] <= ' ') b--; return string(a, (size_t)(b - a)); }
  float num() { space(); return finite(number(p, e)); }
  void next() { while (p < e && *p != '\n') p++; if (p < e) p++; }
};
inline void readMtl(const string& path, const string& file, Mesh& m, std::map<string, int>& ids) {
  Bytes f; const string dir = folder(path); if (!readNear(dir, file, f)) { note(path, "the colour file " + file + " is missing, so all parts get the same grey. Keep the .mtl next to the .obj."); return; }
  const char *p = (const char*)f.data(), *e = p + f.size(); int cur = -1;
  while (p < e) {
    Line l{p, e}; string w = lowerCase(l.word()); if (w == "newmtl") { string n = l.rest(); auto it = ids.find(n); if (it == ids.end()) { cur = ids[n] = (int)m.parts.size(); m.parts.push_back({}); m.parts.back().name = n; } else cur = it->second; }
    else if (cur >= 0) {
      Mesh::Part& q = m.parts[cur];
      if (w == "kd" && q.tex.empty() && l.more()) { float r = l.num(), g = l.more() ? l.num() : r, b = l.more() ? l.num() : r; q.ink = inkOf({lin(clamp(r)), lin(clamp(g)), lin(clamp(b))}); }
      else if (w == "ns") q.gloss = std::max(q.gloss, .6f * sqrtf(clamp(l.num() / 1000))); else if (w == "pr") q.gloss = .6f * (1 - clamp(l.num())); else if (w == "pm") q.gloss = std::min(1.f, q.gloss * (1 + .667f * clamp(l.num())));
      else if (w == "map_kd") {
        string file2; while (l.more()) { const char* back = p; string o = l.word(); if (o.size() > 1 && o[0] == '-' && file2.empty()) { int n = o == "-s" || o == "-o" || o == "-t" ? 3 : o == "-mm" ? 2 : 1; while (n-- > 0 && l.more()) { back = p; string a = l.word(); if (n < 2 && o != "-clamp" && o != "-blendu" && o != "-blendv" && o != "-imfchan" && a.find_first_not_of("0123456789.-+eE") != string::npos) { p = back; break; } } continue; } p = back; file2 = l.rest(); }
        Bytes b; Img im; string why = readNear(dir, file2, b) ? im.read(b.data(), b.size()) : "file not found"; if (why.empty()) inkPicture(q, im, {1, 1, 1}, 1, im.d ? .3f : -1); else note(path, "the picture " + file2 + " cannot be used (" + why + "). This part gets one flat ink.");
      }
    }
    l.next();
  }
}
inline void readObj(const string& path, const Bytes& f, Mesh& m, vector<char>& need) {
  const char *p = (const char*)f.data(), *e = p + f.size(); vector<V> P, N; vector<V2> U; vector<float> C; struct Key { int t, n; uint32_t next; }; vector<uint32_t> first, face; vector<Key> key; vector<int> partOf; std::map<string, int> ids; int part = -1; size_t bad = 0; bool colours = false;
  auto index = [&](int have) { bool neg = p < e && *p == '-'; if (neg) p++; long long v = 0; while (p < e && *p >= '0' && *p <= '9') { if (v < 4000000000ll) v = v * 10 + (*p - '0'); p++; } return neg ? (int)std::max(-1ll, have - v) : v > have ? -2 : (int)v - 1; };  // -1 = not given
  while (p < e) {
    Line l{p, e}; l.space(); const char* a = p; while (p < e && (unsigned char)*p > ' ') p++; const size_t n = (size_t)(p - a);
    if (n == 1 && *a == 'v') { V q; q.x = l.num(); q.y = l.num(); q.z = l.num(); P.push_back(q); first.push_back(NONE); float c[4]; int k = 0; while (k < 4 && l.more()) c[k++] = l.num(); if (k >= 3) { if (!colours) { colours = true; C.assign(P.size() - 1, .5f); } const float* r = c + (k == 4); C.push_back(inkOf({lin(clamp(r[0])), lin(clamp(r[1])), lin(clamp(r[2]))})); } else if (colours) C.push_back(.5f); }
    else if (n == 2 && a[0] == 'v' && a[1] == 'n') { V q; q.x = l.num(); q.y = l.num(); q.z = l.num(); N.push_back(q); }
    else if (n == 2 && a[0] == 'v' && a[1] == 't') { V2 q; q.x = l.num(); q.y = l.more() ? 1 - l.num() : 0; U.push_back(q); }
    else if (n == 1 && *a == 'f') {
      if (part < 0) { part = (int)m.parts.size(); m.parts.push_back({}); m.parts.back().name = "no material"; }
      face.clear(); bool missing = false, ok = true;
      while (l.more()) {
        const char* before = p; int v = index((int)P.size()), t = -1, nn = -1; if (p < e && *p == '/') { p++; if (p < e && *p != '/') t = index((int)U.size()); if (p < e && *p == '/') { p++; nn = index((int)N.size()); } } if (p == before || (p < e && (unsigned char)*p > ' ')) { l.word(); ok = false; }
        if (v < 0 || v >= (int)P.size()) { ok = false; continue; } if (t < 0 || t >= (int)U.size()) t = -1; if (nn < 0 || nn >= (int)N.size()) nn = -1; missing = missing || nn < 0;
        uint32_t c = first[v]; while (c != NONE && (key[c].t != t || key[c].n != nn)) c = key[c].next;
        if (c == NONE) { c = (uint32_t)m.P.size(); m.P.push_back(P[v]); m.N.push_back(nn < 0 ? V{} : unit(N[nn])); m.UV.push_back(t < 0 ? V2{} : U[t]); if (colours) { m.C.resize(m.P.size() - 1, .5f); m.C.push_back(C[v]); } key.push_back({t, nn, first[v]}); first[v] = c; }
        if (face.empty() || face.back() != c) face.push_back(c);
      }
      while (face.size() > 3 && face.front() == face.back()) face.pop_back();
      if (!ok || face.size() < 3) bad++; else polygon(m.P, face, [&](uint32_t x, uint32_t y, uint32_t z) { m.T.insert(m.T.end(), {x, y, z}); m.triPart.push_back(part); need.push_back(missing); });
    } else if (n == 6 && !memcmp(a, "usemtl", 6)) { string w = l.rest(); auto it = ids.find(w); if (it == ids.end()) { part = ids[w] = (int)m.parts.size(); m.parts.push_back({}); m.parts.back().name = w; } else part = it->second; }
    else if (n == 6 && !memcmp(a, "mtllib", 6)) readMtl(path, l.rest(), m, ids);
    l.next();
  }
  if (colours) { m.C.resize(m.P.size(), .5f); for (auto& q : m.parts) q.points = true; } if (bad) note(path, std::to_string(bad) + " broken faces are left out.");
}
inline void readStl(const string& path, const Bytes& f, Mesh& m, vector<char>& need) {
  uint32_t n = 0; if (f.size() >= 84) memcpy(&n, &f[80], 4); const bool text = f.size() > 5 && !memcmp(f.data(), "solid", 5), binary = f.size() >= 84 && (84 + (size_t)n * 50 == f.size() || !text);
  if (binary) { size_t have = (f.size() - 84) / 50; if (n > have) stop(path, "The file is not finished: " + std::to_string(have) + " of " + std::to_string(n) + " triangles arrived. Download it again."); m.P.resize((size_t)n * 3); for (size_t i = 0; i < n; i++) for (int k = 0; k < 3; k++) { float q[3]; memcpy(q, &f[84 + i * 50 + 12 + k * 12], 12); m.P[i * 3 + k] = {q[0], q[1], q[2]}; } }
  else { const char *p = (const char*)f.data(), *e = p + f.size(); while (p < e) { while (p < e && (unsigned char)*p <= ' ') p++; const char* a = p; while (p < e && (unsigned char)*p > ' ') p++; if (p - a == 6 && lowerCase(string(a, 6)) == "vertex") { V q; q.x = finite(number(p, e)); q.y = finite(number(p, e)); q.z = finite(number(p, e)); m.P.push_back(q); } } m.P.resize(m.P.size() / 3 * 3); }
  const size_t c = m.P.size(); m.N.resize(c); m.UV.resize(c); m.T.resize(c); for (size_t i = 0; i < c; i++) m.T[i] = (uint32_t)i; m.triPart.assign(c / 3, 0); need.assign(c / 3, 1); m.parts.resize(1); m.parts[0].name = "stl";
}
inline void readPly(const string& path, const Bytes& f, Mesh& m, vector<char>& need) {
  const char *p = (const char*)f.data(), *e = p + f.size(); struct Prop { int type, count, use; }; struct Elem { string name; size_t n; vector<Prop> props; }; vector<Elem> el; int mode = 0; string pic; bool done = false;  // mode: 0 text, 1 little, 2 big
  auto type = [](const string& t) { return t == "char" || t == "int8" ? 1 : t == "uchar" || t == "uint8" ? 2 : t == "short" || t == "int16" ? 3 : t == "ushort" || t == "uint16" ? 4 : t == "int" || t == "int32" ? 5 : t == "uint" || t == "uint32" ? 6 : t == "float" || t == "float32" ? 7 : t == "double" || t == "float64" ? 8 : 0; };
  auto bad = [&](const string& w) { stop(path, "The .ply file is damaged or not finished (" + w + "). Download it again."); };
  while (p < e && !done) {
    Line l{p, e}; string w = l.word(); if (w == "format") { string t = l.word(); mode = t == "ascii" ? 0 : t == "binary_little_endian" ? 1 : 2; } else if (w == "comment") { if (l.word() == "TextureFile") pic = l.rest(); } else if (w == "element") { string n = l.word(); double c = number(p, e); if (c < 0 || c > 1e9) bad("impossible size"); el.push_back({n, (size_t)c, {}}); }
    else if (w == "property" && !el.empty()) { string t = l.word(); Prop q{0, 0, -1}; if (t == "list") { q.count = type(l.word()); t = l.word(); if (!q.count) bad("unknown number type"); } q.type = type(t); if (!q.type) bad("unknown number type"); string n = l.word(); const char* names[] = {"x", "y", "z", "nx", "ny", "nz", "red", "green", "blue", "s", "t", "u", "v", "texture_u", "texture_v", "diffuse_red", "diffuse_green", "diffuse_blue", "r", "g", "b"}; const int uses[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 9, 10, 9, 10, 6, 7, 8, 6, 7, 8}; if (!q.count) { for (int i = 0; i < 21; i++) if (n == names[i]) q.use = uses[i]; } else if (n == "vertex_indices" || n == "vertex_index") q.use = 20; el.back().props.push_back(q); }
    else if (w == "end_header") done = true;
    l.next();
  }
  if (!done) bad("no end of the header");
  auto value = [&](int t) -> double {
    if (!mode) { while (p < e && (unsigned char)*p <= ' ') p++; if (p >= e) bad("too few numbers"); return number(p, e); }
    static const int size[] = {0, 1, 1, 2, 2, 4, 4, 4, 8}; const int s = size[t]; if (e - p < s) bad("too few numbers"); unsigned char b[8]; for (int i = 0; i < s; i++) b[mode == 2 ? s - 1 - i : i] = (unsigned char)p[i]; p += s;
    switch (t) { case 1: return (signed char)b[0]; case 2: return b[0]; case 3: { int16_t v; memcpy(&v, b, 2); return v; } case 4: { uint16_t v; memcpy(&v, b, 2); return v; } case 5: { int32_t v; memcpy(&v, b, 4); return v; } case 6: { uint32_t v; memcpy(&v, b, 4); return v; } case 7: { float v; memcpy(&v, b, 4); return v; } default: { double v; memcpy(&v, b, 8); return v; } }
  };
  bool hasN = false, hasC = false, hasU = false; vector<uint32_t> face, clean; size_t broken = 0;
  for (auto& q : el) {
    const bool vert = q.name == "vertex"; if (vert && q.n > f.size()) bad("impossible size"); if (vert) for (auto& r : q.props) { hasN = hasN || r.use == 3; hasC = hasC || r.use == 6; hasU = hasU || r.use == 9; if (r.use >= 6 && r.use <= 8) r.count = 0; }
    for (size_t i = 0; i < q.n; i++) {
      float s[11] = {}; if (q.props.empty()) break;
      for (auto& r : q.props) {
        if (!r.count) { double v = value(r.type); if (vert && r.use >= 0 && r.use < 11) s[r.use] = r.use >= 6 && r.use <= 8 ? (float)(r.type == 2 ? v / 255 : r.type == 4 ? v / 65535 : r.type < 7 ? v / 255 : v) : finite(v); continue; }
        const double c = value(r.count); if (c < 0 || c > 1e6) bad("impossible size"); if (r.use == 20) face.clear(); for (int k = 0; k < (int)c; k++) { double v = value(r.type); if (r.use == 20) face.push_back(v >= 0 && v < 4e9 ? (uint32_t)v : NONE); }
        if (r.use == 20 && q.name == "face") { bool ok = face.size() >= 3; for (auto v : face) ok = ok && v < m.P.size(); if (!ok) { broken++; continue; } polygon(m.P, face, [&](uint32_t x, uint32_t y, uint32_t z) { m.T.insert(m.T.end(), {x, y, z}); m.triPart.push_back(0); need.push_back(!hasN); }); }
      }
      if (vert) { m.P.push_back({s[0], s[1], s[2]}); m.N.push_back(hasN ? unit({s[3], s[4], s[5]}) : V{}); m.UV.push_back({s[9], hasU ? 1 - s[10] : 0}); if (hasC) m.C.push_back(inkOf({lin(clamp(s[6])), lin(clamp(s[7])), lin(clamp(s[8]))})); }
    }
  }
  m.parts.resize(1); m.parts[0].name = "ply"; m.parts[0].points = hasC; if (broken) note(path, std::to_string(broken) + " broken faces are left out.");
  if (m.T.empty()) stop(path, "This .ply has " + std::to_string(m.P.size()) + " points but no surface (a scan or a Gaussian splat).\nFix: look for a mesh version, or make a surface in MeshLab or Blender and save that as .glb.");
  if (hasU && !pic.empty()) { Bytes b; Img im; string why = readNear(folder(path), pic, b) ? im.read(b.data(), b.size()) : "file not found"; if (why.empty()) inkPicture(m.parts[0], im, {1, 1, 1}, 1, -1); else note(path, "the picture " + pic + " cannot be used (" + why + ")."); }
}
}  // namespace meshio

inline Mesh& Mesh::smoothNormals(float deg) { meshio::crease(*this, deg, vector<char>(T.size() / 3, 1)); return *this; }

inline Mesh Mesh::load(const string& path) {
  using namespace meshio; Mesh m; vector<char> need;
  try {
    Bytes f; m.name = leaf(path); if (!readFile(path, f)) stop(path, "The file was not found or is empty. Check the name and the folder you start the program from.");
    const char* s = (const char*)f.data(); const string ext = lowerCase(path.substr(std::min(path.size(), path.find_last_of('.') == string::npos ? path.size() : path.find_last_of('.')))), head = lowerCase(string(s, std::min(f.size(), (size_t)64))); const size_t ink = head.find_first_not_of(" \t\r\n");
    if (ink != string::npos && head[ink] == '<' && ext != ".dae") stop(path, "This is a web page, not a model. Open the page in a browser and use its Download or Raw button.");
    if (head.compare(0, 11, "version htt") == 0) stop(path, "This is only a Git LFS pointer, not the model. Use the Download button on the page, or run  git lfs pull.");
    if (head.compare(0, 4, "gltf") == 0 || ext == ".gltf" || ext == ".glb") { Gltf g(path, m, need); g.load(std::move(f)); }
    else if (ext == ".ply" || head.compare(0, 4, "ply\n") == 0 || head.compare(0, 4, "ply\r") == 0) readPly(path, f, m, need);
    else if (ext == ".stl") readStl(path, f, m, need); else if (ext == ".obj") readObj(path, f, m, need);
    else stop(path, "Only .glb, .gltf, .obj, .stl and .ply can be read, this is \"" + ext + "\".\nFix: unzip it first if it is a .zip; open other formats in Blender (free) and use File > Export > glTF 2.0 (.glb).");
    size_t k = 0; for (size_t t = 0; t < m.T.size() / 3; t++) { bool ok = true; for (int c = 0; c < 3; c++) { V p = m.P[m.T[t * 3 + c]]; ok = ok && fabsf(p.x) < 1e18f && fabsf(p.y) < 1e18f && fabsf(p.z) < 1e18f; } if (!ok) continue; for (int c = 0; c < 3; c++) m.T[k * 3 + c] = m.T[t * 3 + c]; m.triPart[k] = m.triPart[t]; need[k++] = need[t]; }
    if (k * 3 < m.T.size()) note(path, std::to_string(m.T.size() / 3 - k) + " triangles without a real position are left out.");
    m.T.resize(k * 3); m.triPart.resize(k); need.resize(k);
    if (!k) stop(path, "There is no surface in this file (no triangles).");
    if (k > 200000000u) stop(path, "It has too many triangles. Make it smaller in Blender with the Decimate modifier.");
    bool points = false, any = false; for (auto& p : m.parts) points = points || p.points; if (!points) m.C.clear(); for (char c : need) any = any || c; if (any) crease(m, 40, need);
    m.bounds(); m.build(); vector<double> sum(m.parts.size()), all(m.parts.size());  // the average ink counts what is really used of a picture
    const int probes = std::min(64, 1 + (int)(20000 / k));
    for (size_t t = 0; t < k; t++) {
      MeshHit h; h.tri = (int)t; h.part = m.triPart[t]; Part& p = m.parts[h.part]; p.tris++; if (p.tex.empty() && !p.points) continue;
      const uint32_t* q = &m.T[t * 3]; double a = len(cross(m.P[q[1]] - m.P[q[0]], m.P[q[2]] - m.P[q[0]])) + 1e-30;
      for (int i = 0; i < probes; i++) { h.u = rnd((int)t, i, 1); h.v = rnd((int)t, i, 2); if (h.u + h.v > 1) { h.u = 1 - h.u; h.v = 1 - h.v; } sum[h.part] += a * m.inkAt(h); all[h.part] += a; }
    }
    for (size_t i = 0; i < sum.size(); i++) if (all[i] > 0) m.parts[i].ink = clamp((float)(sum[i] / all[i]));
  } catch (const std::exception&) { stop(path, "There is not enough memory for it, or the file is damaged. Try a smaller version of the model (Blender: Decimate modifier)."); }
  return m;
}

inline string Mesh::info() const {
  char b[400]; V d = hi - lo; snprintf(b, sizeof b, "%s: %d triangles, %d points, %.3g wide x %.3g high x %.3g deep\n", name.c_str(), (int)(T.size() / 3), (int)P.size(), d.x, d.y, d.z); string s = b; int shown = 0, more = 0;
  for (size_t i = 0; i < parts.size(); i++) { const Part& p = parts[i]; if (!p.tris) continue; if (++shown > 40) { more++; continue; } snprintf(b, sizeof b, "  part %d \"%.60s\": %d triangles, ink %.2f, gloss %.2f", (int)i, p.name.c_str(), p.tris, p.ink, p.gloss); s += b; if (p.tw) { snprintf(b, sizeof b, ", picture %d x %d%s", p.tw, p.th, p.hole.empty() ? "" : " with cut-outs"); s += b; } else if (p.points) s += ", coloured points"; s += "\n"; }
  if (more) s += "  and " + std::to_string(more) + " more parts\n";
  if (!righted && name.size() > 4 && meshio::lowerCase(name.substr(name.size() - 4)) == ".stl") s += "  (if it lies on its back, use upright('z'))\n";
  return s;
}
}  // namespace ht
