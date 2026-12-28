# Building a subject people recognise

## Contents
1. Study first · 2. Which way to build · 3. Solid forms · 4. People and hands · 5. Animals and plants · 6. Photos · 7. Free 3D models · 8. The one-second test

## 1. Study first
Look at three or more real photos from different sides (research notes from step 2). Write down before you code:
- the outline as seen from the side you will show, because a stencil keeps only the outline and one shadow shape,
- proportions as numbers ("stem is 5 times as high as wide"),
- the three features that make it this thing and not another,
- materials and colours: matt, shiny, see-through, soft. Then decide: paper, colour or dark?
- how it moves and what stays still.

## 2. Which way to build
| Subject | Best way |
|---|---|
| Objects, tools, furniture, buildings, food | solid forms in code |
| Real person, historic place, event | archive photo or the user's photo |
| A figure in a scene, seen whole or from behind | `parts::Person` with new clothes and pose |
| A face that fills the page | photo with permission, or a free 3D model or statue scan. Do not sculpt a hero face from simple forms |
| Soft animals that bend: octopus, snake, worm, fish, elephant trunk | solid forms with `Tube`, so they can move |
| Other animals, cars, statues, complex machines | free 3D model, or solid forms if the outline is simple |
| Maps, charts, signs | flat shapes |

## 3. Solid forms
1. Big masses first (2 to 6 forms). Render from the final camera. Is the outline right? Fix it now.
2. Second level: the parts that make it recognisable.
3. Then edges and joints: round every edge a little (`round` value, `addMelt`), nothing real is razor sharp. Highlights live on round edges.
4. Repeated small parts (suckers, buttons, windows, scales, feathers) need at least 12 units across, or the knife takes them away. Leave them out where the form gets thin. Light details on a dark or coloured body read well, light on light does not.
5. Then small things: screws, seams, labels, with `Paint::vary` instead of geometry where possible.

Recipes:
- *Turned things* (bottle, lamp, bell, vase, wheel, chess piece, mushroom): `solid::lathe(p, parts::smoothProfile({{0,0},{r,h},...}))`. Start and end on radius 0.
- *Cut-out things* (sign, gear, leaf, key, star, letter): `solid::board(p, outline, thickness)`.
- *Bent things* (arm, tentacle, rope, branch, cable, smoke, handle): `Tube({points}, startRadius, endRadius)`.
- *Hollow things* (cup, bell, helmet): two lathes and `solid::cut`, or a lathe profile that goes up outside and down inside.
- *Many copies* in a ring: `solid::around(p, n)`. In rows: `p.x -= step * roundf(clamp(p.x / step, -n, n))`.
- *Cloth:* a base form plus soft folds from a few sines, thicker towards the hem.
- *Fur, grass, hair:* not single strands. One mass, a ragged outline with `noise`, strands painted with `Paint::vary`.
- *Water:* blank paper with a few dark reflections that break up; rings with `shape::ring`.
- *Glass:* mostly blank, dark thin edges, one sharp white window shape, the things behind shifted.

Keep `solid::` distances honest: if you bend, scale or fold space, multiply the result by .6 to .9, otherwise holes and stripes appear.

Markings (stripes, spots, ear tips, seams) are not geometry: paint them with `Paint::vary`, as few bold shapes. Three clear stripes say more than thirty.

Choose the pose for the outline: profile or a clear three-quarter view, legs apart, hands away from the body, tools in the air. In one flat tone everything that overlaps becomes one shape. `Render::gap = 9` cuts a paper line where one part passes in front of another.

## 4. People and hands
```cpp
static parts::Person a; a.pos = {0,0,0}; a.turn = 30; a.top = parts::Top::Coat; a.hat = parts::Hat::Fedora; a.hair = parts::Hair::Bob;
a.skin = skin; a.cloth = coat; a.legs = dark; a.hairPaint = s.paint(parts::hairPaint(DARK, PAPER)); a.hatPaint = dark; a.shoes = dark;
a.handR = {.34f, 1.45f, .30f};         // put the hand where it should be, the elbow follows
a.walk(t * .9f);  // or a.sit(.5f);    // poses, then change what you need
a.nod = 15; a.look = -20; a.buildUp(); // always call buildUp() after changing the pose
```
- 1.8 units tall, feet at y = 0, faces +z. Give each person another height (`scale` the space), build, hair and clothes, so nobody is a clone.
- A pose needs weight: one hip higher, shoulders against hips, head turned, hands with something to do.
- Faces from `Person` are fine up to a third of the page height. Closer: show hands, back of the head, silhouette, or use a photo or model.
- `parts::Hand` for close-ups: `fist(c)`, `pointing()`, `pinch()`, or set `curl[5]`, thumb first. Look at it from the final camera, check that five fingers are readable and the thumb is on the right side.
- Respect: dress people correctly for place and time, from your research, not from clichés.

## 5. Animals and plants
Soft animals (octopus, snake, slug, fish): the body as one or two melted masses; arms or tail as `Tube` with a wide soft join at the root (`addMelt` .2 to .4) and a tight one further out; then the underside with `Tube::facing`; eyes last. Animal pupils: `parts::Eye::Bar` for octopus, goat and sheep, `Slit` for cat, snake and fox, `lashes = false`.

Spine line first, then masses along it, then legs with the right number of joints (most four-legged animals walk on their toes, so the "backwards knee" is the heel). Check foot order in a gait video. For plants look up leaf shape and how leaves sit on the stem.

## 6. Photos
- Use what the user owns, or public domain and CC0: Wikimedia Commons (check each licence), Library of Congress, Smithsonian Open Access, NASA, Europeana, The Met Open Access, Biodiversity Heritage Library. Write title, author, link and licence into `credits.md`.
- 1500 pixels or more on the long side. A cut-out png keeps its shape.
- `Tone::photo(...)`, `autoLevels(.05f, .05f)`, then `cut(level, calm)` once per ink. Faces: at least 600 units high, `calm` 3 to 5 (small detail that disappears, in page units), and side light in the photo. A photo with flash from the front gives no shadow shape.
- Never show a real person doing or saying something they did not do.

## 7. Free 3D models
Good sources: Poly Haven (CC0), Smithsonian 3D (CC0 items), NASA 3D Resources, Quaternius and Kenney (CC0), Sketchfab (needs a login, filter by CC0 or CC-BY and give credit). Formats that load: glb, gltf, obj, stl, ply, without Draco compression.
```cpp
static Mesh horse = Mesh::load("assets/horse.glb"); horse.fit(2.4f); printf("%s", horse.info().c_str());    // in main, before the shots
s.models.push_back({&horse, {0,0,0}, {0,-30,0}, 1, coat});   // place, turn, scale, paint number
s.pick = [=](int model, int part) { return part == 1 ? leather : coat; };   // other inks for part 1
horse.drop("Floor"); horse.paint("saddle", .8f); horse.upright('z');   // remove a part, make a part darker, stand it up (stl files often lie down)
```
`info()` lists the size and the parts with their names. Textures make places lighter or darker and so move the border of the shadow. That usually gives crumbs: `horse.paint("", .3f)` makes the model plain. If a file cannot be read, the message says how to convert it. Models do not move by themselves: turn and place them per frame, or build moving things from solid forms.

Do not use models of famous characters, brands or game rips.

## 8. The one-second test
Watch out for accidental faces: bumps in a highlight, or two cracks next to a round shape, turn into eyes and mouths. Look for them on purpose.

Render a still, open it, look away, look again. Can a stranger name it in one second? Then squint: does the light side separate from the dark side? If not, change in this order: camera angle, outline, lamp, what stays paper. Detail comes last.
