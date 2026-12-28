// Joins the finished parts of a film into one MP4. Needs ffmpeg and ffprobe on the PATH.
//   join check film.txt | join draft film.txt | join sheet film.txt sheet.png | join render film.txt
// The lines of film.txt are explained in references/joining.md.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
namespace fs = std::filesystem;
using std::string;

struct Info { int w = 0, h = 0; double fps = 0, dur = 0; bool video = false, audio = false; };
struct Part { string file; double in = 0, out = -1, gain = 0; string join = "cut"; double jd = 0; Info i; double len = 0, start = 0; };
struct Track { string kind, file; double at = 0, level = 0; };
struct Film { int w = 1920, h = 1080; double fps = 24, loud = -14; string out = "film.mp4"; fs::path dir; std::vector<Part> parts; std::vector<Track> tracks; double len = 0; };

static string q(const string& s) { return "\"" + s + "\""; }
static string num(double v) { char b[40]; std::snprintf(b, sizeof b, "%.6g", v); return b; }
static string clock_(double t) { char b[40]; int m = int(t / 60); std::snprintf(b, sizeof b, "%d:%06.3f", m, t - m * 60); return b; }
static string run(const string& cmd, int* code = nullptr) {
#ifdef _WIN32
  FILE* p = _popen(("\"" + cmd + " 2>&1\"").c_str(), "r");
#else
  FILE* p = popen((cmd + " 2>&1").c_str(), "r");
#endif
  string s; if (!p) { if (code) *code = 1; return s; }
  char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, p)) > 0) s.append(b, n);
#ifdef _WIN32
  int c = _pclose(p);
#else
  int c = pclose(p);
#endif
  if (code) *code = c; return s;
}
[[noreturn]] static void stop(const string& m) { std::cerr << "STOP: " << m << "\n"; std::exit(1); }
static void ff(const string& args, const string& what) { int c; string o = run("ffmpeg -hide_banner -y -loglevel error " + args, &c); if (c) stop("ffmpeg could not finish: " + what + "\n" + o); }

static Info probe(const string& f) {
  Info i; std::istringstream s(run("ffprobe -v error -show_entries stream=codec_type,width,height,avg_frame_rate:format=duration -of default=nw=1 " + q(f)));
  string l, type; while (std::getline(s, l)) { while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); auto e = l.find('='); if (e == string::npos) continue; string k = l.substr(0, e), v = l.substr(e + 1);
    if (k == "codec_type") { type = v; if (v == "video") i.video = true; if (v == "audio") i.audio = true; }
    else if (k == "width" && type == "video") i.w = std::atoi(v.c_str()); else if (k == "height" && type == "video") i.h = std::atoi(v.c_str());
    else if (k == "avg_frame_rate" && type == "video") { double a = std::atof(v.c_str()), b = 1; auto d = v.find('/'); if (d != string::npos) b = std::atof(v.c_str() + d + 1); if (b > 0) i.fps = a / b; }
    else if (k == "duration" && v != "N/A") i.dur = std::atof(v.c_str()); }
  return i;
}
// Loudness of a file in LUFS, -99 when it is silent or has no sound.
static double loudness(const string& f, double in = 0, double len = -1) {
  string o = run("ffmpeg -hide_banner -nostats " + (in > 0 ? "-ss " + num(in) + " " : string()) + (len > 0 ? "-t " + num(len) + " " : string()) + "-i " + q(f) + " -vn -af ebur128 -f null -");
  auto p = o.rfind("I:"); if (p == string::npos) return -99; double v = std::atof(o.c_str() + p + 2); return v < -65 ? -99 : v;
}

static Film read(const string& path) {
  std::ifstream f(path); if (!f) stop("cannot open " + path); Film m; m.dir = fs::path(path).parent_path(); string line; int n = 0; string nj = "cut"; double nd = 0;
  auto at = [&](const string& p) { fs::path x(p); return (x.is_absolute() ? x : m.dir / x).generic_string(); };
  while (std::getline(f, line)) { n++; auto h = line.find('#'); if (h != string::npos && (h == 0 || line[h - 1] == ' ' || line[h - 1] == '\t')) line = line.substr(0, h);
    // words, with "quoted names" allowed
    std::vector<string> w; string c; bool quote = false, any = false; for (char ch : line) { if (ch == '"') { quote = !quote; any = true; } else if (!quote && std::isspace((unsigned char)ch)) { if (any) w.push_back(c); c.clear(); any = false; } else { c += ch; any = true; } } if (any) w.push_back(c);
    if (w.empty()) continue; const string& k = w[0]; auto need = [&](size_t a) { if (w.size() <= a) stop("line " + std::to_string(n) + " of film.txt is too short: " + line); };
    if (k == "size") { need(1); if (std::sscanf(w[1].c_str(), "%dx%d", &m.w, &m.h) != 2) stop("size must look like 1920x1080"); }
    else if (k == "fps") { need(1); m.fps = std::atof(w[1].c_str()); } else if (k == "out") { need(1); m.out = at(w[1]); } else if (k == "loudness") { need(1); m.loud = std::atof(w[1].c_str()); }
    else if (k == "join") { need(1); nj = w[1]; nd = w.size() > 2 ? std::atof(w[2].c_str()) : (nj == "dissolve" ? .5 : nj == "dip" ? .4 : 0); if (nj != "cut" && nj != "dissolve" && nj != "dip") stop("line " + std::to_string(n) + ": a join is cut, dissolve or dip"); if (nj == "cut") nd = 0; }
    else if (k == "part") { need(1); Part p; p.file = at(w[1]); int got = 0; for (size_t i = 2; i < w.size(); i++) { if (w[i] == "gain") { need(i + 1); p.gain = std::atof(w[++i].c_str()); } else if (got++ == 0) p.in = std::atof(w[i].c_str()); else p.out = std::atof(w[i].c_str()); } p.join = nj; p.jd = m.parts.empty() ? 0 : nd; nj = "cut"; nd = 0; m.parts.push_back(p); }
    else if (k == "voice" || k == "music" || k == "hit") { need(1); Track t; t.kind = k; t.file = at(w[1]); if (w.size() > 2) t.at = std::atof(w[2].c_str()); t.level = w.size() > 3 ? std::atof(w[3].c_str()) : (k == "music" ? -14 : k == "hit" ? -6 : 0); m.tracks.push_back(t); }
    else stop("line " + std::to_string(n) + ": I do not know the word '" + k + "'"); }
  if (m.parts.empty()) stop("film.txt has no part"); if (m.fps <= 0) stop("fps must be a number like 24");
  double t = 0; for (auto& p : m.parts) { if (!fs::exists(p.file)) stop("missing file: " + p.file); p.i = probe(p.file); if (!p.i.video) stop("no picture in " + p.file); if (p.out < 0 || p.out > p.i.dur) p.out = p.i.dur; p.len = std::round((p.out - p.in) * m.fps) / m.fps; if (p.len <= p.jd) stop("the part is shorter than its join: " + p.file); p.jd = std::round(p.jd * m.fps) / m.fps; p.start = t - p.jd; t = p.start + p.len; }
  m.len = t; for (auto& k : m.tracks) if (!fs::exists(k.file)) stop("missing file: " + k.file); return m;
}

static int check(const Film& m) {
  int bad = 0; auto note = [&](const string& s) { std::cout << "  look: " << s << "\n"; bad++; };
  std::cout << m.w << "x" << m.h << ", " << num(m.fps) << " pictures per second, " << m.parts.size() << " parts, film length " << clock_(m.len) << "\n";
  for (size_t k = 0; k < m.parts.size(); k++) { auto& p = m.parts[k]; std::cout << (k + 1) << ". starts " << clock_(p.start) << ", " << num(p.len) << " s, " << (k ? p.join + (p.jd > 0 ? " " + num(p.jd) + " s" : "") : string("first part")) << ", " << p.i.w << "x" << p.i.h << " at " << num(std::round(p.i.fps * 1000) / 1000) << ", " << fs::path(p.file).filename().string() << "\n";
    if (p.i.w != m.w || p.i.h != m.h) note(std::fabs(double(p.i.w) / p.i.h - double(m.w) / m.h) > .01 ? "another shape than the film: black bars will appear" : "another size: it will be scaled, render it at the film size for a sharp picture");
    if (std::fabs(p.i.fps - m.fps) > .02) note("other pictures per second: movement will stutter, render this part again at " + num(m.fps));
    if (!p.i.audio) note("no sound in this part"); if (p.len < 1.5) note("very short part"); }
  for (auto& t : m.tracks) { Info i = probe(t.file); std::cout << t.kind << ": " << clock_(t.at) << " to " << clock_(t.at + i.dur) << ", " << fs::path(t.file).filename().string() << "\n"; if (!i.audio) note("no sound in this file"); if (t.kind == "voice" && t.at + i.dur > m.len + .05) note("the voice is longer than the film"); }
  std::cout << (bad ? std::to_string(bad) + " thing(s) to look at" : string("Nothing to fix")) << "\n"; return bad;
}

static string inputs(const Film& m) { string s; for (auto& p : m.parts) s += (p.in > 0 ? "-ss " + num(p.in) + " " : string()) + "-t " + num(p.len + .2) + " -i " + q(p.file) + " "; return s; }

static void sound(const Film& m, const string& wav) {
  std::cout << "Sound: measuring the parts ...\n" << std::flush; string in = inputs(m), g; size_t n = m.parts.size(); const string fmt = "aresample=48000,aformat=sample_fmts=fltp:channel_layouts=stereo";
  for (size_t k = 0; k < n; k++) { auto& p = m.parts[k]; string a = "[a" + std::to_string(k) + "]"; double L = p.i.audio ? loudness(p.file, p.in, p.len) : -99;
    if (L < -90) g += "anullsrc=r=48000:cl=stereo,atrim=0:" + num(p.len) + ",aformat=sample_fmts=fltp" + a + ";";
    else { double up = std::fmin(-20 - L, 12) + p.gain; g += "[" + std::to_string(k) + ":a]asetpts=PTS-STARTPTS," + fmt + ",volume=" + num(up) + "dB,apad,atrim=0:" + num(p.len) + ",afade=t=in:d=0.008,afade=t=out:st=" + num(p.len - .008) + ":d=0.008" + a + ";"; } }
  string cur = "[a0]"; for (size_t k = 1; k < n; k++) { string b = "[a" + std::to_string(k) + "]", o = "[j" + std::to_string(k) + "]"; g += cur + b + (m.parts[k].jd > 0 ? "acrossfade=d=" + num(m.parts[k].jd) + ":c1=qsin:c2=qsin" : string("concat=n=2:v=0:a=1")) + o + ";"; cur = o; }
  int idx = int(n); std::vector<string> extra, voices; for (auto& t : m.tracks) { string o = "[t" + std::to_string(idx) + "]"; double L = t.kind == "hit" ? -99 : loudness(t.file); double vol = t.kind == "voice" ? (L < -90 ? 0 : -16 - L) + t.level : t.kind == "music" ? (L < -90 ? 0 : -16 - L) + t.level : t.level;
    in += (t.kind == "music" ? "-stream_loop -1 " : string()) + "-i " + q(t.file) + " "; string ms = std::to_string(int(std::lround(t.at * 1000))); g += "[" + std::to_string(idx) + ":a]" + fmt + ",volume=" + num(vol) + "dB,adelay=" + ms + ":all=1,apad,atrim=0:" + num(m.len) + (t.kind == "music" ? ",afade=t=in:st=" + num(t.at) + ":d=0.4,afade=t=out:st=" + num(std::fmax(0, m.len - 2)) + ":d=2" : string()) + o + ";"; (t.kind == "voice" ? voices : extra).push_back(o); if (t.kind == "music") { /* goes down under the voice below */ } idx++; }
  int bed = 1; string mix = cur; for (auto& e : extra) { mix += e; bed++; } g += mix + (bed > 1 ? "amix=inputs=" + std::to_string(bed) + ":normalize=0:duration=longest" : string("anull")) + "[bed];";
  if (voices.empty()) g += "[bed]atrim=0:" + num(m.len) + "[out]";
  else { string v; for (auto& x : voices) v += x; g += v + (voices.size() > 1 ? "amix=inputs=" + std::to_string(voices.size()) + ":normalize=0," : string("anull,")) + "asplit=2[key][say];[bed][key]sidechaincompress=threshold=0.02:ratio=5:attack=25:release=420:makeup=1[low];[low][say]amix=inputs=2:normalize=0,atrim=0:" + num(m.len) + "[out]"; }
  ff(in + "-filter_complex " + q(g) + " -map \"[out]\" -c:a pcm_f32le " + q(wav), "sound");
}

static void picture(const Film& m, const string& wav, const string& out, bool draft) {
  int W = m.w, H = m.h; if (draft) { double s = 640.0 / std::fmax(m.w, m.h) * (m.w >= m.h ? 1 : 1.2); W = int(m.w * s / 2) * 2; H = int(m.h * s / 2) * 2; }
  string g, wh = num(W) + ":" + num(H), F = num(m.fps); size_t n = m.parts.size();
  for (size_t k = 0; k < n; k++) g += "[" + std::to_string(k) + ":v]setpts=PTS-STARTPTS,fps=" + F + ",scale=" + wh + ":force_original_aspect_ratio=decrease:flags=lanczos,pad=" + wh + ":-1:-1,setsar=1,format=yuv420p,tpad=stop_mode=clone:stop_duration=1,trim=end_frame=" + std::to_string(std::lround(m.parts[k].len * m.fps)) + ",setpts=PTS-STARTPTS,fps=" + F + "[v" + std::to_string(k) + "];";
  string cur = "[v0]"; double t = m.parts[0].len; for (size_t k = 1; k < n; k++) { auto& p = m.parts[k]; string b = "[v" + std::to_string(k) + "]", o = "[w" + std::to_string(k) + "]"; if (p.jd > 0) { g += cur + b + "xfade=transition=" + (p.join == "dip" ? "fadeblack" : "fade") + ":duration=" + num(p.jd) + ":offset=" + num(t - p.jd) + ",fps=" + F + o + ";"; t += p.len - p.jd; } else { g += cur + b + "concat=n=2:v=1:a=0,fps=" + F + o + ";"; t += p.len; } cur = o; }
  g += cur + "null[vout]"; double L = loudness(wav); double up = L < -90 ? 0 : m.loud - L;
  std::cout << "Picture: writing " << out << " ...\n" << std::flush;
  ff(inputs(m) + "-i " + q(wav) + " -filter_complex " + q(g) + " -map \"[vout]\" -map " + std::to_string(n) + ":a -af " + q("volume=" + num(up) + "dB,alimiter=limit=0.84:level=0:attack=3:release=60,aresample=48000") + (draft ? " -c:v libx264 -preset ultrafast -crf 26" : " -c:v libx264 -preset slow -crf 15") + " -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a aac -b:a 320k -movflags +faststart -t " + num(m.len) + " " + q(out), "picture");
}

static double stamp(const string& s) { int h = 0, m = 0, c = 0, ms = 0; char d; std::sscanf(s.c_str(), "%d:%d:%d%c%d", &h, &m, &c, &d, &ms); return h * 3600 + m * 60 + c + ms / 1000.0; }
static string stamp(double t) { long ms = std::lround(std::fmax(0, t) * 1000); char b[32]; std::snprintf(b, sizeof b, "%02ld:%02ld:%02ld,%03ld", ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000); return b; }
static void captions(const Film& m) {
  std::ostringstream o; int n = 0; for (auto& p : m.parts) { fs::path s = fs::path(p.file).replace_extension(".srt"); std::ifstream f(s); if (!f) continue; string l; while (std::getline(f, l)) { auto a = l.find("-->"); if (a == string::npos) continue; double t0 = stamp(l) - p.in, t1 = stamp(l.substr(l.find_first_not_of(' ', a + 3))) - p.in; string text; while (std::getline(f, l)) { while (!l.empty() && l.back() == '\r') l.pop_back(); if (l.empty()) break; text += l + "\n"; } if (t1 <= 0 || t0 >= p.len) continue; o << ++n << "\n" << stamp(p.start + std::fmax(0, t0)) << " --> " << stamp(p.start + std::fmin(p.len, t1)) << "\n" << text << "\n"; } }
  if (n) { fs::path s = fs::path(m.out).replace_extension(".srt"); std::ofstream(s) << o.str(); std::cout << n << " captions in " << s.generic_string() << "\n"; }
}

static void sheet(const Film& m, const string& png) {
  if (m.parts.size() < 2) stop("one part has no join"); fs::path tmp = fs::path(png).parent_path() / "join_tmp"; fs::create_directories(tmp); int n = 0; double f1 = 1 / m.fps;
  for (size_t k = 1; k < m.parts.size(); k++) for (int s = 0; s < 6; s++) { auto& p = m.parts[s < 3 ? k - 1 : k]; double t = s < 3 ? p.in + p.len - (s == 0 ? .6 : s == 1 ? .3 : 1.5 * f1) : p.in + (s == 3 ? 0 : s == 4 ? .3 : .6); char b[32]; std::snprintf(b, sizeof b, "%03d.png", n++);
    ff("-ss " + num(std::fmax(0, t)) + " -i " + q(p.file) + " -frames:v 1 -vf " + q("scale=360:-2:flags=area,pad=iw+(" + string(s == 3 ? "24" : "0") + "):ih:" + (s == 3 ? "24" : "0") + ":0:color=0xCCFF00,scale=360:" + num(std::lround(360.0 * m.h / m.w / 2) * 2)) + " " + q((tmp / b).generic_string()), "picture at a join"); }
  ff("-framerate 1 -i " + q((tmp / "%03d.png").generic_string()) + " -frames:v 1 -update 1 -vf " + q("tile=6x" + std::to_string(m.parts.size() - 1) + ":padding=4:margin=4:color=0x202020") + " " + q(png), "sheet"); fs::remove_all(tmp);
  std::cout << "One row per join: three pictures before it, three after it (green bar). " << png << "\n";
}

int main(int c, char** v) {
  if (c < 3) { std::cout << "join check film.txt | join draft film.txt | join sheet film.txt sheet.png | join render film.txt\n"; return 1; }
  if (run("ffprobe -version").find("ffprobe version") == string::npos) stop("ffmpeg and ffprobe are not installed or not on the PATH");
  string cmd = v[1]; Film m = read(v[2]);
  if (cmd == "check") return check(m) ? 2 : 0;
  if (cmd == "sheet") { sheet(m, c > 3 ? v[3] : "joins.png"); return 0; }
  if (cmd != "draft" && cmd != "render") stop("unknown command " + cmd);
  check(m); fs::path o(m.out); if (cmd == "draft") o = o.parent_path() / (o.stem().string() + "_draft.mp4"); string wav = (o.parent_path() / (o.stem().string() + "_mix.wav")).generic_string();
  sound(m, wav); picture(m, wav, o.generic_string(), cmd == "draft"); fs::remove(wav); if (cmd == "render") captions(m);
  Info i = probe(o.generic_string()); std::cout << "Done: " << o.generic_string() << ", " << i.w << "x" << i.h << ", " << num(i.dur) << " s (planned " << num(m.len) << "), " << num(loudness(o.generic_string())) << " LUFS\n"; return std::fabs(i.dur - m.len) > .1 ? 2 : 0;
}
