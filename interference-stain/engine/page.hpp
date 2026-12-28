// page.hpp - the finished picture: colours, flat shapes and letters over an exposure. Everything is drawn from back to front.
#pragma once
#include "picture.hpp"
#include "shape.hpp"
namespace ht {

struct Ink { float r = 0, g = 0, b = 0; };  // 0..1, as on the screen
inline Ink hex(const char* s) { if (*s == '#') s++; unsigned v = (unsigned)strtoul(s, nullptr, 16); return {(v >> 16 & 255) / 255.f, (v >> 8 & 255) / 255.f, (v & 255) / 255.f}; }
inline Ink mix(Ink a, Ink b, float t) { return {mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t)}; }

struct Pass { string name; int w, h, ch; vector<float> v; float x, y, pw, ph; };  // a picture for "film passes": one step of the work, laid on the page at x, y, pw, ph

class Page {
 public:
  int W, H; float w, h; int frame = 0;
  vector<float> C;  // r, g, b per pixel
  struct Box { string text; float x0, y0, x1, y1, size; bool safe; }; vector<Box> texts;  // for the automatic check
  bool keep = false; vector<Pass> passes; vector<string> notes;                            // filled for "passes" and "check"
  Page(int W_, int H_, float w_, float h_, Ink bg = {1, 1, 1}) : W(W_), H(H_), w(w_), h(h_), C((size_t)W_ * H_ * 3) { wash(bg); view(); }

  // ---- camera over the flat things drawn after it. page.view() resets
  void view(float cx, float cy, float zoom, float deg = 0) { z = zoom * W / w; float c = cosf(deg * DEG), s = sinf(deg * DEG); A = z * c; B = z * s; ox = W * .5f - (A * cx - B * cy); oy = H * .5f - (B * cx + A * cy); }
  void view() { view(w / 2, h / 2, 1, 0); }
  float scale() const { return z; }
  V2 toPx(V2 p) const { return {A * p.x - B * p.y + ox, B * p.x + A * p.y + oy}; }
  V2 toPage(float X, float Y) const { X -= ox; Y -= oy; float n = 1 / (z * z); return {(A * X + B * Y) * n, (-B * X + A * Y) * n}; }

  // ---- draw only inside a shape
  void clip(const Shape& s) { mask.assign((size_t)W * H, 0); raster(s, [&](size_t q, float c) { mask[q] = c; }); }
  void noClip() { mask.clear(); }

  void wash(Ink k) { rows(H, [&](int y) { float* c = &C[(size_t)y * W * 3]; for (int x = 0; x < W; x++, c += 3) { c[0] = k.r; c[1] = k.g; c[2] = k.b; } }); }
  // ---- flat colour. see 0..1 = how solid. under = true: like ink on a slide, what is below stays visible
  void fill(const Shape& s, Ink k, float see = 1, bool under = false) { raster(s, [&](size_t q, float c) { put(q, c * see, k, under); }); }
  void line(const vector<V2>& q, float width, Ink k, float upTo = 1, float see = 1) { fill(shape::line(q, width, upTo), k, see); }
  // a photo or a see-through png, fitted into a box
  void image(const string& path, float x, float y, float bw, float bh, float see = 1) {
    static std::map<string, vector<unsigned char>> store; static std::map<string, V2> size; auto& d = store[path]; if (d.empty()) { int a, b, n; unsigned char* p = stbi_load(path.c_str(), &a, &b, &n, 4); if (!p) { fprintf(stderr, "Picture not found or not readable: %s\n", path.c_str()); exit(2); } d.assign(p, p + (size_t)a * b * 4); size[path] = {(float)a, (float)b}; stbi_image_free(p); }
    const V2 s = size[path]; const int iw = (int)s.x, ih = (int)s.y; float f = std::min(bw / iw, bh / ih), X = x + (bw - iw * f) / 2, Y = y + (bh - ih * f) / 2;
    raster(shape::rect(X, Y, iw * f, ih * f), [&](size_t q, float c) { V2 g = toPage((float)(q % W) + .5f, (float)(q / W) + .5f); float u = (g.x - X) / f - .5f, v = (g.y - Y) / f - .5f; int a = (int)floorf(u), b = (int)floorf(v); u -= a; v -= b; float o[4] = {0, 0, 0, 0}; for (int k = 0; k < 4; k++) { const unsigned char* p = &d[((size_t)std::min(ih - 1, std::max(0, b + (k >> 1))) * iw + std::min(iw - 1, std::max(0, a + (k & 1)))) * 4]; float t = (k & 1 ? u : 1 - u) * (k >> 1 ? v : 1 - v) * p[3] / 255.f; o[3] += t; for (int j = 0; j < 3; j++) o[j] += t * p[j] / 255.f; } if (o[3] > .003f) put(q, c * see * o[3], {o[0] / o[3], o[1] / o[3], o[2] / o[3]}, false); });
  }

  // ---- letters. Gives back the layout, so you can put a line next to it. safe = false: may leave the page on purpose
  Text text(const Font& f, const string& s, float x, float y, const TextStyle& st, Ink k, bool safe = true, float see = 1) { Text t = layout(f, s, x, y, st); fill(t.all(), k, see); note(s, t, st.size, safe); return t; }
  // Letters come in one after another. u 0..1. how: 0 rise from the base line, 1 pop up in size, 2 typed
  Text textIn(const Font& f, const string& s, float x, float y, const TextStyle& st, float u, Ink k, int how = 0) {
    Text t = layout(f, s, x, y, st); int n = std::max(1, (int)t.letters.size()); vector<float> old = mask;
    for (int i = 0; i < n && i < (int)t.letters.size(); i++) { auto& g = t.letters[i]; float a = how == 2 ? (u * n > i ? 1.f : 0.f) : easeOut(clamp((u - .65f * i / n) / .35f)); if (a <= 0) continue; Shape q = g.shape;
      if (how == 0) { clip(shape::rect(g.x - st.size, g.y - f.cap * st.size * 1.35f, g.w + 2 * st.size, f.cap * st.size * 1.35f - f.desc * st.size)); q.move(0, (1 - a) * f.cap * st.size * 1.4f); fill(q, k); mask = old; }
      else { if (how == 1) q.scale(overshoot(a), g.x + g.w / 2, g.y - f.cap * st.size / 2); fill(q, k); } }
    note(s, t, st.size, true); return t;
  }
  // Text on a bar with even padding all round. u 0..1 opens the bar. Gives back the bar
  Shape label(const Font& f, const string& s, float x, float y, TextStyle st, Ink bar, Ink ink, float u = 1, float pad = .42f, float see = 1) {
    Text t = layout(f, s, x, y, st); float P = pad * st.size, L = t.x0 - P * 1.25f, r = t.x1 + P * 1.25f, W1 = (r - L) * easeOut(u), X = st.align == Align::Right ? r - W1 : st.align == Align::Center ? (L + r - W1) / 2 : L; Shape b = shape::rect(X, t.y0 - P, W1, t.height() + 2 * P); if (st.turn != 0) b.turn(st.turn, x, y); if (u <= 0) return b; fill(b, bar, see);
    if (u >= .999f) fill(t.all(), ink); else { vector<float> old = mask; clip(b); fill(t.all(), ink); mask = old; } note(s, t, st.size, true); return b;
  }
  // A thin line from a place in the picture to a label. u 0..1 draws it. The dot sits on the thing, the text at the far end
  void pointer(const Font& f, const string& s, V2 thing, V2 to, float size, Ink k, float u = 1) {
    if (u <= 0) return; bool right = to.x >= thing.x; float e = easeInOut(clamp(u / .7f)); fill(shape::circle(thing.x, thing.y, size * .16f * overshoot(clamp(u * 4))), k); line({thing, to, {to.x + (right ? size * .8f : -size * .8f), to.y}}, std::max(2.f, size * .055f), k, e);
    TextStyle st; st.size = size; st.align = right ? Align::Left : Align::Right; if (u > .45f) textIn(f, s, to.x + (right ? size * 1.1f : -size * 1.1f), to.y + f.cap * size * .5f, st, (u - .45f) / .55f, k);
  }

  vector<unsigned char> bytes() const { vector<unsigned char> o(C.size()); rows(H, [&](int y) { for (size_t i = (size_t)y * W * 3; i < (size_t)(y + 1) * W * 3; i++) o[i] = (unsigned char)(clamp(C[i]) * 255 + .5f); }); return o; }
  void put(size_t q, float c, Ink k, bool under = false) { if (!mask.empty()) c *= mask[q]; if (c <= 0) return; float* o = &C[q * 3]; if (under) { o[0] *= mix(1.f, k.r, c); o[1] *= mix(1.f, k.g, c); o[2] *= mix(1.f, k.b, c); } else { o[0] = mix(o[0], k.r, c); o[1] = mix(o[1], k.g, c); o[2] = mix(o[2], k.b, c); } }
  vector<float> mask;

  // exact edge coverage of an outline: out(pixel, 0..1)
  template <class F> void raster(const Shape& s, F out) const {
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

 private:
  float z = 1, A = 1, B = 0, ox = 0, oy = 0;
  void note(const string& s, const Text& t, float size, bool safe) { V2 a = toPx({t.x0, t.y0}), b = toPx({t.x1, t.y1}); float f = w / W; texts.push_back({s, std::min(a.x, b.x) * f, std::min(a.y, b.y) * f, std::max(a.x, b.x) * f, std::max(a.y, b.y) * f, size * z * f, safe}); }
};
}  // namespace ht
