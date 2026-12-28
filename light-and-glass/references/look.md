# The look: numbers and reasons

## Contents
1. Light the edges · 2. Slow time · 3. How glass breaks · 4. Focus and lens · 5. Colour · 6. Light patterns · 7. Framing and movement · 8. The painted finish · 9. Words · 10. What breaks the look

## 1. Light the edges
You cannot light glass, only what stands around it. Photographers use two ways, and they are opposites:
| | Dark field | Bright field |
|---|---|---|
| Call | `lg::darkField(f, centre, size)` | `lg::brightField(f, centre, size)` |
| Background | almost black, `back` 0 to 4 | a bright wall |
| Edges of the glass | shine white | become dark lines |
| Good for | breaking, sparks, drama, night | clean forms, coloured liquids, explainers |
| Take care | the lamps must stay outside the picture, also when you look through the glass (`apart` bigger) | too much light eats thin edges: `look.exposure -= .3f` |

`size` is about the size of the scene in metres: .2 for a tumbler, .3 for a bottle, .5 for a window. A third way is the low sun from behind, `lg::sunThrough`: long coloured shadows, warmer and more natural.
Two lamps of different warmth (left 3500, right 8000 kelvin) make edges readable where many pieces overlap. A dark, shiny table doubles everything; a dull one makes it calm.
Glass in front of a person: light the person, keep the pane dark, and put one lamp so that it glides over the pane from the side.

## 2. Slow time
Real times are the best guide, because they give the order of things:
| What | Real time | Good `rate` | One second of film shows |
|---|---|---|---|
| a crack crosses a window | 0.3 to 1 ms | .0003 to .001 | half a millisecond |
| a vessel opens up | 2 to 20 ms | .008 to .015 | 10 ms |
| pieces fly | 20 to 150 ms | .015 to .03 | 20 ms |
| water keeps the form of its glass | up to 20 ms | .01 to .02 | 15 ms |
| crown of a splash | 10 to 60 ms | .015 to .03 | 20 ms |
| an eyelid starts to close | after 40 ms, closed at 85 ms | .04 to .08 | 50 ms |
| a head turns away | 70 to 280 ms | .06 to .15 | 100 ms |
| pieces reach the floor from a table | 380 ms | .1 to 1 | |

`static const lg::Slow slow{1.2f, .018f}; float e = slow(t);` gives real speed before the hit, a very short brake, and then `rate`. `release` lets time run again: this is a strong end. If one speed does not suit the crack and the pieces, cut: the crack in a close-up at .0005, the pieces in the next shot at .02.
Nothing in slow motion is ever quite still. If the picture freezes completely it looks like an error, so keep the rate above zero and let the camera glide.
Movement blur stays right by itself, because the engine works with the event time you use for the places of things.

## 3. How glass breaks
- Window glass: a star of straight rays from the hit, then rings between them. Small pieces near the hit, long daggers outside. Pieces fly in the direction of the blow and a little back.
- Vessels: big curved pieces, a cloud of small ones at the hit. The foot stays standing (`stay`).
- Safety glass of cars crumbles into small cubes: many rays, `grow = 1.15f`, small first ring, thickness .004.
- Mirrors: the same as a pane, with `mat::metalOf({.85f, .87f, .88f}, .01f)` as material.
- The ball or stone that hits is slower after the blow (about a third).
- Dust: a few hundred specks (`f.air.dust`) near the hit in the first milliseconds, lit from behind.

## 4. Focus and lens
Small things: 60 to 100 mm, f 5.6 to 8, distance .3 to .8 m. Window with a person: 50 to 85 mm, f 2.8 to 4. Focus on the plane of the hit; pieces that fly towards us get soft, and that gives depth. Then rack the focus to the face when the reaction begins: `f.cam.focusOn(mix(hit, eyes, easeInOut(part(t, 2.4f, .8f))))`.

## 5. Colour
Clear glass on a quiet dark ground, and one strong colour: the wine, one flower, one lamp. Edges of window glass are green (`windowGlass(.7f)`), old bottles green or brown, laboratory glass clear. Rainbow edges (`prismGlass`, `Look::fringe`) in one or two shots. `lg::cold()` for shock and science, `lg::warm()` for memory and food, `lg::jewel()` for sparkle on black.

## 6. Light patterns
`lg::pool` paints the bright spot with a sharp arc that a glass throws on the table, `lg::caustics(t)` the moving net of light under water, `lg::rainbow` the band of a prism. They lie on the side away from the lamp and move with the glass: when the glass breaks, move or fade them in the same moment.

## 7. Framing and movement
- One hero, two thirds of the picture height, the direction of flight has empty space.
- Before the hit the camera stands or creeps. After it, a slow arc of 10 to 20 degrees: every piece then flashes once.
- Never hand-held here. `easeInOut`, long.
- Three sizes tell a break: wide before, very near for the crack, middle for the flight. Then the face.
- Look through things: a drop turns the world round, a full glass is a lens, a broken pane shows ten little views.

## 8. The painted finish
`f.paint = Brush::oil();` paints the finished picture again. The strokes follow the direction of every surface, so a cheek stays round and a bottle turns. What it needs: clear forms, warm light from one side, few small things. What it hates: rain, hundreds of splinters, thin text.
- `Brush::fine()` faces, `Brush::oil()` still life and rooms, `Brush::rough()` big quiet pictures and backgrounds.
- `hold = 3` strokes change every three pictures, which looks hand-made. 6 is calmer, 1 boils.
- Give it a meaning: memory, dream, the calm after the break, "how it will be remembered". The change from real to painted works best on a cut in the middle of a movement.

## 9. Words
Few. DM Serif Display or Barlow, white, away from the glass. Words may stand behind the glass as solid letters (`make::letters`), then they bend and break with it: that is worth one shot.

## 10. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| Glass is not there | same tone in front and behind, no lamp at the edge | dark or bright field, never something in between |
| Plastic | too thick, too blurred, no dark lines | roughness 0, thin walls, narrow lamps |
| Confetti | all pieces the same size, all directions | small near the hit, long outside, `spread` under .6 |
| Computer game | everything explodes at once | pieces near the hit first (`Flight::wait`), foot stays |
| Grey soup of pieces | many layers of glass | fewer pieces, `hold`, simpler background |
| Nobody feels anything | glass without a person or a consequence | show what it means to somebody, after it |
