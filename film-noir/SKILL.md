---
name: film-noir
description: Turns any topic, title, script or story into a film noir - pure black and white like the cinema of the 1940s, one hard lamp, no fill light, deep black shadows, shadows of blinds and bars, wet streets that mirror lamps, steam, smoke, rain, people in coats and hats whose faces hold in close-up, tilted low camera, rack focus, grain, title cards - with voice-over timing and sound, path traced and rendered to MP4 by C++ code on the user's own computer. Use it whenever someone asks for film noir, noir, detective film, 1940s look, black and white cinema, hard light, venetian blind shadows, a night street in the rain, moody crime or mystery style, says /film-noir, or wants one part of a longer video in this style, even if they only give a topic and the word noir.
---

# Film noir

Noir was made with one strong lamp because there was no money for ten. What the lamp does not reach is black, and the black does half of the storytelling: people look into it and wonder. **One hard lamp, empty shadows.** Every picture answers one question first: what do we hide?

You bring the user's own story into this look. The engine follows light like a real camera does, in real black and white with a film filter, and gives you lamps, eight simple sets, props, people with faces, smoke, rain, titles and sound. It contains no finished scenes on purpose: every picture is made new for this story. The plain things in `starter/film.cpp` only show how the calls work, so never put them in a user's film.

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
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, the facts with sources, the hook, the **shadow idea**, the one lamp, and the places. `references/story.md` explains how to find them.

The shadow idea is what lifts this style above a black and white filter: what is hidden in the dark, who or what brings the light, and when do we see it? A name nobody says, a debt, a cause, a second person, the truth about the topic. It works for facts too: an explainer can be a case with a witness, a clue and a culprit. Work out the best concept fully and add two others in two lines each, with your recommendation.

Ask: does this concept work for you, or should I change something? Wait for the answer.

### 4. Write the shot plan — STOP 2
Fill in `assets/shotplan-template.md`: one row per shot with time, voice-over, picture, visual style, camera, where the lamp stands and what stays black, words on screen, sound and assets. Pick the visual style of every section from `references/treatments.md` and give a reason in a few words. Offer an alternative for the two or three most important shots, so the user has a real choice. Describe every asset that must be built or found; section 2 of `references/modelling.md` says which way suits which subject. Give every caption its own start and end time.

If a section should be in another style (three.js, risograph, halftone and so on), write that style in its row. See "Mixing styles" below.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Wait.

### 5. Change what they ask
Edit the plan, show the changed rows, check that times and word counts still fit, and ask again. Repeat until they say yes to all of it. Do not start building while anything is open.

### 6. Build it
Read `references/engine.md` and `references/modelling.md` first, and `references/look.md` for light and numbers.
1. Check the computer: `bash tools/check_setup.sh` (Windows without bash: `powershell -ExecutionPolicy Bypass -File tools/check_setup.ps1`). If something is missing, show the install line and ask before you install.
2. Write `film.cpp` and `credits.md` in the project folder.
3. Build the hardest shot first, usually the face or the main place. Set the frame and the lamp with `--draft`, then render a still in full quality, **open it and look at it**, compare it with your research notes, fix it, look again. Expect three or more rounds for the main subject. A subject people cannot name within a second is not finished.
4. Add the other shots, then the type, then sound.
5. Run `film sheet`, `film passes` and `film check`, and go through `references/checks.md`.

Tell the user in a line how it is going when something is worth showing. Save the previous version before larger changes.

### 7. Three pictures — STOP 3
Set `film.preview` to a strong moment near the start, one in the middle and one at the end, run `film previews previews` (the folder must exist), look at them yourself first (no blinks, no half-finished moves, no accidental cuts), then show all three. Say how long the final render will take (time one still and multiply). Ask: do you approve these three, so I can make the final film? Wait.

After the yes: `film render out.mp4`. Then check the finished file, not only the code: take pictures out of the MP4 with ffmpeg, look at them, check length and loudness. Hand over the film, the captions file (`.srt`), `credits.md` and the sources, and say in two sentences what you made.

If they want changes after stop 3, fix, make the three pictures again, and ask again.

## Rules that protect the look

- One hard lamp does the work, from the side or from behind. A second lamp only draws a thin edge or stands far back in the picture. Need more light? Move the lamp, do not add one.
- Shadows are really black, 25 to 70 percent of the picture. Do not "help" with a sky or a soft box so that everything can be seen.
- Pure black and white. No tint, no sepia, no single colour object.
- Something is always in the air or on the ground: haze, steam, smoke, rain, wet stone. Light needs something to land on.
- Movement is calm and human: people take their time, the camera drifts, tilts 3 to 8 degrees, or stands still. No fast effects.
- Period: about 1935 to 1955, unless the story says otherwise. Check telephones, cars, lamps, clothes in your research.
- Smoking, crime and threat are moods here, not instructions or adverts. Show no gore. Keep it fit for the channel of the user.
- The user's story, characters and brand come first. Do not copy an existing film, actor, character, logo or poster, and do not invent quotes or numbers. Real people: work from a photo the user supplies or a free archive picture, and never put them in a false scene. The faces of the engine show nobody; change them for every story.

## Mixing styles
A long script can use several style skills, one per section. Give each section its own row and style in the shot plan, and keep the voice-over as one timeline. This skill renders only its own sections (`film render part2.mp4`), at the size and frame rate the other sections use. Load the other skill for its sections. If it is not installed, say so and offer the nearest look you can make here. Join the parts with ffmpeg: hard cuts between styles, on a word or a sound. Keep one thing the same across the join (a shape, a colour, a movement), so the change feels planned.

## Files
| Read | When |
|---|---|
| `references/story.md` | steps 3 to 5: hooks, structure, narrator, voice-over length, the shadow idea |
| `references/treatments.md` | step 4: thirteen visual styles inside noir, with the calls to build them |
| `references/look.md` | steps 4 and 6: light set-ups, contrast, film stock, wet ground, framing, movement, titles |
| `references/engine.md` | step 6: every call, with short examples |
| `references/modelling.md` | step 6: people, faces, hair, clothes, props, sets, free 3D models |
| `references/sound.md` | step 6: voice timing, effects, music, mixing |
| `references/checks.md` | steps 6 and 7: what to look for in the passes, and how to fix it |
| `starter/film.cpp` | step 6: a small working film to learn the calls |

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
