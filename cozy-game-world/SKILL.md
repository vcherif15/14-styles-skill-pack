---
name: cozy-game-world
description: Turns any topic, place, script or story into a cozy 3D game world made in code with three.js - a slow walk through a warm, lived-in place at blue hour or golden hour, with lamps, mist, water, plants and small life. Delivers one web page that opens with a double click and works offline, plus an MP4 with sound filmed from it on the user's own computer. The camera walk is approved in a grey version first, colour comes after. Use it whenever someone asks for a cozy world, a game world or walking-simulator look, a three.js scene or walk, a 3D village, street, garden, harbour or room to walk through, blue hour with lamps, a 3D environment for a video, says /cozy-game-world, or wants one part of a longer video in this style, even if they only name a place and the word cozy.
---

# Cozy game world

A place feels cozy when someone walks through it slowly and it seems to have been lived in before they came. So this skill starts with the walk, not with the colours. First the world is built in plain grey with one light, and the camera walks through it. When that walk is good, materials and light come in, and small life last. A bad walk cannot be saved by pretty colours, and a good one is already pleasant in grey.

You bring the user's own story and place into this look. The kit gives you building parts, plants, animals, weather, light, a camera walk, sound and a recorder. It contains no finished places on purpose: every world is made new for this story. The corner in `starter/world.js` only shows how the calls work, so never put it in a user's film.

## The seven steps

Work through them in order. There are three stops. At a stop, show the work, ask one clear question, and end your turn. The stops exist because worlds cost time to make and the story belongs to the user: a wrong guess is cheap to fix in a plan and expensive to fix in a film. If the user says "skip the questions", you may join stop 1 and stop 2 into one, but always keep stop 3, since it comes right before the long render.

### 1. Ask for the topic
If the user has not named one, ask only this: what is the topic, title, story or place? Then ask the rest together in one go (use a question card if you have one), with these defaults ready:
- Length: 10, 20, 30 or 60 seconds, or longer. Default 20.
- Voice: their own recording, an AI voice they have, or no voice (captions or only sound). Default only sound.
- Shape: 16:9, 9:16 or 1:1. Default 16:9.
- Time of day: blue hour, golden hour, sunset, dawn, snowy dusk, night, grey day. Default blue hour.
- Who is it for? And should they get the web page, the MP4, or both? Default both.
- Only one part of a longer video? Then ask which part, and which styles the other parts have.

Skip whatever they already told you.

### 2. Research it
Make a project folder where the user works, for example `my-world/`, with `previews/` and `assets/` inside. All files of the film go there. Leave the skill folder unchanged.

Search the web before you write anything, even if you know the place. Collect two things:
- **Facts:** what happens there or how it works, with numbers, dates and the source of each one. Prefer first-hand sources (museums, universities, the people who live there). Two sources for anything surprising. Leave out what you cannot confirm, or mark it as disputed.
- **What it looks like:** look at real photos and plans (image search if you have it, otherwise heritage, architecture and travel pages) and write down what makes the place recognisable: how wide a street or room is, wall thickness, roof pitch and cover, window form, what carries the roof, colours, ground, plants that grow there, clothes, what people do at that hour. You will build from these notes in step 6, so "an old village house" is not enough; "stone house, 7 x 5 m, slate roof at 50 degrees, chimneys on both gables, blue shutters, granite frames" is. If the subject is hard and you cannot see a picture of it, ask the user for one reference photo at stop 1. Mark notes that come from your own knowledge.

Save everything in `research.md` with links. No web access: say so, use what the user gives you, and mark every fact that still needs a check.

### 3. Show the research and the concept — STOP 1
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, the facts with sources, the hook, the **walk idea**, the one warm place, and the time of day. `references/story.md` explains how to find them.

The walk idea is what lifts this style above a nice picture: who is walking, what do they want to see, and what does the walk find at the end? Work out the best concept fully and add two others in two lines each, with your recommendation.

Ask: does this concept work for you, or should I change something? Wait for the answer.

### 4. Write the shot plan — STOP 2
Fill in `assets/shotplan-template.md`: the walk as a table of places with time, height, what the visitor looks at and why; one row per section with voice-over, picture, visual style, light, life, words on screen and sound; and a small plan of the place from above. Pick the visual style of every section from `references/treatments.md` and give a reason in a few words. Offer an alternative for the two or three most important moments, so the user has a real choice. Describe every asset that must be built or found; section 2 of `references/modelling.md` says which way suits which subject. Give every caption its own start and end time.

If a section should be in another style (halftone, risograph, film noir and so on), write that style in its row. See "Mixing styles" below.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Wait.

### 5. Change what they ask
Edit the plan, show the changed rows, check that times and distances still fit, and ask again. Repeat until they say yes to all of it. Do not start building while anything is open.

### 6. Build it
Read `references/engine.md` and `references/modelling.md` first, and `references/look.md` for the numbers. Check the computer: `bash tools/check_setup.sh` (Windows without bash: `powershell -ExecutionPolicy Bypass -File tools/check_setup.ps1`). If something is missing, show the install line and ask before you install. Write `world.js` and `credits.md` in the project folder.

**A. Grey.** Ground, big forms, walk. No plants, no detail, no colour work. Run `walk`: it makes a small grey film and a map from above. Look at both, fix the walk, then **show them to the user as a quick look** and ask one thing: is this the walk you want? Wait for the yes. This comes here and not in the shot plan, because a walk has to be seen moving, and it comes before the colour, because moving a camera now costs a minute and later a day.
**B. Materials and light.** Build the hardest thing on the walk first. Then materials, lamps, `bake` for the bounced light. Render a still, **open it and look at it**, compare it with your research notes, fix it, look again. Expect three or more rounds.
**C. Life and finishing.** Plants, wind, animals, smoke, people from behind, small things that somebody left there, then words, then sound.

Run `sheet`, `passes` and `check` after B and after C, and go through `references/checks.md`. Tell the user in a line how it is going when something is worth showing. Save the previous version before larger changes.

### 7. Three pictures — STOP 3
Set `w.preview` to a strong moment near the start, one in the middle and one at the end, run `previews`, look at them yourself first, then show all three. Say how long the final render will take (`render --from 0 --to 1` tells the time per picture). Ask: do you approve these three, so I can make the final film? Wait.

After the yes: `build` for the web page and `render` for the MP4. Then check the finished files, not only the code: open the page, take pictures out of the MP4 with ffmpeg, look at them, check length and loudness. Hand over the page, the film, the captions file (`.srt`), `credits.md` and the sources, and say in two sentences what you made.

If they want changes after stop 3, fix, make the three pictures again, and ask again.

## Rules that protect the look

- Camera first, colour later. If the walk changes after step B, go back to grey.
- Warm against cool: the sky and its shadows are cool, lamps and windows are warm. Leave cool places dark, or the lamps mean nothing.
- One warm place pulls the visitor through the picture. All other lamps are weaker.
- Foreground, middle ground, background in every picture: something close and dark, the subject, something far in the mist.
- Head height and walking speed of a real person, 0.4 to 1.0 metres per second. Nobody floats, except in a section that says so.
- Everything moves a little: leaves, cloth, water, smoke, one animal. Nothing repeats on the beat.
- The user's story, characters and brand come first. Do not copy an existing film, game, character, logo or living artist, and do not invent quotes or numbers. Build a culture from research, not from clichés, and show its people with respect.

## Mixing styles
A long script can use several style skills, one per section. Give each section its own row and style in the shot plan, and keep the voice-over as one timeline. This skill renders only its own sections (`render world.js part2.mp4`), at the size and frame rate the other sections use (`page` and `fps` in `new World`). Load the other skill for its sections. If it is not installed, say so and offer the nearest look you can make here. Join the parts with ffmpeg: hard cuts between styles, on a word or a sound. Keep one thing the same across the join (a shape, a colour, a movement), so the change feels planned.

## Files
| Read | When |
|---|---|
| `references/story.md` | steps 3 to 5: hooks, structure, voice-over length, the walk idea |
| `references/treatments.md` | step 4: thirteen visual styles inside a cozy world, with the calls to build them |
| `references/look.md` | steps 4 and 6: camera, light, lamps, mist, colour, life, in numbers |
| `references/engine.md` | step 6: the commands and every call, with short examples |
| `references/modelling.md` | step 6: how to build a place people recognise, plants, people, free 3D models |
| `references/sound.md` | step 6: voice timing, effects, music, mixing |
| `references/checks.md` | steps 6 and 7: what to look for in the passes, and how to fix it |
| `starter/world.js` | step 6: a small working corner to learn the calls |

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
