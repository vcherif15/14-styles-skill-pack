# Checks before the three pictures and before the final film

Run `film inks` once at the start, then `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## In the passes
| Pass | Look for |
|---|---|
| Depth | the subject is one clear shape, nothing floats, nothing sticks through something else, feet and objects touch the ground |
| Light | a light side, a turning zone and a dark side; the shadow goes away from the lamp; the same lamp direction in shots that follow each other; no stripes or holes |
| One picture per drum | each drum shows a *different* picture. The dark drum reads like a drawing. The colour drum alone still shows its meaning. No drum is a weak copy of another |
| Print | the eye goes first to the right place; the third colour sits where it should; some paper is left |

## On the sheet
- Can someone follow the story without sound?
- Does every ink mean the same thing in every shot?
- Is there one large flat area and one soft area in most shots?
- Do sizes change from shot to shot? Two similar pictures in a row: change one.
- First frame: something to see. Last frame: a picture, not an empty page.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source.
- Spelling, capitals and units are the same everywhere. Read every word on screen aloud.
- Text sits evenly inside boxes, nothing touches the edge. Small text uses one ink.

## Movement and sound
- Render each join: `film render test.mp4 --from 5.5 --to 7.5 --scale .5`, then look at pictures from it.
- Hits and sounds are on the same frame. A new drawing starts every second frame.
- Voice clearly above music and effects.

## The finished file
```bash
ffprobe -v error -show_entries stream=codec_type,width,height,r_frame_rate:format=duration -of default=nw=1 out.mp4
ffmpeg -v error -y -i out.mp4 -vf "fps=1,scale=480:-1,tile=5x6" -frames:v 1 final_sheet.png
ffmpeg -v error -y -ss 4 -i out.mp4 -vf "crop=960:540" -frames:v 1 grain.png      # is the grain still crisp?
ffmpeg -hide_banner -i out.mp4 -af ebur128=peak=true -f null -      # aim: about -14 LUFS, peak under -1 dB
```
Look at the pictures. Watch the first three seconds and the last three seconds as single pictures. Grain makes big files, about 4 MB per second at `--crf 17`. That is right for YouTube, which compresses it again. For a chat message make a copy with `--crf 24`.

## Quick fixes
| Problem | Fix |
|---|---|
| Muddy | take one ink out of the shadow recipe, more paper, keep the light ink out of the colour drums |
| Flat, like clip art | lamp further to the side, stronger difference between `lit` and `shade` |
| Subject drowns in the background | knock it out with `p.print(t)`, or `Render::gap = 4`, or take one ink out of the background |
| Third colour is ugly | look at `film inks`; use half of one ink, `ink(BLUE, .5f)`, or change the pair |
| Thin paper line around things looks messy | smaller slip, or let the lower ink run under the subject: print the subject with overlay |
| Faces or eyes lost in the grain | camera closer, `Screen::grain(2)`, eye with `Paint::flat = true` |
| Small text unsharp | one ink, or paper letters in a bar with `p.label` |
| Whole picture flickers | `p.look.boil = 0` for this shot, fixed levels, `rnd(id)` instead of `rand()` |
| Stripes or holes on a form | multiply the distance by .7, smaller `melt` value |
| Straight cut through a subject | its render rectangle ends inside the page: make it bigger, or end it exactly at the page edge |
| Grain turns to fog in the video | grain 2.8, `--crf 16`, do not scale the finished video down |
