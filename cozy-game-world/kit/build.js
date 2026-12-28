// build.js - put simple forms together. Everything with the same material becomes one mesh, so a house costs a few draw calls.
//   const b = new Build();
//   b.box('stone', [2, .4, 1], [0, 0, 0]);            // width, height, depth and the point where it stands (middle of the underside)
//   b.at([4, 0, 2], 30, () => { ...parts of a house around its own zero point... });   // move and turn (degrees) a whole group
// Sizes are metres. y is up. The front of a building looks to +z.
import { THREE, V, v3, mix, clamp, sin, cos, PI, TAU, DEG, max, min, hypot, abs, hash } from './core.js';
import { mat, shadowMat, isGrain } from './materials.js';

class Bag { constructor() { this.p = []; this.n = []; this.u = []; this.c = []; this.x = []; this.i = []; this.any = false; } }
const _v = V(), _n = V(), _m3 = new THREE.Matrix3();
let serial = 0;

export class Build {
  constructor() { this.bags = new Map(); this.m = new THREE.Matrix4(); this.stack = []; this.tint = [1, 1, 1]; this.seed = ++serial; this.count = 0; this.wind = 0; }
  bag(n) { let b = this.bags.get(n); if (!b) this.bags.set(n, b = new Bag()); return b; }
  /** draw a group somewhere else: at([x,y,z], degrees around y, () => {...}, size). turn may be [x, y, z] degrees */
  at(pos, turn, fn, size = 1) {
    if (typeof turn === 'function') { fn = turn; turn = 0; } const r = Array.isArray(turn) ? turn : [0, turn, 0], s = Array.isArray(size) ? size : [size, size, size];
    this.stack.push(this.m); this.m = this.m.clone().multiply(new THREE.Matrix4().compose(v3(pos), new THREE.Quaternion().setFromEuler(new THREE.Euler(r[0] * DEG, r[1] * DEG, r[2] * DEG, 'YXZ')), V(...s)));
    fn(this); this.m = this.stack.pop(); return this;
  }
  /** a small difference in brightness for every piece, so boards and stones are not clones */
  shade(o) { const k = 1 + (hash(this.seed * 7 + this.count++, 3) - .5) * (o.vary ?? .16), t = o.tint ? (typeof o.tint === 'string' ? (c => [c.r, c.g, c.b])(new THREE.Color(o.tint)) : o.tint) : this.tint; return [t[0] * k, t[1] * k, t[2] * k]; }
  /** raw triangles: points, normals, uv in metres, indices, tint, x (sway in the wind, or lamp group) */
  raw(n, P, N, U, I, col, X) {
    const b = this.bag(n), o = b.p.length / 3, m = this.m; _m3.getNormalMatrix(m); const flip = m.determinant() < 0;
    for (let i = 0; i < P.length; i++) { _v.set(P[i][0], P[i][1], P[i][2]).applyMatrix4(m); _n.set(N[i][0], N[i][1], N[i][2]).applyMatrix3(_m3).normalize(); b.p.push(_v.x, _v.y, _v.z); b.n.push(_n.x, _n.y, _n.z); b.u.push(U[i][0], U[i][1]); const c = Array.isArray(col[0]) ? col[i] : col; b.c.push(c[0], c[1], c[2]); const x = X === undefined ? 0 : Array.isArray(X) ? X[i] : X; b.x.push(x); if (x) b.any = true; }
    for (let i = 0; i < I.length; i += 3) flip ? b.i.push(o + I[i], o + I[i + 2], o + I[i + 1]) : b.i.push(o + I[i], o + I[i + 1], o + I[i + 2]); return this;
  }
  /** box with slightly broken edges. They catch the light, and that is what makes it look real. o: turn (degrees or [x,y,z]), mid (pos is the centre), edge (size of the broken edge), tint */
  box(n, [w, h, d], pos = [0, 0, 0], o = {}) {
    const p = v3(pos), t = o.turn ?? 0; return this.at(p, t, () => {
      const y0 = o.mid ? 0 : h / 2, X = w / 2, Y = h / 2, Z = d / 2, e = min(o.edge ?? .008, min(X, Y, Z) * .45), long = w >= h && w >= d ? 0 : h >= d ? 1 : 2, grain = isGrain(n); const P = [], N = [], U = [], I = []; const s = this.count * .37 % 7, s2 = this.count * .73 % 5;
      // six faces, each with its four corners pulled in by the edge
      const F = [[0, 1, 2, 1], [0, 1, 2, -1], [2, 1, 0, 1], [2, 1, 0, -1], [0, 2, 1, 1], [0, 2, 1, -1]], H = [X, Y, Z], idx = {};
      F.forEach(([a, b, c, sg], f) => { for (const [i, j] of [[-1, -1], [1, -1], [1, 1], [-1, 1]]) { const q = [0, 0, 0]; q[a] = i * (H[a] - e); q[b] = j * (H[b] - e); q[c] = sg * H[c]; const nn = [0, 0, 0]; nn[c] = sg; idx[[f, i, j]] = P.length; P.push([q[0], q[1] + y0, q[2]]); N.push(nn);
        let u = q[a], v = q[b]; if (grain) { const A = [a, b].includes(long) ? long : a; const B2 = A === a ? b : a; v = q[A]; u = q[B2]; U.push([u + s + f * .13, v + s2]); } else U.push([(c === 0 ? -sg * q[2] : c === 2 ? sg * q[0] : q[0]) + (o.shift ?? 0), c === 1 ? q[2] : q[1] + y0 + (o.shiftY ?? 0)]); } });
      const quad = (a, b, c, d) => { const A = P[a], B = P[b], Cc = P[c], ux = B[0] - A[0], uy = B[1] - A[1], uz = B[2] - A[2], vx = Cc[0] - A[0], vy = Cc[1] - A[1], vz = Cc[2] - A[2]; const cx = uy * vz - uz * vy, cy = uz * vx - ux * vz, cz = ux * vy - uy * vx; const m = [N[a][0] + N[b][0] + N[c][0] + N[d][0], N[a][1] + N[b][1] + N[c][1] + N[d][1], N[a][2] + N[b][2] + N[c][2] + N[d][2]]; cx * m[0] + cy * m[1] + cz * m[2] >= 0 ? I.push(a, b, c, a, c, d) : I.push(a, c, b, a, d, c); };
      for (let f = 0; f < 6; f++) quad(idx[[f, -1, -1]], idx[[f, 1, -1]], idx[[f, 1, 1]], idx[[f, -1, 1]]);
      if (e > 0) { // twelve edges, eight corners
        const at = (c, sg, other) => { const f = F.findIndex(q => q[2] === c && q[3] === sg), [a, b] = F[f]; return idx[[f, other[a], other[b]]]; };
        for (const [a, b, c] of [[0, 1, 2], [0, 2, 1], [1, 2, 0]]) for (const i of [-1, 1]) for (const j of [-1, 1]) { const k = v => { const q = [0, 0, 0]; q[a] = i; q[b] = j; q[c] = v; return q; }; quad(at(a, i, k(-1)), at(a, i, k(1)), at(b, j, k(1)), at(b, j, k(-1))); }
        for (const i of [-1, 1]) for (const j of [-1, 1]) for (const k of [-1, 1]) { const q = [i, j, k], a = at(0, i, q), b = at(1, j, q), c = at(2, k, q); i * j * k > 0 ? I.push(a, b, c) : I.push(a, c, b); }
      }
      this.raw(n, P, N, U, I, this.shade(o), o.x);
    });
  }
  /** round post or disc, wider at the bottom if you like. cyl('stone', [r bottom, r top, height], pos, { seg, turn, mid }) */
  cyl(n, [r0, r1, h], pos = [0, 0, 0], o = {}) { const e = min(o.edge ?? .008, min(max(r0, r1), h) * .4), y = o.mid ? -h / 2 : 0; const prof = []; if (r0 > 0 && o.cap !== false) prof.push([0, 0], [r0 - e, 0]); prof.push([r0, min(e, h / 3)], [r1, h - min(e, h / 3)]); if (r1 > 0 && o.cap !== false) prof.push([max(0, r1 - e), h], [0, h]); return this.lathe(n, prof.map(([r, q]) => [r, q + y]), pos, { seg: o.seg ?? clamp(Math.round(max(r0, r1) * 40) + 6, 6, 40), sharp: true, ...o }); }
  /** turned form: profile is a list of [radius, height] from bottom to top. sharp: false gives one soft surface */
  lathe(n, prof, pos = [0, 0, 0], o = {}) {
    return this.at(pos, o.turn ?? 0, () => {
      const seg = o.seg ?? 24, big = o.uvr ?? max(.02, ...prof.map(q => q[0])), arc = (o.arc ?? 360) * DEG, P = [], N = [], U = [], I = []; let run = 0; const add = (r, y, nr, ny, v) => { for (let k = 0; k <= seg; k++) { const a = k / seg * arc; P.push([sin(a) * r, y, cos(a) * r]); N.push([sin(a) * nr, ny, cos(a) * nr]); U.push(abs(ny) > abs(nr) * 1.4 ? [sin(a) * r, cos(a) * r] : [k / seg * arc * big, v]); } };
      const seat = []; for (let i = 0; i < prof.length - 1; i++) { const [ra, ya] = prof[i], [rb, yb] = prof[i + 1], l = hypot(rb - ra, yb - ya) || 1e-6; seat.push([(yb - ya) / l, -(rb - ra) / l, l]); }
      for (let i = 0; i < prof.length - 1; i++) { let a = seat[i], b = seat[i]; if (!o.sharp || (i > 0 && seat[i - 1][0] * a[0] + seat[i - 1][1] * a[1] > .55)) a = i > 0 ? [a[0] + seat[i - 1][0], a[1] + seat[i - 1][1]] : a; if (!o.sharp || (i < seat.length - 1 && seat[i + 1][0] * b[0] + seat[i + 1][1] * b[1] > .55)) b = i < seat.length - 1 ? [b[0] + seat[i + 1][0], b[1] + seat[i + 1][1]] : b; const s = P.length; add(prof[i][0], prof[i][1], a[0], a[1], run); run += seat[i][2]; add(prof[i + 1][0], prof[i + 1][1], b[0], b[1], run); for (let k = 0; k < seg; k++) { const q = s + k, w = s + seg + 1 + k; if (prof[i][0] > 1e-5) I.push(q, q + 1, w + 1); if (prof[i + 1][0] > 1e-5) I.push(q, w + 1, w); } }
      this.raw(n, P, N, U, I, this.shade(o), o.x);
    });
  }
  /** ball or egg: size is a radius or [x, y, z]. bump makes it lumpy like a stone (.1 to .3) */
  ball(n, size, pos = [0, 0, 0], o = {}) {
    const s = Array.isArray(size) ? size : [size, size, size], g = new THREE.IcosahedronGeometry(1, o.detail ?? 3), p = g.attributes.position, sd = o.seed ?? this.count + 1; const key = new Map(), P = [], I = [];
    for (let i = 0; i < p.count; i++) { const k = [p.getX(i), p.getY(i), p.getZ(i)].map(v => v.toFixed(4)).join(); if (!key.has(k)) { key.set(k, P.length); let q = [p.getX(i), p.getY(i), p.getZ(i)]; if (o.bump) { const f = o.freq ?? 1.3, r = 1 + o.bump * (noise3(q[0] * f + sd * 3.7, q[1] * f + sd, q[2] * f) + .45 * noise3(q[0] * f * 2.4, q[1] * f * 2.4 + sd, q[2] * f * 2.4)); q = q.map(v => v * r); if (o.flat) q[1] = max(q[1], -o.flat); } P.push([q[0] * s[0], q[1] * s[1], q[2] * s[2]]); } I.push(key.get(k)); }
    const N = P.map(() => [0, 0, 0]); for (let i = 0; i < I.length; i += 3) { const [a, b, c] = [P[I[i]], P[I[i + 1]], P[I[i + 2]]], u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], v = [c[0] - a[0], c[1] - a[1], c[2] - a[2]], x = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]; for (let k = 0; k < 3; k++) for (let j = 0; j < 3; j++) N[I[i + k]][j] += x[j]; } g.dispose();
    const U = P.map(q => [Math.atan2(q[0], q[2]) * max(s[0], s[2]), q[1]]); return this.at(pos, o.turn ?? 0, () => this.raw(n, P, N, U, I, this.shade(o), o.x));
  }
  /** pipe, branch, rope, handle: a round form along points. r: start radius, r1: end radius */
  tube(n, pts, r, o = {}) {
    const c = new THREE.CatmullRomCurve3(pts.map(v3), !!o.closed, 'centripetal'), S = o.steps ?? max(2, (pts.length - 1) * 5), seg = o.seg ?? 8, F = c.computeFrenetFrames(S, !!o.closed), P = [], N = [], U = [], I = [], L = c.getLength(), X = []; const ctr = c.getSpacedPoints(S);
    for (let i = 0; i <= S; i++) { const t = i / S, R = typeof r === 'function' ? r(t) : mix(r, o.r1 ?? r, t); for (let k = 0; k <= seg; k++) { const a = k / seg * TAU, x = cos(a), y = sin(a), nn = [F.normals[i].x * x + F.binormals[i].x * y, F.normals[i].y * x + F.binormals[i].y * y, F.normals[i].z * x + F.binormals[i].z * y]; P.push([ctr[i].x + nn[0] * R, ctr[i].y + nn[1] * R, ctr[i].z + nn[2] * R]); N.push(nn); U.push([k / seg * TAU * max(r > 0 ? r : .02, .02), t * L]); X.push(o.sway ? o.sway(t) : 0); } }
    for (let i = 0; i < S; i++) for (let k = 0; k < seg; k++) { const a = i * (seg + 1) + k, b = a + seg + 1; I.push(a, a + 1, b + 1, a, b + 1, b); }
    if (o.cap !== false && !o.closed) for (const e of [0, S]) { const s = P.length, T = F.tangents[e], q = e ? 1 : -1; P.push([ctr[e].x, ctr[e].y, ctr[e].z]); N.push([T.x * q, T.y * q, T.z * q]); U.push([0, 0]); X.push(o.sway ? o.sway(e / S) : 0); for (let k = 0; k <= seg; k++) { const w = e * (seg + 1) + k; P.push(P[w]); N.push([T.x * q, T.y * q, T.z * q]); U.push([.01, .01]); X.push(X[w]); } for (let k = 0; k < seg; k++) e ? I.push(s, s + 1 + k, s + 2 + k) : I.push(s, s + 2 + k, s + 1 + k); }
    return this.raw(n, P, N, U, I, this.shade(o), o.sway ? X : o.x);
  }
  /** rope or string that hangs through between two points */
  hang(n, a, b, sag, r = .012, o = {}) { const A = v3(a), B = v3(b), p = []; for (let i = 0; i <= 8; i++) { const t = i / 8; p.push([mix(A.x, B.x, t), mix(A.y, B.y, t) - sag * 4 * t * (1 - t), mix(A.z, B.z, t)]); } return this.tube(n, p, r, { seg: 5, steps: 14, cap: false, ...o }); }
  /** a flat outline [[x,y],...] pulled out along z by depth, with holes. front looks to +z, pos is the zero point of the outline at the back */
  plate(n, outline, depth, pos = [0, 0, 0], o = {}) {
    const sh = new THREE.Shape(outline.map(q => new THREE.Vector2(q[0], q[1]))); for (const h of o.holes ?? []) sh.holes.push(new THREE.Path(h.map(q => new THREE.Vector2(q[0], q[1])))); const e = o.edge ?? 0;
    const g = new THREE.ExtrudeGeometry(sh, { depth: depth - 2 * e, bevelEnabled: e > 0, bevelThickness: e, bevelSize: e, bevelOffset: -e, bevelSegments: 1, curveSegments: 1 }), p = g.attributes.position, q = g.attributes.normal, P = [], N = [], U = [], I = []; const gr = isGrain(n);
    // side walls keep a soft normal around curves
    for (let i = 0; i < p.count; i++) { P.push([p.getX(i), p.getY(i), p.getZ(i) + e]); const nn = [q.getX(i), q.getY(i), q.getZ(i)]; N.push(nn); const side = abs(nn[2]) < .5; let u = side ? (abs(nn[0]) > abs(nn[1]) ? p.getZ(i) : p.getX(i)) : p.getX(i), v = side && abs(nn[1]) >= abs(nn[0]) ? p.getZ(i) : p.getY(i); if (gr && o.across) [u, v] = [v, u]; U.push([u + (o.shift ?? 0), v]); I.push(i); }
    if (o.round) { const m = new Map(); P.forEach((q2, i) => { if (abs(N[i][2]) > .5) return; const k = q2.map(v => v.toFixed(3)).join(); (m.get(k) ?? m.set(k, []).get(k)).push(i); }); for (const l of m.values()) { const s = [0, 0, 0]; l.forEach(i => { for (let j = 0; j < 3; j++) s[j] += N[i][j]; }); const r = hypot(...s); if (r > l.length * .75) l.forEach(i => { N[i] = [s[0] / r, s[1] / r, s[2] / r]; }); } }
    g.dispose(); return this.at(pos, o.turn ?? 0, () => this.raw(n, P, N, U, I, this.shade(o), o.x));
  }
  /** any curved surface: fn(u, v) gives [x, y, z] for u and v from 0 to 1. uv: metres across [U, V]. o.sway(u, v) for cloth */
  sheet(n, fn, nu, nv, o = {}) {
    const P = [], N = [], U = [], I = [], X = [], e = 1e-3; for (let j = 0; j <= nv; j++) for (let i = 0; i <= nu; i++) { const u = i / nu, v = j / nv, p = fn(u, v), a = fn(min(1, u + e), v), b = fn(max(0, u - e), v), c = fn(u, min(1, v + e)), d = fn(u, max(0, v - e)); const x = [a[0] - b[0], a[1] - b[1], a[2] - b[2]], y = [c[0] - d[0], c[1] - d[1], c[2] - d[2]]; P.push(p); N.push([x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]]); U.push([u * (o.uv?.[0] ?? 1), v * (o.uv?.[1] ?? 1)]); X.push(o.sway ? o.sway(u, v) : o.x ?? 0); }
    for (let j = 0; j < nv; j++) for (let i = 0; i < nu; i++) { const a = j * (nu + 1) + i, b = a + nu + 1; I.push(a, a + 1, b + 1, a, b + 1, b); } return this.raw(n, P, N, U, I, o.tints ? P.map((_, k) => o.tints((k % (nu + 1)) / nu, Math.floor(k / (nu + 1)) / nv)) : this.shade(o), X);
  }
  /** four corners, seen from the front: left bottom, right bottom, right top, left top */
  quad(n, a, b, c, d, o = {}) { const A = v3(a), B = v3(b), D = v3(d), nn = B.clone().sub(A).cross(D.clone().sub(A)).normalize(), w = A.distanceTo(B), h = A.distanceTo(D), q = [nn.x, nn.y, nn.z]; const uv = o.uv ?? [[0, 0], [w, 0], [w, h], [0, h]]; return this.raw(n, [a, b, c, d].map(k => { const v = v3(k); return [v.x, v.y, v.z]; }), [q, q, q, q], uv, [0, 1, 2, 0, 2, 3], this.shade(o), o.x); }
  /** a leaf card: a square picture with its stem at pos, growing along dir. nrm bends the shading, so a crown looks round and not like paper */
  card(n, pos, dir, size, o = {}) {
    const p = v3(pos), d = v3(dir).normalize(), ref = abs(d.y) > .9 ? V(1, 0, 0) : V(0, 1, 0); let s = d.clone().cross(ref).normalize(); if (o.roll) s.applyAxisAngle(d, o.roll); const w = size * (o.wide ?? 1) / 2, f = o.nrm ? v3(o.nrm).normalize() : s.clone().cross(d).normalize(), sw = o.sway ?? 0, bend = o.bend ?? 0, g = s.clone().cross(d).multiplyScalar(bend * size); const pt = (a, b) => { const q = p.clone().addScaledVector(s, a * w).addScaledVector(d, b * size).addScaledVector(g, b * b); return [q.x, q.y, q.z]; };
    const N = [f.x, f.y, f.z], x0 = o.sway0 ?? sw * .6; if (!bend) return this.raw(n, [pt(-1, 0), pt(1, 0), pt(1, 1), pt(-1, 1)], [N, N, N, N], [[0, 0], [1, 0], [1, 1], [0, 1]], [0, 1, 2, 0, 2, 3], this.shade({ vary: .3, ...o }), [x0, x0, sw, sw]);
    const xm = (x0 + sw) / 2; return this.raw(n, [pt(-1, 0), pt(1, 0), pt(1, .5), pt(-1, .5), pt(1, 1), pt(-1, 1)], [N, N, N, N, N, N], [[0, 0], [1, 0], [1, .5], [0, .5], [1, 1], [0, 1]], [0, 1, 2, 0, 2, 3, 3, 2, 4, 3, 4, 5], this.shade({ vary: .3, ...o }), [x0, x0, xm, xm, sw, sw]);
  }
  /** put a finished Build into this one */
  put(other, pos = [0, 0, 0], turn = 0, size = 1) { return this.at(pos, turn, () => { for (const [n, b] of other.bags) { const t = this.bag(n), o = t.p.length / 3; _m3.getNormalMatrix(this.m); for (let i = 0; i < b.p.length; i += 3) { _v.set(b.p[i], b.p[i + 1], b.p[i + 2]).applyMatrix4(this.m); _n.set(b.n[i], b.n[i + 1], b.n[i + 2]).applyMatrix3(_m3).normalize(); t.p.push(_v.x, _v.y, _v.z); t.n.push(_n.x, _n.y, _n.z); } for (const v of b.u) t.u.push(v); for (const v of b.c) t.c.push(v); for (const v of b.x) t.x.push(v); for (const i of b.i) t.i.push(o + i); t.any ||= b.any; } }, size); }
  geometry(n) { const b = this.bags.get(n), g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.Float32BufferAttribute(b.p, 3)); g.setAttribute('normal', new THREE.Float32BufferAttribute(b.n, 3)); g.setAttribute('uv', new THREE.Float32BufferAttribute(b.u, 2)); g.setAttribute('color', new THREE.Float32BufferAttribute(b.c, 3)); g.setAttribute('aX', new THREE.Float32BufferAttribute(b.x, 1)); g.setIndex(b.p.length / 3 > 65535 ? new THREE.Uint32BufferAttribute(b.i, 1) : new THREE.Uint16BufferAttribute(b.i, 1)); return g; }
  get triangles() { let n = 0; for (const b of this.bags.values()) n += b.i.length / 3; return n; }
  /** turn into meshes. wind: the parts with sway move. shadow: false for tiny or shining things */
  mesh(o = {}) { const G = new THREE.Group(); for (const n of this.bags.keys()) { if (!this.bags.get(n).i.length) continue; const m = new THREE.Mesh(this.geometry(n), null); dress(m, n, this.bags.get(n).any, o); G.add(m); } return G; }
  /** many copies of this build: list of placements from place(x, y, z, turn, size). tint(i) can give every copy its own shade */
  copies(list, o = {}) { const G = new THREE.Group(); if (!list.length) return G; for (const n of this.bags.keys()) { if (!this.bags.get(n).i.length) continue; const m = new THREE.InstancedMesh(this.geometry(n), null, list.length); list.forEach((q, i) => m.setMatrixAt(i, q)); if (o.tint) list.forEach((_, i) => m.setColorAt(i, new THREE.Color(...[o.tint(i)].flat()))); dress(m, n, this.bags.get(n).any, o); m.computeBoundingSphere(); G.add(m); } return G; }
}
const LIT = n => n.startsWith('glow') || n.startsWith('window');
function dress(m, n, moves, o) { const w = moves && !LIT(n) && o.wind !== false; m.material = mat(n, w); m.castShadow = o.shadow !== false && !LIT(n); m.receiveShadow = true; const d = shadowMat(n, w); if (d) m.customDepthMaterial = d; m.userData.mat = n; if (o.bake === false) m.userData.noBake = true; if (o.mirror === false) m.userData.noMirror = true; if (w) { m.geometry.computeBoundingSphere(); m.geometry.boundingSphere.radius += .6; } }
import { noise as noise3 } from './core.js';
