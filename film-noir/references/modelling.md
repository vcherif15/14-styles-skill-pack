# People, things and places that look real

## Contents
1. Study first · 2. Which way to build · 3. People: head, hair, hat, body · 4. Faces in close-up · 5. Hands and backs · 6. Props · 7. Sets · 8. Solid forms · 9. Free 3D models · 10. The one-second test

## 1. Study first
Look at three or more real photos of the period (research notes from step 2): what does a telephone, a lamp, a coat, a door of that year and city look like? Write down proportions, materials and the three features that make it this thing. Black and white helps you with detail and punishes wrong outlines.

## 2. Which way to build
| Subject | Best way |
|---|---|
| A person, also very near | `Actor` with its own face mix, hair, hat, coat |
| A real person | a photo with permission, or a free archive picture on a table or wall. Never build a real person's face |
| Rooms and streets | the sets in `noir::`, changed for the story, or your own walls |
| Objects | `make::` forms, `meshed(...)`, or a free model |
| Crowd | five or six actors with other faces and hats, far away, in haze |

## 3. People
```cpp
Actor a(Head::Man1);                                   // Woman1 Woman2 Man1 Man2: neutral heads that show nobody
a.head.blend(Head::Man2, .4f);                         // a new face for your story. Do this for every main person
a.cut = Cut::Slick;  a.hat = HatShape::Fedora;         // None Slick Short Waves Bob Bun  /  None Fedora Wide Pillbox Cap
a.hairdo.colour = {.08f, .05f, .03f};  a.hairdo.grey = .3f;  a.hairdo.length = .9f;  a.hairdo.parting = -.03f;
a.neck = Neck::Tie;                                    // Open Tie Bow. a.tie: its material. a.collar = false: no shirt collar
a.body.top = parts::Top::Coat;  a.body.collarUp = true;  a.body.belt = true;  a.body.handsInPockets = true;     // Shirt Coat Jacket Dress
a.body.coat = mat::fabric({.05f, .045f, .04f}, 1000);  a.felt = mat::fabric({.03f, .03f, .03f}, 1100, .7f);
a.body.walk(t * .9f);                                  // or stand(), sit(.45f), handR = {..}: see engine.md, section 11
a.head.look = -20;  a.head.nod = 5;  a.head.tilt = 3;  // turn the head with these, not with body.look
a.head.hard(.5f).alive(t);                             // mood, then small life
a.play(f, "clerk", at(1, 0, -2).turn(30));             // name: one per person. Builds head, hair, hat, collar and body
const V e = a.eyes(at(1, 0, -2).turn(30));             // for camera, focus and lamp
```
- `a.still = true` when neither head nor body moves: much faster. The meshes are kept under the name, so another pose needs another name.
- `a.play(f, name, place, false)` shows only the head with bare shoulders, middle of the head at the place.
- 1.8 m tall. `at(..).size(.94f)` for smaller people. Two people in a scene differ in height, hat, coat and face.
- Dress people from research, not from a costume box. A nurse, a baker or a clerk is more interesting than the tenth trench coat.
- Weight: one hip higher, shoulders against hips, head turned, hands with something to do.

## 4. Faces in close-up
- `a.head.detail = 2`, `a.bodyDetail = 2` for a face that fills the picture.
- Values 0..1: `blink wide browUp worry browDown squint smile open pucker press stretch winkL winkR`; degrees: `gazeX gazeY`. Moods: `calm() hard(k) sad(k) shock(k) glad(k)`. Small amounts convince, .2 to .5. Film faces do little.
- Eyes lead: first the gaze goes, a quarter second later the head follows.
- `tone` 0 to 1 skin, `iris`, `stubble`, `lips` with `lipColour`, `liner`, `lashes`, `brows`, `wet` for rain and sweat.
- Eyes need a light point. If they look dead, move the key until it shows in the eye, or add a very weak bulb near the camera.
- Side light is kind to these heads, flat light is not. Speech in close-up is weak (no lip sync): let the voice speak while we see the listener, a hand or the back of a head.
- Another head: any licensed or CC0 model works too. Load it with `Mesh::load("assets/head.glb")`, scale it to .23 m from chin to top (`m.fit(.30f)` with neck and shoulders), use `mat::skin(.25f)` for the skin part, add hair and hat from here with `Hairdo` and `hatMesh`, and write the licence into `credits.md`.

## 5. Hands and backs
Noir tells much without faces: a back with a hat, gloves, a hand on a rail, feet on stairs, a shadow. `parts::Hand` for close-ups (`curl[]`, `pointing()`, `pinch()`), always from the side the thumb shows, half of it in the dark.

## 6. Props
Ready: `noir::telephone deskLamp hangingLamp streetLamp drink ashtray suitcase car neon`, meshes `bottleMesh(kind) dustbinMesh crateMesh blindsMesh suitcaseMesh telephoneMesh carMesh hatMesh`. The car is good from about 4 metres, in side light. Change size, material and wear for every film. The one prop that carries the story deserves its own form and three rounds of work.

## 7. Sets
`noir::streetCorner office stairs station bar phoneBooth alley docks` build walls, lamps and air, and give back a `Place`: `mark` and `turn` (where a person stands), `second` (another place or a table), `lamp`, and a camera that works. Use them as a floor plan: add your own things, take away lamps, choose another frame. A set on its own is not a story, and viewers notice when two films share a room.
Houses: `noir::Front q; q.w = 14; q.floors = 4; q.bays = 5; q.lit = .1f; q.escape = true; noir::front(f, "name", q, at(..).turn(..));`
Own rooms: walls overlap by a few centimetres, `f.window(...)` where the sky comes in, holes with `make::board({outer, hole}, .2f)`. Build only what the camera and the light can see.

## 8. Solid forms
Big masses first, then parts, then rounded edges, then small things. Turned things with `make::lathe`, cut-out things with `make::board`, bent things with `make::tube`, everything else with `meshed(...)` from `solid::` forms. Look at them in `film passes` (first picture, clay) before you give them materials.

## 9. Free 3D models
Poly Haven, Smithsonian 3D (CC0 items), Quaternius, Kenney (CC0), Sketchfab with the CC0 filter. glb, gltf, obj, stl, ply, not Draco-packed. No famous characters, brands or game rips. Source and licence into `credits.md`.

## 10. The one-second test
Look at the still, look away, look again: can a stranger say who, where and what is wrong? Then squint: is there one bright place and one big black shape? If not, change in this order: lamp, camera, outline, detail.
