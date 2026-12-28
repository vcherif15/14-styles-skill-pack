# Sound: wind, motors, rushes, space

The sound of a flight is made from the flight itself: speed, bank, openings. It changes when you change the line.

## 1. The four layers
```cpp
film.sound = [&](Mix& m) {
  m.add(buzz::wind(fl), 0);                       // louder and brighter with speed, leans with the bank
  m.add(buzz::motors(fl), 0, .8f);                // four small motors far behind it. For poetic flights: leave them out
  m.add(buzz::passes(fl), 0);                     // a rush at every opening
  m.add(buzz::pass(.6f, -1), 3.1f - .18f);        // one more for a near miss at second 3.1 on the left. `film check` lists the seconds
  m.add(buzz::open(6), fl.seconds() - 6);         // the large space of the ending
};
```
`m.add(sound, time, gain 1 = normal, pan -1..1)`. Rushes sit exactly on the frame: their loudest point lies .18 seconds after their start.

## 2. The place
Each world has its own quiet bed: `sfx::wind(seconds, .4f)` for heights and canyons, `sfx::waterDrop()` with new seeds for caves and ships, `sfx::roomTone(seconds)` for halls. Real recordings are better: `load("forest.wav").level(-32)` from free libraries (Freesound CC0). Note the licence.
Change the bed **on the frame of the opening**, not with a fade: `.cut(0, x)` for the first, start the next one there. Closed worlds get `.reverb(.7f, .3f)`, open ones none.

## 3. The strongest moment
One second before the last opening take everything away except a little wind. Behind it the large space opens. Silence before size is worth more than any hit. If you use a hit: `sfx::subDrop(1.4f)` once, on the opening.

## 4. Music
A flight and a piece of music with one long rise belong together. Get the music first and fit the flight to it: `fl.fit(seconds)`, last opening on the strongest bar. `tune::pad(seconds, root, mood)` holds long chords; `sfx::riser(2)` ends exactly at an opening. Music from the user: ask where it comes from and whether they may use it on YouTube.

## 5. Voice
- **Own recording:** any format works. `m.voice(load("assets/voice.wav").level(-18), .4f)`; everything else goes down by itself while it speaks. For the time of every word use Whisper if it is installed.
- **AI voice:** use the tool the user already has. Never imitate a real person's voice. Say in `credits.md` that the voice is AI.
- No words during an opening.

`film sound out.wav` prints how far the effects sit below the voice and says TOO LOUD if they are not at least 8 dB under it.

## 6. Taste
- You cannot hear the result. Check the printed numbers, look at a spectrogram if something seems off (`ffmpeg -i out.wav -lavfi showspectrumpic a.png`), and ask the user to listen.
- Wind that is always loud is noise. It must follow the speed curve; look for the same hills in the waveform (`showwavespic`).
- Motors: quiet. People should feel them, not hear a mosquito.
- The last sound rings on for a second after the last movement.
