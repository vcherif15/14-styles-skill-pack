# Building the inside

## Contents
1. Study first · 2. Which way to build · 3. Solid things with real walls · 4. Real anatomy and its licences · 5. The person who comes with the skill · 6. Other skeletons · 7. Recorded movement · 8. The one-second test

## 1. Study first
Look at real radiographs, cutaways, teardowns and repair manuals. Write a parts list before you code: name, material, size in cm, wall thickness, how it is fixed, how it moves. Ten to thirty parts make a thing believable, and the small dense ones matter most: screws, springs, contacts, rivets, pins. They are what people see first in an X-ray.

Mark what you know and what you assume. A part you only assume gets no label on screen.

## 2. Which way to build
| Subject | Best way |
|---|---|
| Bags, tools, toys, instruments, machines, furniture | forms with real walls, in code |
| Bottles, bulbs, bells, wheels, shells of revolution | `form::lathe`, profile up outside and down inside |
| Snail shell, horn, nautilus | rings or spheres along a growing spiral, thin walls that overlap |
| Fruit, seeds, bread, odd shapes | `form::solid` with a distance function, `solid::cut` for hollows |
| Flowers and leaves | `form::sheet` with `thin(.01f)` to `thin(.05f)`, veins and stems as tubes, exposure 3 or more |
| Clothes | a sheet that follows the body a little outside, seams and buttons as small parts |
| People and any human bone | the skeleton of this skill, section 5 |
| Animals, fossils, organs | real scan data, section 4 |
| Insects, fish and small animals without data | choose another picture, or show the thing around them. Do not guess |

## 3. Solid things with real walls
1. Shell first: the outer form with `thin()` of the true wall (tin .02, sheet steel .08, plastic .2, wood .3 to 1, glass .15 to .4 cm). For thick walls with a visible inner edge use a real inner surface: a lathe profile, `hollow()`, or the inner form put with `mat::air()` and `in` the wall material.
2. Then what fills it, then what fixes it, then what moves.
3. A part inside a solid block is put with `in`: `x.put(seed, mat::wood(), a, mat::food())`.
4. Forms of the same thing should touch, not overlap. An overlap is counted twice and shows as a dark seam.
5. Round the edges a little (`round`). Thin wires: at least 1.5 page units thick, or they flicker.
6. Look at the kit alone from three sides, then set the exposure.

## 4. Real anatomy and its licences
Checked on the web in December 2026. Read the terms again on the page of the file you take, they can change, and write source, author and licence into `credits.md`.

| Source | What | Terms, as far as we could read them |
|---|---|---|
| Comes with the skill: `engine/human.rig` | 270 pieces: all large bones, hands, feet, teeth, discs, lungs, heart, body outline of one man | from BodyParts3D, CC BY 4.0. Credit line needed: "BodyParts3D, (c) The Database Center for Life Science licensed under CC Attribution 4.0 International" |
| BodyParts3D, dbarchive.biosciencedbc.jp/en/bodyparts3d | one man, many hundreds of parts as obj, named by FMA number, very fine | CC BY 4.0 on the licence page. Older copies elsewhere carry CC BY-SA 2.1 Japan: then share-alike applies to that copy |
| Open3DModel, anatomytool.org | teaching models of the whole body, made for Blender | CC BY-SA 4.0: credit, and models you change and pass on keep the same licence |
| Z-Anatomy, github.com/Z-Anatomy | Blender atlas with thousands of named parts | CC BY-SA 4.0 for the whole. A few parts (inner ear, kidney) come from models marked non-commercial: leave those out of a channel that earns money |
| NIH 3D, 3d.nih.gov | user uploads, also bones and organs, often from CT | every entry has its own licence, chosen by the uploader. Read it before you download |
| Smithsonian 3D, 3d.si.edu/cc0 | museum objects, skulls, fossils | the items in the open access list are CC0. Others are not |
| MorphoSource, morphosource.org | CT scans of thousands of animals, skulls and skeletons | terms per file. You must name MorphoSource, the collection, the catalogue number and the DOI. Many scans, among them the openVertebrate project, are for research, education and other non-commercial use; commercial use needs written permission. A channel with advertising may count as commercial: ask first, or take another source |

How to use a scan:
1. Open it in Blender. Keep the parts you need, give them clear names, scale to centimetres, close holes (3D-Print Toolbox, Make Manifold), Decimate to under 300,000 triangles in total, apply all transforms, export as glb without compression.
2. `static Mesh m = Mesh::load("assets/skull.glb"); printf("%s", m.info().c_str()); static Form skull = form::from(m);` Then check `skull.open`: a few open edges are fine, hundreds are not. `m.fit(14)` makes the biggest side 14 cm and puts it on the ground.
3. Bones: `mat::bone().thin(.1f, .15f)`, a hard outside and a spongy inside. Small animals: thinner walls and a higher exposure.

Never model bones or organs by hand to fill a gap. If there is no data, say so to the user and offer a shot that does not need it.

## 5. The person who comes with the skill
Real bones of one man, 165 cm tall, feet at y = 0, looks along +z. **His right hand is at -x**, so with the camera in front of him it is on the left of the picture.
```cpp
Human h; h.place = At().move(0, 0, 0).turnY(30); h.height = 1.05f;
h.walk(phase);                       // one stride per 1.0. Move him: place z = h.stride() * phase
h.sit(46);                           // height of the seat in cm. h.stand() goes back
h.look = 20; h.nod = 10; h.tilt = 5; h.jaw = 12; h.bend = 15; h.twist = 10; h.lean = 4;   // degrees
h.right.forward = 70; h.right.out = 20; h.right.elbow = 80; h.right.palm = 72;            // arm by angles: palm 0 forward, 72 to the body, 150 back
h.right.reach = true; h.right.to = {-20, 103, 34}; h.right.along = {0, 1, 0};             // or: the hand closes around this point, the handle runs along this line
h.right.palmTo = {0, -1, 0}; h.right.firm = .5f; h.right.tip = 2;                         // palm looks down; tip 2: the index fingertip goes to the point instead
h.fist(h.right, .8f); h.right.curl[1] = .1f; h.right.spread = 4; h.right.touch[2] = 72;   // fingers 0 thumb .. 4 little. touch: bend until the tip is at this height
h.legL.forward = 40; h.legL.knee = 70; h.legL.foot = -10; h.hips = 20;                    // legs by angles, hips lower by cm
h.flesh = .075f; h.bone = 1; h.organs = true; h.skin = true; h.only = "right forearm";    // how he is shown
h.put(x);
```
- Things he holds go to the same point `to`. Things he wears hang on a joint: `x.put(watch, h.where(pose, "radius_left").move(0, -20, 0))`. Joint names: `printf("%s", Human::bones().info().c_str());`
- A pose needs weight: one hip higher, shoulders against hips, the head turned, hands with something to do. Look at the hands from the final camera, count five fingers.
- He is one adult man. Do not call him a woman, a child or a named person, and do not scale him to be one: other bodies have other proportions. For them find other data.
- Do not show injuries, implants or illness unless the source shows them.

## 6. Other skeletons
A glb with bones and movements (an animated horse, a robot hand):
```cpp
static Rig r = Rig::load("assets/horse.glb"); printf("%s", r.info().c_str());             // once, in main
auto p = r.pose(); r.play(p, "Walk", t); p.place = At().move(0, 0, 0); p.size = 100;      // size: from metres to centimetres
r.put(x, p, [](const Rig::Piece& q, Mat& in) -> Mat { return mat::bone().thin(.15f, .15f); });   // give back {} to hide a piece
```
Separate bones from a scan, joined by you:
```cpp
static Rig r; static Form pelvis = form::from(m, "Pelvis"), thigh = form::from(m, "Femur_L"), shin = form::from(m, "Tibia_L");
r.joint("pelvis", "", {0, 50, 0}); r.joint("thigh", "pelvis", Rig::ball(thigh, {0, 1, 0})); r.joint("shin", "thigh", Rig::between(thigh, shin));
r.hang(pelvis, "pelvis"); r.hang(thigh, "thigh"); r.hang(shin, "shin");
auto p = r.pose(); r.turn(p, "thigh", -20 * sinf(TAU * t)); r.turn(p, "shin", 25);
```
`ball` finds the middle of a ball joint from the bone itself, `between` the middle of the gap between two bones. Joints in the right place are what makes the movement look true. For a gait look at slow motion video of the animal and note which foot lands when.

## 7. Recorded movement
Free motion capture: the CMU database (mocap.cs.cmu.edu, its FAQ says the data may be copied, modified or redistributed without permission) as bvh files from the converters it links to. Check the terms of the converted set you take.
```cpp
static Motion m = Motion::bvh("assets/walk.bvh"); auto p = Human::bones().pose();
Human::bones().follow(p, m, t, {{"pelvis", "Hips"}, {"chest", "Spine1"}, {"skull", "Head"}, {"upperarm_left", "LeftArm"}, {"forearm_left", "LeftForeArm"}, {"thigh_left", "LeftUpLeg"}, {"shin_left", "LeftLeg"}, {"foot_left", "LeftFoot"} /* and the right side */}, 2.54f);
Human h; h.put(x, p);
```
The last number brings the file to centimetres (many CMU conversions are in inches or in an own unit: print `m.joints[1].offset` and compare a thigh with 43 cm). Joint names differ from file to file. Look at the first second as a contact sheet before you build on it; feet that slide or sink need another take.

## 8. The one-second test
Render a still, look away, look again. Can a stranger name the thing in one second? If not, change in this order: camera angle, the dense parts that give the outline (rim, frame, hinges), exposure, fewer layers. Detail comes last.
