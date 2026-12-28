// materials.js - one physically based material with many settings. define('name', {...}) makes a new one, mat('name') gives it to you.
// The recipe (textures.js) gives the relief, the material gives colours, dirt, moss, snow, wetness, glow, and leaves that let light through.
import { THREE } from './core.js';
import { bakeTexture, noiseTexture, leafTexture } from './textures.js';

const col = h => new THREE.Color(h);
/** values shared by all materials. The world sets them every frame */
export const G = {
  uT: { value: 0 }, uWind: { value: new THREE.Vector3(.8, .6, .5) }, uClay: { value: 0 }, uRev: { value: new THREE.Vector4(0, 0, 0, -1) }, uShow: { value: 0 }, uEmit: { value: 1 }, uOn: { value: new Float32Array(16).fill(1) },
  uWet: { value: 0 }, uSnow: { value: 0 }, tN: { value: null }, tGI: { value: null }, uGIo: { value: new THREE.Vector3() }, uGIs: { value: new THREE.Vector3(1, 1, 1) }, uGIn: { value: new THREE.Vector3(1, 1, 1) }, uGIk: { value: new THREE.Vector3(0, 0, 0) },
  tMir: { value: null }, uMirM: { value: new THREE.Matrix4() }, uMirK: { value: new THREE.Vector4(0, 0, 0, 0) }, uSunV: { value: new THREE.Vector3(0, 1, 0) },
};
// ---------- the library. a light colour, b dark colour, j joint colour, tex recipe, size: how much bigger or smaller the relief is
const LIB = {
  // wood
  woodWarm: { tex: 'wood', a: '#a8713f', b: '#5b3318', j: '#2a1509', stain: .35 }, woodDark: { tex: 'wood', a: '#5a3a24', b: '#2a170c', j: '#120a05', stain: .3 }, woodPale: { tex: 'wood', a: '#cfa974', b: '#94683a', j: '#5a3b1e', stain: .3 },
  woodGrey: { tex: 'wood', a: '#9a8f82', b: '#5c5248', j: '#2e2823', stain: .5 }, boardsWarm: { tex: 'boards', a: '#a87446', b: '#613a1d', j: '#1c0f07', vary: .5, stain: .4, dirt: .5 }, boardsDark: { tex: 'boards', a: '#5b3c27', b: '#2b190e', j: '#0c0604', vary: .45, stain: .4, dirt: .4 },
  boardsGrey: { tex: 'boards', a: '#a09688', b: '#665b50', j: '#231d18', vary: .45, stain: .5, dirt: .5 }, bark: { tex: 'bark', a: '#7d6a55', b: '#3d2f24', j: '#1b1410', moss: .35, vary: .3 }, barkPale: { tex: 'bark', a: '#d8d2c6', b: '#8d8478', j: '#2c2622', vary: .2 },
  // painted wood: a slightly worn coat of paint
  paintWhite: { tex: 'boards', a: '#ece6da', b: '#cfc6b6', j: '#6d655a', vary: .12, stain: .25, rough: .8, dirt: .4 }, paintRed: { tex: 'boards', a: '#a5372a', b: '#7a2119', j: '#2c0a07', vary: .16, stain: .3, rough: .85, dirt: .4 }, paintBlue: { tex: 'wood', a: '#3e6f97', b: '#28506f', j: '#1b2d3a', stain: .25, rough: .8 }, paintGreen: { tex: 'wood', a: '#3f6b52', b: '#274838', j: '#152419', stain: .25, rough: .8 },
  // walls
  plasterWhite: { tex: 'plaster', a: '#efe7d8', b: '#cbbfaa', j: '#8d8170', stain: .35, dirt: .8 }, plasterCream: { tex: 'plaster', a: '#e8cfa2', b: '#c09f6e', j: '#836646', stain: .4, dirt: .8 }, plasterOchre: { tex: 'plaster', a: '#d99a4e', b: '#a7692c', j: '#6b431f', stain: .45, dirt: .8 }, plasterPink: { tex: 'plaster', a: '#dba188', b: '#b17260', j: '#744538', stain: .4, dirt: .8 },
  limeWhite: { tex: 'limewash', a: '#f1ede5', b: '#d8d1c5', j: '#c4b9a5', stain: .22, dirt: .35 }, limeBlue: { tex: 'limewash', a: '#5f93c4', b: '#3c6c9e', j: '#a8bccb', stain: .4, dirt: .5 }, adobe: { tex: 'plaster', a: '#c38a5c', b: '#8f5b37', j: '#5e3a22', stain: .5, dirt: .6, size: 1.3, bump: 1.6 },
  ashlar: { tex: 'ashlar', a: '#c9b594', b: '#93805f', j: '#6d6049', vary: .25, stain: .35, dirt: .7 }, ashlarGrey: { tex: 'ashlar', a: '#a5a39b', b: '#6d6c66', j: '#4d4c47', vary: .25, stain: .4, dirt: .7, moss: .15 }, rubble: { tex: 'rubble', a: '#a39c8f', b: '#645e55', j: '#77705f', vary: .55, stain: .4, dirt: .6, moss: .3 }, rubbleWarm: { tex: 'rubble', a: '#c2a57c', b: '#836845', j: '#9d8a68', vary: .5, stain: .4, dirt: .6 }, brick: { tex: 'brick', a: '#b4573a', b: '#74301f', j: '#a89a86', vary: .5, stain: .35, dirt: .6 },
  // single stones without joints, for blocks, steps, columns and frames
  stoneWarm: { tex: 'stone', a: '#cdb994', b: '#93805f', j: '#6b5b42', tri: true, stain: .4, moss: .1 }, stoneGrey: { tex: 'stone', a: '#a19e96', b: '#67655f', j: '#484641', tri: true, stain: .45, moss: .2 }, stoneDark: { tex: 'stone', a: '#77736e', b: '#413f3d', j: '#262524', tri: true, stain: .45, moss: .3 }, granite: { tex: 'stone', a: '#b6a48c', b: '#776758', j: '#453d36', tri: true, stain: .45, moss: .18, size: .8 }, marble: { tex: 'stone', a: '#ece8e0', b: '#c6c0b5', j: '#a8a196', tri: true, stain: .25, rough: .55 },
  // floors
  cobble: { tex: 'cobble', a: '#98938a', b: '#55514b', j: '#2f2b26', vary: .4, stain: .3, moss: .2, wet: 1 }, flag: { tex: 'flag', a: '#a49a8a', b: '#665e52', j: '#322c25', vary: .35, stain: .35, moss: .15, wet: 1 }, sett: { tex: 'sett', a: '#8d8a86', b: '#4c4a48', j: '#26231f', vary: .4, stain: .3, wet: 1 },
  terracotta: { tex: 'hex', a: '#b9633c', b: '#7f3b20', j: '#8c7b66', vary: .4, stain: .3, wet: 1 }, zellige: { tex: 'star', a: '#ffffff', b: '#b8b0a4', j: '#d8cfbf', pal: ['#e9e2d2', '#e9e2d2', '#1f5f7d', '#d9a032', '#1f6b52', '#183f63'], palB: .45, stain: .12, wet: 1 }, tileGlaze: { tex: 'tile', a: '#3b8b86', b: '#1f5c5d', j: '#cfc6b4', vary: .35, stain: .1, wet: 1 },
  // roofs
  slate: { tex: 'slate', a: '#6b7078', b: '#363a41', j: '#14161a', vary: .5, stain: .3, moss: .25 }, shingle: { tex: 'shingle', a: '#8c7a66', b: '#4a3c30', j: '#1a130e', vary: .6, stain: .4, moss: .2 }, clayRoof: { tex: 'plain', a: '#b8603a', b: '#7d3a22', j: '#000000', vary: 0, stain: .5, rough: 1.15, moss: .22 }, darkRoof: { tex: 'plain', a: '#4b5158', b: '#2a2e34', stain: .35, rough: .75, moss: .12 }, thatch: { tex: 'thatch', a: '#b49a67', b: '#66502d', j: '#352713', stain: .4, moss: .2 },
  // ground
  rock: { tex: 'rock', a: '#8d877d', b: '#4b4742', j: '#2b2825', tri: true, stain: .4, moss: .4 }, rockWarm: { tex: 'rock', a: '#b99873', b: '#74563a', j: '#4a3524', tri: true, stain: .4 }, rockDark: { tex: 'rock', a: '#5d5b5a', b: '#2b2a2b', j: '#171617', tri: true, stain: .4, moss: .15 }, earth: { tex: 'earth', a: '#806248', b: '#4b3624', tri: true, wet: 1, stain: .5, moss: .1 }, gravel: { tex: 'gravel', a: '#b9ab94', b: '#7d705c', j: '#5b4e3c', tri: true, wet: 1, vary: .4, stain: .4 }, sand: { tex: 'sand', a: '#dcc297', b: '#b19566', tri: true, stain: .25 }, turf: { tex: 'turf', a: '#6f8a3c', b: '#34491d', j: '#6d6236', tri: true, stain: .5 }, snow: { tex: 'snow', a: '#f3f6fb', b: '#dbe4f0', tri: true, stain: .06, rough: 1, sss: .35 },
  // metal
  iron: { tex: 'metal', a: '#3a3a3c', b: '#1c1c1e', j: '#4a2f20', metal: .75, rough: 1.25, stain: .2 }, brass: { tex: 'metal', a: '#d9a650', b: '#8f6327', j: '#4e3a1b', metal: 1, stain: .2, jk: .5 }, copper: { tex: 'metal', a: '#6fae98', b: '#3b7a69', j: '#8a5334', metal: .35, rough: 1.5, stain: .3 }, steel: { tex: 'metal', a: '#b8bcc2', b: '#7c8087', j: '#5d4a3b', metal: 1, stain: .2 }, tin: { tex: 'metal', a: '#8f979d', b: '#5e666c', j: '#7b4a2c', metal: .8, rough: 1.3, stain: .4 },
  // soft things
  cloth: { tex: 'fabric', a: '#efe6d6', b: '#cdbfa8', stain: .1, two: true, trans: .55 }, clothRed: { tex: 'fabric', a: '#b8402f', b: '#7d2318', stain: .15, two: true, trans: .5 }, clothBlue: { tex: 'fabric', a: '#3f6391', b: '#24405f', stain: .15, two: true, trans: .5 }, clothDark: { tex: 'fabric', a: '#3a3f4b', b: '#1f232c', stain: .15, two: true }, clothOchre: { tex: 'fabric', a: '#d29a3c', b: '#956520', stain: .15, two: true, trans: .5 }, wool: { tex: 'fabric', a: '#8a5a40', b: '#573523', size: 1.6, bump: 2, stain: .15, two: true }, rope: { tex: 'fabric', a: '#bfa57a', b: '#7a6340', size: .3, bump: 2 }, paper: { tex: 'paper', a: '#f3e7cd', b: '#dcc9a2', stain: .1, two: true, trans: .8 },
  skin: { tex: 'plain', a: '#c98f6b', b: '#a56e4d', stain: 0, rough: .85, sss: .3 }, hair: { tex: 'wood', a: '#3a2a20', b: '#1b120d', stain: 0, size: .3 }, fur: { tex: 'fabric', a: '#d9a468', b: '#a56e3c', size: .5, bump: 1.6, rough: 1.1 }, feather: { tex: 'plain', a: '#f0eee9', b: '#b9b6b0', two: true, rough: 1.1 }, clay: { tex: 'plaster', a: '#b86d47', b: '#87482c', j: '#63341f', size: .5, stain: .3 }, orange: { tex: 'plain', a: '#f08c22', b: '#c9620f', rough: .9 }, lemon: { tex: 'plain', a: '#f0cf3a', b: '#c79a1c', rough: .9 }, apple: { tex: 'plain', a: '#c7362b', b: '#8c1f1a', rough: .6 }, ceramic: { tex: 'plain', a: '#e9e6dd', b: '#cfcabd', rough: .3, stain: .06 }, plain: { tex: 'plain', a: '#c9c3b8', b: '#a29c90' },
  // leaves: leaf is the picture on the card
  leafGreen: { leaf: 'broad', a: '#8fb04a', b: '#2f4a1c' }, leafDeep: { leaf: 'small', a: '#6b8f3c', b: '#1f3716' }, leafOlive: { leaf: 'slim', a: '#a3ad82', b: '#4b5a3a' }, leafCitrus: { leaf: 'broad', a: '#6c9a35', b: '#1d3b14' }, leafGold: { leaf: 'round', a: '#e8b23c', b: '#a8621c' }, leafRed: { leaf: 'broad', a: '#d5582c', b: '#7d2413' }, needles: { leaf: 'needle', a: '#5f8052', b: '#1b3325', trans: .25 }, blossom: { leaf: 'blossom', a: '#fbdfe6', b: '#c98a9c' }, fern: { leaf: 'fern', a: '#84ab47', b: '#2f4d1f' }, ivy: { leaf: 'ivy', a: '#6d9140', b: '#1d3617' }, frond: { leaf: 'frond', a: '#8aa650', b: '#33501f' }, bougainvillea: { leaf: 'round', a: '#d84a8e', b: '#8d1f58' },
  grass: { a: '#9db254', b: '#2c451a', blade: true, trans: .6 }, dryGrass: { a: '#d9bd76', b: '#6b5a30', blade: true, trans: .6 }, petal: { a: '#ffffff', b: '#cfc8c8', plainLeaf: true, two: true, trans: .5 }, stem: { a: '#7d9a48', b: '#3c5524', plainLeaf: true, two: true },
  // light
  glow: { glow: 9, a: '#ffb765', b: '#ff9a3c' }, glowSoft: { glow: 2.6, a: '#ffc98a', b: '#ffa658' }, glowPaper: { glow: 1.9, a: '#ffc27a', b: '#ff9c48', tex: 'paper' }, glowCool: { glow: 5, a: '#dfeaff', b: '#bcd2ff' }, window: { glow: .8, a: '#ffc684', b: '#7a4a24', window: true }, windowDark: { glow: 0, a: '#4a5560', b: '#1c2228', window: true },
};
/** define('wallLemon', { from: 'plasterWhite', a: '#f0dc8c' }). Everything not named is taken from the material in "from" */
export function define(name, o) { LIB[name] = { ...(o.from ? LIB[o.from] ?? {} : {}), ...o }; delete made[name]; delete depths[name]; return name; }
export const isGrain = n => { const q = LIB[n]; return !!q && ['wood', 'boards', 'bark', 'shingle', 'thatch'].includes(q.tex); };
export const known = n => !!LIB[n]; export const about = n => LIB[n];

const VERT_PARS = /* glsl */`
attribute float aX; varying vec3 vW; varying vec3 vNw; varying vec2 vUvM; varying float vX; varying vec3 vTi; uniform float uT; uniform vec3 uWind;
#ifdef WIND
vec3 windAt(vec3 p, float k){ float s = uWind.z; vec2 d = uWind.xy; float ph = dot(p.xz, d) * .35 - uT * 1.5; float gust = .55 + .45 * sin(ph + 1.3 * sin(p.x * .13 + p.z * .17)); float fl = sin(uT * 3.1 + dot(p, vec3(1.7, 2.3, 1.3))) * .30 + sin(uT * 5.3 + dot(p, vec3(4.1, 1.3, 3.7))) * .14; float a = k * s * (gust * .85 + fl * (.35 + gust * .4)); return vec3(d.x * a, -abs(a) * .22 * k, d.y * a) + k * s * fl * .22 * vec3(-d.y, .5, d.x); }
#endif`;
const VERT_POS = /* glsl */`
vec4 wP = vec4(transformed, 1.);
#ifdef USE_INSTANCING
 wP = instanceMatrix * wP;
#endif
wP = modelMatrix * wP;
#ifdef WIND
 wP.xyz += windAt(wP.xyz, aX);
#endif
vW = wP.xyz; vUvM = uv; vX = aX;
vec4 mvPosition = viewMatrix * wP; gl_Position = projectionMatrix * mvPosition;`;
const GI_PARS = /* glsl */`
uniform highp sampler3D tGI; uniform vec3 uGIo, uGIs, uGIn, uGIk;
vec4 giTap(vec3 q, float v){ float sl = uGIn.z + 2.; return texture(tGI, vec3(q.xy, (q.z * uGIn.z + 1. + v * sl) / (6. * sl))); }
float giOne(vec4 s, vec3 n){ float r = max(s.w, 1e-5), l = length(s.xyz); if (l < 1e-6) return r; float x = min(l / r, .98), q = .5 * (1. + dot(s.xyz / l, n)), p = 1. + 2. * x, a = (1. - x) / (1. + x); return r * (a + (1. - a) * (p + 1.) * pow(max(q, 0.), p)); }
// light that arrives from all around at this place: E for the surface direction n, S for the mirror direction r
void giAt(vec3 p, vec3 n, vec3 r, out vec3 skyE, out vec3 lampE, out vec3 skyS, out vec3 lampS){ vec3 cell = 1. / (uGIs * max(uGIn - 1., 1.)); vec3 q = clamp((p + n * cell * .42 - uGIo) * uGIs, 0., 1.); q = (q * (uGIn - 1.) + .5) / uGIn;
  vec4 a = giTap(q, 0.), b = giTap(q, 1.), c = giTap(q, 2.), d = giTap(q, 3.), e = giTap(q, 4.), f = giTap(q, 5.);
  skyE = vec3(giOne(a, n), giOne(b, n), giOne(c, n)); lampE = vec3(giOne(d, n), giOne(e, n), giOne(f, n)); skyS = vec3(giOne(a, r), giOne(b, r), giOne(c, r)); lampS = vec3(giOne(d, r), giOne(e, r), giOne(f, r)); }`;
export const GI_GLSL = GI_PARS;
const FRAG_PARS = /* glsl */`
varying vec3 vW; varying vec3 vNw; varying vec2 vUvM; varying float vX; varying vec3 vTi; uniform float uT, uClay, uEmit, uWet, uSnow; uniform int uShow; uniform float uOn[16]; uniform sampler2D tN, tMir; uniform mat4 uMirM; uniform vec4 uMirK;
uniform vec4 uRev; uniform sampler2D tA, tB; uniform vec2 uSize; uniform vec3 uA, uB, uJ; uniform vec4 uP, uQ, uS; // uP: vary, stain, bump, rough  uQ: dirt, moss, wet, joint  uS: metal, trans, glow, sss
#ifdef PAL
uniform vec3 uPal[6];
#endif
#ifdef TWO
uniform sampler2D tA2, tB2; uniform vec2 uSize2; uniform vec3 uA2, uB2, uJ2;
#endif
${GI_PARS}
vec3 nWorld; float sRough, sMetal, sMir; vec3 sEmit;
float lumi(vec3 c){ return dot(c, vec3(.27, .67, .06)); }
void frame(vec2 u, vec3 n, out vec3 T, out vec3 B){ vec3 p1 = dFdx(vW), p2 = dFdy(vW); vec2 u1 = dFdx(u), u2 = dFdy(u); vec3 a = cross(p2, n), b = cross(n, p1); T = a * u1.x + b * u2.x; B = a * u1.y + b * u2.y; float k = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-20)); T *= k; B *= k; }
#ifdef WINDOW
float bx(vec2 p, vec2 c, vec2 h){ vec2 d = abs(p - c) - h; return max(d.x, d.y); }
// a small room behind the glass, worked out per point: looks deep when the camera moves, costs no geometry
vec3 room(vec2 u, vec2 wh, float sd, vec3 dir){ float isDoor = step(1., sd); vec3 lo = vec3(-.55 - .6 * isDoor, mix(-.95, 0., isDoor), 0.), hi = vec3(wh.x + .55 + .6 * isDoor, wh.y + .55, 2.3 + isDoor); vec3 o = vec3(u, 0.); dir.z = max(dir.z, .02); vec3 t3 = (mix(lo, hi, step(0., dir)) - o) / dir; float t = min(t3.x, min(t3.y, t3.z)); vec3 p = o + dir * t; float h = fract(sd * 7.31), g = fract(sd * 3.77);
  vec3 lamp = vec3(mix(lo.x, hi.x, .3 + .4 * h), wh.y * .72, 1.35); float dl = length(p - lamp); vec3 wall = mix(uB, uA, .55 + .25 * g); vec3 c = wall; float isBack = step(t3.z, min(t3.x, t3.y)); float isFloor = step(t3.y, min(t3.x, t3.z)) * step(dir.y, 0.);
  if (isBack > .5) { float sh = lo.y + .95 + .35 * h; float fr = bx(p.xy, vec2(mix(lo.x, hi.x, .25 + .5 * g), wh.y * .62), vec2(.22, .28)); c *= fr < 0. ? (fr > -.025 ? .25 : .55) : 1.; vec2 q = vec2(fract(p.x * 7. + sd), p.y); float bk = step(q.x, .82) * step(p.y, sh + .10 + .13 * fract(sin(floor(p.x * 7. + sd) * 12.9) * 437.)) * step(sh, p.y) * step(.45, h); c = mix(c, wall * vec3(.45, .28, .22), bk); c *= smoothstep(.0, .02, abs(p.y - sh)) * .7 + .3; } c *= mix(1., .45, isFloor);
  float li = .30 + .85 / (.35 + dl * dl); vec3 r = c * li * 1.55; vec3 d2 = lamp - o; float tl = dot(d2, dir) / dot(dir, dir); float off = length(o + dir * tl - lamp); r += uA * (smoothstep(.12, .07, off) * 4. + .10 / (off * off * 9. + .22)) * step(tl, t);
  // curtains just behind the glass
  vec2 cu = u + dir.xy / dir.z * .07; float side = min(cu.x, wh.x - cu.x), wd = wh.x * (.13 + .12 * g) + .03 * sin(cu.y * 5. + sd); float fold = .72 + .28 * sin(cu.x * 74. + 3. * sin(cu.y * 1.7)); r = mix(r, uA * fold * vec3(.80, .72, .62) * .75, smoothstep(.0, -.012, side - wd) * step(.25, h) * (1. - isDoor)); return r; }
#endif
void surface(inout vec4 dc){
  vec3 N = normalize(vNw); 
  #if defined(LEAF) || defined(BLADE) || defined(PLAINLEAF)
    float tone = 1., al = 1.;
    #ifdef LEAF
      vec4 lf = texture(tA, vUvM); al = lf.a; tone = lf.r;
    #endif
    #ifdef BLADE
      tone = smoothstep(-.1, 1., vUvM.y);
    #endif
    #ifdef PLAINLEAF
      tone = .55 + .45 * vUvM.y;
    #endif
    vec4 nz = texture(tN, vW.xz * .09 + vW.y * .05); vec3 c = mix(uB, uA, tone) * vTi; c *= 1. + (nz.r - .5) * .7; c = mix(c, c.grr * vec3(1.0, .82, .42), clamp((nz.g - .56) * 1.6, 0., .35) * uP.y);
    #if defined(SNOWY)
      float sn = smoothstep(.15, .75, N.y + (nz.b - .5) * 1.2) * uSnow; c = mix(c, vec3(.86, .91, .98), sn);
    #endif
    dc.rgb = c; dc.a *= al; nWorld = N; sRough = mix(.74, .56, uWet); sMetal = 0.; sEmit = vec3(0.); sMir = 0.;
  #elif defined(GLOW)
    vec3 c = mix(uB, uA, .8) * vTi; sRough = .5; sMetal = 0.; sMir = 0.; nWorld = N; float on = uOn[int(vX + .5)] * uEmit;
    #ifdef WINDOW
      vec3 T, B; frame(vUvM, N, T, B); vec3 v = normalize(vW - cameraPosition); vec3 dir = vec3(dot(v, T), dot(v, B), -dot(v, N)); vec3 r = room(vUvM, vTi.xy, vTi.z, dir); if (uBake > .5) r = mix(uB, uA, .8) * .9; dc.rgb = vec3(.02); sEmit = r * uS.z * on; sRough = .06; vec4 nz = texture(tN, vUvM * .8 + vTi.z); nWorld = normalize(N + (T * (nz.r - .5) + B * (nz.g - .5)) * .03);
    #else
      float tx = 1.;
      #ifdef TEX
        tx = .72 + .5 * texture(tA, vUvM / uSize).r;
      #endif
      dc.rgb = c * .6; float edge = .72 + .28 * abs(dot(N, normalize(cameraPosition - vW))); sEmit = c * uS.z * on * tx * edge;
    #endif
  #else
    vec4 sa, sb; vec3 nD;
    #ifdef TRI
      vec3 w = pow(abs(N), vec3(5.)); w /= w.x + w.y + w.z; vec2 ux = vW.zy / uSize, uy = vW.xz / uSize, uz = vW.xy / uSize; vec4 ax = texture(tA, ux), ay = texture(tA, uy), az = texture(tA, uz), bx = texture(tB, ux), by = texture(tB, uy), bz = texture(tB, uz); sa = ax * w.x + ay * w.y + az * w.z; sb = bx * w.x + by * w.y + bz * w.z;
      vec4 ay2 = texture(tA, vW.xz / uSize * .23 + .37); sa.r = clamp(sa.r + (ay2.r - .5) * .6, 0., 1.);
      vec2 sx = (bx.rg * 2. - 1.) * 2., sy = (by.rg * 2. - 1.) * 2., sz = (bz.rg * 2. - 1.) * 2.; vec3 g = vec3(0., sx.y, sx.x) * w.x + vec3(sy.x, 0., sy.y) * w.y + vec3(sz.x, sz.y, 0.) * w.z; nD = g * uP.z;
    #else
      vec2 u = vUvM / uSize; sa = texture(tA, u); sb = texture(tB, u); vec3 T, B; frame(vUvM, N, T, B); vec2 s = (sb.rg * 2. - 1.) * 2. * uP.z; nD = T * s.x + B * s.y;
    #endif
    vec4 n1 = texture(tN, vW.xz * .083 + vW.y * .061), n2 = texture(tN, vec2(vW.x * .81 + vW.z * .59, vW.y) * .27 + .3);
    vec3 c = mix(uB, uA, sa.r); float two = 1.;
    #ifdef PAL
      { vec2 uu = vUvM / uSize; float lod = log2(max(length(dFdx(uu)), length(dFdy(uu))) * 1024. + 1e-4); vec4 s0 = textureLod(tA, uu, min(lod, 1.)); vec3 avg = (uPal[0] + uPal[1] + uPal[2] + uPal[3] + uPal[4] + uPal[5]) / 6.; c = mix(uPal[int(clamp(s0.b, 0., .999) * 6.)], avg, smoothstep(1.8, 4.2, lod)) * mix(.72, 1.08, sa.r); }
    #endif
    #ifdef TWO
      // a second ground (path, beach, bed) grows in where aX is high; the deeper relief decides who wins at the edge
      { vec2 uu = vW.xz / uSize2; vec4 qa = texture(tA2, uu), qb = texture(tB2, uu); float k = smoothstep(.40, .60, vX + (qb.b - sb.b) * .35 + (texture(tN, vW.xz * .7).b - .5) * .55 * (1. - abs(vX * 2. - 1.))); vec3 c2 = mix(uB2, uA2, qa.r) * (1. + (qa.b - .5) * .3); c2 = mix(c2, uJ2, qa.g); two = k; c = mix(c, c2, k); sa = mix(sa, qa, k); sb = mix(sb, qb, k); vec2 s2 = (qb.rg * 2. - 1.) * 2. * uP.z; nD = mix(nD, vec3(s2.x, 0., s2.y), k); }
    #endif
    c *= vTi; c *= 1. + (sa.b - .5) * uP.x; c = mix(c, uJ, sa.g * uQ.w); c *= mix(.66, 1.08, sb.a); c *= 1. + (n1.r + n2.r - 1.) * uP.y * 1.5;
    float up = N.y, low = exp(-max(vW.y - uGround, 0.) * 2.6);
    #ifdef DIRT
      float di = clamp(low * (.55 + 1.1 * n2.g) + smoothstep(.62, .80, texture(tN, vec2((vW.x + vW.z) * .9, vW.y * .10)).g) * .22, 0., 1.) * uQ.x * step(abs(up), .7); c = mix(c, c * vec3(.42, .36, .30), di);
    #endif
    #ifdef MOSS
      float mo = smoothstep(.50, .78, n2.r * .75 + n1.g * .4 + (1. - sb.a) * .30 + max(up, 0.) * .10 + low * .12 - .12) * uQ.y * 1.6; mo = clamp(mo, 0., 1.); c = mix(c, vec3(.105, .135, .035) * (.6 + .9 * n2.b), mo);
    #endif
    sRough = clamp(sa.a * uP.w, .04, 1.); sMetal = uS.x * (1. - sa.g * uQ.w * .8);
    #ifdef MOSS
      sRough = mix(sRough, .97, mo);
    #endif
    sMir = 0.;
    float wt = uWet * mix(.45, 1., smoothstep(-.1, .6, up)); vec3 cw = c * mix(1., .52, clamp(sRough * 1.2, 0., 1.)); c = mix(c, cw, wt); sRough = mix(sRough, sRough * .45 + .05, wt);
    #ifdef WET
      float pu = smoothstep(.50, .60, n1.r * .62 + texture(tN, vW.xz * .31).r * .30 + (1. - sb.b) * .26 - .05) * smoothstep(.9, .98, up) * uWet * two; sRough = mix(sRough, .035, pu); nD *= 1. - .94 * pu; c *= mix(1., .62, pu); sMir = clamp(uWet * smoothstep(.85, .98, up), 0., 1.) * two * smoothstep(.09, .04, abs(vW.y - uMirK.z));
    #endif
    #ifdef SNOWY
      float sn = smoothstep(.42, .68, up + (n2.g - .5) * .55 + (sb.b - .5) * .35) * uSnow; c = mix(c, vec3(.86, .91, .97), sn); sRough = mix(sRough, .8, sn); nD *= 1. - .7 * sn; sMetal *= 1. - sn;
    #endif
    dc.rgb = c; nWorld = normalize(N - nD); sEmit = vec3(0.);
  #endif
  float cl = uClay; if (uRev.w >= 0.) cl = max(cl, smoothstep(uRev.w - .5, uRev.w + .5, length(vW - uRev.xyz) + (texture(tN, vW.xz * .3 + vW.y * .2).r - .5) * 1.6)); dc.rgb = max(dc.rgb, 0.); dc.rgb = mix(dc.rgb, vec3(.52), cl); sRough = mix(sRough, .92, cl); sMetal *= 1. - cl; sEmit *= 1. - cl; sMir *= 1. - cl;
}`;
const MAPS = /* glsl */`
#ifdef USE_ENVMAP
 { vec3 nW = nWorld, vv = normalize(cameraPosition - vW), rW = reflect(-vv, nW); float open = 1.; vec3 lampS = vec3(0.);
 if (uGIk.z > .5) { vec3 sE, lE, sS, lS; giAt(vW, nW, normalize(mix(rW, nW, material.roughness * material.roughness)), sE, lE, sS, lS); irradiance += (sE * uGIk.x + lE * uGIk.y) * PI; float ref = max(lumi(textureCubeUV(envMap, rW, 1.).rgb), 1e-3); open = clamp(lumi(sS) / ref * 1.05, 0., 1.); open = mix(open * open, open, material.roughness); lampS = lS * uGIk.y * smoothstep(.05, .4, material.roughness); }
 else iblIrradiance += getIBLIrradiance( geometryNormal );
 vec3 er = getIBLRadiance( geometryViewDir, geometryNormal, material.roughness ) * open * mix(1., uGIk.x, step(.5, uGIk.z)) + lampS * .8;
 #ifdef WET
 if (sMir > .01 && uMirK.x > .5) { vec4 q = uMirM * vec4(vW + vec3(nW.x, 0., nW.z) * .35 * min(length(cameraPosition - vW), 6.), 1.); vec2 mu = q.xy / q.w; float lod = 1. + 5.5 * sqrt(material.roughness); vec3 m = textureLod(tMir, mu, lod).rgb * .5 + textureLod(tMir, mu + vec2(0., .006 * lod), lod).rgb * .25 + textureLod(tMir, mu - vec2(0., .006 * lod), lod).rgb * .25; er = mix(er, m, sMir * smoothstep(.55, .22, material.roughness) * uMirK.y); }
 #endif
 radiance += er; }
#endif`;
const TRANS = /* glsl */`
#if defined(THIN) && NUM_DIR_LIGHTS > 0
 { vec3 L = directLight.direction; float back = max(dot(-geometryNormal, L), 0.) * .55 + pow(max(dot(geometryViewDir, -normalize(L + geometryNormal * .35)), 0.), 3.) * 1.1; reflectedLight.directDiffuse += directLight.color * material.diffuseColor * uS.y * back * .55; }
#endif
#if defined(THIN)
 if (uGIk.z > .5) { vec3 a, b, c2, d; giAt(vW, -nWorld, -nWorld, a, b, c2, d); reflectedLight.indirectDiffuse += (a * uGIk.x + b * uGIk.y) * material.diffuseColor * uS.y * .8; }
#endif`;
export let ground0 = { value: 0 }; export const uBake = { value: 0 };
function patch(m, q, depth) {
  const D = m.defines ??= {};
  if (q.leaf) D.LEAF = 1; if (q.blade) D.BLADE = 1; if (q.plainLeaf) D.PLAINLEAF = 1; if (q.glow !== undefined) D.GLOW = 1; if (q.window) D.WINDOW = 1; if (q.tri) D.TRI = 1; if (q.dirt) D.DIRT = 1; if (q.moss) D.MOSS = 1; if (q.wet) D.WET = 1; if (q.pal) D.PAL = 1; if (q.tex) D.TEX = 1; if (q.wind) D.WIND = 1; if (q.over) D.TWO = 1; if (q.leaf || q.blade || q.trans) D.THIN = 1; if (q.snowy !== false && q.glow === undefined) D.SNOWY = 1;
  m.onBeforeCompile = s => {
    Object.assign(s.uniforms, G, m.userData.u, { uGround: ground0, uBake });
    s.vertexShader = s.vertexShader.replace('void main() {', VERT_PARS + '\nvoid main() {').replace('#include <project_vertex>', VERT_POS).replace('#include <worldpos_vertex>', 'vec4 worldPosition = wP;');
    if (!depth) s.vertexShader = s.vertexShader.replace('#include <color_vertex>', '#include <color_vertex>\n vTi = vColor.rgb;').replace('#include <begin_vertex>', '#include <begin_vertex>\n vNw = transformNormalByInverseViewMatrix(transformedNormal, viewMatrix);');
    if (depth) { s.fragmentShader = 'varying vec2 vUvM; uniform sampler2D tA;\n' + s.fragmentShader.replace('#include <map_fragment>', q.leaf ? 'if (texture2D(tA, vUvM).a < .5) discard;' : ''); return; }
    s.fragmentShader = s.fragmentShader.replace('#include <dithering_pars_fragment>', '#include <dithering_pars_fragment>\nuniform float uGround, uBake;\n' + FRAG_PARS)
      .replace('#include <map_fragment>', 'surface(diffuseColor);').replace('#include <color_fragment>', '')
      .replace('#include <roughnessmap_fragment>', 'float roughnessFactor = sRough;').replace('#include <metalnessmap_fragment>', 'float metalnessFactor = sMetal;')
      .replace('#include <normal_fragment_maps>', `if (!gl_FrontFacing) { ${q.leaf || q.blade ? '' : 'nWorld = -nWorld;'} } normal = normalize((viewMatrix * vec4(nWorld, 0.)).xyz);`)
      .replace('#include <emissivemap_fragment>', 'totalEmissiveRadiance = sEmit;')
      .replace('#include <lights_fragment_maps>', TRANS + MAPS)
      .replace('#include <opaque_fragment>', `${q.sss ? 'outgoingLight += material.diffuseColor * irradiance * .04 * uS.w;' : ''} if (uShow == 1) outgoingLight = nWorld * .5 + .5; else if (uShow == 2) outgoingLight = diffuseColor.rgb; else if (uShow == 3) outgoingLight = vec3(sRough); if (!(dot(outgoingLight, vec3(1.)) >= 0.)) outgoingLight = vec3(0.); outgoingLight = min(outgoingLight, vec3(120.));\n#include <opaque_fragment>`);
  };
  const key = Object.keys(D).sort().join() + (depth ? 'depth' : '') + (q.leaf || q.blade ? 'n' : '') + (q.sss ? 's' : ''); m.customProgramCacheKey = () => key; return m;
}
/** an ordinary MeshStandardMaterial (from a loaded model or a sign) joins in: bounced light, grey version, passes */
export function adopt(m) {
  if (m.userData.adopted) return m; m.userData.adopted = true; m.onBeforeCompile = s => { Object.assign(s.uniforms, G, { uGround: ground0, uBake }); s.vertexShader = s.vertexShader.replace('void main() {', 'varying vec3 vW;\nvoid main() {').replace('#include <worldpos_vertex>', 'vec4 worldPosition = vec4(transformed, 1.);\n#ifdef USE_INSTANCING\n worldPosition = instanceMatrix * worldPosition;\n#endif\n worldPosition = modelMatrix * worldPosition; vW = worldPosition.xyz;');
    s.fragmentShader = s.fragmentShader.replace('#include <dithering_pars_fragment>', `#include <dithering_pars_fragment>\nvarying vec3 vW; uniform float uClay, uEmit, uWet; uniform int uShow; vec3 nWorld; float lumi(vec3 c){ return dot(c, vec3(.27, .67, .06)); }\n${GI_PARS}`).replace('#include <color_fragment>', '#include <color_fragment>\n diffuseColor.rgb = mix(diffuseColor.rgb, vec3(.52), uClay);').replace('#include <emissivemap_fragment>', '#include <emissivemap_fragment>\n totalEmissiveRadiance *= (1. - uClay) * uEmit; nWorld = transformNormalByInverseViewMatrix(normal, viewMatrix);').replace('#include <lights_fragment_maps>', MAPS.replace(/#ifdef WET[\s\S]*?#endif/, '')).replace('#include <opaque_fragment>', 'if (uShow == 1) outgoingLight = nWorld * .5 + .5; else if (uShow == 2) outgoingLight = diffuseColor.rgb;\n#include <opaque_fragment>'); }; m.customProgramCacheKey = () => 'adopted'; m.needsUpdate = true; return m;
}
const made = {}, depths = {}; let AA = true; export const setAlphaCoverage = v => { AA = v; for (const k in made) if (made[k].userData.q.leaf) { made[k].alphaToCoverage = v; made[k].needsUpdate = true; } };
const uniformsFor = q => {
  const t = q.leaf ? { a: leafTexture(q.leaf), b: null, size: [1, 1] } : q.tex ? bakeTexture(q.tex) : { a: null, b: null, size: [1, 1] }; const k = q.size ?? 1;
  const pal = (q.pal ?? []).slice(0, 6); while (q.pal && pal.length < 6) pal.push(pal[pal.length % q.pal.length]);
  const o = q.over ? LIB[q.over] : null, t2 = o ? bakeTexture(o.tex) : null;
  return { ...(o ? { tA2: { value: t2.a }, tB2: { value: t2.b }, uSize2: { value: new THREE.Vector2(...t2.size).multiplyScalar(o.size ?? 1) }, uA2: { value: col(o.a) }, uB2: { value: col(o.b) }, uJ2: { value: col(o.j ?? o.b) } } : {}), tA: { value: t.a }, tB: { value: t.b }, uSize: { value: new THREE.Vector2(t.size[0] * k, t.size[1] * k) }, uA: { value: col(q.a ?? '#bbbbbb') }, uB: { value: col(q.b ?? q.a ?? '#888888') }, uJ: { value: col(q.j ?? q.b ?? '#444444') }, uP: { value: new THREE.Vector4(q.vary ?? 0, q.stain ?? .3, q.bump ?? 1, q.rough ?? 1) }, uQ: { value: new THREE.Vector4(q.dirt ?? 0, q.moss ?? 0, q.wet ?? 0, q.jk ?? 1) }, uS: { value: new THREE.Vector4(q.metal ?? 0, q.trans ?? (q.leaf || q.blade ? .75 : 0), q.glow ?? 0, q.sss ?? 0) }, ...(q.pal ? { uPal: { value: pal.map(col) } } : {}) };
};
/** the material with this name, made on first use. wind: true gives the copy that moves in the wind */
export function mat(name, wind = false) {
  const key = name + (wind ? '~' : ''); if (made[key]) return made[key];
  if (!LIB[name] && name.includes('+')) { const [a, b] = name.split('+'); if (LIB[a] && LIB[b]) LIB[name] = { ...LIB[a], over: b, tri: true, wet: LIB[b].wet ?? LIB[a].wet }; } // 'turf+gravel': two grounds in one
  const base = LIB[name]; if (!base) throw new Error(`No material called "${name}". Make it with define('${name}', { from: ..., a: '#..', b: '#..' }). There are: ${Object.keys(LIB).join(', ')}`);
  const q = { ...base, wind }; G.tN.value ??= noiseTexture();
  const m = new THREE.MeshStandardMaterial({ vertexColors: true, side: q.leaf || q.blade || q.two ? THREE.DoubleSide : THREE.FrontSide }); m.name = key; m.userData = { q, u: uniformsFor(q) };
  if (q.leaf) { m.alphaTest = .5; m.alphaToCoverage = AA; }
  return made[key] = patch(m, q, false);
}
/** the matching material for shadows: same wind, same holes */
export function shadowMat(name, wind = false) {
  const key = name + (wind ? '~' : ''), base = LIB[name]; if (depths[key] !== undefined) return depths[key]; if (!base || (!wind && !base.leaf)) return depths[key] = null;
  const q = { ...base, wind }, m = new THREE.MeshDepthMaterial({ side: THREE.DoubleSide }); m.userData = { q, u: { tA: { value: base.leaf ? leafTexture(base.leaf) : null } } }; return depths[key] = patch(m, { leaf: q.leaf, wind }, true);
}
/** change a setting while the film runs, for example tune('roof', { a: '#ff0000' }) */
export function tune(name, o) { for (const k of [name, name + '~']) if (made[k]) { const q = { ...made[k].userData.q, ...o }, u = uniformsFor(q); for (const n in u) if (made[k].userData.u[n]) made[k].userData.u[n].value = u[n].value; } }
export const allMaterials = () => Object.values(made);
