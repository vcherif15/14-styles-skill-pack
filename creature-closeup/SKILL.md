---
name: creature-closeup
description: Turns any animal, title, script or story into a cinematic extreme close-up film of one body part (an eye, a nostril, scales, a feather, teeth, a sucker, insect facets) - wet skin with small sharp highlights, dark water, fog, macro focus and one slow action such as a closing lid or a breath in cold air - path traced to MP4 by C++ code on the user's own computer, with voice-over timing and sound. Works for real and invented animals - reptiles, birds, fish, insects, mammals, amphibians, sea life. Use it whenever someone asks for a creature close-up, animal eye, macro animal shot, monster eye, dragon eye, beast reveal, realistic scales, fur or feathers, or a nature film look, says /creature-closeup, or wants one part of a longer video in this style, even if they only name an animal and the word close-up.
---

# Creature close-up

Show one part and hide the rest. An eye in the dark is bigger than any monster you can draw, because the viewer builds the animal that belongs to it. The picture gives exact details in one small place (wet skin, tiny hard highlights, one slow movement) and nothing at all around it. How big the animal is, people learn from **something small next to it**: a gnat, a drop, a pine needle.

You bring the user's own story into this look. The engine gives you true light, eyes with real optics, skins, feathers, hairs, water, breath, focus, type and sound. It contains no finished animals on purpose: every picture is made new for this story and this species. The plain eye in `starter/film.cpp` only shows how the calls work, so never put it in a user's film.

## The seven steps

Work through them in order. There are three stops. At a stop, show the work, ask one clear question, and end your turn. The stops exist because pictures cost time to make and the story belongs to the user: a wrong guess is cheap to fix in a plan and expensive to fix in a film. If the user says "skip the questions", you may join stop 1 and stop 2 into one, but always keep stop 3, since it comes right before the long render.

### 1. Ask for the topic
If the user has not named one, ask only this: which animal, title or story? Then ask the rest together in one go (use a question card if you have one), with these defaults ready:
- Length: 15, 30 or 60 seconds, or longer. Default 30.
- Voice: their own recording, an AI voice they have, or no voice (captions only). Default captions only.
- Shape: 16:9, 9:16 or 1:1. Default 16:9.
- Who is it for?
- Only one part of a longer video? Then ask which part, and which styles the other parts have.

Skip whatever they already told you.

### 2. Research it
Make a project folder where the user works, for example `my-film/`, with `previews/` inside. All files of the film go there. Leave the skill folder unchanged.

Search the web before you write anything, even if you know the animal. Collect two things:
- **Facts:** what this animal does and how, with numbers, dates and the source of each one. Prefer first-hand sources (museums, universities, field studies). Two sources for anything surprising. Leave out what you cannot confirm, or mark it as disputed. Five to eight good facts are enough for 30 seconds; stop there.
- **The part itself:** look at three or more real macro photos of exactly this species (use image search if you have it, otherwise museum, university and species pages), not of a relative. Write down its real size in millimetres, pupil shape and iris colour, which lid moves and how, the kind of skin and how the scales or hairs change towards the part, what is wet and what is dry, and how the part moves and how fast. `references/modelling.md`, section 1, has the full list. A photo decides, not memory: crocodiles, for example, blink with the third eyelid and the lower lid, not with the upper one. If you cannot see a picture, ask the user for one reference photo at stop 1. Mark notes that come from your own knowledge.

For an invented animal, choose two or three real animals it borrows from and research those. Skin, eye and movement then make sense. Save everything in `research.md` with links. No web access: say so, use what the user gives you, and mark every fact that still needs a check.

### 3. Show the research and the concept — STOP 1
Fill in `assets/concept-template.md`, save it as `concept.md` and show it in the chat: the idea in one sentence, the facts with sources, the hook, the **part idea**, the small thing that shows the size, and the light. `references/story.md` explains how to find them.

The part idea is what lifts this style above a nature photo: which single part can tell this story, what does it do, and what do we never see? Work out the best concept fully and add two others in two lines each, with your recommendation.

Ask: does this concept work for you, or should I change something? Wait for the answer.

### 4. Write the shot plan — STOP 2
Fill in `assets/shotplan-template.md`: one row per shot with time, voice-over, picture, visual style, camera and focus, light, **the one action**, what stays hidden, words on screen, sound and assets. Pick the visual style of every section from `references/treatments.md` and give a reason in a few words. Offer an alternative for the two or three most important shots, so the user has a real choice. Describe every asset that must be built or found; section 2 of `references/modelling.md` says which way suits which part. Give every caption its own start and end time.

One action per shot. A lid that closes while the head turns, the water rises and a fly lands is four shots, not one. If the user asks for many things at once, spread them over shots and say so.

If a section should be in another style (three.js, halftone, film noir and so on), write that style in its row. See "Mixing styles" below.

Save it as `shotplan.md`, show it, and ask what they want to change: style, script, voice-over or assets. Wait.

### 5. Change what they ask
Edit the plan, show the changed rows, check that times and word counts still fit, and ask again. Repeat until they say yes to all of it. Do not start building while anything is open.

### 6. Build it
Read `references/engine.md` and `references/modelling.md` first, and `references/look.md` for the numbers.
1. Check the computer: `bash tools/check_setup.sh` (Windows without bash: `powershell -ExecutionPolicy Bypass -File tools/check_setup.ps1`). If something is missing, show the install line and ask before you install.
2. Write `film.cpp` and `credits.md` in the project folder.
3. Build the main part first, in this order: big form, light, skin, wetness, action. Use `--draft` for the first three. Render a still, **open it and look at it**, compare it with the photos in your notes, fix it, look again. Expect three or more rounds. A part people cannot name within a second is not finished.
4. Add the other shots, then the type, then sound.
5. Run `film sheet`, `film passes` and `film check`, and go through `references/checks.md`.

Tell the user in a line how it is going when something is worth showing. Save the previous version before larger changes.

### 7. Three pictures — STOP 3
Set `film.preview` to a strong moment near the start, one in the middle and one at the end, run `film previews previews`, look at them yourself first (no half-closed lid by accident, no half-finished moves, no accidental cuts), then show all three. Say how long the final render will take (time one still and multiply). Ask: do you approve these three, so I can make the final film? Wait.

After the yes: `film render out.mp4`. Then check the finished file, not only the code: take pictures out of the MP4 with ffmpeg, look at them, check length and loudness. Hand over the film, the captions file (`.srt`), `credits.md` and the sources, and say in two sentences what you made.

If they want changes after stop 3, fix, make the three pictures again, and ask again.

## Rules that protect the look
- Never the whole animal. The part touches at least one edge of the picture, and what lies behind it sinks into the dark. If the story needs a reveal, reveal a second part.
- One lamp does the work, from the side, from behind or from below. Half of the picture stays dark.
- Wet means small, sharp highlights, not one big shine. Small lamp, fine relief, thin film of water.
- One slow action per shot, with stillness before and after it.
- Something small, of a size everybody knows, stands next to the part at least once.
- Real animals keep their real anatomy. No extra teeth, no slit pupils on an animal with round ones. Invented animals follow the rules of the real ones they borrow from.
- The user's story and brand come first. Do not copy an existing film, creature, photo or logo, and do not invent quotes or numbers.

## Mixing styles
A long script can use several style skills, one per section. Give each section its own row and style in the shot plan, and keep the voice-over as one timeline. This skill renders only its own sections (`film render part2.mp4`), at the size and frame rate the other sections use. Load the other skill for its sections. If it is not installed, say so and offer the nearest look you can make here. Join the parts with ffmpeg: hard cuts between styles, on a word or a sound. Keep one thing the same across the join (a shape, a colour, a movement), so the change feels planned.

## Files
| Read | When |
|---|---|
| `references/story.md` | steps 3 to 5: hooks, structure, voice-over length, the part idea |
| `references/treatments.md` | step 4: thirteen visual styles inside the close-up, with the calls to build them |
| `references/look.md` | steps 4 and 6: size, light, wetness, focus, framing, movement |
| `references/engine.md` | step 6: every call, with short examples |
| `references/modelling.md` | steps 2 and 6: research questions, eyes and lids by animal group, skins, feathers, how to build a part |
| `references/sound.md` | step 6: voice timing, effects, music, mixing |
| `references/checks.md` | steps 6 and 7: what to look for in the passes, and how to fix it |
| `starter/film.cpp` | step 6: a small working film to learn the calls |

## If something breaks
This is version 1.0 (28 December 2026), the first public one, so a step may fail on a computer it has not met before. Read the error and try to repair it here first. If the same step still fails after two honest tries, stop and say so plainly, then write `problem-report.txt` in the project folder and show it: skill name and version, system (Windows, Mac or Linux) and compiler or browser version, the step, the last lines of the error, what you tried. Keep it under 900 characters so that it fits into a comment. Leave out names, e-mail addresses, folder paths and the user's story. Tell them where to send it: https://wakazaka.github.io/pixel-lessons/#report. Sending it is their choice, so never post it yourself.

Made by Pixel Lessons, youtube.com/@Pixel_lessons. Licences: `LICENSES.md`.
