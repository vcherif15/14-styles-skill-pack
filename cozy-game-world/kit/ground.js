// ground.js - land with paths, steps, and things that lie on it.
import { THREE, mix, clamp, smooth, hypot, noise, rng, min, max } from './core.js';
import { Build } from './build.js';

/** distance from a point to a line of points [[x,z],...] */
export function toLine(x, z, pts) { let m = 1e9; for (let i = 0; i < pts.length - 1; i++) { const [ax, az] = pts[i], [bx, bz] = pts[i + 1], dx = bx - ax, dz = bz - az, t = clamp(((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz || 1)); m = min(m, hypot(x - ax - dx * t, z - az - dz * t)); } return m; }
/** a soft line through points, for paths and rivers */
export function softLine(pts, n = 10) { const c = new THREE.CatmullRomCurve3(pts.map(p => new THREE.Vector3(p[0], 0, p[1])), false, 'centripetal'); return c.getPoints(pts.length * n).map(p => [p.x, p.z]); }

/** land. o: box [x0,x1,z0,z1], height(x,z), mat 'turf' or 'turf+gravel' (second ground where over(x,z) is 1), paths [{ pts, width }], cell: size of a square in metres, tint(x,z) */
export function land(o) {
  const [x0, x1, z0, z1] = o.box, cell = o.cell ?? .35, nx = Math.ceil((x1 - x0) / cell), nz = Math.ceil((z1 - z0) / cell), H = o.height ?? (() => 0); const lines = (o.paths ?? []).map(p => ({ w: (p.width ?? 1.2) / 2, edge: p.edge ?? .35, pts: p.soft === false ? p.pts : softLine(p.pts) }));
  const over = (x, z) => { let k = o.over ? o.over(x, z) : 0; for (const l of lines) { const d = toLine(x, z, l.pts); k = max(k, 1 - smooth(l.w - l.edge, l.w + l.edge, d)); } return k; };
  const b = new Build(); b.sheet(o.mat ?? 'turf', (u, v) => { const x = mix(x0, x1, u), z = mix(z1, z0, v); return [x, H(x, z), z]; }, nx, nz, { vary: 0, sway: (u, v) => over(mix(x0, x1, u), mix(z1, z0, v)), tints: o.tint ? (u, v) => o.tint(mix(x0, x1, u), mix(z1, z0, v)) : null });
  return { build: b, over, height: H, lines };
}
/** steps that go up in the direction of -z: w wide, n steps. returns the height reached */
export function steps(b, o = {}) { const w = o.w ?? 2, n = o.n ?? 4, r = o.rise ?? .16, d = o.run ?? .32, m = o.mat ?? 'flag', R = rng(o.seed ?? 5); for (let i = 0; i < n; i++) { const parts = o.slabs ?? 1; for (let k = 0; k < parts; k++) { const sw = w / parts; b.box(m, [sw - .008, r * (i + 1) + (o.under ?? 0), d + .02 + (n - 1 - i) * 0], [(k + .5) * sw - w / 2, -(o.under ?? 0), -i * d - d / 2], { edge: .014, turn: R.r(-.25, .25) }); } } if (o.sides) for (const s of [-1, 1]) for (let i = 0; i < n; i++) b.box(o.sides, [.24, r * (i + 1) + .22, d + .01], [s * (w / 2 + .12), 0, -i * d - d / 2], { edge: .015 }); return n * r; }
/** loose stones along a line or around a pond */
export function stones(b, pts, o = {}) { const R = rng(o.seed ?? 3), L = softLine(pts, 6); let run = 0, next = 0; for (let i = 0; i < L.length - 1; i++) { const dx = L[i + 1][0] - L[i][0], dz = L[i + 1][1] - L[i][1], l = hypot(dx, dz); while (next < run + l) { const t = (next - run) / l, s = (o.size ?? .16) * R.r(.65, 1.3); const side = R.r(-1, 1) * (o.spread ?? .06), x = L[i][0] + dx * t - dz / l * side, z = L[i][1] + dz * t + dx / l * side; b.ball(o.mat ?? 'rock', [s * R.r(.9, 1.35), s * R.r(.6, .9), s * R.r(.8, 1.1)], [x, (o.height?.(x, z) ?? 0) + s * .18, z], { bump: .18, detail: 2, seed: R.i(1, 999), turn: R.r(0, 360) }); next += s * (o.gap ?? 1.75); } run += l; } }
/** one big rock or a cliff piece */
export function boulder(b, pos, size, o = {}) { b.ball(o.mat ?? 'rock', size, pos, { bump: o.bump ?? .24, freq: o.freq ?? 1.25, detail: o.detail ?? 5, seed: o.seed ?? 1, turn: o.turn ?? 0 }); }
