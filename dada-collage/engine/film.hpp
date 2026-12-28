// film.hpp - the timeline and the commands: info, still, sheet, previews, passes, check, sound, render, grid.
#pragma once
#include "bits.hpp"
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

// How a shot comes in. Cut is the default. Rip: the old picture is torn in two. Flip: it is folded away over the top, like a sheet of a pad. Slats: it is cut into strips that turn away
enum class Join { Cut, Rip, Flip, Slats };

struct Film {
  using Draw = std::function<void(Table&, float t, float u)>;  // t = seconds inside the shot, u = 0..1 through the shot. Both jump `drawings` times per second
  struct Shot { string name; float len; Draw draw; Join join = Join::Cut; float joinLen = 0, start = 0; };
  struct Cap { float a, b; string text; };
  string title; float w, h, fps, drawings = 12; vector<Shot> shots; vector<Cap> caps; vector<float> preview; string captionFont = "type"; bool burnCaptions = true; float safe = .045f;
#ifdef HT_SOUND
  std::function<void(Mix&)> sound;
#endif
  Film(const string& t, float W = 1920, float H = 1080, float FPS = 24) : title(t), w(W), h(H), fps(FPS) { pageSize() = {W, H}; }
  Film& shot(const string& name, float seconds, Draw d, Join j = Join::Cut, float joinSeconds = .7f) { shots.push_back({name, seconds, d, j, j == Join::Cut ? 0 : joinSeconds, seconds_()}); return *this; }
  void caption(float a, float b, const string& s) { caps.push_back({a, b, s}); }
  float seconds() const { return seconds_(); }
  float start(const string& name) const { for (auto& s : shots) if (s.name == name) return s.start; fprintf(stderr, "No shot called %s\n", name.c_str()); return 0; }

  struct Frame { int W = 0, H = 0; vector<unsigned char> b; vector<int> ids; vector<Table::Seen> texts; };
  bool draft = false;

  // The table of one moment, ready for its picture
  void set(Table& T, float t, int W, bool joins = true) {
    int i = 0; while (i + 1 < (int)shots.size() && t >= shots[i + 1].start - 1e-4f) i++; Shot& s = shots[i]; const float lt = std::max(0.f, t - s.start), st = floorf(lt * drawings + 1e-2f) / drawings; T.now = lt; T.u = clamp(lt / s.len); T.drawing = (int)floorf(t * drawings + 1e-2f); if (draft) { T.samples = 4; T.samplesMax = 9; } s.draw(T, st, clamp(st / s.len));
    if (joins && i > 0 && s.joinLen > 0 && lt < s.joinLen) leave(T, i, clamp(st / s.joinLen), W);
  }
  Frame frame(float t, int W, bool wantIds = false, int what = 0) {
    Frame F; F.W = W; F.H = ((int)(W * h / w + .5f)) & ~1; Table T(W, F.H, w, h); set(T, t, W, what == 0);
    char key[200]; snprintf(key, 200, "%d %d %.3f %.3f %.3f %.4f %.3f %.3f %.3f %.2f %.3f %.3f %.3f %.3f", T.drawing, W, T.cx, T.cy, T.cz, T.zoom, T.tilt, T.side, T.roll, T.lens, T.blur, T.fx, T.fy, T.fz); string k = key; k += " " + std::to_string(shotAt(t)) + " " + std::to_string(T.lamp.from) + std::to_string(T.lamp.high) + std::to_string(T.lamp.power) + std::to_string(T.lamp.x);
    if (!wantIds && what == 0 && k == lastKey) F.b = last; else { F.b = T.press(what, wantIds ? &F.ids : nullptr); if (what == 0) { lastKey = k; last = F.b; } } F.texts = T.texts; if (what == 0) captions(F, t); return F;
  }
  int shotAt(float t) const { int i = 0; while (i + 1 < (int)shots.size() && t >= shots[i + 1].start - 1e-4f) i++; return i; }

  // ---------------------------------------------------------------- commands
  int run(int argc, char** argv) {
    vector<string> a(argv + 1, argv + argc); std::map<string, string> o; vector<string> pos; for (size_t i = 0; i < a.size(); i++) { if (a[i].rfind("--", 0) == 0) { bool val = i + 1 < a.size() && a[i + 1].rfind("--", 0) != 0 && a[i] != "--draft" && a[i] != "--silent"; o[a[i].substr(2)] = val ? a[i + 1] : "1"; if (val) i++; } else pos.push_back(a[i]); }
    auto num = [&](const char* k, float d) { auto i = o.find(k); return i == o.end() ? d : (float)atof(i->second.c_str()); }; string cmd = pos.empty() ? "info" : pos[0]; int W = ((int)(num("width", w) * num("scale", 1))) & ~1; draft = o.count("draft");
    if (cmd == "info") { printf("%s  %.0fx%.0f  %.0f fps, %.0f drawings per second  %.2f s\n", title.c_str(), w, h, fps, drawings, seconds()); for (size_t i = 0; i < shots.size(); i++) printf("%2d  %6.2f - %6.2f  %s\n", (int)i + 1, shots[i].start, shots[i].start + shots[i].len, shots[i].name.c_str()); printf("commands: still <time> out.png | sheet out.png | previews folder | passes <time> out.png | check | grid picture.jpg out.png | sound out.wav | render out.mp4   options: --draft --scale .5 --from s --to s --crf 17 --silent\n"); return 0; }
    if (cmd == "still" && pos.size() > 2) { auto t0 = now(); savePng(pos[2], frame((float)atof(pos[1].c_str()), W)); printf("%s  %.2f s\n", pos[2].c_str(), now() - t0); return 0; }
    if (cmd == "previews" && pos.size() > 1) { vector<float> p = preview; if (p.size() < 3) p = {seconds() * .12f, seconds() * .5f, seconds() * .9f}; const char* n[3] = {"1_start", "2_middle", "3_end"}; for (int i = 0; i < 3; i++) { string f = pos[1] + "/preview_" + n[i] + ".png"; savePng(f, frame(p[i], W)); printf("%s  at %.2f s\n", f.c_str(), p[i]); } return 0; }
    if (cmd == "sheet" && pos.size() > 1) return sheet(pos[1], (int)num("per", 3));
    if (cmd == "passes" && pos.size() > 2) return passes((float)atof(pos[1].c_str()), pos[2]);
    if (cmd == "check") return check();
    if (cmd == "grid" && pos.size() > 2) return grid(pos[1], pos[2], num("width", 1000));
#ifdef HT_SOUND
    if (cmd == "sound" && pos.size() > 1) return makeSound(pos[1]) ? 0 : 1;
#endif
    if (cmd == "render" && pos.size() > 1) return renderFilm(pos[1], W, num("from", 0), num("to", seconds()), (int)num("crf", 17), !o.count("silent"));
    fprintf(stderr, "Unknown command. Run without arguments for help.\n"); return 1;
  }

 private:
  string lastKey; vector<unsigned char> last;
  float seconds_() const { return shots.empty() ? 0 : shots.back().start + shots.back().len; }
  static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  static void savePng(const string& f, const Frame& p) { if (!stbi_write_png(f.c_str(), p.W, p.H, 3, p.b.data(), p.W * 3)) fprintf(stderr, "Cannot write %s (does the folder exist?)\n", f.c_str()); }

  // ---- the old picture leaves: it becomes a sheet of paper itself
  struct Old { int shot = -1, W = 0; vector<Sheet> s; vector<float> x; } old;
  void leave(Table& T, int i, float u, int W) {
    const Join j = shots[i].join; if (old.shot != i || old.W != W) {
      old = {}; old.shot = i; old.W = W; Frame F; F.W = W; F.H = ((int)(W * h / w + .5f)) & ~1; { Table P(W, F.H, w, h); set(P, shots[i].start - 1 / fps, W, false); F.b = P.press(); } const float e = 60, r = (float)W / w; Pic p(w + 2 * e, h + 2 * e, Ink{}, r);
      rows(p.h, [&](int y) { for (int x = 0; x < p.w; x++) { int X = (int)(x - e * r), Y = (int)(y - e * r); X = X < 0 ? -X : X >= F.W ? 2 * F.W - 2 - X : X; Y = Y < 0 ? -Y : Y >= F.H ? 2 * F.H - 2 - Y : Y; const unsigned char* q = &F.b[((size_t)std::min(F.H - 1, std::max(0, Y)) * F.W + std::min(F.W - 1, std::max(0, X))) * 3]; p.c[(size_t)y * p.w + x] = {q[0] / 255.f, q[1] / 255.f, q[2] / 255.f}; } });
      auto add = [&](Sheet s, float x) { s.d->lit = false; s.d->life = 0; old.s.push_back(s); old.x.push_back(x); };
      if (j == Join::Rip) { vector<V2> l; for (int k = 0; k <= 9; k++) l.push_back({p.W() * (.56f - .012f * k) + (k % 9 ? (rnd(k, i, 3) - .5f) * 70 : 0), -20 + (p.H() + 40) * k / 9.f}); auto h2 = split(p, l); Cut a(Edge::Ripped, 0, 31 + i), b(Edge::Torn, 0, 32 + i); a.tearFrom = 0; a.wrinkle = b.wrinkle = 0; a.wild(.8f); b.wild(.8f); add(cut(h2.first, a), 0); add(cut(h2.second, b), 0); }
      else if (j == Join::Flip) add(cut(p, Cut(Edge::Knife, 0).flat()), 0);
      else { const int n = 9; for (int k = 0; k < n; k++) { Pic q = p; float x0 = e + w * k / n, x1 = e + w * (k + 1) / n; q.crop(x0, 0, x1 - x0, p.H()); add(cut(q, Cut(Edge::Knife, 0).flat()), w * (k + .5f) / n); } }
    }
    if (j == Join::Rip) { float a = easeIn(part(u, .10f, .90f)), g = 10 * easeOut(part(u, 0, .12f)); auto& L = T.put(old.s[0]).at(w / 2 - g - a * w * .85f, h / 2 + a * h * .10f).turn(-13 * a - .3f * g / 10); auto& R = T.put(old.s[1]).at(w / 2 + g + a * w * .95f, h / 2 - a * h * .06f).turn(11 * a); L.cam = R.cam = true; }
    else if (j == Join::Flip) { float a = easeIn(u); auto& P = T.put(old.s[0]).at(w / 2, h / 2).hinge(0, 60, 9999, 60, 172 * a).curl(90, 260 * sinf(PI * clamp(a * 1.2f)), .1f); P.cam = true; }
    else for (size_t k = 0; k < old.s.size(); k++) { float a = clamp((u * 1.6f - .6f * k / old.s.size())), q = move::ratchet(a, 3); if (q >= .999f) continue; const float W1 = old.s[k].W(); auto& P = T.put(old.s[k]).at(old.x[k], h / 2); P.joint = Mat::hinge({W1 / 2, 0}, {W1 / 2, 100}, {1, 0}, 90 * q); P.jointed = true; P.cam = true; }
  }

  // ---- captions: a typed strip of paper at the lower edge
  std::map<string, Sheet> strips;
  void captions(Frame& F, float t) {
    if (!burnCaptions) return; const float r = (float)F.W / w; const bool tall = h > w * 1.2f; for (size_t ci = 0; ci < caps.size(); ci++) { auto& c = caps[ci]; if (t < c.a - 1e-3f || t >= c.b) continue; string key = c.text; if (!strips.count(key)) { TextStyle st; st.size = tall ? w * .050f : h * .037f; st.align = Align::Center; st.maxWidth = w * (tall ? .78f : .70f); st.leading = 1.2f; const Font& f = face(captionFont); Text q = layout(f, c.text, 0, 0, st); const float pad = st.size * .55f, W1 = q.width() + 3.2f * pad, cap = f.cap * st.size, H1 = q.height() + 2 * pad + st.size * .12f; Pic p = paper::plain(W1, H1, look().paper, .35f, 0, 3 + (int)ci); p.text(captionFont, c.text, W1 / 2, pad + cap, st, look().ink, .45f); Cut k(Edge::Torn, 0, 7 + (int)ci); k.wild(.55f).flat(); strips[key] = cut(p, shape::rect(0, 0, W1, H1), k); }
      const Sheet& s = strips[key]; const auto& L = s.d->mip[std::min((size_t)(s.d->res / r > 1.7f), s.d->mip.size() - 1)]; const float W1 = s.W(), H1 = s.H(), y0 = tall ? h * .74f : h * (1 - safe * .8f) - H1, x0 = (w - W1) / 2, in = 1, off = (1 - easeOut(clamp(floorf((t - c.a) * drawings + 1.01f) / 4))) * (h - y0 + 20), off2 = s.d->inside; const auto& T = detail::lut();
      auto A = [&](float X, float Y) { X = (X - x0 + off2) / s.d->W * L.w; Y = (Y - y0 - off + off2) / s.d->H * L.h; return X < 0 || Y < 0 || X >= L.w || Y >= L.h ? -1 : (int)Y * L.w + (int)X; }; const int px0 = std::max(0, (int)((x0 - 30) * r)), px1 = std::min(F.W, (int)((x0 + W1 + 40) * r)), py0 = std::max(0, (int)((y0 - 30) * r)), py1 = std::min(F.H, (int)((y0 + H1 + 60) * r));
      rows(std::max(0, py1 - py0), [&](int j) { int y = py0 + j; for (int x = px0; x < px1; x++) { unsigned char* o = &F.b[((size_t)y * F.W + x) * 3]; float X = (x + .5f) / r, Y = (y + .5f) / r, sh = 0; for (int k = 0; k < 12; k++) { float an = k * 2.4f, q = sqrtf((k + .5f) / 12) * 9; int i = A(X - 7 + q * cosf(an), Y - 9 + q * sinf(an)); if (i >= 0) sh += L.c[(size_t)i * 4 + 3] / 255.f / 12; } sh *= .55f * in; float al = 0, cr = 0, cg = 0, cb = 0; for (int k = 0; k < 4; k++) { int i = A(X + ((k & 1) - .5f) * .5f / r, Y + ((k >> 1) - .5f) * .5f / r); if (i < 0) continue; float v = L.c[(size_t)i * 4 + 3] / 255.f; al += v / 4; const float g = 1 + (L.n[(size_t)i * 2] * .4f + L.n[(size_t)i * 2 + 1] * .5f) / 8192 * -.35f; cr += T.lin[L.c[(size_t)i * 4]] * v * g / 4; cg += T.lin[L.c[(size_t)i * 4 + 1]] * v * g / 4; cb += T.lin[L.c[(size_t)i * 4 + 2]] * v * g / 4; } al *= in; for (int k = 0; k < 3; k++) { float b = T.lin[o[k]] * (1 - sh), col = (k == 0 ? cr : k == 1 ? cg : cb) * .96f * in; o[k] = T.enc[(int)(clamp(b * (1 - al) + col) * 4096)]; } } });
      F.texts.push_back({c.text, x0, y0, x0 + W1, y0 + H1, tall ? w * .050f : h * .037f}); }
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
    FILE* p = HT_POPEN(cmd, HT_WB); if (!p) { fprintf(stderr, "Cannot start ffmpeg.\n"); return 1; } double t0 = now(), last1 = t0; bool ok = true;
    for (int f = f0; f < f1 && ok; f++) { auto b = frame(f / fps, W).b; ok = fwrite(b.data(), 1, b.size(), p) == b.size(); double t = now(); if (t - last1 > 5 || f == f1 - 1) { last1 = t; int d = f - f0 + 1; printf("picture %d of %d, about %.0f s left\n", d, f1 - f0, (t - t0) / d * (f1 - f - 1)); fflush(stdout); } }
    int r = HT_PCLOSE(p); if (!wav.empty()) remove(wav.c_str()); if (!ok || r) { fprintf(stderr, "ffmpeg stopped early. Is it installed?\n"); return 1; }
    if (!caps.empty()) { string s = out.substr(0, out.find_last_of('.')) + ".srt"; if (FILE* F = fopen(s.c_str(), "wb")) { auto T = [](float x) { char b[32]; int ms = (int)(x * 1000 + .5f); snprintf(b, 32, "%02d:%02d:%02d,%03d", ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000); return string(b); }; int n = 1; float o = f0 / fps, e = f1 / fps; for (auto& c : caps) if (c.b > o && c.a < e) fprintf(F, "%d\n%s --> %s\n%s\n\n", n++, T(std::max(0.f, c.a - o)).c_str(), T(std::min(e, c.b) - o).c_str(), c.text.c_str()); fclose(F); } }
    printf("%s  %.1f s of film in %.0f s\n", out.c_str(), (f1 - f0) / fps, now() - t0); return 0;
  }
  struct Board { int W, H; vector<unsigned char> b; Board(int w, int h) : W(w), H(h), b((size_t)w * h * 3, 245) {} void put(const vector<unsigned char>& p, int w, int h, int X, int Y) { for (int y = 0; y < h && Y + y < H; y++) memcpy(&b[((size_t)(Y + y) * W + X) * 3], &p[(size_t)y * w * 3], (size_t)w * 3); } };
  int sheet(const string& out, int per) {
    const int W = 480, H = ((int)(W * h / w + .5f)) & ~1, g = 10, cols = per; Board B(cols * (W + g) + g, (int)shots.size() * (H + g) + g); draft = true;
    for (size_t i = 0; i < shots.size(); i++) for (int k = 0; k < per; k++) { float u = per == 1 ? .5f : mix(.04f, .97f, (float)k / (per - 1)); B.put(frame(shots[i].start + shots[i].len * u, W).b, W, H, g + k * (W + g), g + (int)i * (H + g)); }
    stbi_write_png(out.c_str(), B.W, B.H, 3, B.b.data(), B.W * 3); printf("%s  one row per shot, %d pictures each\n", out.c_str(), per); return 0;
  }
  int passes(float t, const string& out) {
    const int W = 960, H = ((int)(W * h / w + .5f)) & ~1, g = 12; Board B(3 * (W + g) + g, 2 * (H + g) + g); const int order[6] = {1, 2, 5, 3, 4, 0}; for (int k = 0; k < 6; k++) B.put(frame(t, W, false, order[k]).b, W, H, g + (k % 3) * (W + g), g + (k / 3) * (H + g));
    stbi_write_png(out.c_str(), B.W, B.H, 3, B.b.data(), B.W * 3); printf("%s  top: the pieces, height above the table, print without light. bottom: light on white paper, shadows, the picture\n", out.c_str()); return 0;
  }
  // a picture file with a grid of page units, to read off points for keep(), lasso() and crop()
  int grid(const string& in, const string& out, float width) {
    Pic p = Pic::image(in, width, std::max(1.f, 1400 / width)); const float st = width > 700 ? 100 : 50; for (float x = 0; x < p.W(); x += st) p.line({{x, 0}, {x, p.H()}}, 1.2f, hex("#FF2A2A"), 0); for (float y = 0; y < p.H(); y += st) p.line({{0, y}, {p.W(), y}}, 1.2f, hex("#FF2A2A"), 0); TextStyle s; s.size = st * .22f; for (float x = 0; x < p.W(); x += st) for (float y = 0; y < p.H(); y += st * (x == 0 ? 1 : 2)) { char b[32]; snprintf(b, 32, x == 0 ? "%.0f" : "%.0f,%.0f", x == 0 ? y : x, y); Text q = layout(face("block"), b, x + 4, y + s.size, s); p.fill(shape::rect(q.x0 - 2, q.y0 - 2, q.width() + 4, q.height() + 4), hex("#FFFFFF"), .85f, 0); p.fill(q.all(), hex("#D00000"), 1, 0); }
    vector<unsigned char> b((size_t)p.w * p.h * 3); for (size_t i = 0; i < p.c.size(); i++) { b[i * 3] = (unsigned char)(p.c[i].r * 255); b[i * 3 + 1] = (unsigned char)(p.c[i].g * 255); b[i * 3 + 2] = (unsigned char)(p.c[i].b * 255); } stbi_write_png(out.c_str(), p.w, p.h, 3, b.data(), p.w * 3); printf("%s  shown %.0f units wide, %.0f high. Use Pic::image(path, %.0f) and the numbers of the grid\n", out.c_str(), p.W(), p.H(), width); return 0;
  }
  // looks through the film and reports what a careful editor would mark
  int check() {
    draft = true; const int W = 480, H = ((int)(W * h / w + .5f)) & ~1; const float step = .25f; int bad = 0; auto say = [&](float t, const string& s) { printf("  %6.2f s  %s\n", t, s.c_str()); bad++; }; std::map<string, std::pair<float, float>> seenText; std::map<string, bool> once; auto first = [&](const string& k) { bool f = !once[k]; once[k] = true; return f; }; char b[300]; vector<V> was; string wasKey; float quiet = 0; std::map<string, float> loud; std::map<string, float> looks;
    printf("Checking %s, %.1f s\n", title.c_str(), seconds()); for (float t = 0; t < seconds(); t += step) {
      const Shot& S = shots[shotAt(t)]; const string sn = S.name; const float lt = t - S.start; const bool joining = S.joinLen > 0 && lt < S.joinLen; Table T(W, H, w, h); set(T, t, W, false); vector<int> ids; auto px = T.press(0, &ids); Frame F; F.W = W; F.H = H; F.b = px; F.texts = T.texts; captions(F, t); const float mx = w * safe - 1, my = h * safe - 1; const bool settled = lt > .5f && !joining;
      for (size_t i = 0; i < F.texts.size(); i++) { auto& q = F.texts[i]; string key = sn + "|" + q.text; if (q.x1 < 0 || q.y1 < 0 || q.x0 > w || q.y0 > h) continue; if (seenText.count(key)) seenText[key].second = t + step; else seenText[key] = {t, t + step}; if (settled && (q.x0 < mx * .5f || q.y0 < my * .5f || q.x1 > w - mx * .5f || q.y1 > h - my * .5f) && first("m" + key)) { snprintf(b, 300, "[%s] text \"%.40s\" is too close to the edge or cut off", sn.c_str(), q.text.c_str()); say(t, b); } if (q.size < std::min(w, h) * .024f && first("s" + key)) { snprintf(b, 300, "[%s] text \"%.40s\" is too small for a phone (%.0f, use %.0f or more)", sn.c_str(), q.text.c_str(), q.size, std::min(w, h) * .024f); say(t, b); } }
      // the parts people must see
      vector<int> area(T.ps.size(), 0); for (int i : ids) if (i >= 0 && i < (int)area.size()) area[i]++; int visible = 0; for (int a : area) visible += a > 60; if (visible > 26 && settled && first("n" + sn)) { snprintf(b, 300, "[%s] %d pieces are visible. The eye does not know where to go: take some away or make them parts of the background", sn.c_str(), visible); say(t, b); }
      const auto E = T.eye(); for (size_t i = 0; i < T.ps.size(); i++) { auto& p = T.ps[i]; if (p.q->hero_ && settled) { int all = 0, free = 0, out = 0; for (int gy = 0; gy < 24; gy++) for (int gx = 0; gx < 24; gx++) { float x = p.W * (gx + .5f) / 24, y = p.H * (gy + .5f) / 24; int cx = (int)((x + p.off) / p.d->W * p.d->cw), cy = (int)((y + p.off) / p.d->H * p.d->ch); if (cx < 0 || cy < 0 || cx >= p.d->cw || cy >= p.d->ch || !p.d->coarse[(size_t)cy * p.d->cw + cx]) continue; if (p.q->half_ && x * p.q->hx + y * p.q->hy < p.q->hc) continue; all++; V2 s = T.onPage(p.m({x, y, p.flat ? 0.f : Table::grid(p, x, y).x})); int X = (int)(s.x * W / w), Y = (int)(s.y * H / h); if (X < 0 || Y < 0 || X >= W || Y >= H) { out++; continue; } int id = ids[(size_t)Y * W + X]; free += id == (int)i || id == p.parentIx || (id >= 0 && T.ps[id].parentIx == (int)i); } if (all > 8 && free < (all - out) * .62f && first("h" + sn + std::to_string(i))) { snprintf(b, 300, "[%s] other pieces cover %.0f%% of the main part%s%s. Move them to its edge", sn.c_str(), 100.f * (all - out - free) / std::max(1, all - out), p.q->name.empty() ? "" : " ", p.q->name.c_str()); say(t, b); } if (all > 8 && out > all * .55f && first("g" + sn + std::to_string(i))) { snprintf(b, 300, "[%s] most of the main part%s%s is outside the picture", sn.c_str(), p.q->name.empty() ? "" : " ", p.q->name.c_str()); say(t, b); } }
        float need = T.zoom * p.q->scale_; if (area[i] > 1500 && p.d->res < need * .42f && first("r" + sn + std::to_string(i))) { snprintf(b, 300, "[%s] piece %d%s%s is blown up too much (%.1f pixels per unit for a zoom of %.1f). Make its Pic with a bigger res", sn.c_str(), (int)i, p.q->name.empty() ? "" : " ", p.q->name.c_str(), p.d->res, need); say(t, b); } } (void)E;
      // movement: something must happen, but not everything at once
      vector<V> is; for (auto& p : T.ps) is.push_back(p.q->cam ? V{} : p.m({p.W * .9f, p.H * .1f, 0})); string key = sn + std::to_string(T.ps.size()); int moving = 0; if (key == wasKey) for (size_t i = 0; i < is.size(); i++) moving += len(is[i] - was[i]) > 9; if (moving > 12 && !joining && first("v" + sn)) { snprintf(b, 300, "[%s] %d pieces move at the same time. Let them take turns", sn.c_str(), moving); say(t, b); } char ck[80]; snprintf(ck, 80, "%.0f %.0f %.3f %.1f %.1f", T.cx, T.cy, T.zoom, T.tilt, T.lamp.from); static string wasCam; if (key == wasKey && !moving && wasCam == ck) quiet += step; else quiet = 0; wasCam = ck; was = is; wasKey = key; if (quiet > 1.4f && first("q" + sn)) { snprintf(b, 300, "[%s] nothing has moved for %.1f s, not even the camera", sn.c_str(), quiet); say(t, b); }
      // colour and light
      double sat = 0, dark = 0, lum = 0; const size_t N = (size_t)W * H; std::map<int, int> hues; for (size_t i = 0; i < N; i++) { float r = px[i * 3] / 255.f, g = px[i * 3 + 1] / 255.f, bl = px[i * 3 + 2] / 255.f, mx1 = std::max(r, std::max(g, bl)), mn = std::min(r, std::min(g, bl)), s = mx1 > .02f ? (mx1 - mn) / mx1 : 0; lum += .3f * r + .59f * g + .11f * bl; dark += mx1 < .16f; if (s > .62f && mx1 > .35f) { sat++; float d = mx1 - mn, hu = mx1 == r ? (g - bl) / d : mx1 == g ? 2 + (bl - r) / d : 4 + (r - g) / d; hues[(int)floorf((hu < 0 ? hu + 6 : hu))]++; } } sat /= N; dark /= N; lum /= N; int many = 0; for (auto& q : hues) many += q.second > N * .025f;
      if (settled) { if (sat > .34 && first("c" + sn)) { snprintf(b, 300, "[%s] %.0f%% of the picture is loud colour. One red thing is stronger than a red page", sn.c_str(), sat * 100); say(t, b); } if (many > 2 && first("k" + sn)) { snprintf(b, 300, "[%s] %d loud colours at once. Keep one, turn the others into dull paper", sn.c_str(), many); say(t, b); } if (dark > .58 && first("d" + sn)) { snprintf(b, 300, "[%s] %.0f%% of the picture is black. Paper needs light: raise Lamp::power or put a light sheet below", sn.c_str(), dark * 100); say(t, b); } if (lum > .80 && first("l" + sn)) { snprintf(b, 300, "[%s] almost everything is pale paper. The picture needs a big dark piece", sn.c_str()); say(t, b); } } }
    for (auto& q : seenText) { string s = q.first.substr(q.first.find('|') + 1); int words = 1; for (char c : s) words += c == ' '; float need = .7f + words * .28f, on = q.second.second - q.second.first; if (on + step < need) { snprintf(b, 300, "text \"%.40s\" is on screen for about %.1f s, people need %.1f s", s.c_str(), on, need); say(q.second.first, b); } }
    if (bad) printf("%d things to look at. Not every note is a mistake, but look at each one.\n", bad); else printf("Nothing to fix.\n"); return 0;
  }
};
}  // namespace ht
