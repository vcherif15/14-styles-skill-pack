# Thirteen visual styles inside the close-up

Mix three to five of them in a film. Two shots in a row should not use the same one. Every entry says what it is good for and how to build it. The code is a sketch: species, sizes, colours and timing come from the user's story and your research. All calls are in `style.hpp`; `using namespace ht::animal;` saves typing. `c` is the middle of the picture, `w` its width in metres.

| # | Style | Good for |
|---|---|---|
| 1 | The eye opens | hooks, waking up, being seen |
| 2 | The pupil | attention, light, danger, falling in love |
| 3 | The breath | life, cold, waiting, size of the hidden body |
| 4 | Waterline | hunters, two worlds, double picture |
| 5 | Landscape of skin | a riddle at the beginning, chapter openings |
| 6 | The small visitor | size, tension, humour |
| 7 | Into the detail | how it works: one scale, one hair, one lens |
| 8 | The tool | teeth, tongue, claw, sucker, beak, barb |
| 9 | Torch in the dark | discovery, fear, eyes that shine back |
| 10 | Light through skin | ears, gills, lids, wings, unborn life |
| 11 | What the eye sees | the outside world as a reflection |
| 12 | After the rain | calm, drops, feathers, insects |
| 13 | Same part, other animal | comparison, evolution, statistics |

## 1. The eye opens
One second of closed lid that looks like ground. Then it opens slowly, the pupil finds its size, everything is still again.
```cpp
Eye e; e.shape = Eye::Bar; e.lower = .9f; e.open = easeInOut(part(t, 1.2f, .7f)); e.pupil = mix(.6f, .3f, easeOut(part(t, 1.7f, .8f)));
e.relief = skinRelief; e.skin = skinPaint; e.cover(w); e.put(f, "eye", at(0, 0, 0).turn(-12));
light::lowSide(f, c, w); f.cam = close(c, w, -8, 5); f.cam.focusOn(e.pupilAt());
```
Which lid moves is biology: see `modelling.md`, section 3.

## 2. The pupil
The iris fills the picture, w = 2.2 * the eye opening. Only the pupil changes, .4 to .9 seconds. Fibres stretch with it by themselves. Say with light or sound why it changes: a door, a flash, a step.
```cpp
e.pupil = mix(.75f, .2f, easeOut(part(t, 1.5f, .5f))); f.cam = close(e.pupilAt(), mix(.075f, .06f, u), -6, 3, 120, .3f);
```

## 3. The breath
Nostril at the edge of the light, lamp from behind, cold air. The hole opens, the breath comes, the hole closes. The time between two breaths tells the size: mouse 100 a minute, person 15, whale one in many minutes.
```cpp
const float open = smooth(.6f, 1.2f, t) * (1 - smooth(2.6f, 3.3f, t));
d = form::nostril(d, p, centre, out, along, .05f, open, .5f);        // inside the distance function of the snout
light::moonFog(f, c, w); breath(f, holeInTheScene, out, .8f, .12f);
```

## 4. Waterline
The part comes halfway out of black water, the mirror image closes the form. Rings start where the skin leaves the water. Nothing else moves.
```cpp
water(f, -.034f, {{{0, .10f}, .5f, 1}}, .4f);                        // height, rings {x z}, start, strength; then the small waves
light::lowSide(f, c, w, -72, 10); f.cam = close(c, w, 5, 4);          // camera low: the flatter you look, the better the mirror
```

## 5. Landscape of skin
No eye, no hole, no outline: only rows of scales, wrinkles or feathers in grazing light, like a coast from the air. Slow flight along it. At the end one breath lifts it: `* (1 + .02f * sinf(...))` on the form.
```cpp
Relief r = scales(flatRows({1,0,0}, {0,0,1}, .012f), 0, {1.8f, 1.04f, .3f, .3f});
f.add(m, hide(r, paint), at(0, 0, 0)).name("animal"); light::hard(f, c, w, -88, 7);
```

## 6. The small visitor
A gnat, a drop or a falling leaf comes near, sits down, and the big animal answers with one movement, or does not. The visitor is sharp, the big part a little soft; pull the focus when the answer comes.
```cpp
const Size s = Size::eye(35);  f.add(tiny::gnat(.4f * sinf(t * 40)), tiny::gnatMats(), at(way.point(u)).turn(40).size(s.real()));
f.cam.focusOn(mix(gnatPlace, e.pupilAt(), easeInOut(part(t, 2, .9f))));
```

## 7. Into the detail
Three pictures of the same place, each about five times closer: the part, a few scales, one edge with a hair or a drop. Hard cuts on the beat, the same lamp direction. Change the numbers of the skin between them (`even(.012f)`, then `even(.05f)`), do not only zoom.

## 8. The tool
Show the edge that works, then show it working. One label at most.
```cpp
f.add(teeth(jaw, {0, -1, .1f}, 14, [](float u) { return .012f + .02f * sinf(PI * u); }), {enamel(), gum()}, at(0, 0, 0)).name("animal");
Mesh s = meshed([=](V p) { return form::sucker(p, .02f, squeeze); }, {-.024f,-.024f,-.024f}, {.024f,.024f,.02f}, 200);
```
Teeth: wet, slightly yellow, darker at the gum. Clean white teeth look like a toothpaste advertisement.

## 9. Torch in the dark
Black. A cone of light wanders over skin and finds the eye. Many hunters' eyes send the light back: only from the direction of the lamp, and only if the species has such a mirror (look it up).
```cpp
e.shine = V{1, .12f, .03f} * (.9f * k);                              // k = how well the beam hits the eye, 0..1
light::torch(f, mix(beamStart, eyePlace, easeInOut(part(t, .5f, 1.6f))), w);
```

## 10. Light through skin
The lamp stands behind an ear, a gill, a closed lid or a wing. It glows, veins are dark. Thin sheet: `membrane(colour, clear, veins)`. Thick skin: `Paint::soft` .8, `softDepth` .004. Front light off.

## 11. What the eye sees
The eye fills the picture and stays still. In the wet cornea something approaches: a line of trees, a door, a flame, a person. `paint(x, y)` draws it, x and y from -1 to 1, y up. Keep it slightly unclear.
```cpp
light::mirrored(f, at0, .1f, -20, 20, .12f, [=](float x, float y) { V k = sky(x, y); return near(x, y, t) ? V{0, 0, 0} : k; });
```

## 12. After the rain
Fine beads everywhere (`beaded`), a few real drops (`drops`), one of them grows, slides and falls. Last sun or light under leaves. The falling drop is the action; the animal answers with a blink.

## 13. Same part, other animal
The same framing, light and movement for three to six animals, cut hard on a beat. Everything the same except the animal: then the difference is the story. One function with the animal as its parameter keeps the pictures equal.
```cpp
static void eyeOf(Frame& f, const Eye& e, float real) { ... }         // same camera, same lamp
```
