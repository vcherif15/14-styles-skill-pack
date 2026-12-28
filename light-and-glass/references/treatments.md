# Thirteen visual styles inside light and glass

Mix three or four of them in a film. The break itself comes once. Every entry says what it is good for and how to build it. The code is a sketch: things, places and times come from the user's story. `e` is the time of the event: `static const lg::Slow slow{1.2f, .018f}; const float e = slow(t);`

| # | Style | Good for |
|---|---|---|
| 1 | The waiting | the second before, tension |
| 2 | The star | a hit, a first doubt, a rule is broken |
| 3 | The burst | the turning point |
| 4 | Behind the pane | a person, two sides, distance |
| 5 | The late reaction | what it means to somebody |
| 6 | The crown | small cause, big effect, joy, food |
| 7 | World in a drop | another view, nature, hope |
| 8 | Rain on the window | memory, thinking, a quiet chapter |
| 9 | The row of glasses | comparing, numbers, explainers |
| 10 | The lens | research, truth, looking closer |
| 11 | Crystal and prism | many sides, science, luxury |
| 12 | Ice | cold, preservation, melting, time |
| 13 | Painted | memory, calm, ending (bonus finish) |

## 1. The waiting
The glass is whole, the thing that will hit it is already near. Real speed, or already slow.
```cpp
f.add(ball, mat::steel(.08f), at(hit + V{e < 0 ? 6 * e : 2 * e, 0, 0}));     // 6 m/s before the hit, a third of it after
```
## 2. The star
```cpp
lg::Slow s; s.hit = .8f; s.rate = .0004f;  lg::playPane(f, pane, fl, place, s(t), lg::windowGlass());
```
Very near, a little from the side, so the crack surfaces flash. Let it stop before it reaches the frame: `lg::playPane(f, pane, fl, place, std::min(s(t), .00025f), ...)`. A crack that waits is stronger than one that arrives.
## 3. The burst
```cpp
lg::playVessel(f, v, fl, {}, e, lg::clearGlass(), .09f);  if (e > 0) f.add(f.each("w", [=] { return lg::bodyOfWater(v.pro, .15f, e, {1, .1f, 0}); }), wine);
lg::spray(f, hit, {1, .3f, 0}, e, 80, wine, 2.2f, .002f);  lg::darkField(f, {0, .13f, 0}, .3f, .6f);
```
Choose the best picture of the flight (often 15 to 25 ms after the hit) and stay near it as long as the voice needs.
## 4. Behind the pane
```cpp
a.play(f, "anna", place); const V eyes = a.eyes(place); f.add(make::card(1.6f, 1.2f), mat::pane(), at(eyes + V{0, -.6f, .3f}));
```
Two lights: warm on the person, a cold thin one that glides over the pane. Reflections of our side lie over the face: put lit things behind the camera. Breath on it: `lg::misted(...)` with a wiped place.
## 5. The late reaction
```cpp
a.head.calm(); lg::react(a.head, e);  f.cam.focusOn(mix(hit, eyes, easeInOut(part(t, 2.4f, .8f))));
```
Slower rate than for the pieces: .05 to .08. The first 40 ms the face does nothing, and that is what makes people hold their breath. Then lids, then brows, then the head. Tell the check about it: `lg::prepare(film, {{"shot", 1.2f, 2.6f}})`.
## 6. The crown
```cpp
f.add(f.each("crown", [=] { return lg::crownMesh(e, .02f, 16); }), lg::milk());  f.add(make::floor(3, 3), lg::milk(), at(0, -.0005f, 0));
```
Before the hit a drop falls (`make::sphere(.0025f)`). Milk and paint show form, clear water shows light. From 10 to 40 ms it is most beautiful.
## 7. World in a drop
A drop or a glass ball near the lens, the scene far behind it: it shows the scene upside down and sharp, while the scene itself is soft. Focus on the picture inside the drop, a little in front of its middle.
## 8. Rain on the window
```cpp
lg::rainPane(f, at(eyes + V{0, -.35f, .16f}), .9f, .7f, t, 700, .004f);  f.cam.focusOn(eyes + V{0, 0, .16f});
```
Soft light spots behind (`f.bulb` far away), a face half sharp. Slow, for one or two sentences.
## 9. The row of glasses
```cpp
for (int i = 0; i < 5; i++) { f.add(v.whole, lg::clearGlass(), at(-.3f + .15f * i, 0, 0)); f.add(f.each("fill" + std::to_string(i), [=] { return lg::filling(v.pro, .10f * value[i] * easeOut(part(t, .3f * i, .8f))); }), lg::drinkOf(colour), at(-.3f + .15f * i, 0, 0)); }
```
Glasses that fill up are a bar chart. Same glass, heights from real numbers, bright field, labels under them with `f.page`.
## 10. The lens
`lg::lensMesh(.04f, .012f)` over a photo, a map, a text or a coin: `.tip(90)` to look through it. It moves, we read what it shows. The rim: `make::torus(.041f, .003f)` in brass.
## 11. Crystal and prism
```cpp
f.look = lg::jewel(); f.samples = 32; f.add(lg::crystalMesh(.02f, .10f, 6, 3), lg::prismGlass(.05f));  lg::rainbow(f, from, to, along);
```
Turn it slowly: every face flashes at another moment. Expensive, so one shot.
## 12. Ice
`lg::iceMesh(.03f, seed)` with `lg::ice()`. Something frozen inside: put the thing in the middle of a bigger block. Melting: the size falls, the edges get rounder (`mix` two seeds or a bigger round), drops run down.
## 13. Painted
```cpp
f.paint = Brush::oil();     // or film.paint = Brush::fine(); for the whole film
```
The same shot as before, now painted: calm after the noise. Hold it longer than you think.
