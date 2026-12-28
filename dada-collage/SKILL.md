---
name: dada-collage
description: Turns any topic, title, script or story into a Dada photomontage film of about 1920 - cut and torn newspaper photos, engravings, tickets and loose letters on real paper, lit by one lamp and moved in steps like a machine, with voice-over timing and sound, rendered to MP4 by C++ code on the user's own computer. Use it whenever someone asks for Dada, photomontage, collage or cut-out animation, torn paper, ransom-note letters, newspaper cuttings, stop-motion paper, a surreal mix of things that do not belong together, says /dada-collage, or wants one part of a longer video in this style, even if they only give a topic and the word collage.
---

# Dada collage

Around 1920 a group of artists cut newspapers to pieces and glued them together wrongly. A machine got a human eye, a head became a wheel. It looked like nonsense and said more than the newspaper did, because two things that do not belong together make a third meaning. This skill builds such pictures from real paper: pieces with thickness, torn white fibres, wrinkles and correct shadows, laid on a table under one lamp and moved like a machine.

You bring the user's own story into this look. The engine gives you papers, scissors, prints, letters, light, movement and sound. It contains no finished scenes on purpose: every picture is made new for this story. The teapot in `starter/film.cpp` only shows how the calls work, so never put it in a user's film.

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
Make a project folder where the user works, for example `my-film/`, with `previews/` and `assets/` inside. All files of the film go there. Leave the skill folder unchanged.

Search the web before you write anything, even if you know the topic. Collect three things:
- **Facts:** what happened or how it works, with numbers, dates and the source of each one. Prefer first-hand sources (museums, universities, the people involved). Two sources for anything surprising. Leave out what you cannot confirm, or mark it as disputed. Five to eight good facts are enough for 30 seconds; stop there.
- **What it looks like:** look at real photos and drawings of the main things and write down what makes them recognisable: proportions, parts and their names, materials, how they move. You will build or choose from these notes in step 6. If the subject is hard and you cannot see a picture of it, ask the user for one reference photo at stop 1. Mark notes that come from your own knowledge.
- **Pictures to cut up:** old photos and engravings that are free to use, with title, year, link and licence. `references/modelling.md`, section 3, lists the good archives. Real old pictures give this style its voice; things you cannot find are rendered in code.

For an invented story, research the places, objects and clothes in it. Save everything in `research.md` with links. No web access: say so, use what the user gives you, and mark every fact that still needs a check.

### 3. Show the research and the concept — STOP 1
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, the facts with sources, the hook, the **third meaning**, the one loud word, and the palette. `references/story.md` explains how to find them.

The third meaning is what lifts this style above a pile of cuttings: which two things from different worlds, put together, say what the film wants to say? A camera instead of a bird's head says "spy" without a word. If you can swap one of the two for something else and nothing changes, it is only decoration. Work out the best concept fully and add two others in two lines each, with your recommendation.

Ask: does this concept work for you, or should I change something? Wait for the answer.

### 4. Write the shot plan — STOP 2
Fill in `assets/shotplan-template.md`: one row per shot with time, voice-over, picture, visual style, camera, the two things and their third meaning, words on screen, sound and assets. Pick the visual style of every section from `references/treatments.md` and give a reason in a few words. Offer an alternative for the two or three most important shots, so the user has a real choice. Describe every asset that must be built or found; section 2 of `references/modelling.md` says which way suits which subject. Give every caption its own start and end time.

If a section should be in another style (three.js, risograph, film noir and so on), write that style in its row. See "Mixing styles" below.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Wait.

### 5. Change what they ask
Edit the plan, show the changed rows, check that times and word counts still fit, and ask again. Repeat until they say yes to all of it. Do not start building while anything is open.

### 6. Build it
Read `references/engine.md` and `references/modelling.md` first, and `references/look.md` for the numbers.
1. Check the computer: `bash tools/check_setup.sh` (Windows without bash: `powershell -ExecutionPolicy Bypass -File tools/check_setup.ps1`). If something is missing, show the install line and ask before you install.
2. Write `film.cpp` and `credits.md` in the project folder. Every downloaded picture goes into `credits.md` on the day you download it.
3. Build the most important combination first, large. If that picture convinces, the rest will. Render a still, **open it and look at it**, compare it with your research notes, fix it, look again. Expect three or more rounds. A combination people cannot name within a second ("a bird with a camera for a head") is not finished.
4. Add the other shots, then the letters, then sound.
5. Run `film sheet`, `film passes` and `film check`, and go through `references/checks.md`.

Tell the user in a line how it is going when something is worth showing. Save the previous version before larger changes.

### 7. Three pictures — STOP 3
Set `film.preview` to a strong moment near the start, one in the middle and one at the end, run `film previews previews` (the folder must exist), look at them yourself first (no blinks, no half-finished moves, no accidental cuts), then show all three. Say how long the final render will take (time one still and multiply). Ask: do you approve these three, so I can make the final film? Wait.

After the yes: `film render out.mp4`. Then check the finished file, not only the code: take pictures out of the MP4 with ffmpeg, look at them, check length and loudness. Hand over the film, the captions file (`.srt`), `credits.md` and the sources, and say in two sentences what you made. If they want changes after stop 3, fix, make the three pictures again, and ask again.

## Rules that protect the look
- Every combination says something about the topic. Nonsense without a reason is only untidy.
- One big thing per shot, and its best part stays free. Pieces go behind it or touch its edge; they never cover the eye, the face or the joke.
- Nothing matches: another scale, another paper, another way of printing. If two neighbours look alike, change one.
- It is paper, always. Thickness, white torn edges, one lamp, shadows between the layers. No glow, no gradient, no glass effects.
- Aged paper, black, one red, one or two dull colours. One loud word per shot.
- Movement in steps: hinges, wheels, pull tabs, hands that push. Things take turns. Only the camera glides.
- The user's story, characters and brand come first. Do not copy an existing artwork, film, character or logo. Do not invent quotes or numbers. Real people: only from pictures the user may use, and never in a picture that claims something false about them. Collage makes false scenes very easily, so ask yourself what a stranger would believe.

## Mixing styles
A long script can use several style skills, one per section. Give each section its own row and style in the shot plan, and keep the voice-over as one timeline. This skill renders only its own sections (`film render part2.mp4`), at the size and frame rate the other sections use. Load the other skill for its sections. If it is not installed, say so and offer the nearest look you can make here. Join the parts with ffmpeg: hard cuts between styles, on a word or a sound. Keep one thing the same across the join (a shape, a colour, a movement), so the change feels planned.

## Files
`references/`: `story.md` (steps 3 to 5: hooks, structure, voice-over length, the third meaning) · `treatments.md` (step 4: twelve visual styles inside collage, with the calls to build them) · `look.md` (steps 4 and 6: paper, prints, light, colour, type, framing, movement in numbers) · `engine.md` (step 6: every call, with short examples) · `modelling.md` (step 6: finding pictures, cutting them out, rendering subjects, people) · `sound.md` (step 6: voice timing, effects, music, mixing) · `checks.md` (steps 6 and 7: what to look for and how to fix it). `starter/film.cpp` is a small working film to learn the calls.

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
