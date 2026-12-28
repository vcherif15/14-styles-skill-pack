# Twelve visual styles inside Dada collage

Mix three to five of them in a film. Two shots in a row should not use the same one. The code is a sketch: subject, sizes and timing come from the user's story. Names like `body` or `crank` stand for `static Sheet`s you made before the shots.

| # | Style | Good for |
|---|---|---|
| 1 | The wrong head | people, animals and institutions: what do they think with? |
| 2 | Made of | what something consists of, or who owns it |
| 3 | The paper machine | how something works, cause and effect |
| 4 | Wrong scale | power, addiction, worry |
| 5 | The loud word | statements, turning points, chapter openings |
| 6 | Press photo | real events, places, evidence |
| 7 | The flap | hidden things, before and after, the truth below |
| 8 | Crowd of cuttings | many of the same, pressure, statistics |
| 9 | Cabinet of engravings | nature, tools, old knowledge, calm |
| 10 | Desk of papers | letters, laws, bills, bureaucracy |
| 11 | Close to the paper | a detail, a quiet moment, a hook |
| 12 | Torn apart | break-ups, change of mind, the end of a chapter |

## 1. The wrong head
Cut one picture into two pieces, take the head away, put the other thing in its place on a brass fastener.
```cpp
Pic b = subject, h = subject; b.drop(shape::poly(neckLine)); h.keep(shape::poly(neckLine));       // the same outline cuts both, so they fit
auto& body = T.put(bodyS, 800, 580).hero(); V2 n = body.spot(neckX, neckY);
T.put(newHead).pin(px, py).at(n.x, n.y).turn(90 * (1 - move::ratchet(part(t, 1.7f, .7f), 5))).lift(9); T.put(bits::brad(16), n.x, n.y).lift(12);
```

## 2. Made of
A silhouette cut out of the wrong paper: a map, a bill, a price list, a street from above.
```cpp
Shape o = subject.outline(0, 1.5f); static Sheet s = cut(paper::ledger(900, 700), o, Cut(Edge::Scissors, 0));    // no white border: the paper itself is the subject
```
Put it on a plain or red paper, or the silhouette drowns.

## 3. The paper machine
Three parts in a chain: something is pulled, something turns, something opens.
```cpp
float a = move::ratchet(part(t, .5f, 1.5f), 6);
T.put(tab, 400 - 180 * a, 880); T.put(wheel1, 700, 800, 200 * a); T.put(wheel2, 930, 760, move::geared(200 * a, 18, 12)); T.put(lid).hinge(Side::Top, 110 * move::flap(part(t, 2, .7f)));
T.put(rod).span({20, 22}, {380, 22}, crankPin, sliderPin);                                          // a strip between two moving points
```
Put a `bits::brad()` on every joint. People look for the reason of a movement; the joint is the reason.

## 4. Wrong scale
One thing three times too big, one five times too small, touching each other. Light and shadow must be the same, that makes it believable. Slow push in on the small one.

## 5. The loud word
`static Letters w = ransom("WORD", 900, 280, seed, 2);` then `lay(T, w, 960, 300, part(t, .4f, .9f), -4);`. Try a few seeds, some alphabets read better. Mood 1 is stern, 2 has one red letter, 0 is loud. For more than seven letters use `strip("LONGER WORD", "block", 180, look().paper, look().red)`.

## 6. Press photo
An archive picture with `press()`, ripped from its newspaper, a `strip()` with place and year next to it. Slow camera, nothing is replaced: this style tells the truth between the absurd ones. For a personal picture: `gelatin()` on a white card, held by `bits::tape()`.

## 7. The flap
Cut a window or a door into a picture and open it. What lies below was put on the table first.
```cpp
auto& top = T.put(photo, 960, 540); T.flap(top, x0, y0, x1, y1, 150 * move::flap(part(t, 1, .8f)));   // everything left of the line, seen from the first point, opens
```
For a door inside a picture: `Pic hole = photo; hole.drop(door);` and `Pic d = photo; d.keep(door);` as two sheets, the door with `.on(top)` and its own `hinge(x0, y0, x1, y1, deg)`.

## 8. Crowd of cuttings
The same cut-out 8 to 20 times with other sizes and angles from `rnd(i, seed)`, falling in one after another with `slap`. Use two or three different prints of it, so it does not look copied. Leave a hole in the crowd where the main thing stands.

## 9. Cabinet of engravings
`engrave()` on everything, cream paper, small typewriter labels, thin strings (`bits::cord` with `span(..., true)`) to the parts. One thing is in another print and does not belong there: that is the point of the shot.

## 10. Desk of papers
Ledger, tickets, banknotes, a letter with `text("type", ...)`, a stamp in red. Camera leans back 20 to 30 degrees and walks sideways. Papers with `curl()`, a `bits::pin()` here and there. Real documents: real wording, with the source.

## 11. Close to the paper
`T.view(x, y, 2.6f, 32, 8); T.focus(x, y, 0, 1.2f);` Dots, fibres and the torn edge become a landscape. Set `resolution() = 3;` before you make the papers of this shot and back to `1.6f` after them, or they get soft.

## 12. Torn apart
As a transition: `film.shot("next", 4, draw, Join::Rip, .8f)`. Inside a shot: `auto h = split(pic, {{430, -10}, {470, 300}, {440, 610}});` gives two pictures. Cut both with `Cut(Edge::Ripped, 0)`, lay them together, pull them apart after the tear sound begins.
