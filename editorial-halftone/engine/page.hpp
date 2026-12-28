// page.hpp - the sheet of paper. Everything is printed with two plates only: one dark key ink and one spot colour.
#pragma once
#include "screen.hpp"
#include "shape.hpp"
#include "tone.hpp"
namespace ht {

struct Ink { float r, g, b; };
inline Ink hex(const char* s) { if (*s == '#') s++; unsigned v = (unsigned)strtoul(s, nullptr, 16); return {(float)(v >> 16 & 255), (float)(v >> 8 & 255), (float)(v & 255)}; }

struct Look {
  Ink paper = hex("#F6F0E1"), key = hex("#15161C"), spot = hex("#E4412B");
  float slipX = 1.6f, slipY = -1.1f;   // how far the colour plate sits off, in page units (0 = perfect printer)
  float grain = 1;                     // paper fibres and rough ink, 0..2
};
enum class Plate { Key, Spot, Paper };  // Paper = leave the sheet blank there (cuts through both inks)
struct Dotlet { float x, y, r; int id; float hx, hy, ink; };  // x, y, r may move; hx, hy is home

// Loose dots of different sizes packed into a form, big ones first, none touching: crowds, tests, globes, jars.
// inside(x, y) says where dots may go. Draw them with page.draw(); home is hx, hy, id is for rnd()
inline vector<Dotlet> packDots(std::function<bool(float, float)> inside, float x0, float y0, float x1, float y1, float rMax = 26, float rMin = 7, float gap = 4, int seed = 1) {
  vector<Dotlet> o; const float cell = 2 * rMax + gap; std::map<std::pair<int, int>, vector<int>> grid; int id = 0; for (int s = 0; s < 6; s++) { float R = rMax * powf(rMin / rMax, s / 5.f); int tries = (int)(3.2f * (x1 - x0) * (y1 - y0) / (R * R)); for (int k = 0; k < tries; k++) { id++; float x = mix(x0, x1, rnd(id, seed, 1)), y = mix(y0, y1, rnd(id, seed, 2)), r = R * mix(.88f, 1.1f, rnd(id, seed, 3)); bool ok = inside(x, y); for (int q = 0; q < 8 && ok; q++) ok = inside(x + r * cosf(q * TAU / 8), y + r * sinf(q * TAU / 8)); int gx = (int)floorf(x / cell), gy = (int)floorf(y / cell); for (int j = -1; j <= 1 && ok; j++) for (int i = -1; i <= 1 && ok; i++) { auto it = grid.find({gx + i, gy + j}); if (it != grid.end()) for (int n : it->second) if (hypotf(o[n].x - x, o[n].y - y) < o[n].r + r + gap) { ok = false; break; } } if (ok) { grid[{gx, gy}].push_back((int)o.size()); o.push_back({x, y, r, id, x, y, rnd(id, seed, 4)}); } } }
  return o;
}

class Page {
 public:
  int W, H; float w, h; Look look; int frame = 0;
  vector<float> K, R;
  struct Box { string text; float x0, y0, x1, y1, size; bool safe; }; vector<Box> texts;  // for the automatic check
  vector<Tone> seen; bool keepSeen = false;                                                // for the pass view
  Page(int W_, int H_, float w_, float h_) : W(W_), H(H_), w(w_), h(h_), K((size_t)W_ * H_, 0), R((size_t)W_ * H_, 0) { view(); noClip(); }

  // ---- camera over the page: look at page point (cx, cy) with a zoom. Zoom in until one dot fills the screen, it stays sharp
  void view(float cx, float cy, float zoom, float deg = 0) { z = zoom * W / w; float c = cosf(deg * DEG), s = sinf(deg * DEG); A = z * c; B = z * s; ox = W * .5f - (A * cx - B * cy); oy = H * .5f - (B * cx + A * cy); rot = deg; }
  void view() { view(w / 2, h / 2, 1, 0); }
  float scale() const { return z; }
  V2 toPx(V2 p) const { return {A * p.x - B * p.y + ox, B * p.x + A * p.y + oy}; }
  V2 toPage(float X, float Y) const { X -= ox; Y -= oy; float n = 1 / (z * z); return {(A * X + B * Y) * n, (-B * X + A * Y) * n}; }

  // ---- keep the drawing inside a shape (a panel, a letter, a cut-out)
  void clip(const Shape& s) { mask.assign(K.size(), 0); raster(s, [&](size_t q, float c) { mask[q] = c; }); }
  void noClip() { mask.clear(); }

  void clear(Plate p = Plate::Paper) { std::fill(K.begin(), K.end(), p == Plate::Key ? 1.f : 0.f); std::fill(R.begin(), R.end(), p == Plate::Spot ? 1.f : 0.f); }

  // ---- flat ink. over = true lets the ink below shine through (real overprint), false replaces it
  void fill(const Shape& s, Plate p, float ink = 1, bool over = false) { raster(s, [&](size_t q, float c) { put(q, c * ink, p, over); }); }
  void line(const vector<V2>& q, float width, Plate p, float upTo = 1) { fill(shape::line(q, width, upTo), p); }
  // ---- a shape filled with dots: ink(x, y) gives the amount
  void fillDots(const Shape& s, std::function<float(float, float)> ink, const Screen& sc, Plate p = Plate::Key) {
    const float ca = cosf(sc.angle * DEG) / sc.pitch, sa = sinf(sc.angle * DEG) / sc.pitch, px = 1 / (sc.pitch * z);
    raster(s, [&](size_t q, float c) { V2 g = toPage((float)(q % W) + .5f, (float)(q / W) + .5f); float v = clamp(ink(g.x, g.y)); if (sc.mod) v = sc.mod(g.x, g.y, v); float d = one(sc, g, v, ca, sa, px); if (sc.through) put(q, c * d, p, false); else { put(q, c, Plate::Paper, false); put(q, c * d, p, false); } });
  }

  // ---- print a tone with dots. The main call of this style
  void print(const Tone& t, const Screen& sc = {}, const Screen* spotScreen = nullptr) {
    if (keepSeen) seen.push_back(t);
    const float ca = cosf(sc.angle * DEG) / sc.pitch, sa = sinf(sc.angle * DEG) / sc.pitch, px = 1 / (sc.pitch * z), tc = cosf(-t.turn * DEG), ts = sinf(-t.turn * DEG), mx = t.X + t.PW / 2, my = t.Y + t.PH / 2;
    const float up = std::max(1.f, z * t.PW / t.w), gx = t.w / t.PW, gy = t.h / t.PH; const bool hasE = !t.e.empty();
    float sca = 0, ssa = 0, spx = 0; if (spotScreen) { sca = cosf(spotScreen->angle * DEG) / spotScreen->pitch; ssa = sinf(spotScreen->angle * DEG) / spotScreen->pitch; spx = 1 / (spotScreen->pitch * z); }
    rows(H, [&](int y) { for (int x = 0; x < W; x++) {
      size_t q = (size_t)y * W + x; float cl = mask.empty() ? 1 : mask[q]; if (cl <= 0) continue; V2 g = toPage(x + .5f, y + .5f); float lx = g.x - mx, ly = g.y - my; if (t.turn != 0) { float n = tc * lx - ts * ly; ly = ts * lx + tc * ly; lx = n; } lx = (lx + t.PW / 2) * gx; ly = (ly + t.PH / 2) * gy;
      if (lx < 0 || ly < 0 || lx >= t.w || ly >= t.h) continue;
      float al = clamp((sample(t.a, t.w, t.h, lx, ly) - .5f) * up + .5f) * cl; if (al <= 0) continue;
      float c = clamp(sample(t.k, t.w, t.h, lx, ly)), sp = sample(t.s, t.w, t.h, lx, ly); if (sc.mod) c = sc.mod(g.x, g.y, c);
      float d; if (t.own) { float U = sample(t.u, t.w, t.h, lx, ly), VV = sample(t.v, t.w, t.h, lx, ly); int tx = (int)lx, ty = (int)ly; size_t i0 = (size_t)ty * t.w + tx, ix = tx + 1 < t.w ? i0 + 1 : i0 - 1, iy = ty + 1 < t.h ? i0 + t.w : i0 - t.w; float gu = hypotf(t.u[ix] - t.u[i0], t.v[ix] - t.v[i0]), gv = hypotf(t.u[iy] - t.u[i0], t.v[iy] - t.v[i0]), gg = std::max(gu, gv) * gx / z; d = c <= sc.lightEnd ? 0 : c >= sc.darkEnd ? 1 : mix(dotAt(sc.shape, U, VV, c, gg), c, smooth(.35f, .8f, gg)); }
      else d = one(sc, g, c, ca, sa, px);
      if (hasE) d = std::max(d, clamp((sample(t.e, t.w, t.h, lx, ly) - .5f) * up + .5f));
      float r = clamp((sp - .5f) * up + .5f); if (sc.mod && r > 0) { float rv = sc.mod(g.x, g.y, 1); if (rv < .99f) r *= one(sc, g, rv, ca, sa, px); } if (spotScreen) r = one(*spotScreen, g, spotScreen->mod ? spotScreen->mod(g.x, g.y, sp) : sp, sca, ssa, spx);
      bool shadow = false; if (!t.z.empty()) { float zz = t.z[(size_t)ly * t.w + (size_t)lx]; shadow = zz > 9e7f && zz < 9e8f; }  // floor shadows fall onto whatever is printed there
      if (shadow && !sc.through) K[q] = std::max(K[q], al * d);
      else if (sc.through) { K[q] = mix(K[q], 1.f, al * d); R[q] = mix(R[q], r, al * std::max(d, r)); }
      else { K[q] = mix(K[q], d, al); R[q] = mix(R[q], r, al); }
    } });
  }

  // ---- dots as things: take the dots of a tone, move them, draw them again
  vector<Dotlet> dots(const Tone& t, const Screen& sc) const {
    vector<Dotlet> o; float ca = cosf(sc.angle * DEG), sa = sinf(sc.angle * DEG), R0 = hypotf(t.PW, t.PH) / 2 + sc.pitch, mx = t.X + t.PW / 2, my = t.Y + t.PH / 2; int n = (int)(R0 / sc.pitch) + 1; int id = 0;
    float cu = floorf((mx * ca + my * sa) / sc.pitch), cv = floorf((-mx * sa + my * ca) / sc.pitch);
    for (int j = -n; j <= n; j++) for (int i = -n; i <= n; i++) { id++; float u = (cu + i) * sc.pitch, v = (cv + j) * sc.pitch, x = u * ca - v * sa, y = u * sa + v * ca, lx = (x - t.X) * t.w / t.PW, ly = (y - t.Y) * t.h / t.PH; if (lx < 0 || ly < 0 || lx >= t.w || ly >= t.h) continue; if (sample(t.a, t.w, t.h, lx, ly) < .5f) continue; float c = clamp(sample(t.k, t.w, t.h, lx, ly)); if (sc.mod) c = sc.mod(x, y, c); if (c <= sc.lightEnd) continue; o.push_back({x, y, discRadius(c) * sc.pitch, id, x, y, c}); }
    return o;
  }
  void draw(const vector<Dotlet>& d, Plate p = Plate::Key) {
    const int band = 64, nb = (H + band - 1) / band; vector<vector<int>> bin(nb); vector<V2> c(d.size());
    for (size_t i = 0; i < d.size(); i++) { c[i] = toPx({d[i].x, d[i].y}); float r = d[i].r * z + 1; int a = (int)floorf((c[i].y - r) / band), b = (int)floorf((c[i].y + r) / band); for (int k = std::max(0, a); k <= std::min(nb - 1, b); k++) bin[k].push_back((int)i); }
    rows(nb, [&](int b) { for (int i : bin[b]) { float r = d[i].r * z; if (r <= .05f) continue; int y0 = std::max(b * band, (int)floorf(c[i].y - r - 1)), y1 = std::min(std::min(H, (b + 1) * band) - 1, (int)ceilf(c[i].y + r + 1)), x0 = std::max(0, (int)floorf(c[i].x - r - 1)), x1 = std::min(W - 1, (int)ceilf(c[i].x + r + 1)); for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float q = clamp(.5f + r - hypotf(x + .5f - c[i].x, y + .5f - c[i].y)); if (r < .5f) q *= r * 2; if (q > 0) { size_t k = (size_t)y * W + x; if (!mask.empty()) q *= mask[k]; put(k, q, p, false); } } } });
  }

  // ---- letters. Gives back the layout, so you can put a box or a line next to it. safe=false: may leave the page on purpose
  Text text(const Font& f, const string& s, float x, float y, const TextStyle& st, Plate p = Plate::Key, bool safe = true) { Text t = layout(f, s, x, y, st); fill(t.all(), p); note(s, t, st.size, safe); return t; }
  // Letters come in one after another. u 0..1. Style: 0 rise from the base line, 1 pop up in size, 2 typed
  Text textIn(const Font& f, const string& s, float x, float y, const TextStyle& st, float u, int how = 0, Plate p = Plate::Key) {
    Text t = layout(f, s, x, y, st); int n = std::max(1, (int)t.letters.size()); vector<float> old = mask;
    for (int i = 0; i < n && i < (int)t.letters.size(); i++) { auto& g = t.letters[i]; float a = clamp((u * (1 + .6f) - .6f * i / n) / 1.f); a = how == 2 ? (u * n > i ? 1.f : 0.f) : easeOut(clamp((u - .65f * i / n) / .35f)); if (a <= 0) continue; Shape q = g.shape;
      if (how == 0) { clip(shape::rect(g.x - st.size, g.y - f.cap * st.size * 1.35f, g.w + 2 * st.size, f.cap * st.size * 1.35f - f.desc * st.size)); q.move(0, (1 - a) * f.cap * st.size * 1.4f); fill(q, p); mask = old; }
      else { if (how == 1) q.scale(overshoot(a), g.x + g.w / 2, g.y - f.cap * st.size / 2); fill(q, p); } }
    note(s, t, st.size, true); return t;
  }
  // Text on a coloured bar with even padding all round. Returns the bar
  Shape label(const Font& f, const string& s, float x, float y, TextStyle st, Plate bar = Plate::Key, Plate ink = Plate::Paper, float pad = .38f, float u = 1) {
    Text t = layout(f, s, x, y, st); float P = pad * st.size, L = t.x0 - P * 1.25f, r = t.x1 + P * 1.25f, W1 = (r - L) * easeOut(u); float X = st.align == Align::Right ? r - W1 : st.align == Align::Center ? (L + r - W1) / 2 : L; Shape b = shape::rect(X, t.y0 - P, W1, t.height() + 2 * P); if (st.turn != 0) b.turn(st.turn, x, y); fill(b, bar);
    if (u >= .999f) fill(t.all(), ink); else { vector<float> old = mask; clip(b); fill(t.all(), ink); mask = old; } note(s, t, st.size, true); return b;
  }

  // ---- press both plates onto the paper: gives 8-bit RGB
  vector<unsigned char> press() const {
    vector<unsigned char> o((size_t)W * H * 3); const float f = W / w, gr = look.grain; const int boil = frame / 3; const Ink P = look.paper, KY = look.key, S = look.spot;
    rows(H, [&](int y) { for (int x = 0; x < W; x++) {
      float X = x / f, Y = y / f; size_t q = (size_t)y * W + x; float k = K[q], r = sample(R, W, H, x + .5f - look.slipX * f, y + .5f - look.slipY * f);
      float fib = noise(X * .55f, Y * .09f, 3) - .5f, fib2 = noise(X * .08f, Y * .5f, 4) - .5f, big = noise(X * .012f, Y * .012f, 9) - .5f, tooth = rnd(x, y, 5) - .5f, live = rnd(x, y, 100 + boil) - .5f;
      float pt = 1 + gr * (.012f * fib + .010f * fib2 + .014f * big + .010f * tooth); float worn = 1 - gr * (.05f * noise(X * .9f, Y * .9f, 21) + .05f * noise(X * .05f, Y * .05f, 22)); float speck = gr > 0 && rnd(x / std::max(1, (int)(f * 1.5f)), y / std::max(1, (int)(f * 1.5f)), 31) > .9985f ? .55f : 1;
      k = clamp(k * worn * speck); r = clamp(r * (1 - gr * .07f * noise(X * .7f, Y * .7f, 23)) * speck);
      auto ch = [&](float p, float s, float d) { float c = p * pt; c = mix(c, s * mix(1.f, p / 255, .15f), r); c = mix(c, mix(d, d * s / 255, .25f * r), k); return (unsigned char)clamp(c + gr * live * 3.2f + .5f, 0, 255); };
      o[q * 3] = ch(P.r, S.r, KY.r); o[q * 3 + 1] = ch(P.g, S.g, KY.g); o[q * 3 + 2] = ch(P.b, S.b, KY.b);
    } });
    return o;
  }
  vector<float> mask;

 private:
  float z = 1, A = 1, B = 0, ox = 0, oy = 0, rot = 0;
  void note(const string& s, const Text& t, float size, bool safe) { V2 a = toPx({t.x0, t.y0}), b = toPx({t.x1, t.y1}); float f = w / W; texts.push_back({s, std::min(a.x, b.x) * f, std::min(a.y, b.y) * f, std::max(a.x, b.x) * f, std::max(a.y, b.y) * f, size * z * f, safe}); }
  float one(const Screen& sc, V2 g, float c, float ca, float sa, float px) const {
    if (c <= sc.lightEnd) return 0; if (c >= sc.darkEnd) return 1; float u, v; if (sc.shape == Dot::Ring) { u = 0; v = (hypotf(g.x - sc.cx, g.y - sc.cy) + sc.ox) / sc.pitch; } else { float X = g.x - sc.ox, Y = g.y - sc.oy; u = X * ca + Y * sa; v = -X * sa + Y * ca; }
    return px > .55f ? c : dotAt(sc.shape, u, v, c, px);
  }
  void put(size_t q, float c, Plate p, bool over) { if (c <= 0) return; if (!mask.empty()) c *= mask[q]; float k = p == Plate::Key, r = p == Plate::Spot; if (over) { K[q] = std::max(K[q], c * k); R[q] = std::max(R[q], c * r); } else { K[q] = mix(K[q], k, c); R[q] = mix(R[q], p == Plate::Key ? R[q] * 0 : r, c); } }
  // exact edge coverage of an outline
  template <class F> void raster(const Shape& s, F out) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; vector<vector<V2>> L; L.reserve(s.loops.size()); for (auto& l : s.loops) { L.emplace_back(); for (auto& p : l) { V2 q = toPx(p); L.back().push_back(q); x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y); } }
    int X0 = std::max(0, (int)floorf(x0)), Y0 = std::max(0, (int)floorf(y0)), X1 = std::min(W, (int)ceilf(x1) + 1), Y1 = std::min(H, (int)ceilf(y1) + 1), bw = X1 - X0, bh = Y1 - Y0; if (bw <= 0 || bh <= 0) return;
    vector<float> acc((size_t)(bw + 2) * bh, 0);
    auto edge = [&](V2 a, V2 b) {
      if (a.y == b.y) return; float dir = 1; if (a.y > b.y) { std::swap(a, b); dir = -1; } a.x -= X0; b.x -= X0; a.y -= Y0; b.y -= Y0; float m = (b.x - a.x) / (b.y - a.y), x = a.x; if (a.y < 0) x -= a.y * m; int ys = std::max(0, (int)floorf(a.y)), ye = std::min(bh, (int)ceilf(b.y));
      for (int y = ys; y < ye; y++) { float* r = &acc[(size_t)y * (bw + 2)]; float dy = std::min((float)y + 1, b.y) - std::max((float)y, a.y); if (dy <= 0) continue; float xn = x + m * dy, d = dy * dir, p = clamp(x, 0, (float)bw), q = clamp(xn, 0, (float)bw); x = xn; if (p > q) std::swap(p, q); float pf = floorf(p); int pi = (int)pf; float qc = ceilf(q); int qi = (int)qc;
        if (qi <= pi + 1) { float f = .5f * (p + q) - pf; r[pi] += d - d * f; r[pi + 1] += d * f; }
        else { float s1 = 1 / (q - p), f = p - pf, a0 = .5f * s1 * (1 - f) * (1 - f), g = q - qc + 1, am = .5f * s1 * g * g; r[pi] += d * a0; if (qi == pi + 2) r[pi + 1] += d * (1 - a0 - am); else { float a1 = s1 * (1.5f - f); r[pi + 1] += d * (a1 - a0); for (int i = pi + 2; i < qi - 1; i++) r[i] += d * s1; float a2 = a1 + (qi - pi - 3) * s1; r[qi - 1] += d * (1 - a2 - am); } r[qi] += d * am; } }
    };
    for (auto& l : L) for (size_t i = 0; i < l.size(); i++) edge(l[i], l[(i + 1) % l.size()]);
    for (int y = 0; y < bh; y++) { float c = 0; const float* r = &acc[(size_t)y * (bw + 2)]; size_t q = (size_t)(y + Y0) * W + X0; for (int x = 0; x < bw; x++, q++) { c += r[x]; float v = std::min(1.f, fabsf(c)); if (v > .002f) out(q, v); } }
  }
};
}  // namespace ht
