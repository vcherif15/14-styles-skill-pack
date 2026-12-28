# Checks before the three pictures and before the final film

Run `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## What `film check` says in this style
| Note | Meaning |
|---|---|
| glass and reaction come almost together | from the times you gave to `lg::prepare`. Keep half a second or more between them |
| no bright edge or highlight | glass needs a narrow lamp behind it at the side, or a bright wall |
| background and glass have the same brightness | choose dark field or bright field |
| pieces cover the picture many times | long render: fewer pieces, `Flight::hold`, nearer frame |
| very noisy before cleaning | `f.samples = 24` or 32, no tiny lamps behind glass |
Not every note is a mistake, but look at each one.

## In the passes
| Pass | Look for |
|---|---|
| Clay | forms of the pieces, nothing floats before the hit, pieces do not stick in each other |
| Distance | green lies on the hit or on the face, not between them |
| Light only | bright lines at edges, one clear direction |
| Before cleaning | even noise. Single white specks: light through glass that is hard to find |
| Finished | the eye goes first to the hit, then along the flight |

## On the sheet
- Is it clear what comes first, what second, what third?
- Is there a calm picture before and after the break?
- Do the lamps stay where they were from shot to shot?
- Does the pane or vessel have the same pieces in all shots (same `static`, same seed)?
- First frame: something to see. Last frame: a picture, not leftovers.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source. Suspicion is called suspicion.
- How slow is it? If you say "a thousandth of a second", it is one. Animations of real accidents are marked as animation.
- No real brands on bottles and glasses.
- Spelling the same everywhere. Read every word on screen aloud.

## Movement and sound
- Render each join: `film render test.mp4 --from 5.5 --to 7.5 --scale .5`, then look at pictures from it.
- The tick of the hit is on the frame of the hit. `slow.when(0)` is that second.
- Voice clearly above music and effects.

## The finished file
```bash
ffprobe -v error -show_entries stream=codec_type,width,height,r_frame_rate:format=duration -of default=nw=1 out.mp4
ffmpeg -v error -y -i out.mp4 -vf "fps=1,scale=480:-1,tile=5x6" -frames:v 1 final_sheet.png
ffmpeg -hide_banner -i out.mp4 -af ebur128=peak=true -f null -      # aim: about -14 LUFS, peak under -1 dB
```
Many small sparks suffer when a video site packs them: keep `--crf 16` or lower for the final file.

## Quick fixes
| Problem | Fix |
|---|---|
| Glass looks black | the lamps are not seen in it: lamps further back or bigger, weak light in the background |
| A white block in the glass | a lamp is seen through it: `apart` bigger, or move the camera |
| Liquid has no colour | `depth` in `drinkOf` smaller; keep the liquid a hair away from the wall (`filling` does it) |
| Black patches inside glass | a wall without thickness, or the outline is not closed on the axis |
| Pieces jump at the hit | `Flight::hit` is not the hit of the pane or vessel |
| Everything flies away at once | bigger `wait`, smaller `reach`, smaller `spread` |
| Freezes in slow motion | `rate` too small for this part, or cut to another shot |
| Pictures take minutes | see `engine.md`, section 15 |
| White specks | `f.samples = 32`, lamp size bigger, no `spread` |
| Painted picture boils | `hold` 4 to 6, `detail` bigger |
| Painted face loses its eyes | `Brush::fine()`, camera nearer, more light on the eyes |
