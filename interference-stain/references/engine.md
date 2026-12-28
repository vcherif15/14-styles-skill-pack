# Engine: every call you need

Header-only C++17 in `engine/`. No libraries. Build with `bash tools/build.sh my-film/film.cpp` (Windows PowerShell: `tools/build.ps1`), which makes the program `film` next to it. The code is commented; open a header when you need more than this page.

## Contents
1. A film · 2. Commands · 3. A look through the microscope · 4. Dyes and stuff · 5. Beads, threads, hairs · 6. Closed bodies · 7. Fields and tissue · 8. The page and type · 9. Time · 10. Speed

## 1. A film
```cpp
#include "film.hpp"
using namespace ht;
int main(int argc, char** argv) {
  Film film("Title", 1920, 1080, 24);                       // page size in units, frames per second. Tall: 1080, 1920
  film.background = hex("#FFF6DE"); film.captionBar = hex("#2B2620"); film.captionInk = hex("#FFF9EA");
  static Font label(font("BarlowSemiCondensed-SemiBold.ttf")); static Optics eye;   // static: shots run after this block ends. One Optics for the whole film
  film.shot("hook", 3.0f, [=](Page& p, float t, float u) { /* t: seconds in the shot, u: 0..1 */ });
  film.shot("next", 4.5f, [=](Page& p, float t, float u) { }, Join::Blur, .6f);     // Cut (default), Blur, Fade, Scan
  film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf"); film.caption(0.2f, 2.8f, "First line");   // also saved as .srt
  film.sound = [&](Mix& m) { m.add(sfx::underwater(film.seconds()), 0); };          // see sound.md
  film.preview = {1.5f, 14, 27};                            // the three pictures for stop 3
  return film.run(argc, argv);
}
```
Capture by value (`[=]`). A shot must depend only on `t`: no `rand()`, no counters, nothing kept between frames. Use `rnd(id)` for chance.

## 2. Commands
| Command | Does |
|---|---|
| `film info` | list of shots with times |
| `film still 4.2 a.png` | one picture at full size. `--scale .5` smaller, `--draft` coarser and about four times as fast |
| `film sheet sheet.png --per 3` | contact sheet, one row per shot |
| `film passes 4.2 p.png` | light path, relief, dye 1, dye 2, own colour, picture. Also prints notes |
| `film check` | text off the page, overlaps, too short on screen, empty pictures, too much dye, relief too hard, nothing in focus, flicker, shots where nothing moves |
| `film previews folder` | the three pictures |
| `film sound out.wav` | only the sound |
| `film render out.mp4` | the film. `--from 3 --to 6` a part, `--scale .5` a quick look, `--crf 17` quality, `--silent` |

Long renders: run them in the background and look at the progress lines. `HT_THREADS=8` leaves processor cores free. In a cloud workspace with few cores render parts with `--silent`, join them with ffmpeg (`-f concat -safe 0 -i list.txt -c copy`) and add the sound from `film sound`:
`ffmpeg -i joined.mp4 -i out.wav -c:v copy -af loudnorm=I=-14:TP=-1.5:LRA=11 -ar 48000 -c:a aac -b:a 256k out.mp4`

## 3. A look through the microscope
```cpp
observe(p, t, [&](Slide& s, float t) {
  s.view = {0, 0, 120, 0, 0};                // middle x, y; height of the field in um; turn in degrees; focus = the z that is sharp
  s.depth = 3; s.blur = .5f;                 // thickness of the sharp layer in um; how fast things get soft outside it
  /* put things on the slide */
}, eye);
```
x goes right, y up, z towards the eye. `s.toPage(V)` gives a page point for pointers, `s.fromPage(X, Y)` the way back, `s.um()` page units per um.
`Optics`: `first second own light relief from bias colour dyeStrength uneven dust grain vignette see`. Fade the dyes in with `dyeStrength`, the whole slide with `see`.
`scaleBar(p, label, 20, s_high, 90, 985, ink, u)`: 20 um, for a field s_high um high. Give it the same number as `view.high`. `slideLabel(p, font, {"Name", "stain", "year"}, x, y)`.

## 4. Dyes and stuff
`dye::` eosin methyleneBlue haematoxylin safranin fastGreen lugol iodine carmine crystalViolet neutralRed toluidineBlue · own colours: chlorophyll carotene · none. Your own: `Dye::peaks("name", {{517, 15, 1}, {490, 17, .4f}})` with wavelength in nm, width, strength.
`Stuff{path, a, b, c, dark}` per um: index difference to its surroundings, first dye, second dye, own colour, black. Ready: `stuff::` plasma nucleus nucleolus chromosome membrane wall mucus vacuole oil starch silica crystal hair. `.dyed(a, b, c)` sets the dyes, `* k` and `+` work.
Things inside a body are added to it. So the path of a kernel is its difference to the plasma, and a hole has negative path and negative dye: `stuff::vacuole().dyed(-.04f)`.

## 5. Beads, threads, hairs
```cpp
s.bead({x, y, z}, r, stuff);                 s.bead(c, r, stuff, 2);          // 4th value: soft edge in um, for slime and clouds
s.strand(points, r, stuff);                  s.strand(points, [](float u) { return 1 - .8f * u; }, stuff);   // thickness along the thread
s.ring(c, r, width, stuff, .6f, 30);         // oval, turned
s.cilium(base, outwards, beat, length, phase, stuff, width);                  // one hair. phase 0..1 is one beat
s.flagellum(root, dir, length, amp, waves, hz, stuff, width);
s.debris(400, seed, {.6f, .15f, 0});         // loose things at every depth, with a drift in um per second
s.airBubble(c, r);
V p = home + Slide::brown(id, t, .4f);       // jitter
```
## 6. Closed bodies
A body is a distance function: negative inside. The engine marches down through it and measures the real thickness, also with holes and folds.
```cpp
s.body([=](V q) { return solid::melt(solid::ellipsoid(q, {30, 12, 9}), solid::sphere(q - V{26, 6, 0}, 8), 6); }, {-32, -14, -10}, {36, 16, 10},   // the box around it, as tight as you can
       stuff::plasma().dyed(.04f), stuff::membrane().dyed(.02f, .1f), .5f,                                 // inside, skin, thickness of the skin in um
       [](V front, float thick, float x, float y) { return Stuff{.01f * sinf(x * 3)}; });                  // optional: something extra per place, for example ribs
```
Forms: `solid::sphere ellipsoid box cylinder cone torus rod plane lathe board`, joined with `std::min`, `solid::melt(a, b, k)`, `solid::cut`, `cutSoft`; `mirrorX twist around`, `rotX rotY rotZ`. `Tube` for worms, tentacles, stalks: `static`-free, build it per frame: `Tube body(points, r0, r1); s.body([=](V q) { return body(q); }, ...)`.
Turned bodies (bells, eggs, vases) are much faster as `static Turned bell({{0, 0}, {5, 2}, {9, 14}, {0, 20}});` and `bell(q)`.
If you bend or scale space, multiply the distance by .6 to .9. A wavy membrane is `d - .4f * sinf(3 * angle + t)`.

## 7. Fields and tissue
```cpp
s.field([&](float x, float y) { Stuff q; q.path = ...; q.a = ...; return q; }, x0, y0, x1, y1, z);   // absolute values: path in um, not per um
s.plate({{0, 0}, {20, 4}, {16, 18}}, 5, 2, stuff::crystal());                                       // outline, thickness, width of the slanted edge
static Tissue skin = Tissue::loose(x0, y0, x1, y1, size, jitter, seed), root = Tissue::files(x0, y0, x1, y1, wide, shortest, longest, seed);
auto c = skin.at(x, y);                      // c.id, c.wall (um to the wall), c.mid; skin.seed[i] are the middles
```
Steps in a field give hard relief. Round them: `smooth(0, 1.2f, d)`, `1 - expf(-d)`.

## 8. The page and type
Drawn after `observe`, from back to front.
```cpp
p.fill(shape, ink, see);   p.line({{x1, y1}, {x2, y2}}, 5, ink, u);   p.image("a.png", x, y, w, h);   p.clip(shape); p.noClip();
TextStyle st; st.size = 60; st.align = Align::Center; st.maxWidth = 900; st.turn = -2;
p.text(label, "word", x, baselineY, st, ink);   p.textIn(label, "word", x, y, st, part(t, .3f, .8f), ink, 0);   // 0 rise, 1 pop, 2 typed
p.label(label, "nucleus", x, y, st, bar, ink, u);           // text on a bar with even padding
V2 at; /* inside observe: at = s.toPage({4, 2, 0}); after it: */ p.pointer(label, "nucleus", at, {at.x + 160, at.y - 180}, 50, ink, u);
```
Shapes: `shape::rect round circle ellipse ring burst arcBand poly line curve arrow cut torn`, y goes down. Other scripts (Devanagari, Arabic, Thai) need letters joined by rules this engine does not know: make such words as a picture, or keep them for the captions file.

## 9. Time
`part(t, start, length)` gives 0..1. Wrap it: `easeOut easeIn easeInOut overshoot spring`. `mix(a, b, x)`, `smooth(a, b, x)`, `remap`.

## 10. Speed
A 1080p picture takes about 1.5 to 3 seconds on a 14 thread computer. `--draft` skips the double resolution. What costs time are closed bodies: keep their boxes tight, use `Turned` for round ones, wrap slow ones in `Fast` (measure once per frame on a grid, exact only near the surface: `static Fast f; f.build(form, lo, hi);` then `f(q)`), and make far, blurred things as soft beads instead of bodies. Thousands of beads and threads cost almost nothing.
