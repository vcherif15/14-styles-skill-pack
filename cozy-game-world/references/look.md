# The look: numbers and reasons

One unit is one metre. y is up. The front of a building looks to +z. Angles are in degrees.

## Contents
1. The walk · 2. The place · 3. Time of day · 4. Lamps · 5. Mist, water, wet ground · 6. Lens and finish · 7. Life · 8. Grey first · 9. What breaks the look

## 1. The walk
| What | Number | Why |
|---|---|---|
| Eye height | 1.55 to 1.65, sitting or child 1.1 to 1.3 | from 2 m on it feels like a drone |
| Speed | 0.4 to 1.0 m per second, close to things 0.2 | a real stroll is slower than you think |
| Looking round | under 30 degrees per second | faster feels like a security camera |
| Lens (`fov`, vertical) | 42 to 50, narrow lanes 55, a detail 32 to 38 | wide lenses bend the houses |
| Distance to walls | 0.6 m or more, things that brush past 0.35 | nearer fills the picture with blur |
| Stand still | 1 to 2 s at each thing that matters | people need time to see it |

- The body goes one way, the eyes another: let the look point arrive a little before the walk does.
- Walk in a soft curve, never on the middle line. A place opens when you come round something.
- Start behind a frame (arch, gate, branch, doorway) and end close to one thing. Close, wide, close is a good rhythm.
- 10 s of walking is about 6 to 8 m. Build that and what can be seen from it, not a whole town.

## 2. The place
- **Three layers in every picture:** something dark and close (within 1.5 m), the subject (3 to 9 m), something pale and far.
- Make it a little too small. Narrow, low and full is cozy, wide and empty is not. Lane 2 to 3 m, courtyard 6 to 9 m, room height 2.3 to 2.6 m.
- Nothing is new and nothing is straight: turn things 2 to 8 degrees, vary sizes 10 percent, lean a broom somewhere.
- Traces of people: a chair moved back, a half full basket, washing, shoes at the door, a light left on.
- Put details where the walk passes within 3 m. Further away, form and light are enough.
- Three or four main colours. Take them from the research, and keep one strong colour for small things.

## 3. Time of day
`time:` sets sky, sun, mist, exposure and colour grade together.
| Name | Mood | Works because |
|---|---|---|
| `blue` | home, quiet, a little longing | cool light everywhere, so every lamp counts |
| `golden` | memory, warmth, nature | long shadows, leaves glow from behind |
| `sunset` | goodbye, adventure | strong sky, dark shapes in front of it |
| `dawn` | hope, freshness | low mist, soft sun |
| `snowdusk` | silence, shelter | blue snow, warm windows |
| `night` | secrets | moon, stars, few lamps |
| `overcast` | melancholy, rain | soft light, wet colours |
| `day` | clear and simple | for explaining, least cozy |

- Put the sun to the side or in front of the walk (`sky: { az, el }`), 20 to 70 degrees away from where people look. Light from behind the camera makes everything flat.
- At golden hour let the sun come through leaves, cloth or an arch. At blue hour keep some sky in the picture, or nobody sees that it is blue hour.
- Far hills: `sky: { ridges: [{ high: .08, color: '#4a5878' }] }`. High is the slope, .02 for a coast, .25 for near mountains.

## 4. Lamps
| Lamp | `power` (candela) |
|---|---|
| Candle, oil lamp on a table | 1 to 2 |
| Lantern on a wall, 0.5 m away from it | 3 to 6 |
| Lamp hanging in a room or arcade | 4 to 8 |
| Post lamp in a garden or street, 2.5 m high | 12 to 25 |
| One hero lamp | up to twice the others |

- Warm is `#ffb878`. More orange turns white walls brown. Mix in one other colour at most, for example a green shop sign.
- `real: true` for the lamps near the walk (at most 10, two or three of them with `shadow: true`). Everything else stays soft and costs nothing.
- A lamp needs something to shine on: a wall, a tree, steam, a face from the side. A lamp in empty air is a dot.
- About a third of the picture may be warm, the rest stays cool. If the wall next to a lamp is white, halve the power.
- Windows glow by themselves. Leave some of them dark (`lit: false`), a street where everyone is at home looks fake.

## 5. Mist, water, wet ground
- `mist` .004 clear, .007 normal, .015 thick, .025 foggy morning. `mistH` is how high it reaches: 3 lies on the meadow, 8 fills the air. Mist separates the layers; if the picture turns grey, halve it.
- Wet ground doubles every lamp: `w.wet(.6)` after rain, `.9` in rain. It only mirrors where the ground is flat and at the given height.
- Water: `wave` .15 basin, .4 pond, 1 sea with `swell` .2 to .4. Put something bright behind it, or there is nothing to mirror.
- Snow: `w.snow(1)` whitens everything that looks up, thick snow on edges needs real forms (`ball` with the material `snow`).

## 6. Lens and finish
Change with `w.set.name = value`.
| Name | Normal | Meaning |
|---|---|---|
| `lens` | .3 to .6 | blur in front of and behind the focus. 0 for wide landscapes |
| `bloom` | 1 | glow around bright things. Over 1.4 looks like a dirty lens |
| `mist`, `beams`, `halo` | 1 | the air, sun beams in it, glow around lamps |
| `ao`, `aoSize` | 1, .7 | darkness in creases, and how far it reaches in metres |
| `exposure`, `contrast`, `colour` | 1 | small steps, .1 at a time |
| `vignette`, `grain` | .8, 1 | edges a little darker, fine film grain |

Middle brightness of a blue hour picture is about 20 to 30 percent, golden hour 35 to 50. `check` prints it.

## 7. Life
- Two or three living things on the whole walk, one of them close. Many small movements, no big one, except the one the story needs.
- Wind goes through everything in the same direction (`w.wind`): grass, trees, washing, smoke.
- People are guests: from behind, half turned away, or far off. They do something with their hands.
- Animals ignore the camera, or look once.
- Things that move in circles get different speeds, so nobody sees a loop.

## 8. Grey first
In grey you see what colour hides: is it clear where to go, is the end visible too early, does the picture have three layers, is a wall too close, does the walk stop at the right moments? The first question is always "do I want to go in there?" If not, change the place, not the light.

## 9. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| A tech demo | one of everything, no reason to walk | a goal at the end, fewer things, used things |
| An orange soup | too many or too strong lamps | halve the power, keep cool shadows, more sky |
| Plastic | clean flat colours, sharp edges | `stain`, `dirt`, `moss`, broken edges, small turns |
| A doll's house | all the same size and distance | bigger foreground, far layer, real measures |
| A drone film | camera too high, too fast, too smooth | eye 1.6, slower, stops, a little `shake` |
| Fog | mist too strong for the distance | halve `mist`, lower `mistH` |
| A theme park | clichés instead of research | look at ten real photos again, take away the souvenirs |
