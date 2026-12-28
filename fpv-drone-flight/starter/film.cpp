// A test flight around plain posts, through a gate and a ring. It shows the main calls of this style, nothing more.
// Read it to learn the calls, then write your own film.cpp. Do not reuse these forms or this line in a user's film.
//   film map map.png          the way from above        film check               collisions, near misses, empty stretches
//   film render grey.mp4 --grey   the grey flight       film still 5 a.png --draft
#include "style.hpp"
using namespace ht;

// The flight: points in metres (x right, y up, -z forward) and the speed at each of them. Static, because the world is built around it
static const Flight fl = Flight()
  .to({0, .5f, 0}, 5).to({-1.5f, .6f, -9}, 7).to({1.6f, .8f, -20}, 9)                      // starts low, swings around the posts
  .through({0, 1.5f, -33}, {0, 0, -1}, 8, 2.2f, "gate")                                     // straight through the middle of an opening
  .to({3, 1.7f, -46}, 12).through({5.2f, 2.4f, -59}, {.12f, .06f, -1}, 10, 2, "ring")
  .to({6, 6.5f, -78}, 9).to({4, 9, -91}, 3)                                                 // climbs, slows down
  .gaze({-6, 3, -118}, 9.5f, 99);                                                           // and looks at the ending

static void world_(Frame& f) {
  static const auto high = world::groundUnder(fl, .5f, .5f, .02f, 1, 0, 64, 9); static const Mesh land = world::terrainAround(fl, high, 60, .6f);   // ground that keeps its distance to the flight, until metre 64
  static const Mesh post = make::cylinder(.16f, 3.2f, .02f, 32), gateWall = gate::arch(2.6f, 2.8f, {9, 5}), ring = gate::ring(1.5f, .13f), ball = make::sphere(5, 96);
  f.add(land, mat::concrete({.22f, .215f, .20f}).wet(.8f, .5f));
  static const Crowd posts = [] { Crowd c; const int k = c.kind({&post}, {mat::painted(hex("#B4632A"), .4f)}); for (int i = 0; i < 90; i++) { const V p{(rnd(i, 1) - .5f) * 26, 0, -2 - 82 * rnd(i, 2)}; if (fl.near(p, true) < .75f) continue; c.add(k, at(p.x, high(p.x, p.z) - .1f, p.z)); } return c; }();
  posts.show(f);                                                                            // far away and behind the camera: left out
  f.add(gateWall, mossy(masonry(), .4f), gate::on(fl, "gate")); f.add(ring, mat::steel(.3f), gate::on(fl, "ring"));
  f.add(ball, mat::copper(), at(-6, 3, -118));                                              // the ending: one large, simple form
}

int main(int argc, char** argv) {
  Film film("Test flight", 1920, 1080, 24);
  film.flight("flight", fl, [](Frame& f, float, float) {                                    // one flight = one shot. The camera is already set when this runs
    air::dawn(f, 160); world_(f); lampsAlong(f, fl, 6, 60, 9, 1.5f, .9f, .8f); drift(f, .12f);
  });
#ifdef HT_SOUND
  film.sound = [&](Mix& m) { m.add(buzz::wind(fl), 0); m.add(buzz::motors(fl), 0); m.add(buzz::passes(fl), 0); m.add(buzz::open(5), fl.seconds() - 5); };   // all of it follows the flight
#endif
  film.preview = {1.5f, 4.2f, fl.seconds() - .8f};
  return film.run(argc, argv);
}
