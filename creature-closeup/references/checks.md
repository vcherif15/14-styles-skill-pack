# Checks before the three pictures and before the final film

Run `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## What `check` looks for in this style
| Note | Means |
|---|---|
| the whole form is visible | the animal touches no edge. Go closer |
| the animal fills only n % | too small, or it lies outside. Go closer |
| everything on the animal is matt | no part in the picture has a film of water. It looks at materials, not at light: whether the lamp really makes sharp points, you must see yourself (`light::glint`) |
| n % of the picture is a highlight | plastic. Smaller lamp, more `gloss` variation |
| almost nothing is dark | nothing is hidden. One lamp, weaker sky, less fog |
| nothing is marked as the animal | add `.name("animal")` to its parts; `Eye::put` does it by itself |
| out of focus, outside, black, noisy, jumps, text | as in every film |

## In the passes
| Pass | Look for |
|---|---|
| Clay | is the form right without colour? brow, lid thickness, a real crease above the lid; no holes, no steps, no flat cut edge inside the picture |
| Directions | relief lies in the right direction and gets smaller towards the part |
| Distance (green = sharp) | the green zone lies on the lid edge, the pupil or the rim, not on the cheek |
| Own colours | darker than you think; no colour above .4 except teeth and white of the eye |
| Light only | one side in light, one in the dark, highlights small and many |
| Fog | not in front of the part |

## Against the photo
- Pupil shape, iris colour, which lid moves, number and direction of scales. Put the photo and your still side by side.
- Count: nostrils, teeth in the visible row, gill slits, suckers per row, antenna segments.
- Lid edge lies on the eyeball everywhere, also when it is half closed. Look at one picture in the middle of the blink.
- The pupil does not touch the edge of the iris, the highlight does not cover it.
- Drops sit on the skin, are not bigger than 6 mm in real size and hang down on steep places.
- The gnat, needle or leaf has its true size (`Size`) and touches the ground with its feet.

## On the sheet
- Can someone follow the story without sound?
- One action per shot? Name it in three words. If you need "and", split the shot.
- Do sizes change from shot to shot? Two similar pictures in a row: change one.
- Is the whole animal hidden in every shot?
- First frame: something to see, not only black. Last frame: a picture, not the middle of a blink.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source, and it is about this species.
- Read every word on screen aloud. Text in boxes has even padding, nothing touches an edge.

## Movement and sound
- Render each join: `film render test.mp4 --from 5.5 --to 7.5 --scale .5`, then look at pictures from it.
- The lid closes and the sound of it are on the same frame.
- Voice clearly above music and effects.

## The finished file
```bash
ffprobe -v error -show_entries stream=codec_type,width,height,r_frame_rate:format=duration -of default=nw=1 out.mp4
ffmpeg -v error -y -i out.mp4 -vf "fps=1,scale=480:-1,tile=5x6" -frames:v 1 final_sheet.png
ffmpeg -hide_banner -i out.mp4 -af ebur128=peak=true -f null -      # aim: about -14 LUFS, peak under -1 dB
```
Look at `final_sheet.png`. Watch the first three seconds and the last three seconds as single pictures.

## Quick fixes
| Problem | Fix |
|---|---|
| Head ends inside the picture | `e.cover(w)`, or bigger `side`, `above`, `below` |
| Small dark holes in the skin | `return d * .6f` in your own form, less `depth` |
| Black turns grey | less `f.air.fog`; `.noFog()` on the lamp; `look.exposure = -.5f` |
| White specks in dark air | a lamp or a `mirrored` card lies in front of the lens: move it further away |
| Eye looks dead | `mirrored`, a small lamp nearer to the camera, tear line, tiny `look()` moves |
| Pupil is grey | fog, or a big lamp mirrored in the cornea: turn the lamp to the side |
| Skin looks printed | more `warp`, second size with `layered`, `mottle` .6 |
| Scales melt together | higher `res` in `put`, bigger scales, `lines` .9 |
| Skin shimmers in the video | `pores` smaller, `film.steady = 1`, `--samples 20` |
| Feathers look like ferns | `loose` .3, shorter distance, more of them |
| Breath cannot be seen | lamp from behind (`moonFog`), darker background, `thick` 200 |
| Slow picture | `res` 300 for sketches, `moving = false` when nothing on the eye moves, fewer drops |
