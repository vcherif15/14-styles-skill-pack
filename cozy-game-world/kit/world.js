// world.js - holds everything together: scene, time, walk, pictures, the page with its buttons, and the hooks for the tools.
// Nothing depends on the clock of the computer: at(t) puts the whole world into the state of second t.
import { THREE, V, v3, C, clamp, mix, smooth, part, PI } from './core.js';
import { G, setAlphaCoverage, ground0 } from './materials.js';
import { setBaker } from './textures.js';
import { Sky } from './sky.js';
import { Lights } from './light.js';
import { Look } from './look.js';
import { Walk } from './camera.js';
import { Build } from './build.js';
import { makeWater } from './water.js';
import { Mirror } from './look.js';
import { drawOverlay } from './text.js';

const Q = typeof location !== 'undefined' ? new URLSearchParams(location.search) : new URLSearchParams(''); const CAP = Q.has('cap'), LOW = Q.has('low');
export const QUALITY = { low: { samples: 0, mirror: .35, shadow: 1024, scale: .6, tex: 512 }, normal: { samples: 4, mirror: .5, shadow: 2048, scale: 1, tex: 1024 }, high: { samples: 4, mirror: .75, shadow: 4096, scale: 1, tex: 1024 }, film: { samples: 0, mirror: 1, shadow: 4096, scale: 1, tex: 1024 } };
const GREY = { zen: C('#ffffff', .50), hor: C('#ffffff', .62), glow: C('#ffffff', .03), wide: 1, ground: C('#ffffff', .24), az: 0, el: 44, sun: C('#ffffff', 3.4), soft: 3, disc: 0, clouds: 0, cLit: C('#ffffff', .5), cDark: C('#ffffff', .4), stars: 0, mist: .004, mistH: 12, fog: C('#ffffff', .4), exposure: .72, grade: { shadow: [1, 1, 1], light: [1, 1, 1], contrast: 1, colour: 0 } };

export class World {
  /** o: title, seconds, fps, time ('blue', 'golden', ... or your own), sky: changes to the time of day, page: [w, h] */
  constructor(o = {}) {
    Object.assign(this, { title: o.title ?? 'World', seconds: o.seconds ?? 10, fps: o.fps ?? 24, page: o.page ?? [1920, 1080], moves: [], captions: [], titles: [], sound: null, preview: null, height: () => 0, mode: 'colour', waters: [], doorOpen: null, shutter: o.shutter ?? .5 }); this.quality = Q.get('q') ?? (LOW ? 'low' : 'normal');
    const r = this.renderer = new THREE.WebGLRenderer({ antialias: false, powerPreference: 'high-performance', preserveDrawingBuffer: true }); r.shadowMap.enabled = true; r.shadowMap.type = THREE.PCFShadowMap; r.toneMapping = THREE.NoToneMapping; r.outputColorSpace = THREE.LinearSRGBColorSpace; document.body.appendChild(r.domElement); setBaker(r, +(Q.get('tex') ?? QUALITY[this.quality].tex));
    this.scene = new THREE.Scene(); this.camera = new THREE.PerspectiveCamera(46, 16 / 9, .06, 600); this.camera.layers.enable(0); this.sky = new Sky(o.time ?? 'golden', o.sky); this.scene.add(this.sky.dome); this.lights = new Lights(this.scene); this.look = new Look(r, this.scene, this.camera, this.sky, this.lights); this.set = this.look.set; Object.assign(this.set, o.look ?? {});
    this.free = null; this.errors = []; r.debug.onShaderError = (gl, p, vs, fs) => { const e = [gl.getProgramInfoLog(p), gl.getShaderInfoLog(vs), gl.getShaderInfoLog(fs)].filter(Boolean).join('\n').slice(0, 1500); const src = gl.getShaderSource(gl.getShaderInfoLog(fs) ? fs : vs).split('\n'), n = +(/ERROR: \d+:(\d+)/.exec(e)?.[1] ?? 0); this.errors.push(e); console.error('SHADER', e, n ? src.slice(Math.max(0, n - 3), n + 2).join('\n').slice(0, 1200) : ''); };
  }
  // ---------- building
  /** put a Build (or any three.js object) into the world. o: shadow, bake, mirror, at, turn */
  add(x, o = {}) { const m = x instanceof Build ? x.mesh(o) : x; if (o.at) m.position.copy(v3(o.at)); if (o.turn) m.rotation.y = o.turn * PI / 180; this.scene.add(m); return m; }
  /** many copies: one Build or a list of different ones, and a list of places */
  scatter(b, list, o = {}) { const kinds = Array.isArray(b) ? b : [b], sets = kinds.map(() => []); let last = -1; list.forEach((m, i) => { let k = Math.abs(Math.imul(i * 7 + 3, 2654435761 | 0) >>> 7) % kinds.length; if (k === last && kinds.length > 1) k = (k + 1) % kinds.length; last = k; sets[k].push(m); }); const g = new THREE.Group(); kinds.forEach((q, i) => g.add(q.copies(sets[i], o))); this.scene.add(g); return g; }
  /** fn(t) runs for every frame. It must depend on t only */
  animate(fn) { this.moves.push(fn); return this; }
  /** the land. Also tells the walk and the scatter tools how high the ground is */
  ground(l) { this.height = l.height; this.over = l.over; return this.add(l.build); }
  lamp(o) { return this.lights.lamp(o); }
  lampGroup(name, on) { return this.lights.group(name, on); }
  water(o) { const w = makeWater(this.sky, o); this.scene.add(w.mesh); this.look.mirrors.push(w.mirror); this.waters.push(w); this.look.second = true; return w; }
  /** rain-wet world: amount 0..1. y is the height of the flat ground that mirrors */
  wet(amount, y = 0) { G.uWet.value = amount; const m = new Mirror(y); this.look.mirrors.push(m); this.look.wet = m; return m; }
  /** thin snow on everything that looks up, 0..1 */
  snow(amount) { G.uSnow.value = amount; }
  wind(strength, direction = 35) { const a = direction * PI / 180; G.uWind.value.set(Math.cos(a), Math.sin(a), strength); }
  /** the box in which bounced light is measured (low corner, high corner) */
  volume(lo, hi, count) { this.lights.volume(lo, hi, count); }
  walk(keys, o = {}) { this.path = new Walk(keys, { ground: (x, z) => this.height(x, z), ...o }); return this.path; }
  caption(from, to, text) { this.captions.push({ from, to, text }); }
  /** big words in the picture. place: 'centre', 'low left' */
  titleCard(from, to, text, o = {}) { this.titles.push({ from, to, text, ...o }); }
  /** the world begins as grey plaster and gets its colours from one point outwards. radius(t) in metres; at: [x, y, z] */
  reveal(at, radius) { const u = G.uRev.value; return this.animate(t => { u.set(at[0], at[1], at[2], Math.max(0, radius(t))); }); }
  /** things that are drawn after water: smoke, glass. Call once if you make your own see-through objects and put them on layer 1 */
  late(obj) { obj.traverse(o => o.layers.set(1)); obj.userData.noBake = true; this.look.second = true; this.scene.add(obj); return obj; }

  // ---------- one moment
  at(t) { G.uT.value = t; this.sky.u.kB.value.x = t; for (const f of this.moves) f(t); this.lastT = t; return this; }
  setMode(m) { if (m === this.mode) return; this.mode = m; const g = m === 'grey', u = this.sky.u; if (g) { this.keep = { t: this.sky.t, dir: this.sky.dir }; const d0 = this.path?.pose(0).dir, t = { ...GREY, az: d0 ? Math.atan2(-d0.z, -d0.x) * 180 / PI + 48 : 60 }; this.sky.t = t; this.sky.dir = new Sky(t).dir; } else { this.sky.t = this.keep.t; this.sky.dir = this.keep.dir; } const t = this.sky.t; for (const [k, v] of [['kZen', t.zen], ['kHor', t.hor], ['kGlow', t.glow], ['kGround', t.ground], ['kSunCol', t.sun], ['kLit', t.cLit], ['kDark', t.cDark], ['kFog', t.fog], ['kSun', this.sky.dir]]) u[k].value.copy(v); u.kA.value.set(t.clouds, t.stars, t.disc, t.wide); u.kB.value.y = t.mist; u.kB.value.z = t.mistH; this.look.grey = g; G.uClay.value = g ? 1 : 0; const env = g ? (this.envG ??= this.sky.environment(this.renderer)) : this.env; this.scene.environment = env; this.gOn = !g; }
  prepare() { if (this.ready) return; this.ready = true; this.lights.floor = this.floor ?? this.height(0, 0); ground0.value = this.lights.floor; if (this.mode !== 'grey') { this.env = this.sky.environment(this.renderer); this.scene.environment = this.env; } this.lights.empty(); const j = globalThis.__light; if (j) this.lights.unpack(j); this.gOn = true; if (!this.path) this.walk([{ t: 0, at: [0, 1.6, 6], look: [0, 1, 0] }]); this.look.quality(QUALITY[this.quality]); }
  size(w, h, ratio = 1) { this.renderer.setPixelRatio(ratio); this.renderer.setSize(w, h); const W = Math.round(w * ratio), H = Math.round(h * ratio); this.W = W; this.H = H; this.look.setSize(W, H); for (const q of this.waters) q.uniforms.full.value.set(W, H); }
  /** draw second t. n > 1 adds up n pictures: true motion blur, soft shadows, clean edges */
  draw(t, { n = 1, jitter = n > 1, show = 0, to = null, extra = 0 } = {}) {
    this.prepare(); const L = this.look; L.view = show; L.begin(); const day = this.day ? this.day(t) : 1;
    for (let i = 0; i < n; i++) {
      const k = i + extra, a = (.5 + k * .7548776662) % 1, b = (.5 + k * .5698402910) % 1; const tt = Math.max(0, t + (n > 1 ? ((i + .5) / n - .5) * this.shutter / this.fps : 0)); this.at(tt); const cam = this.camera; let focus = 6; if (this.free) { cam.position.copy(this.free.p); cam.up.set(0, 1, 0); cam.lookAt(this.free.p.clone().add(this.free.d)); cam.fov = this.free.fov ?? 50; cam.aspect = this.W / this.H; cam.updateProjectionMatrix(); cam.updateMatrixWorld(); } else focus = this.path.apply(cam, tt, this.W / this.H).focus;
      if (jitter) { cam.projectionMatrix.elements[8] += (a - .5) * 2 / this.W; cam.projectionMatrix.elements[9] += (b - .5) * 2 / this.H; cam.projectionMatrixInverse.copy(cam.projectionMatrix).invert(); }
      const ra = Math.sqrt((k * .3247 + .5) % 1), an = k * 2.39996; const g = this.mode === 'grey'; this.lights.update(tt, cam, this.sky, jitter ? [ra * Math.cos(an), ra * Math.sin(an)] : [0, 0], g ? 1 : day); if (g || this.lampsOff) this.lights.dark(); G.uGIk.value.z = !g && this.lights.data ? 1 : 0; this.scene.environmentIntensity = g ? 1 : day; G.uEmit.value = this.lampsOff ? 0 : 1;
      for (const w of this.waters) { w.uniforms.tO.value = L.o.texture; w.uniforms.uDayW.value = day; w.uniforms.uRef.value = g ? 0 : 1; } this.hooks?.forEach(f => f(L)); L.sample(1 / n, k + 1, this.sky.t.grade ? { ...this.sky.t.grade, exposure: this.sky.t.exposure } : {}, focus, day); }
    const fade = this.fade ? this.fade(t) : 1; L.present(t, show || this.mode === 'grey' ? null : drawOverlay(this, t), fade, to); return L.info;
  }
  /** for the passes: 1 surface directions, 2 plain colours, 3 roughness, 0 normal */
  showMat(v) { G.uShow.value = v; }
  /** the finished light on a world made of plaster */
  lightOnly(v) { G.uClay.value = v ? 1 : this.mode === 'grey' ? 1 : 0; }
  start() { startPage(this); return this; }
}

// ---------- the page
function startPage(w) {
  const T0 = performance.now(); const api = globalThis.__cozy = { world: w, buildMs: 0, ...hooks(w) }; const [pw, ph] = w.page;
  if (CAP) { w.size(+(Q.get('w') ?? 960), +(Q.get('h') ?? 540), 1); api.buildMs = performance.now() - T0; api.ready = true; return; }
  const ui = document.getElementById('ui'); const $ = id => document.getElementById(id); let play = true, t = 0, last = 0, drag = null; const keys = {}; const yaw = d => Math.atan2(d.z, d.x);
  const fit = () => { const a = pw / ph, W = Math.min(innerWidth, innerHeight * a), H = W / a, q = QUALITY[w.quality]; w.size(Math.round(W), Math.round(H), Math.min(devicePixelRatio, 1.5) * q.scale); w.renderer.domElement.style.width = W + 'px'; w.renderer.domElement.style.height = H + 'px'; still = 0; }; let still = 0; addEventListener('resize', fit);
  const setPlay = v => { play = v; if (v) w.free = null; $('play').textContent = v ? 'Pause' : 'Play'; still = 0; music(v); }; let actx = null, src = null, buf = null, quiet = true; const music = async v => { src?.stop(); src = null; if (!v || quiet || !w.sound) return; actx ??= new AudioContext(); if (!buf) { const m = await api.mix(); buf = actx.createBuffer(2, m.l.length, 48000); buf.copyToChannel(m.l, 0); buf.copyToChannel(m.r, 1); } src = actx.createBufferSource(); src.buffer = buf; src.connect(actx.destination); src.start(0, t); };
  $('play').onclick = () => setPlay(!play); $('bar').oninput = e => { t = e.target.value / 1000 * w.seconds; w.free = null; setPlay(false); }; $('grey').onclick = () => { w.prepare(); w.setMode(w.mode === 'grey' ? 'colour' : 'grey'); $('grey').textContent = w.mode === 'grey' ? 'Colour' : 'Grey'; still = 0; }; $('map').onclick = () => { const m = $('mapbox'); if (!m.hidden) { m.hidden = true; return; } w.prepare(); $('mapimg').src = api.map(900); m.hidden = false; fit(); }; $('mapbox').onclick = () => { $('mapbox').hidden = true; }; $('snd').onclick = () => { quiet = !quiet; $('snd').textContent = quiet ? 'Sound' : 'Mute'; music(play); }; $('q').value = w.quality; $('q').onchange = e => { w.quality = e.target.value; w.look.quality(QUALITY[w.quality]); fit(); };
  if (!w.sound) $('snd').hidden = true; if (pw < ph) document.body.classList.add('tall');
  addEventListener('keydown', e => { if (e.code === 'Space' && e.target.tagName !== 'BUTTON') { e.preventDefault(); setPlay(!play); } if (e.code === 'KeyG') $('grey').click(); if (e.code === 'KeyM') $('map').click(); if (e.code === 'KeyH') ui.hidden = !ui.hidden; keys[e.code] = 1; }); addEventListener('keyup', e => { keys[e.code] = 0; }); const el = w.renderer.domElement; el.style.touchAction = 'none';
  const loosen = () => { if (w.free) return; const c = w.camera; w.free = { p: c.position.clone(), d: V(0, 0, -1).applyQuaternion(c.quaternion), fov: c.fov }; setPlay(false); w.free ??= { p: c.position.clone(), d: V(0, 0, -1).applyQuaternion(c.quaternion), fov: c.fov }; };
  el.onpointerdown = e => { loosen(); drag = [e.clientX, e.clientY]; el.setPointerCapture(e.pointerId); }; el.onpointermove = e => { if (!drag || !w.free) return; const d = w.free.d, y = yaw(d) - (e.clientX - drag[0]) * .003, p = clamp(Math.asin(d.y) + (e.clientY - drag[1]) * .003, -1.4, 1.4); d.set(Math.cos(y) * Math.cos(p), Math.sin(p), Math.sin(y) * Math.cos(p)); drag = [e.clientX, e.clientY]; still = 0; }; el.onpointerup = () => { drag = null; };
  w.prepare(); fit(); $('load').remove(); let slow = 0, tick = 0; w.renderer.setAnimationLoop(now => { const dt = Math.min(.1, (now - last) / 1000 || 0); last = now; const go = ['KeyW', 'KeyA', 'KeyS', 'KeyD', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].some(k => keys[k]); if (go) { loosen(); const f = w.free, s = V(-f.d.z, 0, f.d.x).normalize(), v = dt * (keys.ShiftLeft ? 6 : 1.8); if (keys.KeyW || keys.ArrowUp) f.p.addScaledVector(f.d, v); if (keys.KeyS || keys.ArrowDown) f.p.addScaledVector(f.d, -v); if (keys.KeyD || keys.ArrowRight) f.p.addScaledVector(s, v); if (keys.KeyA || keys.ArrowLeft) f.p.addScaledVector(s, -v); still = 0; }
    if (play) { t += dt; if (t >= w.seconds) { t = 0; if (!quiet) music(true); } w.draw(t); still = 0; } else if (w.free) { t += dt; w.draw(t); } else if (still < 24) { w.draw(t, { n: 1, jitter: true, extra: still }); still++; if (still === 24) w.draw(t, { n: 12 }); }
    $('bar').value = t / w.seconds * 1000; $('t').textContent = t.toFixed(1) + ' s'; if (play && ++tick > 40) { slow = slow * .95 + dt * .05; if (slow > .055 && w.quality === 'normal' && tick > 160 && !w.asked) { w.asked = true; w.quality = 'low'; $('q').value = 'low'; w.look.quality(QUALITY.low); fit(); } } });
}
const png = (c, type = 'image/png', q) => c.toDataURL(type, q);
/** what the tools call from outside */
function hooks(w) {
  let rt = null; const V4 = new Float32Array(4);
  return {
    info: () => ({ title: w.title, seconds: w.seconds, fps: w.fps, page: w.page, captions: w.captions, preview: w.preview ?? [w.seconds * .12, w.seconds * .5, w.seconds * .9], keys: w.path?.K.map(k => ({ t: +k.t.toFixed(2), at: k.at, look: k.look })), length: w.path?.length, lamps: w.lights.lamps.length, real: w.lights.real.length, light: !!globalThis.__light, volume: !!w.lights.box }),
    size: (a, b) => { w.size(a, b, 1); }, quality: q => { w.quality = q; w.look.q && w.look.quality(QUALITY[q]); setAlphaCoverage(q !== 'film' && q !== 'low'); }, mode: m => { w.prepare(); w.setMode(m); }, view: (p, d, fov) => { w.free = p ? { p: v3(p), d: v3(d).sub(v3(p)).normalize(), fov } : null; },
    draw: (t, o) => w.draw(t, o),
    /** raw pixels, bottom row first */
    grab: (t, o = {}) => { const W = w.W, H = w.H; if (!rt || rt.width !== W || rt.height !== H) { rt?.dispose(); rt = new THREE.WebGLRenderTarget(W, H, { depthBuffer: false }); } const i = w.draw(t, { ...o, to: rt }); const a = new Uint8Array(W * H * 4); w.renderer.readRenderTargetPixels(rt, 0, 0, W, H, a); api_last = i; return a; },
    calls: () => api_last,
    // the finished picture as a jpg or png address
    shot(t, o = {}) { const a = this.grab(t, o), W = w.W, H = w.H, c = document.createElement('canvas'); c.width = W; c.height = H; const g = c.getContext('2d'), im = g.createImageData(W, H); for (let y = 0; y < H; y++) im.data.set(a.subarray((H - 1 - y) * W * 4, (H - y) * W * 4), y * W * 4); for (let i = 3; i < im.data.length; i += 4) im.data[i] = 255; g.putImageData(im, 0, 0); return png(c, o.type ?? 'image/png', .92); },
    bake: async (k, bounces) => { w.prepare(); w.at(0); w.lights.update(0, w.camera, w.sky); const r = await w.lights.bake(w.renderer, w.sky, { k, bounces, face: k < .5 ? 8 : 16, step: p => { globalThis.__progress = p; } }); return { ...r, pack: w.lights.pack() }; },
    compile: async () => { w.prepare(); w.at(0); w.path.apply(w.camera, 0, 16 / 9); w.lights.update(0, w.camera, w.sky); await w.renderer.compileAsync(w.scene, w.camera); return true; },
    mix: async () => { const { Mix } = await import('./sound.js'); const m = new Mix(w.seconds); if (w.sound) await w.sound(m); return m.finish(); },
    /** the map from above: buildings cut at head height, the walk in red, with times and looking directions */
    map(px = 1200, cut = 2.6) {
      w.prepare(); const old = w.mode, keepS = w.lights.size; w.setMode('grey'); const P = [], n = 160; for (let i = 0; i <= n; i++) P.push(w.path.place(w.path.length * i / n)); const L = w.path.K.map(k => v3(k.look)); let x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9; for (const p of [...P, ...L.filter(l => l.distanceTo(P[0]) < 60)]) { x0 = Math.min(x0, p.x); x1 = Math.max(x1, p.x); z0 = Math.min(z0, p.z); z1 = Math.max(z1, p.z); } const s = Math.max(x1 - x0, z1 - z0, 8) * .62 + 2.5, cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, cam = new THREE.OrthographicCamera(-s, s, s, -s, .1, 80); const floor = w.height(cx, cz); cam.position.set(cx, floor + cut + .1, cz); cam.up.set(0, 0, -1); cam.lookAt(cx, floor, cz); cam.layers.enableAll(); cam.updateMatrixWorld(); w.at(0); const dir = w.sky.dir.clone(); w.sky.dir = V(-.35, .85, .4).normalize(); w.lights.size = s * 2.6; const lc = new THREE.PerspectiveCamera(); lc.position.set(cx, 2, cz); w.lights.update(0, lc, w.sky); w.lights.dark(); w.sky.dir = dir; const t = new THREE.WebGLRenderTarget(px, px, { samples: 4 }), r = w.renderer; const fl = w.sky.dome.visible; w.sky.dome.visible = false; r.setRenderTarget(t); r.setClearColor(0x777777, 1); r.clear(); G.uGIk.value.z = 0; r.render(w.scene, cam); const a = new Uint8Array(px * px * 4); r.setRenderTarget(null); r.readRenderTargetPixels(t, 0, 0, px, px, a); t.dispose(); w.sky.dome.visible = fl; w.lights.size = keepS; w.setMode(old);
      const c = document.createElement('canvas'); c.width = c.height = px; const g = c.getContext('2d'), im = g.createImageData(px, px); for (let y = 0; y < px; y++) for (let x = 0; x < px; x++) { const i = ((px - 1 - y) * px + x) * 4, o = (y * px + x) * 4; for (let k = 0; k < 3; k++) im.data[o + k] = 255 * Math.pow(Math.min(1, a[i + k] / 255 * .9), 1 / 2.2); im.data[o + 3] = 255; } g.putImageData(im, 0, 0);
      const X = v => (v - cx + s) / (2 * s) * px, Y = v => (v - cz + s) / (2 * s) * px, u = px / 1200; g.lineWidth = 7 * u; g.strokeStyle = '#d8382a'; g.lineJoin = g.lineCap = 'round'; g.beginPath(); P.forEach((p, i) => i ? g.lineTo(X(p.x), Y(p.z)) : g.moveTo(X(p.x), Y(p.z))); g.stroke(); g.font = `600 ${24 * u}px sans-serif`; let lx = -99, ly = -99; for (const k of w.path.K) { const q = w.path.pose(k.t), a2 = Math.atan2(q.dir.z, q.dir.x), h = Math.atan(Math.tan(q.fov * PI / 360) * w.page[0] / w.page[1]), R = 150 * u, px2 = X(q.p.x), py = Y(q.p.z); g.fillStyle = 'rgba(33,96,168,.20)'; g.beginPath(); g.moveTo(px2, py); g.arc(px2, py, R, a2 - h, a2 + h); g.fill(); g.fillStyle = '#d8382a'; g.beginPath(); g.arc(px2, py, 11 * u, 0, 7); g.fill(); if (Math.hypot(px2 - lx, py - ly) < 34 * u) continue; lx = px2; ly = py; const tx = k.t.toFixed(1) + ' s', tw = g.measureText(tx).width; g.fillStyle = 'rgba(255,255,255,.92)'; g.fillRect(px2 + 18 * u, py - 36 * u, tw + 16 * u, 32 * u); g.fillStyle = '#20262b'; g.fillText(tx, px2 + 26 * u, py - 12 * u); }
      const bar = [1, 2, 5, 10].find(v => v / (2 * s) * px > 90 * u) ?? 10; g.fillStyle = '#20262b'; g.fillRect(30 * u, px - 40 * u, bar / (2 * s) * px, 6 * u); g.fillText(bar + ' m', 30 * u, px - 50 * u); return png(c, 'image/jpeg', .9); },
    /** looks for the usual mistakes along the walk */
    check(count = 48) {
      w.prepare(); w.setMode('colour'); const out = [], r = w.renderer, W = 64, H = 36, t = new THREE.WebGLRenderTarget(W, H, { type: THREE.FloatType, minFilter: THREE.NearestFilter, magFilter: THREE.NearestFilter }); const probe = new THREE.ShaderMaterial({ side: THREE.DoubleSide, vertexShader: 'varying float z; void main(){ vec4 p = vec4(position, 1.);\n#ifdef USE_INSTANCING\n p = instanceMatrix * p;\n#endif\n p = modelViewMatrix * p; z = -p.z; gl_Position = projectionMatrix * p; }', fragmentShader: 'varying float z; void main(){ gl_FragColor = vec4(z, gl_FrontFacing ? 0. : 1., 0., 1.); }' }); const c = new THREE.PerspectiveCamera(60, W / H, .02, 200), hide = []; const buf = new Float32Array(W * H * 4); w.scene.traverse(o => { if (o.isMesh && o.visible && (o === w.sky.dome || o.material?.isShaderMaterial || o.layers.mask !== 1 || o.material?.side === THREE.DoubleSide)) { o.visible = false; hide.push(o); } });
      const T = w.path.length; let close = null, wall = null, prev = null, pv = null, maxV = 0, maxA = 0, tA = 0, maxTurn = 0, tTurn = 0; const see = (p, d, fov) => { c.fov = fov; c.position.copy(p); c.up.set(0, 1, 0); c.lookAt(p.clone().add(d)); c.updateProjectionMatrix(); c.updateMatrixWorld(); w.scene.overrideMaterial = probe; r.setRenderTarget(t); r.setClearColor(0, 1); r.clear(); r.render(w.scene, c); w.scene.overrideMaterial = null; r.readRenderTargetPixels(t, 0, 0, W, H, buf); let m = 1e9, back = 0, n = 0; for (let i = 0; i < W * H; i++) { const z = buf[i * 4]; if (z > 0) { n++; m = Math.min(m, z); if (buf[i * 4 + 1] > .5) back++; } } return { m, back: back / (W * H) }; };
      for (let i = 0; i <= count; i++) { const tt = T * i / count; w.at(tt); const q = w.path.pose(tt); const a = see(q.p, q.dir, q.fov); if (a.back > .10 && !wall) wall = { t: tt, back: a.back }; if (a.m < .22 && (!close || a.m < close.m)) close = { t: tt, m: a.m }; if (prev && q.p.distanceTo(prev) > .01) { const dir = q.p.clone().sub(prev), l = dir.length(); const f = see(prev, dir.normalize(), 24); if (f.m < l * .98 && !wall) wall = { t: tt, back: 1 }; } prev = q.p.clone(); }
      const dt = 1 / 24; for (let tt = dt; tt < T; tt += dt) { const v = w.path.speed(tt); maxV = Math.max(maxV, v); if (pv !== null) { const a = Math.abs(v - pv) / dt; if (a > maxA) { maxA = a; tA = tt; } } pv = v; const d0 = w.path.pose(tt - dt).dir, d1 = w.path.pose(tt).dir, turn = d0.angleTo(d1) / dt * 57.3; if (turn > maxTurn) { maxTurn = turn; tTurn = tt; } }
      hide.forEach(o => { o.visible = true; }); t.dispose(); probe.dispose(); r.setRenderTarget(null);
      if (wall) out.push(`WALL: at ${wall.t.toFixed(1)} s the camera is inside something or walks through it`); if (close) out.push(`CLOSE: at ${close.t.toFixed(1)} s something is only ${(close.m * 100).toFixed(0)} cm from the lens`); if (maxV > 1.7) out.push(`FAST: ${maxV.toFixed(1)} m/s. A visitor strolls at 0.5 to 1.1`); if (maxA > 2.2) out.push(`JERK: the speed jumps at ${tA.toFixed(1)} s (${maxA.toFixed(1)} m/s2)`); if (maxTurn > 42) out.push(`TURN: the head turns ${maxTurn.toFixed(0)} degrees per second at ${tTurn.toFixed(1)} s, 30 is a calm look round`); if (w.path.length < w.seconds - .3) out.push(`SHORT: the walk ends at ${w.path.length.toFixed(1)} s, the film at ${w.seconds} s`);
      return { notes: out, maxSpeed: +maxV.toFixed(2), maxTurn: Math.round(maxTurn), errors: w.errors };
    },
    stats: () => ({ calls: api_last?.[0], triangles: api_last?.[1], geometries: w.renderer.info.memory.geometries, textures: w.renderer.info.memory.textures, programs: w.renderer.info.programs?.length, gpu: (() => { const gl = w.renderer.getContext(), e = gl.getExtension('WEBGL_debug_renderer_info'); return e ? gl.getParameter(e.UNMASKED_RENDERER_WEBGL) : '?'; })() }),
  };
}
let api_last = null;
