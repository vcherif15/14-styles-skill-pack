// A test page with a plain teapot. It shows the main moves of the engine, one per shot.
// Read it to learn the calls, then write your own film.cpp. Do not reuse the teapot or these shots in a user's film.
#include "film.hpp"
using namespace ht;

// 1. The subject: solid forms, a camera and a lamp give a grey photograph
static Pic teapot(float W, float lidUp = 0) {
  Scene S; int china = S.paint({.10f, 0, .7f, 60}), dark = S.paint({.85f, 0, .5f, 40});
  static const vector<V2> body = parts::smoothProfile({{0, 0}, {.52f, .01f}, {.60f, .06f}, {.92f, .45f}, {.96f, .80f}, {.72f, 1.22f}, {.46f, 1.34f}, {.44f, 1.30f}, {0, 1.28f}}), lid = parts::smoothProfile({{0, 1.33f}, {.47f, 1.34f}, {.40f, 1.44f}, {.14f, 1.54f}, {0, 1.55f}});
  static const Tube spout({{.70f, .42f, 0}, {1.10f, .60f, 0}, {1.28f, 1.02f, 0}, {1.55f, 1.26f, 0}}, .21f, .085f), handle({{-.66f, 1.12f, 0}, {-1.18f, 1.24f, 0}, {-1.38f, .78f, 0}, {-.84f, .38f, 0}}, .075f, .075f);
  S.solid = [=](V p) { Surf s; add(s, solid::lathe(p, body) * .9f, china); addMelt(s, spout(p), china, .12f); add(s, handle(p), dark); V q = p - V{0, lidUp, 0}; add(s, solid::lathe(q, lid) * .9f, china); add(s, solid::sphere(q - V{0, 1.62f, 0}, .10f), dark); return s; };
  return Pic::solid(S, Cam::orbit({.08f, .80f, 0}, 9, 0, 9, 19), Light::lamp(-55, .7f), W, W * .72f);
}

int main(int argc, char** argv) {
  look().red = hex("#C4301F"); look().dull = hex("#6F8286");                       // choose the colours first: the papers use them
  Film film("Test page", 1920, 1080, 24);
  if (argc > 1 && !strcmp(argv[1], "grid")) return film.run(argc, argv);           // quick way out for `film grid`, before all papers are made
  const string words = "This page tests paper, light and scissors. Cut the picture first. Then lay it on the table. Every piece needs a reason. Two things that do not belong together make a third thing. Look at the shadow. Let the machine turn step by step.";

  // 2. Papers and cut-outs are made once and kept: static
  static Sheet base, pot, potBody, potLid, engraved, photo, wheelS, handS, tabS, ticketS, disc, edges[4]; static Letters word;
  paper::News n; n.text = words; n.headline = "Paper Under Test"; n.columns = 5; n.seed = 3; base = cut(paper::news(2060, 1240, n, 1.3f), Cut(Edge::Torn, 0, 2));
  Pic grey = teapot(900), a = grey, b = grey, c = grey; pot = cut(a.press(5.5f), Cut(Edge::Scissors, 8, 3)); engraved = cut(b.engrave(4.6f, 20), Cut(Edge::Scissors, 8, 4));
  c.backdrop([](float, float y) { return mix(.80f, .45f, y / 648); }).gelatin(); Pic card = paper::plain(960, 710, look().white, .5f); card.paste(c, 480, 355).fold(0, 420, 960, 400); photo = cut(card, Cut(Edge::Knife, 0, 5).paper(.9f));
  Pic open = grey, top = grey; const vector<V2> line = {{300, 214}, {570, 214}, {570, 20}, {300, 20}}; open.drop(shape::poly(line)); top.keep(shape::poly(line)); potBody = cut(open.press(5.5f), Cut(Edge::Scissors, 8, 6)); potLid = cut(top.press(5.5f), Cut(Edge::Scissors, 8, 7));   // one picture, two pieces
  Pic h = bits::hand(0, 760); handS = cut(h.press(5), Cut(Edge::Scissors, 8, 8)); wheelS = bits::wheel(130, look().dull, 18, 6); tabS = bits::tab(620, 96, "PULL", look().white); disc = cut(paper::plain(760, 760, look().red), shape::circle(380, 380, 365), Cut(Edge::Scissors, 0, 9));
  ticketS = cut(paper::ticket(420, 180, "NO. 1", "GOOD FOR ONE TEST", "0001"), shape::ticket(0, 0, 420, 180), Cut(Edge::Knife, 0, 10)); word = ransom("TEST", 820, 270, 5, 2);
  for (int i = 0; i < 4; i++) edges[i] = cut(paper::clouds(380, 470, .5f, 8, i + 2), Cut((Edge)i, 0, 20 + i));

  // Shot 1. Slapped onto the page, one piece after another. t jumps 12 times per second; T.now and T.u run smoothly, for the camera
  film.shot("lay", 3.5f, [=](Table& T, float t, float) {
    T.view(960, 540, mix(1, 1.08f, easeInOut(T.u)), 8); T.put(base, 960, 540, -4); T.put(disc, 1230, 560);
    float z = move::slap(part(t, .2f, .4f)); T.put(pot, 1210, 610 - 200 * z, 6 * z).lift(200 * z).hero(); lay(T, word, 520, 240, part(t, .8f, .9f), -4);
    float p = move::poke(part(t, 1.9f, 1.3f)); T.put(handS).pin(190, 70).at(mix(2200, 1530, p), mix(1300, 600, p)).turn(-50).lift(60);
  });
  // Shot 2. The four edges, while the lamp walks around them
  film.shot("edges", 3, [=](Table& T, float, float) {
    T.view(960, 540, 1, 6); T.lamp.from = mix(-160, -60, T.u); T.lamp.high = 34; const char* name[4] = {"Knife", "Scissors", "Torn", "Ripped"}; static Sheet lab[4]; for (int i = 0; i < 4; i++) { if (!lab[i].d) lab[i] = strip(name[i], "type", 46, look().ink, look().white, Cut(Edge::Scissors, 0, 30 + i)); T.put(edges[i], 285 + 450 * i, 470, 3 - 2 * i).curl(40, 30); T.put(lab[i], 285 + 450 * i, 820, -2 + i); }
  });
  // Shot 3. A machine: pull tab, wheel in clicks, a lid on a hinge, brass fasteners
  film.shot("machine", 4, [=](Table& T, float t, float) {
    T.view(960, 540, 1.04f, 10); T.lamp.from = -140; T.put(base, 960, 540, 176); float pull = move::ratchet(part(t, .5f, 1.6f), 6), up = move::flap(part(t, 2.1f, .8f));
    T.put(tabS, 1330 + 210 * pull, 880, -3).lift(2); T.put(wheelS, 1180, 800, 200 * pull).lift(3); T.put(bits::brad(16), 1180, 800); auto& body = T.put(potBody, 700, 540, 0, 1.25f).lift(3).hero(); T.put(potLid).on(body).pin(326, 212).at(326, 212).turn(-58 * up); T.put(bits::brad(13)).on(body).at(326, 212).lift(4);
    if (up > .1f) T.put(ticketS, 900, mix(330, 190, up), 9, 1.2f).lift(6);
  }, Join::Rip);
  // Shot 4. One subject, three ways to print it. Sharp in the middle, soft around it
  film.shot("prints", 3, [=](Table& T, float t, float) {
    T.view(mix(900, 1040, T.u), 560, 1.15f, 24, mix(-6, 6, T.u)); T.focus(960, 600, 0, .9f); T.put(photo, 560, 450, -7, .66f).curl(200, 50); T.put(engraved, 1000, 660, 2, .85f).lift(4); T.put(pot, 1430, 440, 8, .70f).lift(4); (void)t;
  }, Join::Flip);
  film.caption(.3f, 3.2f, "Nothing on this table belongs together."); film.caption(7.0f, 10.2f, "Pull, and something opens.");

#ifdef HT_SOUND
  film.sound = [&](Mix& m) {
    m.add(sfx::roomTone(film.seconds()), 0); m.music(tune::machine(112, 8).loop(film.seconds()), 0); m.add(sfx::slap(), .38f, 1.1f); for (int i = 0; i < 4; i++) m.add(sfx::slap(.5f, 1.1f, i), .92f + .19f * i, .8f); m.add(sfx::whoosh(.5f), 1.9f, .7f);
    const float f = film.start("machine"); m.add(sfx::tear(), f); m.add(sfx::ratchet(6, 1.6f), f + .5f); m.add(sfx::creak(.5f), f + 2.1f); m.add(sfx::pageTurn(), film.start("prints"));
  };
#endif
  film.preview = {2.8f, 9.3f, 12.5f};
  return film.run(argc, argv);
}
