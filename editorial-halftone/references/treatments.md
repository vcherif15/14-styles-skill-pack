# Thirteen visual styles inside halftone

Mix three to five of them in a film. Two shots in a row should not use the same one. Every entry says what it is good for and how to build it. The code is a sketch: subject, sizes and timing come from the user's story.

| # | Style | Good for |
|---|---|---|
| 1 | Portrait in light | the main person, animal or object |
| 2 | Very close | a detail that carries the story |
| 3 | The veil | hidden things, secrets, a reveal |
| 4 | Into the dot | going deeper, a change of place or scale |
| 5 | The dot crowd | many people or things, statistics, falling and gathering |
| 6 | Engraved lines | money, law, history, machines, tension |
| 7 | Archive photo | real people, places, events |
| 8 | Big word | statements, turning points, chapter openings |
| 9 | Chart in ink | numbers and comparisons |
| 10 | Route and map | journeys, trade, spread |
| 11 | Document | letters, laws, quotes, reports, messages |
| 12 | Machine drawing | how something works |
| 13 | The change | one thing becomes another: day and night, old and new, whole and broken, calm and angry |

## 1. Portrait in light
One subject, one side lamp, shadow on blank paper. The lamp turns 15 to 30 degrees.
```cpp
p.print(render(scene, Cam::orbit({0,1,0}, 9, 0, 8, 24), Light::lamp(mix(-70,-45,u)), o), {9});
```

## 2. Very close
Crop until only one feature is left: an eye, a hand on a switch, a keyhole. Pitch 6 to 8. Slow push in. Works as a hook.

## 3. The veil
A coarse screen lies over a fine picture, and its dots shrink until the picture is free.
```cpp
p.print(subject, {8});                                   // fine picture below
Screen veil; veil.pitch = 34; veil.through = true; veil.shape = Dot::Disc;
p.print(Tone::make([=](float x, float y){ return .95f * (1 - easeInOut(u)); }), veil);
```
Keep the moment short in which half the page is covered: a checkerboard hides hands and faces.

## 4. Into the dot
Zoom with `p.view(x, y, zoom)` until one dot fills the page. The black page is the cut to the next place; there, pull back out of a hole or a dot. Zoom exponentially, `powf(40, u)`, or it starts too fast and ends too slow. Find a dot at the exact point first (render a still).

## 5. The dot crowd
```cpp
auto d = p.dots(picture, disc);                          // the dots of the target picture
for (auto& q : d) { float a = easeInOut(part(t, .6f * rnd(q.id), .9f)); q.x = mix(startX(q), q.hx, a); q.y = mix(startY(q), q.hy, a); }
p.draw(d);
```
Give every dot its own delay from `rnd(q.id)`. Let them travel in curves, not straight lines. For groups: colour one group with `Plate::Spot`. For a statistic: one dot is one person, and say so on screen.

## 6. Engraved lines
`Dot::Line` with angle 20 to 35 on the subject, or `Dot::Ring` around the point of interest. Change the angle between subject and background (at least 40 degrees apart).

## 7. Archive photo
A photo the user owns, or public domain (see `modelling.md`). `Tone::photo("x.jpg").autoLevels().sharpen()`, fitted into a frame, slow push in. Cut out the person and put coarse dots behind, or tint one object with the colour. Add the year or place as a label. Never use a photo of a different person or event than the text says.

## 8. Big word
One word over the full width, `fitSize`. It can be solid ink, colour, or filled with dots that change (`p.fillDots(text.all(), ...)`). Let the subject stand in front of a letter: print the word first, then the subject. Land it with a thump.

## 9. Chart in ink
Bars, columns of dots or a line that draws itself. The bar that matters is in colour, the others are dots. Axis from zero. Number and unit at the bar, source small at the bottom. Two seconds of rest when it is complete.

## 10. Route and map
Land as a flat dotted shape, sea blank, or the other way round. Get the outline from open data (Natural Earth, public domain), simplify it and turn it into a `Shape`. The route is a coloured line that draws itself (`p.line(shape::curve(points), 9, Plate::Spot, u)`), a dot travels at its tip, places get labels.

## 11. Document
A sheet of paper as a slightly turned shape with its own shadow, text in Courier Prime, one line marked in colour (`markWords`, drawn before the text). Real documents: real wording, with the source. Invented ones: only in invented stories.

## 12. Machine drawing
Build the parts as solids, take them apart along one axis, connect them with thin lines and labels from `Cam::project`. Move the part that is being explained and give it the colour. One step per sentence.

## 13. The change
One subject and one control `c` that runs from 0 to 1. Everything that differs hangs on it: form (`mix` between two poses or two distances), paint, lamp, dot size. It is strongest when it runs over the subject from one point, like spilled ink:
```cpp
paint.vary = [=](V p, V, Paint& o) { float c = smooth(0, .3f, reach - len(p - start)); o.spot = c > .5f; o.ink = mix(.45f, .1f, c); };   // reach grows with t
```
Hold still for a beat before it and after it. A fast change (3 to 8 frames) hits, a slow one tells. Do not cut in the middle: the point is that it is the same thing.
