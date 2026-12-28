// xray.hpp - the exposure. For every pixel it adds up how much of each material the ray passes through:
// distance out minus distance in, for every closed form, times how strongly the material stops X-rays.
// Nothing is lit and nothing casts a shadow. Colour says WHAT it is, brightness says HOW MUCH of it there is.
#pragma once
#include "form.hpp"
#include "page.hpp"
namespace ht {

// How strongly one centimetre stops X-rays of 60 keV (from the NIST tables, times the density), sorted into the three groups a baggage scanner shows:
// soft = light atoms (water, wood, plastic, flesh), hard = middle atoms (bone, shell, glass, aluminium), metal = heavy atoms
struct Mat {
  float soft = 0, hard = 0, metal = 0, wall = 0, core = 0;  // wall > 0: not solid, but a skin this thick in cm; core: how solid the inside still is, 0..1
  Mat thin(float cm, float inside = 0) const { Mat m = *this; m.wall = cm; m.core = inside; return m; }  // steel().thin(.05f): a box of sheet steel, half a millimetre. bone().thin(.1f, .3f): hard outside, spongy inside
  Mat times(float k) const { Mat m = *this; m.soft *= k; m.hard *= k; m.metal *= k; return m; }  // fainter or stronger than in reality
  Mat operator+(const Mat& o) const { Mat m = *this; m.soft += o.soft; m.hard += o.hard; m.metal += o.metal; return m; }  // a mixture
};
namespace mat {
inline Mat air() { return {}; }
inline Mat water() { return {.206f}; }   inline Mat flesh() { return {.217f}; }     inline Mat fat() { return {.187f}; }    inline Mat lung() { return {.055f}; }  // lung is mostly air
inline Mat blood() { return {.22f}; }    inline Mat cartilage() { return {.20f, .06f}; } inline Mat leaf() { return {.17f}; }
inline Mat wood() { return {.105f}; }    inline Mat hardwood() { return {.14f}; }   inline Mat paper() { return {.16f}; }   inline Mat cloth() { return {.09f}; }  inline Mat leather() { return {.19f}; }
inline Mat plastic() { return {.20f}; }  inline Mat rubber() { return {.25f}; }     inline Mat foam() { return {.012f}; }   inline Mat food() { return {.19f}; }   inline Mat amber() { return {.21f}; }
inline Mat bone() { return {.06f, .54f}; }  inline Mat spongy() { return {.10f, .16f}; }  inline Mat tooth() { return {0, 1.0f}; }
inline Mat shell() { return {0, .80f}; }    inline Mat stone() { return {0, .70f}; }     inline Mat glass() { return {.05f, .55f}; }  inline Mat ceramic() { return {.05f, .62f}; }  inline Mat aluminium() { return {0, .75f}; }  inline Mat silicon() { return {0, .75f}; }
inline Mat steel() { return {0, 0, 9.5f}; } inline Mat iron() { return steel(); } inline Mat zinc() { return {0, 0, 11}; } inline Mat brass() { return {0, 0, 13}; } inline Mat copper() { return {0, 0, 14.3f}; } inline Mat tin() { return {0, 0, 44}; }
inline Mat silver() { return {0, 0, 60}; } inline Mat lead() { return {0, 0, 57}; } inline Mat gold() { return {0, 0, 87}; } inline Mat tungsten() { return {0, 0, 72}; }
}  // namespace mat

// How the numbers become a picture
struct Look {
  // seven colours from nothing to very thick, one row per group
  Ink soft[7] = {hex("#FFFFFF"), hex("#FFF1DA"), hex("#FFD08A"), hex("#F79A36"), hex("#D0620F"), hex("#8A3507"), hex("#3E1404")};
  Ink hard[7] = {hex("#FFFFFF"), hex("#DDF6EC"), hex("#A0E0C8"), hex("#3FB29C"), hex("#0B7C82"), hex("#064B5C"), hex("#021C28")};
  Ink metal[7] = {hex("#FFFFFF"), hex("#DFE9FE"), hex("#A3BFF6"), hex("#4A79DE"), hex("#1A3C9E"), hex("#0B1A52"), hex("#03060F")};
  bool grey = false;       // medical film: thick is white, nothing is black
  bool dark = false;       // grey the other way round, like a print on paper: thick is dark, nothing is white
  Ink base = hex("#E9F3FF");  // colour of the light behind the film (grey only)
  float exposure = 1;      // 2 = everything looks twice as thick. The one knob to turn when a picture is too pale or too dark. Keep it fixed within a shot
  float curve = .72f;      // how thin and thick share the scale: .5 lifts thin things, 1 is harder
  float pull[3] = {1, 2.6f, 3.2f};  // how much a group wins the colour where several lie behind each other
  float weigh[3] = {1, 1, 1};       // how much a group counts for the darkness
  float show[3] = {1, 1, 1};        // take a group out of the picture: {0,1,1} strips everything soft, like the button on a baggage scanner
  float edge = .55f, crisp = .5f;   // edge enhancement: fine (about 2 units) and wide (about 9 units)
  float grain = 1, lines = .5f;     // detector noise and the faint rows of a line scanner
  float scan = 2; int scanFrom = 0; // 0..1: how much of the picture the scan line has read already. 0 left to right, 1 right to left, 2 top down, 3 upwards
  float see = 1;                    // 0..1 the whole exposure fades in
  static Look colour() { return {}; }
  static Look film() { Look l; l.grey = true; l.curve = .9f; l.weigh[0] = .8f; l.weigh[1] = 1.9f; l.edge = .5f; l.crisp = .8f; l.lines = 0; l.grain = 1.6f; return l; }  // hospital film on a light box
  static Look scanner() { Look l; l.edge = .8f; l.crisp = .6f; l.lines = 1.4f; l.grain = 1.3f; return l; }                                // baggage scanner: harder edges, visible rows
  static Look print() { Look l; l.grey = l.dark = true; l.base = hex("#FBF7EC"); l.edge = .4f; l.grain = 1.2f; l.lines = 0; return l; }             // dark on warm white paper, for flowers, shells and art prints
  Look& only(float s, float h, float m) { show[0] = s; show[1] = h; show[2] = m; return *this; }
};

struct Kit;  // things.hpp: several forms with their materials
class XRay {
 public:
  Cam cam; float x = 0, y = 0, w = pageSize().x, h = pageSize().y;  // the page rectangle this exposure fills
  // Put a form in the way of the rays. in = the material it sits in: that much is taken away again, so a bone in flesh is not counted as flesh AND bone,
  // and mat::air() in glass() makes a hole. The outer form must be put too
  void put(const Form& f, const Mat& m, const At& a = {}, const Mat& in = {}) { const Form* q = &f; if (local(q)) { kept.push_back(f); q = &kept.back(); } items.push_back({q, m, in, a, see, cover}); }
  void put(Form&& f, const Mat& m, const At& a = {}, const Mat& in = {}) { kept.push_back(std::move(f)); items.push_back({&kept.back(), m, in, a, see, cover}); }  // built new for this moment: bent wires, moving cloth
  void put(const Kit& k, const At& a = {});
  void put(Kit&& k, const At& a = {});
  // For everything put after it. fade 0..1; wipe(x, y in page units) gives 0..1: peel a layer off with a line, a circle, anything
  void fade(float s) { see = s; }
  void wipe(std::function<float(float, float)> fn) { cover = std::make_shared<std::function<float(float, float)>>(std::move(fn)); }
  void all() { see = 1; cover.reset(); }
  // flat metal letters or shapes lying on the detector: page units, thickness in cm
  void plate(const Shape& s, const Mat& m, float cm) { plates.push_back({s, m, cm, see}); }
  V2 project(V p) const { return cam.project(p, x, y, w, h); }  // where a point of the scene lands on the page, for pointers and labels

  struct Item { const Form* f; Mat m, in; At a; float see; std::shared_ptr<std::function<float(float, float)>> cover; };
  struct Plate { Shape s; Mat m; float cm, see; };
  const char* top = nullptr;  // set by expose()
  bool local(const void* q) const { char here; const uintptr_t a = (uintptr_t)&here, b = (uintptr_t)q; return top && b > a && b < (uintptr_t)top; }  // is this a variable inside the scene function? It is gone before the picture is made, so it has to be copied
  vector<Item> items; std::deque<Form> kept; vector<Plate> plates;
 private:
  float see = 1; std::shared_ptr<std::function<float(float, float)>> cover;
};

namespace detail {
struct Ramp { float v[1025][3]; void build(const Ink* k) { static const float at[7] = {0, .10f, .27f, .48f, .69f, .86f, 1.001f}; for (int i = 0; i <= 1024; i++) { float q = i / 1024.f; int s = 0; while (s < 5 && q > at[s + 1]) s++; float u = (q - at[s]) / (at[s + 1] - at[s]); const float a[3] = {k[s].r, k[s].g, k[s].b}, b[3] = {k[s + 1].r, k[s + 1].g, k[s + 1].b}; for (int c = 0; c < 3; c++) v[i][c] = logf(std::max(.004f, mix(a[c], b[c], u))); } } };
struct Shot { const XRay::Item* it; vector<int> X, Y; vector<float> iz, cs; vector<V> c; int x0, x1, y0, y1; bool near = false, flip = false; };
constexpr float NEARZ = .5f;
}  // namespace detail

// Take the picture. scene(x, t) puts the things in place for the moment t; it is called several times per picture, a little later each time, which gives soft edges and motion blur
inline void expose(Page& page, float t, const std::function<void(XRay&, float)>& scene, const Look& look = {}, int looks = 6, float shutter = .5f, float fps = 24) {
  using namespace detail; if (quality() < .9f) looks = std::max(2, looks / 3); if (page.keep) looks = std::max(1, looks / 2);
  const float px = page.W / page.w, q = quality(); XRay first; char mark = 0; first.top = &mark; scene(first, t); const int PX = (int)floorf(first.x * px + .5f), PY = (int)floorf(first.y * px + .5f), PW = std::max(4, (int)(first.w * px + .5f)), PH = std::max(4, (int)(first.h * px + .5f)), W = std::max(4, (int)(PW * q)), H = std::max(4, (int)(PH * q)); const float s = W / first.w;  // pixels per page unit
  vector<float> S((size_t)W * H * 3, 0), D3; const bool keep = page.keep; if (keep) D3.assign((size_t)W * H * 3, 0); vector<uint8_t> leak; if (keep) leak.assign(first.items.size(), 0);
  Ramp ramp[3]; ramp[0].build(look.soft); ramp[1].build(look.hard); ramp[2].build(look.metal); const int BH = 48, bands = (H + BH - 1) / BH; float hill[2049]; for (int i = 0; i <= 2048; i++) { float x = expf((i / 2048.f) * 16 - 9), p = powf(x, look.curve); hill[i] = p / (p + 1); } auto tone = [&](float d) { if (d <= 1.3e-4f) return d * 12.f; float g = (logf(d) + 9) * 128; int i = std::min(2047, (int)g); return mix(hill[i], hill[i + 1], g - i); };
  vector<uint32_t> bandCount(bands, 0);
  for (int k = 0; k < looks; k++) {
    XRay R; if (k == 0) R = std::move(first); else { R.top = &mark; scene(R, t + shutter / fps * k / looks); }
    float jx = .7548777f * (k + 1), jy = .5698403f * (k + 1); jx = looks > 1 ? jx - floorf(jx) - .5f : 0; jy = looks > 1 ? jy - floorf(jy) - .5f : 0; V f, r, u; R.cam.axes(f, r, u); const bool flat = R.cam.flat; const float F = H * .5f / tanf(R.cam.fov * .5f * DEG), dist = std::max(1e-3f, len(R.cam.at - R.cam.eye)), cx = W * .5f + jx, cy = H * .5f + jy, iF = 1 / F, id = 1 / dist;
    // project every form
    const int n = (int)R.items.size(); vector<Shot> shots(n); std::atomic<int> nx{0}; auto prep = [&] { int i; while ((i = nx++) < n) { const auto& it = R.items[i]; Shot& a = shots[i]; a.it = &it; const Form& fm = *it.f; const size_t m = fm.P.size(); if (it.see <= .002f || !m) { a.x0 = 1; a.x1 = 0; a.y0 = 1; a.y1 = 0; continue; }
      a.X.resize(m); a.Y.resize(m); a.iz.resize(m); a.cs.resize(m); a.flip = dot(it.a.x, cross(it.a.y, it.a.z)) < 0; const At inv = it.a.inverse(); const bool wall = it.m.wall > 0 || fm.sheet; float lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f; bool some = false; vector<V> c(m);
      for (size_t j = 0; j < m; j++) { V p = it.a(fm.P[j]) - R.cam.eye; V q{dot(p, r), dot(p, u), dot(p, f)}; c[j] = q; if (!flat && q.z < NEARZ) { a.near = true; a.iz[j] = 0; } else { float iz = flat ? id : 1 / q.z, X = q.x * iz * F + cx, Y = cy - q.y * iz * F; a.iz[j] = flat ? q.z : iz; X = clamp(X, -4e6f, 4e6f); Y = clamp(Y, -4e6f, 4e6f); a.X[j] = (int)lrintf(X * 256); a.Y[j] = (int)lrintf(Y * 256); lx = std::min(lx, X); hx = std::max(hx, X); ly = std::min(ly, Y); hy = std::max(hy, Y); some = true; }
        if (wall) { const V& N = fm.N[j]; V nw{dot(inv.x, N), dot(inv.y, N), dot(inv.z, N)}; V d = flat ? f : p; a.cs[j] = dot(d, nw) / std::max(1e-9f, len(d) * len(nw)); } }
      if (a.near) { a.c.swap(c); a.x0 = 0; a.x1 = W - 1; a.y0 = 0; a.y1 = H - 1; if (!some) { a.x0 = 1; a.x1 = 0; } } else { a.x0 = std::max(0, (int)floorf(lx) - 1); a.x1 = std::min(W - 1, (int)ceilf(hx) + 1); a.y0 = std::max(0, (int)floorf(ly) - 1); a.y1 = std::min(H - 1, (int)ceilf(hy) + 1); } } };
    { vector<std::thread> th; int nt = std::min(threads(), std::max(1, n)); for (int i = 1; i < nt; i++) th.emplace_back(prep); prep(); for (auto& a : th) a.join(); }
    vector<vector<float>> plate(R.plates.size()); for (size_t i = 0; i < R.plates.size(); i++) { plate[i].assign((size_t)W * H, 0); Page tmp(W, H, R.w, R.h); Shape sh = R.plates[i].s; sh.move(-R.x, -R.y); tmp.raster(sh, [&](size_t q, float c) { plate[i][q] = c; }); }
    std::atomic<int> nb{0}; auto work = [&] {
      vector<float> A((size_t)W * BH * 3), so((size_t)W * BH), sh((size_t)W * BH); vector<int8_t> net((size_t)W * BH); int b; while ((b = nb++) < bands) {
        const int B0 = b * BH, B1 = std::min(H, B0 + BH) - 1; std::fill(A.begin(), A.end(), 0.f);
        for (int i = 0; i < n; i++) { const Shot& a = shots[i]; const int y0 = std::max(B0, a.y0), y1 = std::min(B1, a.y1), x0 = a.x0, x1 = a.x1; if (y0 > y1 || x0 > x1) continue; const auto& it = *a.it; const Form& fm = *it.f; const bool wall = it.m.wall > 0 || fm.sheet, solid = !fm.sheet && (it.m.wall <= 0 || it.m.core > 0 || it.in.soft + it.in.hard + it.in.metal > 0), light = flat;
          for (int y = y0; y <= y1; y++) { size_t o = (size_t)(y - B0) * W + x0; int c = x1 - x0 + 1; if (solid) { memset(&so[o], 0, c * 4); memset(&net[o], 0, c); } if (wall) memset(&sh[o], 0, c * 4); }
          bool any = false;
          auto tri = [&](int64_t X0, int64_t Y0, int64_t X1, int64_t Y1, int64_t X2, int64_t Y2, float ia, float ib, float ic, float ca, float cb, float cc) {
            int64_t ar = (X1 - X0) * (Y2 - Y0) - (Y1 - Y0) * (X2 - X0); if (!ar) return; int sg = 1; if (ar < 0) { std::swap(X1, X2); std::swap(Y1, Y2); std::swap(ib, ic); std::swap(cb, cc); ar = -ar; sg = -1; }
            const int bx0 = (int)std::max<int64_t>(x0, (std::min(X0, std::min(X1, X2)) + 127) >> 8), bx1 = (int)std::min<int64_t>(x1, (std::max(X0, std::max(X1, X2)) + 128) >> 8), by0 = (int)std::max<int64_t>(y0, (std::min(Y0, std::min(Y1, Y2)) + 127) >> 8), by1 = (int)std::min<int64_t>(y1, (std::max(Y0, std::max(Y1, Y2)) + 128) >> 8); if (bx0 > bx1 || by0 > by1) return;
            auto tl = [](int64_t dx, int64_t dy) { return (int64_t)((dy < 0 || (dy == 0 && dx > 0)) ? 0 : -1); }; const int64_t e0 = -(Y2 - Y1) * 256, e1 = -(Y0 - Y2) * 256, e2 = -(Y1 - Y0) * 256, f0 = (X2 - X1) * 256, f1 = (X0 - X2) * 256, f2 = (X1 - X0) * 256; const int64_t qx = (int64_t)bx0 << 8, qy = (int64_t)by0 << 8;
            int64_t w0 = (X2 - X1) * (qy - Y1) - (Y2 - Y1) * (qx - X1) + tl(X2 - X1, Y2 - Y1), w1 = (X0 - X2) * (qy - Y2) - (Y0 - Y2) * (qx - X2) + tl(X0 - X2, Y0 - Y2), w2 = (X1 - X0) * (qy - Y0) - (Y1 - Y0) * (qx - X0) + tl(X1 - X0, Y1 - Y0); const float iar = 1.f / ar; const int dirS = (sg > 0) == !a.flip ? 1 : -1; const int c = bx1 - bx0; any = true;
            for (int y = by0; y <= by1; y++, w0 += f0, w1 += f1, w2 += f2) { int i0 = 0, i1 = c; for (int e = 0; e < 3; e++) { const int64_t v = e == 0 ? w0 : e == 1 ? w1 : w2, d = e == 0 ? e0 : e == 1 ? e1 : e2; if (d == 0) { if (v < 0) i1 = -1; } else if (d > 0) { if (v < 0) i0 = (int)std::max<int64_t>(i0, (-v + d - 1) / d); } else { if (v < 0) i1 = -1; else i1 = (int)std::min<int64_t>(i1, v / -d); } }
              if (i0 > i1) continue; const size_t o = (size_t)(y - B0) * W + bx0; const float dy = (cy - y) * iF, dy2 = 1 + dy * dy; const float l0 = w0 * iar, l1 = w1 * iar, l2 = w2 * iar, s0 = e0 * iar, s1 = e1 * iar, s2 = e2 * iar;
              if (solid) { float z = l0 * ia + l1 * ib + l2 * ic; const float zs = s0 * ia + s1 * ib + s2 * ic; float* O = &so[o]; int8_t* Q = &net[o]; if (light) for (int x = i0; x <= i1; x++) { O[x] += dirS * (z + zs * x); Q[x] += (int8_t)dirS; } else { const float dx0 = (bx0 - cx) * iF; for (int x = i0; x <= i1; x++) { float dx = dx0 + x * iF; O[x] += dirS * sqrtf(dx * dx + dy2) / (z + zs * x); Q[x] += (int8_t)dirS; } } }
              if (wall) { const float g = l0 * ca + l1 * cb + l2 * cc, gs = s0 * ca + s1 * cb + s2 * cc; float* O = &sh[o]; for (int x = i0; x <= i1; x++) O[x] += 1 / std::max(.14f, fabsf(g + gs * x)); } } };
          const uint32_t* T = fm.T.data(); const size_t nt = fm.T.size(); const int lim0 = (y0 << 8) - 256, lim1 = (y1 << 8) + 256; const int *VX = a.X.data(), *VY = a.Y.data(); const float *Z = a.iz.data(), *CS = a.cs.data();
          if (!a.near) for (size_t j = 0; j < nt; j += 3) { const uint32_t p0 = T[j], p1 = T[j + 1], p2 = T[j + 2]; const int ya = VY[p0], yb = VY[p1], yc = VY[p2]; if ((ya < lim0 && yb < lim0 && yc < lim0) || (ya > lim1 && yb > lim1 && yc > lim1)) continue; tri(VX[p0], ya, VX[p1], yb, VX[p2], yc, Z[p0], Z[p1], Z[p2], CS[p0], CS[p1], CS[p2]); }
          else for (size_t j = 0; j < nt; j += 3) { const uint32_t p[3] = {T[j], T[j + 1], T[j + 2]}; V pv[4]; float pc[4]; int np = 0; for (int e = 0; e < 3; e++) { V g = a.c[p[e]], g2 = a.c[p[(e + 1) % 3]]; float c0 = CS[p[e]], c1 = CS[p[(e + 1) % 3]]; bool in0 = g.z > NEARZ, in1 = g2.z > NEARZ; if (in0) { pv[np] = g; pc[np++] = c0; } if (in0 != in1) { float t = (NEARZ + 1e-4f - g.z) / (g2.z - g.z); pv[np] = mix(g, g2, t); pc[np++] = mix(c0, c1, t); } } auto fx = [&](V g) { return V2{clamp(g.x / g.z * F + cx, -4e6f, 4e6f), clamp(cy - g.y / g.z * F, -4e6f, 4e6f)}; };
            for (int e = 1; e + 1 < np; e++) { V2 A0 = fx(pv[0]), A1 = fx(pv[e]), A2 = fx(pv[e + 1]); tri(llrintf(A0.x * 256), llrintf(A0.y * 256), llrintf(A1.x * 256), llrintf(A1.y * 256), llrintf(A2.x * 256), llrintf(A2.y * 256), 1 / pv[0].z, 1 / pv[e].z, 1 / pv[e + 1].z, pc[0], pc[e], pc[e + 1]); } }
          if (!any) continue; const float g = it.see * look.exposure, in = it.m.wall > 0 ? it.m.core : 1, wl = it.m.wall > 0 ? it.m.wall : .02f; float ms[3], mw[3]; { const float a3[3] = {it.m.soft, it.m.hard, it.m.metal}, b3[3] = {it.in.soft, it.in.hard, it.in.metal}; for (int c = 0; c < 3; c++) { ms[c] = (a3[c] * in - b3[c]) * look.show[c] * look.weigh[c] * g; mw[c] = a3[c] * wl * look.show[c] * look.weigh[c] * g; } } const auto* cov = it.cover.get();
          for (int y = y0; y <= y1; y++) { size_t o = (size_t)(y - B0) * W + x0; float* D = &A[o * 3]; float last = 0; for (int x = 0; x <= x1 - x0; x++) { float v = 0, w = wall ? sh[o + x] : 0; if (solid) { v = so[o + x]; int e = net[o + x]; if (e) { if (a.near && e > 0) v -= e * NEARZ; else { if (keep && k == 0) leak[i] = 1; v = last; } } if (v < 0) v = 0; last = v; } if (v == 0 && w == 0) continue; if (cov) { float c = (*cov)(R.x + (x0 + x + .5f) / s, R.y + (y + .5f) / s); v *= c; w *= c; } D[x * 3] += v * ms[0] + w * mw[0]; D[x * 3 + 1] += v * ms[1] + w * mw[1]; D[x * 3 + 2] += v * ms[2] + w * mw[2]; } } }
        for (size_t i = 0; i < R.plates.size(); i++) { const auto& p = R.plates[i]; const float g = p.cm * p.see * look.exposure; const float* c = &plate[i][(size_t)B0 * W]; for (size_t o = 0; o < (size_t)W * (B1 - B0 + 1); o++) if (c[o] > 0) { A[o * 3] += c[o] * g * p.m.soft * look.show[0] * look.weigh[0]; A[o * 3 + 1] += c[o] * g * p.m.hard * look.show[1] * look.weigh[1]; A[o * 3 + 2] += c[o] * g * p.m.metal * look.show[2] * look.weigh[2]; } }
        // absorption to colour: the total picks how dark, the shares pick the hue
        for (size_t o = 0; o < (size_t)W * (B1 - B0 + 1); o++) { float a0 = std::max(0.f, A[o * 3]), a1 = std::max(0.f, A[o * 3 + 1]), a2 = std::max(0.f, A[o * 3 + 2]), all = a0 + a1 + a2; float* C = &S[((size_t)B0 * W + o) * 3]; if (keep) { float* d = &D3[((size_t)B0 * W + o) * 3]; d[0] += a0 / looks; d[1] += a1 / looks; d[2] += a2 / looks; } if (all < 1e-7f) { const float bg = look.grey ? 0.f : 1.f; C[0] += bg; C[1] += bg; C[2] += bg; continue; }
          const float v = tone(all); if (look.grey) { C[0] += v; C[1] += v; C[2] += v; continue; } const float w0 = a0 * look.pull[0], w1 = a1 * look.pull[1], w2 = a2 * look.pull[2], iw = 1 / (w0 + w1 + w2); const float g = clamp(v) * 1024; const int gi = std::min(1023, (int)g); const float gf = g - gi; for (int c = 0; c < 3; c++) { float l = 0; if (w0 > 0) l += w0 * mix(ramp[0].v[gi][c], ramp[0].v[gi + 1][c], gf); if (w1 > 0) l += w1 * mix(ramp[1].v[gi][c], ramp[1].v[gi + 1][c], gf); if (w2 > 0) l += w2 * mix(ramp[2].v[gi][c], ramp[2].v[gi + 1][c], gf); C[c] += expf(l * iw); } } } };
    { vector<std::thread> th; int nt = std::min(threads(), bands); for (int i = 1; i < nt; i++) th.emplace_back(work); work(); for (auto& a : th) a.join(); }
    if (k == 0) first = std::move(R);
  }
  const float iv = 1.f / looks; for (auto& v : S) v *= iv;
  // edge enhancement, on brightness only so the colours keep their meaning
  vector<float> L((size_t)W * H), L1, L2; rows(H, [&](int y) { for (int x = 0; x < W; x++) { const float* c = &S[((size_t)y * W + x) * 3]; L[(size_t)y * W + x] = .30f * c[0] + .59f * c[1] + .11f * c[2]; } }); if (look.edge > 0) { L1 = L; soften(L1, W, H, 1.7f * s); } if (look.crisp > 0) { L2 = L; soften(L2, W, H, 8.5f * s); }
  if (keep) { const char* nm[3] = {"soft", "hard", "metal"}; const Ramp* rp = ramp; for (int g = 0; g < 3; g++) { Pass p{nm[g], W, H, 3, vector<float>((size_t)W * H * 3), first.x, first.y, first.w, first.h}; for (size_t i = 0; i < (size_t)W * H; i++) { int e = (int)(clamp(tone(D3[i * 3 + g])) * 1024); for (int c = 0; c < 3; c++) p.v[i * 3 + c] = expf(rp[g].v[e][c]); } page.passes.push_back(std::move(p)); } Pass p{"thickness", W, H, 1, vector<float>((size_t)W * H), first.x, first.y, first.w, first.h}; size_t thing = 0, dark = 0, pale = 0; for (size_t i = 0; i < (size_t)W * H; i++) { float v = tone(D3[i * 3] + D3[i * 3 + 1] + D3[i * 3 + 2]); p.v[i] = 1 - v; if (v > .02f) { thing++; dark += v > .90f; pale += v < .13f; } } page.passes.push_back(std::move(p)); Pass e{"before edges", W, H, 3, S, first.x, first.y, first.w, first.h}; page.passes.push_back(std::move(e));
    if (thing > (size_t)W * H / 200 && look.see > .9f && look.scan >= 1) { char b[200]; if (dark > thing * .30f) { snprintf(b, 200, "too thick: %d%% of the subject is nearly black. Lower Look::exposure (now %.2g) or make walls thinner", (int)(100 * dark / thing), look.exposure); page.notes.push_back(b); } else if (pale > thing * .72f) { snprintf(b, 200, "too pale: %d%% of the subject is almost white. Raise Look::exposure (now %.2g)", (int)(100 * pale / thing), look.exposure); page.notes.push_back(b); } }
    std::map<string, int> bad; for (size_t i = 0; i < leak.size() && i < first.items.size(); i++) if (leak[i]) bad[first.items[i].f->name.empty() ? "without a name (Form::call gives one)" : first.items[i].f->name]++; for (auto& b : bad) page.notes.push_back("form not closed: \"" + b.first + "\". Rays slip through its holes there. Use Mat::thin() for it, or close it in Blender"); }
  // the detector, then onto the page
  const int boil = page.frame; const float dim = look.see, su = clamp(look.scan); const bool scanning = look.scan < 1; const float ps = px;
  rows(PH, [&](int y) { const int Y = PY + y; if (Y < 0 || Y >= page.H) return; for (int x = 0; x < PW; x++) { const int X = PX + x; if (X < 0 || X >= page.W) continue; float gx = (x + .5f) * W / PW, gy = (y + .5f) * H / PH; float c[3], l, l1 = 0, l2 = 0; if (W == PW) { size_t i = (size_t)y * W + x; c[0] = S[i * 3]; c[1] = S[i * 3 + 1]; c[2] = S[i * 3 + 2]; l = L[i]; if (look.edge > 0) l1 = L1[i]; if (look.crisp > 0) l2 = L2[i]; } else { for (int k = 0; k < 3; k++) c[k] = sample(S, W, H, gx, gy, 3, k); l = sample(L, W, H, gx, gy); if (look.edge > 0) l1 = sample(L1, W, H, gx, gy); if (look.crisp > 0) l2 = sample(L2, W, H, gx, gy); }
    float add = 0; if (look.edge > 0) add += look.edge * (l - l1); if (look.crisp > 0) add += .45f * look.crisp * (l - l2); add = clamp(add, -.30f, .22f); const float uy = (y + .5f) / ps; const float thick = look.grey ? l : 1 - l;  // more noise where little gets through
    float n = (rnd(X, Y, 7 + boil) + rnd(X, Y, 1007 + boil) - 1) * .030f * look.grain * (.25f + .75f * thick); n += look.lines * thick * .012f * sinf(uy * TAU / 3.2f) + look.lines * .004f * (rnd((int)(uy / 2.5f), 3, 5) - .5f); float band = look.scanFrom < 2 ? (look.scanFrom == 1 ? 1 - (x + .5f) / PW : (x + .5f) / PW) : (look.scanFrom == 3 ? 1 - (y + .5f) / PH : (y + .5f) / PH), read = 1, glow = 0; if (scanning) { float d = (su - band) * (look.scanFrom < 2 ? first.w : first.h); read = smooth(-1.5f, 1.5f, d); glow = expf(-d * d / 26) + (d > 0 ? .30f * expf(-d / 46) : 0); if (su <= 0) read = glow = 0; }
    float* o = &page.C[((size_t)Y * page.W + X) * 3];
    if (look.grey) { float v = clamp(l + add * 1.15f); v = v * v * (1.62f - .62f * v); float film = .018f + .955f * v + n * 1.2f; if (look.dark) film = 1 - film; const float bs[3] = {look.base.r, look.base.g, look.base.b}; for (int k = 0; k < 3; k++) { float g = clamp(film * bs[k] + .012f * (k == 2)); g = mix((look.dark ? 1.f : .02f) * bs[k], g, read); g = mix(g, 1.f, clamp(glow * .5f)); o[k] = mix(o[k], g, dim); } }
    else for (int k = 0; k < 3; k++) { float g = clamp(c[k] + add * (.35f + .65f * clamp(c[k] * 1.6f)) + n * mix(.5f, 1.f, c[k])); g = mix(1.f, g, read); g = mix(g, k == 0 ? .30f : k == 1 ? .86f : .95f, clamp(glow * .85f)); o[k] *= mix(1.f, g, dim); } } });
}
}  // namespace ht
