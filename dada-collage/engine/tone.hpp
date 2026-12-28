// tone.hpp - a grey picture before printing: how much ink every place needs (0 = blank paper, 1 = solid black).
#pragma once
#include "core.hpp"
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

struct Tone {
  int w = 0, h = 0;
  vector<float> k;  // key ink (black) 0..1
  vector<float> s;  // spot ink (the one colour) 0..1
  vector<float> a;  // 1 = there is something here, 0 = empty, the page shows
  vector<float> z;  // distance from the camera, for lines and passes
  vector<float> e;  // outline 0..1
  vector<float> u, v;  // own dot grid, fixed to the surface (only when own = true)
  bool own = false;
  float X = 0, Y = 0, PW = pageSize().x, PH = pageSize().y, turn = 0;  // where it lies on the page, in page units; turn in degrees

  Tone() {}
  Tone(int W, int H, float ink = 0, float there = 1) : w(W), h(H), k((size_t)W * H, ink), s((size_t)W * H, 0), a((size_t)W * H, there) {}
  Tone& at(float x, float y, float pw, float ph) { X = x; Y = y; PW = pw; PH = ph; return *this; }
  float ink(int x, int y) const { return k[(size_t)std::min(h - 1, std::max(0, y)) * w + std::min(w - 1, std::max(0, x))]; }

  // A tone from a formula: fn(x, y) in page units gives the ink
  static Tone make(std::function<float(float, float)> fn, float x = 0, float y = 0, float pw = pageSize().x, float ph = pageSize().y, int res = 640) {
    Tone t(res, std::max(2, (int)(res * ph / pw))); t.at(x, y, pw, ph); rows(t.h, [&](int j) { for (int i = 0; i < t.w; i++) t.k[(size_t)j * t.w + i] = clamp(fn(x + (i + .5f) * pw / t.w, y + (j + .5f) * ph / t.h)); }); return t;
  }
  // A photo or drawing (jpg, png). A see-through png keeps its cut-out shape. gamma > 1 prints lighter middle greys
  static Tone photo(const string& path, float gamma = 1.5f) {
    int W, H, n; unsigned char* d = stbi_load(path.c_str(), &W, &H, &n, 4); if (!d) { fprintf(stderr, "Picture not found or not readable: %s\n", path.c_str()); exit(2); }
    int f = 1; while (W / f > 2400) f++; Tone t(W / f, H / f);
    rows(t.h, [&](int y) { for (int x = 0; x < t.w; x++) { float L = 0, A = 0; for (int j = 0; j < f; j++) for (int i = 0; i < f; i++) { const unsigned char* p = d + ((size_t)(y * f + j) * W + x * f + i) * 4; float al = p[3] / 255.f; L += al * (p[0] * .299f + p[1] * .587f + p[2] * .114f) / 255.f; A += al; } size_t q = (size_t)y * t.w + x; t.a[q] = A / (f * f); t.k[q] = 1 - powf(A > 0 ? L / A : 1, gamma); } });
    stbi_image_free(d); t.PW = (float)t.w; t.PH = (float)t.h; return t;
  }
  // Fit into a box and keep the proportions. cover: fill the box and crop, otherwise show everything
  Tone& fit(float x, float y, float bw, float bh, bool cover = true) { float r = (float)w / h, b = bw / bh; bool wide = cover ? r > b : r < b; PH = wide ? bh : bw / r; PW = PH * r; X = x + (bw - PW) / 2; Y = y + (bh - PH) / 2; return *this; }

  // lo and hi are ink amounts that become blank paper and solid ink. curve > 1 = lighter middle
  Tone& levels(float lo, float hi, float curve = 1) { for (auto& x : k) x = powf(clamp((x - lo) / std::max(1e-4f, hi - lo)), curve); return *this; }
  // Finds lo and hi by itself. For stills and photos only: on a moving picture the brightness would jump
  Tone& autoLevels(float dropLight = .03f, float dropDark = .03f, float curve = 1) { vector<float> q; for (size_t i = 0; i < k.size(); i += 7) if (a[i] > .5f) q.push_back(k[i]); if (q.size() < 9) return *this; std::sort(q.begin(), q.end()); return levels(q[(size_t)(dropLight * q.size())], q[(size_t)((1 - dropDark) * (q.size() - 1))], curve); }
  // For light dots on dark paper: lit parts get the ink, floor shadows vanish into the page
  Tone& night() { for (size_t i = 0; i < k.size(); i++) { if (!z.empty() && z[i] > 9e7f && z[i] < 9e8f) a[i] = 0; k[i] = 1 - k[i]; } return *this; }
  Tone& blur(int r) { if (r > 0) box(k, r); return *this; }
  // Stronger edges, so small shapes survive big dots. r in tone pixels
  Tone& sharpen(float amount = .6f, int r = 6) { vector<float> b = k; box(b, r); for (size_t i = 0; i < k.size(); i++) k[i] = clamp(k[i] + amount * (k[i] - b[i])); return *this; }
  Tone& spotWhere(std::function<bool(float, float, float)> fn) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; if (fn(X + (x + .5f) * PW / w, Y + (y + .5f) * PH / h, k[q])) s[q] = 1; } return *this; }

  void box(vector<float>& p, int r) const {
    vector<float> t(p.size()); for (int pass = 0; pass < 2; pass++) {
      rows(h, [&](int y) { float sum = 0; const float* q = &p[(size_t)y * w]; auto g = [&](int x) { return q[std::min(w - 1, std::max(0, x))]; }; for (int x = -r; x <= r; x++) sum += g(x); for (int x = 0; x < w; x++) { t[(size_t)y * w + x] = sum / (2 * r + 1); sum += g(x + r + 1) - g(x - r); } });
      rows(w, [&](int x) { float sum = 0; auto g = [&](int y) { return t[(size_t)std::min(h - 1, std::max(0, y)) * w + x]; }; for (int y = -r; y <= r; y++) sum += g(y); for (int y = 0; y < h; y++) { p[(size_t)y * w + x] = sum / (2 * r + 1); sum += g(y + r + 1) - g(y - r); } });
    }
  }
  // Fill empty places next to the subject with its ink, so no light fringe shows after printing
  void spread(int n = 3) {
    for (int it = 0; it < n; it++) { vector<float> k2 = k, s2 = s, a2 = have; if (have.empty()) { have = a; for (auto& x : have) x = x > .5f; a2 = have; }
      rows(h, [&](int y) { for (int x = 0; x < w; x++) { size_t q = (size_t)y * w + x; if (have[q] > .5f) continue; float K = 0, S = 0, n1 = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int X1 = x + i, Y1 = y + j; if (X1 < 0 || Y1 < 0 || X1 >= w || Y1 >= h) continue; size_t p = (size_t)Y1 * w + X1; if (have[p] > .5f) { K += k[p]; S += s[p]; n1++; } } if (n1 > 0) { k2[q] = K / n1; s2[q] = S / n1; a2[q] = 1; } } }); k = k2; s = s2; have = a2; }
    have.clear();
  }
 private:
  vector<float> have;
};
inline float sample(const vector<float>& p, int w, int h, float x, float y) {  // x, y in pixels of the tone
  x -= .5f; y -= .5f; int X = (int)floorf(x), Y = (int)floorf(y); float u = x - X, v = y - Y; auto g = [&](int i, int j) { return p[(size_t)std::min(h - 1, std::max(0, j)) * w + std::min(w - 1, std::max(0, i))]; };
  return mix(mix(g(X, Y), g(X + 1, Y), u), mix(g(X, Y + 1), g(X + 1, Y + 1), u), v);
}
}  // namespace ht
