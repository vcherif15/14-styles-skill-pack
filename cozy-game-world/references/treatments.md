# Thirteen visual styles inside a cozy world

Mix three to five of them on one walk. Two sections in a row should not use the same one. Every entry says what it is good for and how to build it. The code is a sketch: places, sizes and times come from the user's story. `w` is the world, `b` a `Build`, see `engine.md`.

| # | Style | Good for |
|---|---|---|
| 1 | The approach | beginnings, longing, coming home |
| 2 | Through a frame | openings, changes of place, secrets |
| 3 | Close to small things | a detail that carries the story, traces of people |
| 4 | Look up | relief, wonder, evening |
| 5 | In the mirror | a turn in the story, calm, beauty |
| 6 | A window from outside | other people's lives, warmth, loneliness |
| 7 | The still corner | a thought, a sentence that needs time, titles |
| 8 | The weather comes | change, mood, seasons |
| 9 | Lamps go on | hope, beginnings, a village waking up |
| 10 | The beam | direction, search, something holy or strange |
| 11 | The small world from above | overview, maps, how things belong together |
| 12 | Someone at work | crafts, how something is made, respect for people |
| 13 | Grey gets its colour | memory, imagination, before and after |

## 1. The approach
The visitor walks towards one warm light. Show it small and half hidden first, let it grow, stop two steps before it.
```js
w.walk([{ t: 0, at: [2, 14], look: [0, 1.6, 0] }, { t: 7, at: [.6, 5], look: [0, 1.5, 0] }, { t: 10, at: [.4, 3.4], look: [0, 1.4, 0], hold: 2 }]);
```
Keep the way itself cool and rather dark. The lamp is the only thing brighter than the sky.

## 2. Through a frame
Begin in the dark behind an arch, a gate, a curtain of leaves or a half open door. The frame fills a third to a half of the picture and is almost black.
```js
b.at([0, 0, 6], () => wall(b, { w: 5, h: 3.4, d: .5, holes: [{ x: 0, w: 1.8, h: 2.6, kind: 'round' }] }));   // start at z = 8, look through it
```
Passing it takes about two seconds. Put the sound change (outside to inside) on the frame.

## 3. Close to small things
The walk slows down, the camera sinks (`eye: 1.2`), the lens gets longer (`fov: 34`) and the background goes soft (`w.set.lens = .8`, `focus: .9` in the place). A cup, a letter, a sleeping cat, a tool. Build this thing with ten times more care than the rest, or load a free model.
```js
{ t: 9, at: [1.1, .8], look: [1.6, .78, 0], eye: 1.15, fov: 34, focus: .95, hold: 2 }
```

## 4. Look up
The way ends at a tree, a well or a wall, and the eyes go up: lanterns, washing, a strip of sky, birds. Turn the head slowly, 3 seconds for 50 degrees, and stand still while you do it.
```js
{ t: 5, at: [0, 2], look: [0, 1.5, -4], hold: 3.5, lookEnd: [0, 7, -2] }
flock(w, { at: [0, 13, -8], n: 9 });
```

## 5. In the mirror
Start on still water or wet stone, where the world stands upside down. Then the look rises and we understand. A drop, a leaf or a fish breaks the mirror at the right moment.
```js
w.water({ y: .02, box: [-2, 2, -3, 1], wave: .12 });      // or w.wet(.9) on flat paving
w.walk([{ t: 0, at: [0, 3.2], look: [0, 0, -1.2], hold: 2.5 }, { t: 6, at: [0, 2.9], look: [0, 1.9, -5] }]);
```
Something bright has to stand behind the water.

## 6. A window from outside
We stand in the cool and look into a lit room. `windowUnit` shows a simple room behind the glass by itself. For a hero window leave the wall open, build the real room (1.5 m deep is enough) with a table, a lamp (`real: true`) and somebody from behind.
Never go in. The glass between us and them is the point.

## 7. The still corner
The camera stands and breathes, only the place moves: steam, a tail, a curtain, moths, a clock. 3 to 6 seconds. Good for a title or a quiet sentence.
```js
w.titleCard(1, 4.5, 'The last guest', { place: 'low left' });
```

## 8. The weather comes
Wind first (everything leans), then single drops or flakes, then all of it. The ground gets wet or white last.
```js
air(w, { kind: 'rain', below: 2.9 }); w.wet(.9); w.wind(1.1);        // below: no drops under a roof at this height
air(w, { kind: 'snow' }); w.snow(1);
```
Kinds: `rain`, `snow`, `petals`, `leaves`, `dust`.

## 9. Lamps go on
One lamp after the other, each with a soft click and a half second between them, from far to near or the other way round. The sky gets darker at the same time.
```js
w.lampGroup('lane', t => part(t, 3, .25)); w.lampGroup('square', t => part(t, 4.2, .25));
w.lamp({ at, power: 14, real: true, group: 'lane' }); b.at(at, () => lantern(b, { group: w.lights.groupId('lane') }));
w.day = t => mix(1, .55, ease.inOut(part(t, 2, 6)));                 // sky and sun go down to about half
```
A tiny flicker when it starts (`flicker: .06`) makes it real.

## 10. The beam
Light that you can see in the air: sun through a gate or leaves (`mist` .012, `w.set.beams = 1.6`, sun in front of the camera), a lighthouse, a torch, a projector.
```js
beam(w, { at: [6, 11, -8], dir: t => [cos(t * .4), -.01, sin(t * .4)], length: 80, angle: 3, power: .35 });
```
Let the beam pass over what matters exactly once.

## 11. The small world from above
The one section that may fly: a slow, high look over roofs and lanes, 35 to 50 degrees down, long lens (`fov: 24`), a little lens blur, so it looks like a model on a table. Exact camera places have three numbers: `at: [x, y, z]`. All places of one walk must have the same kind (two or three numbers), so give this section its own world file, or fly the whole walk.
Good as an opening or as a map with small `sign`s. It needs real roofs and a finished edge.

## 12. Someone at work
A person from behind or from the side whose hands do one real thing: water plants, light a lamp, knead, mend a net. `hands` puts the hands on places in the world, the elbows follow.
```js
person(w, { at: [1, 0, 0], turn: -70, coat: 'clothBlue', hands: t => [[.4, 1.1, .3], [.3, 1.2 + .1 * sin(t * 2), .1]] });
```
Research the movement and the tool. Show the result of the work in the picture too.

## 13. Grey gets its colour
The world is plaster, and from one point the colours spread: from a lamp, a hand, a word.
```js
w.reveal([0, 1.5, 0], t => 14 * ease.inOut(part(t, 1, 4)));          // radius in metres
```
Use it once in a film. The light and the lamps are there from the start, only the surfaces change. Backwards it means forgetting.
