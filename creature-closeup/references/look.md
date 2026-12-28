# The look: numbers and reasons

Build at studio size: the eyeball is .03 m in radius, or the part is about .1 m wide, whatever the animal is. The lamps, the blur and the ready skins fit that size. `Size` says how long a real millimetre is in the scene. "w" below is the width of the picture in metres, usually .10 to .25.

## Contents
1. One part · 2. Something small next to it · 3. Light · 4. Wet skin · 5. Dark and fog · 6. Focus · 7. Colour · 8. Framing · 9. Movement · 10. What breaks the look

## 1. One part
- The part fills 40 to 100 percent of the picture and is cut by at least one edge, better two or three. A form that floats free in the middle looks like a model on a table.
- Choose the width from the part: eye 3 times as wide as the opening between the lids, nostril 4 times, facets so that one lens is at least 8 pixels wide, a sucker 3 times.
- Two levels of detail are enough: the big form (brow, lid, cheek) and one kind of skin. A third level (hairs, drops) sits in a few places only.
- Detail gets smaller towards the part. Scales, hairs and feathers around an eye are the smallest of the whole animal. This one rule does more for belief than any texture.

## 2. Something small next to it
People cannot tell a lizard from a dragon without a ruler. Put one thing of known size in the picture, sharp or nearly sharp:
| Thing | Real size | Says |
|---|---|---|
| gnat | 3 mm | with an eyeball of 8 mm: a toad. With 40 mm: a horse |
| leaf of duckweed | 3 mm | pond, small animal |
| drop of rain on skin | 2 to 5 mm | works for everything |
| pine needle | 30 mm | big mammal, big bird |
| grain of sand | .3 mm | insect, tiny crab |

Drops cannot be bigger than about 6 mm, they fall apart. So big drops mean a small animal: on an elephant they are tiny. `Size` keeps this honest.

## 3. Light
One lamp makes the picture, a second one only draws an edge.
| Set-up | Call | Good for |
|---|---|---|
| Low side light | `light::lowSide(f, c, w)` | skin with relief, first choice |
| Moon and fog | `light::moonFog(f, c, w)` | breath, nostrils, outlines, secrets |
| From under water | `light::fromBelow(f, c, w)` | fish, whales, crocodiles, unease |
| Torch | `light::torch(f, c, w)` | discovery, fear, eyes that shine back |
| Last sun | `light::lastSun(f, c, w)` | birds, big mammals, warmth |
| Under leaves | `light::underLeaves(f, c, w)` | insects, frogs, rain forest |

- Turn the lamp to 60 to 100 degrees from the camera. Relief lives from grazing light: at 20 degrees all scales are gone.
- Lamp far to the side and skin flat to the camera: no highlight comes back, the skin looks dry. `light::glint()` is a tiny weak lamp that fixes this. Put it where a mirror lying on the skin would throw it into the lens: high in front for a head that stands like a wall (`lowSide` and `lastSun` already have this one), from behind (yaw 168, pitch 40) for skin that lies like a floor.
- A small lamp makes small sharp highlights. `hard(..., size)` is the lamp radius as a share of w: .04 to .08 wet, .2 soft and dry.
- Half of the picture stays dark. Do not fill the shadows. If a shadow hides something important, move the part, not the light.
- **The eye needs something to look at.** A cornea is a mirror. Give it a horizon with `light::mirrored(...)`, so the lamp is not its only reflection. What the eye sees can tell the story: a tree line, a fire, a person with a torch.

## 4. Wet skin
- Wet = clear film (`Paint::wet` .8 to 1) with low `gloss` (.06 to .14) over a rough skin with relief. The relief breaks the lamp into hundreds of points.
- Not everything is wet to the same degree. Folds, lid edges, nostrils and gums are wettest. The top of a brow dries first.
- `beaded()` gives fine beads in the skin, `drops()` real drops that bend the light. Twenty real drops are enough. Leave the pupil free.
- Light goes into skin (`soft` .3 to .6). A lid, an ear or a gill with the lamp behind it glows red. Reptile scales and chitin: .2 or less.
- Dry animals (elephant, tortoise, owl): `wet` .2 to .4, and let only the eye and the lid edge be wet. The contrast is beautiful.

## 5. Dark and fog
- Air: `f.air.fog` .02 to .08 for a picture of .2 m seen through a long lens. More, and the black turns grey, because fog fills the way between lens and animal too.
- Fog glows when the lamp is behind it. Then keep the lamp out of the picture and the look half a stop darker: `f.look.exposure = -.5f`.
- Dirty water: `f.air.soak = {1.2f, .3f, .35f}` with fog .5 and `drift(...)`. Red dies first, so skin turns green and grey.
- Water in front of the animal: `water(f, y)` at the lower quarter. Its mirror image doubles the part and hides the rest of the body for free.

## 6. Focus
- The sharp zone lies on the place where the story is: the edge of the lid, the pupil, the rim of the nostril. Not on the skin nearest to the lens.
- `close(target, w, yaw, pitch, mm, sharp)`: sharp .25 is a macro lens, .1 a dream, .5 when form matters. Always set `focusOn`.
- One focus pull per film is strong, three are a trick. .8 to 1.2 seconds, `easeInOut`.
- 90 to 120 mm gives calm proportions. 35 to 50 mm close up makes a snout grow towards us: only for threat.

## 7. Colour
- Two colours: the skin in a dull tone and the eye (or tongue, gill, facet) in a clear one. Keep skin colours between .02 and .25, only teeth and eye whites are lighter.
- Lamp warm and shadows cold, or the other way round. Not both warm.
- Real animals: take the colour from the photo, then make it a bit darker, wet things are darker than dry ones.
- Shimmer (`film` 250 to 450) only where the animal has it: beetles, flies, hummingbirds, some fish and snakes.

## 8. Framing
- Put the eye or the hole on a third, with darkness on the side it looks at.
- Horizontal picture: brow and water as two long lines. Vertical picture (9:16): turn the head, let the snout or the neck run from corner to corner.
- Captions need the lowest 12 percent (9:16: around three quarters down). Keep the waterline or plain dark there.
- Change between three sizes: the part, a detail of the part (iris fibres, one scale edge, one hair with a drop), and a wider one in which the outline is guessed.

## 9. Movement
- The camera drifts: 8 to 15 percent closer in 4 seconds, 2 to 8 degrees around. `easeInOut`.
- One action of the animal, slow. Big animals move slower: a lid of an elephant needs .5 to 1 second, a lid of a small bird .1.
- Life in the stillness: the pupil trembles, the flank rises with the breath, water glides, a hair shakes. Small and all the time.
- Eyes jump and rest, they never glide: `look(t, a, b, when)`. Tiny jumps of 2 to 4 degrees say "alive".
- 24 pictures per second. Shots of 3 to 6 seconds: people need time to understand what they see.

## 10. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| A rubber toy | one big soft highlight, no relief | smaller lamp, more relief, `gloss` .1 with variation |
| A computer picture | everything sharp and lit | sharp .25, one lamp, darkness |
| A stone | skin too rough and dry, no depth | `wet` .9, `soft` .4, fewer dark lines (`lines`) |
| A mosaic | all scales the same size | `growing(...)` or `ringRows(...)`, two sizes with `layered` |
| A glass marble | no lid touches the eye, no reflection | lids closer, `thick` .1, tear line, `mirrored` |
| A mask | nothing behind the part, or a cut edge | `cover(w)`, brow and cheek in `face`, dark background |
| A monster from a game | red eyes, spikes, slime everywhere | go back to the photo, take things away |
