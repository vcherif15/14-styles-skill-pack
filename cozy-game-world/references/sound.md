# Sound: voice, effects, music

## 1. Voice first
The voice sets the times, so get it before you fix the times of the walk.
- **Own recording:** any format works. Find the pauses and move the places of the walk to them:
  `ffmpeg -hide_banner -i voice.wav -af silencedetect=noise=-35dB:d=0.25 -f null -`
  For the time of every word use Whisper if it is installed (`whisper voice.wav --word_timestamps True --output_format json`). Update the times in `shotplan.md`.
- **AI voice:** use the tool the user already has (they may need to make the file themselves). Never imitate a real person's voice. Say in `credits.md` that the voice is AI.
- **No voice:** normal for this style. The place speaks: steps, wind, a bell, water.

```js
w.sound = async m => {
  m.bed(sfx.wind(9, .3), .6);                                  // runs through the whole film. Second value: loudness, 1 = normal
  m.steps(w.path.steps(), 'gravel');                           // a step each time a foot comes down
  m.add(sfx.bell(392).far(.7), 3.2, .6, -.4);                  // sound, time in seconds, gain, pan -1..1
  m.music(music.felt({ bpm: 72, bars: 4, root: 57 }), .5, .8); // sound, start, gain
  m.voice(await loadSound(asset('assets/voice.mp3')), .4);     // sound, start
};
```
Effects and music go down by themselves while the voice speaks. The command `sound` prints how loud each part is and says TOO LOUD if effects or music are not at least 12 dB under the voice.

## 2. Beds: what the place sounds like
Two or three at a time, quiet. The first number is the length in seconds; use 7 to 18 and different lengths, so the loops do not meet.
`sfx.wind(sec, force 0..1)` · `sea` · `lapping` (boats, harbour) · `stream` · `fountain` · `rain` · `crickets` · `fire` · `room` (almost silent, for inside) · `engine(sec, hz)` · `rails(sec, speed)`

## 3. Single sounds
| Moment | Call |
|---|---|
| steps | `m.steps(times, 'stone')`: stone, gravel, snow, wood, grass, sand. A function of time works too: `t => t < 4 ? 'gravel' : 'wood'` |
| birds and animals | `sfx.bird(seed)`, `gull(seed)`, `owl()`, `cat()`, `wings(seed)` |
| bells and metal | `sfx.bell(hz, seconds)`, `chime(seed, notes)`, `tick(0 or 1)` for a clock |
| water and steam | `sfx.drop(hz)`, `steam(sec)` |
| wood and cloth | `sfx.creak(seed, sec)` for doors, gates and boats, `flap(seed)` for washing and flags |
| far away | `sfx.whistle(hz, sec)` for a train or ship |

Use another `seed` for every repeat, or they sound like a machine.
Shape a sound: `.far(0..1)` makes it distant, `.gain() .fade(in, out) .lowpass(hz) .highpass(hz) .pitch(ratio) .reverb(size, wet) .to(dB)`.
Real recordings also work: `m.add(await loadSound(asset('assets/door.wav')), 2)`. Take them from free libraries (Freesound CC0) and note the licence.

## 4. Music
Quiet, few notes, or none at all. `scale` is one of major, minor, dorian, mixolydian, penta, hijaz; `root` is a MIDI note, 48 to 60 sits well; `chords` are steps of the scale, one per bar.
- `music.felt({ bpm, bars, root, scale, chords, seed })`: soft piano.
- `music.pluck({ ..., bright: 0..1, busy: 0..1 })`: plucked strings, from harp to lute.
- `music.pad({ sec, root, scale, steps })`: one long chord.
Look up which instruments and scales belong to the place, and do not mix them up. If the made-up sound is not good enough for a certain instrument, ask the user for a recording they may use. Music from the user: ask where it comes from and whether they may use it on YouTube.

## 5. Taste
- You cannot hear the result. Check the printed numbers and ask the user to listen.
- The sound of a place comes before its picture: the well drips before we see it.
- When the walk goes through a door, the beds change within half a second.
- A lamp, a cat or a bell is louder when it is near. Set `gain` and `pan` to where it stands in the picture at that moment.
- Leave one moment with only the room. It makes the place bigger.
- The last sound ends naturally, a little after the last movement.
