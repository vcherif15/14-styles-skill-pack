# Sound: voice, effects, music

## 1. Voice first
The voice sets the times, so get it before you fix the shot lengths.
- **Own recording:** any format works. Find the pauses and move the shots to them:
  `ffmpeg -hide_banner -i voice.wav -af silencedetect=noise=-35dB:d=0.25 -f null -`
  For the time of every word use Whisper if it is installed (`whisper voice.wav --word_timestamps True --output_format json`). Update the times in `shotplan.md`.
- **AI voice:** use the tool the user already has (they may need to make the file themselves). Never imitate a real person's voice. Say in `credits.md` that the voice is AI.
- **No voice:** captions carry the text. Effects and music may then be a bit louder.

```cpp
film.sound = [&](Mix& m) {
  m.voice(load("assets/voice.wav").level(-18), .2f);                        // start time in seconds
  m.music(tune::groove(76, 8, 38, 1).loop(film.seconds()), 0);              // or load("assets/music.mp3").level(-24)
  m.add(sfx::thump(), film.start("title") + .35f);                          // sound, time, gain 1 = normal, pan -1..1
};
```
Effects and music go down by themselves while the voice speaks. `film sound out.wav` prints how far they sit below the voice and says TOO LOUD if they are not at least 8 dB under it.

## 2. Effects
All of them are made in code, so there are no licences to care about. Write `sfx::` in front of every call. Useful gains are .6 to 1.4. Use a new `seed` for every repeat, or they sound like a machine gun.

| Moment | Call |
|---|---|
| steps on stone (repeat with a new seed, every .55 s) | `tick(.45f, .8f, seed)` under `thump(.18f, 1.5f, seed)` |
| a door, a glass on the counter, a case set down | `thump(strength, pitch, seed)`, `stamp(.4f, 1.3f)` |
| match, lighter | `tear(.25f).highpass(1800)` then very quiet `wind(1.5f)` |
| water from a roof, a tap | `waterDrop(pitch)` with `.reverb(.7f, .4f)`, not in an even rhythm |
| rain | `wind(seconds).highpass(1500)`, or better a free recording |
| car passes, train far away | `whoosh(2.5f)` with `.lowpass(500)` |
| typed place and hour, report | `typeLine(letters, seconds)`, `carriageBell()` |
| photo, evidence | `shutter()`, `paper()`, `pageTurn()` |
| fear, waiting | `heartbeat(beats, bpm)`, `riser(2)` then silence |
| neon, a tired lamp | `roomTone(seconds).pitch(1.9f)` very quiet |
| places | `wind(seconds)`, `roomTone(seconds)` |

A telephone bell, footsteps, rain and a saxophone sound best as real recordings.

Real recordings also work: `load("door.wav").level(-22)`. Take them from free libraries (Freesound CC0, BBC Sound Effects only under its own terms) and note the licence.

Shape a sound: `.gain() .fade(in, out) .lowpass(hz) .highpass(hz) .pitch(ratio) .reverb(size, wet) .cut(from, to) .reverse()`.

## 3. Music
`tune::groove(bpm, bars, root, mood, seed)` is a quiet bass, brushes and piano. Mood 0 curious, 1 tense, 2 warm, 3 playful; for noir take 1 or 0, 66 to 84 bpm; root is a MIDI note, 36 to 43 sits well. `tune::pad(seconds, root, mood)` holds long chords. Choose the tempo so that cuts fall on beats: at 80 bpm a beat is 0.75 s. Music from the user: ask where it comes from and whether they may use it on YouTube.

## 4. Taste
- You cannot hear the result. Check the printed numbers, look at a spectrogram if something seems off (`ffmpeg -i out.wav -lavfi showspectrumpic a.png`), and ask the user to listen.
- A few good sounds beat many. Two or three per shot, and one of them leads.
- The sound starts on the frame where the thing happens; a whoosh starts earlier and peaks on the hit.
- Leave one moment of silence before the most important picture. Noir can hold it for two seconds.
- Sound tells what the dark hides: steps before the person, an engine before the head lamps.
- Put a very quiet `roomTone` under the whole film, then silence never sounds like an error.
- The last sound ends naturally. Do not cut it off.
