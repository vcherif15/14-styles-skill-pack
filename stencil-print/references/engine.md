# Engine: every call you need

Header-only C++17 in `engine/`. No libraries. Build with `bash tools/build.sh my-film/film.cpp` (Windows PowerShell: `powershell -ExecutionPolicy Bypass -File tools/build.ps1 my-film/film.cpp`), which makes the program `film` next to it. The code of the engine is short and commented; open a header when you need more than this page.

## Contents
1. A film · 2. Commands · 3. Cards and bridges · 4. The page · 5. Spray and roller · 6. Joining and cutting shapes · 7. Photos and bars · 8. Solid forms and light · 9. Shapes · 10. Type · 11. Time · 12. Speed

## 1. A film
```cpp
#include "film.hpp"
using namespace ht;
enum { RUST, DARK };                                     // names for the inks, in printing order: light first, dark last
int main(int argc, char** argv) {
  Film film("Title", 1920, 1080, 24);                    // page size in units, frames per second. Tall: 1080, 1920
  film.look.paper = hex("#EFE6D2");
  film.look.inks = {paint("Rust", "#CF4A27"), paint("Dark", "#1D2026")};
  film.look.inks[RUST].slipX = 1.5f;                     // also slipY, cover (.95 paint, .6 thin ink)
  film.look.wall = 0; film.look.rough = 1;               // 1 = plaster wall. rough: tooth and wear, 0 to 2
  film.drawings = 12;                                    // drawings per second, the normal value
  static Font loud(font("SairaStencilOne-Regular.ttf")); // fonts are static: shots run after this block ends
  film.shot("hook", 3.0f, [=](Page& p, float t, float u) { /* t: seconds in the shot, u: 0..1 */ });
  film.shot("next", 4.5f, [=](Page& p, float t, float u) { }, Join::Cards, .5f);   // Cut (default), Cards, Spray, Lift
  film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf"); film.caption(0.2f, 2.8f, "First line");   // also saved as .srt
  film.sound = [&](Mix& m) { m.add(sfx::thump(), film.start("next")); };       // see sound.md
  film.preview = {1.5f, 14, 27};                         // the three pictures for stop 3
  return film.run(argc, argv);
}
```
Capture by value (`[=]`), make fonts, meshes, photos and shapes that do not move `static`. A shot must depend only on `t`: no `rand()`, no counters, nothing kept between frames. Use `rnd(id)` for chance. Then any frame can be drawn alone and looks the same every time. `p.drawing` is the number of the drawing.

## 2. Commands
| Command | Does |
|---|---|
| `film info` | list of shots with times |
| `film still 4.2 a.png` | one picture at full size. `--scale .5` is smaller and a little faster, `--draft` calculates the light more coarsely |
| `film sheet sheet.png --per 3` | contact sheet, one row per shot |
| `film passes 4.2 p.png` | depth, light, every card (openings in ink, bridges red, loose pieces with a pink ring), print |
| `film check` | text problems, pieces that would fall out, bridges that are too thin, crumbs, too little paper left, no shadow shape, subject cut off, flicker |
| `film previews folder` | the three pictures |
| `film sound out.wav` | only the sound |
| `film render out.mp4` | the film. `--from 3 --to 6` a part, `--scale .5` a quick look, `--crf 17` quality (lower is better and bigger), `--silent` |

Long renders: run them in the background and look at the progress lines, because many shells stop a command after two minutes. `HT_THREADS=6` in the environment leaves some of the processor free. The skill also works in a cloud workspace with few processor cores: render parts (`--from 0 --to 6`, `--from 6 --to 12`, all `--silent`), join them with ffmpeg (`-f concat -safe 0 -i list.txt -c copy`) and add the sound from `film sound` at the end:
`ffmpeg -i joined.mp4 -i out.wav -c:v copy -af loudnorm=I=-14:TP=-1.5:LRA=11 -ar 48000 -c:a aac -b:a 256k out.mp4`

## 3. Cards and bridges
A `Stencil` is one card: `open` (the holes) and `bridges` (the strips that stay).
```cpp
Stencil s = bridge(shape);                               // the solver: finds every inner piece and ties it to its neighbour
Bridges b; b.width = 13; b.angle = 90;                   // direction in degrees, 90 = up and down
b.comb = 260;                                            // straight gaps through everything, this far apart (0 = none)
b.shortest = true;                                       // any direction, the shortest way
b.perIsland = 1; b.crooked = 1; b.smallest = 260; b.seed = 3;    // one or two bridges, hand-cut look, smaller pieces are cut away
Stencil s2 = bridge(shape, b);   bridge(shape, {13, 80});        // short form: width, angle
Stencil word = letters(plain, "BOLD", x, y, st);         // any font, the inner pieces of B, O, D get bridges
Stencil ground = leftOut(area, picture, b);              // print the area, leave the picture bare. Several: leftOut(area, vector<Shape>{one, two}, b)
s.move(x, y);  s.scale(1.2f, cx, cy);  s.turn(5, cx, cy);
int n = islands(s);  int w = weak(s, 6);                 // pieces that would fall out, pieces on bridges thinner than 6
```

## 4. The page
Ink covers what is below it, in the order of your calls.
```cpp
p.print(s, DARK, Tool::spray());                         // one card, one ink
p.print(cards, Tool::roller());                          // all cards of a lit form, light ink first
p.print(cards, RUST, Tool::spray(u));                    // only one of them, for printing card by card
p.fill(shape, DARK);  p.line({{x1,y1},{x2,y2}}, 6, DARK, u);  p.blank(shape);   // flat ink without a card, a line, back to bare paper
p.card(s, x, y, turn, lift, margin);                     // the cut card itself, lying on the page. lift moves its hard shadow. Colour: film.look.card
p.tape(shape); ... p.free();                             // keeps a shape clean while you print
p.clip(shape); ... p.free();                             // prints only inside a shape
p.view(cx, cy, zoom, degrees);                           // camera over the page for everything drawn after it. p.view() resets. Edges stay sharp
```

## 5. Spray and roller
```cpp
Tool::spray(u, spill)            // u 0..1: the can sweeps from side to side. spill 0..2: fine drops outside the edge
Tool::roller(u, dir, dry)        // u 0..1: comes across once. dir in degrees, 90 = down. dry 0..2: empty spots
Tool::clean()                    // only the shape, for small things and fast movement
Shape d = drips(s.open, {620, 905}, 140, 9, u);          // drips under the opening at these x places: length, width, progress. Print with Tool::clean()
```

## 6. Joining and cutting shapes
`Shape::add` puts outlines side by side. When shapes overlap, use the knife:
```cpp
knife::plus(a, b)   knife::minus(a, b)   knife::both(a, b)   knife::grow(a, 12)     // grow: minus values make it thinner
```
They work on the page and 60 units around it, so `move()` a shape to its place first. Each call takes a few hundredths of a second: keep results that do not change in a `static` variable.
`Cut{smooth, crumbs, facets}` says how the knife follows a picture: `Cut{5, 260}` normal, `Cut{3, 120}` fine, `Cut{10, 900}` bold, `Cut{4, 260, 5}` long straight cuts.

## 7. Photos and bars
```cpp
static Tone ph = Tone::photo("x.jpg").autoLevels(); ph.fit(x, y, w, h);     // photo or cut-out png
Shape dark = ph.cut(.6f, 5, {6, 400});                   // everything darker than .6 as clean shapes. 5: small detail that disappears, in page units
Shape all = ph.outline();                                // the outline of a cut-out png
Shape b = bars(ph.dark(), 22, 0);                        // bars that follow the darkness: distance, angle, then x, y, w, h. The Tone must stay alive (static)
Tone::make([](float x, float y){ return .5f; })          // a grey picture from a formula. Also .levels(lo, hi) .blur(r)
```

## 8. Solid forms and light
```cpp
Scene s;
int coat = s.paint(Paint(RUST, DARK, .5f));              // ink in the light, ink in the shadow, where the border is. PAPER = left out
int skin = s.paint(Paint(PAPER, DARK, .4f));
Paint e; e.flat = true; e.lit = DARK; e.under = RUST; int eye = s.paint(e);   // flat: no light. under: this earlier ink also prints below it, so that card needs no hole
s.ground(0, DARK);                                       // bare paper that only catches the shadow, in this ink
s.solid = [=](V q) { Surf f; add(f, solid::box(q - V{0,.5f,0}, {.5f,.5f,.5f}, .05f), coat); addMelt(f, solid::sphere(q - V{0,1.2f,0}, .4f), skin, .1f); return f; };
s.gaps = [=](V p) { return fabsf(p.y - .5f); }; s.gapWidth = 11;              // paper gap where this distance is 0, follows the form
Render o; o.x = 600; o.y = 0; o.w = 1320; o.h = 1080;    // where on the page. o.gap = 9 paper line where one form passes in front of another, 0 = none. o.detail = .7f for hands
Cam c = Cam::orbit({0,1,0}, 9, yaw, pitch, fov);         // look-at point, distance, angles in degrees
Cards k = render(s, c, Light::lamp(-52, .8f), 2, o, Cut{5, 260});             // 2 = number of inks
k.bridgeAll({12, 90});                                   // bridges in every card
k[DARK].open;  k.body;                                   // the opening of one card; the outline of the whole subject, for leftOut and tape
Shape lit = knife::minus(k.body, k[DARK].open);          // only the light side, for things whose dark side melts into the ground
V2 tip = c.project({0,1.6f,0}, o.x, o.y, o.w, o.h);      // page position of a 3D point, for labels
```
Forms (`solid::`): `sphere ellipsoid box cylinder cone torus rod plane lathe board shell`, joined with `add`, `addMelt` (clay), `solid::cut`, `cutSoft`, `melt`; helpers `mirrorX twist around(p, n) rotX rotY rotZ`. `Tube` for bent things. To move a form, subtract its position from the point; to turn it, turn the point the other way: `rotY(q - pos, -angle)`.
`Paint::vary = [=](V p, V n, Paint& o) { o.lit = ...; o.shade = ...; }` paints markings; it gets the point and the surface direction in scene space, not the camera or the lamp.
Free 3D models (glb, gltf, obj, stl, ply): `static Mesh m = Mesh::load("x.glb"); m.fit(2);` once in `main`, then `s.models.push_back({&m, pos, turn, scale, coat});` in the shot. Different inks per part: `s.pick = [=](int model, int part) { return part == 2 ? skin : coat; };`. See `modelling.md`.
Bent forms:
```cpp
static Tube arm; arm = Tube(rolled({{0,0,0},{1,.2f,0},{2,0,0}}, {0,0,1}, .4f, 1.6f), .22f, .03f);   // points, rolled-up tip, start and end radius
float along; float d = arm(q, 1e9f, &along);        // along 0..1. Leave the second value alone, it caps the distance
if (arm.facing(q, along, {0,-1,0}) > .5f) { ... }   // the underside: suckers, belly, treads
```
Parts (`parts::`): `Person`, `Hand`, `Eye`, `hairPaint(DARK, PAPER)`, `sheet`, `book`, `gear`, `smoothProfile`.

Light: `Light::lamp(degrees, height)`, `noir()`, `flash()`, `below()`; fields `soft power fill ambient lo hi ao`. More dark: raise `Paint::edge`, or lower `fill`.

## 9. Shapes
`shape::rect round circle ellipse ring burst arcBand poly line curve arrow cut torn`. They can `.move .scale .turn .add`. y goes down on the page. `shape::curve(points)` gives smooth points for `shape::poly`. `shape::cut` makes crooked hand cuts.

## 10. Type
```cpp
TextStyle st; st.size = 240; st.align = Align::Center; st.tracking = .02f; st.maxWidth = 900; st.leading = 1.1f; st.turn = -4;
p.text(loud, "WORD", x, baselineY, st, DARK, Tool::roller());   // y is the base line. Bridges are added where they are missing. Last value false: may leave the page
p.textIn(loud, "WORD", x, y, st, part(t, .3f, .8f), DARK, 0);   // 0 stamped, 1 pop, 2 typed
p.label(label, "Name, 1912", x, y, st, DARK, PAPER, .4f, u);    // paper letters on a bar with even padding. u opens the bar
p.fill(markWords(font, allText, "some words", x, y, st, u), RUST);   // marker behind words; draw it before the text
st.size = fitSize(loud, "WORD", 1600, 500);                     // biggest size that fits
Text T = layout(plain, "WORD", x, y, st); T.all();              // the letters as a Shape, for leftOut, clip and tape
```
Other scripts (Devanagari, Arabic, Thai) need letters joined by rules this engine does not know. Make such words as a picture or an outline in another program, or keep them for the captions file.

## 11. Time
`part(t, start, length)` gives 0..1. Wrap it: `easeOut`, `easeIn`, `easeInOut`, `overshoot`, `spring`. `mix(a, b, x)`, `smooth(a, b, x)`, `remap`. `t` jumps from drawing to drawing (12 per second), so a hit should start on a multiple of 1/12 s.

## 12. Speed
A full-size picture with one 3D subject takes 0.5 to 3 seconds on a normal laptop, and one second of film needs only 12 of them. Slow shot?
- Wrap a slow form in `Fast`: it measures the form once per frame on a grid and asks the exact one only near the surface.
  ```cpp
  static Fast body; body.build([=](V q) { return slowForm(q, t); }, {-2,0,-2}, {2,3,2});   // box around the form
  s.solid = [=](V q) { Surf f; add(f, body(q), coat); return f; };
  ```
- Or give complex parts a cheap outer test: far from the part, return the distance to a simple shape around it. It must never be larger than the real distance, and not much smaller, or false shadows appear.
- Make the render rectangle as small as the subject. `Render::detail = .4f` for big simple things.
- Draw things that do not move once: keep the `Cards`, `Stencil` or `Shape` in a `static` variable. That also saves the bridge solver and the knife, which cost more than the light.
