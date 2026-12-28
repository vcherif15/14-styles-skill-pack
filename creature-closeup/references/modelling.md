# Building a part people recognise

## Contents
1. Study first · 2. Which way to build · 3. Eyes and lids by animal group · 4. The head around the part · 5. Skins · 6. Feathers, fur, bristles · 7. Insects · 8. Nostrils, mouths, gills, suckers, claws · 9. Invented animals · 10. Free 3D models · 11. The one-second test

## 1. Study first
Three real macro photos of exactly this species. Write into `research.md`:
- **Size:** the part in millimetres, and the eyeball. Then `Size::eye(mm)`.
- **Eye:** pupil shape in bright and in weak light, iris colour near the pupil and outside, threads or net or metal, dark ring or not, how much white can be seen (most animals: none), how far the cornea stands out.
- **Lids:** which one moves, third eyelid, lashes, colour of the lid edge, folds. No lids at all?
- **Skin:** kind (section 5), number of scales between eye and nostril, how the size changes, which way the free ends point, what sits between them.
- **Wet or dry**, and where.
- **Movement:** what moves, how far, how fast, how often. Look at a video.
- **What it does not have.** This list prevents most mistakes.

## 2. Which way to build
| Part | Best way |
|---|---|
| Eye with lids | `Eye`, with your own `face`, `relief` and `skin` |
| Snout, ear, throat, flank, foot | a distance function with `solid::` and `form::`, then `meshed` |
| Horn, claw, tongue, tentacle, antenna, whisker | `make::tube` or `Tube` |
| Insect eye | `make::ellipsoid` and `facets()` |
| Feathers, fur | `spots`, then `plumage` or `strands` |
| Teeth | `teeth()` along a jaw line |
| A whole head from further away | a free 3D model (section 10), kept in the dark |

## 3. Eyes and lids by animal group
Start values. The photo decides. Sources for the marked rows: pupils (1) Banks and others 2015, 214 land animals, PMC4643806; lids of birds and crocodiles (2) "The Various Ways in Which Birds Blink", PMC10705787; reptiles (3) the reptile eye chapter PMC7149741. Rows without a number are common knowledge: check them for your species.

| Group | Pupil | `iris` | `bulge` | Lids | `lower` | Notes |
|---|---|---|---|---|---|---|
| Cat, small ambush hunters | Slit (1) | .85 | .22 | upper lid does most | .1 | tapetum shines green or yellow |
| Lion, tiger, wolf, dog | Round | .7 | .15 | upper | .1 | big hunters have round pupils |
| Goat, sheep, horse, deer | Bar (1) | .8 | .12 | upper, long lashes | .1 | the bar stays level with the ground when the head goes down |
| Elephant | Round | .55 | .12 | upper, long lashes, deep wrinkles | .2 | amber iris, tears run down the cheek |
| Whale, seal | wide, almost Bar when small | .8 | .04 | thick, slow | .4 | flat cornea, under water no tear line: `tears = 0` |
| Owl | Round | .93 | .20 | blinks with the upper lid (2) | .1 | orange, yellow or almost black iris |
| Parrot, pigeon | Round | .8 | .10 | upper (2) | .1 | parrots change the pupil fast when excited |
| Most other birds | Round (1) | .9 | .12 | fast blink with the third eyelid, clear in ducks; lower lid when sleepy (2) | .9 | ring of small bare skin around the eye |
| Crocodile, alligator | Slit (1) | .9 | .10 | third eyelid, or lower lid up while the eye sinks in; no upper-lid blink was seen (2) | .9 | mirror in the eye shines red |
| Lizard | Round | .7 | .10 | lower lid moves more (3) | .8 | rings of tiny scales on the lids |
| Chameleon | Round, tiny | .5 | .05 | one cone of skin with a small hole (3): `up` 14, `down` 14, `corners` 16, `sharp` .5 | .5 | both eyes move on their own |
| Snake, most geckos | Slit, Round, or Beads | .95 | .06 | none, a clear scale covers the eye (3): `lids = false`, `tears = 0` | - | they never blink; some geckos lick the eye |
| Frog, toad | Bar, some Slit or heart-shaped | .95 | .08 | lower fold comes up, the eye sinks in | .9 | gold or copper net: `net` .7, `metal` .3 |
| Fish | Round, often a small gap in front | .95 | .03 | none: `lids = false`, `tears = 0` | - | silver iris: `metal` .7, `fibres` .1 |
| Octopus | Bar | .9 | .02 | skin closes like a ring | .5 | the bar stays level |
| Cuttlefish | W | .9 | .03 | skin fold from above | .2 | the W is only narrow in bright light |
| Spider | black lenses | - | - | none | - | shiny dark half balls with `chitin({.004f,.004f,.006f}, 0, 0, .04f)`, ring of hairs |

- The eyeball sits deep. From the side you see about a third of it. `up` + `down` = 60 to 80 degrees is a wide awake eye, 35 to 50 a calm one.
- Third eyelid: `third` 0 to 1 comes from the corner at the beak or nose, `nose = 1` when that corner is on the right. A bird needs about .1 s for it.
- An eye that sinks in when it closes: move the eye back and the face stays, `e.R` a little smaller, or `at(0, 0, -.004f * (1 - e.open))` for the eye item in a scene with its own head.
- Eyes are never dead still. Use `look()`.

## 4. The head around the part
The default mound is fine for a first light test. For the film write `e.face`: a distance in metres, eye in the middle, looking along +z.
```cpp
const float R = e.R; e.face = [=](V p) { V q = p * (1 / R);                       // in eye sizes
  float d = solid::ellipsoid(q - V{.5f, -1.5f, -2.3f}, {5.6f, 2.3f, 2.9f});        // cheek and head
  d = solid::melt(d, solid::ellipsoid(q - V{0, .15f, -.55f}, {1.55f, 1.2f, 1.05f}), .5f);   // the bulge around the eye
  d = solid::melt(d, solid::ellipsoid(rotZ(q - V{0, 1.3f, .1f}, 12), {1.8f, .35f, .5f}), .5f);   // brow
  return d * R; };
```
Brow, cheek and the line from eye to nostril make the species, more than the skin does. The highest point of the brow gives the mood: above the inner corner looks angry, in the middle calm, outside sad. Real animals do not have moods in their brow, so follow the photo.
`e.cover(w)` builds as much head as the picture is wide. `head()` cuts the opening for the lids by itself.

## 5. Skins
A `Relief` pushes the mesh and paints it. Choose where the pattern lies, then its kind, then the colours.
| Skin | Relief | Paint |
|---|---|---|
| Snake, lizard flank | `scales(flatRows(across, back, .010f), 0, {1.7f, 1.02f, .5f, .4f})`, keel for vipers | `gap` dark, `tip` light, `wet` .6 |
| Scales around an eye | `scales(ringRows(eye, 44), 44)`, or `pebbles(growing(eye, 40), .5f)` | same number in both places |
| Fish | `scales(flatRows(..), 0, {1.9f, 1.05f, 0, 0, .04f})` | `metal` .6, `film` 300, `lines` .4, `gloss` .08 |
| Crocodile, tortoise head | `pebbles(growing(eye, 22), .9f)` | `lines` .9, `mottle` .7, `mudded` or `algae` |
| Gecko, chameleon | `pebbles(even(.003f), .1f)` plus a few `warts` | `spots` |
| Toad | `layered(warts(even(.0135f), .45f), 1, pebbles(even(.0027f), 0), .13f)` | `lines` .35, `soft` .5 |
| Frog, newt, octopus, whale | `bare(.02f)` | `wet` 1, `soft` .6, `lines` 0, `spots` |
| Elephant, rhino, tortoise neck | `wrinkles(even(.014f))`, `layered` with small `pebbles` | `wet` .15, `gloss` .3, `mudded` |
| Horn, claw, beak | `rings(along, .004f)` in the form, material `keratin()` | - |

- `depth`: .0008 fine skin, .002 scales, .005 warts, with R = .03.
- Scale direction: free ends point away from the snout, on the lids away from the opening. In `flatRows` that is `back`.
- Warp stays on, or it looks printed. Two sizes of scale always look better than one.
- Honest distances: a steep relief on your own form needs `return d * .6f`, or small holes appear in the mesh.

## 6. Feathers, fur, bristles
```cpp
static const Mesh bare = e.headMesh(150);                                        // the body that carries them
auto sp = spots(bare, 5000, [](V p) { return .004f; }, [](V p, V n) { return len(p) > .036f; });   // how far apart, and where
static const Mesh pl = plumage(sp, {feather(.42f, .35f, 1), feather(.46f, .5f, 2)}, toTail, length, colour, .2f);
f.add(pl, plume(bars), at(0, 0, 0)).name("animal");
static const Mesh fur = strands(sp2, [](V) { return .012f; }, .00012f, lay, .25f, .4f);
```
- Feathers near the eye are tiny and stand almost upright; `length` grows with the distance. Bars and spots: in `plume(paint)`, `h.p.y` runs from root to tip.
- They overlap: length 4 to 7 times the distance between them. Too few looks like a plucked bird.
- Fur: 20000 to 60000 strands for a closed coat, radius .00008 to .0002. Mostly it is better to show the edge where fur meets bare skin. Wet fur sticks together: `messy` .5, darker, more gloss.
- Feathers and fur stand still while a lid moves under them. Keep them off the lids.

## 7. Insects
- Compound eye: `facets(radii, across, colour, deep, film)`. Look up the number of lenses. Bees and ants: dark, hairy, no shimmer. Dragonfly: big lenses above, small below. Horse flies: bands (`bandSize`). `camera` = position of the camera gives the dark spot that seems to follow you.
- The surface is `chitin()`: deep colour, clear lacquer, fine pits. Every joint has a thin line of skin, every plate some hairs.
- A real insect head is full of hairs. `strands` with 3000 to 8000, longer below the antennae.
- One drop on the eye enlarges the lenses under it. This one effect sells the size.

## 8. Nostrils, mouths, gills, suckers, claws
- `form::nostril(d, p, centre, out, along, size, open, bend, rim)`: animals that dive can close it (seal, hippo, crocodile), open it only for the breath. Dogs and cows: wet pebbled skin around, slit at the side. Birds: hole in the beak, no movement.
- `form::mouth(d, p, line, open, deep)`: cut along a `Tube`. Gums and tongue behind it as own forms, everything wet, inside dark.
- `form::slits(...)`: sharks have 5 to 7 on each side; bony fish have one gill cover instead: a plate whose back edge lifts a little.
- `form::sucker(p, r, squeeze)`: octopus arms carry two rows, squid suckers sit on stalks. Along a `Tube`: use `tube.at(u)`, `tube.radius(u)` and a radius that shrinks to the tip.
- `form::beak(p, length, high, wide, hook)`, once with `lower = true`; material `keratin()`, bare skin where it begins.
- Claws and spines: `make::tube` with a radius that ends near 0, `keratin(light, dark, .6f, 'x')`, tip darker or lighter as on the photo.

## 9. Invented animals
- Choose real donors: skin from one, eye from another, movement from a third, and say so in the concept ("lids of a crocodile, skin of an elephant, breath of a whale").
- One invention per animal. Everything else follows real rules: big animals have small eyes in relation to the head, slow lids and deep wrinkles; night animals have big pupils; diving animals can close their nostrils.
- Size with numbers: eyeball 120 mm = `Size::eye(120)`, and then a drop is really small beside it.

## 10. Free 3D models
Museum scans of skulls, horns and stuffed animals (Smithsonian 3D, CC0 items), Sketchfab with the CC0 or CC-BY filter. `Mesh::load`, `.fit(size)`, own material on top. They are good for the outline in the dark behind your part, rarely for the close-up itself: the detail is too coarse. Source and licence into `credits.md`. No models of film creatures.

## 11. The one-second test
Render a still, open it, look away, look again. Can a stranger say which part of which animal it is? If not, change in this order: outline and position of the part, pupil or opening, light direction, size of the scales, colour. Then ask the harder question: does it feel as if something is there that we do not see?
