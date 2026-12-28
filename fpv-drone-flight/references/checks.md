# Checks: after the grey flight, before the three pictures, before the final film

## 1. The map
`film map map.png`. Blue is slow, red is fast, the numbers are seconds, yellow rings are openings.
- Is the line a clear figure, without knots? Curves wide and round?
- **Speed:** hills and valleys, a valley before every yellow line, down to the end?
- **Height:** starts low, ends high (or the other way round)?
- **Bank:** both directions, no needles, level at the end?
- **Free space:** touches the bottom third again and again, opens wide at the end?

## 2. What `check` says
| Line | Means |
|---|---|
| "flies through something at (x, y, z)" | move the point or the thing. Always repair this first |
| "only 0.2 m to the next thing" | the lens would touch it. Keep .4 |
| "near misses: 6 at 1.1s 0.5m ..." | information. One every five seconds or more. Put the rush sounds there |
| "through "gate": 2.4 m wide" | information. 1.5 to 4 m |
| "empty air", "nothing is close to the lens" | lower, or put things beside the line |
| "the camera rolls ..", "turns .. degrees per second" | wider curve or less speed |
| "the speed jumps" | more metres between the two speeds |
| "ends at high speed" | last point 2 to 4 m/s |

It also reports black or burnt pictures, noise and flicker. It sees only what the shot function adds, so run it again after building the world.

## 3. The grey flight
`film render grey.mp4 --grey`, then look at it as single pictures: `ffmpeg -v error -y -i grey.mp4 -vf "fps=2,scale=480:-1,tile=5x8" -frames:v 1 grey_sheet.png`.
- Is every picture a composition: near, way, far?
- Can you see each opening a second before it?
- Is the ending visible early enough, and does it stay for 2.5 seconds?
- Would you enjoy this in grey? If not, colour will not help.

## 4. Stills in full quality
One at the fastest place, one in an opening, one in a turn, the ending. In the passes (`film passes 6 p.png`):
| Pass | Look for |
|---|---|
| Clay | big clear forms, no floating things, nothing cut open by the lens |
| Distance | dark to light in steps: near, middle, far |
| Fog | shafts and lamps are visible, not an even grey |
| Light only | one direction, warm lamps as islands |

- Repeated pieces next to each other? Give them other turns, sizes or versions.
- Where does the world end? No straight edge of the ground, no hole in the sky.
- Things that come and go (`f.seen`, `Crowd`): do they have a fixed number (`copy`)? Without it their pattern changes from picture to picture.

## 5. One real second
`film render test.mp4 --from 6 --to 7`. Look at eight pictures from it in a row. Flicker of branches, crawling noise, lamps that jump? Repair before stop 3.

## 6. The finished file
```bash
ffprobe -v error -show_entries stream=codec_type,width,height,r_frame_rate:format=duration -of default=nw=1 out.mp4
ffmpeg -v error -y -i out.mp4 -vf "fps=2,scale=480:-1,tile=5x8" -frames:v 1 final_sheet.png
ffmpeg -hide_banner -i out.mp4 -af ebur128=peak=true -f null -      # aim: about -14 LUFS, peak under -1 dB
```

## Quick fixes
| Problem | Fix |
|---|---|
| Feels slow | lower, closer, `drift`, wider lens. Speed last |
| Feels sick | `fl.lean = .5f`, `fl.shake = .1f`, fewer turns, longer straight pieces |
| Black ground outside | fog without height: `f.air.height = 16` to 60 |
| Everything orange | fewer lamps, 2800 kelvin, more sky, less fog |
| Everything grey | less fog, lower sun against the camera, one warm lamp |
| Dark after an opening, then slowly bright | wanted, like an eye. Less with adapt .4, more even with .9 |
| Edges of things look eaten | `f.samples = 16` in the shot, `f.look.bloom` lower |
| Too slow to render | see `modelling.md` 9, first leaves, then `f.samples = 6` |
| The ground comes through the floor of the next world, or a gap opens between them | give both worlds a `span`; the next one begins 1 to 3 m behind the end of the one before |
