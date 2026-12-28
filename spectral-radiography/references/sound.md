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
  m.add(sfx::hum(film.seconds()), 0); m.add(sfx::beep(), film.start("scan") + 1.9f);   // sound, time, gain 1 = normal, pan -1..1
};
```
Effects and music go down by themselves while the voice speaks. `film sound out.wav` prints how far they sit below the voice and says TOO LOUD if they are not at least 8 dB under it.

## 2. Effects
All of them are made in code, so there are no licences to care about. Write `sfx::` in front of every call. Useful gains are .6 to 1.4. Use a new `seed` for every repeat, or they sound like a machine gun.

| Moment | Call |
|---|---|
| the machine is on, under a whole film | `hum(seconds)` |
| the belt runs, the scan line moves | `belt(seconds)` |
| a picture is taken, a scan is finished | `beep(pitch)`, `relay()` |
| a layer is peeled off, a search, a rising count | `counts(seconds, [](float u) { return mix(8, 60, u); })` |
| a pointer or a label appears | `tick(pitch)`, `pop(pitch)` |
| a heavy part drops or closes, the turn | `thump(strength, pitch, seed)`, `subDrop()`, `riser(seconds)` just before |
| parts fly apart or together | `whoosh(seconds, 1 up / -1 down)` |
| bodies | `heartbeat(beats, bpm)`, steps as soft `thump(.3f)` |
| a string, a key, a small bell | `note(midi, seconds)`: 60 is middle C |
| paper, documents | `paper()`, `pageTurn()`, `pencil(seconds)`, `typeKey()` |
| a photo on film | `shutter()` |
| places and moods | `roomTone(seconds)`, `wind(seconds)`, `waterDrop()` |

Sounds of the thing itself are strongest: when the gears turn, let us hear gears, dull, as if through a wall (`.lowpass(900)`).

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
