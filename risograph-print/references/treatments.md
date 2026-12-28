# Twelve visual styles inside Risograph

Mix three to five of them in a film. Two shots in a row should not use the same one. Every entry says what it is good for and how to build it. The code is a sketch: subject, sizes and timing come from the user's story. `PINK`, `BLUE`, `SUN` stand for the drums of the film.

| # | Style | Good for |
|---|---|---|
| 1 | Portrait in two inks | the main person, animal or object |
| 2 | In front of the colour | a hero moment, day and night, posters |
| 3 | The meeting | contact, conflict, agreement, mixing |
| 4 | Drum by drum | openings, building an idea step by step |
| 5 | Two truths | inside and outside, then and now, said and meant |
| 6 | Air and weather | places, moods, distance |
| 7 | Photo in inks | real people, places, events |
| 8 | Flat poster | statements, simple objects, comedy |
| 9 | The slip | shock, doubt, memory, a mistake |
| 10 | Into the grain | going deeper, a change of place or scale |
| 11 | Loose specks | seeds, crowds, snow, statistics |
| 12 | Words and numbers | titles, chapters, charts |

## 1. Portrait in two inks
One subject, one side lamp. The bright ink is the body, the dark ink adds the shadow. Shadow on blank paper.
```cpp
int skin = S.paint(Paint(ink(PINK, .8f), ink(PINK) + ink(BLUE, .85f), .4f)); S.ground(0, ink(BLUE, .7f));
p.print(render(S, Cam::orbit({0,1,0}, 9, 0, 8, 24), Light::lamp(mix(-70,-45,u)), o));
```

## 2. In front of the colour
A big flat shape in the light ink, the subject printed over it. Inside the shape the subject takes the mixed colour, outside it keeps its own. Let the edge run through the most important part.
```cpp
p.fill(shape::circle(1300, 480, 380), ink(SUN)); p.print(subject, true);   // true: the sun shines through
```

## 3. The meeting
Two things, each in its own ink, move towards each other. Nothing else on the page has two inks, so the overlap is the event. Hold still when they touch, and let the third colour stay.
```cpp
p.print(left, true); p.print(right, true);       // both only use their own ink, light and shadow as more and less of it
```

## 4. Drum by drum
The same picture is printed ink by ink. Each pass changes what you think you see. Put a sentence on each pass.
```cpp
p.pass[SUN] = easeInOut(part(t, .1f, .8f)); p.pass[PINK] = easeInOut(part(t, 1.4f, .8f)); p.pass[BLUE] = easeInOut(part(t, 2.7f, .8f));
```

## 5. Two truths
One camera, two scenes: the outside in one ink, the inside in the other. Print both, then lift one drum away.
```cpp
p.print(house, true); p.print(peopleInside, true); for (float& x : p.D[BLUE]) x *= 1 - easeInOut(part(t, 1.5f, 1));   // or let the drum roll back with p.pass
```

## 6. Air and weather
Skies, fog, hills, water, from grain only. Three to five layers, each with one ink that runs from solid to nothing.
```cpp
p.tone(BLUE, fade::line(0, 0, .9f, 0, 700, 0)); p.tone(PINK, fade::cloud(0, .5f, 340, 3, t * 40));
p.tone(hill, SUN, fade::line(0, 600, 1, 0, 900, .2f)); p.over(farHill, ink(BLUE, .35f));
```

## 7. Photo in inks
A photo the user owns, or public domain (see `modelling.md`). The solver splits it: the dark drum keeps the detail, the colour drums get soft areas. Or print it in one ink over a flat shape or a gradient of the other: quieter and often stronger.
```cpp
static Photo ph = Photo::load("assets/street.jpg"); ph.autoLevels();
static Separation sep(p.look); static Tone t = Tone::separate(ph, sep, 6); t.fit(0, 0, 1920, 1080); p.print(t);
static Tone one = Tone::photo(ph, BLUE, 1.3f); one.steps(BLUE, 3); one.fit(960, 0, 960, 1080); p.print(one, true);
```
Never use a photo of a different person or event than the text says.

## 8. Flat poster
Few shapes, solid inks, one soft shadow. Paint the 3D subject with `hard = 1`, or draw it with `shape::`. Let two flat shapes cross somewhere.
```cpp
Paint cut(ink(SUN), ink(SUN) + ink(PINK), 0, 1); cut.gloss = .9f;
```

## 9. The slip
One drum loses its place: a ghost beside the thing, a face that does not fit itself. It slides back, or it does not.
```cpp
float off = 1 - spring(part(t, .3f, 1.6f), 2.2f, 5); p.look.drums[PINK].slipX += 90 * off;
```
Use it once per film, on the word that hurts.

## 10. Into the grain
Zoom with `p.view(x, y, zoom)` until specks fill the page. Zoom exponentially, `powf(20, u)`. Set `p.look.boil = 0`, so the specks stay in place. The full screen of ink is the cut to the next place.

## 11. Loose specks
Coarse dots as things. They fall, gather, travel. Let some of them change drum when they cross a line.
```cpp
static auto seeds = packDots([](float x, float y){ return hypotf(x-960, y-540) < 420; }, 540, 120, 1380, 960, 22, 5); p.draw(moved, ink(PINK));
auto d = p.dots(picture, BLUE, 17); /* move d[i].x, .y with a delay from rnd(d[i].id) */ p.draw(d, ink(BLUE));
```
For a statistic: one speck is one person, and say so on screen.

## 12. Words and numbers
One word over the full width, one ink behind the subject and one in front of it. For charts: two inks for two groups, the overlap is what they share. Axis from zero, number and unit at the bar, source small at the bottom, two seconds of rest at the end.
```cpp
p.textOver(loud, "HEAT", 120, 780, st, ink(PINK)); p.print(subject, true);
p.over(shape::circle(800, 520, 300), ink(PINK)); p.over(shape::circle(1100, 520, 240), ink(BLUE));   // shared part = area of the overlap
```
