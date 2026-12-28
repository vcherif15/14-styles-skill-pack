# The look: numbers and reasons

Page units: a 16:9 page is 1920 x 1080 units, whatever the output size. The scene is in centimetres.

## Contents
1. How the picture comes about · 2. Exposure · 3. Materials · 4. The machines · 5. Framing · 6. Type · 7. Movement · 8. What breaks the look

## 1. How the picture comes about
A ray goes from the camera to every pixel. Where it enters a closed form it notes the distance, where it leaves it notes it again. The difference is the way through the material, in centimetres. Times how strongly the material stops X-rays, added over all forms: that is the **thickness** of the pixel.
- The total decides how dark the pixel is.
- The shares of soft, hard and metal decide the hue.
- Order does not matter. A key in front of a book and a key behind a book look the same. Depth has to come from movement and from size, never from covering.

This is why there is no light in this skill, and why every form must be closed: a ray that goes in must come out.

## 2. Exposure
`Look::exposure` is the one knob. 1 means true thickness at 60 keV, about what a baggage scanner sees.

| Subject | Start with |
|---|---|
| Human figure (`Human`), small metal things, batteries | 1 |
| Electronics, toys, shells, fruit | 1 to 1.5 |
| Thin wood, paper, leaves, insects, an instrument | 2.5 to 4 |
| Machines of thick steel | .3 to .6 |

- The curve is gentle at both ends: half a millimetre of plastic still leaves a tint, and 5 cm of steel is dark blue, not a hole. You can push the exposure far before something clips.
- Find it once per scene with `film passes`, then keep it. If it changes inside a shot, the material seems to change.
- True flesh is so thick that bones nearly vanish in colour. That is why `Human::flesh` is .075 of the truth. Film mode wants more, .3 to .5.

## 3. Materials
`mat::` values are real, per centimetre. Do not adjust colours, adjust the thing.

| Group | Colour | What belongs to it |
|---|---|---|
| soft | orange, brown when thick | water, flesh, wood, paper, plastic, cloth, leather, food, rubber, amber |
| hard | mint to teal | bone, tooth, shell, stone, glass, ceramic, aluminium, silicon |
| metal | light blue to blue-black | steel, brass, copper, tin, silver, lead, gold, tungsten |

- Aluminium is green on a real scanner too. Do not make it blue.
- A mixture: `mat::plastic() + Mat{0, .1f}` (plastic with chalk in it).
- `x.times(.5f)` for porous or powdery things: zinc powder in a battery, cast iron, felt.
- A story colour can come from the choice of thing: one copper coin in a loaf of bread is a red flag without red.

## 4. The machines
| Look | Good for | Notes |
|---|---|---|
| `Look::colour()` | most stories | clean white, all three colours |
| `Look::scanner()` | travel, security, smuggling, lists of things | harder edges, faint rows; use `cam.flat = true`, a scan line and two views |
| `Look::film()` | medicine, history, memory, suspense | bright is thick. Wash the page black first: `p.wash({0,0,0})`. Lead letters as labels |
| `Look::print()` | flowers, shells, art prints | grey the other way round: thick is dark on warm white paper. Exposure 3 or more |

One machine per film is calm. Two are fine if the change means something: colour for now, film for then.

Edge enhancement (`edge`, `crisp`) is what makes these pictures look like machines made them. .5 is normal, above 1 every edge gets a halo.

## 5. Framing
- One subject, 60 to 85 percent of the page, clean white around it. White is not empty here, it is the light.
- Leave a side free for words. Captions cover the lowest 12 percent in 16:9.
- Look for the angle where the parts separate. From the side a car is a mess, from three quarters above it is a drawing. Try yaw in steps of 15 degrees before you change the model.
- Very close is as good as very far: one lock, one tooth, one valve over the whole page.
- Repetition is beautiful in this style: rows of keys, teeth, seeds, springs. Vary size or angle a little, nothing real is a perfect copy.

## 6. Type
- Barlow Semi Condensed for labels and captions, 44 to 70 units, in the dark blue `#0B1A52` or the dark brown `#8A3507` of the materials.
- One thoughtful word: DM Serif Display, 110 to 200 units.
- Courier Prime for instrument read-outs and case numbers.
- Lead letters: `x.plate(...)` puts words on the film itself, they get blue or white like metal. Best for one letter, a date, a title.
- Pointers (`p.pointer`) stick to a part through `x.project`. Three per shot at most, one after another.
- Text in a box gets even padding on every side (`p.label` does it). Nothing touches an edge. A word stays 0.7 s plus 0.3 s per word.

## 7. Movement
- A slow turn of 20 to 60 degrees per shot explains what a still cannot. This is the standard movement of the style.
- One main action and one slow drift. The action happens inside: a gear turns, a bolt slides, a hand closes.
- Peeling, scanning, pulling apart: easeInOut, 1.2 to 2.5 seconds, then rest.
- Motion blur comes by itself, because every picture is made of several exposures. For very fast things raise `looks` to 8 or 10.
- Transitions: a hard cut, `Join::Scan` (the line uncovers the next picture), `Join::Fade` (two films on one light box). No spins.

## 8. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| Coloured glass | solid blocks without inner parts | wall thickness, screws, wires, seams |
| A blue or orange blob | too thick, too many layers | `thin()`, lower exposure, fewer things |
| A drawing | parallel rays and no movement in every shot | perspective, a slow turn |
| A game effect | glow, black background with colour, neon | clean white, or grey film |
| A cheap skeleton | bones made by hand, stiff pose | real data, weight on one leg, hands with something to do |
