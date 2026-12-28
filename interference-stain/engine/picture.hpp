// picture.hpp - reads and writes png and jpg files (stb), and softens or samples a picture.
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
inline float& quality() { static float q = 1; return q; }  // drafts render with less

// soft blur of a w x h picture with one value per pixel. r in pixels. Three box passes look like a real lens blur
inline void soften(vector<float>& p, int w, int h, float r) {
  if (r < .35f) return;
  int R[3]; { float wi = sqrtf(4 * r * r + 1); int wl = (int)wi; if (wl % 2 == 0) wl--; wl = std::max(1, wl); int m = (int)lroundf((12 * r * r - 3 * wl * wl - 12 * wl - 9) / (-4.f * wl - 4)); for (int i = 0; i < 3; i++) R[i] = ((i < m ? wl : wl + 2) - 1) / 2; }
  vector<float> t(p.size()); const int B = 16;
  for (int q = 0; q < 3; q++) { const int k = R[q]; const float iv = 1.f / (2 * k + 1); if (!k) continue;
    rows(h, [&](int y) { const float* s = &p[(size_t)y * w]; float* d = &t[(size_t)y * w]; float v = s[0] * (k + 1); for (int x = 0; x < k; x++) v += s[std::min(w - 1, x)]; for (int x = 0; x < w; x++) { v += s[std::min(w - 1, x + k)] - s[std::max(0, x - k - 1)]; d[x] = v * iv; } });
    rows((w + B - 1) / B, [&](int b) { const int x0 = b * B, n = std::min(B, w - x0); float v[B]; for (int i = 0; i < n; i++) { v[i] = t[x0 + i] * (k + 1); for (int y = 0; y < k; y++) v[i] += t[(size_t)std::min(h - 1, y) * w + x0 + i]; }
      for (int y = 0; y < h; y++) { const float *a = &t[(size_t)std::min(h - 1, y + k) * w + x0], *c = &t[(size_t)std::max(0, y - k - 1) * w + x0]; float* d = &p[(size_t)y * w + x0]; for (int i = 0; i < n; i++) { v[i] += a[i] - c[i]; d[i] = v[i] * iv; } } });
  }
}
inline float sample(const vector<float>& p, int w, int h, float x, float y, int ch = 1, int c = 0) {  // x, y in pixels, smooth between them
  x -= .5f; y -= .5f; int X = (int)floorf(x), Y = (int)floorf(y); float u = x - X, v = y - Y; auto g = [&](int i, int j) { return p[((size_t)std::min(h - 1, std::max(0, j)) * w + std::min(w - 1, std::max(0, i))) * ch + c]; };
  return mix(mix(g(X, Y), g(X + 1, Y), u), mix(g(X, Y + 1), g(X + 1, Y + 1), u), v);
}
}  // namespace ht
