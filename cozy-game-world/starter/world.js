// A plain test corner: one wall, one lamp, a bench, a small tree, a puddle. It shows the main calls, one after the other.
// Read it to learn them, then write your own world.js. Do not reuse this corner in a user's film.
import { World, Build, define, land, meadow, wall, door, windowUnit, bench, lampPost, pot, potPlant, tree, stones, insects, perched, place, sfx, music } from 'cozy';

const w = new World({ title: 'Test corner', seconds: 8, fps: 24, time: 'blue', page: [1920, 1080] });

// 1. The ground: grass with a gravel path that grows into it. w.ground also tells the walk how high the land is
const paths = [{ pts: [[.6, 9], [.9, 5], [.2, 1.2]], width: 1.5 }, { pts: [[-4.5, 1.3], [.2, 1.2], [4.5, 1.3]], width: 1.5 }];
const ground = land({ box: [-14, 14, -8, 12], mat: 'turf+gravel', paths, height: (x, z) => .15 * Math.sin(x * .3) * Math.min(1, Math.max(0, (Math.abs(x) - 4) / 4)) }); w.ground(ground);

// 2. Things from parts. A Build collects forms; at() moves and turns a group; add() puts the whole build into the world
define('wallYellow', { from: 'plasterCream', a: '#e9cf8f', b: '#c39d57' });                         // your own material, before you use it
const b = new Build();
wall(b, { w: 8, h: 3, d: .35, mat: 'wallYellow', plinth: { h: .45 }, cap: 'flag', holes: [{ x: -2.2, y: 1, w: .9, h: 1.2, kind: 'segment' }, { x: 1.2, w: 1, h: 2.1, kind: 'round' }] });
b.at([-2.2, 1, 0], () => windowUnit(b, { w: .9, h: 1.2, kind: 'segment', frame: 'paintGreen', cols: 2, rows: 3 }));
b.at([1.2, 0, 0], () => door(b, { w: 1, h: 2.1, kind: 'round', mat: 'paintGreen', step: 'flag', open: 20 }));
b.at([-2.2, 0, .5], () => bench(b, { mat: 'woodWarm' }));
b.at([2.3, 0, .45], () => { pot(b, { r: .22, h: .36 }); b.at([0, .31, 0], () => b.put(potPlant({ kind: 'bush', h: .5, flower: 'petal' }))); });
const light = lampPost(b, [-3.6, 0, 1.7], { h: 2.1 });                                              // gives back the place of the light
stones(b, [[2.2, 2.4], [3.4, 3.0], [4.4, 2.7]], { size: .16 }); w.add(b);

// 3. Light. real: sharp light and shadows close by. All other lamps and the window glow through the measured light
w.lamp({ at: light, power: 14, real: true, shadow: true, flicker: .02 });
w.wet(.8);                                                                                          // after rain: puddles mirror the lamp
w.volume([-5, 0, -.2], [5, 4, 7], 500);                                                             // the box in which bounced light is measured

// 4. Plants: build a few kinds, scatter many
w.scatter([tree({ kind: 'birch', h: 4.2, seed: 1 }), tree({ kind: 'birch', h: 4.2, seed: 2 })], [place(-5.0, 0, 2.6, 1), place(5.2, 0, .8, 3, 1.1), place(-5.6, 0, -1.5, 2, 1.2)]);
meadow(w, { box: [-8, 8, .2, 9], h: .2, keep: (x, z) => 1 - ground.over(x, z) });

// 5. Small life
insects(w, { kind: 'moth', at: light, r: .4, n: 5 }); perched(w, { at: [-3.2, 3.1, -.17], size: .17, turn: 40 }); w.wind(.4);

// 6. The walk: places, times, and what the visitor looks at
w.walk([{ t: 0, at: [.8, 7.6], look: [-.2, 1.6, 0] }, { t: 4.5, at: [.9, 4.9], look: [-1.2, 1.4, 0] }, { t: 8, at: [.5, 3.9], look: [-1.9, 1.1, 0], eye: 1.45 }]);

// 7. Words, sound, and the three pictures for the last approval
w.caption(.6, 3.4, 'A corner to try the calls.');
w.sound = m => { m.bed(sfx.crickets(6), .7); m.bed(sfx.wind(7, .3), .5); m.steps(w.path.steps(), 'gravel'); m.music(music.felt({ bpm: 72, bars: 2, root: 57 }), .5, .8); };
w.preview = [.8, 4, 7.6];
w.start();
