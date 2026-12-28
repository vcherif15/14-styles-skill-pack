// model.js - free 3D models (glb). Poly Haven, Quaternius and Kenney give many away under CC0. Always look at the licence and write it into credits.md.
import { THREE, V, v3 } from './core.js';
import { GLTFLoader } from './vendor/GLTFLoader.min.js';
import { adopt } from './materials.js';
/** address of a file in your project folder, for example asset('assets/tree.glb'). build puts the file into the page, so write the name directly, not in a variable */
export const asset = name => globalThis.__assets?.[name] ?? name;
/** const m = await load(asset('assets/boat.glb'), { size: 2.4 }); world.add(m.scene). size: longest side in metres. Stands on y = 0 afterwards. m.play(t) moves its animation */
export async function load(url, o = {}) {
  const g = await new Promise((ok, no) => new GLTFLoader().load(url, ok, undefined, e => no(new Error('Model did not load: ' + url.slice(0, 80) + ' ' + (e.message ?? e))))), s = g.scene; s.traverse(m => { if (!m.isMesh) return; m.castShadow = m.receiveShadow = true; for (const q of [m.material].flat()) if (q.isMeshStandardMaterial) { if (o.rough !== undefined) q.roughness = o.rough; adopt(q); } });
  s.updateMatrixWorld(true); const b = new THREE.Box3().setFromObject(s), d = b.getSize(V()), k = o.size ? o.size / Math.max(d.x, d.y, d.z) : 1, w = new THREE.Group(); s.scale.multiplyScalar(k); s.position.set(-(b.min.x + b.max.x) / 2 * k, -b.min.y * k, -(b.min.z + b.max.z) / 2 * k); w.add(s); const mixer = g.animations.length ? new THREE.AnimationMixer(s) : null; if (mixer) mixer.clipAction(g.animations.find(a => a.name === o.clip) ?? g.animations[0]).play();
  return { scene: w, clips: g.animations.map(a => a.name), parts: (() => { const n = []; s.traverse(m => { if (m.isMesh) n.push(m.name); }); return n; })(), size: d.multiplyScalar(k), play: t => mixer?.setTime(t) };
}
