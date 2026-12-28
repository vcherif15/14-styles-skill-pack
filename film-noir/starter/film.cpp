// A test film with plain things: a ball, a box and a jug, and one default head. It shows the main calls of this style, one idea per shot.
// Read it to learn the calls, then write your own film.cpp. Do not reuse these shots or this head in a user's film.
#include "style.hpp"
using namespace ht;

int main(int argc, char** argv) {
  Film film("Noir test", 1920, 1080, 24);
  noir::prepare(film);                                                             // black and white film with a red filter, and the checks of this style
  film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf");

  // 1. One street lamp, wet ground, haze. The camera is near the ground and leans a little
  film.shot("one lamp", 4, [=](Frame& f, float t, float u) {
    static const Mesh ball = make::sphere(.35f), box = make::box(.7f, 1.1f, .5f, .02f);
    noir::night(f, .0006f); noir::haze(f, .0012f); f.look.dark = .85f; f.look.exposure -= .4f; f.add(make::floor(80, 80), noir::wetStreet(.6f)); noir::streetLamp(f, at(1.4f, 0, -2.2f), 12);
    f.add(ball, mat::plaster(), at(.35f, .35f, -.5f)); f.add(box, mat::wood(mat::walnut()), at(-.35f, 0, -1.9f).turn(25)); noir::steam(f, {-2.2f, 0, -5}, 1.3f, .30f);   // look.dark: let the night stay dark, only the brightest places set the exposure
    noir::low(f, {-.1f, 1.0f, -1.2f}, mix(4.8f, 4.2f, easeInOut(u)), 14, 30, -4); f.cam.focusOn({.35f, .4f, -.2f}); f.subject({.35f, .4f, -.2f}, "ball");
    noir::place(f, "TEST STREET, 2:40 A.M.", t);
  });

  // 2. A face in the stripes of a blind. The stripes wander, as if a car went by
  film.shot("blinds", 4, [=](Frame& f, float t, float u) {
    Actor a(Head::Woman2); a.cut = Cut::Bob; a.head.calm().alive(t); a.head.look = mix(-32, -14, easeInOut(part(t, 1, 1.6f))); a.head.lips = .8f; a.head.liner = .5f; a.head.detail = 2;
    a.play(f, "test head", {}); const V e = a.eyes({}); noir::night(f); f.add(make::box(5, 4, .1f), mat::plaster({.2f, .2f, .2f}), at(.6f, 0, -1.2f));
    noir::blinds(f, e + V{mix(-2.9f, -2.2f, u), 1.2f, 1.9f}, e + V{0, -.02f, 0}, 24, 1, 32); noir::rim(f, e, 140, .4f); noir::portrait(f, e, 14);
  });

  // 3. The sharp place goes from a glass to a jug, smoke in between
  film.shot("rack focus", 3, [=](Frame& f, float t, float) {
    static const Mesh jug = make::lathe({{0, 0}, {.05f, 0}, {.075f, .05f}, {.07f, .13f}, {.045f, .18f}, {.055f, .22f}, {.050f, .22f}, {.040f, .18f}, {.064f, .13f}, {0, .02f}}, true);
    noir::night(f); f.add(make::floor(5, 5), mat::planks(mat::walnut())); noir::drink(f, at(-.08f, 0, .16f)); f.add(jug, mat::porcelain(), at(.12f, 0, -.35f)); noir::smoke(f, noir::ashtray(f, at(.07f, 0, .05f)), t);
    noir::key(f, {0, .08f, 0}, -100, 25, .5f, 1.3f); noir::rim(f, {0, .1f, 0}, 135, .4f, 1.4f); f.cam = Cam::look({.02f, .15f, .62f}, {.02f, .075f, -.1f}, 70, 2.8f); noir::rack(f, {-.08f, .05f, .19f}, {.12f, .12f, -.29f}, part(t, 1, 1.1f));
  });

  // 4. A title of the time
  film.shot("title", 2.5f, [=](Frame& f, float t, float) { noir::card(f, "The End of the Test", part(t, .2f, .8f)); }, Join::Dip, .5f);

  film.caption(4.4f, 7.2f, "One lamp is enough.");
#ifdef HT_SOUND
  film.sound = [&](Mix& m) { m.add(sfx::roomTone(film.seconds()), 0); m.music(tune::groove(72, 5, 38, 1), 0); m.add(sfx::typeLine(22, 1.3f), .4f, .8f); m.add(sfx::whoosh(2.4f), film.start("blinds") + .4f, .5f); m.add(sfx::subDrop(1.4f), film.start("title") + .1f, .7f); };
#endif
  film.preview = {2.6f, 6.4f, 9.5f};
  return film.run(argc, argv);
}
