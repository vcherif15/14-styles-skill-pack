// collage.hpp - the table: a stack of paper pieces, one lamp, one camera. Every ray of light is followed, so shadows between layers are right by themselves.
// Page: x right, y down, z up from the table to the camera, all in page units (16:9 page = 1920 x 1080).
#pragma once
#include "sheet.hpp"
#include "move.hpp"
#include <deque>
namespace ht {

struct Mat {  // where a piece lies in space
  V a{1, 0, 0}, b{0, 1, 0}, c{0, 0, 1}, p{0, 0, 0};
  V dir(V q) const { return a * q.x + b * q.y + c * q.z; }
  V operator()(V q) const { return dir(q) + p; }
  Mat operator*(const Mat& o) const { return {dir(o.a), dir(o.b), dir(o.c), (*this)(o.p)}; }
  Mat inverse() const { V r0 = cross(b, c), r1 = cross(c, a), r2 = cross(a, b); float k = 1 / dot(a, r0); r0 = r0 * k; r1 = r1 * k; r2 = r2 * k; Mat m; m.a = {r0.x, r1.x, r2.x}; m.b = {r0.y, r1.y, r2.y}; m.c = {r0.z, r1.z, r2.z}; m.p = m.dir(p) * -1; return m; }
  static Mat turn(float deg) { float c = cosf(deg * DEG), s = sinf(deg * DEG); Mat m; m.a = {c, s, 0}; m.b = {-s, c, 0}; return m; }
  // around the line p0-p1; the side to which n points goes up
  static Mat hinge(V2 p0, V2 p1, V2 n, float deg) { V2 e2 = p1 - p0; float l = std::max(1e-5f, len(e2)); V e{e2.x / l, e2.y / l, 0}, k{0, 0, 1}, N{n.x, n.y, 0}; N = norm(N - e * dot(N, e)); float c = cosf(deg * DEG), s = sinf(deg * DEG); V N2 = N * c + k * s, K2 = N * -s + k * c; Mat m; auto col = [&](V q) { return e * dot(q, e) + N2 * dot(q, N) + K2 * dot(q, k); }; m.a = col({1, 0, 0}); m.b = col({0, 1, 0}); m.c = col({0, 0, 1}); V o{p0.x, p0.y, 0}; m.p = o - m.dir(o); return m; }
};
enum class Side { Left, Right, Top, Bottom };

// One piece of paper on the table. All calls can be chained. x, y inside a piece are measured in its own picture, from its top left corner
struct Piece {
  Sheet s; float X = 0, Y = 0, lift_ = 0, turn_ = 0, scale_ = 1, stretch = 1; V2 pin_{0, 0}; Mat joint; bool jointed = false; Piece* parent = nullptr; bool cam = false, hero_ = false, still = false; float shade = 1; string name;
  struct Curl { float deg, amount, from; }; vector<Curl> curls; float bow_ = 0, bowDeg = 0, waveA = 0, waveL = 300, waveP = 0; std::function<float(float, float)> bend_; float hx = 0, hy = 0, hc = 0; bool half_ = false;

  Piece& at(float x, float y) { X = x; Y = y; return *this; }                 // where its pin lies on the page (or on its parent)
  Piece& pin(float x, float y) { pin_ = {x, y}; return *this; }              // the point it turns around, in its own picture. Without it: the middle
  Piece& turn(float deg) { turn_ = deg; return *this; }                       // clockwise
  Piece& size(float k) { scale_ = k; return *this; }
  Piece& lift(float z) { lift_ = z; return *this; }                           // height above whatever lies below it. More height = softer shadow, further away
  Piece& on(Piece& p) { parent = &p; return *this; }                          // moves with another piece; at() is now measured in that piece
  Piece& hinge(Side e, float deg) { float w = s.W(), h = s.H(); return e == Side::Left ? hinge(0, 0, 0, h, deg) : e == Side::Right ? hinge(w, 0, w, h, deg) : e == Side::Top ? hinge(0, 0, w, 0, deg) : hinge(0, h, w, h, deg); }  // opens like a door. 0 flat, 90 stands up, 180 lies on its face
  Piece& hinge(float x0, float y0, float x1, float y1, float deg) { V2 m = V2{s.W() / 2, s.H() / 2} - V2{x0, y0}, e = V2{x1 - x0, y1 - y0}, n{e.y, -e.x}; if (fabsf(dot(m, n)) > 1e-3f && dot(m, n) < 0) n = n * -1; joint = Mat::hinge({x0, y0}, {x1, y1}, n, deg) * joint; jointed = true; return *this; }
  Piece& curl(float deg, float amount, float from = .35f) { curls.push_back({deg, amount, from}); return *this; }   // the edge in direction deg rolls up by amount units, beginning at `from` of the way
  Piece& bow(float amount, float deg = 0) { bow_ = amount; bowDeg = deg; return *this; }                             // arched like a bridge along deg
  Piece& wave(float amount, float length = 300, float phase = 0) { waveA = amount; waveL = length; waveP = phase; return *this; }
  Piece& bend(std::function<float(float, float)> f) { bend_ = f; return *this; }                                     // your own height for every place, in units, never below 0
  // Lays the piece between two points of the page: its own points a and b land on A and B. For arms, rods, strings, rulers. pull = true stretches it to fit
  Piece& span(V2 a, V2 b, V2 A, V2 B, bool pull = false) { V2 d = b - a, D = B - A; pin(a.x, a.y); at(A.x, A.y); turn_ = (atan2f(D.y, D.x) - atan2f(d.y, d.x)) / DEG; if (pull) { stretch = len(D) / std::max(1e-3f, len(d)); stretchDir = atan2f(d.y, d.x) / DEG; } return *this; }
  Piece& hero() { hero_ = true; return *this; }                               // the part people must see: `film check` warns when others cover it
  Piece& rest() { still = true; return *this; }                               // never trembles
  Piece& dark(float k) { shade = k; return *this; }                           // 1 normal, .6 further back
  Piece& call(const string& n) { name = n; return *this; }
  // Position on the page of a point of this piece: to hang something else on it
  V2 spot(float x, float y) const { V q = matrix(0)({x, y, 0}); return {q.x, q.y}; }

  float stretchDir = 0;
  Mat own(float z) const { Mat m = Mat::turn(turn_); m.p = {X, Y, z}; Mat k; k.a = {scale_, 0, 0}; k.b = {0, scale_, 0}; k.c = {0, 0, scale_}; if (stretch != 1) { Mat r = Mat::turn(stretchDir), q; q.a = {stretch, 0, 0}; Mat r2 = Mat::turn(-stretchDir); k = k * (r * q * r2); } Mat t; t.p = {-pin_.x, -pin_.y, 0}; return m * k * t * joint; }
  Mat matrix(float z) const { Mat m = own(z + lift_); return parent ? parent->matrix(0) * m : m; }
};

struct Lamp {
  float from = -128, high = 44;    // direction on the page (0 right, 90 bottom, 180 left, -90 top) and height above the table in degrees. Low = long shadows, every wrinkle shows
  float soft = 1;                  // size of the lamp: .3 bare bulb, 1 desk lamp, 3 window
  float power = 1, fill = 1, warm = .5f;   // strength, light from the room, colour: 0 white .. 1 candle
  float x = -1, y = -1, pool = .6f;        // middle of the pool of light, and how dark the corners get (0..1.5)
  float far = 2700;                        // distance of the lamp
  std::function<float(float, float)> gobo; // light through a window, a hand in front of the lamp: 0..1 for a page place
};

struct Table {
  float w, h; int W, H; float now = 0, u = 0; int drawing = 0;   // now, u: smooth time for the camera. Pieces should use the t of the shot, which jumps
  std::deque<Piece> items; Lamp lamp; Sheet desk; float boil = look().boil;
  Table(int W_, int H_, float w_, float h_) : w(w_), h(h_), W(W_), H(H_) { view(w / 2, h / 2); }

  Piece& put(const Sheet& s) { items.emplace_back(); Piece& p = items.back(); p.s = s; p.pin_ = {s.W() / 2, s.H() / 2}; p.X = w / 2; p.Y = h / 2; return p; }
  Piece& put(const Sheet& s, float x, float y, float turn = 0, float size = 1) { return put(s).at(x, y).turn(turn).size(size); }
  // Cuts a piece along a line and gives back the part to the left of it (seen from the first point) as a flap that opens by deg
  Piece& flap(Piece& p, float x0, float y0, float x1, float y1, float deg) { V2 e = V2{x1 - x0, y1 - y0}; float l = std::max(1e-4f, len(e)); V2 n{e.y / l, -e.x / l}; p.half_ = true; p.hx = -n.x; p.hy = -n.y; p.hc = -(n.x * x0 + n.y * y0); Piece& f = put(p.s); f.half_ = true; f.hx = n.x; f.hy = n.y; f.hc = n.x * x0 + n.y * y0; f.pin(0, 0).at(0, 0).on(p); f.joint = Mat::hinge({x0, y0}, {x1, y1}, n, deg); f.jointed = true; return f; }

  // ---- camera: look at page point cx, cy. zoom 1 shows the whole page. tilt leans back (0 straight from above .. 45), side walks around the table, roll turns the picture
  float cx, cy, cz = 0, zoom = 1, tilt = 0, side = 0, roll = 0, lens = 26, blur = 0, fx = -1e9f, fy = 0, fz = 0;
  void view(float x, float y, float z = 1, float tilt_ = 0, float side_ = 0, float roll_ = 0) { cx = x; cy = y; zoom = z; tilt = tilt_; side = side_; roll = roll_; }
  void focus(float x, float y, float z = 0, float blur_ = 1) { fx = x; fy = y; fz = z; blur = blur_; }   // sharp here; blur .5 light .. 3 macro lens
  struct Eye { V e, f, r, v; float F, D; };
  Eye eye() const { Eye E; E.F = H * .5f / tanf(lens * .5f * DEG); E.D = (h * .5f) / tanf(lens * .5f * DEG) / std::max(.05f, zoom); V off{0, sinf(tilt * DEG), cosf(tilt * DEG)}, v{0, cosf(tilt * DEG), -sinf(tilt * DEG)}, r{1, 0, 0}; auto spin = [&](V q) { return rotZ(q, side); }; off = spin(off); v = spin(v); r = spin(r); E.e = V{cx, cy, cz} + off * E.D; E.f = off * -1; float c = cosf(roll * DEG), s = sinf(roll * DEG); E.r = r * c + v * -s; E.v = v * c + r * s; return E; }
  V2 onPage(V q) const { Eye E = eye(); V d = q - E.e; float z = std::max(1e-3f, dot(d, E.f)); return {(W * .5f + E.F * dot(d, E.r) / z) * w / W, (H * .5f + E.F * dot(d, E.v) / z) * h / H}; }   // where a point of the table is seen, in page units of the picture

  // ---- making the picture
  int samples = 8, samplesMax = 26;
  struct Seen { string text; float x0, y0, x1, y1, size; }; vector<Seen> texts, said;   // said: words laid in single letters, in page units

  struct P {  // a piece ready for rays
    const Piece* q = nullptr; const Sheet::Data* d = nullptr; Mat m, inv; bool flat = true; vector<V> g; float z0 = 0, top = 0; V lo, hi; int lv = 0; float off = 0, W = 0, H = 0; int parentIx = -1;
  };
  vector<P> ps; static constexpr int G = 30;
  static V grid(const P& p, float x, float y) { float u = clamp((x + p.off) / p.d->W) * G, v = clamp((y + p.off) / p.d->H) * G; int i = std::max(0, std::min(G - 1, (int)u)), j = std::max(0, std::min(G - 1, (int)v)); u -= i; v -= j; const V* a = &p.g[(size_t)j * (G + 1) + i]; const V* b = a + G + 1; float k0 = (1 - u) * (1 - v), k1 = u * (1 - v), k2 = (1 - u) * v, k3 = u * v; return {a[0].x * k0 + a[1].x * k1 + b[0].x * k2 + b[1].x * k3, a[0].y * k0 + a[1].y * k1 + b[0].y * k2 + b[1].y * k3, a[0].z * k0 + a[1].z * k1 + b[0].z * k2 + b[1].z * k3}; }

  bool covers(const P& p, V2 q) const { V o = p.inv({q.x, q.y, 0}), d = p.inv.dir({0, 0, 1}); if (fabsf(d.z) < 1e-3f) return false; float t = -o.z / d.z, x = o.x + d.x * t, y = o.y + d.y * t; if (p.q->half_ && x * p.q->hx + y * p.q->hy < p.q->hc) return false; int X = (int)floorf((x + p.off) / p.d->W * p.d->cw), Y = (int)floorf((y + p.off) / p.d->H * p.d->ch); return X >= 0 && Y >= 0 && X < p.d->cw && Y < p.d->ch && p.d->coarse[(size_t)Y * p.d->cw + X]; }

  void build() {
    ps.clear(); ps.reserve(items.size()); const float cell = 14, ox = -w * .4f, oy = -h * .6f; const int gw = (int)(w * 1.8f / cell), gh = (int)(h * 2.2f / cell); vector<float> high((size_t)gw * gh, 0); Eye E = eye(); const float ppu = zoom * W / w; std::map<const Piece*, int> ix;
    for (auto& q : items) if (q.s.d) {
      P p; p.q = &q; p.d = q.s.d.get(); p.off = p.d->inside; p.W = q.s.W(); p.H = q.s.H(); const int id = (int)ps.size(); ix[&q] = id; Piece k = q;
      if (!q.still && boil > 0 && !q.cam && !q.parent) { int n = (drawing + id * 5) / 3; k.X += boil * (rnd(n, id, 1) - .5f) * 1.1f; k.Y += boil * (rnd(n, id, 2) - .5f) * 1.1f; k.turn_ += boil * (rnd(n, id, 3) - .5f) * .28f; }
      if (q.cam) { float dist = E.D * .8f, s = dist * tanf(lens * .5f * DEG) / (h * .5f); Mat c; c.a = E.r * s; c.b = E.v * s; c.c = E.f * -s; c.p = E.e + E.f * dist - E.r * (s * w * .5f) - E.v * (s * h * .5f); p.m = c * k.own(k.lift_); p.z0 = 1e6f; }
      else if (q.parent) { p.parentIx = ix.count(q.parent) ? ix[q.parent] : -1; Mat pm = p.parentIx >= 0 ? ps[p.parentIx].m : q.parent->matrix(0); const bool flapOf = q.half_ && q.pin_.x == 0 && q.pin_.y == 0; p.m = pm * k.own(k.lift_ + (flapOf ? .02f : p.d->thick + .7f)); p.z0 = p.m.p.z; }
      else { p.m = k.own(0); p.inv = p.m.inverse(); float base = 0; float R = hypotf(p.d->W, p.d->H) * .5f * k.scale_ * std::max(1.f, k.stretch); V mid = p.m({p.W / 2, p.H / 2, 0}); int x0 = std::max(0, (int)((mid.x - R - ox) / cell)), x1 = std::min(gw - 1, (int)((mid.x + R - ox) / cell)), y0 = std::max(0, (int)((mid.y - R - oy) / cell)), y1 = std::min(gh - 1, (int)((mid.y + R - oy) / cell)); const bool lying = !q.jointed && q.lift_ <= 30; vector<int> under; if (!q.jointed) for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (covers(p, {ox + (x + .5f) * cell, oy + (y + .5f) * cell})) { under.push_back(y * gw + x); base = std::max(base, high[under.back()]); } if (q.jointed) { V c = p.m({p.W / 2, p.H / 2, 0}); (void)c; for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { V2 g{ox + (x + .5f) * cell, oy + (y + .5f) * cell}; Mat fl = k.own(0); Piece k2 = k; k2.joint = Mat{}; P p2 = p; p2.m = k2.own(0); p2.inv = p2.m.inverse(); (void)fl; if (covers(p2, g)) base = std::max(base, high[(size_t)y * gw + x]); } }
        p.z0 = base + k.lift_ + p.d->thick * k.scale_ * .5f + .7f; p.m = k.own(p.z0); if (lying) for (int i : under) high[i] = std::max(high[i], p.z0 + p.d->thick * k.scale_ * .5f); }
      p.inv = p.m.inverse(); float up = ppu * k.scale_; if (q.cam) up = (float)W / w * k.scale_; p.lv = (int)clamp(floorf(log2f(std::max(1e-3f, p.d->res / std::max(1e-3f, up))) + .35f), 0, (float)p.d->mip.size() - 1); ps.push_back(std::move(p));
    }
    // bending: corners that stand up, curls, waves. Where another piece lies on top, the paper is held down
    rows((int)ps.size(), [&](int i) { P& p = ps[i]; const Piece& q = *p.q; const float life = p.d->life, A = life * clamp(std::min(p.W, p.H) * .020f, .8f, 7); p.flat = A < .05f && q.curls.empty() && q.bow_ == 0 && q.waveA == 0 && !q.bend_; float hi = 0;
      if (!p.flat) { vector<float> hh((G + 1) * (G + 1)); const int sd = p.d->seed; float r[4]; for (int k = 0; k < 4; k++) r[k] = mix(.15f, 1.4f, rnd(sd, k, 77));
        for (int j = 0; j <= G; j++) for (int k = 0; k <= G; k++) { float x = -p.off + p.d->W * k / G, y = -p.off + p.d->H * j / G, U = (x / p.W - .5f) * 2, Vv = (y / p.H - .5f) * 2; float z = A * (r[0] * powf(std::max(0.f, U), 3) + r[1] * powf(std::max(0.f, -U), 3) + r[2] * powf(std::max(0.f, Vv), 3) + r[3] * powf(std::max(0.f, -Vv), 3)) + .35f * A * noise(x * .008f, y * .008f, sd);
          for (auto& c : q.curls) { float a = c.deg * DEG, sx = cosf(a), sy = sinf(a), R = .5f * (fabsf(p.W * sx) + fabsf(p.H * sy)), s = ((x - p.W / 2) * sx + (y - p.H / 2) * sy) / R * .5f + .5f; float t = std::max(0.f, (s - c.from) / (1 - c.from)); z += c.amount * t * t; } if (q.bow_ != 0) { float a = q.bowDeg * DEG, sx = cosf(a), sy = sinf(a), R = .5f * (fabsf(p.W * sx) + fabsf(p.H * sy)), s = ((x - p.W / 2) * sx + (y - p.H / 2) * sy) / R; z += q.bow_ * std::max(0.f, 1 - s * s); } if (q.waveA != 0) z += q.waveA * (1 + sinf(TAU * (x / q.waveL + q.waveP) + y * .003f)); if (q.bend_) z += q.bend_(x, y);
          if (!q.cam && !q.parent) { V wp = p.m({x, y, 0}); for (int n = i + 1; n < (int)ps.size(); n++) { const P& o = ps[n]; if (o.q->cam || o.q->parent || o.q->jointed || o.q->lift_ > 30) continue; float e = std::max(p.d->W, p.d->H) / G * .8f * q.scale_; bool cov = covers(o, {wp.x, wp.y}) || covers(o, {wp.x + e, wp.y}) || covers(o, {wp.x - e, wp.y}) || covers(o, {wp.x, wp.y + e}) || covers(o, {wp.x, wp.y - e}); if (cov) z = std::min(z, std::max(0.f, (o.z0 - p.z0 - .5f) / q.scale_)); } }
          hh[(size_t)j * (G + 1) + k] = std::max(0.f, z); hi = std::max(hi, z); }
        p.g.resize(hh.size()); auto at = [&](int k, int j) { return hh[(size_t)std::min(G, std::max(0, j)) * (G + 1) + std::min(G, std::max(0, k))]; }; for (int j = 0; j <= G; j++) for (int k = 0; k <= G; k++) p.g[(size_t)j * (G + 1) + k] = {at(k, j), (at(k + 1, j) - at(k - 1, j)) / (p.d->W / G * ((k > 0) + (k < G))), (at(k, j + 1) - at(k, j - 1)) / (p.d->H / G * ((j > 0) + (j < G)))}; }
      p.lo = {1e9f, 1e9f, 1e9f}; p.hi = {-1e9f, -1e9f, -1e9f}; for (int k = 0; k < 8; k++) { V c = p.m({k & 1 ? p.W + p.off : -p.off, k & 2 ? p.H + p.off : -p.off, k & 4 ? hi : 0.f}); p.lo = {std::min(p.lo.x, c.x), std::min(p.lo.y, c.y), std::min(p.lo.z, c.z)}; p.hi = {std::max(p.hi.x, c.x), std::max(p.hi.y, c.y), std::max(p.hi.z, c.z)}; } p.top = hi; });
    texts.clear(); for (auto& p : ps) for (auto& t : p.d->words) { float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (int k = 0; k < 4; k++) { V q = p.m({(k & 1 ? t.x1 : t.x0) - p.off, (k & 2 ? t.y1 : t.y0) - p.off, 0}); V2 s = onPage(q); x0 = std::min(x0, s.x); x1 = std::max(x1, s.x); y0 = std::min(y0, s.y); y1 = std::max(y1, s.y); } texts.push_back({t.text, x0, y0, x1, y1, t.size * p.q->scale_ * (p.q->cam ? 1 : zoom)}); }
    for (auto& t : said) { V2 a = onPage({t.x0, t.y0, 0}), b = onPage({t.x1, t.y1, 0}); texts.push_back({t.text, std::min(a.x, b.x), std::min(a.y, b.y), std::max(a.x, b.x), std::max(a.y, b.y), t.size * zoom}); }
  }

  // does the ray meet this piece? x, y: place in its picture
  static bool cast(const P& p, V o, V d, float tmin, float tmax, float& t, float& x, float& y, int lv) {
    V lo = p.inv(o), ld = p.inv.dir(d); if (fabsf(ld.z) < 1e-9f) return false; t = -lo.z / ld.z; if (!p.flat) { t = (p.top * .5f - lo.z) / ld.z; for (int k = 0; k < 6; k++) { float z = grid(p, lo.x + ld.x * t, lo.y + ld.y * t).x, n = (z - lo.z) / ld.z; if (fabsf(n - t) * fabsf(ld.z) < .02f) { t = n; break; } t = n; } } if (!(t > tmin && t < tmax)) return false; x = lo.x + ld.x * t; y = lo.y + ld.y * t; const float X = x + p.off, Y = y + p.off; if (X < 0 || Y < 0 || X >= p.d->W || Y >= p.d->H) return false; if (p.q->half_ && x * p.q->hx + y * p.q->hy < p.q->hc) return false;
    const auto& L = p.d->mip[std::min(lv, (int)p.d->mip.size() - 1)]; float u = X / p.d->W * L.w - .5f, v = Y / p.d->H * L.h - .5f; int i = (int)floorf(u), j = (int)floorf(v); u -= i; v -= j; auto A = [&](int a, int b) { return a < 0 || b < 0 || a >= L.w || b >= L.h ? 0.f : (float)L.c[((size_t)b * L.w + a) * 4 + 3]; }; return (A(i, j) * (1 - u) + A(i + 1, j) * u) * (1 - v) + (A(i, j + 1) * (1 - u) + A(i + 1, j + 1) * u) * v > 127.5f;
  }
  static V colour(const Sheet::Data& d, const Sheet::Level& L, float X, float Y, V2* n) {
    const auto& T = detail::lut(); float u = X / d.W * L.w - .5f, v = Y / d.H * L.h - .5f; int i = (int)floorf(u), j = (int)floorf(v); u -= i; v -= j; V c{0, 0, 0}; float nx = 0, ny = 0, sw = 0; for (int b = 0; b < 2; b++) for (int a = 0; a < 2; a++) { int x = std::min(L.w - 1, std::max(0, i + a)), y = std::min(L.h - 1, std::max(0, j + b)); size_t q = (size_t)y * L.w + x; float k = (a ? u : 1 - u) * (b ? v : 1 - v) * (L.c[q * 4 + 3] + 1); sw += k; c = c + V{T.lin[L.c[q * 4]], T.lin[L.c[q * 4 + 1]], T.lin[L.c[q * 4 + 2]]} * k; nx += k * L.n[q * 2]; ny += k * L.n[q * 2 + 1]; } float s = 1 / sw; if (n) *n = {nx * s / 8192, ny * s / 8192}; return c * s;
  }

  // what: 0 the picture, 1 layers, 2 height, 3 light on white paper, 4 only the shadows, 5 only the print. ids: which piece is seen at every place
  vector<unsigned char> press(int what = 0, vector<int>* ids = nullptr) {
    build(); const Eye E = eye(); const int NP = (int)ps.size(); const Sheet& dk = desk.d ? desk : defaultDesk();
    // the lamp
    float lx = lamp.x < 0 ? w / 2 : lamp.x, ly = lamp.x < 0 ? h / 2 : lamp.y; const float ca = cosf(lamp.high * DEG), sa = sinf(lamp.high * DEG); const V L0 = V{lx, ly, 0} + V{cosf(lamp.from * DEG) * ca, sinf(lamp.from * DEG) * ca, sa} * lamp.far; const float LR = 95 * lamp.soft; const V Ln = norm(V{lx, ly, 0} - L0), La = norm(cross(fabsf(Ln.z) < .9f ? V{0, 0, 1} : V{1, 0, 0}, Ln)), Lb = cross(Ln, La);
    float live = 1 + look().flicker * (.012f * (rnd(drawing, 5, 1) - .5f) + .018f * (noise(drawing * .31f, 3.f, 8) - .5f)); const V key = V{1, mix(.98f, .84f, lamp.warm), mix(.95f, .62f, lamp.warm)} * (.86f * lamp.power * live), amb = V{.80f, .88f, 1.f} * (.27f * lamp.fill);
    // which pieces can be seen in a tile, and which ones can throw a shadow on a place
    const float ap = blur * E.D * .0045f; V fp = fx > -1e8f ? V{fx, fy, fz} : V{cx, cy, 0}; const float Zf = std::max(1.f, dot(fp - E.e, E.f)); const int TL = 24, tw = (W + TL - 1) / TL, th = (H + TL - 1) / TL; vector<vector<int>> tile((size_t)tw * th); for (int i = 0; i < NP; i++) { const P& p = ps[i]; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (int k = 0; k < 8; k++) { V c = p.m({k & 1 ? p.W + p.off : -p.off, k & 2 ? p.H + p.off : -p.off, k & 4 ? p.top : 0.f}) - E.e; float z = dot(c, E.f); if (z < 1) { x0 = y0 = -1e9f; x1 = y1 = 1e9f; break; } float X = W * .5f + E.F * dot(c, E.r) / z, Y = H * .5f + E.F * dot(c, E.v) / z, m = 2 + ap * fabsf(1 / z - 1 / Zf) * E.F * 1.05f; x0 = std::min(x0, X - m); x1 = std::max(x1, X + m); y0 = std::min(y0, Y - m); y1 = std::max(y1, Y + m); } int a = std::max(0, (int)floorf(x0 / TL)), b = std::min(tw - 1, (int)floorf(x1 / TL)), c = std::max(0, (int)floorf(y0 / TL)), d = std::min(th - 1, (int)floorf(y1 / TL)); for (int y = c; y <= d; y++) for (int x = a; x <= b; x++) tile[(size_t)y * tw + x].push_back(i); }
    const float cs = 36, gx = -w * .5f, gy = -h * .7f; const int cw = (int)(w * 2 / cs), ch = (int)(h * 2.4f / cs); vector<vector<int>> shade_((size_t)cw * ch), near((size_t)cw * ch); vector<int> every; for (int i = 0; i < NP; i++) every.push_back(i); auto drop = [&](vector<vector<int>>& g, int i, float x0, float y0, float x1, float y1) { int a = (int)clamp(floorf((x0 - gx) / cs), 0, (float)cw - 1), b = (int)clamp(floorf((x1 - gx) / cs), 0, (float)cw - 1), c = (int)clamp(floorf((y0 - gy) / cs), 0, (float)ch - 1), d = (int)clamp(floorf((y1 - gy) / cs), 0, (float)ch - 1); for (int y = c; y <= d; y++) for (int x = a; x <= b; x++) g[(size_t)y * cw + x].push_back(i); };
    for (int i = 0; i < NP; i++) { const P& p = ps[i]; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, zt = std::min(p.hi.z, L0.z * .9f); for (int k = 0; k < 8; k++) { V c = p.m({k & 1 ? p.W + p.off : -p.off, k & 2 ? p.H + p.off : -p.off, k & 4 ? p.top : 0.f}); c.z = std::min(c.z, L0.z * .9f); V q = L0 + (c - L0) * (L0.z / (L0.z - c.z)); x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); y0 = std::min(y0, q.y); y1 = std::max(y1, q.y); } float m = LR * zt / (L0.z - zt) * 1.2f + 3; drop(shade_, i, x0 - m, y0 - m, x1 + m, y1 + m); float e = std::min(130.f, 3 * p.hi.z + 12); if (!p.q->cam) drop(near, i, p.lo.x - e, p.lo.y - e, p.hi.x + e, p.hi.y + e); }
    auto cellOf = [&](const vector<vector<int>>& g, float x, float y) -> const vector<int>& { int a = (int)floorf((x - gx) / cs), b = (int)floorf((y - gy) / cs); return a < 0 || b < 0 || a >= cw || b >= ch ? every : g[(size_t)b * cw + a]; };
    struct Out { V c; int id; float vis; };
    std::function<Out(V, V, V, V, const vector<int>&, const float*, float, int)> look1 = [&](V o, V d, V oc, V dc, const vector<int>& list, const float* r, float tmin, int depth) -> Out {
      int best = -1; float T = 1e9f, X = 0, Y = 0; for (int i : list) { const P& p = ps[i]; float t, x, y; if (p.q->cam ? cast(p, oc, dc, tmin, T, t, x, y, p.lv) : cast(p, o, d, tmin, T, t, x, y, p.lv)) { T = t; best = i; X = x; Y = y; } }
      V wp, n, al; float gl = .05f, sh = 1; const Sheet::Data* D; bool rear = false;
      if (best < 0) { float t = -o.z / d.z; if (!(t > 0)) return {{0, 0, 0}, -1, 1}; wp = o + d * t; D = dk.d.get(); float iw = D->W - 2 * D->inside, ih = D->H - 2 * D->inside, a = fmodf(fabsf(wp.x + 9 * iw), 2 * iw), b = fmodf(fabsf(wp.y + 9 * ih), 2 * ih); float sx = 1, sy = 1; if (a > iw) { a = 2 * iw - a; sx = -1; } if (b > ih) { b = 2 * ih - b; sy = -1; } V2 q; al = colour(*D, D->mip[std::min((size_t)(zoom < .7f), D->mip.size() - 1)], a + D->inside, b + D->inside, &q); n = norm({-q.x * sx, -q.y * sy, 1}); gl = D->gloss; }
      else { const P& p = ps[best]; D = p.d; const V dd = p.q->cam ? dc : d; wp = (p.q->cam ? oc : o) + dd * T; V2 q; al = colour(*D, D->mip[p.lv], X + p.off, Y + p.off, &q); if (!D->lit) { if (what == 0) { auto un = [](float y) { y = std::min(y, .985f); return y > .7f ? .7f - .3f * logf(1 - (y - .7f) / .3f) : y; }; return {{un(al.x), un(al.y), un(al.z)}, best, 1}; } }
        rear = p.inv.dir(dd).z > 0; V g{0, 0, 0}; if (!p.flat) g = grid(p, X, Y); V ln{-(g.y + q.x), -(g.z + q.y), 1}; if (rear) { ln = {g.y - q.x * .5f, g.z - q.y * .5f, -1}; float ghost = 1 - .16f * (1 - (al.x + al.y + al.z) / 3); al = V{detail::toLin(D->back.r), detail::toLin(D->back.g), detail::toLin(D->back.b)} * ghost; } n = norm(p.m.dir(ln)); gl = D->gloss; sh = p.q->shade; }
      if (what == 1) { float q = best < 0 ? .1f : 1; return {best < 0 ? V{.02f, .02f, .02f} : V{.08f + .8f * rnd(best, 1, 1), .08f + .8f * rnd(best, 2, 1), .08f + .8f * rnd(best, 3, 1)} * q, best, 1}; } if (what == 2) { float q = clamp(powf(std::max(0.f, wp.z) / 260, .45f)); return {{q, q, q}, best, 1}; } if (what == 5) return {al, best, 1}; if (what >= 3) al = {.8f, .8f, .8f};
      // lamp
      float rr = sqrtf(r[0]) * LR, an = r[1] * TAU; V lp = L0 + La * (cosf(an) * rr) + Lb * (sinf(an) * rr), l = lp - wp; float vis = 1, ll = len(l); V ld = l * (1 / ll); float nl = dot(n, ld); const float zk = std::min(wp.z, L0.z * .9f); V pj = L0 + (wp - L0) * (L0.z / (L0.z - zk));
      const vector<int>& sl = cellOf(shade_, pj.x, pj.y); for (int i : sl) { if (i == best) continue; const P& p = ps[i]; if (p.hi.z < wp.z - .5f) continue; float t, x, y; if (cast(p, wp, l, 1e-5f, 1, t, x, y, p.lv + 1)) { vis *= p.d->clear * .9f; if (vis < .01f) { vis = 0; break; } } }
      float lit = nl > 0 ? std::min(1.5f, nl / std::max(.25f, sa)) : 0, through = nl < 0 && best >= 0 ? .20f * std::min(1.2f, -nl / std::max(.25f, sa)) : 0; float dx = wp.x - lx, dy = wp.y - ly, R2 = (dx * dx + dy * dy) / (1050 * 1050), pool = mix(1.f, 1 / (1 + R2), clamp(lamp.pool, 0, 1.6f)); if (lamp.gobo) pool *= clamp(lamp.gobo(wp.x, wp.y));
      // the room, and light that jumps from one paper to the next
      V nt = norm(cross(fabsf(n.x) < .8f ? V{1, 0, 0} : V{0, 1, 0}, n)), nb = cross(n, nt); float r2 = sqrtf(r[2]), a2 = r[3] * TAU; V ad = nt * (cosf(a2) * r2) + nb * (sinf(a2) * r2) + n * sqrtf(std::max(0.f, 1 - r[2])); V am = amb; float hitT = 130; int hi1 = -1; float hx1 = 0, hy1 = 0; const vector<int>& nlst = cellOf(near, wp.x, wp.y); for (int i : nlst) { if (i == best) continue; const P& p = ps[i]; if (p.hi.z < wp.z && ad.z > 0) continue; if (p.lo.z > wp.z && ad.z < 0) continue; float t, x, y; if (cast(p, wp, ad, 1e-3f, hitT, t, x, y, p.lv + 1)) { hitT = t; hi1 = i; hx1 = x; hy1 = y; } } if (ad.z < 0) { float t = -wp.z / ad.z; if (t < hitT) { hitT = t; hi1 = -2; } }
      if (hi1 != -1) { float f = hitT / 130; V bc{.35f, .3f, .25f}; if (hi1 >= 0) { const P& p = ps[hi1]; bc = colour(*p.d, p.d->mip.back(), hx1 + p.off, hy1 + p.off, nullptr); } am = amb * (bc * (.55f * (1 - f)) + V{f, f, f} * .85f); }
      V ld2 = key * ((lit * vis + through * vis) * pool) + am * mix(1.f, pool, .5f); if (what == 4) { float s = lit > 0 ? vis : 0; return {{s, s, s}, best, vis}; }
      V hv = norm(ld - norm(d)); float sp = powf(std::max(0.f, dot(n, hv)), gl > .2f ? 60.f : 14.f) * gl * vis * (nl > 0) * 1.2f * pool; Out out{al * ld2 * sh + key * sp, best, vis}; (void)rear;
      if (D->clear > 0 && depth < 3) { const P& p = ps[best]; const V dd = p.q->cam ? dc : d; Out b = look1(p.q->cam ? oc : o, dd, oc, dc, list, r, T + 1e-3f, depth + 1); float k = D->clear; V tint{std::min(1.f, al.x * 1.25f), std::min(1.f, al.y * 1.25f), std::min(1.f, al.z * 1.25f)}; out.c = out.c * (1 - k) + b.c * tint * k + key * sp; } return out; };
    vector<V> acc((size_t)W * H); if (ids) ids->assign((size_t)W * H, -1); const int n0 = what == 1 || what == 2 ? 4 : samples, n1 = what == 1 || what == 2 ? 4 : samplesMax;
    rows(H, [&](int y) { for (int x = 0; x < W; x++) { const vector<int>& list = tile[(size_t)(y / TL) * tw + x / TL]; float h0[8]; for (int k = 0; k < 8; k++) h0[k] = rnd(x, y, k + 40); V sum{0, 0, 0}; int id0 = -9; bool more = blur > .01f; float v0 = 1, v1 = 0; int n = n0; for (int s = 0; s < n; s++) {
        float a1 = (s + 1) * .7548777f, a2 = (s + 1) * .5698403f, r[6]; r[0] = h0[0] + a1; r[1] = h0[1] + a2; r[2] = h0[2] + (s + 1) * .8191725f; r[3] = h0[3] + (s + 1) * .6710436f; r[4] = h0[4] + (s + 1) * .8566749f; r[5] = h0[5] + (s + 1) * .7338919f; for (float& q : r) q -= floorf(q); float jx = .5f + a1, jy = .5f + a2; jx -= floorf(jx); jy -= floorf(jy);
        V dc = E.f * E.F + E.r * (x + jx - W * .5f) + E.v * (y + jy - H * .5f); V d = norm(dc), o = E.e; dc = d; if (ap > .01f) { float rr = sqrtf(r[4]) * ap, an = r[5] * TAU; V ls = E.r * (cosf(an) * rr) + E.v * (sinf(an) * rr); V tgt = E.e + d * (Zf / dot(d, E.f)); o = E.e + ls; d = norm(tgt - o); }
        Out q = look1(o, d, E.e, dc, list, r, 1.f, 0); sum = sum + q.c; if (s == 0) { id0 = q.id; if (ids) (*ids)[(size_t)y * W + x] = q.id; } if (q.id != id0) more = true; v0 = std::min(v0, q.vis); v1 = std::max(v1, q.vis); if (s == n0 - 1 && (more || v1 - v0 > .05f)) n = std::max(n0, n1); } acc[(size_t)y * W + x] = sum * (1.f / n); } });
    vector<unsigned char> o((size_t)W * H * 3); const auto& T = detail::lut(); const float gr = what ? 0 : look().grain; rows(H, [&](int y) { for (int x = 0; x < W; x++) { V c = acc[(size_t)y * W + x]; float g = gr * (rnd(x, y, 900 + drawing) + rnd(x, y, 1900 + drawing) - 1) * .020f; auto f = [&](float v) { v = v > .7f && what == 0 ? .7f + .3f * (1 - expf(-(v - .7f) / .3f)) : v; int e = T.enc[(int)(clamp(v) * 4096)]; return (unsigned char)clamp(e + g * 255 + .5f, 0, 255); }; size_t q = ((size_t)y * W + x) * 3; o[q] = f(c.x); o[q + 1] = f(c.y); o[q + 2] = f(c.z); } }); return o;
  }
  static const Sheet& defaultDesk() { static const Sheet s = [] { Pic p = Pic::make(900, 700, [](float x, float y) { float pl = floorf(y / 233.4f), g = noise(x * .010f, y * .16f + pl * 31, 3) * .6f + noise(x * .04f, y * .7f, 4) * .4f, k = .62f + .38f * g; float gap = smooth(2.2f, .4f, fabsf(fmodf(y, 233.4f) - 1.5f)); Ink c = mix(hex("#2A1D15"), hex("#5A3F2B"), k * k); return c * (1 - .8f * gap); }, 1.2f); p.gloss = .12f; return cut(p, Cut(Edge::Knife).flat()); }(); return s; }
};
}  // namespace ht
