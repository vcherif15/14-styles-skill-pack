# Building a place people recognise

## Contents
1. Study first · 2. Which way to build · 3. Buildings from parts · 4. Measures from around the world · 5. Landscape and plants · 6. People and animals · 7. Things · 8. Free 3D models · 9. The one-second test

## 1. Study first
Look at five or more real photos (research notes from step 2), at eye level and at the hour of your film. Write down before you code:
- the bay: how wide is one house, one arch, one shop front, and how many are next to each other,
- the wall: material, thickness (you see it in every window), what happens at its foot and at its top,
- the roof: pitch in degrees, cover, how far it stands out, what carries it,
- openings: form, height above the floor, frame, shutters, bars, and how many are lit,
- the ground: what it is made of, how it meets the wall, where the water runs,
- three things that stand in front of every house there,
- what would never be there. That list is as useful as the others.

## 2. Which way to build
| Subject | Best way |
|---|---|
| Houses, walls, streets, bridges, stalls, furniture | parts and simple forms in code |
| Trees, grass, flowers, climbers, rocks, water | plant and ground calls |
| Far mountains, coast, town on the horizon | `ridges` in the sky, or a few `house` and `boulder` in the mist |
| A tool, cup, book, lamp seen close | simple forms with care, or a free 3D model |
| Vehicles, instruments, statues, complex machines | free 3D model, or simple forms if they stay far away |
| People | `person`, from behind or 4 m away. Never a hero face |
| A real person, a real logo, a painting | the user's own picture as a texture, only with permission |

Order: ground, big masses, walk (grey), then openings, roof edge and foot of the wall, then things, then plants. Detail goes where the walk passes within 3 m.

## 3. Buildings from parts
```js
b.at([-4, 0, -3], 20, () => {                                                    // the house has its own zero point
  wall(b, { w: 6, h: 2.8, d: .4, mat: 'limeWhite', plinth: { h: .5, mat: 'rubble' }, corners: 'stoneWarm',
    holes: [{ x: -1.6, y: .9, w: .9, h: 1.2 }, { x: .6, w: 1, h: 2.1, kind: 'segment' }] });
  b.at([-1.6, .9, 0], () => windowUnit(b, { w: .9, h: 1.2, cols: 2, rows: 3, shutters: 'paintBlue', open: 170, seed: 4 }));
  b.at([.6, 0, 0], () => { door(b, { w: 1, h: 2.1, kind: 'segment', look: 'panels', open: 25 }); surround(b, { w: 1, h: 2.1, kind: 'segment' }); });
  b.at([0, 2.8, -2], () => roof(b, { w: 6, d: 4, kind: 'gable', rise: 1.8, eave: .4, cover: 'barrel', mat: 'clayRoof', gable: 'limeWhite', rafters: 'woodDark' }));
});
```
- **wall**: front face at z = 0, it goes back by `d`. Holes with `y: 0` are doors. Give windows and doors the same `w`, `h`, `kind` as the hole. `top: [[x, y], ...]` for a gable or stepped edge.
- **arch forms** (`kind`): flat, round, segment (`rise`), pointed (`sharp`), horseshoe (`wide`), ogee, lobed (`lobes`).
- **windowUnit**: `lattice: 'grid'` (cols, rows), `'diamond'`, `'bars'`; `inset` depth in the wall; `lit: false`; `box` for a flower box. The room behind the glass is there by itself.
- **door**: `leaves: 2`, `look: 'planks' | 'panels' | 'studs'`, `open` in degrees (shows the lit room).
- **roof**: `kind` gable, hip, shed, pyramid; the walls end at its y = 0; `cover` barrel, flat, slate, shingle, thatch, metal; `curve` lets the eaves swing up, `corner` lifts the corners. `slope(b, leftEave, rightEave, rightRidge, leftRidge, {...})` for a single roof surface, for example an awning or a small roof over a door.
- **arcade**: `n` bays, `span`, `colH`, `top`, `kind`, `trim`. **column**, **surround**, **dryWall**, **fence** (picket, rails, ranch, bamboo, iron, stone), **bridge** (stone, wood), **stall** (awning stripes).
- **house**: a whole simple house in one call, for the middle and far distance. What the walk passes, build by hand.
- **Side streets and ends:** close the view with a bend, a wall, a tree or mist. An open edge of the world is the most common mistake.
- **Inside:** four walls, a ceiling with beams, a floor. Leave out what the camera never sees.

## 4. Measures from around the world
Starting points only. Check every one of them with your photos, regions differ within an hour's drive.
| Type | Wall | Roof | Openings and marks |
|---|---|---|---|
| Whitewashed house, Mediterranean | lime on stone, .5 m, slightly uneven | flat with parapet, or barrel tiles 15 to 20 degrees | small deep windows, one strong door colour, stone steps |
| Timber house, Alps | stone foot, timber above | 20 to 25 degrees, stands out 1 m and more, shingle or slate | rows of small windows, long balcony with flowers |
| Farmhouse, North Sea and Baltic coast | brick or boards, .3 m | 45 to 50 degrees, thatch or tiles | white frames, divided doors |
| Town house, Japan | dark timber frame, plaster, 5 to 6 m wide and deep | 25 to 30 degrees, grey tiles, small roof over the ground floor | wood lattice, paper sliding screens, cloth over the door |
| Courtyard house, Morocco | plain outside, tiles up to 1.5 m and carved plaster inside | flat, green tiles on small canopies | horseshoe arches, tall cedar doors, basin in the middle |
| Mountain house, Himalaya | thick stone or rammed earth, leaning inwards | flat with firewood on the edge, or low slope with slates and stones | small windows with dark painted frames, wider at the bottom |
| Courtyard house, northern China | grey brick, 8 to 9 m bays along a yard | 30 to 35 degrees, grey tiles, slightly curved | red columns, paper lattice, a screen wall behind the gate |
| Earth house, Sahel | hand-smoothed earth, rounded edges, wood sticking out | flat | very few small openings, big shade tree |
| Clapboard house, New England | white or red boards | 40 to 45 degrees, shingle | porch, sash windows 6 over 6 |
| Fishing hut, Norway | red or ochre boards on poles in the water | 30 to 40 degrees, slate or turf | small white windows, drying racks |

Religious places and national dress need extra care: right building for the right faith, right clothes for the right people, no mixing for effect. If unsure, ask the user or leave it out.

## 5. Landscape and plants
- Land is never flat: 10 to 30 cm of soft noise, a path that is worn 5 cm deeper, plants higher where nobody walks.
- Research which trees and flowers grow there and what they look like in that month. Three kinds are enough: one tree, one bush, one ground plant.
- Plants grow in groups and at edges: along walls, around the foot of a tree, between stones. `spots(...)` gives natural spacing, `keep` in `meadow` leaves the path free.
- Trees: wrong size is the usual mistake. A garden tree is 3 to 5 m high, a village oak 8 to 12.
- `leafSize` in metres is the size of one twig with leaves. .2 to .3 near the camera, .4 to .6 far away.
- Rocks: many small, some middle, one big, all lying the same way.
- Snow lies on everything that looks up, thick on edges, thin under trees, trodden on the path.

## 6. People and animals
- `person` is 1.7 m tall, feet at its place. Give each one another height, coat, hat and walk. Sitting: seat .45 m high.
- They need a reason to be there. Hands on something (`hands`), the head towards it (`look`, `nod`), weight on one side (`bend`).
- Nearer than 3 m show back, shoulder, hands. Faces stay simple on purpose.
- Dress people correctly for place, time and work, from your research, not from clichés.
- Animals: one near the walk is worth ten far away. Put it where it would really lie: on warm stone, under the bench, near the kitchen door.

## 7. Things
Real things are made of three to eight forms with broken edges (`edge` .003 to .02). Turned things with `lathe`, bent things with `tube`, flat things with `plate`, soft things with `sheet`.
Lean, stack and hang them. Two alike next to each other always differ in turn and size. Food, books and flowers in crates and baskets: `crate(b, { fill: 'orange' })`, or any material that you defined.

## 8. Free 3D models
Good sources: Poly Haven (CC0, very detailed), Quaternius and Kenney (CC0, simple forms), Smithsonian 3D (CC0 items), Sketchfab (needs a login, filter by CC0 or CC-BY and give credit). Download `glb`, without Draco or KTX2 compression. Ask the user before you download, and name file, source and size.
```js
const m = await load(asset('assets/kettle.glb'), { size: .28, rough: .5 }); console.log(m.parts, m.clips); w.add(m.scene, { at: [.8, .74, -1], turn: 30 });
```
A model with a very different style (cartoon, scan) falls out of the picture. Match the roughness, or build it yourself. Keep each file under 5 MB, because it goes into the page.
Do not use models of famous characters, brands or game rips.

## 9. The one-second test
Render a still, open it, look away, look again. Can a stranger say in one second where this is and what time of day it is? Then squint: is the brightest spot the place that matters? If not, change in this order: the camera, the big forms, the light, the colours. Detail comes last.
