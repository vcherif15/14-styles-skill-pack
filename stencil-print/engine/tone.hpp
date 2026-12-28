// tone.hpp - a grey picture: photos and formulas, before the knife turns them into clean shapes. 0 = light, 1 = dark.
#pragma once
#include "cards.hpp"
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
  vector<float> k;  // darkness 0..1
  vector<float> a;  // 1 = there is something here, 0 = empty
  float X = 0, Y = 0, PW = pageSize().x, PH = pageSize().y;  // where it lies on the page, in page units

  Tone() {}
  Tone(int W, int H, float dark = 0, float there = 1) : w(W), h(H), k((size_t)W * H, dark), a((size_t)W * H, there) {}
  Tone& at(float x, float y, float pw, float ph) { X = x; Y = y; PW = pw; PH = ph; return *this; }
  // From a formula: fn(x, y) in page units gives the darkness
  static Tone make(std::function<float(float, float)> fn, float x = 0, float y = 0, float pw = pageSize().x, float ph = pageSize().y, int res = 640) { Tone t(res, std::max(2, (int)(res * ph / pw))); t.at(x, y, pw, ph); rows(t.h, [&](int j) { for (int i = 0; i < t.w; i++) t.k[(size_t)j * t.w + i] = clamp(fn(x + (i + .5f) * pw / t.w, y + (j + .5f) * ph / t.h)); }); return t; }
  // A photo or drawing (jpg, png). A see-through png keeps its cut-out shape
  static Tone photo(const string& path, float gamma = 1) {
    int W, H, n; unsigned char* d = stbi_load(path.c_str(), &W, &H, &n, 4); if (!d) { fprintf(stderr, "Picture not found or not readable: %s\n", path.c_str()); exit(2); }
    int f = 1; while (W / f > 1600) f++; Tone t(W / f, H / f);
    rows(t.h, [&](int y) { for (int x = 0; x < t.w; x++) { float L = 0, A = 0; for (int j = 0; j < f; j++) for (int i = 0; i < f; i++) { const unsigned char* p = d + ((size_t)(y * f + j) * W + x * f + i) * 4; float al = p[3] / 255.f; L += al * (p[0] * .299f + p[1] * .587f + p[2] * .114f) / 255.f; A += al; } size_t q = (size_t)y * t.w + x; t.a[q] = A / (f * f); t.k[q] = 1 - powf(A > 0 ? L / A : 1, gamma); } });
    stbi_image_free(d); t.PW = (float)t.w; t.PH = (float)t.h; return t;
  }
  // Fit into a box and keep the proportions. cover: fill the box and crop, otherwise show everything
  Tone& fit(float x, float y, float bw, float bh, bool cover = true) { float r = (float)w / h, b = bw / bh; bool wide = cover ? r > b : r < b; PH = wide ? bh : bw / r; PW = PH * r; X = x + (bw - PW) / 2; Y = y + (bh - PH) / 2; return *this; }
  Tone& levels(float lo, float hi, float curve = 1) { for (auto& x : k) x = powf(clamp((x - lo) / std::max(1e-4f, hi - lo)), curve); return *this; }
  // Finds lo and hi by itself. For stills and photos only: on a moving picture the brightness would jump
  Tone& autoLevels(float dropLight = .03f, float dropDark = .03f, float curve = 1) { vector<float> q; for (size_t i = 0; i < k.size(); i += 7) if (a[i] > .5f) q.push_back(k[i]); if (q.size() < 9) return *this; std::sort(q.begin(), q.end()); return levels(q[(size_t)(dropLight * q.size())], q[(size_t)((1 - dropDark) * (q.size() - 1))], curve); }
  Tone& blur(int r) { if (r > 0) box(k, r); return *this; }
  // THE KNIFE: everything darker than level becomes one clean opening. calm = how much small detail disappears, in page units
  Shape cut(float level = .5f, float calm = 4, Cut c = {}) const { Field f(X, Y, PW, PH, std::max(1.5f, PW / w)); f.fill([&](float x, float y) { float lx = (x - X) * w / PW, ly = (y - Y) * h / PH; if (lx < 0 || ly < 0 || lx >= w || ly >= h) return 0.f; return look(k, lx, ly) * smooth(.3f, .7f, look(a, lx, ly)); }); f.blur(calm); return trace(f, c, level); }
  Shape outline(Cut c = {}) const { Field f(X, Y, PW, PH, std::max(1.5f, PW / w)); f.fill([&](float x, float y) { return look(a, (x - X) * w / PW, (y - Y) * h / PH); }); return trace(f, c); }
  std::function<float(float, float)> dark() const { const Tone* t = this; return [t](float x, float y) { float lx = (x - t->X) * t->w / t->PW, ly = (y - t->Y) * t->h / t->PH; return lx < 0 || ly < 0 || lx >= t->w || ly >= t->h ? 0.f : t->look(t->k, lx, ly) * t->look(t->a, lx, ly); }; }  // for bars(). The Tone must stay alive
  float look(const vector<float>& p, float x, float y) const { x -= .5f; y -= .5f; int X1 = (int)floorf(x), Y1 = (int)floorf(y); float u = x - X1, v = y - Y1; auto g = [&](int i, int j) { return p[(size_t)std::min(h - 1, std::max(0, j)) * w + std::min(w - 1, std::max(0, i))]; }; return mix(mix(g(X1, Y1), g(X1 + 1, Y1), u), mix(g(X1, Y1 + 1), g(X1 + 1, Y1 + 1), u), v); }
  void box(vector<float>& p, int r) const {
    vector<float> t(p.size()); for (int pass = 0; pass < 2; pass++) {
      rows(h, [&](int y) { float sum = 0; const float* q = &p[(size_t)y * w]; auto g = [&](int x) { return q[std::min(w - 1, std::max(0, x))]; }; for (int x = -r; x <= r; x++) sum += g(x); for (int x = 0; x < w; x++) { t[(size_t)y * w + x] = sum / (2 * r + 1); sum += g(x + r + 1) - g(x - r); } });
      rows(w, [&](int x) { float sum = 0; auto g = [&](int y) { return t[(size_t)std::min(h - 1, std::max(0, y)) * w + x]; }; for (int y = -r; y <= r; y++) sum += g(y); for (int y = 0; y < h; y++) { p[(size_t)y * w + x] = sum / (2 * r + 1); sum += g(y + r + 1) - g(y - r); } });
    }
  }
};
inline float sample(const vector<float>& p, int w, int h, float x, float y) {  // x, y in pixels of the tone
  x -= .5f; y -= .5f; int X = (int)floorf(x), Y = (int)floorf(y); float u = x - X, v = y - Y; auto g = [&](int i, int j) { return p[(size_t)std::min(h - 1, std::max(0, j)) * w + std::min(w - 1, std::max(0, i))]; };
  return mix(mix(g(X, Y), g(X + 1, Y), u), mix(g(X, Y + 1), g(X + 1, Y + 1), u), v);
}
}  // namespace ht
