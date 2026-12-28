# The look: numbers and reasons

## Contents
1. The one lamp · 2. Light set-ups · 3. Black · 4. Film stock · 5. Air and wet ground · 6. Framing · 7. Movement and timing · 8. Focus · 9. Words · 10. What breaks the look

## 1. The one lamp
Decide first where the light comes from in the story: a street lamp, a window with blinds, a door, a car, a match. It may stand in the picture. Then place it so that it does three things at once: it shows the one important thing, it throws a shadow that means something, and it leaves the rest alone.
- **Hard:** a small lamp gives sharp shadows. `Lamp::r` .01 to .05 metres. No soft boxes on people.
- **From the side or behind:** 60 to 110 degrees for faces, 120 to 170 for figures. Light from the camera kills the style.
- **No fill:** the sky is `noir::night(f)`, close to nothing. If a shadow must keep a little drawing, .002 to .004, not more.
- **An edge from behind** (`noir::rim`) only where a dark coat melts into a dark wall. Weaker than the key.
- Nearer is stronger: a lamp at half the distance gives four times the light, and falls off faster behind the person. That is why noir lamps stand close.

## 2. Light set-ups
| Mood | Call | Notes |
|---|---|---|
| Half a face | `noir::key(f, eyes, -75, 25)` | the far cheek stays black |
| Threat | `noir::key(f, eyes, 40, -35, .6f)` | from below, use it once |
| Hidden eyes | `noir::key(f, eyes, 20, 70)` with a hat | the brim draws the shadow |
| Watched, caught | `noir::blinds(f, from, to, 20)` | stripes 3 to 5 cm wide on a face; a dark stripe over the eyes hides, a light one accuses |
| Prison, no way out | `noir::bars(f, from, to)` | on a wall behind the person as well |
| Only the eyes | `noir::eyeBand(f, eyes, from)` | one shot per film |
| Someone comes | `noir::doorway(f, place)` | black figure, long shadow towards us |
| Alone in the city | `noir::streetLamp(f, place)` | the person at the edge of the light, not in its middle |
| Danger on the road | `noir::car(f, place, true)`, `noir::headLamps` | lamps that shine past us into haze |
| Secret, closeness | `noir::match(f, place, t, t0)` | flares, then breathes; the only light |
| Work, evidence | `noir::deskLamp(f, place)` | light on hands and paper, faces from below |
| Talk over a table | `noir::hangingLamp(f, ceiling)` | swing it a little and all shadows live |
| Tired city | `noir::neon(f, "a", "HOTEL", place, .5f, noir::blink(t))` | letters that fail |

All of them return the lamp, so `.barn()`, `.pattern()` and `.noFog()` still work.

## 3. Black
- 25 to 70 percent of the picture is black, and it has a clear shape: a doorway, half a street, one side of a face. `film check` measures it, `film passes` paints it blue.
- Open night without walls behind it turns grey, because every bit of haze is lit: put a dark wall or house there, or set `f.look.dark = .7f`, so that only the brightest places decide the exposure.
- One place is the brightest, one only: a collar, a lamp, a wet reflection, an eye.
- Lit skin sits a little below white, or it looks like paper. `noir::portrait` makes the shot half a stop darker for that reason.
- Dark clothes in front of a lighter wall, or light clothes in front of black. Black on black needs a rim or a wet surface.

## 4. Film stock
```cpp
noir::prepare(film);                       // sets noir::film() and the checks
f.look = noir::film(1.2f, noir::Green);    // hardness 0 .. 1.4, filter
```
The filter decides how bright a colour becomes: `Red` makes skin light and smooth and lips pale, `Orange` is normal, `Green` gives dark lips and marked faces, `Blue` looks like the oldest films. So build things in believable colours, not in grey. `noir::print1940()` adds scratches and flicker of a used print, for flashbacks. `noir::crisp()` for objects. Grain .5 to .9; below that it looks like video, above it hides the drawing on a phone.

## 5. Air and wet ground
- `noir::haze(f, .015f)` street, .03 hall or bar. More than .05 turns black into grey. The lamp should shine towards us or across, then its beam shows.
- Wet ground doubles every lamp: `noir::wetStreet(puddles)` with puddles .5 to .7, `noir::wetCobbles()`. The camera low (.3 to .6 m), so that the reflection reaches us. "After rain" is better than rain: it costs nothing and mirrors more.
- `noir::rain(f, .8f)` only where a lamp lights the drops from behind.
- `noir::steam(f, place, size)` from a grating, next to a lamp and never in front of the face. `noir::smoke(f, tip, t)` in thin threads against black.

## 6. Framing
- Low camera, 24 to 35 mm, looks up: people become towers, ceilings press down. High camera: small and trapped.
- Tilt 3 to 8 degrees when something is wrong, straight when it is calm. Not in every shot.
- Frames inside the frame: doors, windows, stairs, a phone box, a mirror.
- People are small in big rooms, or very large. The middle size is dull.
- Portraits 75 to 100 mm from about one metre. Leave black space on the side the person looks to.

## 7. Movement and timing
- Shots of 3 to 7 seconds. Let a picture stand for a second before anything happens.
- One movement per shot: a head turns, a hand puts down a glass, a shadow grows. People speed up and slow down, so use `easeInOut`, and give them `head.alive(t)`.
- The camera drifts 10 to 40 cm during a shot, or it does not move. 24 pictures per second.
- Cuts are hard. `Join::Dip` for time that has passed, `noir::iris` once, `Join::Dissolve` for memories.
- The lamp may move while everything else is still: a car passes, stripes wander over the wall. That is the strongest cheap effect of this style.

## 8. Focus
f 2.8 to 4 for faces, 4 to 5.6 for places. A rack focus tells people what matters now: `noir::rack(f, glass, face, part(t, 1, 1.1f))`, about one second, once in a scene.

## 9. Words
`noir::title` (big serif letters with a hard shadow, slightly turned), `noir::place` (typed place and hour, lower left), `noir::card` (black card with a thin frame). White is never pure white. No modern typefaces, no colour, no boxes.

## 10. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| A photo with the colour removed | light from everywhere | sky to `noir::night(f)`, one lamp, side |
| Grey soup | haze, weak sky, too many lamps | haze under .02, switch lamps off one by one, watch the black share |
| Just dark | nothing bright, no edge | one lamp in the picture, wet ground, a rim |
| Computer picture | clean walls, straight camera, nobody breathes | wet, worn materials, tilt, `alive(t)`, grain |
| A costume party | too many clichés at once | one hat, one lamp, one prop that matters for the story |
| White masks | skin burnt out | `f.look.exposure -= .4f`, lamp further away |
