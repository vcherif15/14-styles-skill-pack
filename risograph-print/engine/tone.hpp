// tone.hpp - the masters: one grey picture per drum, before they become grain (0 = blank paper, 1 = solid ink).
#pragma once
#include "inks.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STB_IMAGE_WRITE_STATIC
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
#include "third_party/stb_image.h"
#include "third_party/stb_image_write.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
namespace ht {

// Colour picture in the computer, before it is split into inks
struct Photo {
  int w = 0, h = 0; vector<float> r, g, b, a;  // 0..1
  static Photo load(const string& path) {
    int W, H, n; unsigned char* d = stbi_load(path.c_str(), &W, &H, &n, 4); if (!d) { fprintf(stderr, "Picture not found or not readable: %s\n", path.c_str()); exit(2); }
    int f = 1; while (W / f > 2400) f++; Photo t; t.w = W / f; t.h = H / f; size_t N = (size_t)t.w * t.h; t.r.resize(N); t.g.resize(N); t.b.resize(N); t.a.resize(N);
    rows(t.h, [&](int y) { for (int x = 0; x < t.w; x++) { float c[3] = {0, 0, 0}, A = 0; for (int j = 0; j < f; j++) for (int i = 0; i < f; i++) { const unsigned char* p = d + ((size_t)(y * f + j) * W + x * f + i) * 4; float al = p[3] / 255.f; A += al; for (int k = 0; k < 3; k++) c[k] += al * p[k] / 255.f; } size_t q = (size_t)y * t.w + x; t.a[q] = A / (f * f); float m = A > 0 ? 1 / A : 1; t.r[q] = A > 0 ? c[0] * m : 1; t.g[q] = A > 0 ? c[1] * m : 1; t.b[q] = A > 0 ? c[2] * m : 1; } });
    stbi_image_free(d); return t;
  }
  // Uses the whole range from white to black. For stills and photos only: on a moving picture the brightness would jump
  Photo& autoLevels(float dropDark = .02f, float dropLight = .02f, float gamma = 1) { vector<float> q; for (size_t i = 0; i < r.size(); i += 7) if (a[i] > .5f) q.push_back(.3f * r[i] + .59f * g[i] + .11f * b[i]); if (q.size() < 9) return *this; std::sort(q.begin(), q.end()); float lo = q[(size_t)(dropDark * q.size())], hi = q[(size_t)((1 - dropLight) * (q.size() - 1))], m = 1 / std::max(.05f, hi - lo); for (auto* p : {&r, &g, &b}) for (auto& x : *p) x = powf(clamp((x - lo) * m), gamma); return *this; }
};

struct Tone {
  int w = 0, h = 0;
  vector<float> c[DRUMS];  // one master per drum, 0..1. Empty = this drum prints nothing here
  vector<float> a;         // 1 = there is something here, 0 = empty, the page shows
  vector<float> z, l;      // distance from the camera and light, for lines, shadows and passes
  vector<float> e; int lineDrum = -1;  // outline 0..1 and the drum that prints it
  float X = 0, Y = 0, PW = pageSize().x, PH = pageSize().y, turn = 0;  // where it lies on the page, in page units; turn in degrees

  Tone() {}
  Tone(int W, int H, float there = 1) : w(W), h(H), a((size_t)W * H, there) {}
  vector<float>& on(int drum) { if (c[drum].empty()) c[drum].assign((size_t)w * h, 0); return c[drum]; }
  Tone& at(float x, float y, float pw, float ph) { X = x; Y = y; PW = pw; PH = ph; return *this; }

  // From a formula: fn(x, y) in page units gives the recipe
  static Tone make(std::function<Inks(float, float)> fn, float x = 0, float y = 0, float pw = pageSize().x, float ph = pageSize().y, int res = 640) {
    Tone t(res, std::max(2, (int)(res * ph / pw))); t.at(x, y, pw, ph); for (int d = 0; d < DRUMS; d++) t.on(d);
    rows(t.h, [&](int j) { for (int i = 0; i < t.w; i++) { Inks m = fn(x + (i + .5f) * pw / t.w, y + (j + .5f) * ph / t.h); for (int d = 0; d < DRUMS; d++) t.c[d][(size_t)j * t.w + i] = clamp(m.a[d]); } }); return t.tidy();
  }
  // A photo in one ink. gamma > 1 prints lighter middle greys
  static Tone photo(const Photo& p, int drum, float gamma = 1.5f) { Tone t(p.w, p.h); t.a = p.a; auto& k = t.on(drum); for (size_t i = 0; i < k.size(); i++) k[i] = 1 - powf(.3f * p.r[i] + .59f * p.g[i] + .11f * p.b[i], gamma); t.PW = (float)t.w; t.PH = (float)t.h; return t; }
  // A photo in all inks. The light drum keeps every detail, the colour drums only get soft areas (soft, in picture pixels),
  // because a small slip between two detailed plates looks like a mistake and between a detailed and a soft one like a print
  static Tone separate(const Photo& p, const Separation& S, int soft = 6) {
    S.prepare(); Tone t(p.w, p.h); t.a = p.a; const int n = (int)S.look.drums.size(); for (int d = 0; d < n; d++) t.on(d); vector<float> R = p.r, G = p.g, B = p.b; t.box(R, soft); t.box(G, soft); t.box(B, soft);
    rows(t.h, [&](int y) { for (int x = 0; x < t.w; x++) { size_t q = (size_t)y * t.w + x; Inks m = S.fromPhoto(R[q], G[q], B[q]); float L = S.photoGoal(p.r[q], p.g[q], p.b[q]).x; m.a[S.light] = S.lightFor(m, L); if (m.a[S.light] < .03f) m.a[S.light] = 0; for (int d = 0; d < n; d++) t.c[d][q] = m.a[d]; } });
    t.PW = (float)t.w; t.PH = (float)t.h; return t.tidy();
  }
  // Fit into a box and keep the proportions. cover: fill the box and crop, otherwise show everything
  Tone& fit(float x, float y, float bw, float bh, bool cover = true) { float r = (float)w / h, b = bw / bh; bool wide = cover ? r > b : r < b; PH = wide ? bh : bw / r; PW = PH * r; X = x + (bw - PW) / 2; Y = y + (bh - PH) / 2; return *this; }

  // lo and hi are amounts that become blank paper and solid ink. curve > 1 = lighter middle
  Tone& levels(int drum, float lo, float hi, float curve = 1) { for (auto& x : on(drum)) x = powf(clamp((x - lo) / std::max(1e-4f, hi - lo)), curve); return *this; }
  // Flat steps instead of soft tones, like cut film: 2 = blank and solid, 3 = blank, half, solid
  Tone& steps(int drum, int n, float soft = .06f) { for (auto& x : on(drum)) { float v = clamp(x) * (n - 1), f = floorf(v); x = (f + smooth(.5f - soft * n, .5f + soft * n, v - f)) / (n - 1); } return *this; }
  Tone& blur(int drum, int r) { if (r > 0) box(on(drum), r); return *this; }
  // Stronger edges, so small shapes survive the grain. r in tone pixels
  Tone& sharpen(int drum, float amount = .6f, int r = 6) { auto& k = on(drum); vector<float> b = k; box(b, r); for (size_t i = 0; i < k.size(); i++) k[i] = clamp(k[i] + amount * (k[i] - b[i])); return *this; }
  // Print the same picture with another drum
  Tone& swap(int from, int to) { std::swap(c[from], c[to]); return *this; }
  Tone& tidy() { for (auto& p : c) { bool any = false; for (float x : p) if (x > .004f) { any = true; break; } if (!any) p.clear(); } return *this; }

  void box(vector<float>& p, int r) const {
    vector<float> t(p.size()); for (int pass = 0; pass < 2; pass++) {
      rows(h, [&](int y) { float sum = 0; const float* q = &p[(size_t)y * w]; auto g = [&](int x) { return q[std::min(w - 1, std::max(0, x))]; }; for (int x = -r; x <= r; x++) sum += g(x); for (int x = 0; x < w; x++) { t[(size_t)y * w + x] = sum / (2 * r + 1); sum += g(x + r + 1) - g(x - r); } });
      rows(w, [&](int x) { float sum = 0; auto g = [&](int y) { return t[(size_t)std::min(h - 1, std::max(0, y)) * w + x]; }; for (int y = -r; y <= r; y++) sum += g(y); for (int y = 0; y < h; y++) { p[(size_t)y * w + x] = sum / (2 * r + 1); sum += g(y + r + 1) - g(y - r); } });
    }
  }
  // Fill empty places next to the subject with its ink, so no light fringe shows after printing
  void spread(int n = 3) {
    vector<float> have = a; for (auto& x : have) x = x > .5f; vector<int> on; for (int d = 0; d < DRUMS; d++) if (!c[d].empty()) on.push_back(d);
    for (int it = 0; it < n; it++) { vector<float> h2 = have; vector<vector<float>> c2; for (int d : on) c2.push_back(c[d]);
      rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; if (have[q] > .5f) continue; float s[DRUMS] = {}, m = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int X1 = x + i, Y1 = y + j; if (X1 < 0 || Y1 < 0 || X1 >= w || Y1 >= h) continue; size_t p = (size_t)Y1 * w + X1; if (have[p] > .5f) { for (size_t k = 0; k < on.size(); k++) s[k] += c[on[k]][p]; m++; } } if (m > 0) { for (size_t k = 0; k < on.size(); k++) c2[k][q] = s[k] / m; h2[q] = 1; } } });
      for (size_t k = 0; k < on.size(); k++) c[on[k]].swap(c2[k]); have.swap(h2); }
  }
};
inline float sample(const vector<float>& p, int w, int h, float x, float y) {  // x, y in pixels of the tone
  x -= .5f; y -= .5f; int X = (int)floorf(x), Y = (int)floorf(y); float u = x - X, v = y - Y; auto g = [&](int i, int j) { return p[(size_t)std::min(h - 1, std::max(0, j)) * w + std::min(w - 1, std::max(0, i))]; };
  return mix(mix(g(X, Y), g(X + 1, Y), u), mix(g(X, Y + 1), g(X + 1, Y + 1), u), v);
}
}  // namespace ht
