# Checks before the three pictures and before the final film

Run `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## In the passes
| Pass | Look for |
|---|---|
| Depth | the subject is one clear shape, nothing floats, nothing sticks through something else, feet and objects touch the ground |
| Light | a light side, a middle zone and a dark side; the shadow goes away from the lamp; the same lamp direction in shots that follow each other; no stripes or holes |
| Lines | only where forms overlap, no dirt inside the subject |
| Black plate | tells the picture without colour; no large grey carpet; small features survive |
| Colour plate | only the one chosen thing |
| Print | the eye goes first to the right place |

## On the sheet
- Can someone follow the story without sound?
- Do sizes change from shot to shot? Two similar pictures in a row: change one.
- Is there blank paper in most shots?
- Is the same thing always in colour?
- First frame: something to see. Last frame: a picture, not an empty page.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source.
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
| Subject is all blank paper | lamp further to the side, raise `Light::hi`, darker paint |
| Subject is a dark blob | more `fill`, `rim`, `gap`, lighter paint, coarser background |
| Stripes or holes on a form | multiply the distance by .7, smaller `melt` value |
| Shadow where nothing is | an outer test returns a distance that is far too small |
| Straight cut through a subject | its render rectangle ends inside the page: make it bigger, or end it exactly at the page edge |
| Jagged thin parts | make them thicker, or `Render::detail = .8f` |
| Small features vanish | camera closer, pitch 7 |
| Checkerboard buries a detail | change the paint so the detail is not at half ink |
| Patterns shimmer in the video | pitch 8 or more, do not scale the finished video down |
| Text unreadable on dots | put it on blank paper or on a solid bar |
