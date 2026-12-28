// A test film with a plain eye that belongs to no animal, a piece of skin and a hole that breathes. It shows the main calls, one idea per shot.
// Read it to learn the calls, then write your own film.cpp for your species. Do not reuse this eye or these shots in a user's film.
#include "film.hpp"
#include "style.hpp"
using namespace ht; using namespace ht::animal;

int main(int argc, char** argv) {
  Film film("Close-up test", 1920, 1080, 24);
  film.look = wetLook(); film.bounces = 2;                                            // the finish for all shots; two bounces of light are enough in the dark
  film.captionFont = font("BarlowSemiCondensed-SemiBold.ttf");

  // 1. An eye that opens. Everything about the animal is in Eye; relief and paint are the skin
  film.shot("eye", 4, [=](Frame& f, float t, float u) {
    const V c{0, .002f, .02f}; const float w = .17f;                                  // middle and width of the picture, in metres
    Eye e; e.open = easeInOut(part(t, .5f, .9f)); e.lower = .5f;                       // both lids do half of the way
    e.pupil = mix(.65f, .35f, easeOut(part(t, 1.3f, .8f))); e.iris = .85f;
    e.in = hex("#9FB3A8"); e.out = hex("#3E5A5C"); e.gaze = look(t, {0, 0}, {7, 2}, 2.6f);   // colours of the iris, and one quick look to the side
    e.relief = layered(pebbles(growing({0, 0, 0}, 46), .45f), 1, wrinkles(even(.02f)), .3f); e.depth = .0016f;   // grains that get smaller towards the eye
    Paint p; p.base = hex("#6E7270"); p.gap = hex("#2A2C2D"); p.tip = hex("#8E938F"); p.wet = .9f; p.gloss = .10f; p.lines = .7f;
    e.skin = hide(e.relief, p);
    const Xf place = at(0, 0, 0).turn(-12);
    e.cover(w); e.put(f, "eye", place);                                               // cover: as much head as the picture shows
    light::lowSide(f, c, w); light::mirrored(f, {0, 0, 0}, .1f, -20, 22, .08f, light::treeLine());   // one lamp from the side; a horizon that the wet eye mirrors
    f.cam = close(c, mix(w, w * .88f, easeInOut(u)), -10, 4); f.cam.focusOn(e.pupilAt(place));
  });

  // 2. Scales in rows, a few drops and a gnat that tells the size. This one stands still, so it is built once
  film.shot("skin", 4, [=](Frame& f, float t, float u) {
    const V c{0, 0, 0}; const float w = .14f; const Size s = Size::of(10, .045f);       // here 10 real millimetres are .045 m in the scene
    static const Relief r = scales(flatRows({1, 0, 0}, norm(V{.25f, 0, 1}), .010f, 1.1f), 0, {1.8f, 1.03f, .35f, .25f});
    static const Mesh m = meshed([](V p) { Surf q; q.m = 0; q.d = (p.y + 6 * p.x * p.x + .010f * vnoise(p * 9.f) - .0022f * r(p).h) * .6f; q.q = p; q.moved = true; return q; }, {-.13f, -.13f, -.16f}, {.13f, .02f, .11f}, 460);
    Paint p; p.base = hex("#4A5256"); p.gap = hex("#121415"); p.tip = hex("#76817F"); p.wet = 1; p.gloss = .08f; p.soft = .15f;
    f.add(m, hide(r, p), at(0, 0, 0)).name("animal");                                 // the name: `check` tests the framing
    static const Mesh water_ = drops(spots(m, 40, [](V) { return .012f; }, [](V, V n) { return n.y > .8f; }), .0012f, .0045f); f.add(water_, drop(), at(0, 0, 0));
    f.add(tiny::gnat(.25f * sinf(t * 7)), tiny::gnatMats(), at(-.026f, .0060f, .016f).turn(115 + 6 * sinf(t)).size(s.real()));
    light::lowSide(f, c, w, -84, 8); light::glint(f, c, w, 168, 40, .16f); f.look.exposure = -.9f;   // skin that lies like a floor needs the glint from behind
    f.cam = close(c, w, mix(-14, -4, easeInOut(u)), 38, 100, .3f);
    f.cam.focusOn(mix(V{.02f, 0, -.03f}, V{-.026f, .006f, .016f}, easeInOut(part(t, 1.2f, 1)))); f.subject(t < 1.7f ? V{.02f, 0, -.03f} : V{-.026f, .006f, .016f}, "gnat");   // pulls the focus from the skin to the gnat
  });

  // 3. A hole that opens and breathes over dark water. A form that changes: f.each builds it new for every picture
  film.shot("breath", 4, [=](Frame& f, float t, float u) {
    const V c{0, .030f, 0}; const float w = .24f, open = smooth(.6f, 1.2f, t) * (1 - smooth(2.6f, 3.4f, t));
    static const Relief r = wrinkles(even(.014f));
    const Mesh& m = f.each("hill", [=] { return meshed([=](V p) { float d = solid::ellipsoid(p - V{0, -.05f, -.03f}, {.15f, .085f, .10f}); d = form::nostril(d, p, {0, .031f, .012f}, {0, .8f, .6f}, {1, 0, 0}, .05f, open, .4f); Surf q; q.m = 0; q.d = (d - .0008f * r(p).h) * .7f; q.q = p; q.moved = true; return q; }, {-.17f, -.05f, -.12f}, {.17f, .06f, .09f}, 380); });
    Paint p; p.base = hex("#4B4F52"); p.gap = hex("#1D1F21"); p.tip = hex("#666C6E"); p.wet = 1; p.gloss = .12f; p.lines = .4f; f.add(m, beaded(hide(r, p), .12f, .003f), at(0, 0, 0)).name("animal");
    water(f, -.022f, {{{0, .09f}, .6f, 1}, {{0, .09f}, 1.2f, .7f}}, .5f);             // rings: place (x, z), start, strength
    light::moonFog(f, c, w); breath(f, {0, .034f, .016f}, {.1f, .8f, .5f}, .8f, .11f, 95, 1.7f); // moon from behind, so the breath glows
    f.cam = close(c, mix(w, w * .9f, u), 8, 9, 100, .5f); f.cam.focusOn({0, .034f, .03f}); f.subject({0, .034f, .03f}, "rim"); f.look.exposure = -.7f;
  }, Join::Dip, .5f);

  film.caption(4.4f, 7.4f, "Something small tells how big the rest is.");
#ifdef HT_SOUND
  film.sound = [&](Mix& m) { m.add(sfx::roomTone(film.seconds()), 0); m.music(tune::pad(film.seconds(), 36, 1), 0); m.add(sfx::lid(), .9f); m.add(sfx::buzz(2), film.start("skin") + .4f); m.add(sfx::lapping(4), film.start("breath")); m.add(sfx::breathOut(1.7f, 2), film.start("breath") + .8f); };
#endif
  film.preview = {2.2f, 7, 10};
  return film.run(argc, argv);
}
