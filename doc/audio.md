# Audio

How Vitral represents digitized sound, how it is played on each platform, how
to add a compressed format or a platform, and what chocolate-doom uses of these
libraries. "The four ports" are Java, C++, Turbo C++ and TypeScript: the Rust
one has no audio yet.

The audio follows the same separation as the images and the rendering: the
models and all the logic are in `base`, which knows no audio technology, and
each technology is a thin adapter in a module of its own.

## 1. Models (`media/sound`)

| Image | Audio | Holds |
|---|---|---|
| `Image` | `Audio` | What every sound has: sample rate, channels, length in frames, duration |
| `RGBImageUncompressed`... | `PcmSound` | The uncompressed samples in memory, as a wave file keeps them |
| `RGBAImageCompressed` | `AudioCompressed` | The bytes of a compressed format, without access to the samples |

- A **frame** is one sample of each channel. The channels are the tracks of
  the sound: 1 is mono, 2 is stereo (left and right), and there may be more.
- `PcmSound` holds interleaved linear PCM samples: 8 bits unsigned, or 16, 24
  and 32 bits signed, little endian. `getSample` and `getChannelSamples` give
  them from -1 to 1 whatever their bits. `PcmSound.ofChannels` joins mono
  sounds as the tracks of one, and `extractChannel` gives one back. Every
  sound of Doom is mono; the code above it already takes any number of
  channels (`StreamedPcmSoundOutput` has tests with one, two and three).
- `PcSpeakerSound` (the tones of the PC speaker) becomes a `PcmSound` with
  `PcSpeakerSoundSynthesizer`.
- `DoomSoundLump` (`media/doom`) is a sound lump of a WAD with its name and
  its format in words, whatever its kind (DS* or DP*).

Persistence (`io/sound`): `WavPersistence` (wave files, both ways),
`DmxSoundPersistence` and `DmxPcSpeakerPersistence` (the lumps of Doom),
`doom/DoomSoundLumpPersistence` (either of them) and
`AudioCompressedPersistence` (section 5).

## 2. Playing (`media/sound`)

```
MediaPlayerBarController ── MediaPlayerBar        gui/media: Vitral MouseEvents, ray against solids
        │
PcmSoundPlayer             states and positions: play, pause, stop, seek
        │
PcmSoundOutput             "play this sound from here to its end"
   ├── WebAudioPcmSoundOutput          @vitral/webgl
   ├── SilentPcmSoundOutput            cpp and turboc: follows the clock, without sound
   └── StreamedPcmSoundOutput          converts bits, rate and channels; counts what is heard
              │ is a SoundSource ("fill the next frames")
        SoundDevice        the sound card: asks a SoundSource while it sounds
           ├── BlockingSoundDevice     the thread and the clock, for APIs whose write waits
           │      ├── JavaSoundDevice       java/awt
           │      ├── AlsaSoundDevice       cpp/alsa
           │      ├── the output of LoopbackSoundSystem    C++: no card (section 3)
           │      └── OssSoundDevice        cpp/oss
           ├── CoreAudioSoundDevice    cpp/coreaudio (its API has its own thread)
           ├── WebAudioSoundDevice, PcmStreamSoundDevice, WebSilentSoundDevice...   @vitral/webgl
           └── VirtualSoundDevice      no card: a part of a SoundMixer (section 6)

SoundSource                who gives the samples to a SoundDevice
   ├── StreamedPcmSoundOutput          one PcmSound
   ├── AudioStreamSource               C++: one compressed sound, decoded while it is heard (section 5)
   ├── ScheduledSoundMixer             C++: sounds at chosen times (section 3)
   ├── MidiSequencer                   a song, with its synthesizer ("Music", below)
   └── SoundMixer                      several of them at once (section 6)
```

Everything above the names of the modules is in `base`. An adapter only calls
its technology: it has no state of the player, no conversion of samples and no
logic of the bar.

- `PcmSoundPlayer` finds the end of the sound when its state or its position
  are asked (a viewer asks in each frame), so no thread of the audio calls the
  program: every method is called from one thread.
- `StreamedPcmSoundOutput` ends a sound PERIODS_OF_SILENCE periods (100 ms)
  after its last sample: a sound server holds more than the buffer of the
  device, and what it holds is lost when the device closes.
- `SoundSource.fill` is the only method that the thread of a device calls. A
  mixer of several sounds is another `SoundSource` (`SoundMixer`, section 6).
- The pace of a `BlockingSoundDevice` is the one of its line, which waits when
  it is full. Sound servers and QEMU take much more than the buffer at once when
  they start, so the thread does not hold the samples back; only a line that
  never waits (`waitsWhenFull`, the devices `null` and `file` of ALSA) follows
  the clock, and in Java and C++ a live source too (section 6).
- TypeScript has no `BlockingSoundDevice`: browsers have no threads that wait.
  The music plays in the thread of the sound, with an `AudioWorklet` (below).

### Music (`media/music`)

In the four ports. What sounds needs a device: Java, C++ and TypeScript have
them; Turbo C++ has the classes and their tests, without a device.

```
MidiPlayer ── MidiSequence        plays, pauses, stops and seeks; volume, panning, mute and solo of each channel
   │
MidiOutput ── MidiEngine          where it is heard, and what makes the sound of one sequence in a thread of its own
   ├── MidiDeviceOutput(name, synthesizer, device) ── MidiSequencer, in the thread that the SoundDevice has
   │      ├── FmSynthesizer                         the program makes the sound, with an FmInstrumentBank
   │      ├── OplSynthesizer                        the same bank in an OplChip, the chip of the sound cards by software
   │      ├── SampledSynthesizer (Java, C++)        recorded instruments, with a SampledInstrumentBank
   │      └── MidiPortSynthesizer + MidiOutputPort  the messages go to a synthesizer out of the program
   ├── FmMidiOutput (@vitral/webgl) ── MidiWorkletEngine, in the thread of the sound of the browser
   ├── OplMidiOutput (@vitral/webgl) ── OplWorkerEngine, in a worker of its own
   └── WaveTableMidiOutput (@vitral/webgl) ── WaveTableWorkerEngine, in a worker of its own, with FluidSynth
MidiAccompaniment                 a music that goes with something that has its own time, as the demo of a game
```

- Threads. The player has only the state that the user changes; the sequencer
  and the synthesizer are in the engine. In Java and C++ the thread is the one
  of the device. In a browser `MidiWorkletProcessor` runs the same `MidiSequencer` and
  `FmSynthesizer` inside an `AudioWorklet`, so a page that takes long to draw
  does not cut the music. `AudioWorklet` is standard (Chrome 66, Firefox 76,
  Safari 14.1), and needs HTTPS or `localhost`: a page of plain HTTP plays in
  its main thread, with `WebAudioSoundDevice`. The position comes from the clock
  of the `AudioContext`, which is one for all the musics and is suspended while
  nothing plays. `MidiWorkletContext.prepare` opens it in the next gesture of the
  user, as the browsers ask for.
- A sequence can play again and again (`MidiSequencer.setLooping`, for the music
  of a game): it starts again in the frame of its last event, with the
  controllers as at the start, and the notes that sound fade over the new start,
  as the synthesizer is not reset.
- A synthesizer that takes more of a processor has a thread for itself. In Java
  and C++ it is the one of its `SoundDevice`. In a browser `OplWorkerEngine`
  starts a worker (`OplWorker`) that runs the `MidiSequencer` and the
  `OplSynthesizer` over a `PcmStreamSoundDevice`, which sends the samples as
  blocks of PCM, through a `MessagePort` of their own, to a
  `PcmStreamWorkletProcessor` in the thread of the sound: the thread of the page
  is not in the way. The processor holds 4 periods of 20 ms and gives back one
  credit for each block heard; each block has the number of its stream, so after
  a seek the ones before are not heard. If the blocks are late there is silence,
  and the position goes on from where the sound does. `SharedArrayBuffer` is not
  used: it asks the server for headers of isolation.
- Several sounds at once: in a browser the `AudioContext` mixes all that is
  connected to it, and the system mixes the contexts and the programs; inside one
  `SoundDevice`, `SoundMixer` does it.
- A worklet is loaded from a URL of its own, and the bundlers of the pages do not
  make one for a library. `npm run build` of `@vitral/webgl` ends with
  `scripts/bundleWorklet.mjs`, which puts the processor and all it imports in
  `dist/.../MidiWorkletCode.js`, as a text (esbuild), and the worker of the OPL
  in `OplWorkerCode.js` (the one of the wave tables, in
  `WaveTableWorkerCode.js`). Running only `tsc` leaves
  it empty, and then the music plays in the main thread.
- The messages to a MIDI port are sent from the main thread of the page: the
  browsers give the Web MIDI API only there. Safari has no Web MIDI; the
  synthesizer of the page does not need it.

- The models are MIDI and General MIDI (`MidiEvent`, `MidiTrack`,
  `MidiSequence`, `MidiTempoMap`, `GeneralMidi`) and know no game.
  `media/music/synthesis` has the sounds of the instruments: FM with two
  operators (`FmInstrument`, `FmVoice`, `FmOperator`, in decibels, semitones
  and stages of an envelope, not in registers; `OplRegisters` converts both
  ways, with the eight waves of the OPL3, of which the OPL2 has the first four)
  and the recorded ones (`SampledInstrument`, see "Wave tables" below).
- `MidiNotes` has what is of MIDI in every synthesizer (programs, controllers,
  bends, which voice plays each note) and gives the notes to its `PlayedVoice`s.
- Two synthesizers play the same `FmInstrumentBank`, with the `FmNotes` and the
  `FmPlayedVoice`s that they share. `FmSynthesizer` computes the waves
  with floating point numbers: 48 voices, any panning. `OplSynthesizer` writes
  the registers of an `OplChip`, an emulation of the YMF262 (OPL3), and of the
  YM3812 (OPL2) while its bit NEW is 0, with the integers of the chip at its
  49716 Hz: 18 channels, each one at the left, at the right or at both sides, and
  the noise of its steps. Its second argument (`opl3`, true without it) chooses the
  chip: an OPL2 has 9 channels, every one at both sides. The channels of four
  operators, the five sounds of
  percussion of the register 0xBD, the timers and the speech mode are left out:
  the instruments of DMX do not use them. `OplChip` was written from the
  behavior of the chip, and compared with the emulator of chocolate-doom (Nuked
  OPL3) over 1000 random sequences of registers, with 120,000 samples each one:
  every sample is the same. The four ports give the same samples of the chip. When the notes do not fit, the second voices of the
  instruments are the first ones to go.
- `io/music/MidiPersistence` reads and writes standard MIDI files.
  `io/music/doom` is the conversion layer of DMX: MUS to `MidiSequence`,
  GENMIDI to `FmInstrumentBank`, DMXGUS to `SampledInstrumentMap`. The music
  of another game needs only its own readers.
- Wave tables: the sound of each instrument is a recording, as
  in the Gravis UltraSound.
  - The model, in the four ports: a `SampledInstrumentMap` says the file of each
    program and of each key of the percussion; a `SampledInstrumentBank` has the
    `SampledInstrument`s of those files; each one has `SampledRegion`s, the
    samples of a range of keys with their rate, pitch, loop, panning,
    `SampledEnvelope`, and the `SampledOscillation`s of its tremolo and its
    vibrato, in seconds, semitones and levels, not in registers.
  - The reader, in the four ports: `io/music/GusPatchPersistence`, the `.pat`
    files of the Gravis UltraSound. `DmxGusPatchMapPersistence` reads the map of
    the games of DMX for the memory of a card, or with `UNLIMITED_MEMORY`, which
    gives each instrument its own file. `SampledInstrumentMap.getFilesOf` names
    the files that a music needs, so that only those are read.
  - The sound: in Java and C++, `SampledSynthesizer` (`SampledNotes`,
    `SampledSynthesizerVoice`), without any library. It has 64 voices at the rate
    of the device, and does not imitate the memory of the card nor its rate, which
    went down with more voices. Turbo C++ has the model and the reader only, as it
    has no sound.
  - In a browser, `WaveTableMidiOutput` plays them with FluidSynth as a
    WebAssembly module (`FluidSynthSynthesizer`), in a worker. FluidSynth reads
    SoundFont and not `.pat`, so it gets the regions that the reader of Vitral
    gave; it does the channels, the resampling, the panning and the mix, and the
    glue of the module moves the envelopes and the oscillations. The gain is the
    one that sounds as loud as `SampledSynthesizer`.
  - Vitral does not have that module. The host serves it
    (`WaveTableMidiOutput.MODULE_URL`, `/wasm/fluidsynth/fluidsynth.js`); the one
    of hexViewer is built by `typescript/webgl/scripts/buildFluidSynth.sh` (see
    `waveTables.md`). The
    samples arrive through an audio worklet, so the output is only in pages of
    HTTPS or `localhost`.
  - `WaveTablePatches` asks the host for each file when a music needs it
    (`GusPatchPersistence.importFiles`); in `DoomAssetViewer` they are the
    companions `soundPatches/<name>.pat` of the WAD. An instrument without its file
    is silent.
  - `etc/soundPatches` has the patches of the card, the work of Gravis and not of
    this project: Vitral has no licence of its own for them.
- A `MidiOutputPort` takes a message and the time when it sounds. In a browser
  it is `WebMidiOutputPort` (`@vitral/webgl`), made by `WebMidiOutputs`, which
  asks for the permission; the Web MIDI API exists only in a page served with
  HTTPS or from `localhost`. Its device is `WebSilentSoundDevice`: a timer in a
  worker, which asks for the frames without sounding, so that the messages go
  out also while the page is hidden.
- `gui/music/pianoroll` shows any music as a piano roll (`PianoRoll`, over
  generic tracks; `MidiPianoRollTracks` makes them from a `MidiSequence`), and
  `render/music/PianoRollPainter` gives what to draw. `HtmlPianoRollView` is
  its canvas, with a `select` of the page over the button of the output; in the
  surfaces without a list, as the ones of C++, that button goes from one output
  to the next. It has two layouts (`setVertical`): the piano at the left and a
  line that moves over the notes, or the piano at the bottom and the notes
  falling to it. In the vertical one the second at the side of the piano is
  always the position of the music (there is no line), so moving the notes
  seeks, and the names of the keys are only in the text beside the pointer
  (`getPointerText`). `getPlaceOf`, `getTimeBox` and `getKeyBox` give the places
  in both, so that a painter does not ask for the layout.
- Notes of the moment. `MidiLiveEngine` takes messages for now, instead of a
  sequence, and gives back the last samples that were heard (`readWave`), for
  an oscilloscope. `MidiLiveSynthesizer` is the one of a `MidiSynthesizer` and
  a `SoundDevice`, which it opens with the first message;
  `FmMidiOutput.createLiveEngine` gives the one of a browser:
  `MidiLiveWorkletEngine`, whose processor (`MidiLiveWorkletProcessor`, in the
  same worklet) runs a `MidiLiveSynthesizer` in the thread of the sound and
  sends its wave to the page 43 times per second. The enumerations of the
  TypeScript port are objects, so a message to a worklet has the status byte
  of a command and not the command, which would be another object there.
  `WaveTableLiveEngine` is the one of FluidSynth: the same worker of the songs,
  with a `MidiLiveSynthesizer` over a `PcmStreamSoundDevice` that has 30 ms ahead,
  and instruments that can come while it plays (`addInstrument`). Both engines
  share `MidiLiveThreadEngine`.
- Views of instruments (`gui/music`). `InstrumentView` has what they share, the
  state and the places: the list of the programs and of the percussion, the bars,
  the oscilloscope and the piano. `InstrumentViewController` has the events,
  `InstrumentViewPainter` (`render/music`) what to draw, and `HtmlInstrumentView`
  is the canvas of a page. A kind of synthesis adds its diagram; the parts that
  the user picks go to `InstrumentViewListener` as numbers, which each kind turns
  into its own (`FmInstrumentPart.ofNumber`, `SampledInstrumentPart.ofNumber`).
- `gui/music/sampledsynthesis` shows a recorded instrument:
  `SampledInstrumentView` and `SampledInstrumentViewPainter` have the regions over
  the keyboard and, for one of them, its recording with its loop, its envelope,
  its tremolo and its vibrato along a note, and the wave that the key gives. It
  starts with the instruments that it gets and says which files it misses
  (`getMissingFiles`), so that a host brings them later (`addInstrument`,
  `refuseFile`). `SampledVoiceMonitor` (the place in the recording and the
  envelope of the note that plays) and `SampledEnvelopeCurve` use the
  `SampledEnvelopeState` of the synthesizer.
- `gui/music/fmsynthesis` shows how an instrument of FM synthesis works and
  plays it: `FmInstrumentView` and `FmInstrumentViewPainter`. Its
  waves are computed with the same functions as the sound
  (`FmSynthesizerOperator.waveOf` and `gainOf`,
  `FmSynthesizerVoice.feedbackOf`, `FmSynthesizer.pitchOf`): `FmVoiceWave` (a
  voice with its operators at a level), `FmEnvelopeCurve` (the envelope of a
  note) and `FmVoiceMonitor` (the levels of the note that plays).
  `PianoKeyboard` and `PianoTypingKeys` (`gui/music`) are a piano and the keys
  of a computer that play it.

## 3. Libraries per platform

| Port | Platform | Module | Technology |
|---|---|---|---|
| java | all | `awt` (`JavaSoundDevice`) | Java Sound (`javax.sound.sampled`), part of the JDK |
| cpp | Linux | `cpp/alsa`, library `vitral_alsa` | ALSA (`libasound2-dev`) |
| cpp | macOS | `cpp/coreaudio`, library `vitral_coreaudio` | Core Audio (frameworks AudioToolbox and CoreAudio) |
| cpp | minimal kernel (`x86_64_smp_kernel`), and systems with OSS | `cpp/oss`, library `vitral_oss` | `/dev/dsp` and `<sys/soundcard.h>`, without any library (section 7) |
| typescript | browsers | `@vitral/webgl` (`WebAudioPcmSoundOutput`) | Web Audio API |
| turboc | all | none | No audio for now: the player and its bar work, in silence (`SilentPcmSoundOutput`) |

ALSA and not PulseAudio on Linux, as chocolate-doom: the device `default` of
ALSA goes through PulseAudio or PipeWire when one runs, and also works without
them. Without the development files of ALSA, a Linux that has
`<sys/soundcard.h>` gets `vitral_oss` as its `vitral_audio`: it is built, but
sounds only where there is a `/dev/dsp`. The environment variable `AUDIODEV`
chooses another device (`null` for no sound, `hw:0,0` for a card without the
sound server).

The decoders of compressed formats are modules too, `cpp/mpg123` and
`cpp/vorbis`, but they do not depend on the platform (section 5).

### Use from C++

A program names no platform. It links the CMake target `vitral_audio`, which
is the library of the platform, and asks `NativeSoundDevice` for the device:

```cmake
target_link_libraries(program PRIVATE vitral_audio vitral_base)
```

```cpp
SoundDevice *device = NativeSoundDevice::create();
StreamedPcmSoundOutput output(sound, *device);
PcmSoundPlayer player(sound, output);
player.play();
```

`base` declares `NativeSoundDevice::create` and each library defines it, so a
program without sound links no audio library and `base` keeps compiling in the
minimal kernel. Nothing here is owned: the sound, the device and the output
outlive what uses them, and each one closes itself when it is destroyed.

`testsuite/OfflineExamples/SoundPlayerExample` (Java and C++) plays a wave
file or a sound lump of a WAD, or writes it as a wave file.
`testsuite/OfflineExamples/AudioNoteSynth` (C++) is the smallest program with
sound: it makes one second of the note A (440 Hz) in memory, with an attack, a
sustain and a fade, and plays it.

### State

- Linux: played on the sound card and on the device `null`; its tests use the
  latter, which needs no card.
- macOS: checked only against the declarations of its API on Linux; it has to
  be heard on a Mac.
- OSS: played in the minimal kernel over QEMU. On Linux, which has no
  `/dev/dsp` today, it is only built, and tested without a card.

### Recording, and times in nanoseconds (C++)

```
SoundSystem                 the outputs and inputs of an interface, by id; makes their devices
   ├── AlsaSoundSystem             cpp/alsa
   └── LoopbackSoundSystem         no hardware: the input hears the output after a known delay

SoundCaptureDevice          gives a SoundSink what it records, with the time and the lost frames
   └── BlockingSoundCaptureDevice  the thread
          └── AlsaSoundCaptureDevice
SoundRecorder               a SoundSink: keeps the last seconds; watches for a loud sound
ScheduledSoundMixer         a SoundSource: each sound is heard at a time that the program chooses
SoundClock                  frames of a card <-> nanoseconds of the computer
ImpulseResponse             delays and gains; SoundConvolver: a sound through them
SoundArrivalDetector        where a known sound arrives in a recording
SoundResampler              band-limited change of rate, for the sounds that are measured
```

- All the times are of `java::System::nanoTime`, the monotonic clock of the system.
  `SoundDevice::getTimestamp` and each call to `SoundSink::take` pair one with a
  frame. `SoundClock` fits a line to them: it takes out their error and finds the
  real rate of the card, which is never exactly the nominal one.
- The devices tell what they know: the delay of the monitor or of the
  loudspeaker, and the one of the air, are not in their times. They are measured
  with a microphone (`testsuite/Tools/DistributedAudioAgent`).
- A cut moves what is heard after it. `getUnderrunCount` and `getLostFrameCount` tell
  the program. Without real-time priority a buffer of 2 periods of 256 frames is
  cut when the computer is busy; to be heard at a chosen time does not need a
  short buffer, so the periods should be longer (1024).
- `hw:CARD=...,DEV=...` is the card itself, for measuring; `default` goes through the
  sound server, whose delay varies more.

## 4. Adding a platform

1. Make the module with its `CMakeLists.txt`, as `cpp/alsa`.
2. Extend `BlockingSoundDevice` (`openLine`, `writeToLine`, `closeLine`, and
   `close()` in the destructor) when the API has a write that waits; implement
   `SoundDevice` when the API calls the program by itself.
   For the programs that choose their devices, extend `SoundSystem`, and
   `BlockingSoundCaptureDevice` or `SoundCaptureDevice` for the inputs.
3. Define `NativeSoundDevice::create` and the alias `vitral_audio`.
4. Register it in `cpp/CMakeLists.txt`: the platform, the list of modules that
   are exported to the projects built on Vitral, and the one of
   `vitral_unit_tests`.

## 5. Compressed formats

The C++ port decodes MP3 and Ogg Vorbis. In TypeScript the browser does it, with
`WebAudioDecoder` (`@vitral/webgl`), which gives the whole sound at the sample
rate that it is asked for. Java has the models and the interface `AudioDecoder`,
which nothing implements there but its tests; Turbo C++ has none of this.

| Class | Ports | What it is |
|---|---|---|
| `AudioCompressed` | Java, C++, TypeScript | The bytes of a file as they are, with their format |
| `AudioCompressedPersistence` | Java, C++, TypeScript | Reads those bytes (`importAudio`); it refuses what is neither Ogg nor MP3 |
| `AudioDecoder` | Java, C++, TypeScript | Decodes a whole sound: `accepts(format)`, and `decode(audio)`, which gives a `PcmSound` |
| `AudioStreamDecoder` | C++ | Takes the bytes little by little (`feed`) and gives the samples that they have (`read`) |
| `AudioStreamSource` | C++ | A `SoundSource` over an `AudioStreamDecoder`: the sound is decoded while it is heard |

- `AudioCompressed.formatOf` tells the format (`COMPRESSION_OGG_VORBIS`,
  `COMPRESSION_MP3`) from the first bytes: `OggS`, or an `ID3` tag or the header
  of a frame of the layer III. The sample rate, the channels and the length are 0,
  unless whoever makes the object knows them: no code reads the headers.
- `AudioCompressed.decompress` checks the format and calls the decoder. In
  TypeScript it gives a `Promise`.
- Wrong bytes are an exception in both kinds of decoder (`java::IOException` in
  C++), and so is a file without any sound for an `AudioDecoder`.

### The decoders of C++

A decoder is an adapter, as a device is: it goes in a module with its library,
never in `base`. Each module is built when `pkg-config` finds its library
(`install.md` has the packages).

| Format | Module and CMake target | Library | Whole | While it is heard |
|---|---|---|---|---|
| MP3 | `cpp/mpg123`, `vitral_mpg123` | libmpg123 | `Mpg123AudioDecoder` | `Mpg123StreamDecoder` |
| Ogg Vorbis | `cpp/vorbis`, `vitral_vorbis` | libvorbis and libogg | `VorbisAudioDecoder` | `VorbisStreamDecoder` |

- Both give signed samples of 16 bits, in one or two channels, at the sample
  rate of the file.
- MP3: an encoder adds silence at both ends. `Mpg123AudioDecoder` leaves it out;
  `Mpg123StreamDecoder` does what its argument `isGapless` says, for who needs
  every sample. It can only be left out when the file tells how long it is (the
  tag of LAME). The stream decoder also takes the layers I and II.
- Ogg Vorbis: it uses libvorbis itself and not libvorbisfile, which reads a file
  by itself and cannot take its bytes little by little; the samples are the same.
  A sound with more than two channels is refused. A file may have several sounds
  one after the other, each one with its own format: `VorbisStreamDecoder` gives
  all of them, and `VorbisAudioDecoder` only takes them when their format is the
  same. The streams that are not Vorbis, as the pictures of a video, are left
  out.

### Playing while it is decoded

A long piece of music starts at once, and its samples are never whole in memory.
`AudioStreamSource` owns its decoder and its `AudioCompressed`, and is the music
or an effect of a `SoundMixer`:

```cpp
AudioStreamSource *music = new AudioStreamSource(new VorbisStreamDecoder(), audio);
mixer.open(music->getSampleRate(), framesPerPeriod);
music->setDeviceRate(mixer.getSampleRate());
music->start();
mixer.addEffect(music);
```

- It gives two channels: a mono sound is heard at both sides. When the device has
  another rate, it interpolates between frames, as `PcmSoundConverter`.
- It decodes in the thread of the device, so `setPaused`, `setMuted` and the
  others are called between `lock` and `unlock` of the mixer once it plays. A
  muted sound goes on in silence; a paused one waits.
- It plays once, from the start: it neither seeks nor repeats. `isPlaying` is
  false after the end, and then `removeEffect` takes it out of the mixer, which
  does not own it.
- That thread has nobody to catch an exception: wrong bytes, or a part with
  another sample rate, end the sound. When the first bytes have no sound,
  `getSampleRate` is 0 and there is only silence.

### What is left

- The reader of the headers in `base` (the identification header of Vorbis in the
  first page of Ogg, the header of the first frame of an MP3), so that the sample
  rate and the channels are known without decoding.
- A decoder for Java: a service provider of Java Sound or a library, to be
  chosen. In TypeScript, one for Node.js.

## 6. Several sounds at once, and chocolate-doom

chocolate-doom is the consumer of the C++ port. It links `vitral_audio` and has
no audio layer of its own:

| What it needs | In Vitral |
|---|---|
| The sound card | `NativeSoundDevice::create` (`AlsaSoundDevice`, `CoreAudioSoundDevice`) |
| The mix of its effects and its music | `SoundMixer`, `VirtualSoundDevice` |
| Its effects | `PcmSound` (`ofSamples`), `PcmSoundConverter`, `WavPersistence` |
| The PC speaker | `PcSpeakerSoundSynthesizer` (`frequencyOf`, `squareWaveAt`) |
| Songs | `MidiSequence`, `MidiPersistence`, `MidiSequencer` (with `setLooping`), `DoomMapSong` |
| The music of the OPL | `FmInstrumentBank`, `OplSynthesizer` (as OPL2 or OPL3), `OplChip` |
| The music of the GUS | `SampledInstrumentMap`, `DmxGusPatchMapPersistence`, `GusPatchPersistence`, `SampledSynthesizer` |

It keeps what is of the games: the conversion of the effects with libsamplerate
and the filter of Chocolate Doom, their cache, FluidSynth, WildMIDI (for the MIDI
devices that are not the GUS) and the decoders of Ogg Vorbis and FLAC. What
belongs to DMX and not to MIDI is not imitated: which voices each version of the
game takes away, and its tables of volumes and frequencies.

`SoundMixer`, `PcmSoundConverter`, `SoundSource.isLive`, `PcmSound.ofSamples`
and `PcSpeakerSoundSynthesizer.squareWaveAt` are in the four ports. The mixer
of TypeScript has no `lock` nor `unlock`, as its device asks in the same
thread, and each source says if it is live, as interfaces have no defaults
there. Turbo C++ has the interfaces `SoundDevice` and `SoundSource` and no
device, so nothing opens its mixer but its tests.

- **`SoundMixer`** is a `SoundSource` that owns its `SoundDevice`. It has 16
  channels with a panning each, one music and any number of effects, and the
  arithmetic of SDL_mixer 2.0.4: the music first, each channel through its
  panning, then the effects, added with saturation. It mixes in stereo, and
  spreads it over the channels that the device has.
- **`VirtualSoundDevice`** is a `SoundDevice` that is not a card: what its source
  gives is an effect of a `SoundMixer` that is already open, with a volume of its
  own. `MidiSequencer` opens a device for itself, so with this one it plays a song
  in the same card as the sounds of a game. It is in the four ports; a program
  with one source opens the device of its platform instead.
- **`PcmSoundConverter`** converts bits, rate and channels by linear
  interpolation, a frame at a time (`StreamedPcmSoundOutput`) or a whole sound.
- **Live sources** (`SoundSource.isLive`, true in `SoundMixer`). A server takes
  about one second at once when it starts. That is good for a sound made
  beforehand, whose start is not lost, and bad for a game, which would hear
  each shot late. A `BlockingSoundDevice` lets a live source get only its
  buffer ahead of the clock: 10 to 21 ms at 44100 Hz with periods of 1024
  frames.
- The devices of ALSA that write a file (`AUDIODEV=file:...`) never wait, as
  `null`, and follow the clock too.

The PC speaker saturates, and a device that can not be opened writes no message:
its caller does.

## 7. Sound in the minimal kernel

| Piece | Where (`cpp/x86_64_smp_kernel`) |
|---|---|
| The card: a ring of fragments that it reads by DMA | `drivers/audio/SoundCard`, and `drivers/audio/ac97/Ac97` |
| The file `/dev/dsp`, with the requests of OSS | `drivers/audio/DspDevice`, `drivers/audio/AudioIoctl`, and `sys/soundcard.h` in `vitralLibC` |
| `SoundDevice` | `cpp/oss`: `OssSoundDevice`, and `NativeSoundDevice::create` |
| Programs | `playsound` (`SoundPlayerExample`) and `audiotest` (`AudioNoteSynth`), compiled from their folders in `cpp/testsuite` |
| A sound | `/media/ramdisk/etc/sounds/arpeggio.wav` (`etc/sounds`, made for this) |

- **The card** is the AC'97 of the Intel 82801AA (PCI 8086:2415), QEMU's
  `-device AC97`. It takes 16 bits in stereo, at the rate asked for (8000 to
  48000 Hz) when its codec has a variable one, or else at 48000 Hz. The driver
  converts nothing: the program is told the format it got, and
  `StreamedPcmSoundOutput` converts the sound. The ICH, ICH2 and ICH3 have the
  same registers and are also looked for, but were not tried.
- **`/dev/dsp`** is opened by one program at a time (`EBUSY`). It does not
  block, as every character device of the kernel: a `write` takes what fits,
  and `poll` waits for room. What was written is heard after it is closed.
- **The interrupt** of the card is used only with one CPU. There, a process that
  sleeps wakes on the ticks of the PIT, every 55 ms, more than the buffer lasts;
  the interrupt of each fragment wakes it in time
  (`Scheduler::wakePolling`). With several CPUs the timers of the local APICs
  are enough.

The run scripts add the card (`QEMU_AUDIO`, see the README of the kernel).
`QEMU_AUDIO=wav:FILE` writes what the kernel plays in a wave file, so that the
driver is checked without a card nor ears: with one and several CPUs, in
x86_64 and i386, what QEMU writes is the sound, sample by sample.
`soundtest` (`BUILD_TESTS=ON`) checks the device file inside the kernel.

Pending: Intel HDA, for the real machines of the last 20 years (another
`SoundCard`), and mixing the sounds of several programs.

## 8. Pending in Vitral

- Core Audio and OSS have no `SoundSystem`, no input and no times
  (`readLineTime`, `getTimestamp`); Java, Turbo C++ and TypeScript have none of the
  classes of "Recording, and times in nanoseconds".
- The renderers of the bar for `jogl4` and `jogl2`, and the player in the
  `DoomExample` of Java, over `JavaSoundDevice`. The bar is in the `base` of
  the four ports, and `@vitral/webgl`, `opengl4` and `opengl1` (C++ and
  Turbo C++) draw it.
- A MIDI port out of the program (`MidiOutputPort`) exists only in browsers:
  Java (`javax.sound.midi`) and C++ (ALSA sequencer, CoreMIDI) have no adapter.
- `turboc`: `WavPersistence`, `StreamedPcmSoundOutput`, `BlockingSoundDevice`
  and a device. Its `DoomExample` shows the bar
  and plays in silence (`SilentPcmSoundOutput`).
