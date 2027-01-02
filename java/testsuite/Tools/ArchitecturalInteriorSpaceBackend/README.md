# ArchitecturalInteriorSpaceBackend

Keeps the interiors of buildings of one floor, and edits them with commands that arrive by HTTP: rooms, corridors,
partitions, doors, windows, materials, furniture, lights and sound. An AI agent edits them too, as [MCP.md](MCP.md)
says. Its plan is
[architecturalInteriorEnvironmentsWithBSPAndRadiosityPlan.md](../../../../doc/agents/architecturalInteriorEnvironmentsWithBSPAndRadiosityPlan.md).
The page that edits them is the virtual world of
[DistributedAudioSetup](../../../../typescript/testsuite/Tools/DistributedAudioSetup/README.md).

```bash
./run.sh                               # the environments of ~/VITRAL/auralizationEnvironments
./run.sh --environments /tmp/interiors # the ones of another folder
cd java && gradle :testsuite:Tools:ArchitecturalInteriorSpaceBackend:test
```

The light is computed by `rpk` of rpkCpp, which has to be built; without it, the rest works.

The tests also use `rpk` with the exported models when `RPK_BIN` names it and `LD_LIBRARY_PATH` has its libraries, as
`cpp/scripts/renderpark_env.sh` of rpkCpp leaves them; otherwise they skip it.

## Options

```
Usage: ArchitecturalInteriorSpaceBackend [options]

Keeps the interiors of buildings that are edited from the page of
DistributedAudioSetup, or from other programs.

Help options:
  -h, --help
      Print this help and exit.
  --print-configuration
      Print the value of every option, as a command line that gives the same
      configuration, and exit.

Server options:
  --environments FILE
      Folder of the environments, with one folder for each one. It is made when
      it does not exist. Default: ~/VITRAL/auralizationEnvironments.
  -s, --sounds FILE
      Folder of the sounds of the sources, the same one that
      DistributedAudioSetup explores. Default: /samples/music/mp3/SoundEffects.
  -p, --port PORT
      Port of the server, which only answers to this computer. Default: 4203.
        Range: 1 to 65535.
  --renderpark-home FILE
      Folder of rpkCpp, already built, whose program rpk computes the light.
      Default: /paradigmas/master/algoritmos_basicos_3d/renderpark/rpkCpp.
  --job-timeout-seconds SECONDS
      Longest time of a calculation of light. A longer one is stopped. Default:
      600.
        Range: 1 to 86400.
```

## Requests

| Request | Answer |
| --- | --- |
| `GET /environments` | Names, dates and `files`: the derived ones that exist, with `file`, `hash` and `isStale` |
| `POST /environments` `{"name"}` | Makes an environment without elements, and gives it |
| `GET /catalog` | The kinds of `furniture`: `kind`, `name`, `category`, `place` (`floor` or `wall`), `elevation`, `parameters` with their limits, `slots` with their usual material, and the `faces` of the usual piece around its origin |
| `GET /environments/{name}` | `revision`, `canUndo`, `canRedo` and the `environment` |
| `POST /environments/{name}/commands` `{"revision", "command"}` | Executes and saves a command. In place of `command`, `"action": "undo"` or `"redo"` |
| `POST /environments/{name}/checks` `{"revision", "command"}` | What the command would change, without doing it: its `result`, and the `outlines` of what it would add or update, each one with `element`, `outline`, `bottom` and `top`; a piece of furniture has one for each part |
| `GET /environments/{name}/meshes` | The surfaces to draw: `points` (x, y, z), and `surfaces` with `element`, `surface`, `material` and `patches`, which are numbers of points. The box of a light has no `material`, and its `surface` is `emission`, `side` or `top`. Also the `walls` whose openings are measured, from `start` to `end` with the air at the left, and the `openings` with their outline. It waits until the mesh of the last revision is made |
| `GET /environments/{name}/sounds` | The `sounds` of the sources that have one: `element`, `sound`, `isFound`, and the `size` of the file in bytes when it is there |
| `POST /environments/{name}/mgf` | Makes `scene.mgf` from the environment as it is saved, and gives its `file` and its `content`: how many `faces`, `materials` and `lights`. Without rooms it is 422 `noModel` |
| `POST /environments/{name}/bsp` `{"walls", "furniture"}` | Divides the space of the environment as it is saved in convex cells that no surface crosses, in `bsp.json`, and gives its `file`, the `milliseconds` of the division and its `content`: how many `polygons`, `planes`, `nodes`, `leaves` and `cells` of each kind, and the `depth` of the tree. With `walls` (false without it) the outside of the walls enters too, and with `furniture` (true without it) the pieces that are `acoustic`, each one as a box |
| `POST /environments/{name}/radiosity` `{"quality", "device"}` | 202, with the job that computes the light of the environment as it is now. `quality` is `draft` (the default) or `final`, and `device` is `gpu` (the default) or `cpu`. Without lights it is 422 `noLights`, and without `rpk` 503 `noSolver` |
| `GET /jobs`, `GET /jobs/{id}` | The calculations: `id`, `name` of the environment, `quality`, `device`, `state` (`queued`, `running`, `done`, `failed`, `canceled`), `iteration` of `iterations`, the `message` of a failure, and the last lines of the `log` |
| `DELETE /jobs/{id}` | Cancels it. One that ended does not change |
| `GET /environments/{name}/files` | The derived `files` that exist |
| `GET /environments/{name}/files/{file}` | A derived file (`scene.mgf`, `radiosity.wrl`, `radiosity.log`, `bsp.json`), with its hash in `ETag`, and `X-Is-Stale` |
| `POST /mcp` | The same commands, and images, for an AI agent: [MCP.md](MCP.md) |
| `GET /events` | Server-sent events: `connected`, `created`, `environment` (the answer of each accepted command), `mesh` (there is one of that revision) `meshFailure`, `file` (a derived file was made) and `job` (a calculation advanced or ended) |

- **Revision.** It is the last one that who edits has seen. With an old one the answer is 409 `staleRevision`, with the
  last one, and nothing changes. It grows with each change, also between executions of the program.
- **Problems** have `problem`, `message` and `elements`. A broken rule is 422, and a text with a wrong form is 400.
- **Mesh failures.** Some buildings keep the rules and cannot be a solid of Vitral, as two rooms whose walls touch only
  along an edge. `meshFailure` has the `elements`, and then the command is undone, with its `environment` event. It is
  not undone (`isUndone` is false) when the file was already so, and then `meshes` answers 422.
- **Events.** A client reads the environments after `connected`, and then it loses no change. One that is too slow is
  disconnected, and begins again. `"reloaded": true` says that another program changed the file.
- **Files.** Each environment is `<name>/environment.json`. It is written beside and then renamed, so a failure leaves
  the last version. When another program changes the file, it is read again and the list of undo is lost. Environments
  are deleted in the folder, by hand.
- **Derived files.** `manifest.json` has the SHA-256 of each derived file, the one of the description that it was made
  from, and the version of what made it. When one of them is not the same, the file is stale; it stays until it is made
  again. To undo a change makes it right again. The sources and the microphones are not part of what is compared, as they
  do not change the light; for `bsp.json` the lights are not either.
- **Radiosity.** One calculation at a time; a new one of an environment takes the place of the one that waits. It ends
  with a message when there is no GPU, when `rpk` fails or when its time ends, and it never changes the device by itself.
  The solution that was saved stays until there is another one. What is running is stopped with the backend.
- **Access.** It listens only in 127.0.0.1, and refuses a `Host` or an `Origin` that is not of this computer. The body of
  a request is `application/json`, of 4 MB at most.

## Parts

| Package | Content |
| --- | --- |
| `interiors.model` | `Environment` and its elements. All of them are immutable |
| `interiors.catalog` | The kinds of furniture (`FurnitureCatalog`), made of convex blocks |
| `interiors.commands` | One class for each command; `EnvironmentEditor`, where a command works; `EnvironmentHistory`, with undo and redo |
| `interiors.rules` | What every environment fulfills (`EnvironmentRules`), and what is behind an opening (`OpeningSide`) |
| `interiors.planar` | Points, polygons and walls seen from above, and the grid |
| `interiors.io` | `JsonFormat`: environments and commands in JSON |
| `interiors.shape` | The solid of the building (`ShellBuilder`), and its surfaces with their names (`BuildingSkin`), and the ones of the furniture (`FurnitureShape`) |
| `interiors.mgf` | `MgfExporter`: the environment as MGF, for the calculation of its light |
| `interiors.radiosity` | The calculations of light: their queue (`RadiosityQueue`), and how `rpk` is called (`RenderparkProgram`) |
| `interiors.acoustics` | The polygons that the sound finds (`AcousticModel`), the space divided by them (`BspExporter`), and its file when it is read (`DividedSpace`) |
| `interiors.store` | The folder (`EnvironmentStore`), its derived files (`DerivedFiles`), and the environments in use with their revision (`Workspace`) |
| `interiors.access` | Who uses the environments (`Visitor`), by a request or by an agent, and the problems that both are told |
| `interiors.server` | The requests, the events, and who can make them (`AccessPolicy`) |
| `interiors.mcp` | The protocol of the agents (`McpEndpoint`), the tools (`ToolBox`) and their texts (`ToolTexts`) |
| `interiors.view` | The plan of a building, as an image (`PlanDrawing`) |

- Units are meters and degrees, and Z is up.
- A command makes another environment, and all the rules are checked over it. One that breaks a rule changes nothing:
  its `InvalidCommandException` has the rule and the ids of the elements.
- To undo is to return to the previous environment, so its JSON is the same. The id of an element that was undone is not
  given to another one while the history exists.
- A field or a command that is not known is an error.
- Each command is a tool of the agents. Its arguments come from its record; what each one is has to be written in
  `ToolTexts`, and without it the program does not begin.

## The cells

`bsp.json` is the input of the tracing of beams. Everything in it is named by its number in its list, from 0:

- `planes`: a, b, c and d of ax + by + cz + d = 0. `nodes`: the plane, the front and the back of each one, where a node is
  its number and a leaf is -1 less its number. The front is where the plane is positive.
- `leaves`: the `bounds` of each cell, its `polygons`, and its `kind`: `air`, `wall`, `furniture` or `outside`, by what is
  in its middle. A cell is what the planes of its nodes leave of the `domain`, which is the box of the building with a
  meter around it.
- `polygons`: the `plane`, the `corners` from the air, the `acoustic` material, and the `surfaces` of the environment that
  it covers. Neighbors that sound the same are one polygon.
- `tolerance` and `splitWeight`, with which the planes were chosen, and the `settings` of the request.

Without the outside of the walls, as in [FUNK1998], a cell behind a wall can have the wall and what is after it.

## Names

- **Elements**: `room-1`, `opening-3`. The number is of the whole environment.
- **Walls**: `wall-2` of a room begins in its corner 2. A corridor has `right-1`, `left-1`..., at the sides of the part of
  its axis that begins in the point 1, and `start` and `end`. A corner keeps its id when others are added or removed.
- **Surfaces**: the walls, `floor` and `ceiling`; `walls` is all the walls of a space. An opening has `sill`, `lintel`,
  `jamb-start` and `jamb-end` (group `frame`), and `leaf-inner` and `leaf-outer` (group `leaf`). A partition has `left`,
  `right`, `start`, `end` and `top` (group `sides`). A piece of furniture has the slots of its kind, as `top` and `legs`.
- **Furniture**: its `position` is the center of its rectangle, and its front looks to -Y when `yaw` is 0. A piece of a
  wall goes to the nearest one, at less than 1 m; its `position` is the middle of the lower side of its back. `parameters`
  has only the sizes that are not the usual ones. What is on a piece, or in a wall, goes with it.
- **Lights**: a `ceilingPanel` takes its height from its ceiling, whatever `z` it is given; a `lamp` has its own, and so
  has a `hangingLamp`, with its cord to the ceiling; a `deskLamp` takes it from the piece of furniture, or the floor, that is
  under it; the `daylight` has a `window`, and no place. `emittance` is in W/m². Nothing can touch a light.

- **Sound**: `source-1`, `microphone-2`, `set-3`. In an `orientation` with all at 0 the front looks to +X; `yaw` turns it to
  the left, `pitch` takes the front up, and `roll` turns it around its front, in this order from the outside. `element_turn`
  turns an element by an `angle` around the vertical, or around an `axis` in a source, a microphone or a set. A set turns
  around its head, or the middle of its members. The ears of a head are always its own.
- **Sound of a source**: `sound` is the path in the folder of `--sounds`, with one character for each byte of its name, as
  the page has it. A path that leaves the folder is refused; a file that is not there is not an error, and `sounds`
  tells it.

A surface shows its own material, or the one of its group, or the default of its kind; furniture, the one of the
catalog.

## Example

`etc/fixtures` has the models Box, Rooms, Suite, Classroom and Office: the commands of each one and the environment that they make.

```json
{ "command": "batch", "commands": [
  { "command": "room_add", "x": 0, "y": 0, "sizeX": 4, "sizeY": 5 },
  { "command": "room_add", "x": 4.1, "y": 0, "sizeX": 5, "sizeY": 5 },
  { "command": "opening_add", "kind": "door", "host": "room-1", "surface": "wall-2", "distance": 2 } ] }
```

The second room goes to x = 4.15, where only one wall is between both. With `"snap": false` it stays where it was asked
for, and then it is refused, because 0.1 m is not enough for a wall.
