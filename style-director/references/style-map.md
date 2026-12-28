# The 14 styles: what each one is good at

Pick by the job of the section, not by taste. "Says" is what the look tells people before anybody speaks. Get missing skills at https://wakazaka.github.io/pixel-lessons/ (free, one zip per style).

## Print and paper: fast, bold, good for ideas and words
| Style and skill | Says | Use it for | Not for |
|---|---|---|---|
| **Editorial halftone** `editorial-halftone` | "this is news, look here" | hooks, faces, one strong claim, numbers of people or things, the thing that is in colour | long walks through a place, soft moods |
| **Risograph** `risograph-print` | friendly, handmade, small press | small stories with animals and people, two ideas that meet and make a third, warm endings | cold facts, technical detail |
| **Stencil print** `stencil-print` | street, protest, order, hidden meaning | rules, symbols, crowds, pictures that hide something and show it later | soft light, faces that must look like someone |
| **Dada collage** `dada-collage` | irony, contradiction, power and money | politics of the past, advertising, machines, claims that do not fit together | sad or intimate moments, clear instructions |

## Models and places: a story you can stand in
| Style and skill | Says | Use it for | Not for |
|---|---|---|---|
| **War documentary** `war-documentary` | serious, exact, frozen in time | battles, disasters, crimes, strategy, "the minute when it changed", on a table with models | jokes, fast action |
| **Tilt shift** `tilt-shift-miniature` | "look how all of it works together" | cities, harbours, factories, festivals, systems with many parts and one hero to follow | feelings of one person |
| **Surreal** `surreal-scene` | something is wrong here | the turn, dreams, questions without an answer, last pictures that stay | explaining facts |
| **Cozy game world** `cozy-game-world` | stay a while, you are safe | arriving somewhere, memories, home, a place from another time, calm endings. It is also a web page people can open | fast action, faces |
| **FPV drone flight** `fpv-drone-flight` | wow, scale, speed | showing one big world without a cut, journeys, reveals | detail, talking, short sections under 8 s |

## Inside and near: what the eye cannot see
| Style and skill | Says | Use it for | Not for |
|---|---|---|---|
| **Spectral radiography** `spectral-radiography` | the truth is inside | bodies, bags, machines, secrets, "what is it made of" | landscapes, moods |
| **Interference stain** `interference-stain` | science, wonder, tiny life | cells, germs, pollen, tissue, how something starts | anything bigger than a hair |
| **Creature close-up** `creature-closeup` | danger, awe, alive | one part of an animal, the moment before something happens | showing the whole story of an animal |

## Light and cinema: people and tension
| Style and skill | Says | Use it for | Not for |
|---|---|---|---|
| **Film noir** `film-noir` | doubt, secrets, guilt | meetings, waiting, suspects, decisions at night | cheerful topics, much information |
| **Light and glass** `light-and-glass` | the second that changes everything | one event in slow motion: break, splash, light through things | several events, long text |

## Section jobs and first choice
| The section has to ... | First choice | Also good |
|---|---|---|
| stop the thumb in 2 seconds | editorial halftone | creature close-up, light and glass |
| explain how a thing works | spectral radiography | tilt shift, stencil |
| show how big or how many | tilt shift | halftone crowd, FPV flight |
| tell what happened, step by step | war documentary | dada collage |
| show a lie or a contradiction | dada collage | stencil |
| make people feel uneasy | film noir | surreal, creature close-up |
| show the moment of change | light and glass | surreal |
| go very small | interference stain | creature close-up |
| arrive, rest, remember | cozy game world | risograph |
| end with a picture that stays | surreal | the first style again, changed by the story |

## What it costs
Time to render one second of film (24 pictures, 1920x1080) on a normal laptop with 14 threads. Time one still of your own scene and multiply; that number is the honest one.

| Styles | One picture | One second of film |
|---|---|---|
| Editorial halftone, risograph, stencil print | 0.4 to 1.7 s | 10 to 20 s |
| Dada collage (12 drawings per second) | 1.4 to 3.5 s | 20 to 45 s |
| Spectral radiography | 0.3 to 1.3 s | 10 to 30 s |
| Interference stain | 1 to 3 s | 30 to 70 s |
| Cozy game world (needs a graphics card) | 0.3 s | 8 to 15 s |
| War documentary, tilt shift, creature close-up, FPV flight, film noir (places) | 8 to 20 s | 3 to 8 min |
| Surreal, film noir (faces) | 12 to 30 s | 5 to 12 min |
| Light and glass | 15 to 40 s, crystals more | 6 to 16 min |

So ten seconds of a realistic style can take an hour. Tell the user before stop 2 is closed, keep those sections short, and render them while the user sleeps. `--draft` pictures take 1 to 3 seconds and are good enough to judge framing and movement.

## Same family
- **C++ and ffmpeg:** all styles except cozy game world. One setup check is enough.
- **Node, Chrome or Edge, ffmpeg:** cozy game world.
- War documentary, tilt shift and surreal also write a narration. In a mixed film there is only one narrator: write it here, for the whole film.
