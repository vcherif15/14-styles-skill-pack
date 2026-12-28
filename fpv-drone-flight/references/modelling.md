# Building a big world that stays quick

## Contents
1. Study first · 2. Which way to build · 3. The order · 4. Near, middle, far · 5. World builders · 6. Your own world · 7. The ending · 8. Free 3D models · 9. Keeping it quick

## 1. Study first
Look at three or more real photos of such a place, and at one FPV film if the user has a favourite (for the flight, never for the pictures). Write down: width and height of the way, what the walls are made of and in which rhythm things repeat (columns every 4 m, houses 5.4 m wide), what lies on the ground, what hangs, where light comes in, what is broken.

## 2. Which way to build
| Subject | Best way |
|---|---|
| Wood, ruin, canyon, cave, old lane, steel hall, ship | `world::`, changed by its plan, then your own things next to the line |
| Ground | `world::groundUnder` + `terrainAround`: keeps its distance to the flight and rolls away from it |
| Walls that follow the way | `make::sheet` with `fl.along(s) + fl.side(s) * width` |
| A row of something | loop over `s`, `upright(fl.along(s) + ..., fl.heading(s))` |
| A few hundred or thousand things | `Crowd` |
| The ending | solid forms in code, or a free 3D model with `fit(metres)` |
| Vehicles, statues, animals | free 3D model |
| People | silhouettes far away with `parts::Person`, or none |

## 3. The order
1. Flight and map. 2. Openings, ground, walls as plain forms: the grey flight. 3. The ending. 4. Things within two metres of the line. 5. Materials. 6. Fog and light. 7. Far away: hills, lights, silhouettes. 8. Life.
Never finish the start before the ending exists.

## 4. Near, middle, far
- **Near (under 3 m):** real forms with relief, moss, wetness, broken edges. It is seen for two to five frames, blurred, so form counts more than fine detail.
- **Middle (3 to 30 m):** what the place is. Repeated pieces need three versions, other turns, other sizes, one that is broken.
- **Far (over 30 m):** outlines in fog. Simple boxes are fine, as long as the skyline is not a straight line.
- Every eight to ten metres something that is only there once: a fallen beam, a bicycle, a statue, a tree in the wall. These make the way memorable and give notes a name.

## 5. World builders
All of them take the flight and keep the way free. `span = {from, until}` in metres along the flight chains several worlds. Look at the plans in `engine.md`, change width first, then height, lamps and damage.
- `world::forest` gives back the height of its ground, so you can put things on it.
- `world::ruins`: `w` below 5 feels like a tunnel, above 9 like a hall. `broken` .1 stands, .6 is a field of stumps.
- `world::canyon`: `w` 4 narrow and dark, 12 wide and bright.
- `world::cave`: gives its own floor with water. Let a lamp or a hole show where it goes on.
- `world::city`: old lanes with shops, windows, wires. Curves are fine, radius over 20 m.
- `world::factory`, `world::ship`: light falls through holes, so let the sun stand to the side (90 to 130 degrees).
- `world::viaduct` for a first try of the ending.

They are raw material. A film in which the forest looks like the forest of the next user is a lost chance: other colours, other trees, own things, another hour.

## 6. Your own world
Copy the way a builder is written:
```cpp
static void corridorOfDoors(Frame& f) {
  static const Mesh door = make::board(outline, .06f), post = make::box(.2f, 3, .2f, .02f);
  int i = 0; for (float s = 10; s < 60; s += 3.2f, i++) {
    const V p = fl.along(s), n = fl.side(s); const V g{p.x, 0, p.z};
    if (!f.seen(p, 4, 200)) continue;                                                    // behind the camera or too far: leave it out
    for (float q : {-1.f, 1.f}) f.add(door, wood, upright(g + n * (q * 2.1f), fl.heading(s)).turn(20 * (rnd(i, 1) - .5f))).copy(5000 + i * 2 + (q > 0));   // copy: a fixed number, because things come and go
  }
}
```
`fl.near(point)` tells how far a point is from the line: `if (fl.near(p) < 1) continue;`

## 7. The ending
Spend a third of the building time here. Large things need three sizes of form: the mass (50 m), the parts (5 m), and something of human size (doors, railings, lamps, ladders). Without the smallest one it looks like a model. Haze in front of it, birds or lamps next to it, a mirror image under it if there is water. Test it alone: `film still` at the last second, look at it small. Is it a poster?

## 8. Free 3D models
Good sources: Poly Haven (CC0), Smithsonian 3D (CC0 items), Scan the World, NASA 3D Resources, Quaternius and Kenney (CC0, simple), Sketchfab (needs a login, filter by CC0 or CC-BY and give credit). Formats: glb, gltf, obj, stl, ply, without Draco compression.
```cpp
static Mesh m = Mesh::load("assets/ship.glb"); m.fit(80); printf("%s", m.info().c_str());   // biggest side 80 m
m.paint("hull", mat::rusted(.7f)); m.drop("ground"); m.upright('z');
```
Do not use models of famous characters, brands or game rips. Write title, author, link and licence into `credits.md`.

## 9. Keeping it quick
- `film still 6 a.png` and read the time. Aim for under 10 seconds.
- The same mesh added a thousand times costs almost nothing; a thousand different ones do.
- Leaves are the most expensive thing: larger leaves far away (`Crowd` with two meshes), not more than 5000 per crown.
- `Crowd` and `f.seen` leave out what is behind the camera. Things nearer than 28 m always stay, because their shadows fall into the picture.
- Light through many small lamps is fine, a glowing mesh with thousands of triangles is not.
- A flight uses 8 samples and 2 bounces by itself, because movement hides noise. `f.samples = 16; f.bounces = 3;` in the shot for dark halls and for posters.
