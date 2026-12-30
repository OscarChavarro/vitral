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
  will be computed.
- **New devices.** With the button of a device, each click on the floor puts one there, looking to the center. The ones
  of the real world stand on the floor; the ones of the virtual world are points in the air, with a line to the floor.
  Escape goes back to the button that selects.
- **Select, move and rotate.** With these buttons a click selects a device, and Delete removes it. The last two show
  the gizmos of the Scene Editor over it: drag their axes or their rings, or type the numbers of the lower right corner
  (Tab goes to the next one) and press Enter. They are meters and degrees. The place of a real device is the middle of
  its base, and the one of a virtual device is the point where its sound starts or arrives.
- **Sets of microphones.** The panel of the virtual world has the microphones and their sets, whose names are changed
  there. "New set" makes one, with the selected microphone if it is in none, and the list at the side of a microphone
  takes it to a set. A click in the name of a set selects it: then it moves and turns as one body, and Delete removes it
  with its microphones. "Ungroup" leaves them. The button of the head puts a set of two microphones, its ears, at the
  sides of a head; a click in the head selects it, and a click in an ear selects only that ear.
- **Sound of a device.** Drag a sound from the panel onto a loudspeaker or a virtual source. A click in that device
  brings its sound to the player.
- **Camera.** The squares of the floor are of one meter. Dragging orbits the camera, and the wheel changes its angle of
  view.

The player is heard in the output of the browser. A sound is played as it is: nothing is
auralized yet. The worlds are not saved: they are empty when the page is loaded.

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
```

## Parts

| Folder       | Content                                                                                                             |
| ------------ | ------------------------------------------------------------------------------------------------------------------- |
| `server`     | Lists the folders of sounds and gives their files, only to this computer; the server of Angular passes it `/sounds` |
| `src/sounds` | Loads a sound: `WavPersistence` for linear PCM, `WebAudioDecoder` for the others                                    |
| `src/room`   | The two worlds, their view, the sets, and the models                                                                |
| `src/app`    | The components of the page                                                                                          |

- The models (`LoudspeakerModel`, `HeadModel`...) are made with boolean operations of `PolyhedralBoundedSolid`. They
  take some seconds, so a worker makes them once, when the page is loaded; the devices put before that appear when they
  are ready.
- The browser does not decode the wave files with ADPCM, and a message says so. Files of more than 40 MB (400 MB for a
  wave file) are not loaded.
- The names of the files travel with one character for each byte, because a name in Linux may not be UTF-8.

## Tests

```bash
npm test
```
