// film.hpp - the timeline and the commands: info, still, sheet, previews, passes, check, sound, render.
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

// Full path of a font that comes with the engine: SairaStencilOne-Regular.ttf (loud, wide),
// StardosStencil-Bold.ttf (old crates, army), AllertaStencil-Regular.ttf (labels), Anton-Regular.ttf (loud, gets its bridges from the solver),
// BarlowSemiCondensed-SemiBold.ttf (captions)
inline string font(const string& name) { if (const char* e = getenv("HT_ENGINE")) return string(e) + "/fonts/" + name; string f = __FILE__; size_t k = f.find_last_of("/\\"); return (k == string::npos ? string(".") : f.substr(0, k)) + "/fonts/" + name; }

// How a shot comes in. Cut is the default. Cards: the inks change one after the other, light first.
// Spray: the new picture is sprayed over the old one from side to side. Lift: a blank card covers the page and slides off
enum class Join { Cut, Cards, Spray, Lift };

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
    auto draw = [&](int k) { Page P(W, H, w, h, look, no); P.keep = keepSeen; Shot& s = shots[k]; float lt = t - s.start; s.draw(P, lt, clamp(lt / s.len)); P.view(); P.free(); return P; };
    Page P = draw(i); Shot& s = shots[i]; float lt = t - s.start;
    if (i > 0 && s.joinLen > 0 && lt < s.joinLen) { const float u = lt / s.joinLen; if (s.join == Join::Lift && u >= .45f) { P.card(Stencil(), (w * 1.15f) * easeIn((u - .45f) / .55f), 40 * (u - .45f), 7 * easeIn((u - .45f) / .55f), 26); } else { Page Q = draw(i - 1); const int n = P.n;
      if (s.join == Join::Lift) { Q.card(Stencil(), -(w * 1.15f) * (1 - easeOut(u / .40f)), 0, -4 * (1 - easeOut(u / .40f)), 26); P = Q; }
      else rows(H, [&](int y) { for (int x = 0; x < W; x++) { size_t q = (size_t)y * W + x; float X = (x + .5f) * w / W, Y = (y + .5f) * h / H, sum = 0; for (int d = 0; d < n; d++) { float a; if (s.join == Join::Cards) a = smooth(d + .55f, d + .95f, u * n + .25f * (noise(X * .4f, Y * .4f, d + 5) - .5f)); else { float f = mix(-260.f, w + 260, easeInOut(u)), den = smooth(f + 170, f - 170, X), th = noise(X * .42f, Y * .42f, 6); a = den > .98f ? 1 : smooth(th - .2f, th + .1f, den * 1.1f - .05f); } P.D[d][q] = mix(Q.D[d][q], P.D[d][q], a); sum += P.D[d][q]; } if (sum > 1) for (int d = 0; d < n; d++) P.D[d][q] /= sum; } }); } }
    if (burnCaptions && !captionFont.empty()) for (auto& c : caps) if (t >= c.a - .02f && t < c.b) { static std::map<string, std::unique_ptr<Font>> fonts; auto& f = fonts[captionFont]; if (!f) f.reset(new Font(captionFont)); const bool tall = h > w * 1.2f; TextStyle st; st.size = tall ? w * .054f : h * .040f; st.align = Align::Center; st.maxWidth = w * (tall ? .80f : .72f); st.leading = 1.18f; Text T = layout(*f, c.text, w / 2, 0, st); float y = h * (tall ? .76f : 1 - safe) - st.size * .55f - T.y1;  // tall: clear of the buttons that apps draw over the bottom
      float p = st.size * .42f; P.fill(shape::rect(T.x0 - p * 1.4f, y + T.y0 - p, T.width() + p * 2.8f, T.height() + p * 2), look.dark()); P.text(*f, c.text, w / 2, y, st, PAPER); }
    return P;
  }

  // ---------------------------------------------------------------- commands
  int run(int argc, char** argv) {
    vector<string> a(argv + 1, argv + argc); std::map<string, string> o; vector<string> pos; for (size_t i = 0; i < a.size(); i++) { if (a[i].rfind("--", 0) == 0) { bool val = i + 1 < a.size() && a[i + 1].rfind("--", 0) != 0 && a[i] != "--draft" && a[i] != "--silent"; o[a[i].substr(2)] = val ? a[i + 1] : "1"; if (val) i++; } else pos.push_back(a[i]); }
    auto num = [&](const char* k, float d) { auto i = o.find(k); return i == o.end() ? d : (float)atof(i->second.c_str()); }; string cmd = pos.empty() ? "info" : pos[0]; const int full = (int)w; int W = ((int)(num("width", (float)full) * num("scale", 1))) & ~1; if (o.count("draft")) quality() = .6f; else if (W < full * .7f) quality() = .72f;
    if (cmd == "info") { printf("%s  %.0fx%.0f  %.0f fps  %.2f s\n", title.c_str(), w, h, fps, seconds()); for (size_t i = 0; i < shots.size(); i++) printf("%2d  %6.2f - %6.2f  %s\n", (int)i + 1, shots[i].start, shots[i].start + shots[i].len, shots[i].name.c_str()); printf("commands: still <time> out.png | sheet out.png | previews folder | passes <time> out.png | check | sound out.wav | render out.mp4   options: --draft --scale .5 --from s --to s\n"); return 0; }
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
  // depth, light, one picture per card (openings in ink, bridges in red, loose pieces circled) and the print
  int passes(float t, const string& out) {
    const int W = 960, H = ((int)(W * h / w + .5f)) & ~1, g = 12; Page P = frame(t, W, true); const int cells = 3 + P.n, cols = 3, rowsN = (cells + cols - 1) / cols; Board B(cols * (W + g) + g, rowsN * (H + g) + g); int at = 0; auto put = [&](const vector<unsigned char>& b) { B.put(b, W, H, g + (at % cols) * (W + g), g + (at / cols) * (H + g)); at++; };
    auto grey = [&](std::function<float(int, int)> f) { vector<unsigned char> b((size_t)W * H * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { unsigned char c = (unsigned char)(clamp(f(x, y)) * 255); for (int k = 0; k < 3; k++) b[((size_t)y * W + x) * 3 + k] = c; } return b; }; vector<V2> range; for (auto& T : P.seen) { V2 r{1e9f, 0}; for (float z : T.z) if (z < 1e7f) { r.x = std::min(r.x, z); r.y = std::max(r.y, z); } range.push_back(r); }
    auto layer = [&](int what) { return grey([&, what](int x, int y) { float r = .96f; for (size_t n = 0; n < P.seen.size(); n++) { auto& T = P.seen[n]; float X = ((x + .5f) * w / W - T.X) / T.PW * T.w, Y = ((y + .5f) * h / H - T.Y) / T.PH * T.h; if (X < 0 || Y < 0 || X >= T.w || Y >= T.h) continue; size_t q = (size_t)Y * T.w + (size_t)X; if (T.a[q] < .5f) continue; if (what == 0) { if (T.z[q] > 1e7f) continue; r = .1f + .8f * (range[n].y - T.z[q]) / std::max(.01f, range[n].y - range[n].x); } else r = T.l[q]; } return r; }); };
    if (P.seen.empty()) printf("This frame has no lit form, only flat shapes.\n"); put(layer(0)); put(layer(1));
    for (int k = 0; k < P.n; k++) { Look L = look; L.rough = 0; L.jitter = 0; L.paper = hex("#FFFFFF"); L.inks.push_back(paint("bridge", "#E23A2E")); L.inks.push_back(paint("loose", "#E2009A")); if ((int)L.inks.size() > INKS) { L.inks.erase(L.inks.begin() + (k == 0 ? 1 : 0)); } const int nb = (int)L.inks.size() - 2; const int self = k < nb ? k : nb - 1; L.inks[self].ink = look.inks[k].ink; Page Q(W, H, w, h, L); for (auto& u : P.used) if (u.ink == k) { Q.fill(u.s.open, self); if (!u.s.bridges.loops.empty()) { Q.clip(u.s.open); Q.fill(u.s.bridges, nb); Q.free(); } vector<Loose> l; islands(u.s, &l); for (auto& p : l) Q.fill(shape::ring(p.at.x, p.at.y, 26, 7), nb + 1); } put(Q.press()); }
    put(P.press()); stbi_write_png(out.c_str(), B.W, B.H, 3, B.b.data(), B.W * 3); printf("%s  depth, light", out.c_str()); for (auto& d : look.inks) printf(", card %s", d.name.c_str()); printf(", print. Red: bridges. Pink rings: pieces that would fall out\n"); return 0;
  }
  // looks through the film and reports what a careful stencil cutter would mark
  int check() {
    quality() = .5f; const int W = 480; const float step = .25f; int bad = 0; auto say = [&](float t, const string& s) { printf("  %6.2f s  %s\n", t, s.c_str()); bad++; }; std::map<string, std::pair<float, float>> seenText; std::map<string, bool> once; auto first = [&](const string& k) { bool f = !once[k]; once[k] = true; return f; }; const int n = (int)look.inks.size(); double inkSum[INKS] = {}; int pagesSeen = 0;
    printf("Checking %s, %.1f s\n", title.c_str(), seconds()); if (n > 3) say(0, "Four inks. One to three look more like a stencil and are easier to read");
    for (size_t k = 1; k < look.inks.size(); k++) { auto lum = [&](size_t i) { const Ink& c = look.inks[i].ink; return .3f * c.r + .59f * c.g + .11f * c.b; }; if (lum(k) > lum(k - 1) + 40 && look.inks[k].cover < .9f) say(0, look.inks[k].name + " is lighter than the ink before it and thin. It will not cover it: put light inks first"); }
    for (float t = 0; t < seconds(); t += step) { Page P = frame(t, W, true); int si = 0; while (si + 1 < (int)shots.size() && t >= shots[si + 1].start) si++; string sn = shots[si].name; float lt = t - shots[si].start; const float mx = w * safe - 1, my = h * safe - 1; char b[320]; const bool edge = t < .4f || t > seconds() - .5f || lt < .6f;
      if (lt >= shots[si].joinLen) for (size_t i = 0; i < P.texts.size(); i++) { auto& q = P.texts[i]; string key = sn + "|" + q.text; if (seenText.count(key)) seenText[key].second = t + step; else seenText[key] = {t, t + step}; if (q.safe && (q.x0 < mx || q.y0 < my || q.x1 > w - mx || q.y1 > h - my) && first("m" + key)) { snprintf(b, 320, "[%s] text \"%.40s\" is too close to the edge or cut off", sn.c_str(), q.text.c_str()); say(t, b); } if (q.size < std::min(w, h) * .026f && first("s" + key)) { snprintf(b, 320, "[%s] text \"%.40s\" is too small for a phone (%.0f, use %.0f or more)", sn.c_str(), q.text.c_str(), q.size, std::min(w, h) * .026f); say(t, b); }
        for (size_t j = i + 1; j < P.texts.size(); j++) { auto& r = P.texts[j]; if (r.text == q.text) continue; float ox = std::min(q.x1, r.x1) - std::max(q.x0, r.x0), oy = std::min(q.y1, r.y1) - std::max(q.y0, r.y0); if (ox > 4 && oy > 4 && first("o" + key + r.text)) { snprintf(b, 320, "[%s] \"%.30s\" and \"%.30s\" overlap", sn.c_str(), q.text.c_str(), r.text.c_str()); say(t, b); } } }
      const bool full = fabsf(fmodf(lt + 1e-3f, 1.f)) < step;  // the card tests are slow: once per second
      if (full || (lt < step && !once["y" + sn])) for (auto& u : P.used) { vector<Loose> l; int k = islands(u.s, &l); if (k > 0 && first("i" + sn + look.inks[u.ink].name)) { snprintf(b, 320, "[%s] %d piece%s of the %s card would fall out, the first at x %.0f, y %.0f. Send the shape through bridge()", sn.c_str(), k, k > 1 ? "s" : "", look.inks[u.ink].name.c_str(), l[0].at.x, l[0].at.y); say(t, b); }
        l.clear(); if (k == 0) { int wk = weak(u.s, 5, &l); if (wk > 0 && first("w" + sn + look.inks[u.ink].name)) { snprintf(b, 320, "[%s] %d piece%s of the %s card hang%s on bridges under 5 units, near x %.0f, y %.0f. Wider bridges look better and hold", sn.c_str(), wk, wk > 1 ? "s" : "", look.inks[u.ink].name.c_str(), wk > 1 ? "" : "s", l[0].at.x, l[0].at.y); say(t, b); } }
        int crumbs = 0; for (auto& lp : u.s.open.loops) { double A = 0; for (size_t j = 0; j < lp.size(); j++) { V2 p = lp[j], q = lp[(j + 1) % lp.size()]; A += p.x * (double)q.y - q.x * (double)p.y; } crumbs += fabs(A) / 2 < 90; } if (crumbs > 40 && first("c" + sn)) { snprintf(b, 320, "[%s] %d very small openings in the %s card. Nobody would cut them, and they look like dirt: raise Cut::crumbs", sn.c_str(), crumbs, look.inks[u.ink].name.c_str()); say(t, b); } }
      double sum[INKS] = {}, paper = 0; const size_t N = (size_t)P.W * P.H; for (size_t i = 0; i < N; i++) { float s = 0; for (int d = 0; d < n; d++) { s += P.D[d][i]; sum[d] += P.D[d][i]; } paper += s < .2f; } paper /= N; for (int d = 0; d < n; d++) inkSum[d] += sum[d] / N; pagesSeen++;
      if (paper > .985 && !edge && P.sheet.empty() && first("e" + sn)) { snprintf(b, 320, "[%s] the page is almost empty", sn.c_str()); say(t, b); } if (paper < .12 && !edge && P.sheet.empty() && first("p" + sn)) { snprintf(b, 320, "[%s] only %.0f%% of the paper is left. What is left out draws the picture, so leave more out", sn.c_str(), paper * 100); say(t, b); }
      for (auto& T : P.seen) { size_t N2 = 0, li = 0, sh = 0, soft = 0; for (size_t i = 0; i < T.l.size(); i += 3) if (T.a[i] > .5f && T.z[i] < 1e7f && T.lit[i] != T.shade[i]) { N2++; float d = T.l[i] - T.edge[i]; li += d > 0; sh += d <= 0; soft += fabsf(d) < .04f; } if (N2 > T.l.size() / 60 && !edge) { if (li > N2 * .93 && first("l" + sn)) { snprintf(b, 320, "[%s] the lit form has almost no shadow shape. Move the lamp to the side or raise Paint::edge", sn.c_str()); say(t, b); } else if (sh > N2 * .93 && first("d" + sn)) { snprintf(b, 320, "[%s] the lit form is almost all shadow. More fill, or lower Paint::edge", sn.c_str()); say(t, b); } else if (soft > N2 * .30 && first("j" + sn)) { snprintf(b, 320, "[%s] the border between light and shadow runs along a flat side, so it will jump about when things move. Turn the lamp 10 degrees", sn.c_str()); say(t, b); } }
        if (T.X > 3 || T.Y > 3 || T.X + T.PW < w - 3 || T.Y + T.PH < h - 3) { auto cut = [&](bool vert, int at, int lim) { int c = 0; for (int i = 0; i < lim; i++) { size_t q = vert ? (size_t)i * T.w + at : (size_t)at * T.w + i; c += T.a[q] > .5f && T.z[q] < 1e7f; } return c > lim * .03f; }; const char* side = nullptr; if (T.X > 3 && cut(true, 0, T.h)) side = "left"; else if (T.X + T.PW < w - 3 && cut(true, T.w - 1, T.h)) side = "right"; else if (T.Y > 3 && cut(false, 0, T.w)) side = "top"; else if (T.Y + T.PH < h - 3 && cut(false, T.h - 1, T.w)) side = "bottom"; if (side && first(string("x") + side + sn)) { snprintf(b, 320, "[%s] the subject is cut off in a straight line on its %s side. Make the render rectangle bigger", sn.c_str(), side); say(t, b); } } } }
    for (int d = 0; d < n; d++) if (inkSum[d] / std::max(1, pagesSeen) < .003) say(0, look.inks[d].name + " is almost never used. Give it a job or leave the card out");
    for (auto& q : seenText) { string s = q.first.substr(q.first.find('|') + 1); int words = 1; for (char c : s) words += c == ' '; float need = .7f + words * .28f, on = q.second.second - q.second.first; if (on + step < need) { char b[256]; snprintf(b, 256, "text \"%.40s\" is on screen for about %.1f s, people need %.1f s", s.c_str(), on, need); say(q.second.first, b); } }
    // flicker: a drawing that jumps away and comes back
    const float dt = 1 / (drawings > 0 ? drawings : fps); auto small = [&](float t) { Page P = frame(t, W); vector<float> o; for (int d = 0; d < n; d++) for (int y = 0; y + 4 <= P.H; y += 4) for (int x = 0; x + 4 <= P.W; x += 4) { float s = 0; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) s += P.D[d][(size_t)(y + j) * P.W + x + i]; o.push_back(s / 16); } return o; };
    for (auto& s : shots) for (float u : {.3f, .7f}) { float t = s.start + s.len * u; auto A = small(t), B = small(t + dt), C = small(t + 2 * dt); double d1 = 0, d2 = 0; for (size_t i = 0; i < A.size(); i++) { d1 += fabsf(A[i] - B[i]); d2 += fabsf(A[i] - C[i]); } d1 /= A.size(); d2 /= A.size(); if (d1 > .010 && d2 < d1 * .6) say(t, "[" + s.name + "] shapes or bridges jump from drawing to drawing. Give bridge() a fixed direction, or tie the gaps to the form with Scene::gaps"); }
    if (bad) printf("%d things to look at. Not every note is a mistake, but look at each one.\n", bad); else printf("Nothing to fix.\n"); return 0;
  }
};
}  // namespace ht
