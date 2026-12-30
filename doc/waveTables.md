# Recorded instruments (the patches of the Gravis UltraSound)

Vitral plays and shows music with recorded sounds ("wave tables"). An instrument
is a file `.pat`, with one or more recordings of a real instrument, which the
synthesizer repeats at the speed of each note. This document describes the parts
of each port, the module that plays them in a browser, and the origin of the files.
The rest of the sound of Vitral is in [audio.md](audio.md).

## Architecture

| Layer | Java | C++ | Turbo C++ | TypeScript |
|---|---|---|---|---|
| Model: `media/music/synthesis/Sampled*` (map, bank, instrument, region, envelope, oscillation) | yes | yes | yes | yes |
| Reader of `.pat`: `io/music/GusPatchPersistence`; of their map: `io/music/doom/DmxGusPatchMapPersistence` | yes | yes | yes | yes |
| Sound | `SampledSynthesizer` | `SampledSynthesizer` | none: it has no audio | FluidSynth in a WebAssembly module, in a worker |

- The synthesizer of Java and C++ is of Vitral, and needs no library. FluidSynth
  is used only in the browser.
- In the browser (`typescript/webgl/src/main/vsdk/toolkit/media/music/`):
  `WaveTableMidiOutput` plays a song and `WaveTableLiveEngine` the notes of the
  moment. Both start `WaveTableWorker`, which runs `FluidSynthSynthesizer` and
  sends its samples to the thread of the sound. It needs an audio worklet, so
  HTTPS or `localhost`.
- FluidSynth does not read `.pat`. The reader of Vitral reads them, and
  `WaveTableBanks.toRegion` (`WaveTableMessages.ts`) gives each region to the
  module as numbers. Their order is the one of the structure `RegionData` of
  `typescript/webgl/native/fluidsynth/waveTable.c`: a change in one of them needs
  the same change in the other, and a new build of the module.
- The card is not imitated: no limit of memory, and the same rate with any number
  of voices. What is of its chip (the rates and the offsets of the envelopes) is
  converted in the reader and goes no further.
- `WaveTableWorkerCode.js` is made by `npm run build` of `@vitral/webgl`
  (`scripts/bundleWorklet.mjs`). It has about 80 KB, because the worker imports
  each class from its file (`@vitral/base/vsdk/...`); the index of `@vitral/base`
  would put the whole library in it.

## Building the WebAssembly module

```bash
bash typescript/webgl/scripts/buildFluidSynth.sh <folder of the host>
```

- It downloads the sources of FluidSynth (LGPL 2.1) and the Emscripten SDK, with
  the versions fixed in the script, to a temporary folder that it deletes; with
  `FLUIDSYNTH_WORK_DIR=<folder>` it keeps them there, for the next time (1.7 GB).
  It needs `git`, `cmake`, `python3`, `node` and the network.
- It leaves `fluidsynth.js`, `fluidsynth.wasm`, the `LICENSE` of FluidSynth and a
  `README.md` in the folder. The licence is distributed with the module.
- The module is not in this repository: it is of the host, which serves it at
  `/wasm/fluidsynth/` (`WaveTableMidiOutput.MODULE_URL`) or gives another address
  to the constructors. The one of hexViewer is in its
  `frontend/src/main/public/wasm/fluidsynth/`, and its
  `frontend/scripts/build-fluidsynth-wasm.sh` calls this script.
- A new build is needed only after a change of `waveTable.c` or of a version.

## Where the `.pat` files come from

- `etc/soundPatches/` has the 195 patches of the driver of the Gravis UltraSound,
  as `dgguspat.zip` has them, and `ultramid.ini`, which gives them to
  the programs and to the percussion (the rows 128 + key) of General MIDI. In a
  WAD of Doom the lump DMXGUS is that map. They are the work of Gravis, not of
  this project, and Vitral has no licence of its own for them.
- A program that uses them has a copy of that folder, the only one of `etc/` that
  it needs. hexViewer has it in `data/doom/soundPatches/`, beside `doom.wad`, as
  files of its project; the build of chocolate-doom copies it to
  `<build>/src/soundPatches`.
- In a page they are not files: the host gives each one when it is needed, as a
  companion (`CompanionResolver`, `WaveTablePatches`), from its own stream.
- Any other `.pat` of that format works, such as the ones of the freepats, with
  another map.

## The view of a patch

`SampledInstrumentView` (`gui/music/sampledsynthesis`) and
`SampledInstrumentViewPainter` show the sounds of a patch, with a piano; they share
`InstrumentView`, `InstrumentViewController` and `InstrumentViewPainter` with the
view of the FM synthesis. `GusPatchAssetViewer` (`@vitral/webgl`) is the viewer of a
host. The element paths of `GusPatchElementPath` are made of the labels of
`GusPatchPersistence`, so both change together.
