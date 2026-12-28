// film.hpp - the timeline and the commands: info, inks, still, sheet, previews, passes, check, sound, render.
#pragma once
#include "page.hpp"
#include "solid.hpp"
#include "parts.hpp"
#if __has_include("sound.hpp") && !defined(HT_NO_SOUND)
#include "sound.hpp"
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

// Full path of a font that comes with the engine: Anton-Regular.ttf (loud headline), DMSerifDisplay-Regular.ttf (magazine),
// BarlowSemiCondensed-SemiBold.ttf and -Medium.ttf (labels, captions), CourierPrime-Bold.ttf and -Regular.ttf (documents, quotes)
inline string font(const string& name) { if (const char* e = getenv("HT_ENGINE")) return string(e) + "/fonts/" + name; string f = __FILE__; size_t k = f.find_last_of("/\\"); return (k == string::npos ? string(".") : f.substr(0, k)) + "/fonts/" + name; }

// How a shot comes in. Cut is the default. Drums: the plates change one after the other, so for a moment two pictures share the inks.
// Sweep: the new sheet rolls over the old one. Grain: the new picture comes up through the grain
enum class Join { Cut, Drums, Sweep, Grain };

struct Film {
  using Draw = std::function<void(Page&, float t, float u)>;  // t = seconds inside the shot, u = 0..1 through the shot
  struct Shot { string name; float len; Draw draw; Join join = Join::Cut; float joinLen = 0, start = 0; };
  struct Cap { float a, b; string text; };
  string title; float w, h, fps; Look look; vector<Shot> shots; vector<Cap> caps; vector<float> preview; string captionFont; bool burnCaptions = true; float safe = .045f;
  float drawings = 12;   // drawings per second. 12 = "on twos", the printed look. 0 = a new drawing for every frame, 8 = rough
#ifdef HT_SOUND
  std::function<void(Mix&)> sound;
#endif
  Film(const string& t, float W = 1920, float H = 1080, float FPS = 24) : title(t), w(W), h(H), fps(FPS) { pageSize() = {W, H}; }
  Film& shot(const string& name, float seconds, Draw d, Join j = Join::Cut, float joinSeconds = .5f) { Shot s{name, seconds, d, j, j == Join::Cut ? 0 : joinSeconds, seconds_()}; shots.push_back(s); return *this; }
  void caption(float a, float b, const string& s) { caps.push_back({a, b, s}); }
  float seconds() const { return seconds_(); }
  float start(const string& name) const { for (auto& s : shots) if (s.name == name) return s.start; fprintf(stderr, "No shot called %s\n", name.c_str()); return 0; }

  // t snapped to the last drawing. Every shot starts with a fresh drawing
  float onDrawing(float t, int* number = nullptr, int* shotNo = nullptr) const { int i = 0; while (i + 1 < (int)shots.size() && t >= shots[i + 1].start - 1e-4f) i++; float s = shots.empty() ? 0 : shots[i].start, d = drawings > 0 ? drawings : fps; int k = (int)floorf((t - s) * d + 1e-3f); if (number) *number = k + 1000 * i; if (shotNo) *shotNo = i; return s + k / d; }
  Page frame(float t, int W, bool keepSeen = false) {
    int H = ((int)(W * h / w + .5f)) & ~1, i = 0, no = 0; t = onDrawing(t, &no, &i);
    auto draw = [&](int k) { Page P(W, H, w, h, look, no); P.keepSeen = keepSeen; Shot& s = shots[k]; float lt = t - s.start; s.draw(P, lt, clamp(lt / s.len)); P.noClip(); P.view(); P.roll(); return P; };
    Page P = draw(i); Shot& s = shots[i]; float lt = t - s.start;
    if (i > 0 && s.joinLen > 0 && lt < s.joinLen) { Page Q = draw(i - 1); const float u = lt / s.joinLen; const int n = P.n;
      rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t q = (size_t)y * W + x; float X = (x + .5f) * w / W, Y = (y + .5f) * h / H; for (int d = 0; d < n; d++) { float a; if (s.join == Join::Drums) { float e = clamp(u * n - d), f = mix(-60.f, w + 60, easeInOut(e)); a = smooth(f + 9, f - 9, X); } else if (s.join == Join::Sweep) { float f = mix(-60.f, w + 60, easeInOut(u)); a = smooth(f + 9, f - 9, X); } else a = dotAt(Dot::Grain, X / 5, Y / 5, clamp(u), w / W / 5); P.D[d][q] = mix(Q.D[d][q], P.D[d][q], a); } } }); }
    if (burnCaptions && !captionFont.empty()) for (auto& c : caps) if (t >= c.a - .02f && t < c.b) { static std::map<string, std::unique_ptr<Font>> fonts; auto& f = fonts[captionFont]; if (!f) f.reset(new Font(captionFont)); const bool tall = h > w * 1.2f; TextStyle st; st.size = tall ? w * .054f : h * .040f; st.align = Align::Center; st.maxWidth = w * (tall ? .80f : .72f); st.leading = 1.18f; Text T = layout(*f, c.text, w / 2, 0, st); float y = h * (tall ? .76f : 1 - safe) - st.size * .55f - T.y1;  // tall: clear of the buttons that apps draw over the bottom
      float p = st.size * .42f; P.look.drums[look.dark()].wear *= .5f; P.fill(shape::rect(T.x0 - p * 1.4f, y + T.y0 - p, T.width() + p * 2.8f, T.height() + p * 2), P.dark()); P.text(*f, c.text, w / 2, y, st, blankPaper()); }
    return P;
  }

  // ---------------------------------------------------------------- commands
  int run(int argc, char** argv) {
    vector<string> a(argv + 1, argv + argc); std::map<string, string> o; vector<string> pos; for (size_t i = 0; i < a.size(); i++) { if (a[i].rfind("--", 0) == 0) { bool val = i + 1 < a.size() && a[i + 1].rfind("--", 0) != 0 && a[i] != "--draft" && a[i] != "--silent"; o[a[i].substr(2)] = val ? a[i + 1] : "1"; if (val) i++; } else pos.push_back(a[i]); }
    auto num = [&](const char* k, float d) { auto i = o.find(k); return i == o.end() ? d : (float)atof(i->second.c_str()); }; string cmd = pos.empty() ? "info" : pos[0]; const int full = (int)w; int W = ((int)(num("width", (float)full) * num("scale", 1))) & ~1; if (o.count("draft")) quality() = .6f; else if (W < full * .7f) quality() = .72f;
    if (cmd == "info") { printf("%s  %.0fx%.0f  %.0f fps  %.2f s\n", title.c_str(), w, h, fps, seconds()); for (size_t i = 0; i < shots.size(); i++) printf("%2d  %6.2f - %6.2f  %s\n", (int)i + 1, shots[i].start, shots[i].start + shots[i].len, shots[i].name.c_str()); printf("commands: inks out.png | still <time> out.png | sheet out.png | previews folder | passes <time> out.png | check | sound out.wav | render out.mp4   options: --draft --scale .5 --from s --to s\n"); return 0; }
    if (cmd == "inks" && pos.size() > 1) return inkChart(pos[1]);
    if (cmd == "still" && pos.size() > 2) { auto t0 = now(); savePng(pos[2], frame((float)atof(pos[1].c_str()), W)); printf("%s  %.2f s\n", pos[2].c_str(), now() - t0); return 0; }
    if (cmd == "previews" && pos.size() > 1) { vector<float> p = preview; if (p.size() < 3) p = {seconds() * .12f, seconds() * .5f, seconds() * .9f}; const char* n[3] = {"1_start", "2_middle", "3_end"}; for (int i = 0; i < 3; i++) { string f = pos[1] + "/preview_" + n[i] + ".png"; savePng(f, frame(p[i], W)); printf("%s  at %.2f s\n", f.c_str(), p[i]); } return 0; }
    if (cmd == "sheet" && pos.size() > 1) return sheet(pos[1], (int)num("per", 3));
    if (cmd == "passes" && pos.size() > 2) return passes((float)atof(pos[1].c_str()), pos[2]);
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
  static void savePng(const string& f, const Page& p) { auto b = p.press(); if (!stbi_write_png(f.c_str(), p.W, p.H, 3, b.data(), p.W * 3)) fprintf(stderr, "Cannot write %s (does the folder exist?)\n", f.c_str()); }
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
    vector<unsigned char> b; int have = -1; for (int f = f0; f < f1 && ok; f++) { int no; onDrawing(f / fps, &no); if (no != have) { b = frame(f / fps, W).press(); have = no; } ok = fwrite(b.data(), 1, b.size(), p) == b.size(); double t = now(); if (t - last > 5 || f == f1 - 1) { last = t; int d = f - f0 + 1; printf("picture %d of %d, about %.0f s left\n", d, f1 - f0, (t - t0) / d * (f1 - f - 1)); fflush(stdout); } }
    int r = HT_PCLOSE(p); if (!wav.empty()) remove(wav.c_str()); if (!ok || r) { fprintf(stderr, "ffmpeg stopped early. Is it installed?\n"); return 1; }
    if (!caps.empty()) { string s = out.substr(0, out.find_last_of('.')) + ".srt"; if (FILE* F = fopen(s.c_str(), "wb")) { auto T = [](float x) { char b[32]; int ms = (int)(x * 1000 + .5f); snprintf(b, 32, "%02d:%02d:%02d,%03d", ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000); return string(b); }; int n = 1; float o = f0 / fps, e = f1 / fps; for (auto& c : caps) if (c.b > o && c.a < e) fprintf(F, "%d\n%s --> %s\n%s\n\n", n++, T(std::max(0.f, c.a - o)).c_str(), T(std::min(e, c.b) - o).c_str(), c.text.c_str()); fclose(F); } }
    printf("%s  %.1f s of film in %.0f s\n", out.c_str(), (f1 - f0) / fps, now() - t0); return 0;
  }
  struct Board { int W, H; vector<unsigned char> b; Board(int w, int h) : W(w), H(h), b((size_t)w * h * 3, 245) {} void put(const vector<unsigned char>& p, int w, int h, int X, int Y) { for (int y = 0; y < h && Y + y < H; y++) memcpy(&b[((size_t)(Y + y) * W + X) * 3], &p[(size_t)y * w * 3], (size_t)w * 3); } };
  int sheet(const string& out, int per) {
    const int W = 480, H = ((int)(W * h / w + .5f)) & ~1, g = 10, cols = per; Board B(cols * (W + g) + g, (int)shots.size() * (H + g) + g); quality() = .7f;
    for (size_t i = 0; i < shots.size(); i++) for (int k = 0; k < per; k++) { float u = per == 1 ? .5f : mix(.04f, .97f, (float)k / (per - 1)); B.put(frame(shots[i].start + shots[i].len * u, W).press(), W, H, g + k * (W + g), g + (int)i * (H + g)); }
    stbi_write_png(out.c_str(), B.W, B.H, 3, B.b.data(), B.W * 3); printf("%s  one row per shot, %d pictures each\n", out.c_str(), per); return 0;
  }
  // depth, light, one picture per drum in its own ink, and the print
  int passes(float t, const string& out) {
    const int W = 960, H = ((int)(W * h / w + .5f)) & ~1, g = 12; Page P = frame(t, W, true); const int cells = 3 + P.n, cols = 3, rowsN = (cells + cols - 1) / cols; Board B(cols * (W + g) + g, rowsN * (H + g) + g); int at = 0; auto put = [&](const vector<unsigned char>& b) { B.put(b, W, H, g + (at % cols) * (W + g), g + (at / cols) * (H + g)); at++; };
    auto look2 = [&](std::function<Ink(int, int)> f) { vector<unsigned char> b((size_t)W * H * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { Ink c = f(x, y); size_t q = ((size_t)y * W + x) * 3; b[q] = (unsigned char)c.r; b[q + 1] = (unsigned char)c.g; b[q + 2] = (unsigned char)c.b; } return b; };
    vector<V2> range; for (auto& T : P.seen) { V2 r{1e9f, 0}; for (float z : T.z) if (z < 1e7f) { r.x = std::min(r.x, z); r.y = std::max(r.y, z); } range.push_back(r); }
    auto layer = [&](int what) { return look2([&, what](int x, int y) { float r = .96f; for (size_t n = 0; n < P.seen.size(); n++) { auto& T = P.seen[n]; float X = ((x + .5f) * w / W - T.X) / T.PW * T.w, Y = ((y + .5f) * h / H - T.Y) / T.PH * T.h; if (X < 0 || Y < 0 || X >= T.w || Y >= T.h) continue; size_t q = (size_t)Y * T.w + (size_t)X; if (T.a[q] < .5f) continue; if (what == 0) { if (T.z.empty() || T.z[q] > 1e7f) continue; r = .1f + .8f * (range[n].y - T.z[q]) / std::max(.01f, range[n].y - range[n].x); } else if (!T.l.empty()) r = T.l[q]; } r = clamp(r) * 255; return Ink{r, r, r}; }); };
    if (P.seen.empty()) printf("This frame prints no lit picture, only flat ink.\n");
    put(layer(0)); put(layer(1)); for (int d = 0; d < P.n; d++) { Look one = look; Ink k = look.drums[d].ink; put(look2([&](int x, int y) { float c = P.D[d][(size_t)y * W + x]; return Ink{255 * (1 - c * (1 - k.r / 255)), 255 * (1 - c * (1 - k.g / 255)), 255 * (1 - c * (1 - k.b / 255))}; })); } put(P.press());
    stbi_write_png(out.c_str(), B.W, B.H, 3, B.b.data(), B.W * 3); printf("%s  depth, light", out.c_str()); for (auto& d : look.drums) printf(", %s", d.name.c_str()); printf(", print\n"); return 0;
  }
  // what the chosen inks can do: every ink in steps, and every meeting of two and three inks, with the colour code
  int inkChart(const string& out) {
    const int n = (int)look.drums.size(); const string lf = font("BarlowSemiCondensed-SemiBold.ttf"); static Font f(lf); Film F("Ink chart", 1920, 1080, 24); F.look = look; F.look.boil = 0; const int dk = look.dark(); const Look L = look;
    F.shot("chart", 1, [=](Page& p, float, float) { TextStyle st; st.size = 34; const float rowH = std::min(190.f, 560.f / n); for (int d = 0; d < n; d++) { float y = 70 + d * rowH; p.text(f, L.drums[d].name + "  " + hexOf(L.drums[d].ink), 96, y + 30, st, ink(dk)); for (int k = 0; k < 10; k++) p.fill(shape::rect(96 + k * 172.f, y + 48, 164, rowH - 74), ink(d, (k + 1) / 10.f)); }
      vector<std::pair<string, Inks>> m; for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) { m.push_back({L.drums[a].name + " + " + L.drums[b].name, ink(a) + ink(b)}); } if (n > 2) m.push_back({"All inks", ink(0) + ink(1) + ink(2) + (n > 3 ? ink(3) : Inks{})}); for (int a = 0; a < n && m.size() < 8; a++) for (int b = a + 1; b < n && m.size() < 8; b++) m.push_back({"half " + L.drums[a].name + " + " + L.drums[b].name, ink(a, .5f) + ink(b)});
      const float y = 70 + n * rowH + 30, cw = 1728.f / std::min<size_t>(4, m.size()), ch = (1010 - y) / (m.size() > 4 ? 2 : 1); st.size = 28; for (size_t i = 0; i < m.size() && i < 8; i++) { float X = 96 + (i % 4) * cw, Y = y + (i / 4) * ch; p.fill(shape::rect(X, Y + 44, cw - 20, ch - 62), m[i].second); st.maxWidth = 0; string s = m[i].first; st.size = std::min(28.f, fitSize(f, s, cw - 24, 60)); p.text(f, s, X, Y + 32, st, ink(dk)); } });
    savePng(out, F.frame(.5f, 1920)); Separation S(look); printf("%s\nWhere the inks meet:\n", out.c_str()); for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) printf("  %s + %s = %s\n", L.drums[a].name.c_str(), L.drums[b].name.c_str(), hexOf(printed(L, ink(a) + ink(b))).c_str()); pageSize() = {w, h}; return 0;
  }
  // looks through the film and reports what a careful printer would mark
  int check() {
    quality() = .36f; const int W = 480; const float step = .25f; int bad = 0; auto say = [&](float t, const string& s) { printf("  %6.2f s  %s\n", t, s.c_str()); bad++; }; std::map<string, std::pair<float, float>> seenText; std::map<string, bool> once; auto first = [&](const string& k) { bool f = !once[k]; once[k] = true; return f; }; const int n = (int)look.drums.size(); double used[DRUMS] = {}, meet = 0, pages = 0;
    printf("Checking %s, %.1f s\n", title.c_str(), seconds());
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) { V x = eye(look.drums[a].ink), y = eye(look.drums[b].ink), m = eye(printed(look, ink(a) + ink(b))); if (len(x - y) < .10f) say(0, look.drums[a].name + " and " + look.drums[b].name + " look almost the same. Take inks that are further apart"); else if (std::min(len(m - x), len(m - y)) < .05f) say(0, "Where " + look.drums[a].name + " and " + look.drums[b].name + " meet you cannot see the third colour"); }
    if (n > 3) say(0, "Four inks. Two or three look more like a Risograph and are easier to read");
    for (float t = 0; t < seconds(); t += step) { Page P = frame(t, W, true); int si = 0; while (si + 1 < (int)shots.size() && t >= shots[si + 1].start) si++; string sn = shots[si].name; float lt = t - shots[si].start; const float mx = w * safe - 1, my = h * safe - 1; char b[320];
      for (size_t i = 0; i < P.texts.size(); i++) { auto& q = P.texts[i]; string key = sn + "|" + q.text; if (seenText.count(key)) seenText[key].second = t + step; else seenText[key] = {t, t + step}; if (q.safe && (q.x0 < mx || q.y0 < my || q.x1 > w - mx || q.y1 > h - my) && first("m" + key)) { snprintf(b, 320, "[%s] text \"%.40s\" is too close to the edge or cut off", sn.c_str(), q.text.c_str()); say(t, b); } if (q.size < std::min(w, h) * .026f && first("s" + key)) { snprintf(b, 320, "[%s] text \"%.40s\" is too small for a phone (%.0f, use %.0f or more)", sn.c_str(), q.text.c_str(), q.size, std::min(w, h) * .026f); say(t, b); }
        if (q.inks > 1 && q.size < std::min(w, h) * .11f && first("i" + key)) { snprintf(b, 320, "[%s] small text \"%.40s\" uses %d inks. The slip makes it unsharp: print it in one ink", sn.c_str(), q.text.c_str(), q.inks); say(t, b); }
        for (size_t j = i + 1; j < P.texts.size(); j++) { auto& r = P.texts[j]; if (r.text == q.text) continue; float ox = std::min(q.x1, r.x1) - std::max(q.x0, r.x0), oy = std::min(q.y1, r.y1) - std::max(q.y0, r.y0); if (ox > 4 && oy > 4 && first("o" + key + r.text)) { snprintf(b, 320, "[%s] \"%.30s\" and \"%.30s\" overlap", sn.c_str(), q.text.c_str(), r.text.c_str()); say(t, b); } } }
      double sum[DRUMS] = {}, blank = 0, heavy = 0, both = 0; const size_t N = (size_t)P.W * P.H; for (size_t i = 0; i < N; i++) { float s = 0; int k = 0; for (int d = 0; d < n; d++) { float c = P.D[d][i]; s += c; sum[d] += c; k += c > .3f; } blank += s < .12f; heavy += s > 2.3f; both += k > 1; } blank /= N; heavy /= N; both /= N; for (int d = 0; d < n; d++) used[d] += sum[d] / N; meet += both; pages++; bool edge = t < .4f || t > seconds() - .5f || lt < .5f;
      if (blank > .985 && !edge && first("e" + sn)) { snprintf(b, 320, "[%s] the page is almost empty", sn.c_str()); say(t, b); } if (blank < .06 && !edge && first("p" + sn)) { snprintf(b, 320, "[%s] almost no blank paper is left (%.0f%%). Paper is your lightest colour, keep some for the light", sn.c_str(), blank * 100); say(t, b); } if (heavy > .10 && first("h" + sn)) { snprintf(b, 320, "[%s] %.0f%% of the page carries more than two full inks. On a real machine it would not dry, on screen it turns to mud", sn.c_str(), heavy * 100); say(t, b); }
      for (int a = 0; a < n; a++) for (int c = a + 1; c < n; c++) { double A = sum[a] / N, B = sum[c] / N, ab = 0, aa = 0, bb = 0; for (size_t i = 0; i < N; i++) { double x = P.D[a][i] - A, y = P.D[c][i] - B; ab += x * y; aa += x * x; bb += y * y; } if (A > .03 && B > .03 && !edge && ab / sqrt(aa * bb + 1e-9) > .93 && first("c" + sn)) { snprintf(b, 320, "[%s] %s and %s print the same picture. Give each ink its own job", sn.c_str(), look.drums[a].name.c_str(), look.drums[c].name.c_str()); say(t, b); } }
      for (int d = 0; d < n; d++) { float x, y, r; P.slipOf(d, x, y, r); if (hypotf(x, y) > 6 && lt > shots[si].len - .3f && first("r" + sn)) { snprintf(b, 320, "[%s] %s still sits %.0f units off at the end of the shot. More than 4 looks broken, unless that is the point", sn.c_str(), look.drums[d].name.c_str(), hypotf(x, y)); say(t, b); } }
      for (auto& T : P.seen) if (!T.z.empty() && T.turn == 0) {  // a straight cut where the render rectangle ends inside the page
        auto cut = [&](bool vert, int at, int lim) { int c = 0; for (int i = 0; i < lim; i++) { size_t q = vert ? (size_t)i * T.w + at : (size_t)at * T.w + i; c += T.a[q] > .5f && T.z[q] < 1e7f; } return c > lim * .03f; }; const char* side = nullptr;
        if (T.X > 3 && cut(true, 0, T.h)) side = "left"; else if (T.X + T.PW < w - 3 && cut(true, T.w - 1, T.h)) side = "right"; else if (T.Y > 3 && cut(false, 0, T.w)) side = "top"; else if (T.Y + T.PH < h - 3 && cut(false, T.h - 1, T.w)) side = "bottom";
        if (side && first(string("c") + side + sn)) { snprintf(b, 320, "[%s] the subject is cut off in a straight line on its %s side. Make the render rectangle bigger", sn.c_str(), side); say(t, b); }
        size_t N2 = 0, li = 0, sh = 0; for (size_t i = 0; i < T.l.size(); i += 3) if (T.a[i] > .5f && T.z[i] < 1e7f) { N2++; li += T.l[i] > .9f; sh += T.l[i] < .1f; } if (N2 > T.a.size() / 60 && !edge) { if (li > N2 * .8 && first("l" + sn)) { snprintf(b, 320, "[%s] the subject has almost no shadow side, so it looks flat. Move the lamp to the side", sn.c_str()); say(t, b); } else if (sh > N2 * .8 && first("d" + sn)) { snprintf(b, 320, "[%s] the subject is almost all shadow. More fill or another lamp", sn.c_str()); say(t, b); } } } }
    for (int d = 0; d < n; d++) if (used[d] / pages < .004) say(0, look.drums[d].name + " is almost never used. Give it a job or leave the drum out"); if (n > 1 && meet / pages < .004) say(0, "The inks never meet. The third colour, where two inks overlap, is the best part of this style");
    for (auto& q : seenText) { string s = q.first.substr(q.first.find('|') + 1); int words = 1; for (char c : s) words += c == ' '; float need = .7f + words * .28f, on = q.second.second - q.second.first; if (on + step < need) { char b[256]; snprintf(b, 256, "text \"%.40s\" is on screen for about %.1f s, people need %.1f s", s.c_str(), on, need); say(q.second.first, b); } }
    // flicker: a drawing that jumps away and comes back. The grain is averaged out first
    const float dt = 1 / (drawings > 0 ? drawings : fps); auto small = [&](float t) { Page P = frame(t, W); vector<float> o; for (int d = 0; d < n; d++) for (int y = 0; y + 8 <= P.H; y += 8) for (int x = 0; x + 8 <= P.W; x += 8) { float s = 0; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) s += P.D[d][(size_t)(y + j) * P.W + x + i]; o.push_back(s / 64); } return o; };
    for (auto& s : shots) for (float u : {.3f, .7f}) { float t = s.start + s.len * u; auto A = small(t), B = small(t + dt), C = small(t + 2 * dt); double d1 = 0, d2 = 0; for (size_t i = 0; i < A.size(); i++) { d1 += fabsf(A[i] - B[i]); d2 += fabsf(A[i] - C[i]); } d1 /= A.size(); d2 /= A.size(); if (d1 > .012 && d2 < d1 * .6) say(t, "[" + s.name + "] the picture flickers from drawing to drawing"); }
    if (bad) printf("%d things to look at. Not every note is a mistake, but look at each one.\n", bad); else printf("Nothing to fix.\n"); return 0;
  }
};
}  // namespace ht
