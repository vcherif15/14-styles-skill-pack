// A test print with a plain mug. It shows the main moves of the engine, one per shot.
// Read it to learn the calls, then write your own film.cpp. Do not reuse the mug or these shots in a user's film.
#include "film.hpp"
using namespace ht;
enum { PINK, TEAL, YELLOW };                                          // names for the drums, in the order of film.look.drums

// The subject is a function of time, so every drawing can be made on its own
static Tone mug(float yaw, float lamp, Render o = {}) {
  Scene S;
  Paint clay(ink(PINK, .82f), ink(PINK) + ink(TEAL, .88f), .85f); clay.shine = 60; int glaze = S.paint(clay);   // light: pink. shadow: pink and teal meet, that is the third colour
  int inside = S.paint(Paint(ink(YELLOW, .9f), ink(YELLOW) + ink(TEAL, .75f)));
  S.ground(0, ink(TEAL, .75f));                                       // the floor is blank paper, only the shadow prints, in teal
  static const vector<V2> outline = parts::smoothProfile({{0, 0}, {.80f, .0f}, {.92f, .10f}, {.95f, .9f}, {.98f, 1.75f}, {1.0f, 1.95f}, {.93f, 1.99f}, {.86f, 1.9f}, {.84f, 1.0f}, {.80f, .22f}, {0, .16f}});
  static const Tube handle({{.90f, 1.55f, 0}, {1.35f, 1.62f, 0}, {1.62f, 1.25f, 0}, {1.55f, .78f, 0}, {1.22f, .48f, 0}, {.90f, .42f, 0}}, .13f, .11f);
  S.solid = [=](V p) { Surf s; V q = rotY(p, -yaw); float body = solid::lathe(q, outline), r = hypotf(q.x, q.z); add(s, body * .9f, r < .90f && q.y > .15f ? inside : glaze); addMelt(s, r < .88f ? 1e9f : handle(q), glaze, .10f); return s; };
  return render(S, Cam::orbit({.18f, .95f, 0}, 9, 0, 24, 22), Light::lamp(lamp, .62f), o);
}

int main(int argc, char** argv) {
  Film film("Test print", 1920, 1080, 24);                            // 24 pictures per second, 12 drawings (film.drawings)
  film.look.paper = hex("#F7F1E1");
  film.look.drums = {riso("Fluorescent Pink"), riso("Teal"), riso("Yellow")};
  film.look.drums[TEAL].slipX = 2.2f; film.look.drums[TEAL].slipY = -1.4f; film.look.drums[YELLOW].slipX = -1.8f; film.look.drums[YELLOW].slipY = 1.6f;
  static Font loud(font("Anton-Regular.ttf")), label(font("BarlowSemiCondensed-SemiBold.ttf"));

  // 1. Drum by drum: the same sheet goes through the machine three times
  film.shot("drums", 4, [=](Page& p, float t, float u) {
    p.pass[YELLOW] = easeInOut(part(t, .1f, .8f)); p.pass[PINK] = easeInOut(part(t, .9f, .8f)); p.pass[TEAL] = easeInOut(part(t, 1.8f, .8f));
    p.fill(shape::circle(1240, 500, 390), ink(YELLOW)); p.tone(shape::rect(0, 0, 1920, 1080), PINK, fade::line(0, 1080, .55f, 0, 620, 0));   // flat sun, soft floor
    Render o; o.x = 520; o.w = 1400; p.print(mug(-32 + 6 * u, mix(-70, -48, u), o));
    TextStyle st; st.size = 250; p.text(loud, "ONE", 110, 420, st, ink(YELLOW) + ink(PINK)); p.text(loud, "TWO", 110, 690, st, ink(PINK)); p.text(loud, "THREE", 110, 960, st, ink(TEAL));
  });

  // 2. Two flat inks meet and make a third colour
  film.shot("meet", 4, [=](Page& p, float t, float) {
    float a = overshoot(part(t, .3f, .9f), 1.1f); p.over(shape::circle(mix(560, 780, a), 500, 330), ink(PINK)); p.over(shape::circle(mix(1360, 1140, a), 500, 330), ink(TEAL));
    TextStyle st; st.size = 56; st.align = Align::Center; if (t > .6f) p.label(label, "Where two inks meet, a third appears", 960, 975, st, ink(TEAL), {}, .42f, easeOut(part(t, .6f, .4f)));
  });

  // 3. The solver: wanted colours, and what these inks can do. Right half of every pair is printed
  film.shot("solver", 3, [=](Page& p, float t, float) {
    static Separation sep(p.look); const char* want[8] = {"#E8703A", "#7A4A8C", "#8FBF4A", "#D8B08C", "#2F5C62", "#F3A6C8", "#B23A56", "#2A4BFF"}; TextStyle st; st.size = 44; st.align = Align::Center;
    for (int i = 0; i < 8; i++) { float x = 170 + (i % 4) * 420.f, y = 120 + (i / 4) * 430.f, a = easeOut(part(t, .1f * i, .5f)); float miss; Inks m = sep.solve(want[i], &miss); p.fill(shape::round(x, y, 320 * a, 300, 18), m); if (a > .9f) p.text(label, miss < .05f ? "good" : miss < .12f ? "close" : "not possible", x + 160, y + 365, st, p.dark()); }
  });

  // 4. The slip: one drum starts far off and slides into place. Coarse dots behind, grain in front
  film.shot("slip", 3, [=](Page& p, float t, float u) {
    float off = 1 - spring(part(t, .3f, 1.6f), 2.2f, 5); p.look.drums[TEAL].slipX += 60 * off; p.look.drums[TEAL].slipY -= 34 * off;
    p.screen(YELLOW) = Screen::dots(26, 30); p.tone(YELLOW, fade::round(960, 480, 200, .85f, 900, .04f)); p.screen(YELLOW) = Screen::grain();
    p.print(mug(200 + 14 * u, -50));
  });

  // 5. Into the grain. The specks stay sharp, the picture falls apart
  film.shot("grain", 3, [=](Page& p, float, float u) { p.look.boil = 0; p.view(mix(960, 1010, u), mix(540, 470, u), powf(14, easeInOut(part(u, .1f, .8f)))); p.print(mug(-20, -50)); }, Join::Drums, .75f);

#ifdef HT_SOUND
  film.sound = [&](Mix& m) {
    m.music(tune::groove(96, 7, 41, 3, 3).loop(film.seconds()), 0); m.add(sfx::roomTone(film.seconds()), 0);
    for (int i = 0; i < 3; i++) { m.add(sfx::roller(.8f, .6f, -.6f, .6f, i), .1f + .85f * i); m.add(sfx::thump(.5f, 1 + .06f * i, i), .8f + .85f * i); }
    m.add(sfx::pop(.8f), film.start("meet") + .75f, 1.2f); for (int i = 0; i < 8; i++) m.add(sfx::tick(1 + .04f * i, .5f, i), film.start("solver") + .1f * i + .2f);
    m.add(sfx::whoosh(1.2f), film.start("slip")); m.add(sfx::stamp(), film.start("slip") + .8f); m.add(sfx::whoosh(2.4f), film.start("grain") + .3f);
  };
#endif
  film.preview = {3.4f, 6.5f, 12.8f};
  return film.run(argc, argv);
}
