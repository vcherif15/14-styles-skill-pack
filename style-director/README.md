# Style director, a free Claude skill by Pixel Lessons

Give Claude a topic or a script. The director researches it, cuts it into sections, picks the best animation style for each section, and joins everything into one film. You approve every step before it goes on.

It works together with the 14 style skills. Install the ones you want to use:
editorial-halftone, risograph-print, stencil-print, dada-collage, war-documentary, tilt-shift-miniature, surreal-scene, spectral-radiography, interference-stain, creature-closeup, film-noir, light-and-glass, cozy-game-world, fpv-drone-flight.

**Install**
- Claude app: Customize, then Skills, then upload `style-director.zip` (keep it zipped).
- Claude Code: unzip it into `~/.claude/skills/` (Windows: `C:\Users\you\.claude\skills\`).

**What your computer needs:** a free C++ compiler and ffmpeg. The skill checks both and shows you the exact line to install them.

**Start it**
- `/style-director` and then your topic
- "Here is my script. Which styles fit?"
- "First half film noir, then the inside of the machine as an X-ray"

**You will be asked three times:** after the research and concept, after the shot plan with a style for every section, and when the test pictures are ready.

**Something broke?** Tell Claude "write a problem report", then send it here: https://wakazaka.github.io/pixel-lessons/#report. This is the first version, and reports make the next one better.

More free skills and guides: https://wakazaka.github.io/pixel-lessons/
