// inks.hpp - real Risograph inks, what they give where they overlap, and the solver that splits colours into inks.
#pragma once
#include "screen.hpp"
#include <array>
namespace ht {

struct Ink { float r = 0, g = 0, b = 0; };
inline Ink hex(const char* s) { if (*s == '#') s++; unsigned v = (unsigned)strtoul(s, nullptr, 16); return {(float)(v >> 16 & 255), (float)(v >> 8 & 255), (float)(v & 255)}; }
inline string hexOf(Ink c) { char b[16]; snprintf(b, 16, "#%02X%02X%02X", (int)clamp(c.r + .5f, 0, 255), (int)clamp(c.g + .5f, 0, 255), (int)clamp(c.b + .5f, 0, 255)); return b; }

// The drums that print shops really have. Screen colours after the list by Matt DesLauriers and stencil.wiki
struct RisoInk { const char* name; const char* hex; };
inline const vector<RisoInk>& risoInks() {
  static const vector<RisoInk> L = {{"Black", "#000000"}, {"Blue", "#0078BF"}, {"Medium Blue", "#3255A4"}, {"Federal Blue", "#3D5588"}, {"Teal", "#00838A"}, {"Aqua", "#5EC8E5"}, {"Mint", "#82D8D5"}, {"Green", "#00A95C"}, {"Kelly Green", "#67B346"}, {"Hunter Green", "#407060"},
    {"Yellow", "#FFE800"}, {"Sunflower", "#FFB511"}, {"Orange", "#FF6C2F"}, {"Red", "#FF665E"}, {"Bright Red", "#F15060"}, {"Crimson", "#E45D50"}, {"Brick", "#A75154"}, {"Brown", "#925F52"}, {"Burgundy", "#914E72"}, {"Purple", "#765BA7"}, {"Violet", "#9D7AD2"}, {"Midnight", "#435060"},
    {"Fluorescent Pink", "#FF48B0"}, {"Fluorescent Orange", "#FF7477"}, {"Fluorescent Red", "#FF4C65"}, {"Fluorescent Yellow", "#FFE916"}, {"Fluorescent Green", "#44D62C"}, {"Bubble Gum", "#F984CA"}, {"Metallic Gold", "#AC936E"}, {"Light Gray", "#88898A"}};
  return L;
}

constexpr int DRUMS = 4;  // the page can hold four plates. Two or three make the better print
struct Drum {
  string name; Ink ink; Screen screen;
  float slipX = 0, slipY = 0, turn = 0;  // how far this drum sits off, in page units and degrees. The first drum is the reference
  float wear = 1;                        // uneven ink, 0..2. Big solid areas look best at 1, small type at .5
};
inline Drum riso(const string& name, Screen s = {}) { for (auto& q : risoInks()) if (name == q.name) { Drum d; d.name = name; d.ink = hex(q.hex); d.screen = s; return d; } string all; for (auto& q : risoInks()) all += string(all.empty() ? "" : ", ") + q.name; fprintf(stderr, "No ink called \"%s\". There are: %s\n", name.c_str(), all.c_str()); exit(2); }
inline Drum drum(const string& name, const char* color, Screen s = {}) { Drum d; d.name = name; d.ink = hex(color); d.screen = s; return d; }

// ---------- a recipe: how much of every ink, 0..1. ink(PINK) + ink(BLUE, .3f)
struct Inks { float a[DRUMS] = {}; float operator[](int i) const { return a[i]; } float& operator[](int i) { return a[i]; } float sum() const { return a[0] + a[1] + a[2] + a[3]; } };
inline Inks ink(int drum, float amount = 1) { Inks m; m.a[drum] = amount; return m; }
inline Inks blankPaper() { return {}; }
inline Inks operator+(Inks a, const Inks& b) { for (int i = 0; i < DRUMS; i++) a.a[i] = std::min(1.f, a.a[i] + b.a[i]); return a; }
inline Inks operator*(Inks a, float s) { for (float& x : a.a) x = clamp(x * s); return a; }
inline Inks mix(const Inks& a, const Inks& b, float t) { Inks m; for (int i = 0; i < DRUMS; i++) m.a[i] = mix(a.a[i], b.a[i], t); return m; }

struct Look {
  Ink paper = hex("#F7F1E1"); vector<Drum> drums;
  float grain = 1;        // paper tooth, pinholes in solid areas, 0..2
  float tracks = 1;       // marks of the rollers, 0..2
  float jitter = 1;       // the slip changes a little with every drawing, 0..2
  float boil = 1;         // 1: every drawing has its own grain, as if it was printed again. 0: the grain stands still
  int dark() const { int k = 0; float best = 1e9f; for (size_t i = 0; i < drums.size(); i++) { const Ink& c = drums[i].ink; float L = .3f * c.r + .59f * c.g + .11f * c.b; if (L < best) { best = L; k = (int)i; } } return k; }  // the drum for type and shadows
};
// What the eye sees: every ink takes light away from the paper and from the inks below it
inline Ink printed(const Look& L, const Inks& m) { Ink c = L.paper; for (size_t i = 0; i < L.drums.size(); i++) { const Ink& k = L.drums[i].ink; float a = m.a[i]; c.r *= 1 - a * (1 - k.r / 255); c.g *= 1 - a * (1 - k.g / 255); c.b *= 1 - a * (1 - k.b / 255); } return c; }

// ---------- colour as the eye judges it (OKLab): x light, y green to red, z blue to yellow
inline V eye(Ink c) { auto l = [](float s) { s = clamp(s / 255); return s <= .04045f ? s / 12.92f : powf((s + .055f) / 1.055f, 2.4f); }; float r = l(c.r), g = l(c.g), b = l(c.b); float L = cbrtf(.4122214708f * r + .5363325363f * g + .0514459929f * b), M = cbrtf(.2119034982f * r + .6806995451f * g + .1073969566f * b), S = cbrtf(.0883024619f * r + .2817188376f * g + .6299787005f * b); return {.2104542553f * L + .7936177850f * M - .0040720468f * S, 1.9779984951f * L - 2.4285922050f * M + .4505937099f * S, .0259040371f * L + .7827717662f * M - .8086757660f * S}; }

// ---------- the separation solver: which amounts of these inks look most like a wanted colour?
class Separation {
 public:
  Look look; int light; float sat = 1.15f;  // light: the drum that carries light and shadow. sat: 1.3 for tired photos
  explicit Separation(const Look& L, int lightDrum = -1) : look(L), light(lightDrum < 0 ? L.dark() : lightDrum) {
    n = (int)L.drums.size(); int st = n <= 1 ? 40 : n == 2 ? 20 : n == 3 ? 12 : 8, total = 1; for (int i = 0; i < n; i++) total *= st + 1;
    for (int k = 0; k < total; k++) { Inks m; int q = k; for (int i = 0; i < n; i++) { m.a[i] = (float)(q % (st + 1)) / st; q /= st + 1; } cand.push_back({eye(printed(L, m)), m}); } step = 1.f / st;
    white = eye(L.paper); dark = 1; for (auto& c : cand) dark = std::min(dark, c.lab.x);
  }
  // Best recipe for a colour as it should look on the paper. miss tells how far off it is: under .05 good, over .15 these inks cannot do it
  Inks solve(Ink wanted, float* miss = nullptr) const { return search(eye(wanted), miss); }
  Inks solve(const char* wanted, float* miss = nullptr) const { return solve(hex(wanted), miss); }
  // A material for the light: its colour in the light, and the same with more of the light drum in the shadow. shade 0..1
  void paint(Ink wanted, float shade, Inks& lit, Inks& dk) const { lit = solve(wanted); dk = lit; V w = eye(printed(look, lit)); float goal = mix(dark, w.x, 1 - shade); float a = lit.a[light]; for (int k = 0; k < 24 && a < 1 && eye(printed(look, dk)).x > goal; k++) { a = std::min(1.f, a + .05f); dk.a[light] = a; } }
  // For photos: white becomes blank paper, black the darkest overprint. Goes through a table, so it is fast
  Inks fromPhoto(float r, float g, float b) const { if (table.empty()) build(); float x = clamp(r) * (T - 1), y = clamp(g) * (T - 1), z = clamp(b) * (T - 1); int X = std::min(T - 2, (int)x), Y = std::min(T - 2, (int)y), Z = std::min(T - 2, (int)z); x -= X; y -= Y; z -= Z; Inks m; for (int k = 0; k < 8; k++) { float w = ((k & 1) ? x : 1 - x) * ((k & 2) ? y : 1 - y) * ((k & 4) ? z : 1 - z); const Inks& q = table[((size_t)(Z + (k >> 2 & 1)) * T + Y + (k >> 1 & 1)) * T + X + (k & 1)]; for (int i = 0; i < n; i++) m.a[i] += w * q.a[i]; } return m; }
  V photoGoal(float r, float g, float b) const { V o = eye({r * 255, g * 255, b * 255}); return {mix(dark, white.x, clamp(o.x)), o.y * sat + white.y * o.x, o.z * sat + white.z * o.x}; }
  // Keep the colour drums as they are and find the amount of the light drum that gives the right brightness
  float lightFor(Inks m, float L) const { float a = 0, b = 1; for (int k = 0; k < 7; k++) { float c = (a + b) / 2; m.a[light] = c; if (eye(printed(look, m)).x > L) a = c; else b = c; } return (a + b) / 2; }
  void prepare() const { if (table.empty()) build(); }
 private:
  struct C { V lab; Inks m; }; vector<C> cand; int n = 0; float step = .1f, dark = 0; V white; static constexpr int T = 25; mutable vector<Inks> table;
  float cost(V lab, V want, const Inks& m) const { V d = lab - want; float s = 0; for (int i = 0; i < n; i++) s += m.a[i] * m.a[i]; return 1.2f * d.x * d.x + 1.1f * (d.y * d.y + d.z * d.z) + .0012f * s; }  // a little less ink wins when two recipes look alike
  Inks search(V want, float* miss) const {
    float best = 1e9f; Inks m; for (auto& c : cand) { float e = cost(c.lab, want, c.m); if (e < best) { best = e; m = c.m; } }
    for (float s = step / 2; s > .008f; s /= 2) { bool better = true; while (better) { better = false; for (int i = 0; i < n; i++) for (int k = -1; k <= 1; k += 2) { Inks q = m; q.a[i] = clamp(q.a[i] + k * s); float e = cost(eye(printed(look, q)), want, q); if (e < best - 1e-7f) { best = e; m = q; better = true; } } } }
    for (int i = 0; i < n; i++) if (m.a[i] < .02f) m.a[i] = 0; if (miss) *miss = len(eye(printed(look, m)) - want); return m;
  }
  void build() const { vector<Inks> t((size_t)T * T * T); rows(T, [&](int z) { for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) t[((size_t)z * T + y) * T + x] = search(photoGoal((float)x / (T - 1), (float)y / (T - 1), (float)z / (T - 1)), nullptr); });
    vector<Inks> s = t; rows(T, [&](int z) { for (int y = 0; y < T; y++) for (int x = 0; x < T; x++) { Inks m; float w = 0; for (int k = -1; k <= 1; k++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { int X = x + i, Y = y + j, Z = z + k; if (X < 0 || Y < 0 || Z < 0 || X >= T || Y >= T || Z >= T) continue; float g = (i ? .5f : 1) * (j ? .5f : 1) * (k ? .5f : 1); w += g; const Inks& q = t[((size_t)Z * T + Y) * T + X]; for (int d = 0; d < n; d++) m.a[d] += g * q.a[d]; } for (int d = 0; d < n; d++) m.a[d] /= w; s[((size_t)z * T + y) * T + x] = m; } }); s[s.size() - 1] = Inks{}; table = s; }  // a soft table: no jumps between neighbouring colours
};
}  // namespace ht
