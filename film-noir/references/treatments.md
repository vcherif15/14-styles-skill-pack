# Thirteen visual styles inside film noir

Mix three to five of them in a film. Two shots in a row should not use the same one. Every entry says what it is good for and how to build it. The code is a sketch: people, places and timing come from the user's story. `a` is an `Actor`, `e` its eyes (`a.eyes(place)`).

| # | Style | Good for |
|---|---|---|
| 1 | Half a face | the main person, a decision |
| 2 | Stripes of the blind | being watched, waiting, lying |
| 3 | The lamp at the corner | opening, loneliness, a meeting |
| 4 | The man in the door | arrival, threat, news |
| 5 | The shadow comes first | fear, power, somebody without a face |
| 6 | The match | a short truth, closeness |
| 7 | The staircase | falling deeper, chase, dizziness |
| 8 | The great hall | small person, big system, waiting |
| 9 | Glass and mirror | two sides of a person, distance |
| 10 | Evidence | facts, objects, numbers, documents |
| 11 | The rack focus | what matters changes |
| 12 | The city as witness | time passes, maps, chapters |
| 13 | Card and voice | flashback, chapter, ending |

## 1. Half a face
```cpp
a.head.hard(.4f).alive(t); a.head.look = 16; a.play(f, "anna", at(0, 0, 0)); const V e = a.eyes(at(0, 0, 0));
noir::night(f); noir::key(f, e, 75, 12); noir::rim(f, e, -140, .4f); noir::portrait(f, e, -8, 1.1f);
```
The head turns slowly into the lamp or out of it. That is the whole shot.
## 2. Stripes of the blind
```cpp
noir::blinds(f, e + V{mix(-2.9f, -2.2f, u), 1.1f, 1.7f}, e, 22, 1, 30);      // the lamp moves, the stripes wander
```
Put a plain wall about one metre behind the head, so the stripes go on there. Decide which stripe lies on the eyes.
## 3. The lamp at the corner
```cpp
auto p = noir::streetCorner(f, t); a.body.handsInPockets = true; a.play(f, "man", at(p.mark).turn(p.turn)); f.cam = p.cam; f.cam.handheld(t, .3f);
```
The sets are a start: change the front (`noir::Front`), the props and the frame, so that no two films share a corner.
## 4. The man in the door
```cpp
const Xf door = at(0, 0, -3); noir::doorway(f, door, 1); a.play(f, "guest", door.move(0, 0, -.2f));     // build a wall with a hole: make::board({outer, hole}, .2f)
```
The room in front stays black. He waits, then takes one step, and his shadow reaches our feet.
## 5. The shadow comes first
A lamp low on the ground, the person between lamp and wall, the camera sees only the wall. Nearer to the lamp means a bigger shadow. `.hidden()` keeps the shadow of a thing that the camera must not see: `f.add(mesh, mats, place).hidden()`.
```cpp
f.spot({0, .25f, 3}, {0, 1.8f, -2}, 60, 40, {1, 1, 1}, .008f);
```
## 6. The match
```cpp
noir::night(f, .0003f); noir::match(f, e + V{-.03f, -.20f, .15f}, t, .6f); a.head.gazeY = -12 * (1 - part(t, 1.6f, .5f)); f.look.automatic = false;
```
Black, a scratch, a flare, a face, black. Set the brightness by hand (`look.exposure`), because an empty first second must stay black.
## 7. The staircase
```cpp
auto p = noir::stairs(f, 5); f.cam = p.cam; f.cam.roll = 14 * u; a.play(f, "she", at(p.mark).turn(p.turn));
```
Look down the well while the camera turns very slowly. For an explainer every floor is a year or a step.
## 8. The great hall
```cpp
auto p = noir::station(f, t, 11.7f); a.play(f, "traveller", at(p.mark)); f.cam = p.cam;     // 11.7 = the time on the clock
```
One person, much floor, shafts of light. The person walks from one shaft into the next: `a.body.walk(t * .9f)` and move the place by 1.36 m per phase.
## 9. Glass and mirror
A pane with rain between us and the person, or a mirror: `f.add(make::card(.6f, .9f), mat::metalOf({.8f, .8f, .8f}, .02f), place)`. In the mirror we see another side of the face, or somebody who stands behind us.
## 10. Evidence
```cpp
f.add(make::floor(3, 3), mat::planks(mat::walnut())); noir::telephone(f, at(-.1f, 0, 0)); noir::key(f, {0, .05f, 0}, -100, 25, .5f, 1.2f); f.look = noir::crisp();
```
Things on a table under a hard lamp, very near. Documents: real wording, Courier Prime, as a picture on `make::box(.21f, .001f, .297f)` with `mat::paper().printed(...)`. A number becomes an object: 400 matches, one of them burning.
## 11. The rack focus
Something near (glass, hand, telephone) and somebody far. `noir::rack(f, near, far, part(t, 1, 1))` on the word that matters.
## 12. The city as witness
Fronts, windows that go out one after another, neon, a car that passes, steam. Lit windows can be a chart: every window is a thousand people. Give `Front::lit` the share. Wide, slow, music only.
## 13. Card and voice
```cpp
noir::card(f, "Three days earlier", part(t, .2f, .6f));     noir::title(f, "THE LONG WINTER", part(t, .3f, .5f), 190, "a case in four parts");
```
Two seconds of silence or one sentence of the narrator. At the end `noir::iris(f, f.page(e), part(t, 1.5f, 1.2f))` closes on the last thing we should remember.
