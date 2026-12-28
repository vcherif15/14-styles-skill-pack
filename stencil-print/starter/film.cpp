// A test print with a plain padlock. It shows the main moves of the engine, one per shot.
// Read it to learn the calls, then write your own film.cpp. Do not reuse the padlock or these shots in a user's film.
#include "film.hpp"
using namespace ht;
enum { RUST, DARK };                                                  // names for the inks, in printing order: light first, dark last

// The subject is a function of time. render() gives one card per ink, already cut into clean shapes
static Cards lock(float yaw, float lamp, float open = 0, Render o = {}) {
  Scene S; int body = S.paint(Paint(RUST, DARK, .5f)), steel = S.paint(Paint(PAPER, DARK, .62f)); Paint k; k.flat = true; k.lit = DARK; k.under = RUST; int hole = S.paint(k);   // rust in the light, dark in the shadow. steel: paper in the light
  S.ground(-1.15f, DARK); S.gaps = [=](V p) { V q = rotY(p, -yaw); return q.y > .78f ? 9.f : fabsf(q.y - .52f); }; S.gapWidth = 10;       // one paper gap runs around the body
  static const Tube bow({{-.56f, .6f, 0}, {-.56f, 1.35f, 0}, {-.42f, 1.78f, 0}, {0, 1.98f, 0}, {.42f, 1.78f, 0}, {.56f, 1.35f, 0}, {.56f, .95f, 0}}, .155f, .155f);
  S.solid = [=](V p) { using namespace solid; Surf s; V q = rotY(p, -yaw); add(s, box(q - V{0, -.15f, 0}, {.98f, .98f, .36f}, .20f), body); V b = q - V{0, .30f * open, 0}; add(s, bow(b), steel); add(s, rod(b, {.56f, 1.0f, 0}, {.56f, .5f, 0}, .155f, .155f), steel);
    V h = q - V{0, -.10f, .36f}; add(s, std::min(cylinder(rotX(h - V{0, .08f, 0}, 90), .16f, .02f), box(h - V{0, -.18f, 0}, {.065f, .24f, .02f})), hole); return s; };
  return render(S, Cam::orbit({.1f, .32f, 0}, 9, 0, 14, 24), Light::lamp(lamp, .8f), 2, o);
}

int main(int argc, char** argv) {
  Film film("Test print", 1920, 1080, 24);                            // 24 pictures per second, 12 drawings (film.drawings)
  film.look.paper = hex("#EFE6D2"); film.look.inks = {paint("Rust", "#CF4A27"), paint("Dark", "#1D2026")};
  static Font loud(font("SairaStencilOne-Regular.ttf")), plain(font("Anton-Regular.ttf")), label(font("AllertaStencil-Regular.ttf"));

  // 1. Card by card: rust is sprayed first, dark is rolled on top
  film.shot("cards", 4, [=](Page& p, float t, float u) {
    Render o; o.x = 560; o.w = 1360; Cards c = lock(-28 + 6 * u, -52, 0, o); c.bridgeAll({}); p.print(c, RUST, Tool::spray(part(t, .2f, 1.1f))); p.print(c, DARK, Tool::roller(easeInOut(part(t, 1.6f, .9f)), 90));
    TextStyle st; st.size = 230; p.textIn(loud, "LIGHT", 96, 470, st, part(t, .3f, .6f), RUST); p.textIn(loud, "DARK", 96, 720, st, part(t, 1.7f, .6f), DARK);
  });

  // 2. The bridges: first the pieces that would fall out, then the same letters with bridges
  film.shot("bridges", 5.5f, [=](Page& p, float t, float) {
    TextStyle st; st.size = 520; st.align = Align::Center; Text T = layout(plain, "B 8 O", 960, 600, st); if (t < 2.7f) p.print(Stencil(T.all()), DARK, Tool::clean()); else { Bridges b; b.width = mix(2.f, 24.f, overshoot(part(t, 2.7f, .4f))); p.print(bridge(T.all(), b), DARK, Tool::roller()); }
    st.size = 58; p.label(label, t < 2.7f ? "Without bridges the middle falls out" : "Bridges hold the middle", 960, 850, st, RUST);
  });

  // 3. What is left out draws the picture: only the ground is printed
  film.shot("left out", 3, [=](Page& p, float t, float u) {
    static const Cards c = lock(-24, -50); Shape area = shape::round(300, 70, 1320, 860, 26); Bridges b; b.comb = 210; b.width = 11; p.print(leftOut(area, c.body, b), RUST, Tool::roller(easeInOut(part(t, .1f, 1.0f)))); if (t > 1.5f) p.print(c[DARK], DARK, Tool::spray(part(t, 1.5f, .8f))); (void)u;
  }, Join::Lift, .7f);

  // 4. The card itself: it lies on the page, the ink goes through, the card lifts off
  film.shot("the card", 3.5f, [=](Page& p, float t, float) {
    static const Stencil s = bridge(lock(-24, -50)[DARK].open); float off = easeIn(part(t, 1.9f, .9f)); p.print(s, DARK, Tool::spray(part(t, .4f, 1.1f), 1.4f)); if (off < 1) p.card(s, 1500 * off, -420 * off, 16 * off, 6 + 60 * off);
  });

#ifdef HT_SOUND
  film.sound = [&](Mix& m) {
    m.music(tune::groove(100, 6, 38, 1, 4).loop(film.seconds()), 0); m.add(sfx::roomTone(film.seconds()), 0);
    m.add(sfx::whoosh(1.1f), .2f); m.add(sfx::roller(.9f), 1.6f); m.add(sfx::stamp(), .5f); m.add(sfx::stamp(.6f, .9f, 2), 1.9f);
    m.add(sfx::pop(.7f), film.start("bridges") + 2.75f, 1.2f); m.add(sfx::paper(), film.start("left out")); m.add(sfx::roller(1, .6f, -.6f, .6f, 2), film.start("left out") + .15f); m.add(sfx::whoosh(.8f, 1, .5f, 3), film.start("left out") + 1.5f);
    m.add(sfx::whoosh(1.1f, 1, .6f, 5), film.start("the card") + .4f); m.add(sfx::pageTurn(), film.start("the card") + 1.9f);
  };
#endif
  film.preview = {3.5f, 8, 12.2f};
  return film.run(argc, argv);
}
