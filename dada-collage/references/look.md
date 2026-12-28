# The look: numbers and reasons

Page units: a 16:9 page is 1920 x 1080 units, whatever the output size. All sizes below are in these units.

## Contents
1. The third meaning · 2. Paper and edges · 3. Prints · 4. Light and depth · 5. Colour · 6. Framing · 7. Type · 8. Movement · 9. What breaks the look

## 1. The third meaning
A picture of a clock says "clock". A picture of a mouth says "mouth". A clock in a mouth says "time is eating" or "time is eaten". The new meaning is in neither picture; the viewer makes it, and people remember what they made themselves.

| Way to combine | Example of the pattern | It says |
|---|---|---|
| Replace a part | a tool where the head was | this is what it thinks with |
| Fill a form | a body cut from a map, a hand cut from a price list | it is made of this |
| Wrong scale | a tiny desk on a huge coffee bean | what is really in charge |
| Wrong place | a fish at the office desk | out of its element |
| Machine for a feeling | a crank that turns a smile | it is made, not felt |
| Word against picture | a cheerful word under a broken thing | irony |

Test it: say the combination in one sentence with "is" ("the telephone is a leash"). If the sentence is about the topic, build it. If you need two sentences, look for a better pair.

## 2. Paper and edges
| Piece | Edge | Why |
|---|---|---|
| Subject cut out of a photo | `Scissors`, border 6 to 9 | the white border separates it from everything behind it |
| Background, newspaper, sky | `Torn` or `Ripped` | wild edges bring life, the eye does not stay there |
| One torn strip per picture with a broad white side | `Ripped`, `tearFrom` towards the lamp | shows at once that it is real paper |
| Tickets, tags, labels, photos | `Knife` | they were made by a machine |

- Mix two or three kinds of edges per picture. Eight torn edges look like a scrapbook, eight clean ones like a slide.
- Thickness: newspaper .4, normal .5, photo .8, card 3. Wheels and levers must be card (`stiff()`), or they look weak.
- `wrinkle` 1 on papers, 2 on badly glued ones, 0 on card. `life` 1 lets corners stand up a little; 2 for old photos.
- Age: `old(.5f)` on most papers, `.7f` on newspapers, one clean white piece per picture so that the others look old.

## 3. Prints
| Use | Print | Numbers |
|---|---|---|
| Real or rendered photo in a newspaper | `press` | pitch 4.5 to 6 on the subject, 6 to 8 on big backgrounds |
| Tools, animals, nature, wood | `engrave` | pitch 4.4 to 5.5, angle 20; 78 for standing things |
| Colour plate from an old book | `litho` | one per film is enough; it becomes the star |
| Evidence, family picture, postcard | `gelatin` on a white card | smooth and brown, a rest for the eye |

- **Neighbours need different prints.** Dots on dots melt together. Dots on plain paper, engraving on dots, plain red behind both.
- A small feature (an eye, a finger, a button) needs six dots across. Below pitch 4.4, video compression makes mush.
- Small or soft archive pictures become sharp again in dots. A 550 pixel scan is good enough for half a page.

## 4. Light and depth
- One lamp, from the upper left (`from` -120 to -140), 38 to 45 degrees high. Lower than 35: every wrinkle shows, long shadows, drama. Higher than 60: flat, like a scan.
- Keep the direction for the whole film, or the cuts jump.
- `lift` is the most important number: 0 glued down, 3 to 6 loose, 10 to 20 clearly above the page, 60 in the hand. Use at least three different heights in a picture.
- `lamp.pool` .6 gives soft dark corners. Up to 1 for night.
- Shadows are never black: the room light (`fill`) keeps them open.
- Focus: leave it off for wide pictures. In close-ups `focus(x, y, 0, 1)` gives the feeling of a real macro lens.

## 5. Colour
- Paper tones cover the page. Black is the second colour: every picture needs a big dark piece, or it looks like weak tea.
- One red. It belongs to one idea per shot: a disc, a word, a mark. Under a fifth of the page.
- One dull colour (grey blue, olive, brown) for calm areas. A third loud colour kills the first two.
- Set `look()` at the top of `main()`, before the papers are made. Good pairs with cream and black: red `#C4301F` with grey blue `#6F8286`; red with olive `#7C7A4E`; orange red `#D2502A` with dark green `#3F5A4C`; mustard `#C99A3B` with brown `#6B4B36` (then mustard is the loud one).

## 6. Framing
- One main thing, 50 to 80 percent of the page height. Then one middle size (a word, a hand), then small things (ticket, tag). Three sizes, not seven.
- Put a plain flat form behind the main thing: a disc, a torn black strip, rays. It carries the silhouette.
- Diagonals: turn backgrounds 2 to 6 degrees, words 3 to 6 the other way. Exactly straight pieces look like a layout program.
- Let pieces leave the page. A collage that fits politely inside the frame looks small.
- Captions cover the lowest 10 percent (16:9) or a strip three quarters down (9:16). Keep feet, hands and labels out of it.

## 7. Type
Short names for `strip()`, `Pic::text()` and `face()`:
| Name | Font | Use |
|---|---|---|
| `fat`, `serif` | Abril Fatface, DM Serif Display | posters, headlines |
| `slab`, `block` | Alfa Slab One, Anton | loud words, signs |
| `west`, `deco`, `black` | Rye, Limelight, Unifraktur | tickets, cinema, newspaper name |
| `news`, `newsbold`, `newsital` | Old Standard | small print, headings |
| `type`, `typebold` | Special Elite, Courier Prime | typewriter: labels, captions, letters |

- `ransom()` makes the loud word: every letter from another paper. Three to seven letters. Longer words get unreadable; use a `strip()` for them.
- One loud word per shot. Everything else is small and quiet.
- Small print is made of the user's own facts (`paper::News::text`). People do stop the film and read.
- A word stays long enough to read it aloud twice: about 0.7 s plus 0.3 s per word.

## 8. Movement
- Pieces move 12 times per second (`film.drawings`; 8 is rougher). The camera moves smoothly. This mix is what makes it look like a filmed table.
- Things take turns: one arrives, it lands, the next one starts. Two frames of rest between them.
- Arrive: `slap`. Turn: `ratchet`. Open: `flap`. Push in and out: `poke`. Hang: `swing`. Nothing fades in.
- Cause and effect: a hand pulls, a wheel clicks, a lid opens. A chain of three is a machine, a chain of six is a puzzle.
- Hold still for half a second after the main thing has happened. Only `boil` keeps trembling.
- Cuts every 3 to 5 seconds. Between shots: a hard cut, or the old picture is ripped, folded away or cut into slats.

## 9. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| Clip art on a background | no contact shadow, one height, clean edges | different `lift`, torn neighbours, lower lamp |
| Scrapbook | many small nice things, no idea | remove half, make one thing huge |
| Weak tea | everything beige | a big black piece, stronger press contrast |
| Random nonsense | the pair says nothing about the topic | go back to the third meaning |
| Smooth cartoon | linear movement at 24 drawings | steps, ratchet, slap |
| A puzzle | pieces cover the best part | free the main thing, move the others to its edge |
