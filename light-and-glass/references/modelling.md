# Glass, water, people and things that look real

## Contents
1. Study first · 2. Panes · 3. Vessels · 4. Liquids · 5. Drops, lenses, crystals, ice · 6. Other things that break · 7. People · 8. Solid forms and free models · 9. The one-second test

## 1. Study first
Look at real high-speed photos of your event (research notes from step 2): where do the pieces go, what is still whole, what does the liquid do, how big are the drops? Write down sizes in millimetres and times in milliseconds. Copy the physics, not the picture.

## 2. Panes
```cpp
static const lg::Pane pane = [] { lg::Pane p; p.w = 1; p.h = .8f; p.thick = .004f; p.hit = {.1f, .5f}; p.rays = 19; p.seed = 4; return p.build(); }();
```
x from the middle, y from the lower edge up, the pane stands at z = 0 and the place moves it. `rays` 11 (weak hit) to 30 (bullet), `first` radius of the smallest ring, `grow` 1.15 (crumbs) to 1.8 (long daggers). `Flight::hold = .3f`: only pieces within 30 cm of the hit let go, the rest stays in the frame, which is more real and faster.
A pane that nobody breaks: `mat::pane()` on `make::card(w, h)`, one flat sheet, very fast.

## 3. Vessels
Nine forms (`lg::Kind`), or your own outline: start on the axis at the bottom, go up the outside, over the rim, down the inside, end on the axis.
```cpp
static lg::Vessel cup = [] { lg::Vessel v({{0, 0}, {.03f, 0}, {.034f, .05f}, {.033f, .051f}, {.0315f, .05f}, {.028f, .006f}, {0, .005f}}, 1); v.crack(.03f, -90, 36); return v; }();
```
Walls .8 to 1.5 mm for good glasses, 3 to 5 mm for bottles, a thick bottom. `crack(height of the hit, side, pieces, seed)`: 30 to 45 pieces. The first time it takes about a second, then it is kept. Look at several seeds and take the one with the best big pieces.
Handles, stoppers, labels: separate meshes, moved with the piece they belong to, or gone before the break.

## 4. Liquids
`lg::filling(v.pro, height)` as long as the glass is whole, `lg::bodyOfWater(v.pro, height, e, push)` after the hit: it keeps the form of the glass for a moment, then tears. `lg::spray` for drops, `lg::crownMesh` for a splash in a thin layer. Colours with `lg::drinkOf(tint, depth)`: `depth` is the way after which light has this colour, so a small one makes strong wine. Beer and lemonade: a few hundred tiny balls of `mat::glass()` with `ior = .75f` as bubbles, or painted on the wall.
Pouring: `make::tube` or `meshed` with a rope that gets thinner downwards and twists (`rotY` with the height).

## 5. Drops, lenses, crystals, ice
Drops on a pane are flat caps (`lg::rainPane`). Big drops sag. `lg::lensMesh` needs air on both sides and shows things upside down when they are farther away than its focal length (roughly radius squared divided by thickness). `lg::crystalMesh`: take five to nine with other seeds, let them grow from one point. `lg::iceMesh`: clear outside, `ice(cloud)` cloudy inside.

## 6. Other things that break
Any form from distance functions: `shatter(form, lo, hi, seedsIn(lo, hi, hit, 40), 200)`, then fly the pieces with `lg::Flight`: `f.add(q.mesh, mat, place * fl(q.centre, q.id, e))`. Porcelain, plaster, chocolate, a lamp bulb (with a small flash: `f.bulb` for 3 ms), a mirror, sugar. Not for things that bend.

## 7. People
```cpp
Actor a(Head::Woman2);  a.head.blend(Head::Woman1, .4f);      // Woman1 Woman2 Man1 Man2: neutral heads that show nobody. Mix a new face for every story
a.cut = Cut::Bob;  a.hairdo.colour = {.10f, .05f, .02f};      // None Slick Short Waves Bob Bun. hats: None Fedora Wide Pillbox Cap
a.body.top = parts::Top::Shirt;  a.body.coat = mat::fabric({.35f, .38f, .42f}, 900);  a.collar = false;     // Shirt Coat Jacket Dress, neck: Open Tie Bow
a.head.detail = 2;  a.head.calm().alive(t);  lg::react(a.head, e);  a.play(f, "anna", place);  const V eyes = a.eyes(place);
```
- Values 0..1: `blink wide browUp worry browDown squint smile open pucker press stretch`; degrees: `gazeX gazeY nod look tilt`. Moods: `calm hard sad shock glad`. In extreme slow motion .2 to .4 is enough.
- `tone` 0 to 1 skin, `iris`, `lips`, `lashes`, `brows`, `stubble`, `wet`.
- `a.still = true` when nothing moves, `a.play(f, name, place, false)` for a head with bare shoulders.
- Behind glass and with soft light from the side these faces hold in close-up. Hair does not fly by itself; keep violent wind out of the story. No lip sync: the voice speaks over the picture.
- Another head: any licensed or CC0 model works. `Mesh::load("assets/head.glb")`, `m.fit(.30f)` with neck and shoulders, `mat::skin(.25f)`, hair from `Hairdo`. Licence into `credits.md`.
- Hands: `parts::Hand` for a hand that drops or catches a glass, from the side, softly lit.

## 8. Solid forms and free models
Things behind the glass can be simple, because they are bent and soft: `make::` forms, `meshed(...)`, free models from Poly Haven, Smithsonian 3D (CC0 items), Quaternius, Kenney (glb, gltf, obj, stl, ply, not Draco-packed). No famous characters, brands or labels of real drinks.

## 9. The one-second test
Look at the still, look away, look again. Can a stranger say what breaks, from where it was hit, and where to look? If not, change in this order: background tone, lamps at the edge, number of pieces, camera. Detail comes last.
