# Engine: every call you need

Header-only C++17 in `engine/`. No libraries. Build with `bash tools/build.sh my-film/film.cpp` (Windows PowerShell: `tools/build.ps1`), which makes the program `film` next to it. The code is commented; open a header when you need more than this page.

## Contents
1. A film · 2. Commands · 3. An exposure · 4. Materials · 5. Places · 6. Forms · 7. Kits and ready parts · 8. The person · 9. The page and type · 10. Shapes · 11. Time · 12. Speed

## 1. A film
```cpp
#include "film.hpp"
using namespace ht;
int main(int argc, char** argv) {
  Film film("Title", 1920, 1080, 24);                       // page size in units, frames per second. Tall: 1080, 1920
  static Font label(font("BarlowSemiCondensed-SemiBold.ttf"));   // fonts, forms and models are static: shots run after this block ends
  static Form ball = form::sphere(3);
  film.shot("hook", 3.0f, [=](Page& p, float t, float u) { /* t: seconds in the shot, u: 0..1 */ });
  film.shot("next", 4.5f, [=](Page& p, float t, float u) { }, Join::Scan, .6f);   // Cut (default), Fade, Scan, Blur
  film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf"); film.caption(0.2f, 2.8f, "First line");   // also saved as .srt
  film.sound = [&](Mix& m) { m.add(sfx::beep(), film.start("next")); };           // see sound.md
  film.preview = {1.5f, 14, 27};                            // the three pictures for stop 3
  return film.run(argc, argv);
}
```
Capture by value (`[=]`). A shot must depend only on `t`: no `rand()`, no counters, nothing kept between frames. Use `rnd(id)` for chance.

## 2. Commands
| Command | Does |
|---|---|
| `film info` | list of shots with times |
| `film still 4.2 a.png` | one picture at full size. `--scale .5` smaller, `--draft` coarser and faster |
| `film sheet sheet.png --per 3` | contact sheet, one row per shot |
| `film passes 4.2 p.png` | soft, hard, metal, thickness, before edges, picture. Also prints notes |
| `film check` | text off the page, overlaps, too short on screen, empty pages, exposure too pale or too dark, forms that are not closed, flicker, shots where nothing moves |
| `film previews folder` | the three pictures |
| `film sound out.wav` | only the sound |
| `film render out.mp4` | the film. `--from 3 --to 6` a part, `--scale .5` a quick look, `--crf 17` quality, `--silent` |

Long renders: run them in the background and look at the progress lines. `HT_THREADS=8` leaves processor cores free. In a cloud workspace with few cores render parts with `--silent`, join them with ffmpeg (`-f concat -safe 0 -i list.txt -c copy`) and add the sound from `film sound`:
`ffmpeg -i joined.mp4 -i out.wav -c:v copy -af loudnorm=I=-14:TP=-1.5:LRA=11 -ar 48000 -c:a aac -b:a 256k out.mp4`

## 3. An exposure
```cpp
Look look; look.exposure = 1.5f;
expose(p, t, [&](XRay& x, float t) {                        // called several times per picture, a little later each time: soft edges and motion blur
  x.cam = Cam::orbit({0, 5, 0}, 90, 20 + 10 * t, 12, 26);   // look-at point, distance, yaw, pitch, lens angle. Everything in cm and degrees
  x.put(ball, mat::glass().thin(.1f), At().move(0, 5, 0));  // form, material, place
  x.put(stone, mat::stone(), At().move(0, 5, 0), mat::water());   // 4th value: it sits IN water, so that much water is taken away
}, look, 6);                                                // looks per picture. 4 is fast, 10 is smooth
```
Use the inner `t` for everything that moves. `cam.flat = true`: parallel rays. `x.x, x.y, x.w, x.h`: the rectangle on the page. `x.project(V)`: where a point lands on the page (keep it in a variable outside, use it after `expose`).
For what is put afterwards: `x.fade(.4f)`, `x.wipe([=](float X, float Y) { return ...; })` with page units, `x.all()` ends both. `x.plate(shape, mat::lead(), .1f)`: flat metal on the detector.
`Look`: `exposure curve pull weigh show only() edge crisp grain lines scan scanFrom see grey dark base soft[7] hard[7] metal[7]`. Ready: `Look::colour() scanner() film() print()`. Change a ramp of seven colours for a brand, but keep white first and dark last.

## 4. Materials
`mat::` water flesh fat lung blood cartilage leaf wood hardwood paper cloth leather plastic rubber foam food amber · bone spongy tooth shell stone glass ceramic aluminium silicon · steel iron zinc brass copper tin silver lead gold tungsten · air.
`m.thin(.05f)` hollow, with walls of half a millimetre. `m.thin(.1f, .3f)` hard skin, 30 percent dense inside (bones, bread crust). `m.times(.4f)` porous. `m1 + m2` mixed. Own: `Mat{soft, hard, metal}` per cm.

## 5. Places
`At().move(x, y, z).turnX(d).turnY(d).turnZ(d).turn(axis, d).size(s)`: read from left to right, each step in the space of the one before. `a(V)` gives the point, `a * b` joins, `At::between(p, q)` stands with its y axis from p to q (screws, bolts, handles).

## 6. Forms
All closed, y is up, the origin is in the middle unless it says "stands on".
```cpp
form::box(w, h, d, round)   form::sphere(r)   form::ellipsoid({a, b, c})   form::torus(R, r)
form::cylinder(r, h, round) form::cone(r1, r2, h) form::pipe(r, wall, h)   // stand on y = 0; pipe is open at both ends
form::lathe({{r, y}, ...})                                  // turned. Up outside, down inside = a hollow vessel
form::tube(points, r)   form::tube(points, [](float u) { return .3f - .2f * u; })   form::smoothPath(points)   form::spring(R, wire, turns, h)
form::extrude(shape, depth)   form::board({{x, y}, ...}, depth)   form::letters(font, "WORD", size, depth)   form::gear(r, teeth, depth, hole)
form::screw(r, length)   form::nail(r, length)             // head at y = 0, tip downwards
form::sheet([](float u, float v) { return V{...}; })       // open surface: cloth, leaf, foil. Only its thin() counts
form::solid([](V q) { return solid::melt(solid::sphere(q, 3), solid::sphere(q - V{3, 2, 0}, 2), 1); }, {-4, -4, -4}, {6, 5, 4}, 120)   // any distance function of solid.hpp
form::from(mesh)   form::from(mesh, "part name")           // free 3D model, repaired, open edges counted
f.bend([](V p) { p.z += .05f * p.x * p.x; return p; })   f.hollow(.2f)   f.add(other, At())   f.call("name")   f.volume()
```
`solid::`: sphere ellipsoid box cylinder cone torus rod plane lathe board outline, `cut cutSoft melt shell mirrorX twist around`, `rotX rotY rotZ`. Make forms `static`, once, outside the exposure. Forms and kits built inside it (a bending wire, moving cloth) are allowed and get copied, but `form::solid` is too slow for that.

## 7. Kits and ready parts
`Kit k; k.add(form, mat, At, in); k.add(otherKit, At); x.put(k, At());`
`thing::battery(r, h) bulb(r) wire(points, r) bearing(R, hole, h) zip(points, size, shut) coin() key() board(w, h, seed) belt(length, width, run)`. Raw material for corners of a picture. The hero is built new.

## 8. The person
`Human h;` fields and moves stand in `modelling.md`, section 5. `h.put(x)`; or `auto pose = h.pose(); h.put(x, pose); At hand = h.where(pose, "hand_right"); V tip = h.fingertip(pose, false, 2);`
Other skeletons: `Rig::load("dog.glb")`, `Rig::joint`, `Rig::hang`, `Rig::play`, `Rig::follow`, `Motion::bvh`.

## 9. The page and type
Drawn from back to front, before or after an exposure. In colour an exposure lies over what is there like a film on a picture; in grey it covers it.
```cpp
p.wash(hex("#D9DEDF"));   p.fill(shape, ink, see);   p.line({{x1, y1}, {x2, y2}}, 5, ink, u);   p.image("a.png", x, y, w, h);   p.clip(shape); p.noClip();
TextStyle st; st.size = 60; st.align = Align::Center; st.tracking = .02f; st.maxWidth = 900; st.leading = 1.1f; st.turn = -4;
p.text(label, "WORD", x, baselineY, st, ink);   p.textIn(label, "WORD", x, y, st, part(t, .3f, .8f), ink, 0);   // 0 rise, 1 pop, 2 typed
p.label(label, "spring steel", x, y, st, bar, ink, u);      // text on a bar with even padding
p.pointer(label, "valve", thing, to, 50, ink, u);           // dot, line and text. thing and to are page points
st.size = fitSize(label, "WORD", 1600, 500);
```
Other scripts (Devanagari, Arabic, Thai) need letters joined by rules this engine does not know. Make such words as a picture, or keep them for the captions file.

## 10. Shapes
`shape::rect round circle ellipse ring burst arcBand poly line curve arrow cut torn`, with `.move .scale .turn .add`. y goes down on the page.

## 11. Time
`part(t, start, length)` gives 0..1. Wrap it: `easeOut easeIn easeInOut overshoot spring`. `mix(a, b, x)`, `smooth(a, b, x)`, `remap`.

## 12. Speed
A 1080p picture takes 0.3 to 0.7 seconds on a 14 thread computer, also with a full skeleton or a thousand parts. If it is slow: fewer `looks`, fewer triangles (`res` in `form::solid`, Decimate in Blender for scans over 500,000), one form drawn many times instead of many forms.
