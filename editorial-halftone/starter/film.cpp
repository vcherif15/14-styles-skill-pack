// A test print with a plain pear. It shows the main moves of the engine, one per shot.
// Read it to learn the calls, then write your own film.cpp. Do not reuse the pear or these shots in a user's film.
#include "film.hpp"
using namespace ht;

// The subject is a function of time, so every frame can be drawn on its own
static Tone pear(float yaw, float lamp, Render o = {}) {
  Scene S;
  int skin = S.paint({.08f, 0, .55f, 50}), stem = S.paint({.9f});
  Paint lf; lf.ink = .15f; lf.spot = 1; int leaf = S.paint(lf);
  S.ground(0);                                                        // blank paper that only shows the shadow
  static const vector<V2> outline = parts::smoothProfile({{0, 0}, {.55f, .02f}, {.92f, .35f}, {1.0f, .75f}, {.85f, 1.15f}, {.55f, 1.5f}, {.42f, 1.85f}, {.30f, 2.1f}, {.12f, 2.18f}, {0, 2.12f}});
  static const Tube twig({{0, 2.05f, 0}, {.03f, 2.3f, 0}, {.14f, 2.62f, .02f}}, .05f, .07f);
  S.solid = [=](V p) {
    Surf s; V q = rotY(p, -yaw);
    add(s, solid::lathe(q, outline), skin); add(s, twig(q), stem);
    V l = rotX(rotZ(q - V{.52f, 2.50f, 0}, -20), -50); l.y += .25f * l.x * l.x;
    add(s, solid::ellipsoid(l, {.44f, .035f, .20f}) * .8f, leaf);
    return s;
  };
  return render(S, Cam::orbit({0, 1.25f, 0}, 9, 0, 9, 24), Light::lamp(lamp, .55f), o);
}

int main(int argc, char** argv) {
  Film film("Test print", 1920, 1080, 24);
  film.look.paper = hex("#F6F0E1"); film.look.key = hex("#15161C"); film.look.spot = hex("#E4412B");
  static Font loud(font("Anton-Regular.ttf")), label(font("BarlowSemiCondensed-SemiBold.ttf"));
  Screen fine; fine.pitch = 9;

  // 1. The picture prints itself from left to right while the lamp walks around the subject
  film.shot("print", 3, [=](Page& p, float t, float u) {
    Render o; o.x = 420; o.y = 0; o.w = 1500; o.h = 1080;            // subject on the right, empty space on the left
    Screen s = fine; s.mod = sweep::across(mix(.32f, 1, easeOut(part(t, 0, 1.4f))), 0, 420);
    p.print(pear(20 + 8 * t, mix(-75, -40, easeInOut(u)), o), s);
    TextStyle big; big.size = 250; p.textIn(loud, "TEST", 110, 560, big, part(t, .2f, .8f));
    p.textIn(loud, "PRINT", 110, 830, big, part(t, .45f, .8f), 0, Plate::Spot);
  });

  // 2. Fly into the dots until only a few are left. Letters and dots stay sharp
  film.shot("zoom", 4, [=](Page& p, float t, float u) {
    p.view(mix(960, 1010, u), mix(540, 455, u), powf(26, easeInOut(part(u, 0, .7f))));
    p.print(pear(44, -40), fine);
    p.view(); TextStyle st; st.size = 60; if (u > .35f) p.label(label, "Big dot, dark. Small dot, light.", 110, 940, st, Plate::Key, Plate::Paper, .42f, easeOut(part(u, .35f, .1f)));
  });

  // 3. Dots as things: they lie around, then jump into place and become the picture
  film.shot("gather", 3, [=](Page& p, float t, float) {
    Screen s; s.pitch = 17; s.shape = Dot::Disc; auto d = p.dots(pear(44, -40), s);
    for (auto& q : d) { float wait = .9f * q.hx / 1920 + .5f * rnd(q.id), a = easeInOut(part(t, .2f + wait, .8f)); q.x = mix(960 + (rnd(q.id, 1) - .5f) * 2300, q.hx, a); q.y = mix(1010 - 60 * rnd(q.id, 2), q.hy, a) - 420 * a * (1 - a) * (1 + rnd(q.id, 3)); }
    p.draw(d);
  }, Join::Dots, .4f);

  // 4. Flat shapes, a line that draws itself, numbers as dots
  film.shot("chart", 3, [=](Page& p, float t, float) {
    const float v[4] = {.35f, .5f, .62f, 1}; TextStyle st; st.size = 54; st.align = Align::Center; const char* n[4] = {"one", "two", "three", "four"};
    for (int i = 0; i < 4; i++) { float a = overshoot(part(t, .2f + .18f * i, .7f), 1.1f), H = 640 * v[i] * a, x = 330 + i * 330; Screen s; s.pitch = 14; bool hero = i == 3;
      if (hero) p.fill(shape::rect(x, 900 - H, 230, H), Plate::Spot); else p.fillDots(shape::rect(x, 900 - H, 230, H), [=](float, float y) { return mix(.25f, .8f, (y - 260) / 640); }, s);
      p.text(label, n[i], x + 115, 965, st); }
    p.line({{250, 902}, {1670, 902}}, 6, Plate::Key, easeOut(part(t, 0, .6f)));
  });

  // 5. A building part: a hand taps, a ring of dots answers
  film.shot("hand", 3, [=](Page& p, float t, float) {
    const float tap = 1.1f; Tone back = Tone::make([](float x, float y) { return mix(.05f, .30f, y / 1080); }); Screen b; b.pitch = 20; if (t > tap) b.mod = sweep::ripple(t - tap, 760, 400, 1100, 120, .6f); p.print(back, b);
    p.fill(shape::circle(760, 400, 120 * overshoot(part(t, tap, .3f))), Plate::Spot);
    Scene S; Paint sk; sk.ink = .08f; sk.gloss = .2f; int skin = S.paint(sk); static parts::Hand h; float down = easeInOut(part(t, .5f, .6f)) - .35f * easeOut(part(t, tap + .1f, .4f));
    h.wrist = {1.35f - .35f * down, -1.75f + .25f * down, 0}; h.dir = {-.55f, .85f, .1f}; h.palm = {-.4f, -.2f, -1}; h.pointing(); h.build(); S.solid = [](V q) { Surf s; add(s, h(q), 0); return s; }; (void)skin;
    Render o; o.line = 3; p.print(render(S, Cam::orbit({0, 0, 0}, 7.4f, 0, 0, 26), Light::lamp(-50), o), fine);
  });

#ifdef HT_SOUND
  film.sound = [&](Mix& m) {
    m.music(tune::groove(96, 6, 38, 0, 3).loop(film.seconds()), 0); m.add(sfx::roomTone(film.seconds()), 0);
    m.add(sfx::roller(1.4f), 0); m.add(sfx::thump(), .40f); m.add(sfx::thump(.7f, 1.1f, 1), .65f);
    m.add(sfx::whoosh(2.8f), film.start("zoom")); m.add(sfx::dotRain(160, 2.2f), film.start("gather") + .3f);
    for (int i = 0; i < 4; i++) m.add(sfx::stamp(.55f, 1 + .06f * i, i), film.start("chart") + .5f + .18f * i);
    m.add(sfx::pop(), film.start("hand") + 1.1f, 1.2f);
  };
#endif
  film.preview = {1.9f, 8.5f, 14.6f};
  return film.run(argc, argv);
}
