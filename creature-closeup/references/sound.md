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
  m.music(tune::groove(92, 8, 38, 0).loop(film.seconds()), 0);              // or load("assets/music.mp3").level(-24)
  m.add(sfx::breathOut(1.6f, 3), film.start("opens") + .8f);                          // sound, time, gain 1 = normal, pan -1..1
};
```
Effects and music go down by themselves while the voice speaks. `film sound out.wav` prints how far they sit below the voice and says TOO LOUD if they are not at least 8 dB under it.

## 2. Effects
All of them are made in code, so there are no licences to care about. Write `sfx::` in front of every call. Useful gains are .6 to 1.4. Use a new `seed` for every repeat, or they sound like a machine gun.

| Moment | Call |
|---|---|
| a nostril breathes out, breathes in | `breathOut(seconds, size)`, `breathIn(seconds, size)`: size .3 bird, 1 dog, 3 hippo |
| a lid closes or opens | `lid(size)`, very quiet, on the frame where the lids meet |
| water at the skin, a drop falls | `lapping(seconds)`, `waterDrop(pitch)` |
| under water | `deep(seconds)` under the whole shot |
| gnat, fly, bee | `buzz(seconds, hz)`: 600, 200, 130 |
| scales or thick skin move | `skinCreak(seconds)` |
| the heart of a hidden body | `heartbeat(beats, bpm)`: mouse 600, person 60, elephant 30, whale 8 |
| night, wind, silence | `wind(seconds)`, `roomTone(seconds)` |
| something is about to happen | `riser(2)` then `subDrop()`, once per film |
| a word lands, a label opens | `thump(strength, pitch, seed)`, `tick(pitch)`, `pop(pitch)` |
| documents, photos, typing | `paper()`, `pencil(seconds)`, `typeLine(letters, seconds)`, `shutter()` |

Near things sound near: little room, clear top, and quiet things loud. The breath may be the loudest effect of the film, but it stays under the voice.

Real recordings also work: `load("door.wav").level(-22)`. Take them from free libraries (Freesound CC0, BBC Sound Effects only under its own terms) and note the licence.

Shape a sound: `.gain() .fade(in, out) .lowpass(hz) .highpass(hz) .pitch(ratio) .reverb(size, wet) .cut(from, to) .reverse()`.

## 3. Music
`tune::groove(bpm, bars, root, mood, seed)` is a quiet bass, brushes and piano. Mood 0 curious, 1 tense, 2 warm, 3 playful; root is a MIDI note, 36 to 43 sits well. `tune::pad(seconds, root, mood)` holds long chords. Choose the tempo so that cuts fall on beats: at 96 bpm a beat is 0.625 s. Music from the user: ask where it comes from and whether they may use it on YouTube.

## 4. Taste
- You cannot hear the result. Check the printed numbers, look at a spectrogram if something seems off (`ffmpeg -i out.wav -lavfi showspectrumpic a.png`), and ask the user to listen.
- A few good sounds beat many. Two or three per shot, and one of them leads.
- The sound starts on the frame where the thing happens; a whoosh starts earlier and peaks on the hit.
- Leave one moment of silence before the most important picture.
- Put a very quiet `roomTone` under the whole film, then silence never sounds like an error.
- The last sound ends naturally. Do not cut it off.
