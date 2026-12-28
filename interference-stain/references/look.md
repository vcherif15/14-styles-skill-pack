# The look: numbers and reasons

Page units: a 16:9 page is 1920 x 1080 units, whatever the output size. The scene is in micrometres (um).

## Contents
1. How the picture comes about · 2. Relief · 3. Dyes · 4. Focus · 5. Background and dirt · 6. Framing · 7. Type · 8. Movement · 9. What breaks the look

## 1. How the picture comes about
Light comes from below, goes through the slide and into the lens. For every pixel the engine adds up two things along the way:
- **the light path:** thickness times refractive index. Light is slower in plasma than in water, so a cell delays it. Two rays that pass a hair apart are delayed by different amounts where the thickness changes, and when they meet again that difference becomes brightness. A slope towards one side is bright, away from it dark, flat ground is grey. This is interference contrast.
- **the dye:** how much of each dye the light has to cross. Red dye swallows green light, so thick pink parts look deep pink, thin ones pale.

So a picture is made of a thickness map and two dye maps. There is no surface and no lamp.

## 2. Relief
- `Optics::from` 135 degrees: bright edge upper left. People read light from above, so bumps stay bumps. Never change it inside a film.
- `relief` 1 is a normal microscope. .5 to .7 for thick, strongly dyed tissue. 1.5 for pale living things without dye.
- `colour` lets steep edges run into interference colours (straw, blue). .35 is a hint, .9 is a show: crystals, diatoms, mica.
- `relief = 0` is plain bright field, the look of hospital slides.
- Path numbers are real index differences: plasma .03, starch .15, oil .12, glass shell .10, a watery hole below zero. Below zero turns bump into dent, which is how the eye tells a vacuole from an oil drop.

## 3. Dyes
| Pair | Reads as | True use |
|---|---|---|
| eosin + haematoxylin | pink body, blue-violet kernels | the classic tissue stain (H and E) |
| eosin + methylene blue | pink and clear blue | blood, bacteria with host cells |
| neutral red + methylene blue | cherry food balls, blue kernels | weak, on living pond animals |
| safranin + fast green | red wood, blue-green soft walls | plant stems, roots |
| acetocarmine + fast green | deep red chromosomes, green plasma | squash slides of root tips |
| iodine + lugol (on starch) | yellow-brown, starch blue-black | potato, seeds, leaves |
| crystal violet + safranin | violet and red rods | Gram stain of bacteria |
| none + own colour | relief with green or orange | living algae |

- The code of a dye is per um of thickness. Aim for thickness times dye between .3 (pale) and 1.2 (deep). A 20 um cell wants about .04, a 3 um kernel .3.
- One dye covers large areas and stays light, the other is for the few important things and may be strong.
- If the story needs a stain that does not exist, you may choose freely, but do not name a real stain on the label then.

## 4. Focus
- `View::focus` is the z that is sharp, `Slide::depth` how thick the sharp layer is (1 um for strong lenses, 5 to 10 um for a whole animal), `Slide::blur` how fast things get soft.
- Put about a third of the things out of focus: big soft shapes far behind, one soft thing in front now and then.
- Turning the focus (`focus` from 40 to 0 in 1.2 seconds) is the best opening of this style, and a good cut: `Join::Blur`.
- A living focus breathes: add `.6f * sinf(t * .9f)`.
- Parts of one body may lie at different z. Then hairs in front get soft while the kernel is sharp, which makes the thing round.

## 5. Background and dirt
Cream `#FFF6DE`, a little uneven, darker in the corners. `Optics::light` can be cooler (`#F4F6F2`) for modern lenses, never pure white. Dust, grains and bacteria that drift (`debris`) give scale and depth. A bubble under the glass (`airBubble`) is black at the rim and bright in the middle. Two bubbles are charm, ten are a mistake.

## 6. Framing
- Subject 40 to 75 percent of the page height, open water around it. Off-centre, moving into the empty side.
- One very close shot per film: a mouth, a row of hairs, a wall. One very wide: many of them.
- Zoom slowly. Real microscopes change lenses, so a jump from 200 um to 40 um may also be a hard cut with a click.
- Captions cover the lowest 12 percent in 16:9. The scale bar stands lower left at x 90, y 985, or upper left if captions are long.

## 7. Type
- Barlow Semi Condensed for labels, the bar and captions, in dark brown `#2B2620`, never black.
- One thoughtful word: DM Serif Display. Old slides: Courier Prime on a `slideLabel`.
- Latin names: genus with a capital, species small. Write them as they stand in your source.
- Pointers (`p.pointer`) through `s.toPage`. Three per shot at most, one after another.
- Text in a box gets even padding on every side. Nothing touches an edge. A word stays 0.7 s plus 0.3 s per word.

## 8. Movement
| What | How it moves |
|---|---|
| small grains, bacteria that do not swim | jitter, `Slide::brown`, the smaller the faster |
| plasma | streams slowly in loops, a few um per second |
| cilia | 10 to 30 beats per second, in waves. In real time they blur, so slow them to 3 to 7 and say "slowed down" if it matters |
| flagella | waves from the root to the tip |
| crawling cells | the front flows first, the rest follows |
| contractile vacuole | fills slowly over 5 to 20 s, empties in a blink |
| cell division | hours. Time lapse: say so |
| the slide | drifts 1 to 3 um per second, small jolts when touched |

One main event per shot, one slow drift. Use `easeInOut`, `smooth`, `spring`; living things never move at a constant speed.

## 9. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| A 3D render | front light, hard reflections, everything sharp | path and dye only, thin focus |
| Jelly sweets | too much dye, thick skin, no grains | paler dye, thin skin, inner life |
| A cartoon | faces, eyes where none are, bright colours | real parts, two dyes |
| A wallpaper | same cell copied | size, turn and phase from `rnd(id)` |
| A school drawing | every part labelled at once | one pointer when the voice says it |
