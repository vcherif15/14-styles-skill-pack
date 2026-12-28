---
name: spectral-radiography
description: Turns any topic, title, script or story into a colour X-ray film - no lamp and no shadows, every pixel adds up how much material the ray passes through, orange for soft things, blue-green for bone and shell, blue for metal, clean white behind - with real anatomy data for skeletons, voice-over timing and sound, rendered to MP4 by C++ code on the user's own computer. Also makes grey hospital film and a baggage scanner with belt, scan line and two views. Use it whenever someone asks for X-ray, x ray, radiograph, radiography, airport or baggage scanner look, see-through, "what is inside", CT look, a skeleton that moves, an exploded or peeled view, says /spectral-radiography, or wants one part of a longer video in this style, even if they only give a topic and the word X-ray.
---

# Spectral radiography

A lamp shows the outside of things. An X-ray shows what they are made of. This skill has no lamp and no shadow: for every pixel it follows one ray, adds up how many centimetres of each material lie in the way, and turns that sum into a picture. **Colour is material, brightness is thickness.** So the story is told by what is INSIDE.

You bring the user's own story into this look. The engine gives you true materials, closed forms, a real skeleton, a camera, type and sound. It contains no finished scenes on purpose: every picture is made new for this story. The torch in `starter/film.cpp` only shows how the calls work, so never put it in a user's film.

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
- **What is inside:** look at real radiographs, cutaway drawings, repair manuals and teardown photos of the main things (use image search if you have it, otherwise museum, manufacturer or anatomy pages) and write down every part with its name, its material, its size in centimetres and its wall thickness, and how it moves. For bodies and animals, find real scan data and its licence (`references/modelling.md`, section 4): never make up bones or organs. You will build from these notes in step 6, so "an old camera" is not enough; "folding camera, leather over a sheet steel box, glass lens in a brass tube, paper bellows, spring, two gears, film roll with a wooden core" is. If the subject is hard and you cannot see a picture of it, ask the user for one reference photo at stop 1. Mark notes that come from your own knowledge.

For an invented story, research the places, objects and clothes in it. Save everything in `research.md` with links. No web access: say so, use what the user gives you, and mark every fact that still needs a check.

### 3. Show the research and the concept — STOP 1
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, the facts with sources, the hook, the **inside idea**, the one part everyone should look for, and the exposure (colour, scanner or film). `references/story.md` explains how to find them.

The inside idea is what lifts this style above a filter: what is hidden in the thing, and why does it change how we see it? A repair, a stowaway, a missing part, a mechanism, a seed, a broken bone that healed, something empty that should be full. Work out the best concept fully and add two others in two lines each, with your recommendation.

Ask: does this concept work for you, or should I change something? Wait for the answer.

### 4. Write the shot plan — STOP 2
Fill in `assets/shotplan-template.md`: one row per shot with time, voice-over, picture, visual style, camera, what is revealed, words on screen, sound and assets. Pick the visual style of every section from `references/treatments.md` and give a reason in a few words. Offer an alternative for the two or three most important shots, so the user has a real choice. Describe every asset that must be built or found; section 2 of `references/modelling.md` says which way suits which subject. If a shot needs anatomy the skill does not bring, name the data set, its licence and who has to be credited. Give every caption its own start and end time.

If a section should be in another style (three.js, halftone, film noir and so on), write that style in its row. See "Mixing styles" below.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Wait.

### 5. Change what they ask
Edit the plan, show the changed rows, check that times and word counts still fit, and ask again. Repeat until they say yes to all of it. Do not start building while anything is open.

### 6. Build it
Read `references/engine.md` and `references/modelling.md` first, and `references/look.md` for the numbers. Work in centimetres: then the materials are right by themselves.
1. Check the computer: `bash tools/check_setup.sh` (Windows without bash: `powershell -ExecutionPolicy Bypass -File tools/check_setup.ps1`). If something is missing, show the install line and ask before you install.
2. Write `film.cpp` and `credits.md` in the project folder.
3. Build the hardest shot first, usually the main subject with all its parts. Set `Look::exposure` once until the thin parts show and the thick parts still have colour. If that picture convinces, the rest will. Render a still, **open it and look at it**, compare it with your research notes, fix it, look again. Expect three or more rounds for the main subject. A subject people cannot name within a second is not finished.
4. Add the other shots, then the type, then sound.
5. Run `film sheet`, `film passes` and `film check`, and go through `references/checks.md`.

Tell the user in a line how it is going when something is worth showing. Save the previous version before larger changes.

### 7. Three pictures — STOP 3
Set `film.preview` to a strong moment near the start, one in the middle and one at the end, run `film previews previews` (the folder must exist), look at them yourself first (no blinks, no half-finished moves, no accidental cuts), then show all three. Say how long the final render will take (time one still and multiply). Ask: do you approve these three, so I can make the final film? Wait.

After the yes: `film render out.mp4`. Then check the finished file, not only the code: take pictures out of the MP4 with ffmpeg, look at them, check length and loudness. Hand over the film, the captions file (`.srt`), `credits.md` and the sources, and say in two sentences what you made.

If they want changes after stop 3, fix, make the three pictures again, and ask again.

## Rules that protect the look

- No lamp, no shadow, no surface shine, no texture. A picture that needs light is not an X-ray.
- Colour means material and nothing else. Never paint a thing orange because it looks nice; give it the material it has, or change what it is made of. The three groups stay the same for the whole film.
- Real wall thickness. A bottle, a shell, a tin and a body are hollow. Solid blocks give flat patches and kill the look.
- Never invent anatomy, implants, diagnoses or contents. Bones and organs come from real data with a licence, facts from sources. This is a film look, not a medical picture: say so if a viewer could take it for one.
- One hero per shot on clean white, large, with air around it. If too many layers lie behind each other, take some away (`fade`, `only`, fewer copies).
- Everything moves a little, all the time: a slow turn, a walk, a mechanism, the scan line. Turning explains depth better than anything else here.
- The user's story, characters and brand come first. Do not copy an existing film, artwork, character, logo or living artist, and do not invent quotes or numbers. Do not use a real person's medical pictures without their written consent.

## Mixing styles
A long script can use several style skills, one per section. Give each section its own row and style in the shot plan, and keep the voice-over as one timeline. This skill renders only its own sections (`film render part2.mp4`), at the size and frame rate the other sections use. Load the other skill for its sections. If it is not installed, say so and offer the nearest look you can make here. Join the parts with ffmpeg: hard cuts between styles, on a word or a sound. Keep one thing the same across the join (a shape, a colour, a movement), so the change feels planned.

## Files
| Read | When |
|---|---|
| `references/story.md` | steps 3 to 5: hooks, structure, voice-over length, the inside idea |
| `references/treatments.md` | step 4: twelve visual styles inside radiography, with the calls to build them |
| `references/look.md` | steps 4 and 6: exposure, colours, materials, framing, movement |
| `references/engine.md` | step 6: every call, with short examples |
| `references/modelling.md` | steps 2 and 6: parts and wall thickness, real anatomy and its licences, skeletons that move, motion capture |
| `references/sound.md` | step 6: voice timing, effects, music, mixing |
| `references/checks.md` | steps 6 and 7: what to look for in the passes, and how to fix it |
| `starter/film.cpp` | step 6: a small working film to learn the calls |

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
