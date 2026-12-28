// page.hpp - the sheet of paper and its plates: one plate per drum. Everything on the sheet is made of these inks only.
#pragma once
#include "inks.hpp"
#include "shape.hpp"
#include "tone.hpp"
namespace ht {

struct Dotlet { float x, y, r; int id; float hx, hy, ink; };  // x, y, r may move; hx, hy is home

// Loose dots of different sizes packed into a form, big ones first, none touching: seeds, crowds, stars, bubbles.
// inside(x, y) says where dots may go. Draw them with page.draw(); home is hx, hy, id is for rnd()
inline vector<Dotlet> packDots(std::function<bool(float, float)> inside, float x0, float y0, float x1, float y1, float rMax = 26, float rMin = 7, float gap = 4, int seed = 1) {
  vector<Dotlet> o; const float cell = 2 * rMax + gap; std::map<std::pair<int, int>, vector<int>> grid; int id = 0;
  for (int s = 0; s < 6; s++) { float R = rMax * powf(rMin / rMax, s / 5.f); int tries = (int)(3.2f * (x1 - x0) * (y1 - y0) / (R * R)); for (int k = 0; k < tries; k++) { id++; float x = mix(x0, x1, rnd(id, seed, 1)), y = mix(y0, y1, rnd(id, seed, 2)), r = R * mix(.88f, 1.1f, rnd(id, seed, 3)); bool ok = inside(x, y); for (int q = 0; q < 8 && ok; q++) ok = inside(x + r * cosf(q * TAU / 8), y + r * sinf(q * TAU / 8)); int gx = (int)floorf(x / cell), gy = (int)floorf(y / cell);
      for (int j = -1; j <= 1 && ok; j++) for (int i = -1; i <= 1 && ok; i++) { auto it = grid.find({gx + i, gy + j}); if (it != grid.end()) for (int n : it->second) if (hypotf(o[n].x - x, o[n].y - y) < o[n].r + r + gap) { ok = false; break; } } if (ok) { grid[{gx, gy}].push_back((int)o.size()); o.push_back({x, y, r, id, x, y, rnd(id, seed, 4)}); } } }
  return o;
}

// Ready-made amounts for soft areas: page.tone(shape, PINK, fade::line(...)). a0, a1 are ink amounts
namespace fade {
using Fn = std::function<float(float, float)>;
inline Fn line(float x0, float y0, float a0, float x1, float y1, float a1, float curve = 1) { float dx = x1 - x0, dy = y1 - y0, n = 1 / std::max(1e-6f, dx * dx + dy * dy); return [=](float x, float y) { return mix(a0, a1, powf(clamp(((x - x0) * dx + (y - y0) * dy) * n), curve)); }; }
inline Fn round(float cx, float cy, float r0, float a0, float r1, float a1, float curve = 1) { return [=](float x, float y) { return mix(a0, a1, powf(clamp((hypotf(x - cx, y - cy) - r0) / std::max(1e-6f, r1 - r0)), curve)); }; }
// soft clouds: large = size of one cloud in page units, low and high the least and most ink
inline Fn cloud(float low, float high, float large = 300, int seed = 1, float driftX = 0) { return [=](float x, float y) { V p{(x + driftX) / large, y / large * 1.6f, seed * 7.1f}; return mix(low, high, smooth(.3f, .72f, fbm(p, 4, seed))); }; }
}  // namespace fade

class Page {
 public:
  int W, H; float w, h; Look look; int drawing = 0;        // drawing: number of this drawing in the film, for the small changes from print to print
  int n = 0; vector<float> D[DRUMS]; float pass[DRUMS] = {1, 1, 1, 1};  // pass: how far this drum has rolled over the sheet, 0..1
  struct Box { string text; float x0, y0, x1, y1, size; bool safe; int inks; }; vector<Box> texts;  // for the automatic check
  vector<Tone> seen; bool keepSeen = false;                // for the pass view
  Page(int W_, int H_, float w_, float h_, const Look& L, int drawingNo = 0) : W(W_), H(H_), w(w_), h(h_), look(L), drawing(drawingNo), n((int)L.drums.size()) {
    if (n < 1 || n > DRUMS) { fprintf(stderr, "Give film.look.drums one to %d inks, for example {riso(\"Fluorescent Pink\"), riso(\"Blue\")}\n", DRUMS); exit(2); }
    for (int i = 0; i < n; i++) D[i].assign((size_t)W * H, 0); for (int i = 0; i < DRUMS; i++) { boilX[i] = (int)(512 * rnd(i, 71, drawing)); boilY[i] = (int)(512 * rnd(i, 72, drawing)); } view(); noClip(); }
  Screen& screen(int drum) { return look.drums[drum].screen; }  // change the grain of a drum for this shot: p.screen(PINK) = Screen::dots(16)
  Inks dark(float amount = 1) const { return ink(look.dark(), amount); }

  // ---- camera over the page: look at page point (cx, cy) with a zoom. The grain grows with it and stays sharp
  void view(float cx, float cy, float zoom, float deg = 0) { z = zoom * W / w; float c = cosf(deg * DEG), s = sinf(deg * DEG); A = z * c; B = z * s; ox = W * .5f - (A * cx - B * cy); oy = H * .5f - (B * cx + A * cy); if (zoom > 1.001f) slipZoom = zoom; }
  void view() { z = W / w; A = z; B = 0; ox = oy = 0; ox = W * .5f - A * w / 2; oy = H * .5f - A * h / 2; }
  float scale() const { return z; }
  V2 toPx(V2 p) const { return {A * p.x - B * p.y + ox, B * p.x + A * p.y + oy}; }
  V2 toPage(float X, float Y) const { X -= ox; Y -= oy; float k = 1 / (z * z); return {(A * X + B * Y) * k, (-B * X + A * Y) * k}; }

  // ---- keep the drawing inside a shape (a panel, a letter, a cut-out)
  void clip(const Shape& s) { mask.assign((size_t)W * H, 0); raster(s, [&](size_t q, float c) { mask[q] = c; }); }
  void noClip() { mask.clear(); }

  // ---- flat ink. fill: the shape stands in front, everything below it is left out of all plates
  void fill(const Shape& s, const Inks& m) { raster(s, [&](size_t q, float c) { V2 g = at(q); if (!mask.empty()) c *= mask[q]; for (int d = 0; d < n; d++) D[d][q] = mix(D[d][q], grain(d, g, m.a[d]), c); }); }
  // over: the shape prints on top and the inks below stay. This is how two inks make a third colour
  void over(const Shape& s, const Inks& m) { raster(s, [&](size_t q, float c) { V2 g = at(q); if (!mask.empty()) c *= mask[q]; for (int d = 0; d < n; d++) if (m.a[d] > 0) D[d][q] = std::max(D[d][q], c * grain(d, g, m.a[d])); }); }
  // leave a hole in one plate (or in all of them, drum = -1): blank paper, or only the other inks
  void cut(const Shape& s, int drum = -1) { raster(s, [&](size_t q, float c) { if (!mask.empty()) c *= mask[q]; for (int d = 0; d < n; d++) if (drum < 0 || d == drum) D[d][q] *= 1 - c; }); }
  void line(const vector<V2>& q, float width, const Inks& m, float upTo = 1) { over(shape::line(q, width, upTo), m); }
  // ---- soft ink: amount(x, y) says how much of this drum, see fade::. The other inks stay
  void tone(const Shape& s, int drum, const std::function<float(float, float)>& amount) { raster(s, [&](size_t q, float c) { V2 g = at(q); if (!mask.empty()) c *= mask[q]; D[drum][q] = std::max(D[drum][q], c * grain(drum, g, clamp(amount(g.x, g.y)))); }); }
  void tone(int drum, const std::function<float(float, float)>& amount) { V2 a = toPage(0, 0), b = toPage((float)W, 0), c = toPage((float)W, (float)H), d = toPage(0, (float)H); tone(shape::poly({a, b, c, d}), drum, amount); }  // the whole page

  // ---- print a picture made by render(), Tone::make or Tone::separate. It stands in front of what is there; overlay = true lets the inks below shine through
  void print(const Tone& t, bool overlay = false) {
    if (keepSeen) seen.push_back(t);
    const float tc = cosf(-t.turn * DEG), ts = sinf(-t.turn * DEG), mx = t.X + t.PW / 2, my = t.Y + t.PH / 2, up = std::max(1.f, z * t.PW / t.w), gx = t.w / t.PW, gy = t.h / t.PH; const bool hasE = !t.e.empty(); const int ld = t.lineDrum < 0 ? look.dark() : t.lineDrum;
    rows(H, [&](int y) { for (int x = 0; x < W; x++) {
      size_t q = (size_t)y * W + x; float cl = mask.empty() ? 1 : mask[q]; if (cl <= 0) continue; V2 g = toPage(x + .5f, y + .5f); float lx = g.x - mx, ly = g.y - my; if (t.turn != 0) { float k = tc * lx - ts * ly; ly = ts * lx + tc * ly; lx = k; } lx = (lx + t.PW / 2) * gx; ly = (ly + t.PH / 2) * gy;
      if (lx < 0 || ly < 0 || lx >= t.w || ly >= t.h) continue; float al = clamp((sample(t.a, t.w, t.h, lx, ly) - .5f) * up + .5f) * cl; if (al <= 0) continue;
      bool shadow = false; if (!t.z.empty()) { float zz = t.z[(size_t)ly * t.w + (size_t)lx]; shadow = zz > 9e7f && zz < 9e8f; }  // floor shadows always print over what is there
      for (int d = 0; d < n; d++) { float c = t.c[d].empty() ? 0 : grain(d, g, clamp(sample(t.c[d], t.w, t.h, lx, ly))); if (hasE && d == ld) c = std::max(c, clamp((sample(t.e, t.w, t.h, lx, ly) - .5f) * up + .5f)); if (shadow || overlay) D[d][q] = std::max(D[d][q], al * c); else D[d][q] = mix(D[d][q], c, al); }
    } });
  }

  // ---- coarse dots as things: take the dots of one drum of a picture, move them, draw them again
  vector<Dotlet> dots(const Tone& t, int drum, float pitch = 16, float angle = 45) const {
    vector<Dotlet> o; if (t.c[drum].empty()) return o; float ca = cosf(angle * DEG), sa = sinf(angle * DEG), R0 = hypotf(t.PW, t.PH) / 2 + pitch, mx = t.X + t.PW / 2, my = t.Y + t.PH / 2; int k = (int)(R0 / pitch) + 1; int id = 0; float cu = floorf((mx * ca + my * sa) / pitch), cv = floorf((-mx * sa + my * ca) / pitch);
    for (int j = -k; j <= k; j++) for (int i = -k; i <= k; i++) { id++; float u = (cu + i) * pitch, v = (cv + j) * pitch, x = u * ca - v * sa, y = u * sa + v * ca, lx = (x - t.X) * t.w / t.PW, ly = (y - t.Y) * t.h / t.PH; if (lx < 0 || ly < 0 || lx >= t.w || ly >= t.h) continue; if (sample(t.a, t.w, t.h, lx, ly) < .5f) continue; float c = clamp(sample(t.c[drum], t.w, t.h, lx, ly)); if (c <= .02f) continue; o.push_back({x, y, discRadius(c) * pitch, id, x, y, c}); }
    return o;
  }
  void draw(const vector<Dotlet>& d, const Inks& m) {
    const int band = 64, nb = (H + band - 1) / band; vector<vector<int>> bin(nb); vector<V2> c(d.size());
    for (size_t i = 0; i < d.size(); i++) { c[i] = toPx({d[i].x, d[i].y}); float r = d[i].r * z + 1; int a = (int)floorf((c[i].y - r) / band), b = (int)floorf((c[i].y + r) / band); for (int k = std::max(0, a); k <= std::min(nb - 1, b); k++) bin[k].push_back((int)i); }
    rows(nb, [&](int b) { for (int i : bin[b]) { float r = d[i].r * z; if (r <= .05f) continue; int y0 = std::max(b * band, (int)floorf(c[i].y - r - 1)), y1 = std::min(std::min(H, (b + 1) * band) - 1, (int)ceilf(c[i].y + r + 1)), x0 = std::max(0, (int)floorf(c[i].x - r - 1)), x1 = std::min(W - 1, (int)ceilf(c[i].x + r + 1)); for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float q = clamp(.5f + r - hypotf(x + .5f - c[i].x, y + .5f - c[i].y)); if (r < .5f) q *= r * 2; if (q > 0) { size_t k = (size_t)y * W + x; if (!mask.empty()) q *= mask[k]; V2 g = at(k); for (int j = 0; j < n; j++) if (m.a[j] > 0) D[j][k] = std::max(D[j][k], q * grain(j, g, m.a[j])); } } } });
  }

  // ---- letters. They stand in front (fill). m = {} (blankPaper()) cuts them out of the ink. safe = false: may leave the page on purpose
  Text text(const Font& f, const string& s, float x, float y, const TextStyle& st, const Inks& m, bool safe = true) { Text t = layout(f, s, x, y, st); fill(t.all(), m); note(s, t, st.size, safe, m); return t; }
  // the same, printed over the inks below
  Text textOver(const Font& f, const string& s, float x, float y, const TextStyle& st, const Inks& m, bool safe = true) { Text t = layout(f, s, x, y, st); over(t.all(), m); note(s, t, st.size, safe, m); return t; }
  // Letters come in one after another. u 0..1. how: 0 rise from the base line, 1 pop up in size, 2 typed
  Text textIn(const Font& f, const string& s, float x, float y, const TextStyle& st, float u, const Inks& m, int how = 0) {
    Text t = layout(f, s, x, y, st); int k = std::max(1, (int)t.letters.size()); vector<float> old = mask;
    for (int i = 0; i < (int)t.letters.size(); i++) { auto& g = t.letters[i]; float a = how == 2 ? (u * k > i ? 1.f : 0.f) : easeOut(clamp((u - .65f * i / k) / .35f)); if (a <= 0) continue; Shape q = g.shape;
      if (how == 0) { clip(shape::rect(g.x - st.size, g.y - f.cap * st.size * 1.35f, g.w + 2 * st.size, f.cap * st.size * 1.35f - f.desc * st.size)); q.move(0, (1 - a) * f.cap * st.size * 1.4f); fill(q, m); mask = old; }
      else { if (how == 1) q.scale(overshoot(a), g.x + g.w / 2, g.y - f.cap * st.size / 2); fill(q, m); } }
    note(s, t, st.size, true, m); return t;
  }
  // Text on a bar with even padding all round. text = {} cuts the letters out of the bar, so they stay sharp. Returns the bar
  Shape label(const Font& f, const string& s, float x, float y, TextStyle st, const Inks& bar, const Inks& letters = {}, float pad = .38f, float u = 1) {
    Text t = layout(f, s, x, y, st); float P = pad * st.size, L = t.x0 - P * 1.25f, r = t.x1 + P * 1.25f, W1 = (r - L) * easeOut(u); float X = st.align == Align::Right ? r - W1 : st.align == Align::Center ? (L + r - W1) / 2 : L; Shape b = shape::rect(X, t.y0 - P, W1, t.height() + 2 * P); if (st.turn != 0) b.turn(st.turn, x, y); fill(b, bar);
    if (u >= .999f) fill(t.all(), letters); else { vector<float> old = mask; clip(b); fill(t.all(), letters); mask = old; } note(s, t, st.size, true, letters.sum() > 0 ? letters : bar); return b;
  }

  // ---- the drums that are still rolling: cut off what they have not printed yet. The film calls this before the captions
  void roll() { for (int d = 0; d < n; d++) if (pass[d] < 1) { float F = mix(-60.f, w + 60, pass[d]); rows(H, [&](int y) { float edge = F + 5 * (noise(y * w / W * .02f, d + 3.f, 5) - .5f); for (int x = 0; x < W; x++) D[d][(size_t)y * W + x] *= smooth(edge + 9, edge - 9, (x + .5f) * w / W); }); } }

  // How far a drum sits off in this drawing: its own slip plus a small change from print to print
  void slipOf(int d, float& x, float& y, float& t) const { const Drum& q = look.drums[d]; float j = d == 0 ? 0 : look.jitter; x = q.slipX + j * 1.5f * (rnd(drawing, d, 41) - .5f); y = q.slipY + j * 1.5f * (rnd(drawing, d, 42) - .5f); t = q.turn + j * .05f * (rnd(drawing, d, 43) - .5f); }
  // ---- run the sheet through the machine: every drum takes light away from the paper. Gives 8-bit RGB
  vector<unsigned char> press() const {
    vector<unsigned char> o((size_t)W * H * 3); const float f = W / w, gr = look.grain; struct S { float x, y, c, s; int seed; V k; }; S sl[DRUMS]; const float zm = std::min(6.f, slipZoom);
    for (int d = 0; d < n; d++) { float x, y, t; slipOf(d, x, y, t); const Ink& k = look.drums[d].ink; sl[d] = {x * f * zm, y * f * zm, cosf(-t * DEG), sinf(-t * DEG), d * 31 + (look.boil > .5f ? drawing * 7 : 0), {1 - k.r / 255, 1 - k.g / 255, 1 - k.b / 255}}; }
    float track[6]; for (int i = 0; i < 6; i++) track[i] = h * (.07f + .172f * i);
    rows(H, [&](int y) { const float Y = y / f; float rowOf[DRUMS], tr = 0; for (int d = 0; d < n; d++) rowOf[d] = noise(Y * .035f, sl[d].seed * .37f, 51 + d) - .5f; for (float q : track) tr = std::max(tr, smooth(15, 9, fabsf(Y - q)));
      for (int x = 0; x < W; x++) { const float X = x / f; size_t q = (size_t)y * W + x; const float fib = noise(X * .50f, Y * .10f, 3) - .5f, fib2 = noise(X * .09f, Y * .46f, 4) - .5f, cloud = noise(X * .010f, Y * .010f, 9) - .5f, tooth = rnd(x, y, 5);
        const float hole = noise(X * .62f, Y * .62f, 21), pt = 1 + gr * (.012f * fib + .012f * fib2 + .012f * cloud + .012f * (tooth - .5f)); float r = look.paper.r * pt, g = look.paper.g * pt, b = look.paper.b * pt;
        for (int d = 0; d < n; d++) { const S& s = sl[d]; float px = x + .5f - W * .5f, py = y + .5f - H * .5f, c = sample(D[d], W, H, s.c * px - s.s * py + W * .5f - s.x, s.s * px + s.c * py + H * .5f - s.y); if (c <= .003f) continue;
          const float we = look.drums[d].wear * gr, low = noise(X * .0022f + s.seed, Y * .006f, 60 + d) - .5f, spot = noise(X * .045f, Y * .06f, s.seed + 61) - .5f; float k = 1 - we * (.05f + .16f * low + .09f * rowOf[d] + .09f * spot);
          k *= 1 - we * .75f * smooth(.80f, .93f, hole) * (.45f + .55f * tooth); if (tr > 0) k *= 1 - look.tracks * we * .13f * tr * smooth(.35f, .7f, noise(X * .16f, Y * .13f, 77)); c = clamp(c * k); r *= 1 - c * s.k.x; g *= 1 - c * s.k.y; b *= 1 - c * s.k.z; }
        const float live = 1.6f * (tooth - .5f); o[q * 3] = (unsigned char)clamp(r + live + .5f, 0, 255); o[q * 3 + 1] = (unsigned char)clamp(g + live + .5f, 0, 255); o[q * 3 + 2] = (unsigned char)clamp(b + live + .5f, 0, 255); } });
    return o;
  }
  vector<float> mask;

 private:
  float z = 1, A = 1, B = 0, ox = 0, oy = 0, slipZoom = 1; int boilX[DRUMS], boilY[DRUMS];
  V2 at(size_t q) const { return toPage((float)(q % W) + .5f, (float)(q / W) + .5f); }
  void note(const string& s, const Text& t, float size, bool safe, const Inks& m) { V2 a = toPx({t.x0, t.y0}), b = toPx({t.x1, t.y1}); float f = w / W; int k = 0; for (float x : m.a) k += x > .1f; texts.push_back({s, std::min(a.x, b.x) * f, std::min(a.y, b.y) * f, std::max(a.x, b.x) * f, std::max(a.y, b.y) * f, size * z * f, safe, k}); }
  // an amount of ink at a place becomes grain, dots or lines
  float grain(int d, V2 g, float c) const {
    const Screen& s = look.drums[d].screen; if (s.mod) c = s.mod(g.x, g.y, c); if (c <= s.lightEnd) return 0; if (c >= s.darkEnd) return 1; const float px = 1 / (s.pitch * z);
    if (s.shape == Dot::Grain) { if (px > 1.6f) return c; const bool b = look.boil > .5f; float v = dotAt(Dot::Grain, g.x / s.pitch + (b ? boilX[d] : d * 37), g.y / s.pitch + (b ? boilY[d] : d * 91), c, px); return px > .8f ? mix(v, c, (px - .8f) / .8f) : v; }
    float u, v; if (s.shape == Dot::Ring) { u = 0; v = (hypotf(g.x - s.cx, g.y - s.cy) + s.ox) / s.pitch; } else { float X = g.x - s.ox, Y = g.y - s.oy, ca = cosf(s.angle * DEG), sa = sinf(s.angle * DEG); u = (X * ca + Y * sa) / s.pitch; v = (-X * sa + Y * ca) / s.pitch; } return px > .55f ? c : dotAt(s.shape, u, v, c, px);
  }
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
    rows(bh, [&](int y) { float c = 0; const float* r = &acc[(size_t)y * (bw + 2)]; size_t q = (size_t)(y + Y0) * W + X0; for (int x = 0; x < bw; x++, q++) { c += r[x]; float v = std::min(1.f, fabsf(c)); if (v > .002f) out(q, v); } });
  }
};
}  // namespace ht
