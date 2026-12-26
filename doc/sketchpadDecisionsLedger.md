# Sketchpad: decisions ledger

What was decided where the theses of Sutherland, Johnson and Roberts say
nothing, or say two things, while
[sketchpadImplementationPlan.md](sketchpadImplementationPlan.md) was made in
the C++ port. The defaults of its section 17 are binding and are not repeated
here; this file has their detail, and what was added to them. A later port
follows this file, and a change is recorded here with its date and reason.

Version 1, 2026-12-26. A saved drawing says which version it follows.

## Model

| Subject | Decision | Reason |
|---|---|---|
| Entities | One class for all the kinds; integer IDs, never used again, 0 is none. Pictures have their own numbers | Same tables in every port, and results that can be repeated |
| Units | 1 unit of the page is 1 inch; the scope is -1..1, and shows 3.5 units to each side at the start | The scope of the TX-2 had 7 inches |
| Instance | `(s cos a, s sin a, x, y)`, angles clockwise as in the thesis. The size is half the extent | Sutherland, chapter V |
| Merge | The older entity remains, and the constraints of the other go to it | IDs known by the user or an agent do not change |
| Picture inside itself | It is shown once and not expanded again | The thesis cuts it by size; so the drawing does not depend on the zoom |
| Undo | Complete states, up to 64, only in the mode `vitral` | Modern extension |

## Constraints and solver

| Subject | Decision | Reason |
|---|---|---|
| Variations | Numbered from 0 (`H`: horizontal, vertical; `P`: parallel, perpendicular). While a constraint has things without place, its variation is not decided | The nearest to the drawing is chosen when it is complete |
| `D` and `B` | In the historical mode they only measure points. In `vitral` a number moves the drawing only if it is fixed | Else each measure would fight with the drawing |
| Linearization | Central differences and least squares of minimum change, with damping | The numerical derivatives are those of the thesis |
| One pass | When not everything can be ordered, only the part that cannot is relaxed, and the free things adapt to it afterwards. If that fails, everything is relaxed | Guide lines without own constraints made the flange drift or collapse |
| Relaxation | One thing after other, as in the thesis. After 40 rounds, all of them together (Gauss-Newton with conjugate gradients), except in the historical mode | The bridges need thousands of rounds of the original method |
| Time | 50 ms for each position of the pen; what remains continues in the free time | The pen never waits |
| Definition copy | The copy starts turned and with the size of the two points where it goes, and the lengths that it keeps are measured again there | Arrows came out upside down, or with the length of the original |

## Pen and display

| Subject | Decision | Reason |
|---|---|---|
| Tolerance | 1/8 inch of the page at the first zoom: 0.125/3.5 of the scope | Section 17 |
| What moves | The pen does not find the lines that a constraint already joins to it | It jumped to lines that depended on itself |
| Empty drawing | The word INK is shown on the outputs while the picture has nothing, in the middle (in the top view, with four views). It is not part of the model, of the plots, nor of what the pen finds | In the thesis it is what the pen touches first ("inking-up"). Asked by the user, 2026-12-26. The mouse needs no first touch |
| Escape | Ends the program; with changes, the second time. CANCEL is backspace | Asked by the user, 2026-12-26 |
| Letters | Own font of strokes, `VectorFont` in `vsdk/toolkit/media/font`, for any program | Same picture on every output |
| Pen on the 4014 | The cursor of xterm, a crosshair of 255 pixels given by `runTek4014.sh`. The position is read only with a key or a button, and is not followed | As the terminal of 1974. Decided by the user, 2026-12-26 |
| Movement on the 4014 | Shown when it ends, with one erase of the page | Storage tube |
| Demo | Pieces of 40 ms of its own clock | Same drawing at any speed |

## Drawings in space

Johnson describes the views, not each of these rules.

| Subject | Decision |
|---|---|
| Work planes | Pass through the last vertex used, one for each orthographic view |
| End of a line over a vertex | Takes it at any depth |
| Moved vertex over other | They become one only if also the depth is the same |
| Point over a line | Stays joined only if the line really passes there |
| Movement in perspective | Parallel to the view, or along the ray with `=` |
| Views | A change of view is not undone |
| Solver | May move any point that is not fixed; the chair fixes its legs |

## Solids

| Subject | Decision |
|---|---|
| Hidden lines | Only the edges of solids are hidden, by solids. Loose lines are always seen |
| Solids that cross | Get no new edges where they cross: join them with a boolean operation |
| Two methods | Appel (of Vitral) for the program, Roberts as its oracle in the tests. On convex scenes they give the same, but for faces seen exactly on edge, which are classified as explained differences |
| Boolean operations | Of Vitral, tagged `VITRAL_CHEAT` |
| Threads | One for each view; meanwhile the previous lines are shown. The headless variant waits |

## Contract of the outputs

| Subject | Decision |
|---|---|
| Dashed lines | The device declares if it can make them; the kernel divides them otherwise |
| Storage tube of Vulkan | Same rules as the 4014, selected with F4 |
| Phosphor of Vulkan | `P7-GRAY`: as P7, with a gray afterglow of 1/12 s instead of the yellow one of 1/4 s. Asked by the user, 2026-12-26 |
| Beam order | Interlace and twinkle work on complete strokes, not on spots |
| Moving part | Takes time of the beam from the rest, which is then refreshed less often |

## MCP server

| Subject | Decision |
|---|---|
| Protocols | Handshake from 2024-11-05 to 2025-11-25, and the stateless one of 2026-07-28 |
| Access | Only 127.0.0.1; other `Origin` gets 403. No password |
| While the user moves something | A tool that changes the drawing answers with an error, and nothing changes |
| Disconnection | Does not cancel the call that is running |
| Scene | `drawing` is the finished one; `start`, optional, is where its script begins |

## Components read, not changed

`HiddenLineRenderer` has two limits that the adapter of Sketchpad avoids: with
an orthogonal camera its rays go to the position of the camera and are not
parallel, and an edge that passes through other solid is not divided there.

## Baseline and measurements

Vitral `3a1c6de26`, GCC with CMake in Release, xterm 372, Vulkan 1.4.
Xeon with 72 threads, one of them used unless it says other.

| What | Time | Target |
|---|---|---|
| Solution of the truss, 40 rounds | 6 to 7 ms | 50 ms |
| Display file of 10,000 strokes | 7 to 8 ms | 16 ms |
| Appel, 744 edges as in `CrtSimulator` | 35 ms with 1 thread, 19 with 8, 13 with 16, 14 with 72 | Above 16 ms, so it runs in other threads |
| Frame of the CRT, 1600 x 1024 | 0.33 ms | |
