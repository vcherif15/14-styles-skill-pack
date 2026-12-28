# The look: numbers and reasons

Page units: a 16:9 page is 1920 x 1080 units, whatever the output size. All sizes below are in these units.

## Contents
1. Dots · 2. Two plates · 3. Light · 4. Framing · 5. Type · 6. Paper and small mistakes · 7. Movement · 8. What breaks the look

## 1. Dots
| Use | Pitch (distance between dots) | Shape |
|---|---|---|
| Face, hand, anything with small features | 6 to 8 | Round |
| Normal subject, half the page | 8 to 11 | Round |
| Big simple form, floor shadow | 11 to 16 | Round or Disc |
| Background tone behind a subject | 18 to 28 | Round, light (ink .05 to .3) |
| Loud pop moment, dots as things | 14 to 24 | Disc |
| Hard mood, money, machines, history | 7 to 10 | Line |

- **Two sizes make depth.** Fine dots on the subject, coarse dots behind it or in front of it. When both have the same size, subject and background melt together.
- **Test the smallest feature:** an eye, a finger or a button needs at least six dots across, or it disappears. Come closer, or make the pitch smaller.
- **Phones:** below pitch 6 at 1080p, video compression turns dots into mush. For small phones stay at 8 or more.
- **Angle:** 45 degrees for the black plate, because the eye notices upright rows. If the colour also gets dots, give it 75 or 15. Two grids at the same angle make ugly patterns.
- **The grid stands still.** The picture moves under it, like light through a printed sheet. This gives the living sparkle of the style. Only fix the grid to a surface (`Paint::grid`) when a round thing should feel wrapped in dots, for example a balloon, a ball or a sail.
- **Dark areas are paper holes in ink,** not bigger dots. `Dot::Round` does this by itself.

## 2. Two plates
- Black ink carries the light. The colour carries the meaning.
- One thing per shot in colour, under a quarter of the page. Decide what it is in the concept and keep it for the whole film: if red is "the message", red is never a random background.
- The main subject itself may be all colour in its one big moment, even if that fills more than a quarter. Then the shots around it stay black.
- A shot can have no colour at all. Then the colour hits harder when it comes back.
- Colour can be flat (strongest) or carry black dots for its shadow side. Leave a white highlight on shiny things.
- Palettes that work: paper `#F6F0E1` with ink `#15161C` and one of: vermilion `#E4412B`, cobalt `#1F4FD8`, golden yellow `#F2B01E`, green `#0E8A5F`, pink `#F0568C`. Yellow is too light for words, so use it for shapes. For a night story turn it round: `look.paper` dark blue `#141B33`, `look.key` cream `#F3EAD3`, and print with `render(...).night()`. Now the light is ink and the dark is paper.

## 3. Light
Halftone lives from middle greys. Flat front light gives blank paper and no dots.
- Start with one lamp from the side, 45 to 70 degrees, a bit above: `Light::lamp(-55)`. The subject then has a light side (small dots), a turning zone (middle dots) and a shadow side (dense dots).
- Aim for about a third light, a third middle, a third dark on the main subject.
- Let the shadow fall on the page (`scene.ground(0)`). It anchors the subject and makes a second graphic shape.
- Turn the lamp slowly during a shot, 10 to 30 degrees. The dots breathe and the form explains itself.
- Dark things (hair, black coats, tyres) need a rim light or a paper gap, or they become a black hole: `Paint::rim = .6f`, `Render::gap = 4`.
- White things need a darker background tone or an outline: `Render::line = 3`.
- `Light::noir()` for threat, `Light::flash()` for press photos, `Light::below()` for unease.

## 4. Framing
- One subject, large: 50 to 80 percent of the page height. Crop it on purpose, for example through the hat or the elbow, never exactly at a joint.
- Captions cover a strip near the bottom (the lowest 12 percent in 16:9, around three quarters down in 9:16). Keep feet, hands and labels out of it.
- Leave a quiet area of blank paper, a quarter to half of the page. That is where words go.
- Change size between shots: detail, whole, very close. Three shots of the same size feel like slides.
- Think of a magazine page: subject off-centre, big type, lots of air.

## 5. Type
- **Loud:** Anton, capitals, 180 to 420 units high. One to three words.
- **Magazine:** DM Serif Display, 90 to 200 units, for a thoughtful line or a name.
- **Labels, numbers, captions:** Barlow Semi Condensed, 44 to 70 units.
- **Documents and quotes:** Courier Prime.
- Two typefaces per film. Nothing under 32 units.
- Text in a box gets even padding on every side (`page.label` does it). Text never touches an edge or the subject by accident. If a word crosses the subject on purpose, let the subject cover part of it.
- A word stays long enough to read it aloud twice: about 0.7 s plus 0.3 s per word.

## 6. Paper and small mistakes
These come with `Look` and should stay small: colour plate 1 to 2.5 units off (`slipX`, `slipY`), rough ink, paper fibres, a few blank specks. More than 4 units off looks broken, unless a printing mistake is the point of the shot.

## 7. Movement
- Every shot has one main action and one slow drift (camera, lamp or subject). Two main actions compete.
- Use `easeInOut`, `easeOut`, `overshoot`. Linear movement looks like a slide show.
- Hits land on a frame: fast in, a tiny overshoot, then rest. Put the sound on the same frame.
- 24 frames per second. Cut on the word, not after it. A cut every 2.5 to 5 seconds, longer for a big picture that keeps changing.
- Transitions belong to the print world: a hard cut, dots that open (`Join::Dots`), a print sweep, a zoom into one dot that becomes the next picture. No fades, no spins, no page curls.

## 8. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| A photo filter | same dots everywhere, no composition | bigger subject, blank paper, coarse and fine dots |
| Clip art | flat shapes filled with dots | build a form and light it |
| Grey fog | low contrast, ink .3 to .6 everywhere | raise `Light::power`, narrow `lo`/`hi`, brighter paper side |
| A black blob | too much shadow or black material | rim light, paper gap, lighter ink on the material |
| Comic book | outlines on everything, many colours | light instead of lines, one colour |
| Flicker | brightness fitted per frame, or random numbers per frame | fixed levels, `rnd(id)` instead of `rand()` |
