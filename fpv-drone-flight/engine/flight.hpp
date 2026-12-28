// flight.hpp - one flight from the first picture to the last: a line of points with speeds, flown like a small racing drone.
// It leans into turns, looks ahead, dips when it speeds up. `film map`, `film check` and `--grey` read it.
#pragma once
#include "scene.hpp"
namespace ht {

struct Flight {
  struct Key { V p; float speed; }; struct Gate { V p, d; string name; }; struct Gaze { V p; float a, b, amount; };
  vector<Key> keys; vector<Gate> gates; vector<Gaze> gazes;
  float ahead = .60f;      // looks this many seconds ahead along the way
  float lean = .8f;        // 1 = as physics wants it, 1.3 = racing, .5 = calm
  float maxBank = 40;      // degrees
  float mm = 17, fstop = 0; // wide lens, everything sharp
  float shake = .20f;      // small tremble of motors and wind, grows with speed
  float maxLook = 40;      // never looks steeper up or down than this

  // ---- draw the line. speed in metres per second at this point, 0 = as before. 4 creeping, 8 calm, 14 fast, 22 very fast
  Flight& to(V p, float speed = 0) { keys.push_back({p, speed > 0 ? speed : keys.empty() ? 8 : keys.back().speed}); built = false; return *this; }
  // straight through the middle of an opening. dir = where it flies, straight = metres before and after it
  Flight& through(V centre, V dir, float speed = 0, float straight = 2.2f, const string& name = "opening") { dir = norm(dir); to(centre - dir * straight, speed); to(centre, speed); to(centre + dir * straight, speed); gates.push_back({centre, dir, name}); return *this; }
  // looks at a point instead of ahead, between two seconds. amount 0..1. For the reveal
  Flight& gaze(V p, float from, float until, float amount = .8f) { gazes.push_back({p, from, until, amount}); built = false; return *this; }
  Flight& fit(float sec) { ensure(); const float k = seconds() / sec; for (auto& q : keys) q.speed *= k; built = false; return *this; }   // same line, other length in time

  // ---- ask it
  float seconds() const { ensure(); return (P.size() - 1) / RATE; }
  float length() const { ensure(); return way.total; }
  V point(float t) const { ensure(); return pick(P, t); }
  V dir(float t) const { ensure(); return norm(pick(D, t)); }
  float speed(float t) const { t = clamp(t, .02f, std::max(.02f, seconds() - .02f)); return len(point(t + .02f) - point(t - .02f)) / .04f; }
  float bank(float t) const { ensure(); const float x = clamp(t * RATE, 0, (float)B.size() - 1); const size_t i = std::min(B.size() - 2, (size_t)x); return mix(B[i], B[i + 1], x - i); }   // degrees, + = leans to the right
  // by metres along the line instead of seconds: for building a world around it
  V along(float metres) const { ensure(); return way.point(metres / std::max(1e-6f, way.total)); }
  V heading(float metres) const { ensure(); return norm(way.point((metres + .6f) / way.total) - way.point((metres - .6f) / way.total)); }
  V side(float metres) const { V h = heading(metres); h.y = 0; return norm(cross(h, V{0, 1, 0})); }     // points to the right of the flight, level
  float metresAt(float t) const { ensure(); const float x = clamp(t * RATE, 0, (float)S.size() - 1); const size_t i = std::min(S.size() - 2, (size_t)x); return mix(S[i], S[i + 1], x - i); }
  float secondsAt(float metres) const { ensure(); return (std::lower_bound(S.begin(), S.end(), metres) - S.begin()) / RATE; }
  // how far is a point from the line? flat = seen from above. Keep things out of the way with it: if (fl.near(p) < 1.5f) continue;
  float near(V p, bool flat = false, float* metres = nullptr) const { ensure(); float best = 1e18f; size_t at = 0; const size_t st = 1; for (size_t i = 0; i < way.p.size(); i += st) { V e = way.p[i] - p; if (flat) e.y = 0; const float d = dot(e, e); if (d < best) { best = d; at = i; } } if (metres) *metres = way.at[at]; return sqrtf(best); }
  V lo() const { ensure(); V a{1e9f, 1e9f, 1e9f}; for (V p : way.p) a = vmin(a, p); return a; }
  V hi() const { ensure(); V a{-1e9f, -1e9f, -1e9f}; for (V p : way.p) a = vmax(a, p); return a; }

  Cam cam(float t) const {
    ensure(); V z = dir(t); for (auto& g : gazes) { const float k = g.amount * smooth(g.a, g.a + 1.2f, t) * smooth(g.b, g.b - 1.0f, t); if (k > 0) z = norm(mix(z, norm(g.p - point(t)), k)); }
    const float v = speed(t), q = shake * clamp(v / 14, .15f, 1.4f); V x = norm(cross(z, V{0, 1, 0})), y = cross(x, z); auto n = [&](float f, float k) { return vnoise({t * f, k, 1.7f}, 611); }; z = norm(z + x * (.0042f * q * (n(5.3f, 1) + .5f * n(11, 2))) + y * (.0050f * q * (n(6.1f, 3) + .5f * n(12, 4))));
    Cam c = Cam::look(point(t) + (x * n(1.1f, 5) + y * n(1.3f, 6)) * (.030f * shake), {}, mm, fstop); c.target = c.pos + z * 12; c.roll = -bank(t) + .5f * q * n(3.1f, 7);   // roll + would lift the right side: out of the turn
    c.focus = 25; return c;
  }

  static constexpr float RATE = 120;
 private:
  mutable bool built = false; mutable Path way; mutable vector<V> P, D; mutable vector<float> B, S;
  static V pick(const vector<V>& a, float t) { const float x = clamp(t * RATE, 0, (float)a.size() - 1); const size_t i = std::min(a.size() - 2, (size_t)x); return mix(a[i], a[i + 1], x - i); }
  template <class T> static void soft(vector<T>& a, float sec) { const int n = (int)a.size(), r = std::max(1, (int)(sec * RATE)); vector<T> b(n); for (int pass = 0; pass < 3; pass++) { for (int i = 0; i < n; i++) { T s{}; for (int k = -r; k <= r; k += std::max(1, r / 12)) s = s + a[std::min(n - 1, std::max(0, i + k))]; b[i] = s * (1.f / (2 * (r / std::max(1, r / 12)) + 1)); } a.swap(b); } }
  void ensure() const {
    if (built) return; built = true; if (keys.size() < 2) { fprintf(stderr, "A flight needs at least two points: Flight().to({0, 1, 0}, 6).to({0, 2, -30})\n"); exit(2); } vector<V> q; vector<float> sp; for (auto& k : keys) { if (!q.empty() && len(k.p - q.back()) < .05f) { sp.back() = k.speed; continue; } q.push_back(k.p); sp.push_back(std::max(.3f, k.speed)); }
    way = Path(q); const int n = (int)q.size(); vector<float> sk(n); for (int i = 0; i < n; i++) sk[i] = way.at[std::min(way.at.size() - 1, (size_t)i * 40)]; auto speedAt = [&](float s) { int i = 0; while (i + 2 < n && s >= sk[i + 1]) i++; return mix(sp[i], sp[i + 1], smooth(0, 1, (s - sk[i]) / std::max(1e-5f, sk[i + 1] - sk[i]))); };
    vector<float> v; S.clear(); for (float s = 0; s < way.total && S.size() < 600 * (size_t)RATE;) { S.push_back(s); s += speedAt(s) / RATE; } S.push_back(way.total); while (S.size() < 4) S.push_back(way.total); P.resize(S.size()); for (size_t i = 0; i < S.size(); i++) P[i] = way.point(S[i] / way.total);
    // a little inertia: no corner is flown harder than a drone could. The ends stay where they are
    { vector<V> Q = P; soft(Q, .07f); const int m = (int)P.size(); for (int i = 0; i < m; i++) P[i] = mix(P[i], Q[i], smooth(0, .3f * RATE, (float)std::min(i, m - 1 - i))); }
    const int m = (int)P.size(); D.resize(m); B.resize(m); for (int i = 0; i < m; i++) { const int a = std::min(m - 1, i + (int)(ahead * RATE)); V d = P[a] - P[i]; const float miss = (float)(i + (int)(ahead * RATE) - a) / (ahead * RATE); V e = P[m - 1] - P[std::max(0, m - 1 - (int)(ahead * RATE))]; d = d + e * miss; D[i] = norm(d); } soft(D, .09f); for (auto& d : D) { d = norm(d); const float top = sinf(maxLook * DEG); if (fabsf(d.y) > top) { const float h = hypotf(d.x, d.z), k = sqrtf(1 - top * top) / std::max(1e-6f, h); d = {d.x * k, d.y > 0 ? top : -top, d.z * k}; } }
    const int w = (int)(.10f * RATE), early = (int)(.10f * RATE); for (int i = 0; i < m; i++) { const int c = std::min(m - 1 - w, std::max(w, i + early)); if (c - w < 0 || c + w >= m) { B[i] = 0; continue; } V a = (P[c] - P[c - w]) * (RATE / w), b = (P[c + w] - P[c]) * (RATE / w); V acc = (b - a) * (RATE / w), h = norm(a + b); h.y = 0; h = norm(h); const float right = dot(acc, cross(h, V{0, 1, 0})); B[i] = clamp(atanf(right / 9.81f) / DEG * lean, -maxBank, maxBank); } soft(B, .13f);
  }
};
}  // namespace ht
