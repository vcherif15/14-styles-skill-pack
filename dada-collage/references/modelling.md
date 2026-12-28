# Finding, cutting and building subjects

## Contents
1. Study first · 2. Which way · 3. Free pictures and their licences · 4. Cutting out cleanly · 5. Rendered subjects · 6. People and hands · 7. Animals and plants · 8. Free 3D models · 9. The one-second test

## 1. Study first
Look at three or more real photos from different sides (research notes from step 2). Write down before you code: the outline from the side you will show, proportions as numbers ("stem is 5 times as high as wide"), the three features that make it this thing and not another, materials, how it moves.

## 2. Which way
| Subject | Best way |
|---|---|
| Real person, historic place, event, animal, plant, old machine | public-domain photo or engraving |
| The user's product, shop, family | the user's own photos |
| Everyday objects, furniture, tools, food, symbols | rendered with solid forms, then `press` or `engrave` |
| Things that change their pose or open | rendered in 4 to 8 poses, or cut into pieces with joints |
| A figure without a face, or with another head | `parts::Person`, head cut away |
| A hand that does something | `bits::hand` |
| An eye | `parts::Eye` |
| Papers, tickets, maps, tables | `paper::` calls |

Mix found and rendered pictures in one shot. After printing nobody sees which is which.

## 3. Free pictures and their licences
| Archive | Good for | Look for the words |
|---|---|---|
| Library of Congress, loc.gov/free-to-use | news photos, posters, city views | "No known restrictions on publication" |
| Rijksmuseum, rijksmuseum.nl | engravings, objects, portraits | "Public domain" on the page of the object |
| The Met, metmuseum.org | objects, armour, costumes, prints | the "Open Access" / CC0 mark |
| Biodiversity Heritage Library, biodiversitylibrary.org | animals, plants, colour plates | "Public domain" or "No known copyright restrictions" of the volume |
| Wikimedia Commons | everything | read the licence box: PD, CC0, or CC BY with credit |
| Smithsonian Open Access, NASA, Europeana, Project Gutenberg | objects, space, illustrated old books | CC0 / public domain per item |

- Free in one country is not always free in all. Safe rule for old pictures: published before 1930 **and** the maker died more than 70 years ago. When in doubt, take another picture.
- A photo of a flat old picture has no new rights in most countries; a photo of a statue does.
- Write into `credits.md` at once: title, maker, year, archive, link, licence.
- 500 pixels are enough for half a page in dots, 1500 for a hero in close-up.
- Real people: only pictures the user may use, only for what they really did. No new words in their mouths, no crimes, no nakedness, no party signs. For satire about living people show the office, the object or the building instead.
- Skip logos, artworks by known artists of the last 100 years, and film stills.

## 4. Cutting out cleanly
1. `film grid assets/bird.jpg grid.png --width 1000` draws numbers over the photo. Open it. Later load the photo with the same width, or multiply the points.
2. Choose the tool:
   | Background | Tool |
   |---|---|
   | plain (white page, studio wall, sky) | `flood(.06f)`. Holes in the subject: tol smaller. Rests of background: tol bigger |
   | busy, clear edge | `lasso(points, 20)`: 15 to 40 points around the subject, off by up to the band |
   | busy, soft edge | `keep(shape::poly(points))`: cut like with scissors, a bit inside the subject |
   | one colour everywhere | `key(colour, .12f)` |
3. Cut off what you do not need (stands, ground, captions) with `drop(shape::rect(...))`.
4. Now `contrast`, `press`. Then `cut(p, Cut(Edge::Scissors, 8))`. The white border hides small mistakes; that is why the old collage makers left it.
5. Look at the result large, on a plain red paper. Typical faults: light fringe (border smaller or cut 2 units inside), missing thin parts (add them back with a second picture), stairs in the edge (photo too small: shown smaller, or `clean(2.5f)`).

**One subject, several pieces:** copy the `Pic`, `keep` a part in one and `drop` the same outline in the other. Cut the joint a little rounder than in nature, put a brad on it. For a head that nods, let the neck piece reach 20 units under the head.

## 5. Rendered subjects
1. Big masses first (2 to 6 forms). Render from the final side. Is the outline right? Fix it now, paper is all outline.
2. Then the parts that make it recognisable, then rounded edges (`round`, `addMelt`).
3. Lamp of the photo: from the left like the lamp on the table, `Light::lamp(-55, .7f)`. About a third light, a third middle, a third dark, or the dots have nothing to show.
4. Middle greys carry the print. Light things `ink` .05 to .15, wood .5 to .7, black coats .8. Gloss .5 and more gives the white window on china and metal.

Recipes:
- *Turned things* (bottle, cup, lamp, bell, wheel): `solid::lathe(p, parts::smoothProfile({{0,0},{r,h},...}))`. Start and end on radius 0. Hollow: the profile goes up outside and down inside.
- *Cut-out things* (sign, key, star, crescent): `solid::board(p, outline, thickness)`.
- *Bent things* (handle, tentacle, rope, branch): `Tube({points}, startRadius, endRadius)`.
- *Many copies* in a ring: `solid::around(p, n)`. In rows: `p.x -= step * roundf(clamp(p.x / step, -n, n))`.
- *Something in a cup, box or pocket:* cut the front part of the container as a second sheet with `keep`, `Cut(Edge::Knife, 0).flat()`, and lay it over the thing at the same place with `rest()` on both.

Keep distances honest: if you bend, scale or fold space, multiply the result by .6 to .9, otherwise holes and stripes appear.

## 6. People and hands
```cpp
static parts::Person a; a.sit(.52f); a.top = parts::Top::Coat; a.skin = skin; a.cloth = coat; a.legs = dark; a.shoes = dark; a.hairPaint = a.hatPaint = skin; a.buildUp();   // always buildUp() after a change
V2 head = cam.project(a.toWorld(a.head), 0, 0, W, H); p.drop(shape::circle(head.x, head.y, r));      // makes room for another head
```
- 1.8 units tall, feet at y = 0, faces +z. `walk(phase)` and `sit(height)` are poses; then set `handL handR footL footR lean twist nod look`. A pose needs weight and hands with something to do.
- Faces from `Person` are weak in close-up. This style does not need them: use another head, a hat, the back, or a real old portrait you may use.
- `bits::hand(pose, height, left)` looks from the back of the hand, fingers up. To let it come from above turn it by 180 to 210. Pin it at the fingertips, so that `at` is the point it touches: pointing about 34 percent of the width and 14 percent of the height, pinching about 25 and 37 percent.
- `parts::Eye e;` with `open`, `gaze`, `pupil`: render it, cut an almond around the lids with `keep`, make four states for a blink. Give its white the paint `vary` with `e.irisInk(p)`.
- Dress people correctly for place and time, from your research, not from clichés.

## 7. Animals and plants
Take an old plate first: books of natural history are full of them and nothing you build looks better. Colour plates keep their colour with `litho`. If you must build: spine line, masses along it, then legs with the right number of joints. Animal pupils: `parts::Eye::Bar` for octopus, goat and sheep, `Slit` for cat, snake and fox, `lashes = false`.

## 8. Free 3D models
Poly Haven (CC0), Smithsonian 3D (CC0 items), NASA 3D Resources, Quaternius and Kenney (CC0), Sketchfab (needs a login, filter by CC0 or CC-BY and give credit). Formats that load: glb, gltf, obj, stl, ply, without Draco compression. `m.info()` lists size and parts, `m.fit(2)`, `m.drop("Floor")`, `m.paint("saddle", .8f)`, `m.upright('z')`. No famous characters, brands or game rips.

## 9. The one-second test
Render a still, open it, look away, look again. Can a stranger say what the two things are **and** that they are one new thing? If they see only two things, bring them closer: same scale at the joint, a brad, a shared shadow. If they see only a mess, take pieces away.

Watch out for accidental faces and for accidental insults: look at every pair of neighbours, not only the pair you meant.
