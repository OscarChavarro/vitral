# DistributedAudioSetup

The tool that builds an environment of auralization: the loudspeakers and the microphones of the user in the real
world, and the sources and the microphones of a virtual one, both in 3D. It is an Angular application over `@vitral/base` and `@vitral/webgl`. Its plan is section 10.9 of
[auralizationPlan.md](../../../../doc/agents/auralizationPlan.md).

```bash
npm ci
./run.sh                      # the sounds of /samples/music/mp3/SoundEffects, in http://127.0.0.1:4202
./run.sh --sounds ~/sounds    # the ones of another folder
```

`@vitral/base` and `@vitral/webgl` must be built before (`typescript/scripts/compile.sh`).

## Use

- **Sounds.** The panel of the left has the folders with sounds. A click in a sound brings it to the player, in the
  bottom of the room; the arrows of the keyboard move through the tree too. The root of the tree, `/`, is the folder of
  `--sounds`: nothing over it is shown.
- **Two worlds.** Each one has a tab, with its own devices, camera and selection. The real world is the copy of the room
  of the user, with its loudspeakers and microphones. The virtual world has the sources and the microphones whose sound
  will be computed, and the building where they are.
- **New devices.** With the button of a device, each click on the floor puts one there. The ones of the real world stand
  on the floor and look to the center; the ones of the virtual world are points in the air, with a line to the floor.
  Escape goes back to the button that selects.
- **Select, move and rotate.** With these buttons a click selects a device, and Delete removes it. The last two show
  the gizmos of the Scene Editor over it: drag their axes or their rings, or type the numbers of the lower right corner
  (Tab goes to the next one) and press Enter. They are meters and degrees. The place of a real device is the middle of
  its base, and the one of a virtual device is the point where its sound starts or arrives.
- **Sets of microphones.** In the mode Sound, the panel of the virtual world has the microphones and their sets, whose names are changed
  there. "New set" makes one, with the selected microphone if it is in none, and the list at the side of a microphone
  takes it to a set. A click in the name of a set selects it: then it moves and turns as one body, and Delete removes it
  with its microphones. "Ungroup" leaves them. The button of the head puts a set of two microphones, its ears, at the
  sides of a head; a click in the head selects it, and a click in an ear selects only that ear, which cannot go to other
  set.
- **Sound of a device.** Drag a sound from the panel onto a loudspeaker or a virtual source. A click in that device
  brings its sound to the player.
- **Camera.** The squares of the floor are of one meter. In the real world, dragging orbits the camera, and the wheel
  changes its angle of view.

The player is heard in the output of the browser. A sound is played as it is: nothing is auralized yet. The devices of
the virtual world are saved in its environment. The ones of the real world are not: there is none when the page is loaded.

## The environment of the virtual world

The building is kept by
[ArchitecturalInteriorSpaceBackend](../../../../java/testsuite/Tools/ArchitecturalInteriorSpaceBackend/README.md),
another program that has to be running in the same computer: `run.sh` of its folder starts it. Without it the page says
so, and the rest works. Its plan is
[architecturalInteriorEnvironmentsWithBSPAndRadiosityPlan.md](../../../../doc/agents/architecturalInteriorEnvironmentsWithBSPAndRadiosityPlan.md).

The list over the view opens an environment, and "New" makes one. Each change is saved at once. The bar at the bottom has
the camera and the walls, the modes, the commands to edit, the tools of the mode, and the sizes of what is selected or
of what the tool will put. The name of a button and its key are in its tooltip.

- **Build.** What a tool would put is drawn under the pointer: in blue when it can be there, and in red when it can not,
  with the reason in the bar.

    | Tool                  | Gesture                                                                                                                                        |
    | --------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------- |
    | Room                  | Drag a rectangle, or click to put one of the typed sizes                                                                                       |
    | Polygon               | A click for each corner; Enter, or a click in the first one, closes the room                                                                   |
    | Corridor              | A click for each point of its axis, and Enter. It opens its ends to the rooms that are there                                                   |
    | Partition             | Drag from one end to the other, inside a room                                                                                                  |
    | Door, window, passage | Click a wall                                                                                                                                   |
    | Paint                 | Choose a material and click a surface. Shift: all the walls. Control: back to the usual one. Drag over a wall: a rectangle; with Shift, a band |
    | Hand                  | Click to select; drag a wall, a corner, a room, a partition or an opening to move it                                                           |
    | Remove                | Click what is removed; Delete removes what is selected                                                                                         |

    Alt leaves the grid, whose step follows the zoom. Backspace removes the last point, and Escape leaves the gesture, and
    then the tool. Ctrl+Z and Ctrl+Y undo and redo.

- **Furnish.** Only the furniture is selected, moved and removed, and the building stays as it is. The catalog has four
  categories; the bar has the sizes of the piece, and then its materials and whether the sound will have it. A click over
  the floor puts a piece, and near a wall the ones that hang. Q and E turn what is going to be put, or what is selected,
  by 90 degrees, or 15 with Shift. What is on a piece goes with it.
- **Light.** Only the lights are selected, moved and removed, and the building stays as it is.

    | Tool          | Gesture                                                                                |
    | ------------- | -------------------------------------------------------------------------------------- |
    | Ceiling panel | Click over the floor; the panel goes to the ceiling. Q and E turn it                   |
    | Hanging lamp  | Click over the floor; it hangs at the height of the bar                                |
    | Desk lamp     | Click a table, or the floor                                                            |
    | Lamp          | The same, at the height of the bar                                                     |
    | Daylight      | Click a window. The hand selects its light with a click in the window                  |
    | Save as MGF   | Downloads the model with its lights, which also stays in the folder of the environment |

- **Sound.** The sources, microphones and heads of the environment, with the tools of the real world. They need an open
  environment, and each change is saved at once and can be undone. The bar has the height and the angle of what is going
  to be put, or of what is selected, and the sound of a source, which can be taken away there. Q and E turn it, by 90
  degrees, or 15 with Shift. To walk is to be a head: its ears go with the camera, to hear the environment in first person
  when it is auralized. It is not drawn nor saved, and the panel of the sets says that it is there. A source whose file is not in the folder of sounds stays, with a notice that names it.
- **Analyze.** The colors of the materials with the direct light of the lamps, the red view of the figures of [FUNK1998],
  or the radiosity: all the light, with the one that the surfaces give back. Compute asks for it, as a draft or final,
  in the GPU or the CPU; the bar tells how it goes, and Cancel stops it. After a change of the building it stays as it
  was, and the bar says that it is old. It needs `rpk` of rpkCpp, and at least one light.

    Cells shows the space divided in convex cells, which is what the tracing of beams needs; Divide makes them from the
    building as it is now. With walls, their outside enters too; with furniture, each piece is a box. A click on the floor
    chooses the cell that is there at the typed height, and one on the tree a cell or the plane of a node, with its front
    and its back in the colors that they have in the tree. In the tree the front is at the right; it is moved with a drag,
    the wheel changes its size, and the arrows go through it. The bar says what the cell is and the surfaces that it has,
    and finds the one of each source and microphone. All the cells can be seen apart, by what they have.

- **Camera.** From above, as a plan, in orbit, or walking with W, A, S, D and the arrows. In the first two, to drag where
  the tool does nothing, or with other button, moves the view, and the wheel changes its size. The walls can be whole,
  low, or low only where they hide the rooms.

## Options

```
Usage: DistributedAudioSetup [options]

Serves the tool that builds a physical environment of auralization, to be
opened in a browser.

Help options:
  -h, --help
      Print this help and exit.

Server options:
  -s, --sounds FILE
      Folder whose sounds are explored, the root of the tree. Default:
      /samples/music/mp3/SoundEffects.
  --address ADDRESS
      Address of this computer that serves the page: 0.0.0.0 for the whole
      network, which can then read the sounds. Default: 127.0.0.1.
  -p, --port PORT
      Port that serves the page. Default: 4202.
        Range: 1 to 65535.
  --interiors-port PORT
      Port of ArchitecturalInteriorSpaceBackend in this computer, which keeps
      the buildings of the virtual world. Default: 4203.
        Range: 1 to 65535.
```

## Parts

| Folder          | Content                                                                                                             |
| --------------- | ------------------------------------------------------------------------------------------------------------------- |
| `server`        | Lists the folders of sounds and gives their files, only to this computer; the server of Angular passes it `/sounds` |
| `src/sounds`    | Loads a sound: `WavPersistence` for linear PCM, `WebAudioDecoder` for the others                                    |
| `src/room`      | The two worlds, their view, the sets, and the models                                                                |
| `src/interiors` | The environment: its session with the backend, its scene, devices, cameras, tools and bar (`interiorBar.json`)      |
| `src/app`       | The components of the page                                                                                          |

- The models (`LoudspeakerModel`, `HeadModel`...) are made with boolean operations of `PolyhedralBoundedSolid`. They
  take some seconds, so a worker makes them once, when the page is loaded; the devices put before that appear when they
  are ready.
- The building has no rule here: each command, and each preview of one, is checked by the backend. Its requests pass
  through the server of the page (`/interiors`, `proxy.conf.mjs`), which refuses the ones of other computers.
- The sources, microphones and sets that the virtual world shows are the ones of the environment: a gesture is a command,
  and the view is made again from the answer (`InteriorDevices`). `--sounds` has to be the same folder in both programs.
- The browser does not decode the wave files with ADPCM, and a message says so. Files of more than 40 MB (400 MB for a
  wave file) are not loaded.
- The names of the files travel with one character for each byte, because a name in Linux may not be UTF-8.

## Tests

```bash
npm test
```
