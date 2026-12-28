# Twelve visual styles under the microscope

Mix three to five of them in a film. Two shots in a row should not use the same one. The code is a sketch: subject, sizes and timing come from the user's story. `s` is the slide inside `observe(p, t, [&](Slide& s, float t) { ... }, optics)`.

| # | Style | Good for |
|---|---|---|
| 1 | Focus turns in | openings, first meeting |
| 2 | Living portrait | one animal or cell and its parts |
| 3 | The dye arrives | revealing what was invisible, cause and effect |
| 4 | Through the wall | eating, growing, being born, working inside |
| 5 | Hairs and whips | swimming, feeding, cleaning, fertilising |
| 6 | Tissue | leaf, skin, root, muscle, many cells one job |
| 7 | Division | growth, copying, healing, cancer |
| 8 | Glass houses | diatoms, pollen, shells, scales: pattern and beauty |
| 9 | Crystals | salt, sugar, snow, medicine, kidney stones |
| 10 | The crowd | bacteria, yeast, blood, plankton: numbers |
| 11 | The hunt | something wants something and something is in the way |
| 12 | The old slide | history, discovery, a collection |

## 1. Focus turns in
```cpp
s.view = {0, 0, 90, 0, mix(-50, 0, easeInOut(part(t, 0, 1.4f)))};      // x, y, height of the field, turn, focus
```
Hold the soft picture for half a second. Quiet clicks of the knob in the sound.
## 2. Living portrait
One body, its two or three named parts, open water. The camera follows it a little late.
```cpp
s.body(form, lo, hi, stuff::plasma().dyed(.04f), stuff::membrane().dyed(.03f, .1f), .5f); s.bead(kernel, 5, stuff::nucleus().dyed(0, .2f));
```
## 3. The dye arrives
```cpp
float in = smooth(-20, 20, mix(-60, 60, u)); s.body(form, lo, hi, stuff::plasma().dyed(.05f * in, .01f * in));   // the front runs over the picture
```
First the cell without colour, only relief. That contrast is the whole effect.
## 4. Through the wall
The event happens inside: put it at the focus, let the wall lie a little above. Dim the plasma dye, so the thing inside is the darkest place in the picture.
## 5. Hairs and whips
```cpp
for (int i = 0; i < n; i++) s.cilium(base(i), outwards(i), along(i), 10, t * 5 - i * .07f, stuff::hair(), .35f);   // neighbours start a little later: a wave runs over the row
s.flagellum(root, {1, .2f, 0}, 45, 3, 1.6f, 4, stuff::hair().dyed(.05f), .5f);
```
Grains in the water show the current: move them along the row and round the mouth.
## 6. Tissue
```cpp
static Tissue leaf = Tissue::loose(-200, -120, 200, 120, 34);           // or Tissue::files(...) for roots and wood
s.field([&](float x, float y) { auto c = leaf.at(x, y); float wall = 1 - smooth(.6f, 1.4f, c.wall); Stuff q; q.path = .5f * wall + .15f * (1 - wall); q.b = .7f * wall; return q; }, -200, -120, 200, 120);
```
Move the stage slowly. Let one cell differ, that is the story.
## 7. Division
One control from 0 to 1 per cell: thread ball, short thick chromosomes, line in the middle, two groups pulled apart, two kernels, new wall (plants) or a waist (animals). Get the real number of chromosomes or show that you do not count. Arms trail behind, the pulled point leads.
```cpp
s.strand({mid + V{-3, 2, 0}, mid, mid + V{-3, -2, 0}}, .7f, stuff::chromosome().dyed(0, .5f));   // a V shape that is pulled by its tip
```
## 8. Glass houses
Outline and pattern as a field: rows of pores with real spacing, ribs, a slit. `Optics::colour` .7 to 1.
```cpp
s.field([](float x, float y) { float d = -solid::ellipsoid({x, y, 0}, {40, 9, 1}); if (d < 0) return Stuff{}; float rows = .5f + .5f * sinf(x * 5); Stuff q; q.path = .10f * std::min(1.f, d / 1.5f) * (1.4f - .6f * rows * smooth(1, 2, d)); return q; }, -41, -10, 41, 10);
```
Spin it slowly, focus through it: the pattern comes and goes.
## 9. Crystals
```cpp
s.plate(outline, 6 * grow, 2, stuff::crystal());                         // flat top, slanted edges. Angles of the outline are fixed by the substance: look them up
```
They grow from the edge inwards the picture, fast at first. Angles stay the same while the size grows.
## 10. The crowd
Many small bodies as beads and short strands, each with its own size, turn and phase from `rnd(i)`. Two or three depths. One is different and keeps the focus.
## 11. The hunt
Two characters, one field of view. Show the distance, the approach, the touch, the end. No emotions painted on: speed, direction and a pause are enough.
## 12. The old slide
`Optics::relief` .3, warmer light, `slideLabel` with name, stain and year from the source, dust, a slow drift, Courier Prime. Cut from here to a living portrait: then and now.
