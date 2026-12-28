# Checks before the three pictures and before the final film

Run `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## In the passes
| Pass | Look for |
|---|---|
| Pieces (every one its own colour) | three sizes: one big, one middle, a few small. The main thing is one clear shape and nothing cuts through its best part |
| Height | at least three heights. Black everywhere means everything is glued flat, and the picture will look like a scan |
| Print without light | neighbours have different prints; one big dark area; one red |
| Light on white paper | wrinkles and torn edges show, no hard stripes on curled pieces |
| Shadows | all fall the same way; a soft one under flying pieces, a thin one under glued pieces; no shadow without a piece |
| Picture | the eye goes first to the right place |

## On the sheet
- Say the third meaning of every shot in one sentence with "is". Shots without a sentence need a better pair, or belong to the press photos.
- Can someone follow the story without sound?
- Do sizes and paper colours change from shot to shot? Two similar pictures in a row: change one.
- Is the best part of every main thing free: eyes, mouth, joint, word?
- First frame: something to see. Last frame: a picture, not an empty table.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source. That includes the small print in the newspapers.
- Every found picture is in `credits.md` with maker, year, link and licence. Place and year in the text belong to exactly this picture.
- Nobody real does or says something they did not do or say.
- Ransom letters readable at the size of a phone. Read every word on screen aloud.
- Text sits evenly inside its paper, nothing touches the edge.

## Movement and sound
- Render each join: `film render test.mp4 --from 5.5 --to 7.5 --scale .5`, then look at pictures from it.
- One thing moves at a time. Every movement has a reason that can be seen: a hand, a string, a wheel.
- Slaps, clicks and tears are on the same drawing as the picture.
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
| Looks like flat clip art | different `lift`, lamp lower (`high` 38), `Cut::wrinkle` 1.5, one ripped edge |
| Everything beige | a black strip behind the main thing, `contrast` before `press`, dark backdrop |
| Subject drowns in its background | plain red or dull paper behind it, border 9, background with bigger pitch |
| Grey mush instead of dots | pitch 5.5 or more, or the piece is shown smaller than it was made: make the `Pic` in its final size |
| Dots shimmer in the video | pitch 6 or more on moving pieces, do not scale the finished video down |
| Blurry in a close-up | `resolution() = 3;` before making its papers |
| White fringe or holes in a cut-out | smaller `tol`, `lasso` instead of `flood`, `clean(2, 90)` |
| A piece jumps up when another flies over it | put the flying piece last, `lift` over 30 |
| A corner sticks through the piece above | less `curl`, or `Cut::loose(.3f)` on the lower piece |
| Heavy shadow on the main thing | the piece above it is too high or too near: less `lift`, or move the lamp |
| A hinged piece looks bent or torn | hinge angles between 85 and 95 show only the edge: pass them quickly |
| Word hard to read | another seed for `ransom`, mood 1 or 2, or a `strip` |
| The rip shows a double picture | the shot before it ends in the middle of a move: let it rest first |
| Text unreadable on newspaper | lay a strip of plain paper under it |
| The program stops with a memory error | far too many big papers: make backgrounds with `resolution() = 1;` |
