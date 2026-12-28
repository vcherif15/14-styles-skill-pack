# Twelve stretches a flight can be made of

A flight is a chain of stretches. Choose three to six. Two in a row should differ in height, width or light. The code is a sketch: world, sizes and speeds come from the user's story.

| # | Stretch | Good for |
|---|---|---|
| 1 | Ground run | the beginning, speed |
| 2 | Slalom | skill, tension, forests, columns |
| 3 | Squeeze | the breath before something |
| 4 | Through the eye | turning point, change of place or time |
| 5 | Along the thread | processes, causes, a guide |
| 6 | Dive | loss of control, going back, depth |
| 7 | Climb and burst | freedom, first view of the whole |
| 8 | Spiral | towers, shafts, growth, giant things |
| 9 | Under and over | obstacles, layers, playful flights |
| 10 | Skim | water, roofs, crops, sand |
| 11 | Float | rest in the middle, wonder |
| 12 | The reveal | the ending |

In all of them `fl` is `static const Flight fl = Flight().to(...)...;`

## 1. Ground run
Half a metre above the ground, 5 to 9 m/s, things that brush the lens.
```cpp
.to({0, .5f, 0}, 5).to({-1.2f, .55f, -10}, 7).to({.8f, .7f, -22}, 9)
```
Grass, ferns, cables and puddles next to the line, one thing that we almost touch in the first two seconds.

## 2. Slalom
Points left and right of the straight way, 12 to 18 m apart, 1.5 to 3 m to the side. Put a trunk or column on the inside of each curve.
```cpp
for (int i = 0; i < 4; i++) fl.to({(i & 1 ? 2.2f : -2.2f), 1.4f, -20.f - 15 * i}, 10);      // in a function that builds the flight
```

## 3. Squeeze
The world gets narrower, darker and lower, the speed falls to 6 or 7. `world::cave` with `r = 1.8f`, `world::canyon` with `w = 3.5f`, or two walls. Three seconds are enough.

## 4. Through the eye
```cpp
.through({0, 2, -44}, {0, 0, -1}, 8, 2.4f, "gate")
f.add(gate::arch(2.5f, 3.2f, {9, 7}, 1.9f, .8f, 1.5f), mossy(masonry()), gate::on(fl, "gate"));   // width, height, size of the wall, wall below the middle, thickness, broken top
```
Also `gate::window`, `gate::pipe`, `gate::ring`, `gate::crack`, two trees, a wheel, a jaw, a letter O. Light, colour and sound change on that frame.

## 5. Along the thread
Build a tube along the flight, .4 to .8 m beside and below it, and fly after it. It may disappear behind things and come back.
```cpp
vector<V> q; for (float s = 0; s < fl.length(); s += 2) q.push_back(fl.along(s) + fl.side(s) * .7f - V{0, .45f, 0}); static const Mesh pipe = make::tube(q, .06f, .06f);
```
Lamps on it, or a light that runs ahead: `fl.along(fl.metresAt(t) + 9)`.

## 6. Dive
Over an edge, then down 20 to 35 degrees, speed from 5 to 16. The camera looks steeper than it falls. Catch it one metre above the ground. Needs a high wall next to the line to be felt.

## 7. Climb and burst
Out of the narrow world straight up through leaves, a roof, clouds: `world::forest` canopy, a torn roof, `f.air.puff(centre, {6, 2, 6}, 3)`. In the second behind it nothing is near, sky and distance only.

## 8. Spiral
Points on a circle around the big thing, 45 degrees apart, rising 2 to 4 m each. Radius at least 12 m. The bank stays 15 to 25 degrees all the time, the thing is on the inner side.
```cpp
for (int i = 0; i < 10; i++) fl.to(c + V{14 * sinf(i * .785f), 3.f * i, 14 * cosf(i * .785f)}, 11);
```

## 9. Under and over
Under a beam, over a wall, under a bridge. Up and down in turn, each time .5 to 1 m free. Works best in `world::factory` and `world::ruins` with fallen things across the way.

## 10. Skim
.3 to .6 m above water, roofs, wheat, sand, 12 to 16 m/s, nearly straight. `pool()` mirrors the sky, `drift` gives spray. Add posts or reeds beside the line, water alone has no speed.

## 11. Float
2 to 3 m/s for two seconds in the largest or quietest room of the way, almost no bank, dust in a shaft of light, one small sound. The next stretch then feels twice as fast.

## 12. The reveal
```cpp
.through({0, 3, -93}, {0, .05f, -1}, 8, 2.2f, "window").to({3, 6, -113}, 14).to({1, 11, -138}, 6).to({-2, 13, -150}, 2.5f)
.gaze({-4, 16, -290}, 11.5f, 99, .7f)                        // looks at the ending from second 11.5 on
```
150 m of distance and fog in front of a thing of 50 m height is a good beginning. `world::viaduct`, a loaded model with `fit(60)`, or your own form. Birds in front of it.
