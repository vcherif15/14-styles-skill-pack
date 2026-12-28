# Checks before the three pictures and before the final film

Run `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## In the passes
| Pass | Look for |
|---|---|
| Light path | thick is bright: the body is one clear mass, holes are darker, nothing has a hard step that is not in the real thing |
| Relief | bright and dark sides are the same way round everywhere; the outline is complete; the small parts are readable without colour |
| Dye 1, dye 2 | each dye is only where the real one goes; thick places are deeper, not one flat fill |
| Own colour, dark things | green only in chloroplasts, black only in bubbles, soot and pigment |
| Picture | the eye goes first to the right place; something is sharp, something is soft |

`check` and `passes` also say: *relief too hard*, *too much dye*, *hardly anything is in focus*.

## On the sheet
- Can someone follow the story without sound?
- Do sizes change from shot to shot? Two similar pictures in a row: change one.
- Is there open water around the subject in most shots?
- Does each dye mean the same thing in every shot? Does the bright edge always point to the same side?
- First frame: something to see. Last frame: a picture, not an empty page.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source.
- Every visible part has a name in `research.md`. Anything you cannot name comes out.
- The scale bar fits the real size of the subject. Magnified in time (slow motion, time lapse)? Say so on screen.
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
| Looks like plastic or a 3D render | lower `relief` (.6 to .8), softer dyes, more things out of focus, grains inside |
| Flat, like a drawing | raise `relief`, give the body real thickness, let parts lie at different z |
| Hills look like holes | `Optics::from` differs from the shot before; 135 (upper left) reads best |
| Everything the same pink | second dye missing, or the inner parts are thinner than the plasma around them |
| Black lumps | too much dye through a thick body: numbers per um times thickness should stay under about 1.5 |
| No outline | skin with its own path: `stuff::membrane()`, width .5 um or at least 2 page units |
| Edges glow white and black | too much path at a steep edge: thinner skin, lower path, `colour` .2 |
| An edge disappears | edges that run in the direction of `from` have no relief. That is real. Turn the subject a little |
| Hairs are a tangle | fewer, all in one wave: phase = place * .07, not random |
| Grains look sprinkled | jitter with `Slide::brown`, size after a power law, gather them near the nucleus |
| A thing pops while the focus moves | it changes z too fast; move z smoothly |
| Lines inside a turned form | use `Turned` or `solid::lathe`, start and end the outline on radius 0 |
| Shimmer in the video | grains under 1.5 page units; make them bigger or fewer |
| Slow | see `engine.md`, section 10 |
