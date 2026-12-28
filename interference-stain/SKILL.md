---
name: interference-stain
description: Turns any topic, title, script or story about tiny things into a film that looks like a living slide under an interference contrast microscope (DIC, Nomarski) - light comes from behind through the body, edges look raised with one bright and one dark side, two real dyes, cream background, a thin plane of focus, scale bar and slide label - with voice-over timing and sound, rendered to MP4 by C++ code on the user's own computer. Use it whenever someone asks for a microscope look, micrograph, DIC, Nomarski, stained slide, histology look, cells, bacteria, pond life, plankton, tissue, pollen, diatoms, cell division or crystals growing, says /interference-stain, or wants one part of a longer video in this style, even if they only give a topic and the word microscope.
---

# Interference stain

In a microscope the lamp stands behind the thing. Light goes through it into your eye. Thick parts swallow more dye and look darker, thin parts stay pale, and an old optical trick (two rays that pass a hair apart) makes every slope of thickness bright on one side and dark on the other. Nothing is lit from the front. **Thickness and dye tell everything.**

You bring the user's own story into this look. The engine gives you true optics, dyes with their real colours, closed forms, threads, hairs that beat, tissue, focus, type and sound. It contains no finished scenes on purpose: every picture is made new for this story. The plain cell in `starter/film.cpp` only shows how the calls work, so never put it in a user's film.

## The seven steps

Work through them in order. There are three stops. At a stop, show the work, ask one clear question, and end your turn. The stops exist because pictures cost time to make and the story belongs to the user: a wrong guess is cheap to fix in a plan and expensive to fix in a film. If the user says "skip the questions", you may join stop 1 and stop 2 into one, but always keep stop 3, since it comes right before the long render.

### 1. Ask for the topic
If the user has not named one, ask only this: what is the topic, title or story? Then ask the rest together in one go (use a question card if you have one), with these defaults ready:
- Length: 15, 30 or 60 seconds, or longer. Default 30.
- Voice: their own recording, an AI voice they have, or no voice (captions only). Default captions only.
- Shape: 16:9, 9:16 or 1:1. Default 16:9.
- Who is it for?
- Only one part of a longer video? Then ask which part, and which styles the other parts have.

Skip whatever they already told you.

### 2. Research it
Make a project folder where the user works, for example `my-film/`, with `previews/` inside. All files of the film go there. Leave the skill folder unchanged.

Search the web before you write anything, even if you know the topic. Collect two things:
- **Facts:** what happened or how it works, with numbers, dates and the source of each one. Prefer first-hand sources (museums, universities, the people involved). Two sources for anything surprising. Leave out what you cannot confirm, or mark it as disputed. Five to eight good facts are enough for 30 seconds; stop there.
- **What it really looks like:** look at three or more real micrographs of the main things, best in interference contrast, and one labelled drawing (use image search if you have it, otherwise university, museum and species pages). Write down the exact species or tissue, every part that is visible with its name and size in micrometres, what is NOT there, which dye goes where, how it moves and how fast. `references/modelling.md`, section 1, has the list of questions. Biology must be right: a wrong organ is a mistake, not a style. You will build from these notes in step 6, so "a slipper animalcule" is not enough; "Paramecium, 200 um long, slipper shape, cilia 10 um all over, groove on one side, two star-shaped vacuoles that fill and empty in turn, large bean-shaped nucleus, brown food balls that move in a circle" is. If the subject is hard and you cannot see a picture of it, ask the user for one reference photo at stop 1. Mark notes that come from your own knowledge.

For an invented story, research the places, objects and clothes in it. Save everything in `research.md` with links. No web access: say so, use what the user gives you, and mark every fact that still needs a check.

### 3. Show the research and the concept — STOP 1
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, the facts with sources, the hook, the **window idea**, the two dyes and what each one means. `references/story.md` explains how to find them.

The window idea is what lifts this style above a filter: everything here is transparent, so what can we see *through* the wall while it happens? A meal inside the eater, a daughter inside the mother, a heartbeat, a dye that finds its target, a wall that lets one thing pass and stops another. Work out the best concept fully and add two others in two lines each, with your recommendation.

Ask: does this concept work for you, or should I change something? Wait for the answer.

### 4. Write the shot plan — STOP 2
Fill in `assets/shotplan-template.md`: one row per shot with time, voice-over, picture, visual style, camera, where the focus lies, which dye shows what, words on screen, sound and assets. Pick the visual style of every section from `references/treatments.md` and give a reason in a few words. Offer an alternative for the two or three most important shots, so the user has a real choice. Describe every asset that must be built or found; section 2 of `references/modelling.md` says which way suits which subject.

**Every note needs a place and a moment.** "The bubble" can mean five things on a slide full of round things. In the plan and in every change, write where (which part of the body, which side of the picture) and when (second, or on which word). If a wish of the user does not say it, ask once, or decide it yourself, write your decision into the plan and point it out. Give every caption its own start and end time.

If a section should be in another style (three.js, halftone, film noir and so on), write that style in its row. See "Mixing styles" below.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Wait.

### 5. Change what they ask
Edit the plan, add the missing where and when, show the changed rows, check that times and word counts still fit, and ask again. Repeat until they say yes to all of it. Do not start building while anything is open.

### 6. Build it
Read `references/engine.md` and `references/modelling.md` first, and `references/look.md` for the numbers. Work in micrometres: then the scale bar is true.
1. Check the computer: `bash tools/check_setup.sh` (Windows without bash: `powershell -ExecutionPolicy Bypass -File tools/check_setup.ps1`). If something is missing, show the install line and ask before you install.
2. Write `film.cpp` and `credits.md` in the project folder.
3. Build the hardest shot first, usually the main subject in close-up. First only its outline and skin, then the big inner parts, then grains and hairs. If that picture convinces, the rest will. Render a still, **open it and look at it**, compare it with your research notes, fix it, look again. Expect three or more rounds for the main subject. A subject people cannot name within a second is not finished.
4. Add the other shots, then the type, then sound.
5. Run `film sheet`, `film passes` and `film check`, and go through `references/checks.md`.

Tell the user in a line how it is going when something is worth showing. Save the previous version before larger changes.

### 7. Three pictures — STOP 3
Set `film.preview` to a strong moment near the start, one in the middle and one at the end, run `film previews previews` (the folder must exist), look at them yourself first (no blinks, no half-finished moves, no accidental cuts), then show all three. Say how long the final render will take (time one still and multiply). Ask: do you approve these three, so I can make the final film? Wait.

After the yes: `film render out.mp4`. Then check the finished file, not only the code: take pictures out of the MP4 with ffmpeg, look at them, check length and loudness. Hand over the film, the captions file (`.srt`), `credits.md` and the sources, and say in two sentences what you made.

If they want changes after stop 3, fix, make the three pictures again, and ask again.

## Rules that protect the look

- The light comes from behind. No lamp, no highlight on a surface, no cast shadow. What looks raised is only the slope of the thickness.
- The bright edge points to the same side in the whole film (`Optics::from`). If one shot differs, hills become holes.
- Two dyes, each with one meaning, the same in every shot. Own colours of the living thing (green, orange) are allowed if it really has them. Background stays cream.
- A thin plane of focus. Something in front and something behind is always soft, or the picture looks like a drawing.
- True sizes. One scale bar per scene, and it must be right.
- Biology first. No invented organs, no smiling cells, no faces. Leave out what you could not find in a source, and say so in the plan. Things a microscope cannot show (single proteins, DNA letters, viruses in this light) need another style or a clear label "drawing, not to scale".
- Everything moves a little, all the time: grains jitter, water drifts, the focus breathes. Living things move in their own way and speed.
- The user's story and brand come first. Do not copy an existing film, artwork, micrograph, character or logo, and do not invent quotes, numbers or medical claims.

## Mixing styles
A long script can use several style skills, one per section. Give each section its own row and style in the shot plan, and keep the voice-over as one timeline. This skill renders only its own sections (`film render part2.mp4`), at the size and frame rate the other sections use. Load the other skill for its sections. If it is not installed, say so and offer the nearest look you can make here. Join the parts with ffmpeg: hard cuts between styles, on a word or a sound. Keep one thing the same across the join (a shape, a colour, a movement), so the change feels planned.

## Files
| Read | When |
|---|---|
| `references/story.md` | steps 3 to 5: hooks, structure, voice-over length, the window idea |
| `references/treatments.md` | step 4: twelve visual styles under the microscope, with the calls to build them |
| `references/look.md` | steps 4 and 6: optics, dyes, focus, background, framing, movement |
| `references/engine.md` | step 6: every call, with short examples |
| `references/modelling.md` | steps 2 and 6: research questions, sizes, which dye goes where, how to build cells, hairs, tissue |
| `references/sound.md` | step 6: voice timing, effects, music, mixing |
| `references/checks.md` | steps 6 and 7: what to look for in the passes, and how to fix it |
| `starter/film.cpp` | step 6: a small working film to learn the calls |

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
