# The look: numbers and reasons

Page units: a 16:9 page is 1920 x 1080 units, whatever the output size. All sizes below are in these units.

## Contents
1. Choosing inks · 2. What an ink does · 3. Overlaps · 4. Grain · 5. Light · 6. Framing · 7. Type · 8. Paper, slip and wear · 9. Movement · 10. What breaks the look

## 1. Choosing inks
Take one dark ink that carries the shadows and one bright ink that carries the feeling. A third ink is light (yellow, sunflower, mint) and fills large areas. `riso("Teal")` finds an ink by its real name; `film inks chart.png` prints the whole family of colours you get.

| Pair | Where they meet | Feels like |
|---|---|---|
| Fluorescent Pink + Teal | deep blue `#002354` | the classic, warm against cool |
| Fluorescent Pink + Blue | dark violet `#002074` | loud, young, night |
| Sunflower + Blue | forest green `#00510B` | nature, summer, travel |
| Orange + Teal | almost black `#003416` | strong contrast, history, food |
| Fluorescent Orange + Federal Blue | aubergine `#3B2538` | calm, serious, old books |
| Aqua + Fluorescent Pink | purple `#5B358B` | sweet, dreams, water |
| Fluorescent Pink + Yellow | signal red `#F73E00` | heat, joy. No dark ink here: add Blue or Teal |

Trios that work: Blue + Fluorescent Pink + Yellow (nearly every colour), Blue + Fluorescent Pink + Sunflower (warm), Teal + Fluorescent Pink + Yellow (fresh). Black is honest but kills the third colour: use it only for text or drawings in line.
The first drum in the list is the reference and has no slip. Put the ink with the finest drawing first.

## 2. What an ink does
- **Light ink or colour ink.** One drum carries light and shadow, the others carry hue and meaning. When two drums both carry the shading, the picture turns muddy and the slip looks like a mistake.
- Write the job of every ink in one line before you code: "Blue is night and shadow. Yellow is the moon. Pink is danger, used three times."
- A shot can hold one ink back. The second drum then arrives as an event (`p.pass`).
- Colours are recipes: `ink(PINK, .8f) + ink(BLUE, .3f)`. For a wanted colour ask the solver, `Separation(film.look).solve("#C47A4A")`, and check how far off it is. Skin, wood and sky are never exact. A brave wrong colour is better than a weak right one.

## 3. Overlaps
- **Overprint** (`over`, `tone`, `print(t, true)`): the ink below stays and a new colour appears. Use it where the two things belong together.
- **Knock-out** (`fill`, `print(t)`, `cut`): the thing in front stands on blank paper and keeps its own colour. A thin line of paper shows where the drums slip. That is part of the look.
- One strong trick: a big flat shape of the light ink (sun, moon, window) behind the subject, and the subject overprinted. Where it crosses the shape it changes colour, outside it does not.
- Total ink stays under two full layers in most places. Three solid inks on top of each other give one black hole.

## 4. Grain
| Use | Screen |
|---|---|
| Everything, normal | `Screen::grain(2.4f)` (the default) |
| Close view, large soft areas, strong mood | `Screen::grain(3.2f)` to `4` |
| Fine detail, faces, small features | `Screen::grain(2.0f)`, not below: video turns it into fog |
| Background tone, pop, cloth | `Screen::dots(14 to 28, angle)` in one drum only |
| Water, wood, speed | `Screen::lines(9 to 14, angle)` in one drum only |

- **Solid next to soft.** At least one large flat solid area and one soft grain gradient per shot. The eye needs both.
- Two drums with dots need angles 30 degrees apart, or ugly patterns appear. Dots on one drum and grain on the other is safer and looks better.
- Gradients go from solid to nothing (`fade::line`), not from half to a little less than half.

## 5. Light
- Start with one lamp from the side, 45 to 70 degrees, a bit above: `Light::lamp(-55)`. About half the subject in its light recipe, a third in shadow, the rest grain between them.
- The light recipe has one or two inks, the shadow recipe adds the dark ink on top. Never build a shadow from the dark ink alone on a coloured thing: it would look like a hole.
- Leave blank paper for the highlight (`Paint::gloss`). It is the brightest thing you have.
- `Paint::hard = 1` cuts light and shadow into two flat areas, like cut film. Mix hard and soft things in one picture.
- The shadow on the ground is one clean shape in one ink (`scene.ground(0, ink(BLUE, .7f))`). Over another ink it makes the third colour by itself.
- Turn the lamp slowly during a shot, 10 to 30 degrees.

## 6. Framing
- One subject, large: 50 to 80 percent of the page height. Crop it on purpose, never exactly at a joint.
- Big simple geometry behind it: a circle, a band, a diagonal, a hill. Riso prints are posters.
- Leave a quiet area of blank paper, a quarter to half of the page. That is where words go.
- Captions cover a strip near the bottom (the lowest 12 percent in 16:9, around three quarters down in 9:16). Keep feet, hands and labels out of it.
- Change size between shots: detail, whole, very close. Three shots of the same size feel like slides.

## 7. Type
- **Loud:** Anton, capitals, 180 to 420 units. Big enough to carry two inks and to show the slip.
- **Magazine:** DM Serif Display, 90 to 200 units.
- **Labels, numbers, captions:** Barlow Semi Condensed, 44 to 70 units, one ink only.
- **Documents and quotes:** Courier Prime.
- Two typefaces per film. Nothing under 32 units. Paper letters cut out of a solid bar are the sharpest small text: `p.label(...)`.
- Text in a box gets even padding on every side (`page.label` does it). Text never touches an edge or the subject by accident.
- A word stays long enough to read it aloud twice: about 0.7 s plus 0.3 s per word.

## 8. Paper, slip and wear
- Cream `#F7F1E1` is safe. Coloured paper works too: pale yellow `#F6E27A`, pink `#F4C6CF`, light blue `#CFE0E8`, grey `#D8D5CC`. Every ink is then darkened by the paper, so choose fewer and stronger inks.
- `slipX`, `slipY` 1 to 3 units per drum, in different directions. `look.jitter` moves it a little from drawing to drawing. Over 4 units looks broken, unless the slip is the story.
- `look.grain` (tooth and pinholes), `look.tracks` (marks of the rollers) and `drum.wear` (uneven ink) stay near 1. Turn `wear` down to .5 when small type sits in a solid.
- `look.boil = 1` gives every drawing its own grain, as if it had been printed again. For a long calm close-up, or when you zoom, set `p.look.boil = 0`.

## 9. Movement
- 12 drawings per second (`film.drawings = 12`) in a 24 frame film: each print stays for two frames. This is what printed animation looks like. 8 is rougher, 0 is smooth and feels like a computer.
- Every shot has one main action and one slow drift (camera, lamp or subject). Two main actions compete.
- Use `easeInOut`, `easeOut`, `overshoot`. Linear movement looks like a slide show.
- Hits land on a drawing: fast in, a tiny overshoot, then rest. Put the sound on the same frame.
- Cut on the word, not after it. A cut every 2.5 to 5 seconds, longer for a big picture that keeps changing.
- Transitions belong to the machine: a hard cut, `Join::Drums` (one plate changes after the other, so for a moment two pictures share the inks), `Join::Sweep`, `Join::Grain`. No fades, no spins.

## 10. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| A photo filter | same grain everywhere, no flat areas, no plan for the inks | big solid shapes, one ink per job |
| Mud | three inks everywhere, two drums carry the shading | light ink and colour ink, more blank paper |
| Clip art | flat shapes only | one real form with a lamp |
| A broken printer | slip over 4 units on everything | 1 to 3 units, or one planned big slip |
| Digital | smooth gradient, exact edges, smooth movement | grain, slip, 12 drawings per second |
| Noise in the video | grain under 2 units, very low bitrate | grain 2.4 or more, `--crf 17` |
