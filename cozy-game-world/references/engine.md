# Engine: every call you need

Small commented JavaScript modules in `kit/` on top of three.js r186 (included). No npm, no bundler. You write one file, `world.js`, in the project folder. The code of the kit is short; open a module when you need more than this page.

## Contents
1. Commands · 2. A world · 3. The walk · 4. Build: forms · 5. Materials · 6. Ground, water, weather · 7. Light · 8. Plants · 9. Life · 10. Words, signs, models · 11. The finish · 12. Time and determinism · 13. Speed

## 1. Commands
`node <skill>/tools/cozy.mjs COMMAND my-world/world.js ...`
| Command | Does |
|---|---|
| `walk world.js [walk.mp4]` | the grey walk as a small film, and `walk.jpg`, the map from above |
| `map world.js [map.jpg]` | only the map. `--cut 2.6` is the height at which buildings are cut open |
| `bake world.js` | measures the bounced light, writes `light.json` next to `world.js`. Happens by itself when `world.js` is newer |
| `still world.js 4.2 a.png` | one picture at full size, `--grey` for the grey version |
| `look world.js "x,y,z" "x,y,z" a.png` | a picture from any point towards any point, `--time 3 --fov 50` |
| `sheet world.js sheet.jpg --n 12` | contact sheet |
| `passes world.js 4.2 p.jpg` | grey, normals, depth, creases, light only, final |
| `check world.js` | walls, speed, exposure, triangles, pictures per second, errors |
| `previews world.js previews` | the three pictures |
| `sound world.js out.wav` | only the sound |
| `render world.js out.mp4` | the film and its `.srt`. `--from 3 --to 6` a part, `--scale .5`, `--crf 17`, `--fps 30`, `--samples 16`, `--silent` |
| `build world.js out.html` | the finished page, everything inside, opens with a double click |
| `preview world.js` | opens the page and reloads it when you save. Runs until it is stopped, so start it in the background |

`--draft` everywhere: half size, few samples, fewer light probes. `--keep-light` does not measure again after small changes. `--no-light` ignores `light.json`.

How filming works: Chrome or Edge runs invisibly, the clock of the world is set picture by picture, and every picture is the sum of 16 slightly different ones. That gives real motion blur, soft shadows and clean edges. A page that stutters while playing still makes a smooth film. Long renders: run them in the background and look at the progress lines. Without a graphics card (cloud workspace) everything works but takes seconds per picture: use `--draft --scale .4 --samples 2` there.

## 2. A world
```js
import { World, Build, wall, tree, sfx } from 'cozy';             // everything comes from 'cozy'
const w = new World({ title: 'Evening', seconds: 20, fps: 24, time: 'blue', page: [1920, 1080], sky: { az: 210, mist: .006 } });
// ... ground, buildings, light, plants, life ...
w.volume([-6, 0, -8], [6, 5, 8]);                                  // box in which bounced light is measured
w.walk([ ... ]);
w.preview = [1, 9, 18];                                            // the three pictures for stop 3
w.start();                                                         // always the last line
```
`time`: blue, golden, sunset, dawn, snowdusk, night, overcast, day. Change parts of it with `sky`: `az` (0 = +x, 90 = +z, 180 = -x, 270 = -z) and `el` of the sun, `mist`, `mistH`, `clouds` 0..1, `stars` 0..1, `exposure`, `soft` (width of the light source in degrees), `ridges: [{ high, rough, seed, snow, color, bright }]` far hills (up to 4, far ones first).
World calls: `add(build or object, { at, turn, shadow, bake, mirror })`, `scatter(build or [builds], placements, options)`, `animate(t => ...)`, `ground`, `lamp`, `lampGroup`, `water`, `wet`, `snow`, `wind`, `volume`, `walk`, `caption`, `titleCard`, `reveal`, `late`.
Settings: `w.floor = 0` height of the main floor (for mist and dirt), `w.day = t => 1` strength of sky and sun over time, `w.fade = t => 1` fade of the whole picture, `w.lights.size = 30` metres around the camera with sun shadows.

## 3. The walk
```js
w.walk([
  { t: 0, at: [0, 8], look: [0, 1.6, 0], fov: 48 },
  { t: 5, at: [1, 3], look: [2, 1.2, 0], hold: 2, lookEnd: [2.4, 1.0, -.5] },      // stands still for 2 s while the eyes move on
  { t: 11, at: [.5, 1], look: [2, .8, 0], eye: 1.2, fov: 36, focus: 1.4 },
], { eye: 1.6, shake: 1, stride: .72 });
```
`at: [x, z]` stands on the ground, `at: [x, y, z]` is an exact camera place (then use three numbers in all places). Without `t` the time comes from `speed` (default .8 m/s, second argument). `focus` is a distance in metres; without it the lens focuses on the look point. `roll` tilts. `w.path.steps()` gives the times of the footsteps, `w.path.pose(t)` everything about the camera.

## 4. Build: forms
A `Build` collects forms. All forms with the same material become one mesh.
```js
const b = new Build();
b.box('woodWarm', [w, h, d], [x, y, z], { turn: 20, edge: .01, mid: false, tint: '#ffeecc', vary: .2 });   // stands on y; mid: true = centre
b.cyl('stoneGrey', [rBottom, rTop, height], [x, y, z], { seg: 24 });
b.lathe('clay', [[r, y], [r, y], ...], [x, y, z], { seg: 24, sharp: false });       // turned forms: bottles, bells, bowls, domes
b.ball('rock', r or [x, y, z], pos, { bump: .2, detail: 3, seed: 1 });              // ball, egg, stone
b.tube('iron', [[x,y,z], ...], radius, { r1: endRadius, seg: 8, closed: false });   // pipes, branches, handles
b.hang('rope', from, to, sag, radius);                                              // rope between two points
b.plate('paintBlue', [[x, y], ...], depth, pos, { holes: [[[x, y], ...]], edge: .005, round: true });   // flat outline with holes
b.sheet('cloth', (u, v) => [x, y, z], 12, 8, { uv: [w, h], sway: (u, v) => v * .2 });    // any curved surface, sway: moves in the wind
b.quad(mat, leftBottom, rightBottom, rightTop, leftTop);  b.card(mat, pos, direction, size, { nrm, sway });
b.at([x, y, z], 90, () => { ... });                      // everything inside is moved and turned (degrees, or [x, y, z] degrees), 4th value: size
b.put(otherBuild, [x, y, z], turn, size);
w.add(b);                                                // sizes are metres
w.scatter([kindA, kindB], [place(x, y, z, turnInRadians, size), ...]);              // many copies cost almost nothing
```
`tint` and `turn` work in every call. In `place` the turn is in radians, everywhere else in degrees.
Helpers: `V(x,y,z)`, `mix`, `clamp`, `smooth(a,b,x)`, `part(t,start,length)`, `ease.inOut .in .out .spring`, `noise(x,y,z)`, `fbm`, `hash`, `rng(seed)` with `R() R.r(a,b) R.i(a,b) R.pick(list)`, `spots(x0,x1,z0,z1,radius,seed)` natural spacing, `TAU`, `PI`, `sin`, `cos`. three.js itself is there as `THREE`.

Building parts (`parts.js`), all drawn into a build, standing on y = 0, looking to +z. See `modelling.md` for measures.
`wall arch surround windowUnit door slope roof column arcade fence dryWall bridge house` · `bench table chair stall well bucket barrel crate basket pot boat clockFace` · `lantern lampPost wallLamp festoon`.

## 5. Materials
Use a name in any form. Make your own **before** you use it:
```js
define('wallRose', { from: 'plasterPink', a: '#d9a08c', b: '#a86a58', stain: .4, dirt: .8 });
define('tiles', { from: 'zellige', pal: ['#efe9da', '#1f5f7d', '#d9a032', '#1f6b52'] });       // up to 6 colours for zellige
```
`a` light colour, `b` dark colour, `j` joints, `size` bigger or smaller relief, `bump` depth of the relief, `vary` difference from stone to stone, `stain` large spots, `dirt` dark foot of a wall, `moss`, `rough` (1 = as drawn, smaller shines), `metal` 0..1, `trans` light through cloth and leaves, `glow` brightness of light materials, `tri: true` pattern fixed in space (rocks, single stones).
- Wood: `woodWarm woodDark woodPale woodGrey boardsWarm boardsDark boardsGrey bark barkPale`, painted `paintWhite paintRed paintBlue paintGreen`
- Walls: `plasterWhite plasterCream plasterOchre plasterPink limeWhite limeBlue adobe ashlar ashlarGrey rubble rubbleWarm brick`; single stones `stoneWarm stoneGrey stoneDark granite marble`
- Floors: `cobble flag sett terracotta zellige tileGlaze` · Roofs: `slate shingle clayRoof darkRoof thatch`
- Ground: `earth gravel sand turf snow rock rockWarm rockDark`, two in one: `'turf+gravel'`
- Metal: `iron brass copper steel tin` · Soft: `cloth clothRed clothBlue clothDark clothOchre wool rope paper leather straw skin hair fur feather` · Pots: `clay ceramic` · Fruit: `orange lemon apple`
- Leaves: `leafGreen leafDeep leafOlive leafCitrus leafGold leafRed needles blossom fern ivy frond bougainvillea grass dryGrass petal stem`
- Light: `glow` (bulb), `glowSoft`, `glowPaper`, `glowCool`, `window`, `windowDark`

A new relief: `recipe('name', [metres, metres], 'T = ..; J = ..; I = ..; R = ..; H = ..;')` and `define('mine', { tex: 'name', a: .., b: .. })`, see the examples in `textures.js`.

## 6. Ground, water, weather
```js
const g = land({ box: [-20, 20, -15, 20], mat: 'turf+gravel', height: (x, z) => .3 * noise(x * .1, z * .1), paths: [{ pts: [[0, 9], [1, 4], [0, 0]], width: 1.4 }], cell: .35 });
w.ground(g);                                              // before walk, scatter and meadow. g.over(x, z) is 1 on the path
steps(b, { w: 2, n: 5, rise: .16, run: .32, mat: 'flag', sides: 'stoneGrey' });     // goes up towards -z
stones(b, [[x, z], ...], { size: .16 });  boulder(b, [x, y, z], [1, .7, .9], { seed: 3 });
w.water({ y: 0, box: [x0, x1, z0, z1], wave: .4, swell: 0, clear: 1.4, deep: '#0c3a40', shallow: '#3f8f86', foam: .3, flow: [.05, .02], rain: 0 });   // or outline: [[x, z], ...]
w.wet(.8, 0);  w.snow(1);  w.wind(.6, 35);                // strength, direction in degrees
air(w, { kind: 'snow', n: 2200, below: 1e6 });            // rain snow petals leaves dust
```
Water needs ground below it (for depth and foam). Each water and `wet` draws the world once more, so two together are enough.

## 7. Light
```js
w.lamp({ at: [x, y, z], power: 12, color: '#ffb878', real: true, shadow: true, flicker: .03, group: 'lane', halo: 1, reach: 0 });
w.lampGroup('lane', t => part(t, 3, .3));                 // off, then on at 3 s
const at = lampPost(b, [2, 0, 1], { h: 2.4, kind: 'post' });       // post, arm, stone. wallLamp and festoon give back places too
```
`real` lamps (10 at most) light sharply what is near them. All others, the windows and the bounced light come from the probes: call `w.volume(low, high, count)` around the walk (count 500 for a corner, 1500 for a street) and let `bake` run. Lamps can be switched and dimmed afterwards without a new `bake`; moving things or changing colours needs one.
The glowing form and the light are two things: draw a `lantern`, then add a `lamp` at the same place.

## 8. Plants
```js
w.add(tree({ kind: 'oak', h: 5, seed: 2, leaf: 'leafDeep', leafSize: .3, dense: 1, fruit: 'orange', fruits: 30 }), { at: [3, 0, -2] });
```
Kinds: oak birch olive citrus maple blossom willow acacia bare. More: `conifer({ h, slim, snow })`, `palm({ h, lean })`, `bush({ r, h, leaf, flower, flowers, head })`, `flowers({ h, n, flower, head, size })`, `grassTuft`, `climber({ w, h, leaf })` on a wall, `potPlant({ kind: 'bush' | 'grass' | 'fern' | 'flowers' | 'agave' | 'ball' })`, `lilies({ r })`. Flower `head`: daisy, cup, ball, spike.
`meadow(w, { box, h: .25, gap: .18, keep: (x, z) => 1 - g.over(x, z), mat: 'grass' })` puts grass on the land; `keep` 0 means none.

## 9. Life
Each call puts itself into the world.
```js
flock(w, { at, r, n, size, glide });  perched(w, { at, size, turn });  cat(w, { at, turn, pose: 'sit' });       // sleep, or walk with path [[x, z], ...]
fish(w, { at, r, n });  insects(w, { kind: 'moth', at, r, n });       // butterfly firefly bee
smoke(w, { at, size: [.1, .9], rise: .6, density: .3 });  beam(w, { at, dir: t => [x, y, z], length, angle, power });
person(w, { at, turn, coat: 'clothBlue', length: 'long', hat: 'brim', hands: [[x, y, z], null], look: 10, nod: -5 });
person(w, { path: [[0, 5], [2, -4]], speed: .9, start: 2, bag: 'leather' });
laundry(b, from, to, [{ kind: 'sheet', w: 1.2, h: 1.1 }, { kind: 'shirt' }, { kind: 'towel', mat: 'clothRed' }, { kind: 'socks' }]);
flag(b, pos, { w, h, mats: ['clothRed', 'cloth'], hang: true });
```
Person: `length` short, long, gown; `hat` brim, cap, beanie, straw, wrap, scarf; `style` bun, long, braid; `scarf`, `pack`, `bag`; `pose: 'sit'` on a seat 0.45 m high.
A clock: `const h = clockFace(b)` draws the face and gives `h.hour` and `h.minute`; add them at the same place with `w.add` and turn `rotation.z` in `w.animate` (minus is clockwise).

## 10. Words, signs, models
`w.caption(from, to, 'text')`, also saved as `.srt`. `w.titleCard(from, to, 'Big\nwords', { place: 'low left', size: 96, small: 'second line' })`.
`w.add(sign('Tea', { w: .9, h: .3, back: '#2d3a34', color: '#f1e4c4', glow: 0, both: true }), { at, turn })`. Every script that your computer can write works.
```js
const m = await load(asset('assets/teapot.glb'), { size: .3 }); w.add(m.scene, { at: [1, .8, 0], turn: 40 }); w.animate(t => m.play(t));
```
`asset('...')` needs the plain file name in quotes, because `build` puts exactly these files into the page.

## 11. The finish
`w.set.lens .bloom .mist .beams .halo .ao .aoSize .exposure .contrast .colour .vignette .grain`, see `look.md`. `w.shutter = .5` is the length of the motion blur.
See-through things of your own: put them in with `w.late(object)`.

## 12. Time and determinism
Everything must depend on `t` only: no `Math.random()`, no counters, nothing kept between pictures. Use `rng(seed)` while building and `hash` or `noise` in `animate`. Then any picture can be drawn alone and looks the same every time.
A walk can be longer or shorter than 60 seconds, but long films are better in several world files, joined with ffmpeg.

## 13. Speed
A laptop with an RTX 5060 films the small starter corner at about 3 pictures per second (1080p, 16 samples). A full place is slower: film one second (`--from 0 --to 1`) and count from there. Slow?
- `--samples 8` halves the time and is good enough for most walks.
- `check` prints draw calls and triangles. Aim under 600 and under 5 million.
- Trees with many small leaves, flower balls and grass cost most. Use fewer kinds and more copies (`scatter`).
- Each `shadow: true` lamp draws the world six more times. Two are plenty.
- `{ mirror: false }` in `add` and `scatter` for things nobody sees in the water, `{ shadow: false }` for grass and tiny things, `{ bake: false }` for things that move.
