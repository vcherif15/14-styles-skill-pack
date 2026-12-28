# Engine: every call you need

Header-only C++17 in `engine/`. No libraries. Build with `bash tools/build.sh my-film/film.cpp` (Windows PowerShell: `powershell -ExecutionPolicy Bypass -File tools/build.ps1 my-film/film.cpp`), which makes the program `film` next to it. The code of the engine is short and commented; open a header when you need more than this page.

## Contents
1. A film · 2. Commands · 3. Inks and recipes · 4. The page · 5. Grain · 6. Pictures and photos · 7. Solid forms and light · 8. Shapes · 9. Type · 10. Time · 11. Speed

## 1. A film
```cpp
#include "film.hpp"
using namespace ht;
enum { PINK, TEAL, YELLOW };                             // names for the drums, in the order of the list below
int main(int argc, char** argv) {
  Film film("Title", 1920, 1080, 24);                    // page size in units, frames per second. Tall: 1080, 1920
  film.look.paper = hex("#F7F1E1");
  film.look.drums = {riso("Fluorescent Pink"), riso("Teal"), riso("Yellow")};      // own colour: drum("My ink", "#5533AA")
  film.look.drums[TEAL].slipX = 2.2f; film.look.drums[TEAL].slipY = -1.4f;          // also turn, wear
  film.drawings = 12;                                    // drawings per second, the normal value
  static Font loud(font("Anton-Regular.ttf"));           // fonts are static: shots run after this block ends
  film.shot("hook", 3.0f, [=](Page& p, float t, float u) { /* t: seconds in the shot, u: 0..1 */ });
  film.shot("next", 4.5f, [=](Page& p, float t, float u) { }, Join::Drums, .5f);   // Cut (default), Drums, Sweep, Grain
  film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf"); film.caption(0.2f, 2.8f, "First line");   // also saved as .srt
  film.sound = [&](Mix& m) { m.add(sfx::thump(), film.start("next")); };       // see sound.md
  film.preview = {1.5f, 14, 27};                         // the three pictures for stop 3
  return film.run(argc, argv);
}
```
Capture by value (`[=]`), make fonts, meshes and photos `static`. A shot must depend only on `t`: no `rand()`, no counters, nothing kept between frames. Use `rnd(id)` for chance. Then any frame can be drawn alone and looks the same every time. `p.drawing` is the number of the drawing, if something should change from print to print.

## 2. Commands
| Command | Does |
|---|---|
| `film info` | list of shots with times |
| `film inks chart.png` | every ink in ten steps, every overlap, with colour codes |
| `film still 4.2 a.png` | one picture at full size. `--scale .5` is smaller and a little faster, `--draft` calculates the light more coarsely |
| `film sheet sheet.png --per 3` | contact sheet, one row per shot |
| `film passes 4.2 p.png` | depth, light, one picture per drum, print |
| `film check` | text problems, inks that look alike or do the same job, too much ink, no paper left, inks that never meet, slip too large, subject cut off, flicker |
| `film previews folder` | the three pictures |
| `film sound out.wav` | only the sound |
| `film render out.mp4` | the film. `--from 3 --to 6` a part, `--scale .5` a quick look, `--crf 17` quality (lower is better and bigger; grain needs 16 to 20), `--silent` |

Long renders: run them in the background and look at the progress lines, because many shells stop a command after two minutes. `HT_THREADS=6` in the environment leaves some of the processor free. The skill also works in a cloud workspace with few processor cores: render parts (`--from 0 --to 6`, `--from 6 --to 12`, all `--silent`), join them with ffmpeg (`-f concat -safe 0 -i list.txt -c copy`) and add the sound from `film sound` at the end:
`ffmpeg -i joined.mp4 -i out.wav -c:v copy -af loudnorm=I=-14:TP=-1.5:LRA=11 -ar 48000 -c:a aac -b:a 256k out.mp4`

## 3. Inks and recipes
A recipe (`Inks`) says how much of every drum a place gets, 0 to 1.
```cpp
ink(PINK)   ink(TEAL, .4f)   ink(PINK, .8f) + ink(TEAL, .3f)   blankPaper()   mix(a, b, u)   recipe * .5f
Ink seen = printed(film.look, ink(PINK) + ink(TEAL));  hexOf(seen);             // the colour the eye gets
static Separation sep(film.look);                                               // the solver. Second value: which drum carries the light (default: the darkest)
float miss; Inks m = sep.solve("#C47A4A", &miss);                               // best recipe. miss under .05 good, over .15 impossible with these inks
Inks lit, shade; sep.paint(hex("#C47A4A"), .6f, lit, shade); int clay = S.paint(Paint(lit, shade));   // the same colour in light and in shadow
```
`riso()` knows about 30 names, among them Black, Blue, Medium Blue, Federal Blue, Teal, Aqua, Mint, Green, Yellow, Sunflower, Orange, Red, Bright Red, Burgundy, Purple, Fluorescent Pink, Fluorescent Orange, Fluorescent Green. A wrong name prints the whole list.

## 4. The page
Every drum has its own plate, and you say for each thing whether it covers or overprints.
```cpp
p.print(tone);                            // a lit picture stands in front: below it all plates are blank
p.print(tone, true);                      // overprint: the inks below shine through
p.fill(shape, ink(PINK));                 // flat, in front
p.over(shape, ink(TEAL, .6f));            // flat, printed over: this is how a third colour is made
p.tone(shape, PINK, fade::line(0, 0, 1, 0, 600, 0));   // soft ink. Without a shape: the whole page
p.cut(shape);  p.cut(shape, TEAL);        // a hole in all plates, or in one
p.line({{x1,y1},{x2,y2}}, 6, ink(TEAL), u);            // draws itself while u goes 0..1
p.pass[PINK] = easeInOut(part(t, .5f, .8f));           // how far this drum has rolled over the sheet
p.view(cx, cy, zoom, degrees);            // camera over the page for everything drawn after it. p.view() resets
p.clip(shape); ... p.noClip();            // draw only inside a shape: panels, letters, a cut-out
p.look.drums[TEAL].slipX = 40;  p.look.boil = 0;  p.look.paper = hex("#F6E27A");   // may change per shot
```
`fade::line(x0, y0, amount0, x1, y1, amount1, curve)`, `fade::round(cx, cy, r0, amount0, r1, amount1)`, `fade::cloud(low, high, size, seed, drift)`, or your own `[=](float x, float y) { return amount; }`.

## 5. Grain
```cpp
film.look.drums[PINK].screen = Screen::grain(3);         // for the whole film
p.screen(TEAL) = Screen::dots(18, 30);                   // for this shot, from here on: Screen::lines(10, 20), Screen::dots(16, 45, Dot::Disc)
p.screen(PINK).mod = sweep::across(u, 20, 300);          // the picture comes in along a direction. sweep::iris(u, x, y), sweep::grow(u), sweep::ripple(t, x, y)
p.screen(PINK).mod = [=](float x, float y, float a) { return a * smooth(200, 900, x); };    // your own
```
Shapes: `Dot::Grain Round Disc Line Square Cross Ring` (Ring: also set `cx, cy`). Put the screen back with `p.screen(TEAL) = Screen::grain();` when the next thing needs grain.

## 6. Pictures and photos
A `Tone` holds one grey master per drum (`c[drum]`), `a` (1 where something is), `l` (light) and `z` (distance).
```cpp
static Photo ph = Photo::load("x.jpg"); ph.autoLevels();                    // colour photo or cut-out png
Tone::separate(ph, sep, 6)                                                  // split into all inks. 6: how soft the colour drums are, in picture pixels
Tone::photo(ph, TEAL, 1.4f)                                                 // in one ink. Bigger number = lighter middle
Tone::make([](float x, float y) { return ink(PINK, .5f); })                 // from a formula, page units
tone.fit(x, y, w, h);  tone.at(x, y, w, h);  tone.turn = 5;                 // place it on the page
tone.levels(TEAL, lo, hi, curve)  .steps(TEAL, 3)  .sharpen(TEAL, .6f, 6)  .blur(TEAL, 4)  .swap(PINK, TEAL)
```
`autoLevels` measures the picture, so use it on photos and stills only.

## 7. Solid forms and light
```cpp
Scene s;
int coat = s.paint(Paint(ink(TEAL, .5f), ink(TEAL) + ink(PINK, .5f)));       // recipe in the light, recipe in the shadow
Paint r(ink(PINK, .8f), ink(PINK) + ink(TEAL, .8f), .6f, 0); r.shine = 60; int red = s.paint(r);   // third value gloss, fourth hard (1 = two flat areas)
s.ground(0, ink(TEAL, .7f));                                 // blank paper that only catches the shadow, in this ink
s.solid = [=](V q) { Surf f; add(f, solid::box(q - V{0,.5f,0}, {.5f,.5f,.5f}, .05f), coat); addMelt(f, solid::sphere(q - V{0,1.2f,0}, .4f), red, .1f); return f; };
Render o; o.x = 600; o.y = 0; o.w = 1320; o.h = 1080;        // where on the page. o.gap = 4 paper line between forms, o.line = 3 outline, o.detail
Cam c = Cam::orbit({0,1,0}, 9, yaw, pitch, fov);             // look-at point, distance, angles in degrees
Tone t = render(s, c, Light::lamp(-55), o);
V2 tip = c.project({0,1.6f,0}, o.x, o.y, o.w, o.h);          // page position of a 3D point, for labels
```
Forms (`solid::`): `sphere ellipsoid box cylinder cone torus rod plane lathe board shell`, joined with `add`, `addMelt` (clay), `solid::cut`, `cutSoft`, `melt`; helpers `mirrorX twist around(p, n) rotX rotY rotZ`. `Tube` for bent things. To move a form, subtract its position from the point; to turn it, turn the point the other way: `rotY(q - pos, -angle)`.
`Paint::vary = [=](V p, V n, Paint& o) { o.lit = ...; o.shade = ...; }` paints patterns; it gets the point and the surface direction in scene space, not the camera or the lamp. `Paint::flat = true` prints `lit` without light, for eyes and small graphic parts. `Paint::rim` lifts dark things off a dark page.
Free 3D models (glb, gltf, obj, stl, ply): `static Mesh m = Mesh::load("x.glb"); m.fit(2);` once in `main`, then `s.models.push_back({&m, pos, turn, scale, coat});` in the shot. Different inks per part: `s.pick = [=](int model, int part) { return part == 2 ? red : coat; };`. The light and dark of the textures stays visible. See `modelling.md`.
Bent forms:
```cpp
static Tube arm; arm = Tube(rolled({{0,0,0},{1,.2f,0},{2,0,0}}, {0,0,1}, .4f, 1.6f), .22f, .03f);   // points, rolled-up tip, start and end radius
float along; float d = arm(q, 1e9f, &along);        // along 0..1. Leave the second value alone, it caps the distance
if (arm.facing(q, along, {0,-1,0}) > .5f) { ... }   // the underside: suckers, belly, treads
```
Parts (`parts::`): `Person`, `Hand`, `Eye`, `hairPaint(lit, shade)`, `sheet`, `book`, `gear`, `smoothProfile`.

Light: `Light::lamp(degrees, height)`, `noir()`, `flash()`, `below()`; fields `soft power fill ambient lo hi ao back backPower`. Darker overall: raise `lo` and `hi`.

## 8. Shapes
`shape::rect round circle ellipse ring burst arcBand poly line curve arrow cut torn`. They can `.move .scale .turn .add`. y goes down on the page. `cut` and `torn` make edges by hand and torn paper. Loose dots: `packDots(inside, x0, y0, x1, y1, rMax, rMin, gap, seed)` and `p.dots(tone, drum, pitch)`, drawn with `p.draw(dots, ink(PINK))`.

## 9. Type
```cpp
TextStyle st; st.size = 240; st.align = Align::Center; st.tracking = .02f; st.maxWidth = 900; st.leading = 1.1f; st.turn = -4;
p.text(loud, "WORD", x, baselineY, st, ink(PINK));           // in front. y is the base line. Last value false: may leave the page
p.textOver(loud, "WORD", x, y, st, ink(PINK));               // overprinted
p.textIn(loud, "WORD", x, y, st, part(t, .3f, .8f), ink(PINK), 0);       // 0 rise, 1 pop, 2 typed
p.label(label, "Name, 1912", x, y, st, ink(TEAL), blankPaper(), .4f, u); // paper letters in a bar with even padding. u opens the bar
p.over(markWords(font, allText, "some words", x, y, st, u), ink(YELLOW));   // marker behind words
st.size = fitSize(loud, "WORD", 1600, 500);                  // biggest size that fits
Text T = layout(loud, "WORD", x, y, st); T.all();            // the letters as a Shape, for clip, cut and tone
```
Other scripts (Devanagari, Arabic, Thai) need letters joined by rules this engine does not know. Make such words as a picture or an outline in another program, or keep them for the captions file.

## 10. Time
`part(t, start, length)` gives 0..1. Wrap it: `easeOut`, `easeIn`, `easeInOut`, `overshoot`, `spring`. `mix(a, b, x)`, `smooth(a, b, x)`, `remap`. `t` jumps from drawing to drawing (12 per second), so a hit should start on a multiple of 1/12 s.

## 11. Speed
A full-size picture with one 3D subject takes 0.5 to 3 seconds on a normal laptop, and one second of film needs only 12 of them. Slow shot?
- Wrap a slow form in `Fast`: it measures the form once per frame on a grid and asks the exact one only near the surface.
  ```cpp
  static Fast body; body.build([=](V q) { return slowForm(q, t); }, {-2,0,-2}, {2,3,2});   // box around the form
  s.solid = [=](V q) { Surf f; add(f, body(q), skin); return f; };
  ```
- Or give complex parts a cheap outer test: far from the part, return the distance to a simple shape around it. It must never be larger than the real distance, and not much smaller, or false shadows appear.
- Make the render rectangle as small as the subject. `Render::detail = .4f` for soft backgrounds.
- Draw things that do not move once: keep the `Tone` in a `static` variable.
