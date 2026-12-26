# Sketchpad

A reconstruction of Sketchpad, the drawing system of Ivan Sutherland (1963),
with the drawings in space of Timothy Johnson (1963) and the solids with
hidden lines of Lawrence Roberts (1963), as a program of Vitral.

It is not a program that draws lines and later remembers them: a drawing is
made of points, lines, arcs, instances of other drawings and *constraints*
between them, and the program keeps the constraints true while something
moves.

The specification is in
[doc/sketchpadImplementationPlan.md](../../../../doc/sketchpadImplementationPlan.md),
and what was decided where the sources say nothing in
[doc/sketchpadDecisionsLedger.md](../../../../doc/sketchpadDecisionsLedger.md).

## Variants

One program with three outputs. `run.sh` starts the first one that can be
built; `SKETCHPAD_VARIANT` selects other.

| Variant | Script | Output |
|---|---|---|
| [vulkan14](src/vulkan14/README.md) | `runVulkan14.sh` | A window with a simulated CRT and the panel of buttons |
| [tek4014](src/tek4014/README.md) | `runTek4014.sh` | A Tektronix 4014 terminal, as the one that xterm emulates |
| [headless](src/headless/README.md) | `runHeadless.sh` | None: scripts, images and AI agents |

```bash
./run.sh --demo historical        # the historical examples, one after other
./run.sh --scene flange           # start with one of them
./runTek4014.sh --bits-per-second 9600
./runHeadless.sh --scene truss --capture output/truss.png
```

All of them share the commands, the drawings and the demos: only the output
and the source of the pen change. The kernel is in the library
(`vsdk/toolkit/environment/sketchpad`), and it knows nothing about windows.

## Drawing

The mouse (or the crosshair of the terminal) is the light pen: what it points
at is the thing that a command takes. Each command has a button in the panel
and a key. As in 1963, an empty drawing shows the word INK, until something is
drawn.

| To | Do |
|---|---|
| Draw lines | `d` at each point, `s` to end. The line that ends on a point, line or arc stays joined to it |
| Draw a circle or arc | `c` at the center, `d` where it starts, turn, and `s` |
| Move | `m` over the thing, take it to its place, `s`. Over other thing of its kind, both become one |
| Delete | `x` |
| Make horizontal or vertical | `h` over a line |
| Apply other constraint | Select the type with `]` and `[`; then `k` over each of its things |
| Fix, unfix | `f`, `u` |
| Use a drawing in other | Select it with `M`; then `i`. `t` ties, `g` designates the points that it offers |
| Copy a constrained part | Put a drawing in a slot with `5`-`8`; then `1`-`4` |
| Undo, redo | `z`, `Z` (not in the historical mode) |
| See the constraints | `K` |
| Save, load, plot | `W`, `R`, `V` |

With the mouse, a button of the panel that needs a place waits for a click in
the drawing and stays selected until `Backspace`. The right button ends a movement.

In space (`O` begins such a drawing) there are four views: top, front, side
and perspective. Each orthographic view changes two coordinates, on a work
plane that passes through the last vertex used. `l` changes the views, `y` how
the lines of the solids are shown (all, visible, or hidden ones dashed), and
`A` `E` `U` `B` turn the perspective. `J` puts a box, `C` makes a face with the
designated points, `I` a solid with the faces, and `?` says if the solids are
right.

`Esc` ends the program, at any moment; if the drawing has changes that are not
saved, it asks for the key again. While a text is written it only leaves the
text.

## Modes

| Mode | What there is |
|---|---|
| `historical-1963` | Only what the thesis of Sutherland has. No undo, no drawings in space |
| `synthesis-1963` | Also the drawings in space and the solids of 1963 |
| `vitral` | Everything (default) |

`H` changes it, and `--mode` gives the first one.

## Scenes and demos

The scenes of [etc/sketchpad/scenes](../../../../etc/sketchpad/scenes) are the
examples of the theses. Each one has the finished drawing and the script that
makes it, step by step; `historical` is the demo with all of them. The scenes
of the user are saved in `--scenes`, and never replace those.

During a demo (`D`), space pauses it, `{` and `}` change the scene, `(` and
`)` the speed, and `Backspace` ends it and gives the previous drawing back. Any
other action pauses it.

## AI agents

`--mcp` starts a Model Context Protocol server in the running program: an
agent draws, constrains, solves, looks at the drawing, saves scenes and
presents demos with the same commands as the user, who sees it at the same
time. For example, with Claude Code:

```bash
./run.sh --mcp
claude mcp add --transport http sketchpad http://127.0.0.1:8963/mcp
```

or without a window, started by the agent itself:

```bash
claude mcp add sketchpad -- /path/to/Sketchpad/runHeadless.sh --mcp-stdio
```

It only listens on this computer, and rejects the pages of a browser that come
from other places. It has **no password**: any program of this computer can
use it while it is on. Scenes are named, never given as paths.

## Adding an output

An output implements `SketchpadDisplayOutput` (what it can do, and how it
shows a display file) and calls `SketchpadShell` with the pen and the keys.
Any renderer of `Calligraphic2DBuffer` can be used with
`SketchpadCalligraphicExporter`, which gives a buffer for each class of line.
Add its folder in `src/`, a line in `CMakeLists.txt`, and its checks (section
15.1 of the plan).

## Tests

The kernel is tested with the library (`Sketchpad*` in `vitral_base_tests`):
each scene is played and compared with
[etc/sketchpad/expected](../../../../etc/sketchpad/expected).
`SKETCHPAD_UPDATE_EXPECTED=1` writes those files again, after a change that is
wanted. `sketchpad_output_tests` checks the 4014 without a terminal.
