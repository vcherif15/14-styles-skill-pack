# Checks before the three pictures and before the final film

Run `sheet`, `passes` for the main moment of every section, and `check`. Open the pictures. A check you did not look at is not a check.

## The grey walk (step 6A)
- Look at the map: is the line soft, does it keep 0.6 m from walls, do the blue fans show something worth seeing at every stop?
- In the film: does the place open slowly? Is the end hidden until the last third? Are there three layers?
- Is the speed that of a person who has time?

## What `check` says
| Word | Meaning | Fix |
|---|---|---|
| WALL | the camera is inside something or walks through it | move the place, or the thing |
| CLOSE | something is under 22 cm from the lens | more distance, or take the branch away |
| FAST, JERK, TURN | speed, a jump in speed, a quick turn of the head | more time between two places, or a place in between |
| SHORT | the walk ends before the film | last place later, or `seconds` smaller |
| DARK, BURNT, BLACK, FLAT | exposure at that second | `exposure`, lamp power, sky, `contrast` |
| HEAVY, TRIANGLES | too much for a laptop | fewer tufts (`gap`), fewer real lamps, smaller `box` |
| NO GPU | the browser does not use the graphics card | update the driver, try Edge with `--chrome PATH` |
| NO BOUNCE | no `w.volume(...)` | add it, then `bake` |
| ERROR | a message from the page | read it, it names the line |

## In the passes
| Pass | Look for |
|---|---|
| Grey | forms alone are readable, nothing floats, nothing sticks through something else |
| Normals | broken edges visible, relief not too deep, no black or torn surfaces |
| Depth | close, middle and far are three clearly different greys |
| Creases | things touch the ground, no dark halos around far objects |
| Light only | one place is clearly the brightest, lamps have a reason, shadows point away from them |
| Final | the eye goes first to the right place |

## On the sheet
- Can someone follow the walk without sound?
- Does the size of the main thing change from picture to picture? Two similar ones in a row: change the walk.
- Is there cool and warm in every picture?
- First frame: something to see. Last frame: a picture, not a wall.

## Look for accidents
Repeated patterns on walls and ground, clones side by side, grass in the house, legs under the ground, hands beside the thing they hold, lamps without a holder, a glowing window without a light in front of it, letters in mirror writing, leaves inside the wall, a cat with the wrong number of legs.

## Words, facts and people
- Every number, name, date and quote is in `research.md` with its source.
- Read every sign and caption aloud. Signs in another language: let the user or a second source confirm them.
- Clothes, tools and building forms belong to the same place and time.

## The finished files
Open the page with a double click: it plays, G shows grey, M shows the map, looking around works.
```bash
ffprobe -v error -show_entries stream=codec_type,width,height,r_frame_rate:format=duration -of default=nw=1 film.mp4
ffmpeg -v error -y -i film.mp4 -vf "fps=1,scale=480:-1,tile=5x6" -frames:v 1 final_sheet.png
ffmpeg -hide_banner -i film.mp4 -af ebur128=peak=true -f null -      # aim: about -14 LUFS with a voice, -18 without, peak under -1 dB
```
Look at `final_sheet.png`. Watch the first three seconds and the last three seconds as single pictures.

## Quick fixes
| Problem | Fix |
|---|---|
| Everything is orange | halve lamp power, `#ffc48c`, more sky (`sky: { exposure }`), whiter walls |
| Flat and grey | half the mist, sun to the side, darker foreground |
| Lamp burns a hole into the wall | it hangs too close: 0.6 m away and half the power |
| Light comes through a wall | give the wall more thickness (0.3 m), or `shadow: true` on that lamp |
| Shadow stripes on a surface | `w.lights.sun.shadow.normalBias = .06` |
| Shadows end in the distance | `w.lights.size = 60` (metres around the camera that get sun shadows) |
| Leaves look like paper | smaller `leafSize`, more `dense`, sun behind them |
| Water is a grey plate | something bright behind it, less mist, `wave` lower for ponds, higher for the sea |
| Noise in a still | `--samples 48` |
| A surface looks printed | other `size`, more `stain`, a little `moss` or `dirt` |
| The page is slow while playing | "Fast" in the list at the bottom. The film does not depend on it |
