// page.hpp - the sheet (or the wall). Every ink lies flat and hard-edged on it, printed through a card, one after the other.
#pragma once
#include "solid.hpp"
#include <map>
namespace ht {

struct Ink { float r = 0, g = 0, b = 0; };
inline Ink hex(const char* s) { if (*s == '#') s++; unsigned v = (unsigned)strtoul(s, nullptr, 16); return {(float)(v >> 16 & 255), (float)(v >> 8 & 255), (float)(v & 255)}; }
inline string hexOf(Ink c) { char b[16]; snprintf(b, 16, "#%02X%02X%02X", (int)clamp(c.r + .5f, 0, 255), (int)clamp(c.g + .5f, 0, 255), (int)clamp(c.b + .5f, 0, 255)); return b; }

constexpr int INKS = 4;  // the sheet can hold four. One to three make the better print
struct Colour { string name; Ink ink; float slipX = 0, slipY = 0, cover = .95f; };  // slip: how far this card sits off. cover: 1 thick paint, .6 thin ink that shows what is below
inline Colour paint(const string& name, const char* color) { Colour c; c.name = name; c.ink = hex(color); return c; }
struct Look {
  Ink paper = hex("#EFE6D2"), card = hex("#C9A26B"); vector<Colour> inks;   // inks in printing order: light first, dark last. card: colour of the cut card when it is shown
  float rough = 1;     // paper tooth, worn ink, 0..2
  float wall = 0;      // 0 paper, 1 plaster wall: larger stains, pits that stay empty
  float jitter = 1;    // every drawing is a new print, so the cards move a hair, 0..2
  int dark() const { int k = 0; float best = 1e9f; for (size_t i = 0; i < inks.size(); i++) { const Ink& c = inks[i].ink; float L = .3f * c.r + .59f * c.g + .11f * c.b; if (L < best) { best = L; k = (int)i; } } return k; }
};

// How the ink gets through the card
struct Tool {
  enum Kind { Spray, Roller, Clean } kind = Spray;
  float u = 1;         // progress 0..1: the can sweeps from side to side, the roller comes once across
  float spill = 1;     // Spray: fine drops that land outside the opening, 0..2
  float texture = 1;   // Spray: specks, Roller: dry patches, 0..2
  float dir = 0;       // Roller: direction in degrees. 0 left to right, 90 down
  static Tool spray(float u = 1, float spill = 1) { Tool t; t.u = u; t.spill = spill; return t; }
  static Tool roller(float u = 1, float dir = 0, float dry = 1) { Tool t; t.kind = Roller; t.u = u; t.dir = dir; t.texture = dry; return t; }
  static Tool clean() { Tool t; t.kind = Clean; return t; }
};

class Page {
 public:
  int W, H; float w, h; Look look; int drawing = 0, n = 0; vector<float> D[INKS], sheet, shade;  // D: share of every place that shows this ink. sheet, shade: a card lying on the page and its hard shadow
  struct Box { string text; float x0, y0, x1, y1, size; bool safe; }; vector<Box> texts;           // for the automatic check
  struct Used { Stencil s; int ink; bool whole; }; vector<Used> used; vector<Lit> seen; bool keep = false;  // for the check and the pass view
  Page(int W_, int H_, float w_, float h_, const Look& L, int drawingNo = 0) : W(W_), H(H_), w(w_), h(h_), look(L), drawing(drawingNo), n((int)L.inks.size()) {
    if (n < 1 || n > INKS) { fprintf(stderr, "Give film.look.inks one to %d inks, for example {paint(\"Rust\", \"#C8502D\"), paint(\"Black\", \"#1B1A1C\")}\n", INKS); exit(2); } for (int i = 0; i < n; i++) D[i].assign((size_t)W * H, 0); view(); }

  // ---- camera over the page. The edges stay sharp at any zoom
  void view(float cx, float cy, float zoom, float deg = 0) { z = zoom * W / w; float c = cosf(deg * DEG), s = sinf(deg * DEG); A = z * c; B = z * s; ox = W * .5f - (A * cx - B * cy); oy = H * .5f - (B * cx + A * cy); }
  void view() { view(w / 2, h / 2, 1, 0); }
  V2 toPx(V2 p) const { return {A * p.x - B * p.y + ox, B * p.x + A * p.y + oy}; }
  V2 toPage(float X, float Y) const { X -= ox; Y -= oy; float k = 1 / (z * z); return {(A * X + B * Y) * k, (-B * X + A * Y) * k}; }

  // ---- print only inside a shape (clip), or keep a shape free as if tape lay on it (tape). free() ends both
  void clip(const Shape& s) { vector<float> m((size_t)W * H, 0); raster(s, [&](size_t q, float c) { m[q] = c; }); join(m); }
  void tape(const Shape& s) { vector<float> m((size_t)W * H, 1); raster(s, [&](size_t q, float c) { m[q] = 1 - c; }); join(m); }
  void free() { mask.clear(); }

  // ---- THE PRINT: one ink through one card
  void print(const Stencil& s, int ink, const Tool& t = {}) {
    if (s.empty() || t.u <= 0 || ink < 0 || ink >= n) return; if (keep) used.push_back({s, ink, t.u >= 1}); const float j = look.jitter * .9f, sx = look.inks[ink].slipX + j * (rnd(drawing, ink, 31) - .5f), sy = look.inks[ink].slipY + j * (rnd(drawing, ink, 32) - .5f); Stencil m = s; m.move(sx, sy);
    vector<float> a((size_t)W * H, 0); raster(m.open, [&](size_t q, float c) { a[q] = c; }); if (!m.bridges.loops.empty()) { vector<float> b((size_t)W * H, 0); raster(m.bridges, [&](size_t q, float c) { b[q] = c; }); rows(H, [&](int y) { for (size_t q = (size_t)y * W, e = q + W; q < e; q++) a[q] *= 1 - b[q]; }); } if (!m.also.loops.empty()) raster(m.also, [&](size_t q, float c) { a[q] = std::max(a[q], c); });
    if (t.kind == Tool::Clean) { rows(H, [&](int y) { for (size_t q = (size_t)y * W, e = q + W; q < e; q++) put(q, a[q], ink); }); return; }
    float x0, y0, x1, y1; m.open.box(x0, y0, x1, y1); x0 = std::max(x0, -40.f); y0 = std::max(y0, -40.f); x1 = std::min(x1, w + 40); y1 = std::min(y1, h + 40);
    if (t.kind == Tool::Spray) {
      vector<float> halo; if (t.spill > 0) { halo = a; soften(halo, 7 * z); } const int lanes = std::max(1, (int)ceilf((y1 - y0) / 190)); const float gap = (y1 - y0) / lanes, sg = gap * .62f, head = t.u * lanes, seed = ink * 17.f;
      rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t q = (size_t)y * W + x; float hl = halo.empty() ? 0 : halo[q]; if (a[q] <= .002f && hl <= .01f) continue; V2 g = toPage(x + .5f, y + .5f); float dens = 1.6f; if (t.u < 1) { dens = 0; for (int i = 0; i < lanes; i++) { float e = clamp(head - i), yy = y0 + gap * (i + .5f), fx = (i & 1) ? mix(x1 + 200, x0 - 200, e) : mix(x0 - 200, x1 + 200, e), along = (i & 1) ? g.x - fx : fx - g.x, dy = (g.y - yy) / sg; dens += expf(-dy * dy) * smooth(-70, 130, along) * 1.25f; } }
          float th = fleck(g.x, g.y, 2.3f, seed + 3), cloud = noise(g.x * .012f, g.y * .017f, ink * 7 + 5); float full = clamp(dens * 1.05f - .05f + .22f * t.texture * (cloud - .5f)), c = full >= .985f ? 1 : smooth(th - .22f, th + .10f, full); if (t.texture > 0) { float pin = noise(g.x * .9f, g.y * .9f, ink + 41); c *= 1 - t.texture * .6f * smooth(.86f, .95f, pin); }
          float v = a[q] * c; if (hl > .01f && a[q] < .98f) { float p = t.spill * .34f * powf(hl, 1.5f) * std::min(1.f, dens); v = std::max(v, drop(g.x, g.y, 5.2f, p, ink * 5 + 1)); v = std::max(v, drop(g.x + 31, g.y + 17, 10.5f, p * .30f, ink * 5 + 2)); } put(q, v, ink); } });
    } else {
      const float c0 = cosf(t.dir * DEG), s0 = sinf(t.dir * DEG); float lo = 1e9f, hi = -1e9f; for (V2 p : {V2{x0, y0}, V2{x1, y0}, V2{x0, y1}, V2{x1, y1}}) { float k = p.x * c0 + p.y * s0; lo = std::min(lo, k); hi = std::max(hi, k); } const float front = mix(lo - 30, hi + 30, t.u);
      rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t q = (size_t)y * W + x; if (a[q] <= .002f) continue; V2 g = toPage(x + .5f, y + .5f); float al = g.x * c0 + g.y * s0, ac = -g.x * s0 + g.y * c0; float edge = front + 7 * (noise(ac * .05f, ink * 3.f, 9) - .5f), on = t.u >= 1 ? 1 : smooth(edge + 3, edge - 5, al); if (on <= 0) continue; float lane = ac / 270, lf = lane - floorf(lane), seam = smooth(.03f, .0f, std::min(lf, 1 - lf)); float run = clamp((al - lo) / std::max(1.f, hi - lo)); float load = 1.16f - t.texture * (.10f + .20f * run + .13f * (noise(al * .004f, floorf(lane) + ink * 9.f, 12) - .3f)) + .15f * seam;
          float nap = .55f * noise(al * .16f, ac * .22f, ink + 21) + .30f * noise(al * .45f, ac * .5f, ink + 22) + .15f * noise(al * .03f, ac * .30f, ink + 23); put(q, a[q] * on * smooth(nap - .10f, nap + .16f, load - .18f), ink); } });
    }
  }
  void print(const Cards& c, const Tool& t = {}) { if (keep) seen.push_back(c.from); for (int k = 0; k < (int)c.size() && k < n; k++) print(c[k], k, t); }  // all cards of a lit form, light ink first
  void print(const Cards& c, int ink, const Tool& t = {}) { if (keep && ink == 0) seen.push_back(c.from); if (ink < (int)c.size()) print(c[ink], ink, t); }                              // only one of them, for printing card by card
  // ---- flat ink without a card: bars behind captions, small signs
  void fill(const Shape& s, int ink) { raster(s, [&](size_t q, float c) { put(q, c, ink); }); }
  void blank(const Shape& s) { raster(s, [&](size_t q, float c) { if (!mask.empty()) c *= mask[q]; for (int d = 0; d < n; d++) D[d][q] *= 1 - c; }); }                      // back to bare paper
  void line(const vector<V2>& q, float width, int ink, float upTo = 1) { fill(shape::line(q, width, upTo), ink); }

  // ---- show the card itself: a sheet with its openings, lying at (x, y) off its place, turned, lift = distance to the page (moves the hard shadow)
  void card(const Stencil& s, float x = 0, float y = 0, float turnDeg = 0, float lift = 10, float margin = 0) {
    Shape rim = shape::round(margin, margin, w - 2 * margin, h - 2 * margin, 14); Stencil m = s; for (Shape* q : {&rim, &m.open, &m.bridges, &m.also}) { q->turn(turnDeg, w / 2, h / 2); q->move(x, y); }
    vector<float> a((size_t)W * H, 0), b = a, c = a; raster(rim, [&](size_t q, float v) { a[q] = v; }); raster(m.open, [&](size_t q, float v) { b[q] = v; }); if (!m.bridges.loops.empty()) raster(m.bridges, [&](size_t q, float v) { c[q] = v; }); for (size_t q = 0; q < a.size(); q++) a[q] *= 1 - b[q] * (1 - c[q]); if (!m.also.loops.empty()) raster(m.also, [&](size_t q, float v) { a[q] *= 1 - v; });
    if (sheet.empty()) { sheet.assign((size_t)W * H, 0); shade = sheet; } const int dx = (int)(lift * z * .8f), dy = (int)(lift * z); rows(H, [&](int Y) { for (int X = 0; X < W; X++) { size_t q = (size_t)Y * W + X; int px = X - dx, py = Y - dy; float sh = px >= 0 && py >= 0 && px < W && py < H ? a[(size_t)py * W + px] : (lift > 0 && margin <= 0 && turnDeg == 0 && x == 0 && y == 0 ? 1.f : 0.f); shade[q] = std::max(shade[q] * (1 - a[q]), sh * (1 - a[q])); sheet[q] = mix(sheet[q], 1.f, a[q]); } }); }

  // ---- letters. Any font works: inner pieces of A, B, O get their bridges. ink = PAPER cuts them out of what is there
  Text text(const Font& f, const string& s, float x, float y, const TextStyle& st, int ink, const Tool& t = Tool::clean(), bool safe = true) { Text T; Stencil q = letters(f, s, x, y, st, 0, &T); if (ink < 0) blank(T.all()); else print(q, ink, t); note(s, T, st.size, safe); return T; }
  // Letters come in one after another. u 0..1. how: 0 stamped, 1 pop up in size, 2 typed
  Text textIn(const Font& f, const string& s, float x, float y, const TextStyle& st, float u, int ink, int how = 0) { Text T = layout(f, s, x, y, st); Shape all; int k = std::max(1, (int)T.letters.size()); for (int i = 0; i < (int)T.letters.size(); i++) { float a = clamp((u - .65f * i / k) / .35f); if (how == 2 ? u * k <= i : a <= 0) continue; Shape q = T.letters[i].shape; if (how == 1) q.scale(overshoot(a), T.letters[i].x + T.letters[i].w / 2, T.letters[i].y - f.cap * st.size / 2); if (how == 0) q.scale(mix(1.16f, 1, easeOut(a * 2)), T.letters[i].x + T.letters[i].w / 2, T.letters[i].y - f.cap * st.size / 2); all.add(q); } Bridges b; b.width = std::max(5.f, st.size * .055f); b.crooked = .4f; if (!all.loops.empty()) print(bridge(all, b), ink, Tool::clean()); note(s, T, st.size, true); return T; }
  // Text on a bar with even padding all round. The letters are paper. Returns the bar
  Shape label(const Font& f, const string& s, float x, float y, TextStyle st, int bar, int ink = PAPER, float pad = .40f, float u = 1) { Text t = layout(f, s, x, y, st); float P = pad * st.size, L = t.x0 - P * 1.25f, r = t.x1 + P * 1.25f, W1 = (r - L) * easeOut(u); float X = st.align == Align::Right ? r - W1 : st.align == Align::Center ? (L + r - W1) / 2 : L; Shape b = shape::rect(X, t.y0 - P, W1, t.height() + 2 * P); if (st.turn != 0) b.turn(st.turn, x, y); fill(b, bar); vector<float> old = mask; if (u < .999f) clip(b); if (ink < 0) blank(t.all()); else fill(t.all(), ink); mask = old; note(s, t, st.size, true); return b; }

  // ---- what the eye sees. Gives 8-bit RGB
  vector<unsigned char> press() const {
    vector<unsigned char> o((size_t)W * H * 3); const float f = W / w, gr = look.rough, wl = look.wall; const Ink C = look.card;
    rows(H, [&](int y) { for (int x = 0; x < W; x++) { const float X = x / f, Y = y / f; const size_t q = (size_t)y * W + x; const float fib = noise(X * .5f, Y * .11f, 3) - .5f, fib2 = noise(X * .09f, Y * .47f, 4) - .5f, cloud = noise(X * .008f, Y * .011f, 9) - .5f, tooth = rnd(x, y, 5) - .5f;
        float pt = 1 + gr * (.012f * fib + .012f * fib2 + .016f * cloud + .012f * tooth); if (wl > 0) pt *= 1 + wl * (.16f * (fbm({X * .006f, Y * .006f, 3}, 4, 8) - .5f) + .05f * (noise(X * .11f, Y * .11f, 14) - .5f)); float pit = wl > 0 ? wl * smooth(.70f, .78f, fbm({X * .034f + Y * .019f + 1.3f * noise(X * .05f, Y * .05f, 17), Y * .036f - X * .021f, 6}, 3, 16)) : 0; float r = look.paper.r * pt, g = look.paper.g * pt, b = look.paper.b * pt; r *= 1 - .22f * pit; g *= 1 - .22f * pit; b *= 1 - .22f * pit;
        float s = 0; for (int d = 0; d < n; d++) s += D[d][q]; const float worn = 1 - gr * .5f * smooth(.87f, .96f, noise(X * .55f, Y * .55f, 21)) - .85f * pit; const float k = (s > 1 ? 1 / s : 1) * worn, lay = 1 + gr * (.030f * cloud + .020f * fib + .015f * tooth); float R = r * (1 - s * k), G = g * (1 - s * k), Bl = b * (1 - s * k); for (int d = 0; d < n; d++) { const float a = D[d][q] * k; const Ink& i = look.inks[d].ink; R += a * i.r * lay; G += a * i.g * lay; Bl += a * i.b * lay; }
        if (!sheet.empty()) { float sh = 1 - .42f * shade[q]; R *= sh; G *= sh; Bl *= sh; const float a = sheet[q], cp = 1 + .05f * fib + .06f * cloud + .03f * tooth; R = mix(R, C.r * cp, a); G = mix(G, C.g * cp, a); Bl = mix(Bl, C.b * cp, a); }
        o[q * 3] = (unsigned char)clamp(R + .5f, 0, 255); o[q * 3 + 1] = (unsigned char)clamp(G + .5f, 0, 255); o[q * 3 + 2] = (unsigned char)clamp(Bl + .5f, 0, 255); } });
    return o;
  }
  vector<float> mask;

 private:
  float z = 1, A = 1, B = 0, ox = 0, oy = 0;
  template <class F> void raster(const Shape& s, F out) const { vector<vector<V2>> L; L.reserve(s.loops.size()); for (auto& l : s.loops) { L.emplace_back(); for (auto& p : l) L.back().push_back(toPx(p)); } rasterLoops(L, W, H, out); }
  void join(const vector<float>& m) { if (mask.empty()) mask = m; else for (size_t i = 0; i < m.size(); i++) mask[i] *= m[i]; }
  void put(size_t q, float c, int k) { if (!mask.empty()) c *= mask[q]; if (c <= .002f) return; const float cv = look.inks[k].cover; float below = 0; for (int d = 0; d < n; d++) if (d != k) { below += D[d][q]; D[d][q] *= 1 - c * cv; } D[k][q] = D[k][q] * (1 - c) + c * (1 - (1 - cv) * below); }
  void note(const string& s, const Text& t, float size, bool safe) { V2 a = toPx({t.x0, t.y0}), b = toPx({t.x1, t.y1}); float f = w / W; texts.push_back({s, std::min(a.x, b.x) * f, std::min(a.y, b.y) * f, std::max(a.x, b.x) * f, std::max(a.y, b.y) * f, size * z * f, safe}); }
  static float fleck(float x, float y, float size, float seed) { x /= size; y /= size; float a = noise(x + seed, y, 33), b = noise(x * 2.3f, y * 2.3f + seed, 34); return clamp((.62f * a + .38f * b - .18f) / .64f); }  // roughly even random numbers in grains
  // one drop per cell, with its own place and size. p: how many cells have one
  static float drop(float x, float y, float cell, float p, int seed) { int X = (int)floorf(x / cell), Y = (int)floorf(y / cell); if (rnd(X, Y, seed) > p) return 0; float r = cell * mix(.10f, .30f, powf(rnd(X, Y, seed + 50), 2)), cx = (X + .3f + .4f * rnd(X, Y, seed + 51)) * cell, cy = (Y + .3f + .4f * rnd(X, Y, seed + 52)) * cell; return clamp(.5f + (r - hypotf(x - cx, y - cy)) * .9f); }
  void soften(vector<float>& p, float px) const { int r = std::max(1, (int)px); vector<float> t(p.size()); for (int pass = 0; pass < 2; pass++) { rows(H, [&](int y) { float s = 0; const float* q = &p[(size_t)y * W]; auto g = [&](int x) { return q[std::min(W - 1, std::max(0, x))]; }; for (int x = -r; x <= r; x++) s += g(x); for (int x = 0; x < W; x++) { t[(size_t)y * W + x] = s / (2 * r + 1); s += g(x + r + 1) - g(x - r); } }); rows((W + 15) / 16, [&](int b) { const int x0 = b * 16, x1 = std::min(W, x0 + 16); float s[16] = {}; auto g = [&](int y, int x) { return t[(size_t)std::min(H - 1, std::max(0, y)) * W + x]; }; for (int y = -r; y <= r; y++) for (int x = x0; x < x1; x++) s[x - x0] += g(y, x); for (int y = 0; y < H; y++) for (int x = x0; x < x1; x++) { p[(size_t)y * W + x] = s[x - x0] / (2 * r + 1); s[x - x0] += g(y + r + 1, x) - g(y - r, x); } }); } }
};
}  // namespace ht
