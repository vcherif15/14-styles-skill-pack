// parts.hpp - building parts for many stories: a person you can pose, a hand, an eye, paper, a book, a gear, a lamp.
// They are raw material, not finished characters. Change the clothes, the proportions and the pose for every story.
#pragma once
#include "solid.hpp"
namespace ht {
namespace parts {

// Two bones from a to a target: gives the middle joint. pole says to which side it bends
inline V joint(V a, V& target, float l1, float l2, V pole) { V d = target - a; float D = len(d), mx = (l1 + l2) * .999f; if (D > mx) { target = a + d * (mx / D); D = mx; d = target - a; } D = std::max(D, fabsf(l1 - l2) + 1e-3f); V n = norm(d); float x = (l1 * l1 - l2 * l2 + D * D) / (2 * D), h = sqrtf(std::max(0.f, l1 * l1 - x * x)); V side = norm(pole - n * dot(pole, n)); return a + n * x + side * h; }

// ---------- a hand. fingers point along dir, palm looks along palm. curl 0 flat .. 1 fist, one value per finger (thumb first)
struct Hand {
  V wrist{0, 0, 0}, dir{0, 1, 0}, palm{0, 0, 1}; bool left = false; float size = 1; float curl[5] = {.2f, .15f, .15f, .18f, .22f}; float spread = .5f;
  void fist(float c) { for (float& x : curl) x = c; }
  void pointing() { curl[0] = .75f; curl[1] = .02f; curl[2] = .85f; curl[3] = .9f; curl[4] = .9f; }
  void pinch(float gap = .1f) { curl[0] = .42f - gap; curl[1] = .55f - gap; curl[2] = .35f; curl[3] = .28f; curl[4] = .22f; }
  void build() {
    V y = norm(dir), z = norm(palm - y * dot(palm, y)), x = cross(y, z); if (left) x = -x; X = x; Y = y; Z = z; const float s = size; seg.clear();
    const float bx[5] = {0, .36f, .12f, -.12f, -.34f}, by[5] = {0, .92f, .98f, .93f, .82f}, L[5] = {.66f, .74f, .82f, .76f, .59f}, r[5] = {.105f, .090f, .092f, .087f, .076f};
    for (int f = 1; f < 5; f++) { V p = at(bx[f], by[f], 0); float fan = (bx[f] * 34) * spread, a = 0; V d = rotAxis(Y, Z, left ? fan : -fan); V side = norm(cross(d, Z)); const float part[3] = {.46f, .31f, .23f}, bend[3] = {82, 100, 70}; for (int k = 0; k < 3; k++) { a = curl[f] * bend[k]; d = rotAxis(d, side, a); V q = p + d * (L[f] * part[k] * 1.55f * s * .62f); seg.push_back({p, q, r[f] * s * (1 - .07f * k), r[f] * s * (1 - .07f * (k + 1))}); p = q; } }
    { V p = at(.30f, .22f, .06f); V d = norm(X * mix(.80f, .25f, curl[0]) + Y * .72f + Z * mix(.12f, .85f, curl[0])); V side = norm(cross(d, X * -1 + Z * .3f)); const float part[3] = {.42f, .34f, .28f}; for (int k = 0; k < 3; k++) { V q = p + d * (L[0] * part[k] * s); seg.push_back({p, q, s * (.135f - .02f * k), s * (.120f - .018f * k)}); p = q; d = rotAxis(d, side, -curl[0] * 34 * (k + .4f)); if (dot(d, X) > .2f) d = norm(d - X * (curl[0] * .35f)); } }
    c = wrist; R = s;
  }
  V at(float a, float b, float d) const { return wrist + (X * a + Y * b + Z * d) * size; }
  float operator()(V p) const { float far = solid::rod(p, wrist - Y * (.2f * size), wrist + Y * (1.45f * size), .55f * size, .50f * size); if (far > .3f * size) return far; V q = p - wrist; q = V{dot(q, X), dot(q, Y), dot(q, Z)} * (1 / size); float d = solid::ellipsoid(q - V{.02f, .52f, 0}, {.40f, .56f, .155f}); d = solid::melt(d, solid::ellipsoid(q - V{.20f, .34f, .07f}, {.20f, .30f, .15f}), .12f); d = solid::melt(d, solid::rod(q, {0, -.25f, 0}, {0, .15f, 0}, .19f, .22f), .16f) * size; float fd = 1e9f; for (size_t i = 0; i < seg.size(); i++) { float e = solid::rod(p, seg[i].a, seg[i].b, seg[i].ra, seg[i].rb); if (i % 3 == 0) d = solid::melt(d, e, .07f * size); else fd = solid::melt(fd, e, .015f * size); } return solid::melt(d, fd, .012f * size); }
 struct Seg { V a, b; float ra, rb; }; vector<Seg> seg; V X, Y, Z, c; float R = 1;   // after build(): bones, three per finger, thumb last
  // ink of nails and of the skin folds over the joints, for Paint::vary. Gives -1 where nothing changes
  float detail(V p, V n) const { for (size_t i = 0; i < seg.size(); i++) { const Seg& s = seg[i]; V d = norm(s.b - s.a), q = p - s.b; float al = dot(q, d), r = s.rb; if (al > r * 1.2f || al < -r * 3 || len(q) > r * 3.2f) continue; V up = (i >= 12 ? norm(Z * -.55f - X * .2f + Y * .3f) : Z * -1); up = norm(up - d * dot(up, d)); V sd = cross(d, up); float f = dot(n, up), w = dot(q, sd); if (i % 3 == 2) { float e = hypotf((al + r * .25f) / (r * 1.05f), w / (r * .72f)); if (f > .15f && e < 1) return e > .84f ? .42f : .02f; } else if (f > .2f && fabsf(w) < r * .8f) { float c1 = fabsf(al - .10f * r + .12f * w * w / r), c2 = fabsf(al + .34f * r - .15f * w * w / r); if (std::min(c1, c2) < r * .055f) return .46f; } } return -1; }
};

// hair with strands and a shine band instead of a flat black cap
inline Paint hairPaint(float ink = .97f) { Paint p; p.ink = ink; p.gloss = .55f; p.shine = 14; p.vary = [ink](V q, V, Paint& o) { float a = noise(q.x * 150, q.y * 14 + q.z * 9, 7); o.ink = clamp(ink - .30f * smooth(.62f, .95f, a)); o.gloss = .25f + .6f * a; }; return p; }
enum class Hair { None, Short, Bob, Bun, Long };
enum class Hat { None, Fedora, Flat, Bowler };
enum class Top { Shirt, Coat, Dress };

// ---------- a person, 1.8 units tall, feet at y = 0, looks along +z. Say where hands and feet are, elbows and knees follow
struct Person {
  V pos{0, 0, 0}; float turn = 0;                      // place and direction (degrees around y)
  float hips = .93f, bend = 4, lean = 0, twist = 0;    // hip height (lower = sits or crouches), bend forward, lean sideways, twist the shoulders
  float nod = 0, look = 0, tilt = 0;                   // head: down/up, left/right, tilt
  V handL{-.30f, .80f, .10f}, handR{.30f, .80f, .10f}; // hand targets, in the person's own space (x right as seen from the front)
  V footL{-.11f, 0, .0f}, footR{.11f, 0, .04f};
  V elbowL{-1, -.4f, -.7f}, elbowR{1, -.4f, -.7f};     // to which side the elbows bend
  float curl = .28f; float build = 1;                  // relaxed fingers; body width (.85 thin, 1.2 strong)
  Hair hair = Hair::Short; Hat hat = Hat::None; Top top = Top::Coat; bool skirt = false;
  int skin = 0, cloth = 0, legs = 0, hairPaint = 0, hatPaint = 0, shoes = 0; // paint numbers
  void walk(float phase, float stride = .34f) { float a = phase * TAU; auto foot = [&](float q, V& f, float side) { float s = sinf(q), c = cosf(q); f = {side * .085f, std::max(0.f, -s) * .11f, c * stride}; }; foot(a, footL, -1); foot(a + PI, footR, 1); hips = .905f + .022f * fabsf(sinf(a)); float sw = cosf(a) * stride * .72f; handL = {-.27f, .84f + .05f * fabsf(sw), -sw + .06f}; handR = {.27f, .84f + .05f * fabsf(sw), sw + .06f}; twist = -7 * cosf(a); bend = 5; }
  void sit(float seat = .50f) { hips = seat + .02f; footL = {-.13f, 0, .46f}; footR = {.13f, 0, .42f}; bend = 6; handL = {-.13f, seat + .18f, .36f}; handR = {.13f, seat + .18f, .36f}; }

  void buildUp() {
    const float b = build; P = {0, hips, 0}; auto sp = [&](V q) { return P + rotZ(rotX(q, bend), -lean); }; waist = sp({0, .13f, .0f}); chest = sp({0, .315f, 0}); trap = sp({0, .492f, -.012f}); neck = sp({0, .555f, -.012f}); head = neck + rotZ(rotX({0, .155f, .025f}, bend * .5f + nod * .3f), -lean * .5f - tilt * .3f); auto sh = [&](float s) { return sp(rotY({s * .166f * b, .452f, -.008f}, twist)); }; shL = sh(-1); shR = sh(1);
    haL = handL; haR = handR; elL = joint(shL, haL, .285f, .265f, elbowL); elR = joint(shR, haR, .285f, .265f, elbowR); V aL = footL + V{0, .085f, -.02f}, aR = footR + V{0, .085f, -.02f}; hpL = P + V{-.088f * b, -.01f, 0}; hpR = P + V{.088f * b, -.01f, 0}; knL = joint(hpL, aL, .43f, .425f, {-.12f, .1f, 1}); knR = joint(hpR, aR, .43f, .425f, {.12f, .1f, 1}); anL = aL; anR = aR;
    auto hand = [&](Hand& h, V el, V ha, bool l) { h.left = !l; h.wrist = ha; h.dir = norm(ha - el); h.palm = norm(V{l ? 1.f : -1.f, 0, -.25f}); h.size = .105f * (.6f + .4f * b); for (int i = 0; i < 5; i++) h.curl[i] = curl + .05f * i; h.build(); }; hand(hL, elL, haL, true); hand(hR, elR, haR, false); }
  V toOwn(V p) const { return rotY(p - pos, -turn); }
  V toWorld(V p) const { return rotY(p, turn) + pos; }

  float headShape(V p, float* hairD, float* hatD) const {  // p relative to the head centre, in the head's own frame
    using namespace solid; float d = ellipsoid(p - V{0, .030f, -.012f}, {.076f, .088f, .097f}); d = melt(d, ellipsoid(p - V{0, -.030f, .022f}, {.057f, .078f, .070f}), .05f); d = melt(d, ellipsoid(p - V{0, -.088f, .058f}, {.026f, .020f, .024f}), .035f); V m = mirrorX(p);
    d = melt(d, ellipsoid(m - V{.036f, -.020f, .064f}, {.026f, .022f, .022f}), .03f); d = cutSoft(d, sphere(m - V{.031f, .012f, .104f}, .021f), .022f); d = melt(d, rod(m, {.010f, .034f, .083f}, {.050f, .032f, .068f}, .010f, .008f), .014f); d = melt(d, ellipsoid(m - V{.031f, .011f, .072f}, {.016f, .010f, .013f}), .004f);
    d = melt(d, rod(p, {0, .022f, .086f}, {0, -.022f, .107f}, .0075f, .0125f), .014f); d = melt(d, ellipsoid(m - V{.011f, -.026f, .094f}, {.009f, .008f, .010f}), .008f); d = melt(d, ellipsoid(p - V{0, -.050f, .086f}, {.024f, .0065f, .011f}), .006f); d = melt(d, ellipsoid(p - V{0, -.062f, .083f}, {.020f, .0075f, .011f}), .006f); d = cutSoft(d, ellipsoid(p - V{0, -.0555f, .099f}, {.026f, .0022f, .012f}), .004f);
    d = std::min(d, cutSoft(ellipsoid(rotY(m - V{.079f, .000f, -.012f}, 24), {.009f, .032f, .019f}), ellipsoid(rotY(m - V{.088f, .002f, -.008f}, 24), {.008f, .020f, .011f}), .006f));
    float h = 1e9f; if (hair != Hair::None) { float cap = ellipsoid(p - V{0, .038f, -.020f}, {.086f, .094f, .106f}); float line = p.y * .80f - (p.z - .010f) * -.62f; (void)line; float front = dot(p - V{0, .052f, .055f}, norm({0, .55f, -.83f})); float side = dot(m - V{.07f, .01f, .028f}, norm({.1f, .30f, -.95f})); cap = std::max(cap, -std::max(front, side - .004f)); cap = std::max(cap, -(p.y + (hair == Hair::Short ? .055f : .075f) + .25f * (p.z + .02f))); cap += .0045f * (noise(p.x * 95, p.y * 26 + p.z * 26, 5) - .5f); h = cap; if (hair == Hair::Bun) h = melt(h, sphere(p - V{0, .105f, -.085f}, .042f), .015f); if (hair == Hair::Bob || hair == Hair::Long) { float len1 = hair == Hair::Bob ? .085f : .20f; float w = box(p - V{0, -.5f * len1 + .02f, -.030f}, {.094f, .055f + len1 * .5f, .078f}, .05f); w = cutSoft(w, box(p - V{0, -.06f, .055f}, {.068f, .125f, .075f}, .03f), .02f); h = melt(h, w, .03f); } } *hairD = h;
    float k = 1e9f; if (hat == Hat::Fedora) { V q = rotX(p - V{0, .088f, -.008f}, -6); float brim = ellipsoid(q - V{0, .10f * q.x * q.x * 9 - .004f, 0}, {.150f, .007f, .165f}); float cr = cone(q - V{0, .048f, 0}, .090f, .068f, .046f) - .010f; cr = cutSoft(cr, ellipsoid(q - V{0, .118f, .01f}, {.018f, .034f, .085f}), .02f); k = melt(brim, cr, .012f); } else if (hat == Hat::Bowler) { V q = p - V{0, .085f, -.008f}; k = melt(std::max(ellipsoid(q, {.092f, .098f, .102f}), -q.y - .002f), ellipsoid(q - V{0, q.x * q.x * 1.2f, 0}, {.122f, .008f, .134f}), .010f); } else if (hat == Hat::Flat) { V q = rotX(p - V{0, .092f, .002f}, 8); k = ellipsoid(q, {.100f, .036f, .118f}); k = melt(k, ellipsoid(q - V{0, -.018f, .098f}, {.062f, .006f, .045f}), .010f); } *hatD = k; return d; }

  Surf operator()(V world) const {
    using namespace solid; V p = toOwn(world); Surf s; float far = std::min(std::min(rod(p, P, chest, .20f * build, .20f * build), rod(p, chest, head + V{0, .05f, 0}, .2f, .19f)), std::min(std::min(rod(p, hpL, knL, .12f, .10f), rod(p, knL, anL + V{0, -.03f, .05f}, .10f, .13f)), std::min(rod(p, hpR, knR, .12f, .10f), rod(p, knR, anR + V{0, -.03f, .05f}, .10f, .13f)))); far = std::min(far, std::min(std::min(rod(p, shL, elL, .10f, .08f), rod(p, elL, haL + (haL - elL) * .55f, .08f, .09f)), std::min(rod(p, shR, elR, .10f, .08f), rod(p, elR, haR + (haR - elR) * .55f, .08f, .09f)))); if (top == Top::Coat || top == Top::Dress || skirt) far = std::min(far, rod(p, P, {(knL.x + knR.x) * .5f, P.y - .42f, (knL.z + knR.z) * .5f}, .20f * build, .26f * build)); if (far > .10f) { s.d = far; s.m = cloth; return s; }
    const float b = build; const bool coat = top == Top::Coat, dress = top == Top::Dress || skirt;
    // legs and shoes
    float l1 = melt(rod(p, hpL, knL, .083f * b, .056f), rod(p, knL, anL, .056f, .040f), .02f), l2 = melt(rod(p, hpR, knR, .083f * b, .056f), rod(p, knR, anR, .056f, .040f), .02f); if (!dress) { l1 -= .010f; l2 -= .010f; } if (dress || coat) { float under = p.y - (P.y - (dress ? .50f : .40f) + .10f); l1 = std::max(l1, under); l2 = std::max(l2, under); } add(s, std::min(l1, l2), dress ? skin : legs);
    for (int i = 0; i < 2; i++) { V a = i ? anR : anL; V q = p - a; float sh = melt(ellipsoid(q - V{0, -.045f, .055f}, {.043f, .040f, .115f}), ellipsoid(q - V{0, -.03f, -.01f}, {.040f, .055f, .048f}), .03f); sh = std::max(sh, -(q.y + .083f)); add(s, sh, shoes); }
    // body
    float bd = melt(ellipsoid(p - P - V{0, .02f, 0}, {.150f * b, .125f, .112f * b}), ellipsoid(p - waist, {.128f * b, .15f, .098f * b}), .10f); bd = melt(bd, ellipsoid(p - chest, {.156f * b, .185f, .116f * b}), .10f); bd = melt(bd, std::min(rod(p, trap, shL, .050f, .052f * b), rod(p, trap, shR, .050f, .052f * b)), .07f); float th = coat ? .016f : .004f;
    float arm = std::min(melt(rod(p, shL, elL, .058f * b, .044f), rod(p, elL, haL, .044f, .032f), .02f), melt(rod(p, shR, elR, .058f * b, .044f), rod(p, elR, haR, .044f, .032f), .02f)); bd = melt(bd, arm, .035f) - th;
    if (dress || coat) { float hem = coat && !dress ? .40f : .50f, top1 = P.y + .06f, bot = P.y - hem; V mid = (knL + knR) * .5f; float u = clamp((top1 - p.y) / (top1 - bot)); V ax = mix(P, {mid.x, 0, mid.z}, u); float fold = 1 + .035f * u * sinf(atan2f(p.z - ax.z, p.x - ax.x) * 9); float rr = mix(.128f, dress ? .235f : .185f, u) * b * fold; float sk = (hypotf(p.x - ax.x, (p.z - ax.z) * 1.15f) - rr) * .8f; float spreadL = std::max(fabsf(knL.z - knR.z), .001f) * .35f * u; sk = (hypotf(p.x - ax.x, std::max(0.f, fabsf(p.z - ax.z) - spreadL) * 1.15f) - rr) * .8f; sk = std::max(sk, std::max(p.y - top1, bot - p.y)); bd = melt(bd, sk, .05f); }
    if (coat) { V q = p - neck; float col = std::max(cone(q - V{0, -.015f, 0}, .088f, .068f, .035f) - .006f, -cone(q - V{0, -.01f, 0}, .070f, .056f, .06f)); bd = std::min(bd, col); } add(s, bd, cloth);
    if (dot(p - haL, p - haL) < .09f) add(s, hL(p), skin); if (dot(p - haR, p - haR) < .09f) add(s, hR(p), skin); if (dot(p - haL, p - haL) >= .09f) add(s, len(p - haL) - .22f, skin); if (dot(p - haR, p - haR) >= .09f) add(s, len(p - haR) - .22f, skin);
    // neck and head
    add(s, rod(p, neck - V{0, .05f, 0}, head - V{0, .05f, .02f}, .052f, .047f), skin); V q = p - head; float hd = len(q) - .22f; if (hd > .06f) add(s, hd, skin); else { q = rotZ(rotX(rotY(q, -look), -(bend * .6f + nod)), tilt); float ha, kt; float d = headShape(q, &ha, &kt); add(s, d, skin); add(s, ha, hairPaint); add(s, kt, hatPaint); }
    return s;
  }
  V head, neck, chest, waist, trap, P, shL, shR, elL, elR, haL, haR, hpL, hpR, knL, knR, anL, anR; Hand hL, hR;  // after buildUp(): joints, in the person's own space
};

// ---------- a big eye, for close-ups. About 2 units wide, looks along +z. open 0..1, gaze moves the iris
struct Eye {
  float open = 1; V2 gaze{0, 0}; float pupil = .30f;
  enum Pupil { Round, Bar, Slit } shape = Round;  // Round: people, birds, dogs. Bar: octopus, goat, sheep. Slit: cat, snake, fox
  bool lashes = true;
  int white = 0, iris = 0, skin = 0, lash = 0;   // paint numbers. Give white a Paint::vary with irisInk()
  Surf operator()(V p) const { using namespace solid; Surf s; float ball = sphere(p, .72f); add(s, ball, white); V q = p; float up = mix(-.10f, .40f, open) - .30f * q.x * q.x, dn = mix(-.12f, -.30f, open) + .20f * q.x * q.x; float lid = shell(sphere(p, .80f), .055f); lid = std::max(lid, -p.z - .1f); float cutU = p.y - up, cutD = dn - p.y; float L = std::max(lid, -std::max(cutU, cutD)); float face = ellipsoid(p - V{0, 0, -.62f}, {1.9f, 1.5f, .95f}); face = cutSoft(face, sphere(p, .80f), .10f); face = melt(face, ellipsoid(p - V{0, .98f, .02f}, {1.55f, .30f, .36f}), .62f); add(s, melt(L, face, .10f), skin); float la = std::max(shell(sphere(p, .885f), .022f), fabsf(cutU + .012f) - .035f); la = std::max(la, .1f - p.z); if (lashes) add(s, la, lash); return s; }
  // ink on the eyeball: iris with fibres, dark rim, pupil, one clear highlight
  float irisInk(V p) const { V n = norm(p); V c = norm(V{gaze.x, gaze.y, 1}); float a = acosf(clamp(dot(n, c), -1, 1)), R1 = .52f; V t = norm(cross({0, 1, 0}, c)), b = cross(c, t); float x = dot(n, t), y = dot(n, b), an = atan2f(y, x); float fibre = .55f * noise(an * 9 + 40, a * 7, 3) + .45f * noise(an * 21 + 90, a * 4, 5); float k = .03f; if (a < R1) k = mix(.40f, .72f, fibre) + .35f * smooth(R1 * .78f, R1, a) - .25f * smooth(.2f, .9f, -y / R1); float pu = shape == Round ? a : shape == Bar ? std::max(fabsf(y) * 2.9f, hypotf(std::max(0.f, fabsf(x) - pupil * .75f), y) * 1.6f) : hypotf(x * 3.4f, y * .82f); if (pu < pupil) k = 1; if (hypotf(x + .13f, y - .15f) < .075f) k = 0; return clamp(k); }
};

// ---------- small objects
inline float sheet(V p, float w, float h, float curl = 0, float thick = .006f) { p.z -= curl * (p.x * p.x) * .6f + curl * .25f * p.x * p.y; return solid::box(p, {w / 2, h / 2, thick}, thick * .5f) * .8f; }  // one sheet of paper, stands in x, y
inline float book(V p, float w, float h, float t, float open = 0) { if (open <= 0) return std::min(std::max(solid::box(p, {w / 2, h / 2, t / 2}, .02f), -solid::box(p - V{.03f, 0, 0}, {w / 2, h / 2 + .1f, t / 2 - .03f})), solid::box(p, {w / 2 - .03f, h / 2 - .03f, t / 2 - .02f}, .005f)); V q = solid::mirrorX(p); q.z -= .16f * w * sinf(clamp(q.x / w) * PI) * .5f; return std::min(solid::box(q - V{w / 2, 0, 0}, {w / 2, h / 2, t / 4}, .01f), solid::box(p - V{0, 0, -t / 3}, {w * 1.03f, h / 2 + .03f, .015f}, .01f)) * .85f; }
inline vector<V2> gear(int teeth, float r, float depth, float hole = 0) { vector<V2> o; for (int i = 0; i < teeth; i++) for (int k = 0; k < 4; k++) { float a = (i + (k == 0 ? 0 : k == 1 ? .18f : k == 2 ? .32f : .50f)) * TAU / teeth, q = (k == 1 || k == 2) ? r : r - depth; o.push_back({q * cosf(a), q * sinf(a)}); } (void)hole; return o; }
inline vector<V2> smoothProfile(const vector<V2>& p, int per = 7) { return shape::curve(p, per); }  // rounds a lathe outline
}  // namespace parts
}  // namespace ht
