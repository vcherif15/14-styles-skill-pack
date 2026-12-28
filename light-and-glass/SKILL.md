---
name: light-and-glass
description: Turns any topic, title, script or story into a film about one moment in slow motion, seen through or in glass, water or ice - a pane that cracks, a glass that bursts, a splash, rain on a window, crystals with rainbow edges - where light bends through every piece and the glass breaks first while the reaction comes after, plus a bonus finish that repaints the same pictures in oil with strokes that follow the forms. With voice-over timing and sound, path traced and rendered to MP4 by C++ code on the user's own computer. Use it whenever someone asks for breaking or shattering glass, slow motion, refraction, splash, water drops, crystal, ice, prism, caustics, macro product shots with glass, or an oil painting look for a moving picture, says /light-and-glass, or wants one part of a longer video in this style, even if they only give a topic and the word glass.
---

# Light and glass

Glass has no look of its own. It shows the room around it, bent, upside down, split into colours, and when it breaks every piece shows another room. A crack crosses a window in less than a thousandth of a second; an eyelid needs forty times longer to begin. Slow the moment down and people can see the order of things: **the glass moves first, the reaction comes after.**

You bring the user's own story into this look. The engine follows light through every piece, and gives you panes, vessels, liquids, drops, lenses, crystals and ice, cracks and simple flight, a clock for slow motion, light for glass, people whose faces hold in close-up, a painted finish, type and sound. It contains no finished scenes on purpose: every picture is made new for this story. The plain tumbler and pane in `starter/film.cpp` only show how the calls work, so never put them in a user's film.

**Be honest about time.** Glass is slow to compute: about 15 to 30 seconds for each 1080p picture on a fast computer with 14 free threads, a minute and more on an old laptop, and crystals with rainbow edges take the longest. Measure one picture early and tell the user what the whole film means in hours. Short films with one long moment suit this style best: 10 to 30 seconds.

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
- **What it looks like:** look at real photos and drawings of the main things (use image search if you have it, otherwise museum, manufacturer or species pages) and write down what makes them recognisable: proportions, parts and their names, materials, how they move. You will build from these notes in step 6, so "an old telephone" is not enough; "candlestick phone, thin stem, wide round base, cone mouthpiece, receiver on a side hook" is. If the subject is hard and you cannot see a picture of it, ask the user for one reference photo at stop 1. Mark notes that come from your own knowledge.

For an invented story, research the places, objects and clothes in it. Save everything in `research.md` with links. No web access: say so, use what the user gives you, and mark every fact that still needs a check.

### 3. Show the research and the concept — STOP 1
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, the facts with sources, the hook, the **glass idea**, the one moment, and the light. `references/story.md` explains how to find them.

The glass idea is what lifts this style above an effect: what *is* the glass in this story? A border, a habit, a record, a promise, a price ceiling, a bubble, the thing between two people. And which single moment changes everything? Work out the best concept fully and add two others in two lines each, with your recommendation.

Ask: does this concept work for you, or should I change something? Wait for the answer.

### 4. Write the shot plan — STOP 2
Fill in `assets/shotplan-template.md`: one row per shot with time, voice-over, picture, visual style, camera, light, the second of the hit and the second of the reaction, words on screen, sound and assets. Pick the visual style of every section from `references/treatments.md` and give a reason in a few words. Offer an alternative for the two or three most important shots, so the user has a real choice. Describe every asset that must be built or found; section 2 of `references/modelling.md` says which way suits which subject. Give every caption its own start and end time.

If a section should be in another style (three.js, risograph, film noir and so on), write that style in its row. See "Mixing styles" below.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Wait.

### 5. Change what they ask
Edit the plan, show the changed rows, check that times and word counts still fit, and ask again. Repeat until they say yes to all of it. Do not start building while anything is open.

### 6. Build it
Read `references/engine.md` and `references/modelling.md` first, and `references/look.md` for light, times and numbers.
1. Check the computer: `bash tools/check_setup.sh` (Windows without bash: `powershell -ExecutionPolicy Bypass -File tools/check_setup.ps1`). If something is missing, show the install line and ask before you install.
2. Write `film.cpp` and `credits.md` in the project folder.
3. Build the hardest shot first: the moment itself, 20 to 40 milliseconds after the hit. Set frame, light and pieces with `--draft`, then render a still in full quality, **open it and look at it**, note how long it took, compare it with your research notes, fix it, look again. Expect three or more rounds for the main subject. A subject people cannot name within a second is not finished.
4. Add the other shots, then the type, then sound.
5. Run `film sheet`, `film passes` and `film check`, and go through `references/checks.md`.

Tell the user in a line how it is going when something is worth showing. Save the previous version before larger changes.

### 7. Three pictures — STOP 3
Set `film.preview` to a strong moment near the start, one in the middle and one at the end, run `film previews previews` (the folder must exist), look at them yourself first (no blinks, no half-finished moves, no accidental cuts), then show all three. Say how long the final render will take (time one still and multiply). Ask: do you approve these three, so I can make the final film? Wait.

After the yes: `film render out.mp4`. Then check the finished file, not only the code: take pictures out of the MP4 with ffmpeg, look at them, check length and loudness. Hand over the film, the captions file (`.srt`), `credits.md` and the sources, and say in two sentences what you made.

If they want changes after stop 3, fix, make the three pictures again, and ask again.

## Rules that protect the look

- One event. Everything before it is waiting, everything after it is consequence.
- Glass first, reaction after, with at least half a second of film between them. Both at once and people see neither.
- The background is calm: one tone, or soft light spots. Glass needs something simple behind it to be seen.
- Light the edges, not the glass: narrow lamps behind it at the sides on black, or a bright wall behind it.
- Pieces are real: thick, green at the edge, small near the hit and long far away. They fly in straight, simple ways and fall. No floating confetti.
- One or two sharp things, the rest soft. Nobody can look at a hundred pieces.
- Nobody gets hurt in the picture: no blood, no glass in eyes or skin.
- The painted finish is for one part of the film or for the whole film, not for single shots in between.
- The user's story, characters and brand come first. Do not copy an existing film, artwork, character, logo or living artist, and do not invent quotes or numbers. Real people: work from a photo the user supplies or a free archive picture, and never put them in a false scene. The faces of the engine show nobody; change them for every story.

## Mixing styles
A long script can use several style skills, one per section. Give each section its own row and style in the shot plan, and keep the voice-over as one timeline. This skill renders only its own sections (`film render part2.mp4`), at the size and frame rate the other sections use. Load the other skill for its sections. If it is not installed, say so and offer the nearest look you can make here. Join the parts with ffmpeg: hard cuts between styles, on a word or a sound. Keep one thing the same across the join (a shape, a colour, a movement), so the change feels planned.

## Files
| Read | When |
|---|---|
| `references/story.md` | steps 3 to 5: hooks, structure, voice-over length, the glass idea |
| `references/treatments.md` | step 4: thirteen visual styles inside light and glass, with the calls to build them |
| `references/look.md` | steps 4 and 6: light for glass, slow time in numbers, focus, colour, movement, the painted finish |
| `references/engine.md` | step 6: every call, with short examples, and what costs time |
| `references/modelling.md` | step 6: panes, vessels, liquids, crystals, ice, people, free 3D models |
| `references/sound.md` | step 6: voice timing, effects, music, mixing |
| `references/checks.md` | steps 6 and 7: what to look for in the passes, and how to fix it |
| `starter/film.cpp` | step 6: a small working film to learn the calls |

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
