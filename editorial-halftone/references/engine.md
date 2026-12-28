# Engine: every call you need

Header-only C++17 in `engine/`. No libraries. Build with `bash tools/build.sh my-film/film.cpp` (Windows PowerShell: `tools/build.ps1`), which makes the program `film` next to it. The code of the engine is short and commented; open a header when you need more than this page.

## Contents
1. A film · 2. Commands · 3. The page · 4. Dots · 5. Tones · 6. Solid forms and light · 7. Shapes · 8. Type · 9. Time · 10. Speed

## 1. A film
```cpp
#include "film.hpp"
using namespace ht;
int main(int argc, char** argv) {
  Film film("Title", 1920, 1080, 24);                    // page size in units, frames per second. Tall: 1080, 1920
  film.look.spot = hex("#1F4FD8");                       // paper, key, spot, slipX, slipY, grain
  static Font loud(font("Anton-Regular.ttf"));           // fonts are static: shots run after this block ends
  film.shot("hook", 3.0f, [=](Page& p, float t, float u) { /* t: seconds in the shot, u: 0..1 */ });
  film.shot("next", 4.5f, [=](Page& p, float t, float u) { }, Join::Dots, .5f);   // Cut (default), Dots, Sweep, Iris
  film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf"); film.caption(0.2f, 2.8f, "First line");   // also saved as .srt
  film.sound = [&](Mix& m) { m.add(sfx::thump(), film.start("next")); };       // see sound.md
  film.preview = {1.5f, 14, 27};                         // the three pictures for stop 3
  return film.run(argc, argv);
}
```
Capture by value (`[=]`), make fonts, meshes and photos `static`. A shot must depend only on `t`: no `rand()`, no counters, nothing kept between frames. Use `rnd(id)` for chance. Then any frame can be drawn alone and looks the same every time.

## 2. Commands
| Command | Does |
|---|---|
| `film info` | list of shots with times |
| `film still 4.2 a.png` | one picture at full size. `--scale .5` is smaller and a little faster, `--draft` calculates the light more coarsely |
| `film sheet sheet.png --per 3` | contact sheet, one row per shot |
| `film passes 4.2 p.png` | depth, light, lines, black plate, colour plate, print |
| `film check` | text off the page, overlaps, too small, too short on screen, empty pages, too much colour, no middle greys, flicker |
| `film previews folder` | the three pictures |
| `film sound out.wav` | only the sound |
| `film render out.mp4` | the film. `--from 3 --to 6` a part, `--scale .5` a quick look, `--crf 17` quality (lower is better and bigger), `--silent` |

Long renders: run them in the background and look at the progress lines, because many shells stop a command after two minutes. The skill also works in a cloud workspace with few processor cores: render parts (`--from 0 --to 6`, `--from 6 --to 12`, all `--silent`), join them with ffmpeg (`-f concat -safe 0 -i list.txt -c copy`) and add the sound from `film sound` at the end:
`ffmpeg -i joined.mp4 -i out.wav -c:v copy -af loudnorm=I=-14:TP=-1.5:LRA=11 -ar 48000 -c:a aac -b:a 256k out.mp4`

## 3. The page
Everything is drawn from back to front. `Plate::Key` black ink, `Plate::Spot` the colour, `Plate::Paper` blank.
```cpp
p.print(tone, screen);                    // the main call: a tone becomes dots
p.fill(shape, Plate::Spot);               // flat ink. 4th value true = real overprint, black below stays visible
p.line({{x1,y1},{x2,y2}}, 6, Plate::Key, u);           // draws itself while u goes 0..1
p.fillDots(shape, [](float x, float y){ return .4f; }, screen, Plate::Key);
p.view(cx, cy, zoom, degrees);            // camera over the page for everything drawn after it. p.view() resets
p.clip(shape); ... p.noClip();            // draw only inside a shape: panels, letters, a cut-out
p.look.slipX = 6;                         // may change per shot
static auto crowd = packDots([](float x, float y){ return hypotf(x-960, y-540) < 400; }, 560, 140, 1360, 940);   // loose dots packed into a form
p.draw(crowd, Plate::Key);                // or split them: one group in Spot, the rest in Key
```

## 4. Dots
```cpp
Screen s; s.pitch = 9; s.angle = 45; s.shape = Dot::Round;   // Round Disc Line Square Cross Ring(cx, cy)
Screen s{9};                                                 // short form
s.through = true;                                            // between the dots you see what is below (veil)
s.mod = sweep::across(u, dir, soft);  sweep::iris(u, x, y);  sweep::grow(u);  sweep::ripple(t, x, y);
s.mod = [=](float x, float y, float ink) { return ink * smooth(200, 900, x); };   // your own
p.print(tone, s, &second);                                   // the colour plate as dots too (give it another angle). Then Paint::spot .3 gives small colour dots, .8 big ones
s.lightEnd = .004f;                                          // very soft backgrounds: ink below this prints nothing (default .02)
auto d = p.dots(tone, s); /* move d[i].x, .y, .r; home is hx, hy; id for rnd() */ p.draw(d, Plate::Key);
```

## 5. Tones (the grey picture)
A `Tone` is a small grey picture: `k` black ink (0 blank, 1 solid), `s` colour ink, `a` 1 where something is, `z` distance. You can fill them yourself.
```cpp
Tone::photo("x.jpg", 1.5f).autoLevels(.03f, .03f).sharpen(.6f, 6).fit(x, y, w, h)     // photo or cut-out png
Tone::make([](float x, float y){ return .2f; })             // from a formula, page units
tone.levels(lo, hi, curve)  .blur(r)  .night()  .spotWhere([](float x, float y, float ink){ return ...; })
tone.at(x, y, w, h); tone.turn = 5;                          // place it on the page
```
`autoLevels` measures the picture, so use it on photos and stills only. On a moving 3D picture it would make the light jump.

## 6. Solid forms and light
```cpp
Scene s;
int coat = s.paint({.6f});                                   // Paint{ink, spot, gloss, shine, rim}
Paint r; r.ink = .1f; r.spot = 1; r.gloss = .5f; int red = s.paint(r);
s.ground(0);                                                 // blank paper that only catches the shadow
s.solid = [=](V q) { Surf f; add(f, solid::box(q - V{0,.5f,0}, {.5f,.5f,.5f}, .05f), coat); addMelt(f, solid::sphere(q - V{0,1.2f,0}, .4f), red, .1f); return f; };
Render o; o.x = 600; o.y = 0; o.w = 1320; o.h = 1080;        // where on the page. o.line = 3 outline, o.gap = 4 paper gap, o.detail
Cam c = Cam::orbit({0,1,0}, 9, yaw, pitch, fov);             // look-at point, distance, angles in degrees
Tone t = render(s, c, Light::lamp(-55), o);
V2 tip = c.project({0,1.6f,0}, o.x, o.y, o.w, o.h);          // page position of a 3D point, for labels
```
Forms (`solid::`): `sphere ellipsoid box cylinder cone torus rod plane lathe board shell`, joined with `add`, `addMelt` (clay), `solid::cut`, `cutSoft`, `melt`; helpers `mirrorX twist around(p, n) rotX rotY rotZ`. `Tube` for bent things. To move a form, subtract its position from the point; to turn it, turn the point the other way: `rotY(q - pos, -angle)`.
`Paint::vary = [=](V p, V n, Paint& o) { o.ink = ...; }` paints patterns; it gets the point and the surface direction in scene space, not the camera or the lamp. `Paint::flat = true` prints the ink without light, for small graphic parts. `Paint::grid = [=](V p, V n) { return V2{...}; }` fixes the dot grid to the surface, in cells.
Free 3D models (glb, gltf, obj, stl, ply): `static Mesh m = Mesh::load("x.glb"); m.fit(2);` once in `main`, then `s.models.push_back({&m, pos, turn, scale, -1});` in the shot. See `modelling.md`.
Bent forms:
```cpp
static Tube arm; arm = Tube(rolled({{0,0,0},{1,.2f,0},{2,0,0}}, {0,0,1}, .4f, 1.6f), .22f, .03f);   // points, rolled-up tip, start and end radius
float along; float d = arm(q, 1e9f, &along);        // along 0..1. Leave the second value alone, it caps the distance
if (arm.facing(q, along, {0,-1,0}) > .5f) { ... }   // the underside: suckers, belly, treads
```
Parts (`parts::`): `Person`, `Hand`, `Eye`, `hairPaint()`, `sheet`, `book`, `gear`, `smoothProfile`.

Light: `Light::lamp(degrees, height)`, `noir()`, `flash()`, `below()`; fields `soft power fill ambient lo hi ao back backPower`.

## 7. Shapes
`shape::rect round circle ellipse ring burst arcBand poly line curve arrow cut torn`. They can `.move .scale .turn .add`. y goes down on the page. `cut` and `torn` make edges by hand and torn paper.

## 8. Type
```cpp
TextStyle st; st.size = 240; st.align = Align::Center; st.tracking = .02f; st.maxWidth = 900; st.leading = 1.1f; st.turn = -4;
p.text(loud, "WORD", x, baselineY, st, Plate::Key);          // y is the base line. Last value false: may leave the page
p.textIn(loud, "WORD", x, y, st, part(t, .3f, .8f), 0);      // 0 rise, 1 pop, 2 typed
p.label(label, "Name, 1912", x, y, st, Plate::Key, Plate::Paper, .4f, u);   // text on a bar with even padding. u opens the bar; leave labels until the cut
p.fill(markWords(font, allText, "some words", x, y, st, u), Plate::Spot);   // marker behind words; draw it before the text
st.size = fitSize(loud, "WORD", 1600, 500);                  // biggest size that fits
Text T = layout(loud, "WORD", x, y, st); T.all();            // the letters as a Shape
```
Other scripts (Devanagari, Arabic, Thai) need letters joined by rules this engine does not know. Make such words as a picture or an outline in another program, or keep them for the captions file.

## 9. Time
`part(t, start, length)` gives 0..1. Wrap it: `easeOut`, `easeIn`, `easeInOut`, `overshoot`, `spring`. `mix(a, b, x)`, `smooth(a, b, x)`, `remap`.

## 10. Speed
A full-size picture with one 3D subject takes 0.3 to 3 seconds on a normal laptop. Slow shot?
- Wrap a slow form in `Fast`: it measures the form once per frame on a grid and asks the exact one only near the surface.
  ```cpp
  static Fast body; body.build([=](V q) { return slowForm(q, t); }, {-2,0,-2}, {2,3,2});   // box around the form
  s.solid = [=](V q) { Surf f; add(f, body(q), skin); return f; };
  ```
- Or give complex parts a cheap outer test: far from the part, return the distance to a simple shape around it. It must never be larger than the real distance, and not much smaller, or false shadows appear.
- Make the render rectangle as small as the subject.
- `Render::detail = .35f` for coarse dots.
- Draw things that do not move once: keep the `Tone` in a `static` variable.
