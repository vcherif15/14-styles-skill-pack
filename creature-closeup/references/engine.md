# Engine: every call you need

Header-only C++17 in `engine/`. It follows light like a real camera does (path tracing on the processor), so shadows, reflections, glass, skin, fog and blur come out right by themselves. No libraries, no graphics card. Build with `bash tools/build.sh my-film/film.cpp` (Windows PowerShell: `tools/build.ps1`), which makes the program `film` next to it. Open a header when you need more than this page: `style.hpp` everything about animals, `frame.hpp` what a shot can do, `mat.hpp` materials, `mesh.hpp` forms, `scene.hpp` camera, sky, lamps, air, `finish.hpp` colour, `parts.hpp` trees, rocks, plants.

## Contents
1. A film · 2. Commands · 3. Units and places · **4. The eye · 5. Skin · 6. Parts of a head · 7. Feathers, hairs, drops · 8. Insects · 9. Water, breath, particles · 10. Lamps and camera for close-ups · 11. Something small** · 12. Forms · 13. Materials · 14. Light · 15. Sky and air · 16. Camera · 17. Finish · 18. Things that move and bend · 19. Words · 20. Time · 21. Speed and noise · 22. Mistakes that cost time

Sections 4 to 11 are in `style.hpp`, namespace `ht::animal`.

## 1. A film
```cpp
#include "film.hpp"
#include "style.hpp"
using namespace ht; using namespace ht::animal;
int main(int argc, char** argv) {
  Film film("Title", 1920, 1080, 24);                    // page size, frames per second. Tall: 1080, 1920
  film.look = wetLook();                                 // the finish for all shots; f.look changes one shot
  film.shot("opens", 4, [=](Frame& f, float t, float u) {   // t: seconds in the shot, u: 0..1
    const V c{0, 0, .02f}; const float w = .18f;          // middle and width of the picture in metres
    Eye e; e.shape = Eye::Slit; e.open = easeInOut(part(t, 1, .7f)); e.cover(w); e.put(f, "eye", at(0, 0, 0).turn(-12));
    light::lowSide(f, c, w); f.cam = close(c, mix(w, w * .9f, easeInOut(u)), -8, 5); f.cam.focusOn(e.lidAt(at(0, 0, 0).turn(-12)));
  });
  film.shot("next", 3, [=](Frame& f, float t, float u) { }, Join::Dissolve, .5f);   // Cut (default), Dissolve, Dip (black), Flash (white), Whip
  film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf"); film.caption(.2f, 2.8f, "First line");   // also saved as .srt
  film.sound = [&](Mix& m) { m.add(sfx::roomTone(film.seconds()), 0); };            // see sound.md
  film.preview = {1.5f, 14, 27};                         // the three pictures for stop 3
  return film.run(argc, argv);
}
```
A shot is a function of `t` only: no `rand()`, no counters, nothing kept between pictures. Use `rnd(id)` for chance. The engine calls the function more than once per picture (also for the end of the exposure, to get movement blur), so it must do nothing but describe the picture. Keep things in the same order in every picture, and make meshes, fonts and lists of places `static`.

## 2. Commands
| Command | Does |
|---|---|
| `film info` | list of shots with times, and which cleaner is in use |
| `film still 4.2 a.png --draft` | half size, few samples, 1 to 3 seconds. For framing and light |
| `film still 4.2 a.png` | one picture in full quality. `--scale .5`, `--samples 32` |
| `film sheet sheet.png --per 3` | contact sheet, one row per shot |
| `film passes 4.2 p.png` | clay, directions, distance (green = sharp), own colours; light only, fog, before cleaning, finished |
| `film check` | whole animal visible, nothing wet, too much shine, nothing dark, black or burnt pictures, subject not sharp or outside, camera inside a thing, noise, flicker, jumps and fast turns of the camera, text rules |
| `film previews folder` | the three pictures |
| `film sound out.wav` | only the sound |
| `film render out.mp4` | the film. `--from 3 --to 6` a part, `--draft` a quick look, `--crf 17` quality, `--silent`, `--fresh` make everything again |

`render` works in pieces of two seconds in the folder `out.mp4.parts`. If it stops, start the same command again: finished pieces are used. A new build starts from the beginning. Long renders: run them in the background. `HT_THREADS=8` in the environment leaves room for other work.

## 3. Units and places
One unit is one metre, and patterns, blur and fog are all in metres. Close-ups are built at studio size: eyeball radius .03, or the part about .1 wide, whatever the real size is. `Size` does the sums: `const Size s = Size::eye(9);` (eyeball of 9 mm), `s.mm(3)` = 3 real millimetres in the scene, `.size(s.real())` for things built in true metres. Do not scale an `Eye` or a skin with `.size()`: the pattern would not follow. Change `R` and the pattern size instead.
x goes right, y up, z towards the usual camera place.
```cpp
at(x, y, z)                                  // put it there
at(1, 0, 0).turn(30).tip(-10).roll(5).size(2)   // turned to the side, tipped forward, rolled, twice as big. The object turns around its own origin
at(p).move(0, .1f, 0)                        // a step in the object's own directions
at(p).along(d)                               // its y axis points along d (bottles, rods).  .face(d): its z axis looks at d (people, cars)
at(0, 1, 0).spin(axis, degrees)
Xf car = at(..); f.add(wheel, rubber, car * at(.8f, .3f, 1.2f));   // a part on a bigger thing
```

## 4. The eye
Middle at (0, 0, 0), looks along +z, angles in degrees. It has real layers: iris with depth, a clear cornea that bends light, the white, two lids that lie on the ball, a line of tears.
```cpp
Eye e;                                                   // then change what your animal needs
e.R = .03f;                                              // radius of the eyeball
e.shape = Eye::Slit;  e.pupil = .35f;                    // Round Slit Bar W Beads, 0 closed .. 1 wide
e.outline = [](float a, float k) { return V2{(.1f + .5f * k) * cosf(a), .3f * sinf(a)}; };   // or your own pupil: angle, 0..1 -> place, 1 = edge of the iris
e.iris = .85f; e.bulge = .12f;                           // iris / eyeball; how far the cornea stands out
e.in = hex("#C98A2B"); e.out = hex("#5A3410"); e.edge = hex("#1A1410"); e.white = {.6f, .55f, .48f}; e.veins = .3f;
e.fibres = 1; e.net = 0; e.metal = 0; e.seed = 3;        // threads (mammal, bird), dark net (frog, gecko), shine (fish)
e.shine = V{1, .12f, .03f} * .8f;                        // light that comes back in a torch beam
e.gaze = look(t, {-6, 0}, {9, 3}, 1.4f);                 // jumps from a to b at 1.4 s, with a tiny tremble
e.open = blink(t, 2.0f, .16f, .28f); e.lower = .9f;      // start, down, up in seconds. lower: share of the way done by the lower lid
e.up = 40; e.down = 32; e.corners = 64; e.sharp = .8f; e.tilt = 8;   // the opening. sharp .5 round .. 1 almond
e.thick = .10f; e.folds = 3; e.crease = 16; e.rim = {1.4f, 1, .7f}; e.rimWidth = 5;
e.third = part(t, 1, .12f); e.nose = 1; e.thirdMat = membrane({.6f, .6f, .62f}, .7f);   // third eyelid
e.lashes = 60; e.lashLength = .8f; e.tears = 1;          // tears = 0 under water
e.lids = false;                                          // fish, snakes, most geckos
e.face = [](V p) { return distance; };                   // the head around it, in metres
e.relief = relief; e.depth = .002f; e.skin = hide(relief, paint);
e.cover(w);                                              // builds as much head as the picture shows. After face
e.put(f, "eye", place, 480, true);                       // name, place, fineness, does it move? false = built once, faster
e.pupilAt(place)   e.lidAt(place, true)   e.headMesh(150)   // points for the focus; the head as a mesh, for feathers and drops
```

## 5. Skin
```cpp
// where the pattern lies: one unit = one scale
even(.004f)   growing(centre, 40)                        // same size everywhere; smaller towards a centre, 40 around it
flatRows({1,0,0}, {0,1,0}, .01f)   ringRows(centre, 44)   limbRows(a, b, 24)   // rows for scales()
// how it stands up
scales(rows, around, {length, width, point, keel, lift})   pebbles(space, flat)   warts(space, share, pore)
wrinkles(space, seed, stretch)   rings(direction, step)   bare(size)
layered(big, 1, small, .2f)   blended(a, b, [](V p) { return smooth(0, .03f, p.x); })
// colours
Paint c; c.base c.gap c.tip c.mottle c.lines c.spots c.spotSize c.spotShare c.wet c.gloss c.soft c.softDepth c.bleed c.fine c.pores c.metal c.film
Mat m = hide(relief, c);   beaded(m, .3f, .0022f)   mudded(m, .5f)   algae(m, .4f)
```
`ringRows` and `limbRows`: give the same number to `scales(rows, number)`, so the ring closes.
On your own form: push the mesh with the same relief, and hand over the resting place, so that the pattern stays when the form bends.
```cpp
const Mesh& m = f.each("snout", [=] { return meshed([=](V p) { Surf s; s.m = 0; s.d = (form(p, t) - .0015f * relief(p).h) * .6f; s.q = p; s.moved = true; return s; }, lo, hi, 420); });
f.add(m, hide(relief, c), at(0, 0, 0)).name("animal");   // the name lets `check` test the framing
```

## 6. Parts of a head
They take the distance `d` of what is there and give the new one.
```cpp
d = form::nostril(d, p, centre, out, along, size, open, bend, rim);     d = form::mouth(d, p, tube, gap, deep);
d = form::slits(d, p, first, step, along, out, n, length, open);        d = form::sucker(p, r, squeeze);        d = form::beak(p, length, high, wide, hook, lower);
f.add(teeth(points, tips, 14, [](float u) { return .02f; }, .3f, .25f), {enamel(), gum()}, place);
```
Materials: `keratin(light, dark, streaks, axis)` beak, horn, claw · `enamel()` · `gum()` · `tongue(colour, papillae)` · `membrane(colour, clear, veins, veinSize)` · `chitin(colour, film, pits, gloss)` · `slime()` · `drop()`.

## 7. Feathers, hairs, drops
```cpp
vector<Spot> s = spots(mesh, most, [](V p) { return .004f; }, [](V p, V n) { return n.y > 0; }, seed);   // places on a mesh: at most so many, how far apart, where
strands(s, length(p), radius, lay(p, n), messy, bend, parts)            // fur, bristles, whiskers. Material hairs(colour, gloss)
feather(wide, loose, seed, barbs)                                       // one feather, length 1
plumage(s, {feather(..), feather(..)}, lay, length, colour(spot), lift, messy)   // material plume(paint, film); in it h.p.x -1..1 across, h.p.y 0 root .. 1 tip, h.p.z number
drops(s, rMin, rMax, flat)                                              // real water. Material drop()
```
All of them are meshes: make them `static`.

## 8. Insects
`f.add(make::ellipsoid(rx, ry, rz, 90), facets({rx, ry, rz}, 70, colour, deep, film, camera, bandSize), place)`: 70 lenses across. The mesh stays smooth, every lens is made in the material. Head and legs: `chitin()`.

## 9. Water, breath, particles
```cpp
water(f, y, {{{x, z}, start, strength}, ...}, waves, deep, size);        // surface with rings. size = length of a small wave in metres
breath(f, from, direction, start, size, thick, length);                  // needs a lamp from behind
drift(f, c, w, amount, size);                                            // specks. Dirty water also needs f.air.fog and f.air.soak
```

## 10. Lamps and camera for close-ups
```cpp
light::lowSide(f, c, w, yaw, pitch, colour, beam);   moonFog(f, c, w, yaw, pitch, fog)   fromBelow   torch   lastSun   underLeaves     // whole set-ups: sky and lamps. Call one first
light::hard(f, c, w, yaw, pitch, power, colour, size, degrees);          light::strip(f, c, w, yaw, pitch, power, colour);   light::glint(f, c, w);   // one more lamp; glint = tiny lamp that only makes wet points. power 1 = the main lamp, whatever the size of the scene
light::mirrored(f, c, w, yaw, pitch, power, light::treeLine());          // a picture that only the wet eye and the drops see. After the set-up
f.cam = close(c, w, yaw, pitch, mm, sharp);  f.cam.focusOn(point);  f.look = wetLook();
```
yaw 0 = from the camera, 90 = from the right, 180 = from behind. `lowSide` and `fromBelow` leave the air black. For a visible beam in dirty water use `beam = true` or `moonFog`.

## 11. Something small
`tiny::gnat(flap)` with `tiny::gnatMats()`, `tiny::duckweed(seed)` with `tiny::duckweedMat()`, `tiny::needle(seed)` with `mat::leaf()`. All in true metres: `at(p).turn(60).size(s.real())`.

## 12. Forms
`f.add(mesh, material, place)`. Several materials: `f.add(mesh, {a, b, c}, place)`, one per part number. `f.add(...)` gives the thing back: `.hidden()` the camera does not see it, but its shadow and reflection stay · `.noShadow()` · `.colour(V)` multiplies the colour · `.copy(n)` a fixed number for things that come and go.

The same mesh may be added thousands of times, it costs almost nothing.
```cpp
make::box(w, h, d, round)          make::sphere(r)            make::ellipsoid(a, b, c)     make::cylinder(r, h, round)   make::cone(r1, r2, h)
make::lathe({{0,0},{.03f,0},{.04f,.09f},{0,.1f}}, true)        // turned: (radius, height) from bottom to top, on the axis at both ends. true = soft curve; the same point twice = a sharp edge
make::board({{x,y},...}, thick, bevel)                         // cut out: outline with y up. board({outer, hole, hole}, ...) has holes
make::gear(teeth, r, depth, hole, thick)      make::letters(font, "TEXT", height, thick)      make::torus(R, r)
make::tube({p0, p1, p2}, r0, r1)                               // cables, handles, branches. Or a function of u for the radius
make::floor(w, d)      make::card(w, h)                        // flat ground; upright sheet
make::terrain([](float x, float z) { return height; }, x0, z0, x1, z1, cell)
make::sheet([=](float u, float v) { return V{...}; }, nu, nv, thick)      // curtains, flags, waves, leaves
meshed([](V p) { return distance; }, lo, hi, res, sharp)       // any form from distance functions: solid::sphere ellipsoid box cylinder cone rod lathe board, melt, cutSoft, shell, Tube
```
Boxes, cylinders and lathe forms stand on y = 0. Sphere, torus and board have their middle at 0. `res` = cells along the longest side: 100 soft forms, 250 hero, 450 fine skin. `sharp = true` keeps hard edges.
Several materials from one distance function: return a `Surf` and use `add(s, d, 0); add(s, d2, 1);`, `addMelt(s, d, 1, .02f)`. `s.c` colours the place.
Change a mesh once: `.add(other, place)` joins (many small static things become one fast thing), `.number(2)` gives the part number before joining, `.colour(f)`, `.push(f)` real relief, `.bend(f)`, `.finer()`, `.smoothNormals(deg)`.
Free 3D models (glb, gltf, obj, stl, ply) keep their colours, pictures and relief: `static Mesh m = Mesh::load("x.glb"); m.fit(.3f);` then `f.add(m, at(...))`. `printf("%s", m.info().c_str())` lists the parts; `m.paint("name", mat::steel())`, `m.drop("floor")`, `m.upright('z')`. Draco and meshopt files must be unpacked first; the message says how.

## 13. Materials
Ready ones in `mat::`, all with small faults, because perfect surfaces look false:
- metal: `steel(rough) chrome() silver() gold() copper() aluminium() brass(age) bronze(age) brushed() iron(rust) rusted(amount) painted(colour, wear, gloss) metalOf(colour, rough)`
- made: `plastic(colour, rough) rubber() paper() cardboard() leather(colour) porcelain() glazed(colour) wax(colour)`
- wood: `wood(tone, lacquer, axis)` one piece, `planks(tone, width, length, lacquer)` boards. Tones: `mat::oak() pine() walnut() mahogany() greyed()`. The grain runs along x; axis `'y'` for legs and posts
- building: `plaster(colour, age) concrete() stone(colour) marble() brick(colour) tiles(a, b, size, rough) asphalt() cobbles()`, `parts::roofTiles()`
- cloth: `fabric(colour, threadsPerMetre, fuzz) velvet(colour) curtain(colour)` (light comes through)
- nature: `soil() sand() snow() grass() leaf() bark() skin(tone 0..1) ice()`
- clear: `glass(tint) crystal() pane()` (window) `dirtyPane() water(waves, deepColour)`
- light: `glowing(kelvin(2700), power)`, `pictured(picture("a.png"))`, `screen(picture("a.png"))`, `plain(colour, rough)`

Change one: `mat::brick().wet(.6f)`, `.wet(amount, puddles, rain)`, `.dirty(.5f)` corners, `.dusty(.4f)` tops, `.worn(.5f)` edges, `.scratched(.5f)`, `.with(colour)`, `.roughness(.2f)`, `.sized(.1f)` pattern ten times smaller, `.printed(picture, x, y, w, h)` a label.
Colours: `hex("#A03020")`, `grey(.5f)`, `kelvin(3000)`, or light amounts `{.2f, .05f, .02f}`. Real things lie between .02 and .85.

Your own: a `Mat` with numbers and a function that varies them.
```cpp
Mat m = mat::plain(hex("#7A8B5A"), .5f);       // fields: color metal rough coat coatRough sheen skin skinDepth bleed through glass ior tint tintDepth glow
m.vary = [](Hit& h, Surface& s) {
  float n = vfbm(h.q * 20.f, 4);               // clouds, about -.6 .. .6. Also vnoise, ridges (veins), cells (scales, pebbles)
  s.color = s.color * (1 + .4f * n);  s.rough += .2f * n;
  s.color = mix(s.color, V{.03f, .02f, .01f}, h.corner(.02f));       // dirt in corners, size in metres. h.edge(.01f): outside edges
  if (h.p.y > .5f) s.metal = 1;                                       // h.p: place on the object, for zones. h.q: shifted for every copy, for patterns
  if (h.first) h.bump([](V p) { return vnoise(p * 300.f); }, .0002f); // small relief, depth in metres. Last, after the colour
};
```
Skin, wax, milk, marble: `skin` = share of light that goes in (.3 to 1), `skinDepth` in metres (.002 to .01), `bleed` which colour travels furthest.

## 14. Light
Power is the light that arrives 1 metre away; twice as far is a quarter. So a lamp at .5 m needs power .25 for the same light. Only the relations matter, because every shot is measured and set to a normal brightness (section 17).
```cpp
f.panel(from, to, w, h, power, colour);                       // soft box, window light. Big and near = soft
f.spot(from, to, degrees, power, colour, radius, edge);       // a beam. radius .01 hard shadows, .1 soft. edge 0 sharp .. 1 soft
f.bulb(at, radius, power, colour);                            // glowing ball: bulbs, candles, street lamps. Out of focus it becomes a clean light spot
f.sun(height, turn, power, colour, size);                     // sun or moon. turn: 0 from the camera side (+z), 90 from the right, 180 against the camera
f.window(centre, w, h, facing);                               // not a lamp: says where the sky enters a room. Rooms need it
f.spot(...).pattern(gobo::blinds(9))   gobo::window(2, 3)   gobo::leaves()   .barn(.3f, .3f, 1, 1)   .visible()   .noFog()
```
Anything with a glowing material lights the scene too: neon letters, screens, lit windows. Hundreds of lamps are fine.
Start with one lamp. Key from the side or from behind, then a weak sky so shadows are not dead, then small lamps in the background.

## 15. Sky and air
`Sky::at(height, turn, power)` real sky and sun: 60 noon, 25 afternoon, 6 golden, below 0 twilight. `Sky::hour(17.5f, turn)`, `Sky::day() golden() blueHour() overcast() night() black()`, `Sky::studio(colour, power)` even weak light for tables and interiors. Fields: `haze` 0..3, `clouds` 0..1, `stars`, `sunSize` (4 = softer shadows), `shade` (.5 = harder contrast), `back` = plain colour behind everything, only for the camera.
```cpp
f.air.fog = .03f;                       // share of light lost per metre. Street .02, hall with shafts .03, table top .3, dirty water near the lens 1
f.air.height = 1.5f;                    // ground fog, thinner towards the top. 0 = everywhere
f.air.color, .soak = {.5f, .12f, .2f};  // colour of the fog; light it swallows per metre (water)
f.air.forward = .6f; .patchy = .5f; .lift = 1.5f; .wind   // glow around lamps that shine at you, clouds in it, brighter, drift
f.air.puff(centre, halfSize, density, swirl, rise);       // steam, smoke, breath: density 1 thin .. 10 solid
f.air.dust = 300; f.air.dustLo = {..}; f.air.dustHi = {..}; f.air.dustSize = .001f;   // specks per cubic metre. Table top: 10000 and .0002f
f.air.rain = .7f;  f.air.snow = .5f;    // falls around the camera. For wet ground add .wet(.9f, .6f, .7f)
```
Light shafts need three things: some fog, a strong lamp or sun, and something with holes in front of it. Look towards the light.

## 16. Camera
```cpp
f.cam = Cam::look(from, to, mm, fstop);               // 18 wide, 35 normal, 65 to 100 objects. fstop 2 shallow, 8 deep, 0 = everything sharp
f.cam = Cam::orbit(target, distance, yaw, pitch, mm, fstop);   // yaw 0 = from the front, 90 = from the right
f.cam.focusOn(point);  f.cam.focusOn(mix(a, b, easeInOut(part(t, 1, .8f))));       // rack focus
f.cam.dutch(5);  f.cam.handheld(t, .6f);  f.cam.shiftY = .2f;  f.cam.blades = 7;   // tilt, breathing hand, straight house walls, light spots with corners
static const Path way({p0, p1, p2, p3});  f.cam = way.fly(mix(.02f, .95f, u), mm, ahead, lean);   // one flight: looks ahead, leans into turns, even speed
f.subject(point, "name");                             // `check` tests that it is sharp and in the picture
V2 q = f.page(point);                                 // where a point is on the page, for labels
```
Blur is physical: a real macro distance (.2 m, 80 mm, f 4) has a few millimetres of sharpness. If too little is sharp, use a higher f-stop. Movement blur comes by itself, `f.shutter = 0` switches it off.

## 17. Finish
The engine measures the brightness of every shot once, in its middle, and keeps it for the whole shot. `f.look.exposure = -.5f` makes it half a stop darker. `f.look.automatic = false`: no measuring, for shots that must share one brightness or where a lamp is switched on.
`Look`: `exposure contrast saturation warmth tint shadows lights fade bw bwMix · bloom halation vignette fringe soft · band bandAt bandWidth bandTurn` (tilt-shift line) ` · grain damage bars` (2.39f) and `curve` (Film, Hard, Straight). Ready: `Look() natural() noir() miniature() archive() tealOrange() underwater()`.

## 18. Things that move, bend and break
- Moves as a whole: change its place with `t`. That is all.
- Bends or changes form: `const Mesh& m = f.each("name", [=] { return meshed(...t...); });` new for every picture. About .05 to .3 s for a hero.
- Built once: `static const Mesh`, or `f.once("name", [] { ... })`.
- Pattern on a bending form: give the resting place, `add(s, d, 0, restPoint)`, and use `h.q` or `h.p` in the material.
- A plate breaks: `static const auto p = make::shards(w, h, thick, hit, 60);` then `for (auto& q : p) f.add(q.mesh, glass, at(q.centre + way).spin(axis, deg));`
- Any form breaks: `shatter(form, lo, hi, seedsIn(lo, hi, hit, 40), 200)`, same use. Move every piece from its own `centre` and `id`, start pieces near the hit first. There is a hair of air between the pieces, so together they look cracked: show the whole form until the hit, then swap it for the pieces.

## 19. Words
Page units, y down. `f.text(font, "Text", x, y, style, colour)`, `f.textIn(..., part(t, .3f, .8f), colour, how)` (0 soft, 1 rise, 2 typed), `f.label(font, "Text", x, y, style, barColour, textColour, pad, open)` with even padding, `f.fill(shape::rect(...), colour, alpha)`, `f.line(points, width, colour, u)`. `TextStyle`: `size align tracking leading maxWidth`. Words that stand in the scene: `make::letters`.
Fonts: `DMSerifDisplay-Regular.ttf` film titles, `Anton-Regular.ttf` loud, `BarlowSemiCondensed-SemiBold.ttf` and `-Medium.ttf` labels and captions, `CourierPrime-Bold.ttf` and `-Regular.ttf` places and dates. Other scripts (Devanagari, Arabic, Thai) need joined letters this engine cannot make: keep them for the captions file.

## 20. Time
`part(t, start, length)` gives 0..1. Wrap it: `easeOut easeIn easeInOut overshoot spring`. `mix(a, b, x)`, `smooth(a, b, x)`, `remap`.

## 21. Speed and noise
A full 1080p picture of this style takes about 10 to 30 seconds on 14 threads, a `--draft` 2 to 4. A film of 30 seconds has 720 pictures, so plan 2 to 6 hours and tell the user before you start. Ways to make it shorter: `--scale .67` (1280 x 720, a bit less than half the time), the optional cleaner with `--samples 6`, `moving = false` for eyes that stand still, fewer drops and feathers, and rendering section by section with `--from` and `--to`. The skin paint is cheap; rays through big meshes, glass and feathers cost most. Set quality in this order: light it well, then `film.samples` (12; 20 for breath and much glass) or `f.samples` for one shot, then `film.bounces = 2`, which is enough for dark close-ups and saves time.
- Noise comes from light that is hard to find: a room without `f.window`, a tiny strong lamp seen only through glass or in mirrors, much `spread`. Change the light, not the samples.
- `film.steady = 1` lets every picture borrow from its neighbours, which removes flicker in `render`. 2 for hard cases, 0 off.
- Optional cleaner: Intel Open Image Denoise gives cleaner pictures with fewer samples. `tools/get_denoiser` shows what it would download; ask the user before you run it with `--yes`. Without it the built-in cleaner is used.
- Join static small things into one mesh, use the same mesh many times, keep `res` as low as the picture allows.

## 22. Mistakes that cost time
- Walls that only touch let sunlight through the crack. Let them overlap by a few centimetres.
- Closed forms only for glass: a glass needs an inside and an outside wall. A flat window is `mat::pane()`.
- Things float or sink: most forms stand on y = 0, a sphere needs `at(x, r, z)`.
- A new random number per picture (from `t`) makes things jump. Use `rnd(id)`.
- A `Mesh` made inside a shot without `static`, `once` or `each` is built again for every picture. Fine for a box, slow for a hero.
- Everything too clean and evenly lit looks like a computer picture. One lamp from the side, worn edges, some dust, shallow focus.
- An `Eye` or a skin scaled with `.size()`: the pattern does not follow. Change `R` or the pattern size.
- Fog that is right for a room is far too thick here: .02 to .08.
- A steep relief on your own form without `* .6f`: small holes.
