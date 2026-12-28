// core.js - numbers, curves and dice. Everything random in a world comes from rng(seed) or hash(), never from Math.random(),
// so that every frame can be drawn on its own and looks the same every time.
import * as THREE from 'three';
export { THREE };
export const { PI, sin, cos, abs, min, max, floor, ceil, sqrt, pow, exp, atan2, hypot, sign, round } = Math;
export const TAU = PI * 2, DEG = PI / 180;
export const V = (x = 0, y = 0, z = 0) => new THREE.Vector3(x, y, z);
/** accepts [x,y,z] or a Vector3 */
export const v3 = p => Array.isArray(p) ? V(p[0], p[1], p[2]) : p.clone();
export const mix = (a, b, t) => a + (b - a) * t;
export const clamp = (x, a = 0, b = 1) => x < a ? a : x > b ? b : x;
export const smooth = (a, b, x) => { const t = clamp((x - a) / (b - a)); return t * t * (3 - 2 * t); };
/** part(t, start, length) is 0 before start and 1 after start + length */
export const part = (t, start, length) => clamp((t - start) / length);
export const ease = {
  inOut: t => { t = clamp(t); return t * t * t * (t * (t * 6 - 15) + 10); },
  in: t => { t = clamp(t); return t * t * t; },
  out: t => { t = 1 - clamp(t); return 1 - t * t * t; },
  spring: t => { t = clamp(t); return 1 - Math.exp(-5.5 * t) * Math.cos(9 * t); },
};
/** colour from '#rrggbb', made linear for the renderer. k makes it brighter */
export const C = (hex, k = 1) => new THREE.Color(hex).multiplyScalar(k);

/** dice with a memory: const R = rng(7); R() 0..1, R.r(a,b), R.i(a,b) whole numbers, R.pick(list) */
export function rng(seed) {
  let s = (Math.imul(seed | 0, 2654435761) ^ 0x9e3779b9) >>> 0 || 1;
  const f = () => { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; };
  for (let i = 0; i < 8; i++) f();
  f.r = (a, b) => a + (b - a) * f(); f.i = (a, b) => floor(f.r(a, b + 1)); f.pick = a => a[floor(f() * a.length)];
  return f;
}
/** the same number for the same input: hash(3), hash(3, 8) */
export const hash = (x, y = 0, z = 0) => {
  let n = (Math.imul(floor(x), 374761393) ^ Math.imul(floor(y), 668265263) ^ Math.imul(floor(z), 1610612741)) >>> 0;
  n = Math.imul(n ^ (n >>> 13), 1274126177) >>> 0; return ((n ^ (n >>> 16)) >>> 0) / 4294967296;
};
/** soft noise, -1..1 */
export function noise(x, y = 0, z = 0) {
  const X = floor(x), Y = floor(y), Z = floor(z); let a = x - X, b = y - Y, c = z - Z;
  a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c);
  const q = (i, j, k) => hash(X + i, Y + j, Z + k);
  return mix(mix(mix(q(0, 0, 0), q(1, 0, 0), a), mix(q(0, 1, 0), q(1, 1, 0), a), b), mix(mix(q(0, 0, 1), q(1, 0, 1), a), mix(q(0, 1, 1), q(1, 1, 1), a), b), c) * 2 - 1;
}
export const fbm = (x, y = 0, z = 0, octaves = 4) => { let s = 0, a = .5; for (let i = 0; i < octaves; i++) { s += a * noise(x, y, z); x = x * 2.03 + 7.1; y = y * 2.03 + 3.3; z = z * 2.03 + 5.7; a *= .5; } return s; };

/** smooth curve through values at given times that never overshoots (monotone cubic). Good for speed and height */
export function curve1(xs, ys) {
  const n = xs.length; if (n < 2) return () => ys[0];
  const d = [], m = []; for (let i = 0; i < n - 1; i++) d.push((ys[i + 1] - ys[i]) / max(1e-6, xs[i + 1] - xs[i]));
  m[0] = 0; m[n - 1] = 0;
  for (let i = 1; i < n - 1; i++) m[i] = d[i - 1] * d[i] <= 0 ? 0 : 3 * (xs[i + 1] - xs[i - 1]) / ((2 * xs[i + 1] - xs[i] - xs[i - 1]) / d[i - 1] + (xs[i + 1] + xs[i] - 2 * xs[i - 1]) / d[i]);
  return x => { let i = 0; while (i < n - 2 && x > xs[i + 1]) i++; const h = xs[i + 1] - xs[i], t = clamp((x - xs[i]) / h), a = t * t, b = a * t; return (2 * b - 3 * a + 1) * ys[i] + (b - 2 * a + t) * h * m[i] + (-2 * b + 3 * a) * ys[i + 1] + (b - a) * h * m[i + 1]; };
}
/** natural spacing (Poisson disk). radius(x, z) may change with place; return 0 where nothing may stand */
export function spots(x0, x1, z0, z1, radius, seed = 1, tries = 4000) {
  const R = rng(seed), out = [], rad = typeof radius === 'function' ? radius : () => radius; const cell = new Map(); let big = 0;
  const key = (i, j) => i * 73856093 ^ j * 19349663, S = 2;
  for (let n = 0; n < tries; n++) {
    const x = R.r(x0, x1), z = R.r(z0, z1), r = rad(x, z); if (!(r > 0)) continue; big = max(big, r);
    const ci = floor(x / S), cj = floor(z / S), k = ceil(big / S); let ok = true;
    for (let i = -k; i <= k && ok; i++) for (let j = -k; j <= k && ok; j++) for (const q of cell.get(key(ci + i, cj + j)) ?? []) if (hypot(q.x - x, q.z - z) < (r + q.r) * .5) { ok = false; break; }
    if (!ok) continue; const p = { x, z, r, u: R(), v: R(), w: R() }; out.push(p); const kk = key(ci, cj); cell.has(kk) ? cell.get(kk).push(p) : cell.set(kk, [p]);
  }
  return out;
}
/** a placement for scatter(): position, turn around y, size, small lean */
export const place = (x, y, z, turn = 0, size = 1, leanX = 0, leanZ = 0) => {
  const s = Array.isArray(size) ? size : [size, size, size];
  return new THREE.Matrix4().compose(V(x, y, z), new THREE.Quaternion().setFromEuler(new THREE.Euler(leanX, turn, leanZ, 'YXZ')), V(...s));
};
