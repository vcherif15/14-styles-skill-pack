// A test film with a plain tumbler and a plain pane. It shows the main calls of this style, one idea per shot.
// Read it to learn the calls, then write your own film.cpp. Do not reuse these shots in a user's film.
#include "style.hpp"
using namespace ht;

static void table(Frame& f) { Mat m = mat::plain({.03f, .035f, .04f}, .12f); m.coat = 1; m.coatRough = .05f; f.add(make::floor(4, 4), m); }   // dark and shiny: glass stands on its own reflection

int main(int argc, char** argv) {
  Film film("Glass test", 1920, 1080, 24);
  lg::prepare(film, {{"tumbler", 1.0f, 2.6f}});                                    // the look, the checks, and when the crack and the reaction happen in a shot
  static Font title(font("DMSerifDisplay-Regular.ttf")); film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf");

  // 1. A tumbler of water is hit from the left. Real speed, then 60 times slower
  film.shot("tumbler", 4, [=](Frame& f, float t, float u) {
    static lg::Vessel glass = [] { lg::Vessel v(lg::Kind::Tumbler); v.crack(.062f, -90, 34); return v; }();   // whole and in pieces, worked out once
    static const lg::Slow slow{1.0f, .016f}; const float e = slow(t);              // e: seconds of the event, 0 = the hit
    table(f); lg::Flight fl; fl.push = {1, .05f, 0}; fl.speed = 1.5f; fl.floor = 0;
    lg::playVessel(f, glass, fl, {}, e, lg::clearGlass(), .012f);                  // pieces lower than .012 m stay where they are
    if (e <= 0) { static const Mesh w = lg::filling(glass.pro, .060f); f.add(w, lg::water()); }
    else { f.add(f.each("water", [=] { return lg::bodyOfWater(glass.pro, .060f, e, {1, .1f, 0}); }), lg::water()); lg::spray(f, {.02f, .055f, 0}, {1, .4f, 0}, e, 40, lg::water(), 1.8f, .0018f, .8f, 1, 0); }
    static const Mesh ball = make::sphere(.007f); f.add(ball, mat::steel(.08f), at(glass.hit + V{-.007f, 0, 0} + V{e < 0 ? 6 * e : 2.2f * e, 0, 0}));   // what hits it
    lg::darkField(f, {0, .05f, 0}, .20f, .5f);
    f.cam = Cam::look({mix(.05f, .09f, u), .085f, mix(.36f, .30f, easeInOut(u))}, {.004f, .048f, 0}, 75, 5.6f); f.cam.focusOn({0, .05f, .03f}); f.subject({0, .05f, .03f}, "tumbler");
  });

  // 2. A flat pane: cracks run from the hit, then the pieces let go
  film.shot("pane", 3, [=](Frame& f, float t, float u) {
    static const lg::Pane pane = [] { lg::Pane p; p.w = .7f; p.h = .5f; p.hit = {.05f, .28f}; return p.build(); }();
    lg::Slow slow; slow.hit = .6f; slow.rate = .0004f; slow.release = 1.8f; slow.releaseRamp = .4f; slow.after = .03f; const float e = slow(t);   // first the crack (very slow), then the pieces (faster)
    lg::Flight fl; fl.hit = {pane.hit.x, pane.hit.y, 0}; fl.push = {.1f, .05f, 1}; lg::playPane(f, pane, fl, {}, e, lg::windowGlass());
    static const Mesh ball = make::sphere(.075f); f.add(ball, mat::brass(.3f), at(-.10f, .20f, -.30f));            // something behind it: a whole pane alone cannot be seen
    lg::darkField(f, {0, .25f, 0}, .45f, .6f); f.spot({-.8f, .9f, .5f}, {-.10f, .20f, -.30f}, 20, 2.4f, kelvin(3400), .02f); f.cam = Cam::look({mix(.20f, .30f, u), .30f, .85f}, {.02f, .26f, 0}, 50, 5.6f); f.subject({.05f, .28f, 0}, "hit");
  });

  // 3. The painted finish: the same light, put down again with a brush
  film.shot("painted", 3, [=](Frame& f, float t, float u) {
    static const lg::Vessel vase(lg::Kind::Vase), jar(lg::Kind::Jar); table(f); f.add(vase.whole, lg::coloured({.30f, .55f, .85f}, .012f), at(.0f, 0, 0)); f.add(jar.whole, lg::clearGlass(), at(.12f, 0, .03f));
    lg::brightField(f, {0, .1f, 0}, .35f, .5f, kelvin(4600)); f.cam = Cam::orbit({0, .09f, 0}, .62f, mix(-8, 8, u), 8, 60, 8); f.paint = Brush::oil();
    TextStyle st; st.size = 100; f.textIn(title, "Light first", 130, 200, st, part(t, .4f, 1.2f), {.05f, .05f, .06f});
  }, Join::Dissolve, .6f);

  film.caption(.4f, 3.8f, "The glass moves first. Everything else comes after.");
#ifdef HT_SOUND
  film.sound = [&](Mix& m) { m.add(sfx::roomTone(film.seconds()), 0); m.music(tune::pad(film.seconds(), 40, 0), 0); m.add(sfx::tick(1.8f, .9f), 1.0f); m.add(sfx::subDrop(1.6f), 1.02f, .7f); m.add(sfx::tick(2.2f, .9f, 3), film.start("pane") + .6f); };
#endif
  film.preview = {1.9f, 5.6f, 8.6f};
  return film.run(argc, argv);
}
