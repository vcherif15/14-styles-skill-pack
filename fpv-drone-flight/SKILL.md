---
name: fpv-drone-flight
description: Turns any topic, title, script or story into one continuous FPV drone flight without a cut - it starts low above the ground, dives through openings, leans into every turn, rushes past things at arm's length and ends on a big reveal, with fog, light shafts, wet ground and warm lamps, path traced to MP4 by C++ code on the user's own computer. Use it whenever someone asks for FPV, drone shot, fly-through, one-take, single continuous shot, no cuts, flying camera, camera ride through a city, forest, canyon, cave, ruin, factory or ship, a "video game trailer" flight, a flight through the inside of something, says /fpv-drone-flight, or wants one part of a longer video in this style, even if they only give a topic and the word drone.
---

# FPV drone flight

One camera, one world, one breath. A cut would tell people that a film is made; without one they are there. The feeling comes from three things: something close to the lens rushes by, the horizon leans in the turns, and the speed changes. Beauty comes later. That is why this skill flies through a grey world first, lets the user approve the flight, and only then builds the world, the light and the life around it.

You bring the user's own story into this look. The engine gives you true light, a flight that behaves like a real racing drone, a map from above, a collision check, and builders for seven kinds of world that keep the way free. It contains no finished scenes on purpose: every picture is made new for this story. The posts and gates in `starter/film.cpp` only show how the calls work, so never put them in a user's film.

## The seven steps

Work through them in order. There are three stops. At a stop, show the work, ask one clear question, and end your turn. The stops exist because pictures cost time to make and the story belongs to the user: a wrong guess is cheap to fix in a plan and expensive to fix in a film. If the user says "skip the questions", you may join stop 1 and stop 2 into one, but always keep stop 3, since it comes right before the long render.

### 1. Ask for the topic
If the user has not named one, ask only this: what is the topic, title or story? Then ask the rest together in one go (use a question card if you have one), with these defaults ready:
- Length: 10, 20 or 40 seconds. Default 20. This is the heaviest style, every second is 24 pictures of a large world.
- Voice: their own recording, an AI voice they have, or no voice (music and wind only). Default no voice.
- Shape: 16:9, 9:16 or 1:1. Default 16:9.
- Who is it for?
- Only one part of a longer video? Then ask which part, and which styles the other parts have.

Skip whatever they already told you.

### 2. Research it
Make a project folder where the user works, for example `my-film/`, with `previews/` inside. All files of the film go there. Leave the skill folder unchanged.

Search the web before you write anything, even if you know the topic. Collect two things:
- **Facts:** what happened or how it works, with numbers, dates and the source of each one. Prefer first-hand sources (museums, universities, the people involved). Two sources for anything surprising. Leave out what you cannot confirm, or mark it as disputed. Five to eight good facts are enough for 30 seconds; stop there.
- **What the world looks like:** real photos and maps of the place, or of places like it. Write down what makes it recognisable: heights and widths in metres, materials, how wet and overgrown it is, where people have put lamps, what hangs across the way, which holes a drone could fit through. Look for the one view that takes your breath away: that is your ending. If you cannot see a picture of it, ask the user for one reference photo at stop 1. Mark notes that come from your own knowledge.

For an invented story, research the places, objects and clothes in it. Save everything in `research.md` with links. No web access: say so, use what the user gives you, and mark every fact that still needs a check.

### 3. Show the research and the concept — STOP 1
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, the facts with sources, the **ending**, the **line** (start, openings, ending in one sentence) and the air (hour, weather, lamps). `references/story.md` explains how to find them.

The ending is what lifts this style above a ride: the whole flight is a question, and the last picture is the answer. Find the reveal first, then the smallest, lowest, darkest place from which nobody could guess it, and then the way between them. What does the topic hide, and what must we pass through to see it? Work out the best concept fully and add two others in two lines each, with your recommendation.

Ask: does this concept work for you, or should I change something? Wait for the answer.

### 4. Write the shot plan — STOP 2
Fill in `assets/shotplan-template.md`: one row per **stretch** of the one flight with time, voice-over, picture, visual style, height, speed, bank and opening, what passes close to the lens, light, sound and assets. Pick the visual style of every stretch from `references/treatments.md` and give a reason in a few words. Offer an alternative for the start and for the ending, so the user has a real choice. Describe every asset that must be built or found; section 2 of `references/modelling.md` says which way suits which subject.

Voice-over, if there is one, gets few words: one line at the start, silence through the openings, one line on the reveal, each with its start and end time. If a section should be in another style (halftone, film noir and so on), write that style in its row. See "Mixing styles" below.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Also tell them that they will see a grey flight before anything is painted. Wait.

### 5. Change what they ask
Edit the plan, show the changed rows, check that times and word counts still fit, and ask again. Repeat until they say yes to all of it. Do not start building while anything is open.

### 6. Build it
Read `references/engine.md` and `references/modelling.md` first, and `references/look.md` for the numbers.
1. Check the computer: `bash tools/check_setup.sh` (Windows without bash: `powershell -ExecutionPolicy Bypass -File tools/check_setup.ps1`). If something is missing, show the install line and ask before you install.
2. **Grey flight.** Write `film.cpp` and `credits.md` in the project folder: the flight and the big forms of the world, nothing else. `film map map.png` shows the way from above with speed, height, bank and free space. `film check` finds collisions, empty stretches and jumps. Repair both until they are clean, then `film render grey.mp4 --grey` (minutes, not hours).
3. **Show the grey flight and the map, and ask: does the flight feel right? Where is it too slow, too fast, too long?** The seconds are written in the picture, so notes can say where. Wait for the yes. Moving a wall now costs a minute; later it costs a night. This question belongs to stop 2: no paint before the flight is approved.
4. **World**, from the start to the ending: true materials, what stands close to the way, the ending itself. Look at a still every two seconds of flight (`film still 6 a.png --draft`), **open it and look at it**, fix it, look again.
5. **Light**: fog with an end above, low sun or lamps, wet ground. **Life**: drifting leaves, birds, a lamp that swings, water that runs. Then sound.
6. Run `film sheet sheet.png --per 8`, `film passes` and `film check`, and go through `references/checks.md`.

Tell the user in a line how it is going when something is worth showing. Save the previous version before larger changes.

### 7. Three pictures — STOP 3
Set `film.preview` to a low, fast moment near the start, the moment inside an opening, and the reveal. Run `film previews previews`, look at them yourself first (nothing cut by the lens, no empty half), then show all three together with one second of the real film in full quality (`film render test.mp4 --from 6 --to 7`), because movement cannot be judged in stills. Say how long the final render will take (time one still and multiply; a pause is possible, the same command goes on where it stopped). Ask: do you approve these three, so I can make the final film? Wait.

After the yes: `film render out.mp4`. Then check the finished file, not only the code: take pictures out of the MP4 with ffmpeg, look at them, check length and loudness. Hand over the film, the captions file (`.srt`), `credits.md` and the sources, and say in two sentences what you made. If they want changes, fix, make the three pictures again, and ask again.

## Rules that protect the look

- One flight, no cut, no dissolve, no hidden trick that people can see. If a place cannot be reached by flying, it is not in this film.
- Low and close. Start half a metre above the ground. Something passes within an arm's length at least every five seconds.
- Through something: one to four openings, 1.5 to 4 metres wide. Slow before, fast after.
- The camera leans into every turn and never slides sideways. The horizon is level again at the ending.
- The ending is the largest, brightest and calmest picture. The flight slows down for it and people get two to three seconds to look.
- Air you can see: fog gives depth, one strong light gives direction, wet ground doubles the light, warm lamps stand against cool air.
- The user's story, characters and brand come first. Do not copy an existing film, game, character, logo or living artist, and do not invent quotes or numbers. Real people: only with material the user supplies, and never in a false scene.

## Mixing styles
A long script can use several style skills, one per section. Give each section its own row and style in the shot plan, and keep the voice-over as one timeline. This skill renders only its own section (`film render part2.mp4`); one flight is one section, at the size and frame rate the other sections use. Load the other skill for its sections. If it is not installed, say so and offer the nearest look you can make here. Join the parts with ffmpeg: hard cuts between styles, on a word or a sound, best in the dark moment inside an opening. Keep one thing the same across the join (a shape, a colour, a movement), so the change feels planned.

## Files
| Read | When |
|---|---|
| `references/story.md` | steps 3 to 5: ending first, shapes for a flight, speed as music, voice-over |
| `references/treatments.md` | step 4: twelve stretches a flight can be made of, with the calls to build them |
| `references/look.md` | steps 4 and 6: speed, height, bank, lens, near things, fog, light, wetness |
| `references/engine.md` | step 6: every call, with short examples |
| `references/modelling.md` | step 6: how to build a big world that stays quick, near things, the ending, free 3D models |
| `references/sound.md` | step 6: wind and motors that follow the flight, rushes, space, music |
| `references/checks.md` | steps 6 and 7: what to look for, and how to fix it |
| `starter/film.cpp` | step 6: a small working film to learn the calls |

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
