# The look: numbers and reasons

Page units: a 16:9 page is 1920 x 1080 units, whatever the output size. All sizes below are in these units.

## Contents
1. Inks and paper · 2. Figure and ground · 3. Bridges · 4. One shadow tone · 5. The knife · 6. Spray and roller · 7. Framing · 8. Type · 9. Movement · 10. What breaks the look

## 1. Inks and paper
- **One ink:** black or very dark blue on cream. The strongest and hardest version. Everything must come from the shape.
- **Two inks:** a colour for the light side or the ground, and a dark one for shadow and drawing. This is the normal choice.
- **Three inks:** two colours and a dark one. The third colour gets one small job.
- List them in printing order: light first, dark last. The dark card sits on top and hides small slips.
- Paint is opaque (`cover .95`). Thin ink (`cover .6`) lets the colour below show and looks like hand-coloured old prints.

| Paper | Inks | Feels like |
|---|---|---|
| cream `#EFE6D2` | rust `#CF4A27`, night `#1D2026` | posters, history, urgency |
| cream `#EFE9DA` | deep sea `#12344D`, signal red `#D9452C` | sea, science, calm with one accent |
| pale `#F1EADB` | olive `#6B7A3A`, ink `#20231C` | nature, fields, war |
| kraft `#C9A97C` | white `#F4EFE3`, black `#1A1A1A` | street, workshop, packaging |
| concrete `#B9B6AE`, `look.wall = 1` | black `#17181A`, yellow `#F2B51D` | street art, city |

## 2. Figure and ground
This is the heart of the style. Three ways to draw a thing:
1. **Print the thing.** Simple, but the weakest.
2. **Print its shadow side only.** The light side is paper, and the eye closes the outline. `Paint(PAPER, DARK)`.
3. **Print everything except the thing.** `leftOut(area, picture, bridges)`. The thing is bare paper.
- The best pictures use 2 and 3 together: the thing is left out of the coloured ground, and its dark side merges with something dark behind it.
- Lost edges are good. If the outline breaks for up to a third of its length, people still see it. If the eye, the hand or the beak is lost, they do not. Keep the three recognisable features complete.
- Keep a quarter or more of the page as bare paper.

## 3. Bridges
| What | Width | Direction |
|---|---|---|
| Letters | 5 to 6 percent of the letter size | up and down |
| Normal subject | 10 to 16 | one direction for the whole film |
| Big calm areas (sky, sea, ground) | 8 to 12, comb of 200 to 330 apart | slightly turned, 74 to 84 degrees |
| Loud poster, wall | 18 to 26 | up and down |

- Under 7 they tear and vanish in a video. Over 26 they cut the picture apart.
- Use one direction in a film. Bridges in all directions look like cracks.
- A comb (`comb = 260`) runs through everything: rain, rays of light, threads, bars. Give it a meaning.
- Gaps that follow the form (`Scene::gaps`) explain a round thing better than a shadow: rings around a barrel, seams on clothes, the gap under a jaw.
- When things move, keep the angle fixed. The solver finds the same bridges for the same shape, so they stay calm.

## 4. One shadow tone
- One hard lamp from the side: `Light::lamp(-52, .8f)`. `soft` stays at .02.
- `Paint::edge` decides how much is dark: .3 a few accents, .5 half, .65 mostly dark. For a white thing on a white page .2 is enough: under the chin, inside the ear, between the legs.
- The shadow on the ground is part of the drawing. A thing that is left out can still have a printed shadow, and people find it by that.
- Turn the lamp, not the picture, if the shadow shape is ugly. The shape of the shadow must be nice to look at alone. Check it in `film passes`.
- Avoid flat sides that point exactly at the border between light and dark: the shadow then jumps while things move.

## 5. The knife
- `Cut::smooth` 5 is normal, 3 for hands and faces, 10 for a bold wall piece. `Cut::crumbs` 260 throws away everything smaller than a fingernail. `Cut::facets` 4 gives long straight cuts, for wood, metal, anger.
- Smallest shape that still reads: about 12 units wide. Eyes, buttons and windows must be bigger than in reality.
- Photos: raise the contrast first, then `Tone::cut(level, calm)`. Two cards from one photo: level .45 for the colour, .72 for the dark.

## 6. Spray and roller
- **Spray** (`Tool::spray(u)`): soft arrival, fine drops outside the edge. For big areas, walls, anything urgent. `spill` .5 to 1.4.
- **Roller** (`Tool::roller(u, dir, dry)`): crisp edge, dry spots that grow along the way. For posters, letters, history. `dry` .5 clean, 1.5 worn.
- Mix them: colour sprayed, dark rolled. The two surfaces keep the cards apart.
- **Drips** (`drips(...)`) only where the story asks for them (paint, blood, rain, a mistake), three at most, never under every shape.
- Texture stays under a tenth of the area. If you notice the texture before the picture, halve it.

## 7. Framing
- One subject, large: 50 to 80 percent of the page height, seen from the side or the front where its outline is clearest. Overlapping limbs disappear in one flat tone, so turn the subject until arms, legs and tools stand free.
- Think of a wall across the street: big simple masses, one small accent far away from them.
- Leave a quiet area for words. Captions cover a strip near the bottom (the lowest 12 percent in 16:9, around three quarters down in 9:16). Keep feet, hands and labels out of it.
- Change size between shots: detail, whole, very close.

## 8. Type
- **Printed words:** a stencil font. `SairaStencilOne` (loud, wide), `StardosStencil-Bold` (crates, army, old), `AllertaStencil` (labels).
- **Words that are left out of a colour:** a plain heavy font (`Anton`). Each letter hangs on its bridge. A stencil font would fall into too many pieces.
- Captions: Barlow Semi Condensed, 44 to 70 units.
- Two typefaces per film. Nothing under 32 units. Even padding in boxes (`p.label`).
- A word stays long enough to read it aloud twice: about 0.7 s plus 0.3 s per word.

## 9. Movement
- 12 drawings per second (`film.drawings = 12`): every drawing is a new print. The cards move a hair each time (`look.jitter`).
- The natural actions of the style: a card is sprayed, a card is rolled, a card is lifted off, shapes join, a thing steps out of the pattern that hid it.
- Every shot has one main action and one slow drift. Use `easeInOut`, `easeOut`, `overshoot`.
- Transitions: a hard cut, `Join::Cards` (one ink after the other), `Join::Spray`, `Join::Lift` (a blank card covers the page and slides off). No fades.
- Cut on the word, not after it. A cut every 2.5 to 5 seconds.

## 10. What breaks the look
| It looks like | Because | Do this |
|---|---|---|
| A vector icon | thing printed on empty paper, no light | print the shadow side only, or leave the thing out |
| A photo threshold filter | hundreds of crumbs, ragged borders | higher `calm`, `smooth` and `crumbs`, better lamp |
| Cracked glass | bridges everywhere in all directions | one direction, fewer, wider |
| A comic | outlines around things | take the line away, use paper gaps |
| Dirty | too much spray and dry roller | `spill .5`, `texture .5`, no drips |
| A black blob | too much shadow, overlapping limbs | lower `edge`, turn the subject, paper gap `Render::gap = 10` |
