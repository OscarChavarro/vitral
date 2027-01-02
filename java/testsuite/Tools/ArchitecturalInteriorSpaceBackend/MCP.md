# Interiors for AI agents

The backend is a server of the [Model Context Protocol](https://modelcontextprotocol.io), by its transport Streamable
HTTP. An agent makes and edits with it the same environments as the page, which can be closed. When the page is open,
it shows each change at once.

## Configuration

Start the backend (`./run.sh`), and give its address to the agent. For Claude Code:

```bash
claude mcp add --transport http interiors http://127.0.0.1:4203/mcp
```

For other agents, as they write it in their configuration:

```json
{ "mcpServers": { "interiors": { "type": "http", "url": "http://127.0.0.1:4203/mcp" } } }
```

It only answers to this computer, and asks for no password. The versions of the protocol are 2026-07-28, and the ones
that begin with `initialize`: 2025-11-25, 2025-06-18 and 2025-03-26. There are no sessions, nor messages that the server
begins, so each answer is one JSON.

## Tools

| For | Tools |
| --- | --- |
| Environments | `environment_list`, `environment_create`, `environment_describe`, `environment_validate`, `environment_update` |
| Building | `room_add`, `room_add_polygon`, `corridor_add`, `partition_add`, `opening_add`, `wall_move`, `corner_move`, `corner_insert`, `corner_remove` |
| Any element | `element_update`, `element_move`, `element_turn`, `element_remove` |
| Materials | `material_list`, `material_add`, `material_update`, `material_remove`, `surface_list`, `surface_set_material`, `surface_clear`, `surface_paint`, `default_set_material` |
| Furniture and lights | `catalog_list`, `furniture_add`, `light_add` |
| Sound | `sound_list`, `source_add`, `source_set_sound`, `microphone_add`, `head_add`, `microphone_set_add`, `microphone_set_ungroup` |
| To see | `view_plan`: the building from above, with the ids, the sizes and a grid. `view_image`: an image with its light, of `rpk` |
| Derived files | `mgf_export`, `radiosity_start`, `radiosity_status`, `radiosity_cancel` |
| The space in cells | `bsp_build`, `bsp_describe`: how many cells there are, and the one of a source, of a microphone or of a point |
| Several commands, and the history | `batch`, `undo`, `redo` |

Each tool tells the agent what it does and what its arguments are; `tools/list` has it all. The names of the walls and
the surfaces are in the [README](README.md#names).

- **Revision.** Each command has `environment` and `revision`, the last one that the agent has seen, and answers the next
  one. With an old one the problem is `staleRevision`, with the last one: somebody else changed the environment.
- **Answers** are short: `revision`, and the ids in `added`, `updated` and `removed`. `notices` has what was done in
  another manner, or is strange.
- **Problems** are results with `isError`, and have `problem`, `message`, `elements` and, when it is useful, `revision`.
  What was refused changed nothing. In a `batch`, the message says which command it was.
- **The solid.** A command answers when the solid of the building is made. When it cannot be, the problem is
  `meshFailure`, and the command is already undone.
- **Light.** It is only computed when it is asked for. `radiosity_start` gives a job, and `radiosity_status` with
  `waitSeconds` waits for its end. `view_image` computes the light again for its image, and leaves the saved solution as
  it is. Both answer in less than a minute: an image that is not ready is asked for again with the same arguments.

## Example

The model Rooms: two rooms with a door, and their lights. These are the tools in order, with their arguments and the
answers.

`environment_create`

```json
{ "environment": "Rooms" }
```

```json
{ "revision": 1798877369705 }
```

`batch`. In an empty environment the ids are known from before: the number grows with each element, of any kind.

```json
{ "environment": "Rooms", "revision": 1798877369705, "commands": [
  { "command": "room_add", "x": 0, "y": 0, "sizeX": 4, "sizeY": 5 },
  { "command": "room_add", "x": 4.1, "y": 0, "sizeX": 5, "sizeY": 5 },
  { "command": "opening_add", "kind": "door", "host": "room-1", "surface": "wall-2", "distance": 2 },
  { "command": "light_add", "kind": "ceilingPanel", "position": { "x": 2, "y": 2.5, "z": 0 } },
  { "command": "light_add", "kind": "ceilingPanel", "position": { "x": 6.6, "y": 2.5, "z": 0 } } ] }
```

```json
{ "revision": 1798877369706, "added": ["room-1", "room-2", "opening-3", "light-4", "light-5"] }
```

`environment_validate`

```json
{ "environment": "Rooms" }
```

```json
{ "revision": 1798877369706,
  "report": { "rooms": 2, "corridors": 0, "polygons": 20, "separated": [], "dark": [],
    "connections": [ { "opening": "opening-3", "kind": "door", "from": "room-1", "to": "room-2" } ] },
  "files": [] }
```

`radiosity_start`

```json
{ "environment": "Rooms" }
```

```json
{ "job": "radiosity-1", "environment": "Rooms", "quality": "draft", "device": "gpu", "state": "queued",
  "iteration": 0, "iterations": 6 }
```

`radiosity_status`, until `state` is `done`

```json
{ "job": "radiosity-1", "waitSeconds": 50 }
```

`view_image`, from a corner of the first room to the door

```json
{ "environment": "Rooms", "position": { "x": 0.5, "y": 0.5, "z": 1.6 }, "target": { "x": 4, "y": 2.5, "z": 1.2 } }
```
