// camera.js - the walk. You give a few places with a time and something to look at; the walk between them is smooth, eased and human.
//   world.walk([ { t: 0, at: [0, 8], look: [0, 2, 0] }, { t: 4, at: [1, 4], look: [3, 1.2, 0], hold: 1 }, ... ])
// at: [x, z] stands on the ground at eye height, [x, y, z] is an exact camera position. hold: seconds to stand still. fov: lens (degrees, vertical).
import { THREE, V, v3, mix, clamp, curve1, noise, hypot, sin, cos, atan2, PI } from './core.js';

export class Walk {
  constructor(keys, o = {}) {
    this.eye = o.eye ?? 1.6; this.ground = o.ground ?? (() => 0); this.shake = o.shake ?? 1; this.stride = o.stride ?? .72; this.keys = keys;
    const K = []; let time = 0; keys.forEach((k, i) => { if (k.t !== undefined) time = k.t; else if (i) { const a = keys[i - 1].at, b = k.at; time = K[K.length - 1].t + hypot(b[0] - a[0], b[b.length - 1] - a[a.length - 1]) / (o.speed ?? .8); } const q = { ...k, t: time }; K.push(q); if (k.hold) { time += k.hold; K.push({ ...q, t: time, look: k.lookEnd ?? k.look }); } }); this.K = K; this.length = K[K.length - 1].t;
    const P = K.map(k => k.at.length === 2 ? V(k.at[0], 0, k.at[1]) : v3(k.at)); this.free = K.map(k => k.at.length === 3);
    // places without repeats make the path; the time curve says how far along we are
    const pts = [], where = []; P.forEach(p => { if (!pts.length || pts[pts.length - 1].distanceTo(p) > 1e-3) pts.push(p); where.push(pts.length - 1); });
    if (pts.length > 1) { this.path = new THREE.CatmullRomCurve3(pts, false, 'centripetal'); this.path.arcLengthDivisions = 60 * pts.length; const L = this.path.getLengths(), n = pts.length - 1, at = pts.map((_, i) => L[Math.round(i / n * (L.length - 1))]); this.total = L[L.length - 1]; this.s = curve1(K.map(k => k.t), where.map(i => at[i])); if (o.flying) { const s0 = this.s, a = K[0].t, b = this.length, m = at[1] - at[0]; this.s = t => s0(t); } } else { this.path = null; this.total = 0; this.one = pts[0]; this.s = () => 0; }
    const T = K.map(k => k.t), L3 = K.map(k => v3(k.look)); this.lk = [0, 1, 2].map(i => curve1(T, L3.map(v => v.getComponent(i)))); this.fovAt = curve1(T, K.map(k => k.fov ?? o.fov ?? 46)); this.upAt = curve1(T, K.map(k => k.eye ?? this.eye)); this.rollAt = curve1(T, K.map(k => k.roll ?? 0));
    const F = K.map((k, i) => k.focus ?? null); this.focusAt = F.some(f => f !== null) ? curve1(T, F.map((f, i) => f ?? L3[i].distanceTo(P[i]))) : null;
  }
  place(t) { const s = this.s(t); if (!this.path) { const p = this.one.clone(); if (!this.free[0]) p.y = this.ground(p.x, p.z) + this.upAt(t); return p; } const p = this.path.getPointAt(clamp(s / this.total)); if (!this.free[0]) { let g = 0; for (const [a, b] of [[0, 0], [.35, 0], [-.35, 0], [0, .35], [0, -.35]]) g += this.ground(p.x + a, p.z + b) / 5; p.y = g + this.upAt(t); } return p; }
  /** everything about the camera at time t */
  pose(t) {
    const T = clamp(t, 0, this.length), p = this.place(T), d = V(); for (const [o, w] of [[-.45, 1], [-.22, 2], [0, 3], [.22, 2], [.45, 1]]) { const u = clamp(T + o, 0, this.length); d.addScaledVector(V(...this.lk.map(f => f(u))).sub(this.place(u)).normalize(), w); } d.normalize();
    const speed = this.speed(T), k = this.shake, bob = sin(this.s(T) / this.stride * PI), mv = clamp(speed / .9); const yaw = atan2(d.z, d.x) + k * (.0042 * noise(t * .55, 1) + .0014 * noise(t * 1.9, 2) + .0016 * mv * sin(this.s(T) / this.stride * PI * .5)), pit = Math.asin(d.y) + k * (.0036 * noise(t * .5, 5) + .0012 * noise(t * 2.1, 6)); p.y += k * (.012 * mv * bob * bob + .004 * sin(t * 1.6)); p.x += k * .006 * noise(t * .6, 9); p.z += k * .006 * noise(t * .6, 12);
    const dir = V(cos(yaw) * cos(pit), sin(pit), sin(yaw) * cos(pit)), look = V(...this.lk.map(f => f(T))); return { p, dir, look, roll: (this.rollAt(T) * PI / 180) + k * .0022 * noise(t * .45, 20), fov: this.fovAt(T), focus: this.focusAt ? this.focusAt(T) : Math.max(.6, look.sub(p).dot(dir)), speed };
  }
  speed(t) { const e = .04, a = clamp(t - e, 0, this.length), b = clamp(t + e, 0, this.length); return Math.abs(this.s(b) - this.s(a)) / Math.max(1e-6, b - a); }
  /** the moments when a foot comes down, for the sound of the steps */
  steps() { const out = []; let n = 0; for (let t = 0; t < this.length; t += .02) { const k = Math.floor(this.s(t) / this.stride); if (k > n) { n = k; if (this.speed(t) > .12) out.push(t); } } return out; }
  apply(cam, t, aspect) { const q = this.pose(t); cam.position.copy(q.p); cam.up.set(0, 1, 0); cam.lookAt(q.p.clone().add(q.dir)); if (q.roll) cam.rotateZ(q.roll); cam.fov = aspect < 1 ? 2 * Math.atan(Math.tan(q.fov * PI / 360) * Math.min(1.9, 1.25 / Math.sqrt(aspect))) * 180 / PI : q.fov; cam.aspect = aspect; cam.updateProjectionMatrix(); cam.updateMatrixWorld(); return q; }
}
