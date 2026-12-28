# Twelve visual styles inside stencil

Mix three to five of them in a film. Two shots in a row should not use the same one. Every entry says what it is good for and how to build it. The code is a sketch: subject, sizes and timing come from the user's story. `RED` and `DARK` stand for the inks of the film, in printing order.

| # | Style | Good for |
|---|---|---|
| 1 | Light and dark | the main person, animal or object |
| 2 | Left out | something hidden, missing or protected |
| 3 | Only the shadow | a hint, a threat, a white thing on white |
| 4 | Card by card | openings, building an idea step by step |
| 5 | The card itself | process, truth behind a picture, chapter openings |
| 6 | Hidden in the pattern | camouflage, crowds, things people overlook |
| 7 | Bars | faces, photos, prison, distance, screens |
| 8 | Gaps that follow the form | round things, clothes, machines |
| 9 | Rows and copies | crowds, repetition, statistics, protest |
| 10 | Photo cut | real people, places, events |
| 11 | On the wall | street, protest, news of today |
| 12 | Loud words | titles, statements, numbers |

## 1. Light and dark
One subject, one hard lamp. Colour on the light side, dark in the shadow, or paper on the light side for the hard version.
```cpp
int coat = S.paint(Paint(RED, DARK, .5f)), face = S.paint(Paint(PAPER, DARK, .45f)); S.ground(0, DARK);
Cards c = render(S, Cam::orbit({0,1,0}, 9, 20, 8, 24), Light::lamp(-52, .8f), 2, o); c.bridgeAll({12, 90}); p.print(c, Tool::spray());
```

## 2. Left out
The ground is printed, the subject is bare paper. Add its shadow side in the dark ink, or let it float.
```cpp
p.print(leftOut(shape::rect(-40, 300, 2000, 820), c.body, {12, 90}), RED, Tool::spray(u));  p.print(c, DARK);
```

## 3. Only the shadow
Print the shadow on the ground, an eye, the tip of an ear. The thing itself is not there yet. Low `edge` (.15 to .25). In the next shot a second card prints the ground, and it appears without having moved.

## 4. Card by card
```cpp
p.print(c, RED, Tool::spray(part(t, .2f, 1.1f))); p.print(c, DARK, Tool::roller(easeInOut(part(t, 1.6f, .9f)), 90));
```
Each card alone should look like something else, or like nothing. The last one makes the picture. One sentence per card.

## 5. The card itself
Show the cut card on the page, spray, lift it off. The best way to say "this is made by hand" or "somebody decided what you see".
```cpp
p.print(s, DARK, Tool::spray(part(t, .4f, 1.1f), 1.4f)); float off = easeIn(part(t, 1.9f, .9f)); if (off < 1) p.card(s, 1500 * off, -420 * off, 16 * off, 6 + 60 * off);
```

## 6. Hidden in the pattern
Fill the page with a pattern (reeds, windows, stripes, crowd). Inside the outline of the subject the pattern is shifted, turned or swapped with its gaps. Standing still it is hidden, when it moves it is found.
```cpp
Shape in = knife::both(patternB, c.body), out = knife::minus(patternA, c.body); p.print(bridge(knife::plus(in, out)), DARK);
```
Give the eyes their own clean shapes, they lead the viewer.

## 7. Bars
Parallel cuts that get wider where the picture is darker. From near only lines, from far a face. Pull the camera back slowly.
```cpp
static Tone face = Tone::photo("assets/face.jpg").autoLevels(); face.fit(500, 0, 920, 1080); p.print(bars(face.dark(), 24, 90), DARK, Tool::roller());
```
Any function works: `bars([=](float x, float y) { return darkness; }, pitch, angle)`.

## 8. Gaps that follow the form
```cpp
S.gaps = [=](V p) { return fabsf(p.y - .45f * roundf(p.y / .45f)); }; S.gapWidth = 11;      // rings every .45 units. Distance to the next gap, in scene units
```

## 9. Rows and copies
The same card used again and again, with small changes: one figure is missing, one looks the other way, one is in colour. `Stencil q = s; q.move(260, 0);` For a statistic: one figure is so many people, and say so on screen.

## 10. Photo cut
A photo the user owns, or public domain (see `modelling.md`). Two levels make two cards.
```cpp
static Tone ph = Tone::photo("assets/portrait.jpg").autoLevels(.05f, .05f); ph.fit(700, 0, 1100, 1080);
static Stencil mid = bridge(ph.cut(.42f, 5, {6, 400})), low = bridge(ph.cut(.70f, 4, {5, 300})); p.print(mid, RED, Tool::spray()); p.print(low, DARK, Tool::roller());
```
Never use a photo of a different person or event than the text says.

## 11. On the wall
`film.look.wall = 1`, concrete grey paper, spray with `spill 1.4`, a card that is a little crooked, two or three drips under the heaviest shape. The camera stands still and people or light pass in front.
```cpp
p.print(Stencil(drips(s.open, {620, 905}, 170, 10, easeOut(part(t, 1, 2)))), DARK, Tool::clean());
```

## 12. Loud words
Printed words in a stencil font. Or the word is left out and the picture runs through its letters.
```cpp
Text a = layout(plain, "GONE", 120, 760, st); p.print(leftOut(land, vector<Shape>{c.body, a.all()}, b), RED, Tool::roller(u));
```
Charts: bars made of rows of the same small stencil, the one that matters in colour. Axis from zero, number and unit at the bar, source small at the bottom.
