# Joining the parts

`tools/join.cpp` turns the finished parts into one film. It needs ffmpeg and a C++ compiler, the same two things the style skills use. Build it once per project:

```
bash <skill>/tools/build.sh join                                   # macOS, Linux, Git Bash
powershell -ExecutionPolicy Bypass -File <skill>\tools\build.ps1 join.exe   # Windows without bash
```

If there is no compiler (a film made only of three.js parts), write the ffmpeg commands by hand: the last section shows them.

## film.txt
One line per thing, from top to bottom. Paths are relative to `film.txt`. Lines that start with `#` are notes.

```
size 1920x1080
fps 24
out my-film.mp4

part parts/01-halftone/part.mp4
join cut
part parts/02-noir/part.mp4
join dissolve 0.5
part parts/03-xray/part.mp4 2.0 14.5      # use only second 2.0 to 14.5 of this file
join dip 0.4
part parts/04-surreal/part.mp4 gain -2    # this part 2 dB quieter

voice voice.wav 0.0                        # one narration over everything, start time
music music.wav 0.0 -14                    # start time, how far under the voice in dB; it goes down more while someone speaks
hit sounds/thud.wav 14.5 -6                # a sound exactly on a join
loudness -14                               # YouTube level
```

A `dissolve` and a `dip` use up time: two parts of 10 s with a dissolve of 0.5 s give 19.5 s. `join check` prints where every part really starts, so set the voice after that, not before.

## Commands
| Command | What it does |
|---|---|
| `join check film.txt` | sizes, pictures per second, lengths, start time of every part, sound present, missing files |
| `join draft film.txt` | small fast film (640 wide) to watch the order and the joins |
| `join sheet film.txt sheet.png` | the last pictures of A and the first pictures of B for every join, side by side |
| `join render film.txt` | the final film: H.264, high quality, AAC sound, loudness set in two passes |

If every part has an `.srt` with the same name next to it, `render` also writes one `.srt` for the whole film with the times moved.

## Sound across the parts
- Each part brings its own effects. Keep their music off and lay one piece of music over the film here, or the music restarts at every join.
- The joiner brings all parts to the same loudness first, so a loud part does not jump out. `gain` changes one part on purpose.
- Let a sound of the next part start 0.2 to 0.5 s before its picture when the join is soft. For a hard cut, put one short hit exactly on it, or nothing at all. Silence for half a second before a big change is stronger than any effect.
- The voice always wins. The joiner sets it to one level and pushes everything else down while someone speaks. If a word is still hard to hear, lower the music by 4 dB or that part with `gain`.

## Check the finished film
1. `join sheet`: is something moving on both sides of every cut? Is the thread in the same place?
2. Length equals the plan. The last line of the voice is not cut off.
3. Listen once, or measure: about -14 LUFS, peak below -1 dB. No click at a join.
4. Take one picture out of every part of the final MP4 and look at them in one row. One film?

## By hand
```
ffmpeg -i a.mp4 -i b.mp4 -filter_complex "[0:v]fps=24,scale=1920:1080,setsar=1,format=yuv420p[a];[1:v]fps=24,scale=1920:1080,setsar=1,format=yuv420p[b];[a][b]xfade=transition=fade:duration=0.5:offset=9.5[v];[0:a][1:a]acrossfade=d=0.5[s]" -map "[v]" -map "[s]" -c:v libx264 -crf 15 -preset slow -c:a aac -b:a 320k out.mp4
```
