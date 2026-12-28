// A test slide with one plain round cell. It shows the main moves of the engine, one per shot.
// Read it to learn the calls, then write your own film.cpp. Do not reuse this cell or these shots in a user's film.
#include "film.hpp"
using namespace ht;

// A plain cell as a function of time: a closed form with a skin, a nucleus, one watery hole, grains that jitter. dyed 0..1 lets the dyes in
static void cell(Slide& s, float t, float dyed) {
  const float r = 15; auto form = [=](V q) { float a = atan2f(q.y, q.x); return (solid::ellipsoid(q, {r, r * .92f, 9}) - .35f * sinf(3 * a + t * .8f) - .2f * sinf(5 * a - t)) * .9f; };
  s.body(form, {-17, -16, -10}, {17, 16, 10}, stuff::plasma().dyed(.050f * dyed, .010f * dyed), stuff::membrane().dyed(.05f * dyed, .10f * dyed), .5f);
  s.bead({3, 2, 0}, 5, stuff::nucleus().dyed(0, .17f * dyed)); s.bead({4, 3, 1}, 1.6f, stuff::nucleolus().dyed(0, .30f * dyed)); s.bead({-7, -4, 1}, 3, stuff::vacuole().dyed(-.05f * dyed, -.01f * dyed));
  for (int i = 0; i < 170; i++) { float a = rnd(i, 1) * TAU + .06f * t, d = sqrtf(rnd(i, 2)) * .86f; s.bead(V{r * d * cosf(a), r * .9f * d * sinf(a), (rnd(i, 3) - .5f) * 11 * sqrtf(1 - d * d)} + Slide::brown(i, t, .5f), .25f + .5f * powf(rnd(i, 4), 3), stuff::oil().dyed(.04f * dyed, .02f * dyed)); }
}

int main(int argc, char** argv) {
  Film film("Test slide", 1920, 1080, 24); film.background = hex("#FFF6DE"); film.captionBar = hex("#2B2620"); film.captionInk = hex("#FFF9EA");
  static Font label(font("BarlowSemiCondensed-SemiBold.ttf")); static Optics eye;                 // the same optics in every shot, so the light never jumps
  eye.first = dye::eosin(); eye.second = dye::methyleneBlue();

  // 1. The focus knob turns: from a soft spot to a sharp cell
  film.shot("focus", 3, [=](Page& p, float t, float) {
    const float high = mix(52, 46, easeInOut(t / 3));
    observe(p, t, [&](Slide& s, float t) { s.view = {-4 + .4f * sinf(t), .3f * sinf(t * 1.3f), high, 0, mix(-46, 0, easeInOut(part(t, 0, 1.6f)))}; cell(s, t, 1); s.debris(380); }, eye);
    scaleBar(p, label, 10, high, 96, 985, hex("#2B2620"), part(t, .9f, .8f)); slideLabel(p, label, {"Test cell", "eosin, methylene blue"}, 1340, 70);
  });

  // 2. The dye arrives: before it, only the relief shows the cell
  film.shot("dye", 3, [=](Page& p, float t, float) {
    observe(p, t, [&](Slide& s, float t) { s.view = {-4, 0, 44}; const float front = mix(-34, 40, easeInOut(part(t, .3f, 2.2f))); cell(s, t, smooth(-16, 18, front)); s.field([=](float x, float y) { float d = front - x - 5 * sinf(y * .15f + t); return Stuff{0, 0, .34f * smooth(0, 5, d) * smooth(26, 8, d)}; }, -60, -30, 60, 30, -20); s.debris(300, 2, {5, .4f, 0}); }, eye);
  });

  // 3. Hairs and whips: a rim of cilia beats in waves, a flagellum swims past
  film.shot("hairs", 3, [=](Page& p, float t, float) {
    observe(p, t, [&](Slide& s, float t) { s.view = {2, 0, 56}; cell(s, t, 1); for (int i = 0; i < 70; i++) { float a = TAU * i / 70; V n = norm(V{cosf(a) / 15, sinf(a) / 13.8f, 0}); s.cilium({15 * cosf(a), 13.8f * sinf(a), 0}, n, {-n.y, n.x, 0}, 6, t * 4 - i * .07f, stuff::hair(), .4f); }
      V at{mix(48, 16, t / 3), 17 - 3 * t, 1}; s.flagellum(at + V{2, .6f, 0}, {1, .35f, 0}, 26, 2.2f, 1.7f, 5, stuff::hair().dyed(.03f, .05f), .6f); s.body([=](V q) { return solid::ellipsoid(rotZ(q - at, -19), {3.4f, 1.9f, 1.6f}); }, at - V{4, 4, 3}, at + V{4, 4, 3}, stuff::plasma().dyed(.05f, .16f), stuff::membrane(), .3f); s.debris(260, 5); }, eye);
  });

  // 4. A flat field: cells side by side, each with a wall and a nucleus. The stage moves
  film.shot("tissue", 3, [=](Page& p, float t, float) {
    static const Tissue skin = Tissue::loose(-120, -80, 160, 80, 26, .75f, 4);
    observe(p, t, [&](Slide& s, float t) { s.view = {-20 + 14 * t, 4 * sinf(t), 90, 2}; s.field([&](float x, float y) { auto c = skin.at(x, y); if (c.id < 0) return Stuff{}; float in = smooth(1.0f, 2.2f, c.wall), wall = 1 - smooth(.5f, 1.3f, c.wall); Stuff q; q.path = .5f * wall + .30f * in * (1 - expf(-c.wall / 1.3f)); q.a = .22f * in + .05f * noise(x * .8f, y * .8f, 3); q.b = .75f * wall; return q; }, -120, -80, 160, 80);
      for (size_t i = 0; i < skin.seed.size(); i++) { V n{skin.seed[i].x + 3 * (rnd((int)i, 1) - .5f), skin.seed[i].y + 3 * (rnd((int)i, 2) - .5f), 0}; s.bead(n, 3.4f, stuff::nucleus().dyed(0, .20f)); s.bead(n + V{.8f, .6f, 0}, 1.0f, stuff::nucleolus().dyed(0, .35f)); } }, eye);
    p.fill(shape::round(70, 905, 290, 110, 14), hex("#FFF6DE"), .88f); scaleBar(p, label, 20, 90, 96, 985);   // a quiet plate under the bar, because the picture is busy here
  });

  // 5. Hard things: a crystal grows, an air bubble drifts by
  film.shot("hard", 3, [=](Page& p, float t, float) {
    Optics o = eye; o.colour = .9f; o.relief = 1.2f;
    observe(p, t, [&](Slide& s, float t) { s.view = {0, 0, 70}; for (int k = 0; k < 3; k++) { float g = (10 + 9 * easeOut(part(t, .2f * k, 2.4f))) * (1 - .22f * k); V2 m{-18 + 22.f * k, 6 - 12.f * k}; vector<V2> q; for (int i = 0; i < 6; i++) { float a = (i * 60 + 11 + 17 * k) * DEG, r = g * (i % 3 ? 1 : 1.35f); q.push_back({m.x + r * cosf(a), m.y + r * sinf(a)}); } s.plate(q, 5, 2.6f, stuff::crystal()); } s.airBubble({mix(46, 30, t / 3), 14 + 2 * sinf(t * 2), 0}, 9); s.debris(240, 7); }, o);
  });

#ifdef HT_SOUND
  film.sound = [&](Mix& m) {
    m.add(sfx::underwater(film.seconds()), 0); m.add(sfx::glass(), .1f); for (int i = 0; i < 8; i++) m.add(sfx::tick(.7f, .25f, i), .15f + i * .17f, .5f); m.add(sfx::pop(.8f), 1.6f, .6f);
    m.add(sfx::whoosh(2.0f), film.start("dye") + .4f, .7f); m.add(sfx::flutter(2.8f, 22), film.start("hairs") + .1f); m.add(sfx::glass(.8f, .5f, 2), film.start("tissue")); for (int i = 0; i < 3; i++) m.add(sfx::glass(1.3f + .2f * i, .4f, 5 + i), film.start("hard") + .2f + .5f * i, .7f);
  };
#endif
  film.preview = {2.2f, 7.4f, 13.8f};
  return film.run(argc, argv);
}
