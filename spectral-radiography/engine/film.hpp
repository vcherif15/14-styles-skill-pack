// film.hpp - the timeline and the commands: info, still, sheet, previews, passes, check, sound, render.
#pragma once
#include "page.hpp"
#include "solid.hpp"
#if __has_include("xray.hpp")
#include "xray.hpp"
#include "things.hpp"
#include "rig.hpp"
#endif
#if __has_include("scope.hpp")
#include "scope.hpp"
#endif
#if __has_include("sound.hpp") && !defined(HT_NO_SOUND)
#include "labsound.hpp"
#define HT_SOUND 1
#endif
#include <chrono>
#include <map>
#ifdef _WIN32
#define HT_POPEN _popen
#define HT_PCLOSE _pclose
#define HT_WB "wb"
#else
#define HT_POPEN popen
#define HT_PCLOSE pclose
#define HT_WB "w"
#endif
namespace ht {

// The engine folder, and the full path of a font that comes with it: BarlowSemiCondensed-SemiBold.ttf and -Medium.ttf (labels, captions),
// Anton-Regular.ttf (loud headline), DMSerifDisplay-Regular.ttf (magazine), CourierPrime-Bold.ttf and -Regular.ttf (documents, instruments)
inline string engineFolder() { if (const char* e = getenv("HT_ENGINE")) return string(e); string f = __FILE__; size_t k = f.find_last_of("/\\"); return k == string::npos ? string(".") : f.substr(0, k); }
inline string font(const string& name) { return engineFolder() + "/fonts/" + name; }

enum class Join { Cut, Fade, Scan, Blur };  // how a shot comes in. Fade = double exposure, Scan = a bright line uncovers it, Blur = out of focus and in again

struct Film {
  using Draw = std::function<void(Page&, float t, float u)>;  // t = seconds inside the shot, u = 0..1 through the shot
  struct Shot { string name; float len; Draw draw; Join join = Join::Cut; float joinLen = 0, start = 0; };
  struct Cap { float a, b; string text; };
  string title; float w, h, fps; vector<Shot> shots; vector<Cap> caps; vector<float> preview; float safe = .045f;
  Ink background{1, 1, 1}, captionBar = hex("#12181C"), captionInk = hex("#FFFFFF"); string captionFont; bool burnCaptions = true;
#ifdef HT_SOUND
  std::function<void(Mix&)> sound;
#endif
  Film(const string& t, float W = 1920, float H = 1080, float FPS = 24) : title(t), w(W), h(H), fps(FPS) { pageSize() = {W, H}; }
  Film& shot(const string& name, float seconds, Draw d, Join j = Join::Cut, float joinSeconds = .5f) { Shot s{name, seconds, d, j, j == Join::Cut ? 0 : joinSeconds, seconds_()}; shots.push_back(s); return *this; }
  void caption(float a, float b, const string& s) { caps.push_back({a, b, s}); }
  float seconds() const { return seconds_(); }
  float start(const string& name) const { for (auto& s : shots) if (s.name == name) return s.start; fprintf(stderr, "No shot called %s\n", name.c_str()); return 0; }

  Page frame(float t, int W, bool keep = false) {
    int H = ((int)(W * h / w + .5f)) & ~1; int i = 0; while (i + 1 < (int)shots.size() && t >= shots[i + 1].start - 1e-4f) i++;
    auto draw = [&](int k) { Page P(W, H, w, h, background); P.frame = (int)(t * fps + .5f); P.keep = keep; Shot& s = shots[k]; float lt = t - s.start; s.draw(P, lt, clamp(lt / s.len)); P.noClip(); P.view(); return P; };
    Page P = draw(i); Shot& s = shots[i]; float lt = t - s.start;
    if (i > 0 && s.joinLen > 0 && lt < s.joinLen) { Page Q = draw(i - 1); join(s.join, clamp(lt / s.joinLen), Q, P); }
    if (burnCaptions && !captionFont.empty()) for (auto& c : caps) if (t >= c.a && t < c.b) { static std::map<string, std::unique_ptr<Font>> fonts; auto& f = fonts[captionFont]; if (!f) f.reset(new Font(captionFont)); const bool tall = h > w * 1.2f; TextStyle st; st.size = tall ? w * .054f : h * .040f; st.align = Align::Center; st.maxWidth = w * (tall ? .80f : .72f); st.leading = 1.18f; Text T = layout(*f, c.text, w / 2, 0, st); float y = h * (tall ? .76f : 1 - safe) - st.size * .55f - T.y1;  // tall: clear of the buttons that apps draw over the bottom
      float p = st.size * .46f; P.fill(shape::round(T.x0 - p * 1.4f, y + T.y0 - p, T.width() + p * 2.8f, T.height() + p * 2, p * .35f), captionBar, .92f); P.text(*f, c.text, w / 2, y, st, captionInk); }
    return P;
  }

  // ---------------------------------------------------------------- commands
  int run(int argc, char** argv) {
    vector<string> a(argv + 1, argv + argc); std::map<string, string> o; vector<string> pos; for (size_t i = 0; i < a.size(); i++) { if (a[i].rfind("--", 0) == 0) { bool val = i + 1 < a.size() && a[i + 1].rfind("--", 0) != 0 && a[i] != "--draft" && a[i] != "--silent"; o[a[i].substr(2)] = val ? a[i + 1] : "1"; if (val) i++; } else pos.push_back(a[i]); }
    auto num = [&](const char* k, float d) { auto i = o.find(k); return i == o.end() ? d : (float)atof(i->second.c_str()); }; string cmd = pos.empty() ? "info" : pos[0]; const int full = (int)w; int W = ((int)(num("width", (float)full) * num("scale", 1))) & ~1; if (o.count("draft")) quality() = .5f;
    if (shots.empty()) { printf("This film has no shots yet.\n"); return 1; }
    if (cmd == "info") { printf("%s  %.0fx%.0f  %.0f fps  %.2f s\n", title.c_str(), w, h, fps, seconds()); for (size_t i = 0; i < shots.size(); i++) printf("%2d  %6.2f - %6.2f  %s\n", (int)i + 1, shots[i].start, shots[i].start + shots[i].len, shots[i].name.c_str()); printf("commands: still <time> out.png | sheet out.png | previews folder | passes <time> out.png | check | sound out.wav | render out.mp4   options: --draft --scale .5 --from s --to s\n"); return 0; }
    if (cmd == "still" && pos.size() > 2) { auto t0 = now(); savePng(pos[2], frame((float)atof(pos[1].c_str()), W)); printf("%s  %.2f s\n", pos[2].c_str(), now() - t0); return 0; }
    if (cmd == "previews" && pos.size() > 1) { vector<float> p = preview; if (p.size() < 3) p = {seconds() * .12f, seconds() * .5f, seconds() * .9f}; const char* n[3] = {"1_start", "2_middle", "3_end"}; for (int i = 0; i < 3; i++) { string f = pos[1] + "/preview_" + n[i] + ".png"; savePng(f, frame(p[i], W)); printf("%s  at %.2f s\n", f.c_str(), p[i]); } return 0; }
    if (cmd == "sheet" && pos.size() > 1) return sheet(pos[1], std::max(1, (int)num("per", 3)));
    if (cmd == "passes" && pos.size() > 2) return passesOf((float)atof(pos[1].c_str()), pos[2]);
    if (cmd == "check") return check();
#ifdef HT_SOUND
    if (cmd == "sound" && pos.size() > 1) return makeSound(pos[1]) ? 0 : 1;
#endif
    if (cmd == "render" && pos.size() > 1) return renderFilm(pos[1], W, num("from", 0), num("to", seconds()), (int)num("crf", 17), !o.count("silent"));
    fprintf(stderr, "Unknown command. Run without arguments for help.\n"); return 1;
  }

 private:
  float seconds_() const { return shots.empty() ? 0 : shots.back().start + shots.back().len; }
  static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  static void savePng(const string& f, const Page& p) { auto b = p.bytes(); if (!stbi_write_png(f.c_str(), p.W, p.H, 3, b.data(), p.W * 3)) fprintf(stderr, "Cannot write %s (does the folder exist?)\n", f.c_str()); }
  static void lens(vector<float>& C, int W, int H, float r) { if (r < .4f) return; vector<float> c((size_t)W * H); for (int k = 0; k < 3; k++) { for (size_t i = 0; i < c.size(); i++) c[i] = C[i * 3 + k]; soften(c, W, H, r); for (size_t i = 0; i < c.size(); i++) C[i * 3 + k] = c[i]; } }
  void join(Join j, float u, Page& Q, Page& P) const {
    const int W = P.W, H = P.H; const float e = easeInOut(u); if (j == Join::Blur) { float r = W / w * 46; if (u < .5f) lens(Q.C, W, H, r * easeInOut(u * 2)); lens(P.C, W, H, r * easeInOut(2 - u * 2)); }
    rows(H, [&](int y) { for (int x = 0; x < W; x++) { float a = e; if (j == Join::Blur) a = smooth(.36f, .64f, u); float X = (x + .5f) * w / W, line = 0; if (j == Join::Scan) { float at = mix(-20, w + 20, e); a = smooth(at + 3, at - 3, X); line = expf(-(X - at) * (X - at) / 60.f) + .35f * (X < at ? expf((X - at) / 60.f) : 0); } size_t q = ((size_t)y * W + x) * 3; for (int k = 0; k < 3; k++) { float c = j == Join::Fade ? mix(Q.C[q + k], P.C[q + k], a) : mix(Q.C[q + k], P.C[q + k], a); P.C[q + k] = clamp(mix(c, k == 0 ? .55f : 1.f, .8f * line * (u > 0 && u < 1))); } } });
  }
#ifdef HT_SOUND
  bool makeSound(const string& wav) { if (!sound) { printf("This film has no sound yet.\n"); return false; } Mix m(seconds()); sound(m); return m.save(wav); }
#endif
  int renderFilm(const string& out, int W, float from, float to, int crf, bool withSound) {
    int H = ((int)(W * h / w + .5f)) & ~1, f0 = (int)(from * fps + .5f), f1 = (int)(std::min(to, seconds()) * fps + .5f); string wav;
#ifdef HT_SOUND
    if (withSound && sound) { wav = out + ".wav"; if (!makeSound(wav)) wav.clear(); }
#else
    (void)withSound;
#endif
    char cmd[4096]; string au = wav.empty() ? "" : " -ss " + std::to_string(f0 / fps) + " -i \"" + wav + "\" -af loudnorm=I=-14:TP=-1.5:LRA=11 -ar 48000 -c:a aac -b:a 256k -shortest";
    snprintf(cmd, sizeof cmd, "ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s %dx%d -r %g -i -%s -map 0:v%s -c:v libx264 -preset medium -crf %d -pix_fmt yuv420p -movflags +faststart -colorspace bt709 -color_primaries bt709 -color_trc bt709 -vf scale=out_color_matrix=bt709:out_range=tv \"%s\"", W, H, fps, au.c_str(), wav.empty() ? "" : " -map 1:a", crf, out.c_str());
    FILE* p = HT_POPEN(cmd, HT_WB); if (!p) { fprintf(stderr, "Cannot start ffmpeg.\n"); return 1; } double t0 = now(), last = t0; bool ok = true;
    for (int f = f0; f < f1 && ok; f++) { auto b = frame(f / fps, W).bytes(); ok = fwrite(b.data(), 1, b.size(), p) == b.size(); double t = now(); if (t - last > 5 || f == f1 - 1) { last = t; int d = f - f0 + 1; printf("picture %d of %d, about %.0f s left\n", d, f1 - f0, (t - t0) / d * (f1 - f - 1)); fflush(stdout); } }
    int r = HT_PCLOSE(p); if (!wav.empty()) remove(wav.c_str()); if (!ok || r) { fprintf(stderr, "ffmpeg stopped early. Is it installed?\n"); return 1; }
    if (!caps.empty()) { string s = out.substr(0, out.find_last_of('.')) + ".srt"; if (FILE* F = fopen(s.c_str(), "wb")) { auto T = [](float x) { char b[32]; int ms = (int)(x * 1000 + .5f); snprintf(b, 32, "%02d:%02d:%02d,%03d", ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000); return string(b); }; int n = 1; float o = f0 / fps, e = f1 / fps; for (auto& c : caps) if (c.b > o && c.a < e) fprintf(F, "%d\n%s --> %s\n%s\n\n", n++, T(std::max(0.f, c.a - o)).c_str(), T(std::min(e, c.b) - o).c_str(), c.text.c_str()); fclose(F); } }
    printf("%s  %.1f s of film in %.0f s\n", out.c_str(), (f1 - f0) / fps, now() - t0); return 0;
  }
  struct Board { int W, H; vector<unsigned char> b; Board(int w, int h) : W(w), H(h), b((size_t)w * h * 3, 235) {} void put(const vector<unsigned char>& p, int w, int h, int X, int Y) { for (int y = 0; y < h && Y + y < H; y++) memcpy(&b[((size_t)(Y + y) * W + X) * 3], &p[(size_t)y * w * 3], (size_t)w * 3); } };
  int sheet(const string& out, int per) {
    const int W = 480, H = ((int)(W * h / w + .5f)) & ~1, g = 10, cols = per; Board B(cols * (W + g) + g, (int)shots.size() * (H + g) + g);
    for (size_t i = 0; i < shots.size(); i++) for (int k = 0; k < per; k++) { float u = per == 1 ? .5f : mix(.04f, .97f, (float)k / (per - 1)); B.put(frame(shots[i].start + shots[i].len * u, W).bytes(), W, H, g + k * (W + g), g + (int)i * (H + g)); }
    stbi_write_png(out.c_str(), B.W, B.H, 3, B.b.data(), B.W * 3); printf("%s  one row per shot, %d pictures each\n", out.c_str(), per); return 0;
  }
  // the steps of the work, side by side, and the finished picture last
  int passesOf(float t, const string& out) {
    const int W = 800, H = ((int)(W * h / w + .5f)) & ~1, g = 12; Page P = frame(t, W, true); int n = (int)P.passes.size() + 1, cols = std::min(3, n), rowsN = (n + cols - 1) / cols; Board B(cols * (W + g) + g, rowsN * (H + g) + g); string names;
    for (int i = 0; i < n; i++) { const int X = g + (i % cols) * (W + g), Y = g + (i / cols) * (H + g); if (i == n - 1) { B.put(P.bytes(), W, H, X, Y); names += "picture"; continue; } const Pass& q = P.passes[i]; names += q.name + ", "; vector<unsigned char> b((size_t)W * H * 3, 250);
      rows(H, [&](int y) { for (int x = 0; x < W; x++) { float X1 = ((x + .5f) * w / W - q.x) / q.pw * q.w, Y1 = ((y + .5f) * h / H - q.y) / q.ph * q.h; if (X1 < 0 || Y1 < 0 || X1 >= q.w || Y1 >= q.h) continue; for (int k = 0; k < 3; k++) b[((size_t)y * W + x) * 3 + k] = (unsigned char)(clamp(sample(q.v, q.w, q.h, X1, Y1, q.ch, q.ch == 3 ? k : 0)) * 255 + .5f); } }); B.put(b, W, H, X, Y); }
    stbi_write_png(out.c_str(), B.W, B.H, 3, B.b.data(), B.W * 3); printf("%s  from left to right: %s\n", out.c_str(), names.c_str()); for (auto& s : P.notes) printf("  %s\n", s.c_str()); return 0;
  }
  // looks through the film and reports what a careful editor would mark
  int check() {
    const float q0 = quality(); quality() = .6f; const int W = 640; const float step = .25f; int bad = 0; auto say = [&](float t, const string& s) { printf("  %6.2f s  %s\n", t, s.c_str()); bad++; }; std::map<string, std::pair<float, float>> seenText; std::map<string, bool> once; auto first = [&](const string& k) { bool f = !once[k]; once[k] = true; return f; };
    printf("Checking %s, %.1f s\n", title.c_str(), seconds()); for (float t = 0; t < seconds(); t += step) { Page P = frame(t, W, true); int si = 0; while (si + 1 < (int)shots.size() && t >= shots[si + 1].start) si++; string sn = shots[si].name; float lt = t - shots[si].start; const float mx = w * safe - 1, my = h * safe - 1; char b[256];
      for (auto& s : P.notes) if (first(sn + s.substr(0, 24))) say(t, "[" + sn + "] " + s);
      for (size_t i = 0; i < P.texts.size(); i++) { auto& q = P.texts[i]; string key = sn + "|" + q.text; if (seenText.count(key)) seenText[key].second = t + step; else seenText[key] = {t, t + step}; if (q.safe && (q.x0 < mx || q.y0 < my || q.x1 > w - mx || q.y1 > h - my) && first("m" + key)) { snprintf(b, 256, "[%s] text \"%.40s\" is too close to the edge or cut off", sn.c_str(), q.text.c_str()); say(t, b); } if (q.size < std::min(w, h) * .024f && first("s" + key)) { snprintf(b, 256, "[%s] text \"%.40s\" is too small for a phone (%.0f, use %.0f or more)", sn.c_str(), q.text.c_str(), q.size, std::min(w, h) * .026f); say(t, b); }
        for (size_t j = i + 1; j < P.texts.size(); j++) { auto& r = P.texts[j]; if (r.text == q.text) continue; float ox = std::min(q.x1, r.x1) - std::max(q.x0, r.x0), oy = std::min(q.y1, r.y1) - std::max(q.y0, r.y0); if (ox > 4 && oy > 4 && first("o" + key + r.text)) { snprintf(b, 256, "[%s] \"%.30s\" and \"%.30s\" overlap", sn.c_str(), q.text.c_str(), r.text.c_str()); say(t, b); } } }
      double m = 0, m2 = 0; size_t n = P.C.size() / 3; for (size_t i = 0; i < n; i++) { double L = .3 * P.C[i * 3] + .6 * P.C[i * 3 + 1] + .1 * P.C[i * 3 + 2]; m += L; m2 += L * L; } m /= n; double sd = sqrt(std::max(0., m2 / n - m * m)); bool edge = t < .4f || t > seconds() - .5f || lt < .5f; if (sd < .025 && !edge && first("e" + sn)) { snprintf(b, 256, "[%s] the picture is almost empty", sn.c_str()); say(t, b); } }
    for (auto& q : seenText) { string s = q.first.substr(q.first.find('|') + 1); int words = 1; for (char c : s) words += c == ' '; float need = .7f + words * .28f, on = q.second.second - q.second.first; if (on + step < need) { char b[256]; snprintf(b, 256, "text \"%.40s\" is on screen for about %.1f s, people need %.1f s", s.c_str(), on, need); say(q.second.first, b); } }
    for (size_t i = 1; i < caps.size(); i++) if (caps[i].a < caps[i - 1].b - .01f) say(caps[i].a, "two captions are on screen at the same time");
    // flicker: a frame that jumps away and comes back. standing still: nothing changes for a whole shot
    for (auto& s : shots) { double most = 0; for (float u : {.3f, .7f}) { float t = s.start + s.len * u; Page A = frame(t, W), B = frame(t + 1 / fps, W), C = frame(t + 2 / fps, W), D = frame(std::min(t + .5f, s.start + s.len - .02f), W); double d1 = 0, d2 = 0, d3 = 0; for (size_t i = 0; i < A.C.size(); i++) { d1 += fabsf(A.C[i] - B.C[i]); d2 += fabsf(A.C[i] - C.C[i]); d3 += fabsf(A.C[i] - D.C[i]); } d1 /= A.C.size(); d2 /= A.C.size(); most = std::max(most, d3 / A.C.size()); if (d1 > .014 && d2 < d1 * .6) say(t, "[" + s.name + "] the picture flickers from frame to frame"); } if (most < .0025) say(s.start, "[" + s.name + "] nothing moves in this shot"); }
    quality() = q0; if (bad) printf("%d things to look at. Not every note is a mistake, but look at each one.\n", bad); else printf("Nothing to fix.\n"); return 0;
  }
};
}  // namespace ht
