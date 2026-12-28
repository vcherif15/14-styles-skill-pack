---
name: style-director
description: Directs one film that mixes several animation styles - it takes a topic, script or voice-over, splits it into sections, proposes the best visual style for each section (editorial halftone, risograph, stencil, dada collage, war documentary, tilt shift, surreal, X-ray, microscope stain, creature close-up, film noir, light and glass, cozy three.js world, FPV drone flight), and joins everything into one MP4. Use it whenever someone wants more than one style in a video, asks which style fits their script or idea, wants a mixed-media or multi-style film, says "this part in X and that part in Y", says /style-director, or has a long script and does not know how to picture it.
---

# Style director

One film, several looks, one story. This skill does the thinking that sits above the style skills: what the story is, which look tells each part best, and how the parts become one film. The style skills make the pictures.

A style change is only worth it when the *meaning* changes at that moment: from outside to inside, from fact to feeling, from past to now. Changing the look because the last one ran for a while gives a showreel, not a story. That is why every section in the plan needs a reason of one line.

The stories in our own videos are not part of this skill. Bring the user's topic into the looks and never fall back on scenes you have seen elsewhere.

## The seven steps

Same steps as in every style skill, with three stops. At a stop, show the work, ask one clear question and end your turn. Only you talk to the user: while you direct, the style skills skip their own steps 1 to 5 and their own questions, because the user has already answered them here.

### 1. Ask for the topic
If there is none yet, ask only this: what is the topic, title or story, or do you have a script? Then the rest in one go, with defaults:
- Length. Default 60 seconds. Below 20 seconds, advise one style.
- Voice: own recording, an AI voice they have, or captions only. Default captions only.
- Shape: 16:9, 9:16 or 1:1. Default 16:9, 1920x1080, 24 pictures per second.
- Who is it for?
- Any style they already want, or do not want?

Skip whatever they already told you.

### 2. Research it
Make a project folder where the user works, for example `my-film/`, with `parts/` and `previews/` inside. Leave the skill folders unchanged.

Search the web first, even if you know the topic. Collect facts with numbers, dates and sources (two sources for anything surprising), and notes about what the main things really look like, from real photos. If the user brought a finished script, check its facts and tell them what you could not confirm; do not rewrite their words without asking. Save `research.md` with links. No web access: say so and mark what still needs a check.

### 3. Research and concept: STOP 1
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, facts with sources, hook, turn, last picture, and the **thread**, the one thing that stays when the look changes (see `references/mixing.md`). Name the two to five styles you think of and why, in a line each.

Ask: does this concept work for you, or should I change something? Wait.

### 4. Shot plan with a style for every section: STOP 2
Read `references/style-map.md` and `references/mixing.md`. Then:
1. Cut the script where the meaning changes, not every few seconds. A section is usually 6 to 20 seconds.
2. For each section write down what it has to *do* (prove, explain, scare, show scale, show the inside, end), then take the style whose strength is exactly that. Give one alternative.
3. Check the whole row: two to five styles, no two neighbours that look alike, the strongest look on the turn or the ending, one style that comes back so the film has a home.
4. Look at the cost. The realistic styles take minutes per second of film, the print styles take seconds. Say the estimate.
5. Fill in `assets/shotplan-template.md`: one row per shot with time, voice-over, picture, style and reason, camera, words on screen, sound, assets, and one row per join.

For each style you use, open that skill's `references/treatments.md` and `references/modelling.md` so that the shots are possible and good in that look. Find the installed skills first: look for the folders next to this one. If a skill is missing, say so and give the link in `references/style-map.md`, or offer the nearest one that is installed.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Wait.

### 5. Change what they ask
Edit, show the changed rows, check times and word counts again, and ask again. Repeat until they say yes to all of it. Do not build while anything is open.

### 6. Build the parts
1. Run the setup check of every style skill you use, once. Show missing installs and ask before installing.
2. Write one voice timeline for the whole film (start and end of every line) and give each part its slice. All parts share size, pictures per second and the end card font if there is one.
3. Build one part after the other, in `parts/01-<style>/`, `parts/02-<style>/` and so on, following step 6 of that style's skill: hardest shot first, look at every picture, use its passes and checks. Read that skill's `references/engine.md` when you reach it, not before; reading all of them at once buries the details you need.
4. Let every part start 0.5 s earlier and end 0.5 s later than its section if a join needs an overlap.
5. Write `film.txt` for the joiner and make a small draft: see `references/joining.md`. Watch the joins with `join sheet film.txt`.

### 7. Three pictures: STOP 3
Show at least one picture of every style in the film, and three in total or more: start, middle, end. Look at them yourself first, next to each other: do they belong to one film? Say how long the final render takes. Ask: do you approve these, so I can make the final film? Wait.

After the yes, render each part at full quality, join them, and check the finished file: take pictures out of the MP4 at every join, check the length, and check that the voice sits above everything. Hand over the film, the `.srt`, `credits.md` and the sources, and say in two sentences what you made.

## Rules
- The user's own story, characters and brand. Do not copy an existing film, artwork, character, logo or living artist, and do not invent quotes, numbers or photos.
- Real people: only from pictures the user may use, never in a false scene, and not in the styles that change faces.
- Inside a section, that style's own rules win. Do not soften halftone with a glow because the next part is realistic.
- One narrator, one level of loudness, one kind of type for titles that run through the film.
- When the user wants eight styles in thirty seconds, say plainly what it costs (nobody can follow), offer three, and do it their way if they still want it.

## Files
| Read | When |
|---|---|
| `references/style-map.md` | steps 3 and 4: what each of the 14 styles is good at, cost, where to get it |
| `references/mixing.md` | steps 3 and 4: the thread, orders that work, joins, mistakes |
| `references/joining.md` | steps 6 and 7: `film.txt`, the joiner, voice, sound, checks |
| `assets/` | templates for concept and shot plan |
| `tools/join.cpp` | the joiner; build it with `tools/build.sh` or `tools/build.ps1` |

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
