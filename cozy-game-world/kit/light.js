// light.js - the sun, the lamps, and the light that bounces.
// Bounced light: a grid of measuring points ("probes") stands in the air. Every probe looks around once and remembers how much light arrives
// from which side. One set for sky and sun, one set for lamps and windows, so lamps can go on and off without a new measurement.
import { THREE, V, v3, clamp, noise, ceil, max, min } from './core.js';
import { G, uBake } from './materials.js';

export class Lights {
  constructor(scene) {
    this.scene = scene; this.lamps = []; this.real = []; this.groups = [{ name: 'all', on: () => 1 }]; this.proxies = new THREE.Group(); this.proxies.visible = false; scene.add(this.proxies);
    const s = this.sun = new THREE.DirectionalLight(0xffffff, 1); s.castShadow = true; s.shadow.normalBias = .03; s.shadow.bias = -.0004; scene.add(s, s.target); this.size = 30; this.box = null; this.data = null;
  }
  /** a group of lamps that is switched together: on(t) gives 0 (off) to 1 (on) */
  group(name, on = () => 1) { let i = this.groups.findIndex(g => g.name === name); if (i < 0) { i = this.groups.length; if (i > 15) throw new Error('At most 15 lamp groups'); this.groups.push({ name, on }); } else if (on) this.groups[i].on = on; return i; }
  groupId(name) { const i = this.groups.findIndex(g => g.name === (name ?? 'all')); return i < 0 ? this.group(name) : i; }
  /** power in candela: a candle 2, a garden lamp 12, a street lamp 40. real: true gives sharp light on the things close to it (at most 10), others light softly through the probes */
  lamp(o) {
    const l = { at: v3(o.at), color: new THREE.Color(o.color ?? '#ffb878'), power: o.power ?? 12, real: !!o.real, group: this.groupId(o.group), halo: o.halo ?? 1, flicker: o.flicker ?? 0, reach: o.reach ?? 0, shadow: !!o.shadow, id: this.lamps.length, move: o.move }; this.lamps.push(l);
    if (l.real) { if (this.real.length >= 10) { console.warn('More than 10 real lamps: "' + l.id + '" becomes a soft one'); l.real = false; } else { const p = l.light = new THREE.PointLight(l.color, l.power, l.reach || 0, 2); p.position.copy(l.at); if (l.shadow) { p.castShadow = true; p.shadow.mapSize.set(512, 512); p.shadow.normalBias = .02; p.shadow.bias = -.002; p.shadow.camera.near = o.near ?? .34; if (!l.reach) p.distance = 26; } p.layers.enableAll(); this.scene.add(p); this.real.push(l); } }
    if (!l.real) { const r = o.size ?? .2, m = new THREE.Mesh(new THREE.SphereGeometry(r, 10, 8), new THREE.MeshBasicMaterial({ color: l.color.clone().multiplyScalar(l.power / (Math.PI * r * r)), toneMapped: false })); m.position.copy(l.at); m.userData.proxy = l; this.proxies.add(m); }
    return l;
  }
  dark() { for (const l of this.lamps) { l.now = 0; if (l.light) l.light.intensity = 0; } G.uGIk.value.y = 0; }
  level(l, t) { const f = l.flicker ? 1 + l.flicker * (.6 * noise(t * 7 + l.id * 13.7, l.id) + .4 * noise(t * 17 + l.id * 3.1, l.id, 4)) : 1; return clamp(this.groups[l.group].on(t)) * f; }
  /** called for every frame. jitter moves the light sources a little inside their real size: added up over many pictures this gives true soft shadows */
  update(t, cam, sky, jit = [0, 0], day = 1) {
    this.groups.forEach((g, i) => { G.uOn.value[i] = g.on(t); }); let on = 0, all = 0; for (const l of this.lamps) { const k = this.level(l, t); l.now = k; if (l.move) l.at.copy(v3(l.move(t))); if (l.light) { l.light.position.copy(l.at); if (l.shadow) l.light.position.add(V(jit[0] * .05, jit[1] * .03, (jit[0] + jit[1]) * .03)); l.light.intensity = l.power * k; } else { on += l.power * k; all += l.power; } }
    if (!all) { on = G.uOn.value[0]; all = 1; } G.uGIk.value.y = on / all; G.uGIk.value.x = day;
    const s = this.sun, S = this.size, f = V(0, 0, -1).applyQuaternion(cam.quaternion); f.y = 0; f.normalize(); const c = cam.position.clone().addScaledVector(f, S * .42); c.y = this.floor ?? 0; const d = sky.dir.clone(), u = V(0, 1, 0).cross(d).normalize(), w = d.clone().cross(u); const k = Math.tan(sky.t.soft * .5 * Math.PI / 180);
    const texel = S / s.shadow.mapSize.x; const a = Math.round(c.dot(u) / texel) * texel, b = Math.round(c.dot(w) / texel) * texel; c.copy(u.clone().multiplyScalar(a).addScaledVector(w, b).addScaledVector(d, c.dot(d)));
    s.target.position.copy(c); d.addScaledVector(u, jit[0] * k).addScaledVector(w, jit[1] * k).normalize(); s.position.copy(c).addScaledVector(d, 60); const q = s.shadow.camera; if (q.right !== S / 2) { q.left = q.bottom = -S / 2; q.right = q.top = S / 2; q.near = 1; q.far = 140; q.updateProjectionMatrix(); } s.color.copy(sky.t.sun); s.intensity = day; s.layers.enableAll(); G.uSunV.value.copy(sky.dir);
  }
  /** the lamps that glow in the mist, nearest first */
  halos(cam, n) { return this.lamps.filter(l => l.halo > 0 && l.now > .01).map(l => ({ l, d: l.at.distanceTo(cam.position) })).sort((a, b) => a.d - b.d).slice(0, n); }

  // ---------- probes
  /** where the probes stand: box from low corner to high corner. count: about how many */
  volume(lo, hi, count = 1400) { this.box = { lo: v3(lo), hi: v3(hi), count }; }
  grid(k = 1) { const { lo, hi, count } = this.box, s = hi.clone().sub(lo), c = Math.cbrt(s.x * s.y * s.z / (count * k)); return [clamp(ceil(s.x / c) + 1, 2, 64), clamp(ceil(s.y / (c * .85)) + 1, 2, 24), clamp(ceil(s.z / c) + 1, 2, 64)]; }
  setData(n, f32) {
    const [nx, ny, nz] = n, D = 6 * (nz + 2), a = new Uint16Array(nx * ny * D * 4), hf = THREE.DataUtils.toHalfFloat; for (let v = 0; v < 6; v++) for (let z = -1; z <= nz; z++) { const zz = clamp(z, 0, nz - 1); for (let y = 0; y < ny; y++) for (let x = 0; x < nx; x++) { const o = ((v * (nz + 2) + z + 1) * ny * nx + y * nx + x) * 4, q = (zz * ny * nx + y * nx + x) * 24 + v * 4; for (let k = 0; k < 4; k++) a[o + k] = hf(clamp(f32[q + k], -900, 900)); } }
    const t = new THREE.Data3DTexture(a, nx, ny, D); t.type = THREE.HalfFloatType; t.format = THREE.RGBAFormat; t.minFilter = t.magFilter = THREE.LinearFilter; t.needsUpdate = true; G.tGI.value?.dispose(); G.tGI.value = t; const { lo, hi } = this.box; G.uGIo.value.copy(lo); G.uGIs.value.set(1 / (hi.x - lo.x), 1 / (hi.y - lo.y), 1 / (hi.z - lo.z)); G.uGIn.value.set(nx, ny, nz); this.data = { n, f32 };
  }
  empty() { if (!this.box) this.volume([-1, -1, -1], [1, 1, 1]); const n = [2, 2, 2]; const b = this.data; this.setData(n, new Float32Array(8 * 24)); this.data = b; }
  /** stand at every probe and look around. bounces 2 is enough. calls step(0..1) from time to time */
  async bake(renderer, sky, { k = 1, bounces = 2, face = 16, step = () => { } } = {}) {
    if (!this.box) throw new Error('Call world.volume([x,y,z], [x,y,z]) first: the box in which bounced light is measured'); const n = this.grid(k), [nx, ny, nz] = n, N = nx * ny * nz, scene = this.scene, { lo, hi } = this.box;
    const cube = new THREE.WebGLCubeRenderTarget(face, { type: THREE.HalfFloatType, generateMipmaps: false, minFilter: THREE.LinearFilter }), cam = new THREE.CubeCamera(.04, 260, cube); cam.children.forEach(c => c.layers.set(0)); const out = new THREE.WebGLRenderTarget(4, N, { type: THREE.FloatType, minFilter: THREE.NearestFilter, magFilter: THREE.NearestFilter, depthBuffer: false });
    const sh = new THREE.ShaderMaterial({ depthTest: false, depthWrite: false, uniforms: { e: { value: cube.texture } }, vertexShader: 'void main(){ gl_Position = vec4(position.xy, 0., 1.); }', fragmentShader: `uniform samplerCube e; void main(){ int k = int(gl_FragCoord.x); vec3 a = vec3(0.); float w0 = 0.; const int S = ${face}; for (int f = 0; f < 6; f++) for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { vec2 q = (vec2(i, j) + .5) / float(S) * 2. - 1.; vec3 d = f == 0 ? vec3(1., -q.y, -q.x) : f == 1 ? vec3(-1., -q.y, q.x) : f == 2 ? vec3(q.x, 1., q.y) : f == 3 ? vec3(q.x, -1., -q.y) : f == 4 ? vec3(q.x, -q.y, 1.) : vec3(-q.x, -q.y, -1.); float r2 = dot(d, d), w = 1. / (r2 * sqrt(r2)); vec3 n = d / sqrt(r2); vec3 c = min(textureLod(e, d, 0.).rgb, vec3(400.)); w0 += w; a += c * w * (k == 3 ? 1. : k == 0 ? n.x : k == 1 ? n.y : n.z); } gl_FragColor = vec4(a / w0, 1.); }` });
    const qs = new THREE.Scene(), qm = new THREE.Mesh(new THREE.PlaneGeometry(2, 2), sh), qc = new THREE.Camera(); qm.frustumCulled = false; qs.add(qm);
    const pos = i => V(lo.x + (i % nx) / (nx - 1) * (hi.x - lo.x), lo.y + (Math.floor(i / nx) % ny) / (ny - 1) * (hi.y - lo.y), lo.z + Math.floor(i / (nx * ny)) / (nz - 1) * (hi.z - lo.z));
    const hide = [], sunOn = this.sun.intensity, au = renderer.shadowMap.autoUpdate; scene.traverse(o => { if (o.userData.noBake && o.visible) { o.visible = false; hide.push(o); } }); const dome = sky.dome, kB = sky.u.kB.value, kw = kB.w, tm = renderer.toneMapping; renderer.toneMapping = THREE.NoToneMapping; kB.w = 0; uBake.value = 1;
    const big = this.sun.shadow.camera, keep = [big.left, big.right, big.top, big.bottom], S = max(hi.x - lo.x, hi.z - lo.z) * 1.15 + 6; big.left = big.bottom = -S / 2; big.right = big.top = S / 2; big.updateProjectionMatrix(); const mid = lo.clone().add(hi).multiplyScalar(.5); this.sun.target.position.copy(mid); this.sun.position.copy(mid).addScaledVector(sky.dir, 60); scene.updateMatrixWorld(true); scene.matrixWorldAutoUpdate = false;
    const gik = G.uGIk.value.clone(), emit = G.uEmit.value, ints = this.real.map(l => l.light.intensity); let T = new Float32Array(N * 24); this.setData(n, T); const total = (bounces * 2 + 1) * N; let doneN = 0;
    const look = async (fill) => { renderer.shadowMap.autoUpdate = false; renderer.shadowMap.needsUpdate = true; for (let i = 0; i < N; i++) { cam.position.copy(pos(i)); cam.updateMatrixWorld(true); cam.update(renderer, scene); out.viewport.set(0, i, 4, 1); renderer.autoClear = false; renderer.setRenderTarget(out); renderer.render(qs, qc); renderer.autoClear = true; if (++doneN % 60 === 0) { step(doneN / total); await new Promise(r => setTimeout(r)); } } const buf = new Float32Array(N * 16); renderer.readRenderTargetPixels(out, 0, 0, 4, N, buf); fill(buf); };
    // which probes stand inside a wall: they see mostly the back of things
    const bad = new Uint8Array(N), back = new THREE.ShaderMaterial({ side: THREE.DoubleSide, vertexShader: 'void main(){ vec4 p = vec4(position, 1.);\n#ifdef USE_INSTANCING\n p = instanceMatrix * p;\n#endif\n gl_Position = projectionMatrix * modelViewMatrix * p; }', fragmentShader: 'void main(){ gl_FragColor = vec4(gl_FrontFacing ? 0. : 1., 0., 0., 1.); }' }); const soft = []; scene.traverse(o => { if (o.isMesh && o.visible && (o === dome || o.material?.side === THREE.DoubleSide)) { o.visible = false; soft.push(o); } }); scene.overrideMaterial = back; await look(b => { for (let i = 0; i < N; i++) bad[i] = b[i * 16 + 12] > .22 ? 1 : 0; }); scene.overrideMaterial = null; soft.forEach(o => { o.visible = true; }); back.dispose();
    for (let b = 0; b < bounces; b++) {
      const next = new Float32Array(N * 24);
      for (const lampPass of [0, 1]) { dome.visible = !lampPass; this.sun.intensity = lampPass ? 0 : 1; G.uEmit.value = lampPass; this.proxies.visible = !!lampPass; this.real.forEach(l => { l.light.intensity = lampPass ? l.power : 0; }); G.uGIk.value.set(1 - lampPass, lampPass, 1);
        await look(buf => { for (let i = 0; i < N; i++) for (let c = 0; c < 3; c++) for (let k2 = 0; k2 < 4; k2++) next[i * 24 + (lampPass * 3 + c) * 4 + k2] = buf[i * 16 + k2 * 4 + c]; }); }
      // probes in walls take the average of their free neighbours
      const st = bad.slice(); for (let r = 0; r < 12; r++) { const fix = []; for (let i = 0; i < N; i++) { if (!st[i]) continue; const x = i % nx, y = Math.floor(i / nx) % ny, z = Math.floor(i / (nx * ny)), s = new Float32Array(24); let m = 0; for (const [a, bb, c] of [[1, 0, 0], [-1, 0, 0], [0, 1, 0], [0, -1, 0], [0, 0, 1], [0, 0, -1]]) { const X = x + a, Y = y + bb, Z = z + c; if (X < 0 || Y < 0 || Z < 0 || X >= nx || Y >= ny || Z >= nz) continue; const j = (Z * ny + Y) * nx + X; if (st[j]) continue; m++; for (let q = 0; q < 24; q++) s[q] += next[j * 24 + q]; } if (m) fix.push([i, s, m]); } if (!fix.length) break; for (const [i, s, m] of fix) { for (let q = 0; q < 24; q++) next[i * 24 + q] = s[q] / m; st[i] = 0; } }
      T = next; this.setData(n, T);
    }
    // put everything back
    [big.left, big.right, big.top, big.bottom] = keep; big.updateProjectionMatrix(); scene.matrixWorldAutoUpdate = true; hide.forEach(o => { o.visible = true; }); dome.visible = true; kB.w = kw; renderer.toneMapping = tm; uBake.value = 0; this.proxies.visible = false; this.sun.intensity = sunOn; this.real.forEach((l, i) => { l.light.intensity = ints[i]; }); G.uEmit.value = emit; G.uGIk.value.copy(gik); G.uGIk.value.z = 1; renderer.shadowMap.autoUpdate = au; renderer.setRenderTarget(null); cube.dispose(); out.dispose(); sh.dispose(); step(1); return { n, bad: bad.reduce((a, b) => a + b, 0), N };
  }
  pack() { const { n, f32 } = this.data, a = new Uint16Array(f32.length); for (let i = 0; i < a.length; i++) a[i] = THREE.DataUtils.toHalfFloat(clamp(f32[i], -900, 900)); let s = ''; const b = new Uint8Array(a.buffer); for (let i = 0; i < b.length; i += 8192) s += String.fromCharCode(...b.subarray(i, i + 8192)); return { n, lo: this.box.lo.toArray(), hi: this.box.hi.toArray(), data: btoa(s) }; }
  unpack(j) { const s = atob(j.data), b = new Uint8Array(s.length); for (let i = 0; i < s.length; i++) b[i] = s.charCodeAt(i); const a = new Uint16Array(b.buffer), f = new Float32Array(a.length); for (let i = 0; i < a.length; i++) f[i] = THREE.DataUtils.fromHalfFloat(a[i]); this.volume(j.lo, j.hi); this.setData(j.n, f); G.uGIk.value.z = 1; }
}
