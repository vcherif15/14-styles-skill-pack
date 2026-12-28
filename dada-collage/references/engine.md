# Engine: every call you need

Header-only C++17 in `engine/`. No libraries. Build with `bash tools/build.sh my-film/film.cpp` (Windows PowerShell: `tools/build.ps1`), which makes the program `film` next to it. The code of the engine is short and commented; open a header when you need more than this page.

The way of every piece: **`Pic`** (a picture: photo, rendered 3D, paper, words) → print it (`press`, `engrave`, `litho`, `gelatin`) → **`cut()`** gives a **`Sheet`** (real paper with edges) → **`T.put(sheet)`** lays it on the table and gives back a **`Piece`** you can place and move.

## Contents
1. A film · 2. Commands · 3. Pictures · 4. Printing · 5. Cutting out a subject · 6. Scissors · 7. The table · 8. Papers and objects · 9. Letters · 10. Movement · 11. Camera and lamp · 12. Rendered subjects · 13. Speed

## 1. A film
```cpp
#include "film.hpp"
using namespace ht;
int main(int argc, char** argv) {
  look().red = hex("#C4301F"); look().dull = hex("#6F8286");       // colours first. Also paper news white ink card grain boil flicker
  Film film("Title", 1920, 1080, 24);                               // page size in units, frames per second. Tall: 1080, 1920
  if (argc > 1 && !strcmp(argv[1], "grid")) return film.run(argc, argv);   // so that `film grid` starts at once
  static Sheet base = cut(paper::plain(2000, 1160, look().card, .6f, .8f), Cut(Edge::Torn, 0));   // sheets are static: made once
  film.shot("hook", 3.5f, [=](Table& T, float t, float u) { T.put(base, 960, 540, -2); });         // t: seconds in the shot, u: 0..1
  film.shot("next", 4, [=](Table& T, float t, float u) { T.put(base); }, Join::Rip, .8f);          // Cut (default), Rip, Flip, Slats
  film.caption(.2f, 3, "First line");                               // typed on a strip of paper, also saved as .srt
  film.sound = [&](Mix& m) { m.add(sfx::slap(), film.start("next")); };   // see sound.md
  film.preview = {1.5f, 14, 27};                                    // the three pictures for stop 3
  return film.run(argc, argv);
}
```
`t` jumps 12 times per second (`film.drawings`), so pieces move in steps by themselves. `T.now` and `T.u` run smoothly; use them for the camera only. A shot depends only on the time: no `rand()`, no counters. Use `rnd(id)` for chance. Other film fields: `captionFont` ("type"), `burnCaptions`, `safe` (.045).

## 2. Commands
| Command | Does |
|---|---|
| `film info` | list of shots with times |
| `film still 4.2 a.png` | one picture at full size. `--scale .5` smaller, `--draft` fewer light rays |
| `film grid photo.jpg g.png` | the photo with a numbered grid, to read off points for cutting |
| `film sheet sheet.png --per 3` | contact sheet, one row per shot |
| `film passes 4.2 p.png` | the pieces, their height, the print; light on white paper, shadows, the picture |
| `film check` | text off the page, too small, too short; main thing covered; too many pieces or movements; nothing moves; too much colour; blurry blow-ups |
| `film previews folder` | the three pictures |
| `film sound out.wav` | only the sound |
| `film render out.mp4` | the film. `--from 3 --to 6` a part, `--scale .5` a quick look, `--crf 17` quality (lower is better and bigger), `--silent` |

Long renders: run them in the background and look at the progress lines, because many shells stop a command after two minutes. `HT_THREADS=6` in the environment leaves the computer usable. In a cloud workspace with few processor cores render parts (`--from 0 --to 6`, `--from 6 --to 12`, all `--silent`), join them with ffmpeg (`-f concat -safe 0 -i list.txt -c copy`) and add the sound from `film sound` at the end:
`ffmpeg -i joined.mp4 -i out.wav -c:v copy -af loudnorm=I=-14:TP=-1.5:LRA=11 -ar 48000 -c:a aac -b:a 256k out.mp4`

## 3. Pictures: Pic
Sizes in page units, 0,0 is the top left corner of the picture.
```cpp
Pic p = Pic::image("assets/bird.jpg", 1200);                 // shown 1200 units wide. A see-through png keeps its shape
Pic p = Pic::solid(scene, cam, light, 800, 1000);            // a rendered subject, see 12
Pic p = Pic::make(600, 400, [](float x, float y) { return Ink{.8f, .7f, .5f}; });
p.crop(x, y, w, h); p.mirror(); p.contrast(.9f); p.sharpen(1, 8); p.tint(ink); p.each([](float x, float y, Ink c) { return c; });
p.fill(shape, ink); p.line({{x1, y1}, {x2, y2}}, 4, ink); p.paste(other, x, y, scale, turn); p.wash(shape, ink);   // wash: water colour by hand
TextStyle st; st.size = 60; st.align = Align::Center; st.maxWidth = 500; p.text("newsbold", "Some words", 300, 90, st, look().ink);   // y is the base line
p.old(.5f); p.fold(x0, y0, x1, y1); p.crumple(.6f);          // time: yellow edges and spots, a fold, crumpled
```
`contrast` makes real blacks and whites; its value under 1 lifts the middle. Shapes: `shape::rect round circle ellipse ring burst arcBand poly line curve arrow cut torn wheel perforated pinked ticket tag blade`, with `.move .scale .turn .add`; y goes down.
`resolution() = 3;` before you make the papers of a close-up, `1.6f` for all others.

## 4. Printing
```cpp
p.press(5.5f);                          // newspaper dots: pitch, curve (.9 lighter middle), paper, ink
p.engrave(4.6f, 20);                    // engraved lines: pitch, angle, how much they follow the form (0..1.5), paper, ink
p.litho(.2f);                           // colour plate from an old book: how much it has faded
p.gelatin();                            // smooth brown photograph
p.backdrop([](float x, float y) { return .7f; });      // grey behind a rendered subject, for a rectangular photo. Before printing
```
Red parts of a rendered subject (`Paint::spot = 1`) are printed in `look().red`. Print after cutting out: the dots then stop at the edge of the subject.

## 5. Cutting out a subject
```cpp
p.flood(.07f);                                               // clears a plain background from the border inwards. .05 careful .. .2 brave
p.lasso({{x, y}, {x, y}, ...}, 20);                          // rough outline; within 20 units of it the program finds the real edge
p.keep(shape::poly({...})); p.drop(shape::poly({...}));      // exact scissors: only this stays / this goes
p.key(hex("#A8C4D8"), .12f);                                 // one colour goes everywhere (sky)
p.clean(1.4f, 60);                                           // smoother edge, holes under 60 units closed, only the biggest part stays (false as 3rd value: all parts)
Shape o = p.outline(0, 2);                                   // the outline, to cut another paper in the same form
```
`modelling.md` section 4 shows how to choose.

## 6. Scissors: cut()
```cpp
Sheet s = cut(p, Cut(Edge::Scissors, 8, 3));                 // edge, white border around the subject, seed
Sheet s = cut(p, shape::circle(200, 200, 190), Cut(Edge::Torn, 0));     // in the form of a shape
Cut c(Edge::Ripped, 0, 5); c.wild(1.4f).paper(.4f, 2).loose(2); c.tearFrom = -90;   // rougher; thickness and wrinkles; corners stand up; white side at the top
Cut(Edge::Knife, 0).stiff(3);                                // cardboard. .flat() = no wrinkles, no curled corners
s.back(ink); s.gloss(.3f);                                   // colour of the back, shine
auto h = split(p, {{400, -10}, {430, 300}, {390, 700}});     // h.first, h.second: two pictures torn along a line
```
Edges: `Knife Scissors Torn Ripped`. Another seed gives another edge: never use the same seed for two neighbours.

## 7. The table
Pieces lie in the order in which you put them. The height is found by itself: a piece rests on what is below it and presses curled corners down.
```cpp
auto& a = T.put(s, 960, 540, -4, 1.1f);                      // middle, turn in degrees, size
T.put(s).pin(120, 40).at(700, 300).turn(12).size(.8f);       // pin: the point of its own picture that lies at `at` and around which it turns
a.lift(12);                                                  // height above what is below: 0 glued .. 60 in the hand .. 200 falling
a.curl(-45, 60);  a.bow(40, 0);  a.wave(6, 300, t);          // one edge rolls up (direction, height), arched, flag
a.hinge(Side::Left, 70);  a.hinge(x0, y0, x1, y1, 110);      // opens around an edge or any line. Over 90 you see the back
T.put(tag).on(a).at(300, 80);                                // sits on a and moves with it; at() is measured in the picture of a
V2 q = a.spot(300, 80);                                      // where a point of a lies on the page, to hang something there
T.put(rod).span({20, 20}, {400, 20}, A, B, false);           // two points of the rod land on two page points. true = stretch it (strings)
auto& f = T.flap(a, x0, y0, x1, y1, 120);                    // cuts a along a line; the left part (seen from the first point) opens
a.hero().call("the bird");                                   // the thing people must see; `check` guards it
a.rest();  a.dark(.7f);                                      // never trembles; further back
```
Put `at` and `turn` before you ask `spot`. Pieces with `lift` over 30 count as flying: nothing rests on them. Put flying things last.
`T.desk = sheet;` replaces the dark wood that shows where nothing lies. `T.boil = 0` stops the trembling.

## 8. Papers and objects
```cpp
paper::plain(w, h, ink, age, flecks, seed)   paper::stripes(w, h, a, b, width, deg)   paper::rays(w, h, a, b, cx, cy, n, turn)
paper::rings(w, h, a, b, cx, cy, width)      paper::dots(w, h, a, b, pitch, amount)   paper::check(w, h, a, b, size)
paper::graph(w, h, step)   paper::ledger(w, h)   paper::music(w, h, seed)   paper::map(w, h, seed)   paper::clouds(w, h, cover, pitch, seed)
paper::ticket(w, h, "BIG", "small line", "No. 12")    paper::banknote(w, h, ink, "WORD")
paper::News n; n.masthead = "The Evening Page"; n.headline = "It Happened"; n.text = facts; n.columns = 4; n.body = 16; n.seed = 2; Pic p = paper::news(1200, 900, n);
bits::brad(r)  bits::pin(r, ink)  bits::tape(w, h)  bits::foil(w, h, ink, clear)  bits::cord(length, width, ink)     // these are ready Sheets
bits::wheel(r, ink, teeth, spokes, seed)  bits::strip(length, width, ink)  bits::tab(length, width, "PULL")
Pic h = bits::hand(1, 900);                  // 0 points, 1 pinches, 2 fist, 3 flat, 4 holds. Second value: height. Then press() and cut()
```
The map and the banknote belong to no real place or bank. For a real place use a real old map.

## 9. Letters
```cpp
static Letters w = ransom("WORD", 900, 260, seed, 2);        // fits into 900 x 260. mood 0 mixed, 1 black and paper, 2 one red letter
lay(T, w, x, y, part(t, .5f, .9f), -4);                      // middle, time 0..1, turn. The letters are slapped down one by one
static Sheet s = strip("One line", "type", 60);              // on its own strip: font, size, ink, paper, Cut
```
Fonts: `fat slab block deco black west serif news newsbold newsital type typebold`, see `look.md`. Other scripts (Devanagari, Arabic, Thai) need letters joined by rules this engine does not know: make such words as a png and load them with `Pic::image`.

## 10. Movement
`part(t, start, length)` gives 0..1. Put it into one of these:
| Call | Gives |
|---|---|
| `move::slap(u)` | height 1 → 0 with a small bounce: `lift(200 * z)` |
| `move::ratchet(u, n)` | 0 → 1 in n clicks: wheels, levers |
| `move::flap(u)` | 0 → 1, a hinge that falls open and trembles |
| `move::poke(u, hold)` | 0 → 1 → 0: a hand pushes and leaves |
| `move::swing(t, deg)`, `move::knock(t, deg)` | degrees that die out, t in seconds since it was let go or hit |
| `move::geared(turn, teeth1, teeth2)` | turn of the next wheel |
| `move::crank(deg, r, rod)` | how far a crank pushes a slider |
| `move::swap(t, n, perSecond)` | which of n sheets to show: blinking, mouths, walking |
| `move::cut(t, at)` | 0, then suddenly 1 |

Also `easeOut easeIn easeInOut overshoot spring mix smooth remap rnd noise`.

## 11. Camera and lamp
```cpp
T.view(x, y, zoom, tilt, side, roll);        // looks at x, y. tilt 0 straight down .. 35 from the side. side walks around the table
T.focus(x, y, z, 1);                         // sharp here, soft elsewhere. Last value .4 light .. 3 macro
T.lamp.from = -130; T.lamp.high = 42;        // direction on the page (-90 top, 180 left) and height in degrees
T.lamp.soft = 1; T.lamp.power = 1; T.lamp.fill = 1; T.lamp.warm = .5f; T.lamp.pool = .6f;   // size of the lamp, strength, light of the room, candle colour, dark corners
T.lamp.gobo = [](float x, float y) { return fmodf(x + 2000, 260) < 200 ? 1.f : .25f; };      // window bars: keep values from T.now out of it, use t
```

## 12. Rendered subjects
```cpp
Scene S; int china = S.paint({.10f, 0, .7f, 60}), dark = S.paint({.9f});           // Paint{ink, spot, gloss, shine}. ink 0 white .. 1 black. spot 1 = printed red
S.solid = [=](V p) { Surf s; add(s, solid::lathe(p, profile), china); add(s, solid::box(p - V{0, 1, 0}, {.5f, .05f, .5f}, .03f), dark); return s; };
Pic p = Pic::solid(S, Cam::orbit({0, .8f, 0}, 9, yaw, pitch, 20), Light::lamp(-55, .7f), 900, 700);
V2 q = cam.project({0, 1.2f, 0}, 0, 0, 900, 700);                                   // where a 3D point lies in the picture: for cutting parts apart
```
Forms (`solid::`): `sphere ellipsoid box cylinder cone torus rod lathe board shell`, joined with `add`, `addMelt`, `solid::cut`, `cutSoft`, `melt`; helpers `mirrorX twist around(p, n) rotX rotY rotZ`; `Tube` for bent things. To move a form, subtract its position; to turn it, turn the point the other way. `Paint::vary = [](V p, V n, Paint& o) { ... }` paints patterns.
Free 3D models: `static Mesh m = Mesh::load("assets/x.glb"); m.fit(2); S.models.push_back({&m, {0,0,0}, {0,-30,0}, 1, -1});`
Parts (`parts::`): `Person`, `Hand`, `Eye`, `book`, `gear`, `smoothProfile`. See `modelling.md`.

## 13. Speed
Papers are made once at the start (2 to 10 seconds), then a 1080p picture takes about 1.5 to 4 seconds on a normal laptop. Slow?
- Everything that is made with `cut()` must be `static`, never inside a shot.
- A render inside a `Pic` costs once. For a moving subject make 4 to 8 poses and choose with `move::swap`.
- `T.samples = 6; T.samplesMax = 16;` for drafts of your own; `--draft` does it for you.
- If camera and lamp stand still, a drawing is used twice by itself and the film renders in half the time.
