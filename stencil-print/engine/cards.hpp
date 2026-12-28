// cards.hpp - everything about the cut card: exact outlines, joining and cutting shapes, clean curves from a picture,
// the bridge solver that keeps every inner piece in place, and the test that finds pieces that would fall out.
#pragma once
#include "shape.hpp"
namespace ht {

// Exact edge coverage of closed outlines, in pixels. out(index, coverage) is called from several threads, one row each
template <class F> void rasterLoops(const vector<vector<V2>>& L, int W, int H, F out) {
  float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (auto& l : L) for (auto& q : l) { x0 = std::min(x0, q.x); y0 = std::min(y0, q.y); x1 = std::max(x1, q.x); y1 = std::max(y1, q.y); }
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

// ---------- a field: how much of every small cell is inside, 0..1. The working bench for joining, cutting and smoothing
struct Field {
  int w = 0, h = 0; float cell = 2, X = 0, Y = 0; vector<float> v;
  Field() {}
  Field(float x, float y, float pw, float ph, float cellSize) : w((int)(pw / cellSize + .5f) + 1), h((int)(ph / cellSize + .5f) + 1), cell(cellSize), X(x), Y(y), v((size_t)w * h, 0) {}
  static Field page(float cell = 2, float margin = 60) { return Field(-margin, -margin, pageSize().x + 2 * margin, pageSize().y + 2 * margin, cell); }   // the page and a frame of card around it
  float& at(int x, int y) { return v[(size_t)y * w + x]; } float at(int x, int y) const { return v[(size_t)y * w + x]; }
  V2 place(int x, int y) const { return {X + (x + .5f) * cell, Y + (y + .5f) * cell}; }
  Field& put(const Shape& s) { vector<vector<V2>> L; for (auto& l : s.loops) { L.emplace_back(); for (auto& p : l) L.back().push_back({(p.x - X) / cell, (p.y - Y) / cell}); } rasterLoops(L, w, h, [&](size_t q, float c) { v[q] = std::max(v[q], c); }); return *this; }
  Field& fill(const std::function<float(float, float)>& fn) { rows(h, [&](int y) { for (int x = 0; x < w; x++) { V2 p = place(x, y); at(x, y) = fn(p.x, p.y); } }); return *this; }
  Field& blur(float units) { int r = (int)(units / cell + .5f); if (r < 1) return *this; vector<float> t(v.size()); for (int pass = 0; pass < 3; pass++) {
      rows(h, [&](int y) { float s = 0; const float* q = &v[(size_t)y * w]; auto g = [&](int x) { return q[std::min(w - 1, std::max(0, x))]; }; for (int x = -r; x <= r; x++) s += g(x); for (int x = 0; x < w; x++) { t[(size_t)y * w + x] = s / (2 * r + 1); s += g(x + r + 1) - g(x - r); } });
      rows(w, [&](int x) { float s = 0; auto g = [&](int y) { return t[(size_t)std::min(h - 1, std::max(0, y)) * w + x]; }; for (int y = -r; y <= r; y++) s += g(y); for (int y = 0; y < h; y++) { v[(size_t)y * w + x] = s / (2 * r + 1); s += g(y + r + 1) - g(y - r); } }); } return *this; }
};

// ---------- how the knife follows a picture
struct Cut {
  float smooth = 5;     // rounds steps and small bumps, in page units. 3 for fine work, 10 for a bold poster
  float crumbs = 260;   // islands and holes smaller than this area (page units squared) are left out
  float facets = 0;     // 0 smooth curves. 3 to 8: long straight cuts, like a quick knife
};

// Follows the border of a field and gives clean outlines: no steps, no crumbs
inline Shape trace(const Field& f, const Cut& c = {}, float level = .5f) {
  const int W = f.w + 1, H = f.h + 1; auto val = [&](int x, int y) { return x < 1 || y < 1 || x > f.w || y > f.h ? 0.f : f.at(x - 1, y - 1); };  // one empty cell all round closes every outline
  const size_t N = (size_t)(W + 1) * (H + 1); vector<int> next(2 * N, -1); auto hor = [&](int x, int y) { return (int)(2 * ((size_t)y * (W + 1) + x)); }; auto ver = [&](int x, int y) { return hor(x, y) + 1; };
  rows(H, [&](int y) { for (int x = 0; x < W; x++) { float a = val(x, y), b = val(x + 1, y), d = val(x, y + 1), e = val(x + 1, y + 1); int k = (a > level) | (b > level) << 1 | (e > level) << 2 | (d > level) << 3; if (k == 0 || k == 15) continue; const int T = hor(x, y), B = hor(x, y + 1), L = ver(x, y), R = ver(x + 1, y);
      switch (k) { case 1: next[L] = T; break; case 2: next[T] = R; break; case 3: next[L] = R; break; case 4: next[R] = B; break; case 6: next[T] = B; break; case 7: next[L] = B; break; case 8: next[B] = L; break; case 9: next[B] = T; break; case 11: next[B] = R; break; case 12: next[R] = L; break; case 13: next[R] = T; break; case 14: next[T] = L; break;
        case 5: if (a + b + d + e > 4 * level) { next[L] = B; next[R] = T; } else { next[L] = T; next[R] = B; } break; case 10: if (a + b + d + e > 4 * level) { next[T] = L; next[B] = R; } else { next[T] = R; next[B] = L; } break; } } });
  auto point = [&](int id) { size_t q = (size_t)id / 2; int x = (int)(q % (W + 1)), y = (int)(q / (W + 1)); float a = val(x, y), b = (id & 1) ? val(x, y + 1) : val(x + 1, y), t = fabsf(b - a) < 1e-6f ? .5f : clamp((level - a) / (b - a)); float px = x - .5f + ((id & 1) ? 0 : t), py = y - .5f + ((id & 1) ? t : 0); return V2{f.X + px * f.cell, f.Y + py * f.cell}; };
  Shape out; vector<char> done(next.size(), 0);
  for (size_t i = 0; i < next.size(); i++) { if (next[i] < 0 || done[i]) continue; vector<V2> l; int k = (int)i; while (k >= 0 && !done[k]) { done[k] = 1; l.push_back(point(k)); k = next[k]; } if (l.size() < 4) continue;
    double A = 0; for (size_t j = 0; j < l.size(); j++) { V2 p = l[j], q = l[(j + 1) % l.size()]; A += p.x * (double)q.y - q.x * (double)p.y; } if (fabs(A) / 2 < c.crumbs) continue;
    const int n = (int)l.size(), r = std::min(n / 6, (int)(c.smooth / f.cell + .5f)); for (int pass = 0; pass < 4 && r > 0; pass++) { vector<V2> m(n); float k2 = (pass & 1) ? -1.03f : 1; V2 s{0, 0}; for (int j = -r; j <= r; j++) s = s + l[(j + n) % n]; for (int j = 0; j < n; j++) { V2 av = s * (1.f / (2 * r + 1)); m[j] = l[j] + (av - l[j]) * k2; s = s + l[(j + r + 1) % n] - l[(j - r + n) % n]; } l.swap(m); }  // smooth without shrinking
    const float tol = c.facets > 0 ? c.facets : .18f; vector<char> keep(n, 0); int far = 0; float best = 0; for (int j = 1; j < n; j++) { float d = len(l[j] - l[0]); if (d > best) { best = d; far = j; } } keep[0] = keep[far] = 1; vector<std::pair<int, int>> st{{0, far}, {far, n}};
    while (!st.empty()) { auto [a, b] = st.back(); st.pop_back(); if (b - a < 2) continue; V2 p = l[a], q = l[b % n], d = q - p; float L = std::max(1e-6f, len(d)); int at = -1; float m = tol; for (int j = a + 1; j < b; j++) { V2 e = l[j] - p; float dist = L < 1e-3f ? len(e) : fabsf(e.x * d.y - e.y * d.x) / L; if (dist > m) { m = dist; at = j; } } if (at >= 0) { keep[at] = 1; st.push_back({a, at}); st.push_back({at, b}); } }
    vector<V2> s; for (int j = 0; j < n; j++) if (keep[j]) s.push_back(l[j]); if (s.size() > 2) out.loops.push_back(s); }
  return out;
}

// ---------- shapes that join and cut each other
// Works on the page and 60 units around it: move() a shape to its place first. Shape::add() only puts outlines side by side. Where they overlap, use plus() here, or the overlap may turn into a hole
namespace knife {
inline Field field(const Shape& s, float cell = 2) { Field f = Field::page(cell); f.put(s); return f; }
inline Shape plus(const Shape& a, const Shape& b, Cut c = {1.5f, 40}) { Field f = field(a); f.put(b); return trace(f, c); }                                                                                                        // a and b as one piece
inline Shape minus(const Shape& a, const Shape& b, Cut c = {1.5f, 40}) { Field f = field(a), g = field(b); for (size_t i = 0; i < f.v.size(); i++) f.v[i] = std::min(f.v[i], 1 - g.v[i]); return trace(f, c); }                      // a without b
inline Shape both(const Shape& a, const Shape& b, Cut c = {1.5f, 40}) { Field f = field(a), g = field(b); for (size_t i = 0; i < f.v.size(); i++) f.v[i] = std::min(f.v[i], g.v[i]); return trace(f, c); }                           // only where both are
inline Shape grow(const Shape& a, float units, Cut c = {3, 40}) { Field f = field(a); f.blur(fabsf(units)); return trace(f, c, clamp(.5f - .42f * (units > 0 ? 1 : -1))); }                                                         // fatter (+) or thinner (-)
}  // namespace knife

// ---------- a card: the openings, and the bridges of card that stay in them
struct Loose { V2 at; float area; };
struct Stencil {
  Shape open, bridges, also;  // also: small bits of card that were cut away afterwards
  Stencil() {}
  Stencil(const Shape& s) : open(s) {}
  Stencil& move(float x, float y) { open.move(x, y); bridges.move(x, y); also.move(x, y); return *this; }
  Stencil& scale(float s, float cx, float cy) { open.scale(s, cx, cy); bridges.scale(s, cx, cy); also.scale(s, cx, cy); return *this; }
  Stencil& turn(float d, float cx, float cy) { open.turn(d, cx, cy); bridges.turn(d, cx, cy); also.turn(d, cx, cy); return *this; }
  bool empty() const { return open.loops.empty(); }
};
struct Bridges {
  float width = 13;      // of one bridge, in page units. Under 7 it tears, over 26 it cuts the picture apart
  float angle = 90;      // direction in degrees. 90 = up and down
  bool shortest = false; // true: take the shortest way in any direction and forget the angle
  int perIsland = 2;     // 1 or 2. Two hold a big piece flat, 1 is enough for small ones
  float comb = 0;        // more than 0: straight gaps through everything, this far apart. The classic look
  float crooked = 1;     // 0 ruler, 1 hand, 2 wild
  float smallest = 260;  // pieces of card smaller than this (page units squared) are not worth a bridge: they are cut away
  int seed = 1;
};
namespace detail {
// card pieces: 0 = opening, 1 = the big outer piece, 2.. = pieces that hang in the air
struct Pieces { int w, h; vector<int> id; vector<int> size; vector<V2> centre; };
inline Pieces pieces(const vector<char>& card, int w, int h) {
  Pieces P{w, h, vector<int>(card.size(), 0), {0}, {{0, 0}}}; vector<int> st; int n = 0; auto flood = [&](int s) { n++; P.size.push_back(0); double cx = 0, cy = 0; st.push_back(s); P.id[s] = n; while (!st.empty()) { int q = st.back(); st.pop_back(); int x = q % w, y = q / w; P.size[n]++; cx += x; cy += y; if (x > 0 && card[q - 1] && !P.id[q - 1]) { P.id[q - 1] = n; st.push_back(q - 1); } if (x + 1 < w && card[q + 1] && !P.id[q + 1]) { P.id[q + 1] = n; st.push_back(q + 1); } if (y > 0 && card[q - w] && !P.id[q - w]) { P.id[q - w] = n; st.push_back(q - w); } if (y + 1 < h && card[q + w] && !P.id[q + w]) { P.id[q + w] = n; st.push_back(q + w); } } P.centre.push_back({(float)(cx / P.size[n]), (float)(cy / P.size[n])}); };
  int s0 = 0; while (s0 < w * h && !card[s0]) s0++; if (s0 < w * h) flood(s0); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if ((x == 0 || y == 0 || x == w - 1 || y == h - 1) && card[(size_t)y * w + x] && !P.id[(size_t)y * w + x]) { int keep = n; flood(y * w + x); for (auto& i : P.id) if (i == n) i = 1; P.size[1] += P.size[n]; P.size.pop_back(); P.centre.pop_back(); n = keep; }
  for (int i = 0; i < w * h; i++) if (card[i] && !P.id[i]) flood(i); return P;
}
inline Field openField(const Stencil& s, float cell) { Field f = Field::page(cell, 90); f.put(s.open); if (!s.bridges.loops.empty()) { Field b = Field::page(cell, 90); b.put(s.bridges); for (size_t i = 0; i < f.v.size(); i++) f.v[i] *= 1 - b.v[i]; } f.put(s.also); for (int y = 0; y < f.h; y++) for (int x = 0; x < f.w; x++) { V2 p = f.place(x, y); if (p.x < -40 || p.y < -40 || p.x > pageSize().x + 40 || p.y > pageSize().y + 40) f.at(x, y) = 0; } return f; }   // the frame of the card is always card
inline Shape strip(V2 a, V2 b, float w, float crooked, int seed) { V2 d = b - a; float L = std::max(1e-3f, len(d)); d = d * (1 / L); V2 n{-d.y, d.x}; vector<V2> l, r; const int k = 6; for (int i = 0; i <= k; i++) { float u = (float)i / k, wide = w * .5f * (1 + .35f * powf(fabsf(2 * u - 1), 3)); V2 c = a + d * (L * u) + n * (crooked * w * .10f * (rnd(i, seed, 1) - .5f)); l.push_back(c + n * (wide * (1 + crooked * .22f * (rnd(i, seed, 2) - .5f)))); r.push_back(c - n * (wide * (1 + crooked * .22f * (rnd(i, seed, 3) - .5f)))); } l.insert(l.end(), r.rbegin(), r.rend()); return Shape{{l}}; }
}  // namespace detail

// Pieces of card that nothing holds. Give a list to get their places and sizes (page units squared)
inline int islands(const Stencil& s, vector<Loose>* where = nullptr, float cell = 3) { Field f = detail::openField(s, cell); vector<char> card(f.v.size()); for (size_t i = 0; i < card.size(); i++) card[i] = f.v[i] < .5f; auto P = detail::pieces(card, f.w, f.h); int n = 0; for (size_t i = 2; i < P.size.size(); i++) if (P.size[i] > 3) { n++; if (where) where->push_back({f.place((int)P.centre[i].x, (int)P.centre[i].y), P.size[i] * cell * cell}); } return n; }
// Pieces that hang on something thinner than width: they would tear off after a few prints
inline int weak(const Stencil& s, float width = 6, vector<Loose>* where = nullptr) { const float cell = 2; Field f = detail::openField(s, cell); vector<char> card(f.v.size()); const int r = std::max(1, (int)(width / cell / 2 + .5f)); vector<char> c0(f.v.size()); for (size_t i = 0; i < c0.size(); i++) c0[i] = f.v[i] < .5f; card = c0; rows(f.h, [&](int y) { for (int x = 0; x < f.w; x++) { char ok = 1; for (int j = -r; j <= r && ok; j++) for (int i = -r; i <= r && ok; i++) if (i * i + j * j <= r * r) { int X = x + i, Y = y + j; if (X >= 0 && Y >= 0 && X < f.w && Y < f.h) ok = c0[(size_t)Y * f.w + X]; } card[(size_t)y * f.w + x] = ok; } }); auto P = detail::pieces(card, f.w, f.h); int n = 0; for (size_t i = 2; i < P.size.size(); i++) if (P.size[i] * cell * cell > 700) { n++; if (where) where->push_back({f.place((int)P.centre[i].x, (int)P.centre[i].y), P.size[i] * cell * cell}); } return n; }

// THE BRIDGE SOLVER. Cuts the comb if you want one, then looks for pieces that would fall out and ties each one
// to its neighbour, until everything hangs on the frame. The same shape always gets the same bridges
inline Stencil bridge(const Shape& open, const Bridges& B = {}) {
  Stencil S(open); float x0, y0, x1, y1; open.box(x0, y0, x1, y1); if (open.loops.empty()) return S; const V2 dir{cosf(B.angle * DEG), sinf(B.angle * DEG)}, nor{-dir.y, dir.x};
  if (B.comb > 0) { const V2 c = pageSize() * .5f; const float R = hypotf(pageSize().x, pageSize().y) / 2 + 100; int n = (int)(R / B.comb) + 1; for (int i = -n; i <= n; i++) { float o = (i + .5f + .18f * B.crooked * (rnd(i, B.seed, 7) - .5f)) * B.comb; V2 m = c + nor * o; float t0 = -R; int k = 0; while (t0 < R) { float t1 = std::min(R, t0 + 260); V2 a = m + dir * (t0 - 2), b = m + dir * (t1 + 2); float ja = B.crooked * B.width * .30f * (rnd(i, k, B.seed) - .5f), jb = B.crooked * B.width * .30f * (rnd(i, k + 1, B.seed) - .5f), wa = B.width * .5f * (1 + .25f * B.crooked * (rnd(i, k, B.seed + 3) - .5f)), wb = B.width * .5f * (1 + .25f * B.crooked * (rnd(i, k + 1, B.seed + 3) - .5f)); S.bridges.loops.push_back({a + nor * (ja + wa), b + nor * (jb + wb), b + nor * (jb - wb), a + nor * (ja - wa)}); t0 = t1; k++; } } }
  const float cell = 3; for (int round = 0; round < 14; round++) {
    Field f = detail::openField(S, cell); const int w = f.w, h = f.h; vector<char> card(f.v.size()); for (size_t i = 0; i < card.size(); i++) card[i] = f.v[i] < .5f; auto P = detail::pieces(card, w, h); const int n = (int)P.size.size(); if (n <= 2) break; int added = 0;
    vector<vector<int>> cells(n); for (int i = 0; i < w * h; i++) if (P.id[i] > 1) cells[P.id[i]].push_back(i);
    for (int k = 2; k < n; k++) { if (P.size[k] * cell * cell <= std::max(3 * cell * cell, B.smallest)) { Field m = f; std::fill(m.v.begin(), m.v.end(), 0.f); for (int i : cells[k]) for (int Y = -1; Y <= 1; Y++) for (int X = -1; X <= 1; X++) { int x = i % w + X, y = i / w + Y; if (x >= 0 && y >= 0 && x < w && y < h) m.at(x, y) = 1; } S.also.add(trace(m, {1, 1})); added++; continue; }  // dust, not a piece
      struct Way { V2 a, b; float cost, side; }; vector<Way> best; bool any = B.shortest; int dirs = 2; for (int go = 0; go < 2 && best.empty(); go++) { if (go) any = true; dirs = any ? 16 : 2; for (int q = 0; q < dirs; q++) { V2 d = any ? V2{cosf(TAU * q / dirs), sinf(TAU * q / dirs)} : dir * (q ? -1.f : 1.f), m{-d.y, d.x}; float lo = 1e9f, hi = -1e9f; for (int i : cells[k]) { float o = (i % w) * m.x + (i / w) * m.y; lo = std::min(lo, o); hi = std::max(hi, o); } Way W{{0, 0}, {0, 0}, 1e9f, (float)q};
        for (int e = -3; e <= 3; e++) { float o = mix(lo, hi, .5f + e * .12f), t = -1e9f; V2 s; for (int i : cells[k]) { float x = (float)(i % w), y = (float)(i / w); if (fabsf(x * m.x + y * m.y - o) > .8f) continue; float a = x * d.x + y * d.y; if (a > t) { t = a; s = {x, y}; } } if (t < -1e8f) continue; float L = 0; bool hit = false; V2 p = s; while (L < 4000 / cell) { p = p + d; L++; int x = (int)(p.x + .5f), y = (int)(p.y + .5f); if (x < 0 || y < 0 || x >= w || y >= h) break; int id = P.id[(size_t)y * w + x]; if (id && id != k) { hit = true; break; } } if (!hit) continue; float cost = L + fabsf((float)e) * .06f * (hi - lo); if (cost < W.cost) { V2 A = f.place((int)s.x, (int)s.y) - d * (cell * 1.6f), Z = f.place((int)(p.x + .5f), (int)(p.y + .5f)) + d * (cell * 1.6f); W = {A, Z, cost, (float)q}; } }
        if (W.cost < 1e8f) best.push_back(W); } }
      if (best.empty()) continue; std::sort(best.begin(), best.end(), [](const Way& a, const Way& b) { return a.cost < b.cost; }); const float sz = sqrtf(P.size[k] * cell * cell); auto use = [&](const Way& W) { S.bridges.add(detail::strip(W.a, W.b, std::min(B.width, std::max(7.f, sz * .55f)), B.crooked, B.seed + (int)(W.a.x * 7 + W.a.y * 13))); added++; }; use(best[0]);
      if (B.perIsland > 1 && sz > B.width * 2.2f) for (size_t i = 1; i < best.size(); i++) { float da = fabsf(best[i].side - best[0].side) * TAU / dirs; if (cosf(da) < -.5f && best[i].cost < best[0].cost * 4 + 30) { use(best[i]); break; } } }
    if (!added) break; }
  return S;
}

// Letters as a stencil: any font, the inner pieces of A, B, D, O, R and the numbers get their bridges
inline Stencil letters(const Font& f, const string& s, float x, float y, const TextStyle& st, float bridgeWidth = 0, Text* laid = nullptr) { Text t = layout(f, s, x, y, st); if (laid) *laid = t; Bridges b; b.width = bridgeWidth > 0 ? bridgeWidth : std::max(5.f, st.size * .055f); b.angle = 90 + st.turn; b.crooked = .4f; return bridge(t.all(), b); }

// The picture is what stays paper: the area gets ink, the picture is left out and hangs on its bridges
inline Stencil leftOut(const Shape& area, const Shape& picture, const Bridges& b = {}, Cut c = {1.5f, 40}) { return bridge(knife::minus(area, picture, c), b); }
inline Stencil leftOut(const Shape& area, const vector<Shape>& pictures, const Bridges& b = {}, Cut c = {1.5f, 40}) { Field f = knife::field(area), g = Field::page(2); for (auto& p : pictures) g.put(p); for (size_t i = 0; i < f.v.size(); i++) f.v[i] = std::min(f.v[i], 1 - g.v[i]); return bridge(trace(f, c), b); }  // several pictures that may overlap

// ---------- pictures made of gaps
// Bars that get wider where the picture is darker. dark(x, y) 0..1. From far away a face, from near only cut lines
inline Shape bars(const std::function<float(float, float)>& dark, float pitch = 22, float angle = 0, float x0 = 0, float y0 = 0, float w = pageSize().x, float h = pageSize().y, float thinnest = 2.5f, float widest = .84f) {
  Shape s; const V2 d{cosf(angle * DEG), sinf(angle * DEG)}, n{-d.y, d.x}, c{x0 + w / 2, y0 + h / 2}; const float R = .5f * (fabsf(w * n.x) + fabsf(h * n.y)), L = .5f * (fabsf(w * d.x) + fabsf(h * d.y)), step = std::max(3.f, pitch * .30f); int k = (int)(R / pitch);
  for (int i = -k; i <= k; i++) { vector<V2> up, dn; auto close = [&] { if (up.size() > 3) { up.insert(up.end(), dn.rbegin(), dn.rend()); s.loops.push_back(up); } up.clear(); dn.clear(); }; for (float t = -L; t <= L; t += step) { V2 p = c + n * (i * pitch) + d * t; bool in = p.x >= x0 && p.y >= y0 && p.x <= x0 + w && p.y <= y0 + h; float g = 0; if (in) for (int e = -1; e <= 1; e++) { V2 q = p + d * (e * step); g += clamp(dark(q.x, q.y)) / 3; } float wd = g * widest * pitch; if (!in || wd < thinnest) { close(); continue; } up.push_back(p + n * (wd / 2)); dn.push_back(p - n * (wd / 2)); } close(); } return s;
}
// Drips, only where you ask for them: under the lowest opening at x. u 0..1 lets them run
inline Shape drips(const Shape& open, const vector<float>& xs, float length = 140, float width = 9, float u = 1, int seed = 1) {
  Shape o; Field f = Field::page(3); f.put(open); int k = 0; for (float x : xs) { k++; int X = (int)((x - f.X) / f.cell), Y = f.h - 1; if (X < 0 || X >= f.w) continue; while (Y > 0 && f.at(X, Y) < .5f) Y--; if (Y <= 0) continue; float y0 = f.place(X, Y).y - 6, L = length * (.55f + .9f * rnd(k, seed)) * easeOut(u), w = width * (.75f + .5f * rnd(k, seed, 2)) * .5f; vector<V2> p{{x - w * 2.2f, y0}, {x - w * 1.1f, y0 + 9}, {x - w * .8f, y0 + L * .5f}, {x - w * .75f, y0 + L * .85f}, {x - w * 1.15f, y0 + L}, {x - w * .8f, y0 + L + w * 1.3f}, {x, y0 + L + w * 1.8f}, {x + w * .8f, y0 + L + w * 1.3f}, {x + w * 1.15f, y0 + L}, {x + w * .75f, y0 + L * .85f}, {x + w * .8f, y0 + L * .5f}, {x + w * 1.1f, y0 + 9}, {x + w * 2.2f, y0}}; if (L > 12) o.loops.push_back(shape::curve(p, 6)); } return o;
}
}  // namespace ht
