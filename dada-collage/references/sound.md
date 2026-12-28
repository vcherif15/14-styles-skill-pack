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
  m.music(tune::machine(112, 8).loop(film.seconds()), 0);              // or load("assets/music.mp3").level(-24)
  m.add(sfx::slap(), film.start("title") + .35f);                           // sound, time, gain 1 = normal, pan -1..1
};
```
Effects and music go down by themselves while the voice speaks. `film sound out.wav` prints how far they sit below the voice and says TOO LOUD if they are not at least 8 dB under it.

## 2. Effects
All of them are made in code, so there are no licences to care about. Write `sfx::` in front of every call. Useful gains are .6 to 1.4. Use a new `seed` for every repeat, or they sound like a machine gun.

| Moment | Call |
|---|---|
| a cut-out or a letter lands | `slap(strength, pitch, seed)`, `thump(strength, pitch, seed)` for big ones |
| wheel, lever, pull tab | `ratchet(clicks, seconds)` |
| hinge, lid, flap | `creak(seconds)`, `pageTurn()` |
| picture ripped apart | `tear(seconds)`, starts a moment before the picture |
| cutting out | `scissors(snips)` |
| label, bar or stamp appears | `stamp(strength, pitch, seed)`, `tick(pitch)` |
| hand comes in or leaves | `whoosh(seconds, 1 up / -1 down)` |
| newspaper, chapter opening | `pressLoop(seconds, bpm)` |
| papers, documents | `paper()`, `pageTurn()` |
| writing, typed text | `pencil(seconds)`, `typeKey()`, `typeLine(letters, seconds)`, `carriageBell()` |
| photo | `shutter()` |
| places and moods | `wind(seconds)`, `waterDrop()`, `heartbeat(beats, bpm)`, `roomTone(seconds)` |

Real recordings also work: `load("door.wav").level(-22)`. Take them from free libraries (Freesound CC0, BBC Sound Effects only under its own terms) and note the licence.

Shape a sound: `.gain() .fade(in, out) .lowpass(hz) .highpass(hz) .pitch(ratio) .reverb(size, wet) .cut(from, to) .reverse()`.

## 3. Music
`tune::machine(bpm, bars, density, seed)` is made for this style: typewriter, stamps, wood and a plucked bass, dry and exact. `tune::groove(bpm, bars, root, mood, seed)` is a quiet bass, brushes and piano. Mood 0 curious, 1 tense, 2 warm, 3 playful; root is a MIDI note, 36 to 43 sits well. `tune::pad(seconds, root, mood)` holds long chords. Choose the tempo so that cuts fall on beats: at 112 bpm a beat is 0.536 s, at 96 bpm 0.625 s. Music from the user: ask where it comes from and whether they may use it on YouTube.

## 4. Taste
- You cannot hear the result. Check the printed numbers, look at a spectrogram if something seems off (`ffmpeg -i out.wav -lavfi showspectrumpic a.png`), and ask the user to listen.
- A few good sounds beat many. Two or three per shot, and one of them leads.
- The sound starts on the frame where the thing happens; a whoosh starts earlier and peaks on the hit.
- Leave one moment of silence before the most important picture.
- Put a very quiet `roomTone` under the whole film, then silence never sounds like an error.
- The last sound ends naturally. Do not cut it off.
- This style is dry and close: paper, wood, scissors, a typewriter. Movement in clicks needs a click for every step: count the teeth of `move::ratchet` and give `ratchet()` the same number and length.
- Keep effects well below the voice. A slap in the middle of a word kills the word; move the letter to the pause.
