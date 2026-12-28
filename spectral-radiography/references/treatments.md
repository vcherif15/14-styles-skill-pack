# Twelve visual styles inside radiography

Mix three to five of them in a film. Two shots in a row should not use the same one. The code is a sketch: subject, sizes and timing come from the user's story. `x` is the exposure inside `expose(p, t, [&](XRay& x, float t) { ... }, look)`.

| # | Style | Good for |
|---|---|---|
| 1 | Slow turn | the main thing, first meeting |
| 2 | On the belt | a question, a search, a list of things |
| 3 | Two views | proof, a hidden thing found |
| 4 | Peel | from the cover to the core |
| 5 | Only the metal | a mechanism, a surprise, a weapon that is a corkscrew |
| 6 | Pulled apart | how something is built |
| 7 | The machine runs | how something works |
| 8 | Real bones | people, work, sport, music, age |
| 9 | Hospital film | medicine, history, evidence |
| 10 | Growth | shells, plants, seeds, eggs |
| 11 | Inside view | flying through walls |
| 12 | Same outside, other inside | comparison, fakes, before and after |

## 1. Slow turn
```cpp
x.cam = Cam::orbit({0, 0, 0}, 90, mix(-25, 15, easeInOut(t / 4)), 12, 24); x.put(thing, At().turnZ(20));
```
## 2. On the belt
Parallel rays, the thing moves through the picture or the line reads it.
```cpp
Look look = Look::scanner(); look.scan = easeInOut(part(t, .1f, 2));
x.cam = Cam::orbit({0, 0, 0}, 60, 0, 0, 12); x.cam.flat = true; x.put(bag); x.put(thing::belt(120, 30, 20 * t), At().move(0, -12, 0));
```
## 3. Two views
Two calls of `expose`, each with its own rectangle, the same things in both. The second camera looks from below or above. White panels on a grey page, one label each.
```cpp
x.x = 60; x.y = 60; x.w = 1800; x.h = 600;             // first view
x.cam.eye = {0, -300, 0}; x.cam.at = {0, 0, 0}; x.cam.flat = true; x.cam.fov = 4;   // second view, from below: left stays left
```
## 4. Peel
```cpp
x.put(core); x.wipe([=](float X, float) { return smooth(line - 30, line + 30, X); }); x.put(cover); x.all();   // a circle, a torn edge or noise work as well
```
Put a thin line where the wipe is. Peel in the order a person would open the thing.
## 5. Only the metal
```cpp
Look look; look.only(mix(1, 0, u), mix(1, 0, u), 1);   // the soft and the hard things fade out
```
Hold it for two seconds. People read the leftover shapes like a puzzle. Then bring the rest back.
## 6. Pulled apart
One axis, parts in their real order, distances that grow with the size of the part. Pointers with materials: "spring steel", "glass", "nothing".
```cpp
x.put(lid, a.move(0, 6 * open, 0)); V2 at = x.project(a({0, 6 * open, 0})); /* after expose: */ p.pointer(label, "lid", at, {at.x + 120, at.y - 160}, 50, dark, part(t, 1.6f, .7f));
```
## 7. The machine runs
Every moving part gets its position from one number, the crank angle or the key press, so nothing can go out of step. Teeth: angle2 = -angle1 * teeth1 / teeth2. Slow it down to a speed where the eye can follow one part.
## 8. Real bones
```cpp
Human h; h.walk(t * .9f); h.place = At().move(0, 0, h.stride() * t * .9f); h.look = 15; h.put(x);
```
Close: `h.only = "right hand"`. Things he holds are placed by you, on the point the hand reaches for. See `modelling.md`, section 5.
## 9. Hospital film
```cpp
p.wash({0, 0, 0}); Look look = Look::film(); Human h; h.flesh = .35f; x.cam = Cam::orbit({0, 125, 0}, 260, 180, 0, 15);   // from behind, as chest films are taken
x.plate(layout(label, "L", 220, 260, st).all(), mat::lead(), .1f);     // side marker: his left side is on the left of the picture when we look from behind
```
Never write a diagnosis, a name or a hospital on it unless it is in the sources.
## 10. Growth
A control from 0 to 1 that adds chambers, rings, roots or leaves one after another. Thin walls overlap and draw the pattern by themselves.
```cpp
for (int i = 0; i < n; i++) { float a = i * 20 * DEG, r = 2 * powf(1.06f, i); x.fade(clamp(grow * n - i)); x.put(bubble, mat::shell().thin(.08f), At().move(r * cosf(a), r * sinf(a), 0).size(r * .3f)); } x.all();
```
## 11. Inside view
The camera goes through the wall. Allowed here, and it still reads, because nothing hides anything. Wide lens (`fov` 50 to 65), slow, end on one part that fills the page.
## 12. Same outside, other inside
Two things side by side at the same scale and exposure. First the outline of both (`mat::plastic().thin(.1f)`), then the insides fade in at the same time. Hold.
