# Checks before the three pictures and before the final film

Run `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## In the passes
| Pass | Look for |
|---|---|
| Soft, hard, metal | every part is in the right group; one group alone should already say what the thing is |
| Thickness | thin walls are visible, thick places are not one black patch; the main subject has at least three clear steps of grey |
| Before edges | the picture already works without edge enhancement. If it does not, the walls or the exposure are wrong |
| Picture | the eye goes first to the right part; the background is clean white (or clean black on film) |

`check` and `passes` also say: *too thick* or *too pale* (change `Look::exposure`), and *form not closed* with the name of the form.

## On the sheet
- Can someone follow the story without sound?
- Do sizes change from shot to shot? Two similar pictures in a row: change one.
- Is there clean white around the subject in most shots?
- Does the same material have the same colour everywhere? Is the exposure the same in neighbouring shots?
- First frame: something to see. Last frame: a picture, not an empty page.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source.
- Every bone, organ and implant comes from data named in `credits.md`. The credit line for the skeleton is in the text the user gets for the video description.
- Nothing on screen could be mistaken for a diagnosis.
- Spelling, capitals and units are the same everywhere. Read every word on screen aloud.
- Text sits evenly inside boxes, nothing touches the edge.

## Movement and sound
- Render each join: `film render test.mp4 --from 5.5 --to 7.5 --scale .5`, then look at pictures from it.
- Hits and sounds are on the same frame.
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
| Everything pale | raise `Look::exposure` (2, 3, 4). Thin wood and plastic need it |
| A dark lump in the middle | the thing is solid but should be hollow: `mat::x().thin(cm)`, a real inner surface, or `in` |
| A part inside does not show | it has the same material as its surroundings: another angle, `fade(.4f)` for the rest, or a pointer |
| Bones drown in flesh | lower `Human::flesh`, raise `Human::bone` |
| Parts counted twice, dark seams | two forms overlap. Butt them together, or put the inner one with `in` |
| Streaks or missing patches | the form is not closed (note in `check`). Give it `thin()`, or close it in Blender |
| Colours all the same mud | too many layers behind each other. Fewer copies, thinner stuff, a camera from above, `fade` |
| Tiny wires vanish | thicker than life by half, or closer |
| Everything looks flat | turn the subject or the camera slowly; perspective (`fov` 30 or more) instead of parallel rays |
| Hand does not reach | the point is more than an arm away from the shoulder, or `firm` is too high for this angle |
| Fingers bend the wrong way | `curl` 0 to 1 only; look from the final camera; set `palmTo` |
| Text unreadable | put it on the white, or use `p.label` with a bar |
| Slow | fewer `looks` in `expose` (4), fewer triangles, `--draft` |
