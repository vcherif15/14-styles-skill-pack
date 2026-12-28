// A test exposure of a plain pocket torch. It shows the main moves of the engine, one per shot.
// Read it to learn the calls, then write your own film.cpp. Do not reuse the torch or these shots in a user's film.
#include "film.hpp"
using namespace ht;

// One thing = one Kit: closed forms, each with its real material and wall thickness, in centimetres. apart 0..1 pulls it open along its axis
struct Torch {
  Kit tube, head, bulb, tail, spring, cell;
  Torch() {
    tube.add(form::pipe(1.05f, .16f, 11.2f), mat::aluminium());                                               // a real hollow pipe: dark at the edges, light in the middle
    for (int i = 0; i < 7; i++) tube.add(form::torus(1.05f, .055f), mat::aluminium(), At().move(0, 2.2f + i * .55f, 0));   // grip rings
    tube.add(form::box(.7f, 1.5f, .35f, .15f), mat::rubber(), At().move(0, 8.4f, 1.12f)); tube.add(form::box(.35f, 1.0f, .06f, .02f), mat::copper(), At().move(0, 8.4f, .80f));  // switch and its contact
    head.add(form::lathe({{1.10f, 0}, {1.12f, .8f}, {1.75f, 2.0f}, {1.80f, 3.0f}, {1.62f, 3.0f}, {1.58f, 2.05f}, {.95f, .85f}, {.95f, 0}, {1.10f, 0}}), mat::aluminium());        // the profile goes up outside and down inside
    head.add(form::sheet([](float u, float v) { float a = u * TAU, r = mix(.28f, 1.52f, v); return V{r * cosf(a), 1.15f + .72f * r * r, r * sinf(a)}; }, 49, 16), mat::aluminium().thin(.02f));  // reflector: a thin open surface
    head.add(form::cylinder(1.6f, .22f, .04f), mat::glass(), At().move(0, 2.72f, 0));
    bulb.add(form::lathe({{0, 0}, {.26f, 0}, {.26f, .55f}, {.36f, .8f}, {.34f, 1.15f}, {0, 1.42f}}, 32), mat::glass().thin(.035f)); bulb.add(form::cylinder(.27f, .5f, .03f), mat::brass().thin(.03f)); bulb.add(form::tube(form::smoothPath({{-.12f, .5f, 0}, {-.14f, 1.0f, 0}, {0, 1.08f, 0}, {.14f, 1.0f, 0}, {.12f, .5f, 0}}), .02f), mat::tungsten());
    tail.add(form::lathe({{0, 0}, {1.0f, 0}, {1.12f, .12f}, {1.12f, .9f}, {.98f, .9f}, {.98f, .3f}, {0, .3f}}), mat::aluminium()); spring.add(form::spring(.42f, .05f, 5, 1.0f), mat::steel()); cell = thing::battery(.72f, 4.6f);
  }
  void put(XRay& x, const At& a, float apart = 0) const { x.put(tail, a.move(0, -.7f - 3.4f * apart, 0)); x.put(spring, a.move(0, -.4f - 2.2f * apart, 0)); x.put(cell, a.move(0, .6f, 0).move(4.2f * apart, 0, 0)); x.put(cell, a.move(0, 5.3f, 0).move(-4.2f * apart, 0, 0)); x.put(tube, a); x.put(bulb, a.move(0, 11.1f + 2.0f * apart, 0)); x.put(head, a.move(0, 10.6f + 4.4f * apart, 0)); }
};

int main(int argc, char** argv) {
  Film film("Test exposure", 1920, 1080, 24);
  static const Torch torch; static Font label(font("BarlowSemiCondensed-SemiBold.ttf")), mono(font("CourierPrime-Bold.ttf"));
  const Ink dark = hex("#0B1A52");

  // 1. A baggage scanner: parallel rays, and the picture arrives line by line
  film.shot("scan", 3, [=](Page& p, float t, float) {
    Look look = Look::scanner(); look.scan = mix(.24f, 1.04f, easeInOut(part(t, 0, 1.9f)));
    expose(p, t, [&](XRay& x, float t) { x.cam = Cam::orbit({0, 0, 0}, 60, 0, 0, 10.5f); x.cam.flat = true; torch.put(x, At().turnZ(-90).turnY(20 + 8 * t).move(0, -6.6f, 0)); }, look);
    TextStyle st; st.size = 64; p.textIn(label, "TEST EXPOSURE", 110, 160, st, part(t, .5f, .8f), dark);
  });

  // 2. Hospital film: bright means thick
  film.shot("film", 3, [=](Page& p, float t, float u) {
    p.wash({0, 0, 0}); Look look = Look::film(); look.exposure = .8f;
    expose(p, t, [&](XRay& x, float t) { x.cam = Cam::orbit({0, 0, 0}, 40, 25 * t, 12, 20); torch.put(x, At().turnZ(35).move(0, -6.6f, 0)); TextStyle st; st.size = 130; x.plate(layout(label, "R", 1690, 230, st).all(), mat::lead(), .1f); }, look);   // a lead letter lies on the film
    (void)u;
  });

  // 3. Peel: a line wipes the metal tube away, the cells and the spring stay
  film.shot("peel", 3, [=](Page& p, float t, float) {
    const float line = mix(150, 1900, easeInOut(part(t, .3f, 2.2f))); Look look; look.exposure = .9f;
    expose(p, t, [&](XRay& x, float t) { x.cam = Cam::orbit({0, 0, 0}, 40, -18, 8, 16); At a = At().turnZ(-90).turnY(10 * t).move(0, -6.6f, 0); x.put(torch.cell, a.move(0, .6f, 0)); x.put(torch.cell, a.move(0, 5.3f, 0)); x.put(torch.spring, a.move(0, -.4f, 0)); x.put(torch.bulb, a.move(0, 11.1f, 0)); x.wipe([=](float X, float) { return smooth(line - 30, line + 30, X); }); x.put(torch.tube, a); x.put(torch.head, a.move(0, 10.6f, 0)); x.put(torch.tail, a.move(0, -.7f, 0)); x.all(); }, look);
    p.line({{line, 170}, {line, 910}}, 4, hex("#F79A36"));
  });

  // 4. Taken apart, with pointers that stick to the parts
  film.shot("apart", 4, [=](Page& p, float t, float) {
    V2 cell, coil, lamp; const float open = easeInOut(part(t, .2f, 1.4f));
    expose(p, t, [&](XRay& x, float t) { x.cam = Cam::orbit({0, 0, 0}, 52, 8 * t - 10, 10, 22); At a = At().turnZ(-90).move(0, -6.6f, 0); torch.put(x, a, easeInOut(part(t, .2f, 1.4f))); cell = x.project(a({4.2f * open + .6f, 2.8f, 0})); coil = x.project(a({.4f, -.1f - 2.2f * open, 0})); lamp = x.project(a({0, 11.9f + 2 * open, 0})); });
    p.pointer(label, "zinc and steel", cell, {cell.x + 90, cell.y + 170}, 50, dark, part(t, 1.6f, .7f)); p.pointer(label, "spring", coil, {coil.x - 60, coil.y - 210}, 50, dark, part(t, 1.8f, .7f)); p.pointer(label, "tungsten", lamp, {lamp.x + 90, lamp.y - 230}, 50, dark, part(t, 2.0f, .7f));
  });

  // 5. Real bones hold it. The skeleton comes with the skill, it is never modelled by hand
  film.shot("hand", 3, [=](Page& p, float t, float) {
    expose(p, t, [&](XRay& x, float t) { x.cam = Cam::orbit({-20, 103, 28}, 74, mix(-52, -30, easeInOut(t / 3)), 8, 17); Human h; h.only = "right forearm"; h.flesh = .16f; h.right.reach = true; h.right.to = {-20, 103, 34}; h.right.along = {.15f, 1, .25f}; h.fist(h.right, .80f); h.right.curl[0] = .45f; auto pose = h.pose(); h.put(x, pose);
      At hand = At::between({-20, 103, 34}, V{-20, 103, 34} + V{.15f, 1, .25f}); torch.put(x, hand.move(0, -5.0f, 0)); });
  });

#ifdef HT_SOUND
  film.sound = [&](Mix& m) {
    m.add(sfx::hum(film.seconds()), 0); m.add(sfx::belt(2.2f), .1f); m.add(sfx::beep(), 2.05f);
    m.add(sfx::relay(), film.start("film")); m.add(sfx::whoosh(2.2f), film.start("peel") + .3f); m.add(sfx::counts(2.0f, [](float u) { return mix(8, 60, u); }), film.start("peel") + .3f);
    for (int i = 0; i < 3; i++) m.add(sfx::tick(1 + .1f * i, .5f, i), film.start("apart") + 1.65f + .2f * i); m.add(sfx::beep(.75f), film.start("hand"));
  };
#endif
  film.preview = {1.6f, 7.4f, 14.6f};
  return film.run(argc, argv);
}
