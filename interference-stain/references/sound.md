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
  m.music(tune::pad(film.seconds(), 41, 2), 0);                             // or load("assets/music.mp3").level(-24)
  m.add(sfx::underwater(film.seconds()), 0); m.add(sfx::snap(), film.start("spring") + .35f);   // sound, time, gain 1 = normal, pan -1..1
};
```
Effects and music go down by themselves while the voice speaks. `film sound out.wav` prints how far they sit below the voice and says TOO LOUD if they are not at least 8 dB under it.

## 2. Effects
All of them are made in code, so there are no licences to care about. Write `sfx::` in front of every call. Useful gains are .6 to 1.4. Use a new `seed` for every repeat, or they sound like a machine gun.

| Moment | Call |
|---|---|
| the drop of water, under the whole film | `underwater(seconds)` |
| cilia beat, something swims close by | `flutter(seconds, hz)` |
| something springs back, catches, closes | `snap(pitch)` |
| a bubble, a vacuole empties, a grain is swallowed | `pop(pitch)`, `waterDrop(pitch)` |
| the slide goes under the lens, a crystal forms | `glass(pitch)` |
| the focus knob turns | four to eight quiet `tick(.7f, .25f, seed)` |
| the dye flows in | `whoosh(2)` with low gain |
| a cell divides, a wall opens | `paper(.5f, .3f)` with `.lowpass(1200)`, `thump(.3f)` |
| a heart, a pulsing vacuole | `heartbeat(beats, bpm)` |
| the big event | silence, `riser(seconds)` before it, `subDrop()` on it |
| chapter opening, the lamp goes on | `relay()`, `hum(seconds)` |

There is no true sound at this size, so keep it soft, dull and close, as if the ear were under water: `.lowpass(1500)` on anything that sounds like a room.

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
