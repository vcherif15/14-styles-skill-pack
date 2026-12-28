# Checks before the three pictures and before the final film

Run `film sheet`, `film passes <time>` for the main moment of every shot, and `film check`. Open the pictures. A check you did not look at is not a check.

## What `film check` says in this style
| Note | Meaning |
|---|---|
| nothing is really black | under 15 percent black. Fill light, haze or sky are too strong |
| too much fill | the darker half of the picture is grey |
| no bright place at all | the eye has nowhere to go |
| most of the picture is middle grey | the light has no direction |
| "face" is too dark to read | give the key a better angle, or drop the word face from `f.subject` when it should be a black shape |
| "face" is lit evenly | move the key to the side |
| leans more than 13 degrees | too much tilt |
Not every note is a mistake: a title card or a black pause may be black. Name the main thing of a shot with `f.subject(point, "face")`; `noir::portrait` does it for you.

## In the passes
| Pass | Look for |
|---|---|
| Clay | forms are right, nothing floats, feet touch the ground |
| Distance | green lies on the important thing |
| Zones | blue is black (25 to 70 percent, as one or two big shapes), yellow is the brightest place (one, on the important thing), little middle grey |
| Light only | one direction, sharp shadows |
| Fog | beams and layers, no even veil |

## On the sheet
- Can someone follow the story without sound?
- Do sizes change from shot to shot? Is there one picture of a detail, one of a face, one of a place?
- Does the lamp of a place stay where it was in the shot before?
- First frame: something to see, even if it is only a spark. Last frame: a picture, not an accident.

## Words and facts
- Every number, name, date and quote is in `research.md` with its source. Suspicion is called suspicion.
- Objects, clothes, cars and signs fit the year and the place.
- Invented names on signs, no real brands.
- Spelling the same everywhere. Read every word on screen aloud.

## Movement and sound
- Render each join: `film render test.mp4 --from 5.5 --to 7.5 --scale .5`, then look at pictures from it.
- Steps, doors and match are on the same frame as their sound.
- Voice clearly above music and effects.

## The finished file
```bash
ffprobe -v error -show_entries stream=codec_type,width,height,r_frame_rate:format=duration -of default=nw=1 out.mp4
ffmpeg -v error -y -i out.mp4 -vf "fps=1,scale=480:-1,tile=5x6" -frames:v 1 final_sheet.png
ffmpeg -hide_banner -i out.mp4 -af ebur128=peak=true -f null -      # aim: about -14 LUFS, peak under -1 dB
```
Dark pictures and grain suffer when a video site packs them: keep `--crf 16` or lower for the final file.

## Quick fixes
| Problem | Fix |
|---|---|
| Whole picture grey | `noir::night(f, .0005f)`, less haze, lower `look.exposure` |
| Person disappears | rim from behind, lighter wall behind, wet ground, not more key |
| Face burnt white | `f.look.exposure -= .4f`, or lamp power down when another lamp sets the brightness |
| Hard shadow looks soft | lamp radius smaller: `lamp.r = .01f` |
| Stripes too thin or too wide | number of slats in `noir::blinds`, or the angle of the beam |
| Brightness jumps when a lamp goes on | `look.automatic = false` and set `exposure` by hand |
| Specks or blotches in the haze | more samples (`f.samples = 24`), fewer lamps in the fog (`.noFog()`) |
| Hat hides the eyes | lamp lower, `head.nod` negative, or use it |
| Slow | `a.still = true`, `bodyDetail = 1`, fewer actors, `--draft` for framing |
