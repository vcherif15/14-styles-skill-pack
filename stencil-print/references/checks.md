# Checks before the three pictures and before the final film

Run `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## In the passes
| Pass | Look for |
|---|---|
| Depth | the subject is one clear shape, nothing floats, nothing sticks through something else, feet and objects touch the ground |
| Light | a light side and a dark side with a calm border; the shadow goes away from the lamp; the same lamp direction in shots that follow each other |
| One picture per card | the holes are clean shapes you could cut with a knife; red bridges run in one direction and do not cross eyes, hands or words; no pink rings (those pieces would fall out) |
| Print | the eye goes first to the right place; what is left out can be read in a second; a quarter of the paper or more is bare |

## On the sheet
- Can someone follow the story without sound?
- Squint: is there one big shape per shot?
- Does the thing that is left out stay the same in every shot?
- Do sizes change from shot to shot? Two similar pictures in a row: change one.
- First frame: something to see. Last frame: a picture, not an empty page.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source.
- Spelling, capitals and units are the same everywhere. Read every word on screen aloud. Do the bridges leave every letter readable?
- Text sits evenly inside boxes, nothing touches the edge.

## Movement and sound
- Render each join: `film render test.mp4 --from 5.5 --to 7.5 --scale .5`, then look at pictures from it.
- Bridges and shadow borders move calmly from drawing to drawing.
- Hits and sounds are on the same frame. A new drawing starts every second frame.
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
| "piece would fall out" | send the shape through `bridge()`, or `cards.bridgeAll({12, 90})`; for an eye on a coloured head use `Paint::under` |
| A hole where two shapes overlap | `knife::plus(a, b)` or `leftOut(area, vector<Shape>{a, b})` instead of `add` |
| Part of a shape is missing at the page edge | the knife works on the page and 60 units around it: move the shape first, then join |
| Bridge runs through the eye | other angle, `perIsland = 1`, or `Paint::under` so the eye needs none |
| Ragged border of the shadow | `Cut{7, 400}`, calmer form (less noise), lamp 10 degrees further |
| Shadow or bridges jump | fixed `angle`, `Scene::gaps` instead of a comb, lamp further from the flat side |
| Subject cannot be named | profile view, limbs apart, bigger eye, `Render::gap = 10`, fewer markings |
| Dark blob | lower `Paint::edge`, more `fill` |
| Nothing but paper | higher `edge`, print the ground, add the shadow on the ground |
| Thin white line between two inks | shade ink later than light ink in the list, or `Paint::under` |
| Looks dirty | `Tool::roller(u, 0, .5f)`, `Tool::spray(u, .5f)`, `look.rough = .5f` |
| Straight cut through a subject | its render rectangle ends inside the page: make it bigger, or end it exactly at the page edge |
| Letters fall apart | plain font for words that are left out, stencil font for words that are printed |
