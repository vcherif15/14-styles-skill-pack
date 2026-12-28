# Spectral radiography, a free Claude skill by Pixel Lessons

Give Claude a topic. It researches it, shows you a concept, writes a shot plan, and makes a short film that looks like a colour X-ray: orange for soft things, blue-green for bone and shell, blue for metal. Grey hospital film and a baggage scanner are inside too. You approve every step before it goes on.

**Install**
- Claude app: Customize, then Skills, then upload `spectral-radiography.zip` (keep it zipped).
- Claude Code: unzip it into `~/.claude/skills/` (Windows: `C:\Users\you\.claude\skills\`).

**What your computer needs:** a free C++ compiler and ffmpeg. The skill checks both and shows you the exact line to install them. The films are made on your own computer, so there are no credits to pay per video. You do not have to know C++.

**Start it**
- `/spectral-radiography` and then your topic
- "Make a 30 second X-ray film about what is inside a piano"
- "Part two of my script should look like an airport scanner, here is the text"
- "X-ray of a runner, vertical, with my own voice recording"

**You will be asked three times:** after the research and concept, after the shot plan, and when three test pictures are ready.

**If a skeleton is in your film**, put this line into your video description: "BodyParts3D, (c) The Database Center for Life Science licensed under CC Attribution 4.0 International". The licence of the bones asks for it.

**Something broke?** Tell Claude "write a problem report", then send it here: https://wakazaka.github.io/pixel-lessons/#report. This is the first version, and reports make the next one better.

More free skills and guides: https://wakazaka.github.io/pixel-lessons/
