# Building life that is right

## Contents
1. Research questions · 2. Which way to build · 3. Sizes · 4. Which dye goes where · 5. A cell, step by step · 6. Common parts · 7. Tissue and patterns · 8. Real micrographs · 9. The one-second test

## 1. Research questions
Answer these from sources before you build. Two sources for anything surprising.
- Exact name: species, or tissue and organism. "An amoeba" is a shape, *Amoeba proteus* is a thing you can check.
- Size in um, and how thick it is.
- Which parts are visible in light microscopy, with names and places? Which are too small (ribosomes, membranes as such, viruses, single molecules)?
- What does it NOT have? Bacteria have no nucleus. Animal cells have no wall. Mammal red blood cells have no nucleus. Diatoms are brown, not green. Few single cells have an eye, some have a red spot that is not an eye.
- How many: cilia rows, flagella, chromosomes, chloroplasts?
- How does it move, how fast, and is the film in real time, slowed or time lapse?
- Which stain do people really use for it, and does it survive that stain? Strong stains kill: a cell that swims in haematoxylin is wrong. Weak neutral red and methylene blue can be used on living ones.

Write the answers into `research.md`. Not found: leave the part out, or write "simplified" into the plan.

## 2. Which way to build
| Subject | Best way |
|---|---|
| Single cells, animals of a few hundred um, eggs | closed bodies (`s.body`) with beads and threads inside |
| Round and turned things: yeast, bells, drops | `Turned` or `solid::ellipsoid` |
| Worms, tentacles, stalks, algae threads | `Tube` as a body, or a thick strand |
| Bacteria | short strands, r .3 to .5 um, hundreds of them |
| Tissue, leaf skin, wood, muscle, blood smear | a field, with `Tissue` for the cells |
| Diatoms, pollen, butterfly scales | field with pattern; pollen as a body with spines as short strands |
| Crystals | `s.plate`, angles from the substance |
| A face, a whole insect, a whole plant | wrong size for this style. Show one part, or mix in another style |

## 3. Sizes
| Thing | um | Thing | um |
|---|---|---|---|
| Bacterium (rod) | 1 x 2 to 4 | Yeast | 5 to 10 |
| Human red blood cell | 7 to 8 | White blood cell | 10 to 15 |
| Human cheek cell | 50 to 60 | Human egg | about 120 |
| Human sperm | head 5, all 50 to 60 | Paramecium | 150 to 300 |
| Amoeba proteus | 250 to 750 | Onion skin cell | 200 to 400 long |
| Pollen | 10 to 100 | Diatom | 10 to 200 |
| Cilium | .25 thick, 5 to 20 long | Hair, human | 60 to 80 thick |

These are ordinary textbook ranges. Look up your own species. Fields that work: 30 um for bacteria, 60 to 120 um for one cell, 300 to 600 um for a small animal or tissue.

## 4. Which dye goes where
| Dye | Goes to | Leaves pale |
|---|---|---|
| Haematoxylin | nuclei, chromosomes | plasma |
| Eosin | plasma, muscle, collagen, red blood cells | nuclei |
| Methylene blue | nuclei, bacteria, slime | fat |
| Safranin | wood, cork, plant nuclei | thin cellulose walls |
| Fast green | cellulose walls, plasma | wood |
| Iodine (Lugol) | starch turns blue-black, the rest yellow-brown | |
| Neutral red | acid food vacuoles of living cells | nucleus |
| Acetocarmine | chromosomes | plasma |
| Crystal violet | bacteria with a thick wall (Gram positive) | the others, which safranin then colours red |
| Toluidine blue | nuclei blue, mucus and cartilage purple | |

Fat and air take none of them. Chlorophyll is a colour of its own, and most stains cover it.

## 5. A cell, step by step
1. **Outline** as a closed body, thickness about half to a third of the width: cells on glass are flat. Look at it without dye. The relief alone must already look like the real one.
2. **Skin:** `stuff::membrane()` .3 to .6 um (thicker than life, or it vanishes), plants `stuff::wall()` 1 to 2 um.
3. **Kernel:** a bead or a body of its own, a little off centre, with one or two darker dots (nucleoli). The second dye belongs to it.
4. **Holes and drops:** vacuoles with negative path, oil with strong path. Plants: one huge vacuole, the plasma is a thin layer at the wall.
5. **Grains:** 100 to 300, most of them tiny (`powf(rnd(i), 3)`), with `Slide::brown`, streaming slowly.
6. **Outside:** hairs, slime, neighbours, something soft behind.
7. **Movement** of the whole, then of the parts, a little later.

Give every copy its own size, turn, phase and number of grains through `rnd(id)`.

## 6. Common parts
- *Kernel with a waist or a C shape:* a strand with thickness: `s.strand(points, [](float u) { return 2 + .3f * sinf(u * 12); }, stuff::nucleus().dyed(0, .2f))`.
- *Contractile vacuole:* radius `R * powf(w, .45f)` while w goes 0 to .92, then shut within a blink.
- *Food vacuole:* a dyed bead with four to six small grains in it, moving on a loop.
- *Chloroplasts:* beads or short thick strands with own colour .08 to .15, lying along the wall.
- *Mouth with hairs:* two rows of cilia, one phase shift per hair, grains that follow a curve into the opening.
- *Cell that crawls:* `solid::melt` of three to five spheres that move on, the front one first.
- *Chromosomes:* V shapes from strands, r .4 to .8 um, strong second dye.
- *Slime, clouds:* beads with soft edge and `stuff::mucus()`.
- *Muscle:* stripes of 2 to 3 um across the fibre as a sine in the field.
- *Red blood cells:* a torus melted with a flat disc: thin in the middle, so the middle is pale. No nucleus in mammals.

## 7. Tissue and patterns
`Tissue::loose` for skin of a leaf or an onion, `Tissue::files` for roots, wood and muscle. Use `c.wall` for the wall and the thin plasma layer, `c.id` for what differs from cell to cell. Set nuclei with a loop over `tissue.seed`. Real tissue is not a net of equal cells: change size from one side to the other, add a vein, a gap, a pore with two bean-shaped guard cells.

Patterns (pores of a diatom, stripes, scales): spacing from the source, then `sinf` or a hex grid, and `Optics::colour` up. If the spacing is below 4 page units it flickers: come closer or leave it out.

## 8. Real micrographs
Look at them, do not copy them: a photo has an author, and the exact arrangement in it is the author's picture. Places with good pictures and clear labels: university histology atlases, museum and herbarium pages, Wikimedia Commons, the Cell Image Library, species pages of protist collections. Every picture has its own licence. If a real photo shall appear in the film itself, take one that is public domain, CC0 or CC BY and name author, link and licence in `credits.md`.

## 9. The one-second test
Render a still, look away, look again. Would a biology teacher name it in one second, and find nothing wrong? If not, change in this order: outline and proportions, relief and focus, the big inner parts, dye strength. Detail comes last.
