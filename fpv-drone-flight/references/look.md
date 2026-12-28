# The look: numbers and reasons

All sizes are in metres, one unit is one metre. The world must have real sizes, or the speed is wrong.

## Contents
1. Height and speed · 2. Turns and bank · 3. Close to the lens · 4. Openings · 5. Lens and frame · 6. Fog and light shafts · 7. Light · 8. Wet ground · 9. Life · 10. The ending · 11. What breaks the look

## 1. Height and speed
| | Height | Speed | Feels |
|---|---|---|---|
| Ground run | .4 to .9 m | 5 to 9 m/s | fast, although it is not |
| Between things | 1 to 3 m | 7 to 12 | skill, danger |
| Before an opening | middle of the opening | 6 to 8 | breath held |
| After it | climbing | 12 to 16 | free |
| Above the trees | 15 m and more | 14 to 25 | calm, although it is fast |
| Ending | where the view is best | 2 to 4 | awe |

What people feel is speed divided by distance. 8 m/s at half a metre is wild, 20 m/s at 40 metres is slow. So make it faster by flying **lower**, not by raising the speed. Fastest and slowest speed should differ by a factor of 3.

## 2. Turns and bank
- The engine leans the camera as physics wants it: speed squared divided by the radius. A turn of 20 m radius at 10 m/s gives 27 degrees. 15 to 35 degrees is beautiful, above 40 people lose the horizon.
- Curves need room: radius at least twice the speed in metres (10 m/s, 20 m). Points that are too close together make jerks.
- Swing out before a turn, like a skier: a small move to the left before a long right turn.
- Never two hard turns directly after each other in opposite directions without a straight piece of half a second.
- Before the ending the horizon becomes level.

## 3. Close to the lens
- Something within 1.7 m at least every five seconds: branches, ferns, columns, cables, lamps, chains, door frames. `check` lists all near misses.
- Three depths in every picture: near and blurred by movement, the way in the middle, something far away in the fog that we fly towards.
- Things on **both** sides, and now and then above: hanging cables, beams, leaves.
- Keep .4 m free around the line, or the lens touches things.

## 4. Openings
1.5 to 4 m wide. Narrow enough to doubt, wide enough to see through. People must see the opening a second before we go through, with a brighter or differently coloured world behind it. Fly exactly through the middle and straight: `through()` does both.

## 5. Lens and frame
- 15 to 20 mm. Wide lenses make speed. The horizon lies in the middle or slightly above it.
- Everything sharp (`fstop = 0`). A flying camera has no shallow focus.
- The way ahead lies in the middle third of the frame, the camera looks half a second ahead.
- Movement blur: `f.shutter` .3 (set by `air::`). .5 is softer, 0 stutters.
- 9:16 works well in narrow worlds (lanes, canyons, forests): use 20 to 24 mm.

## 6. Fog and light shafts
Fog is the most important tool. It separates near from far, hides where the world ends, and makes light visible.
| Place | `f.air.fog` | `f.air.height` |
|---|---|---|
| clear day | .002 to .004 | 60 |
| wood or ruin in the morning | .015 to .02 | 16 |
| evening in the lane | .015 | 22 |
| hall, cave, ship | .015 to .03 | 0 |

- Outside the fog must end at some height, otherwise no sky light reaches the ground and everything turns black.
- Shafts need holes: leaves, windows, a broken roof. Fly **towards** the light or across it, never with the sun in the back.
- Later in the flight the fog may open: set `f.air.fog` with `t`.

## 7. Light
- One strong light with a direction (low sun, 6 to 15 degrees, 130 to 200 degrees turned, so against the camera), a weak cool sky, and small warm lamps.
- **Warm against cool:** `air::blue` with lamps of 2700 to 3000 kelvin. Lamps show the way: put them where the flight is going, before turns and beside openings.
- Fewer, stronger lamps are better than many. A lamp every 8 to 12 m. Below 2500 kelvin everything becomes orange soup.
- The brightness follows the flight slowly from dark to bright places, like an eye (`film.flight(name, fl, draw, .65f)`). 0 keeps one exposure, 1 makes every place equally bright and kills the drama of the last opening.

## 8. Wet ground
`.wet(.85f, .5f)` on every floor. Puddles double every lamp and make the floor rush. Open water: `pool()`. Dry worlds (canyon at noon) live from hard shadows instead.

## 9. Life
Small things that move by themselves make the world true: `drift` (leaves, ash, snow) rushes past the lens and is the cheapest way to more speed. `birds` near the ending give its size. A chain or lamp that swings, water that runs, steam from a grid (`f.air.puff`). Not more than three kinds.

## 10. The ending
- Seen first through the last opening, small, in the fog. Then it grows.
- The camera climbs, slows down and turns its look with `gaze` onto it.
- Rule of three: the ending takes a third of the picture, a third is air, a third is what lies in front of it.
- The brightest place of the whole film lies on it or behind it.
- 2.5 seconds or more under 4 m/s. The last frame would make a good poster.

## 11. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| A museum visit | constant speed, too high, nothing near | lower, change speeds, things beside the way |
| A roller coaster | too many turns, too much bank | straight pieces, larger curves, `lean = .6f` |
| A game from long ago | bare ground, repeated pieces, no fog | fog, wetness, three sizes of things, other turns and seeds |
| A slide | the camera moves sideways or without leaning | `Flight` does the bank; do not set the camera by hand |
| Orange soup | many warm lamps, thick fog, no cool light | fewer lamps, 2800 kelvin, more sky |
| Flicker | thin far things, branches against the sky | more fog, `Crowd` with a coarse mesh for far away |
| A demo | a world without a reason | go back to the ending: what are we looking for? |
