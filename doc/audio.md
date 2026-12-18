# Audio

How Vitral represents digitized sound, how it is played on each platform, how
to add a compressed format or a platform, and the plan to move the audio of
chocolate-doom to these libraries.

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
           │      └── OssSoundDevice        cpp/oss
           └── CoreAudioSoundDevice    cpp/coreaudio (its API has its own thread)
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
  mixer of several sounds is another `SoundSource`.
- The pace of a `BlockingSoundDevice` is the one of its line, which waits when
  it is full. Sound servers and QEMU take much more than the buffer at once when
  they start, so the thread does not hold the samples back; only a line that
  never waits (`waitsWhenFull`, the device `null` of ALSA) follows the clock.
- TypeScript has no `BlockingSoundDevice`: browsers have no threads that wait.
  `SoundDevice` is there for an `AudioWorklet`, if a mixer needs one.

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
them. The environment variable `AUDIODEV` chooses another device (`null` for
no sound, `hw:0,0` for a card without the sound server).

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
- macOS: written from the device of chocolate-doom and checked only against
  the declarations of its API on Linux. It has to be built, tested and heard
  on a Mac.
- OSS: played in the minimal kernel over QEMU. On Linux, which has no
  `/dev/dsp` today, it is only built, and tested without a card.

## 4. Adding a platform

1. Make the module with its `CMakeLists.txt`, as `cpp/alsa`.
2. Extend `BlockingSoundDevice` (`openLine`, `writeToLine`, `closeLine`, and
   `close()` in the destructor) when the API has a write that waits; implement
   `SoundDevice` when the API calls the program by itself.
3. Define `NativeSoundDevice::create` and the alias `vitral_audio`.
4. Register it in `cpp/CMakeLists.txt` (the platform, and the list of modules
   of `vitral_unit_tests`).

## 5. Compressed formats

Prepared, and not implemented nor tested with real files: no decoder exists.

- `AudioCompressed` keeps the bytes of a file as they are, with its format
  (`COMPRESSION_OGG_VORBIS`, `COMPRESSION_MP3`), and `formatOf` tells it from
  the first bytes. The sample rate, the channels and the length are 0 until a
  reader of the headers is written.
- `AudioCompressedPersistence.importAudio` reads the bytes of a file.
- `AudioDecoder` is the interface of a decoder: `accepts(format)` and
  `decode(audio)`, which gives a `PcmSound`. `AudioCompressed.decompress`
  checks the format and calls it. In TypeScript it gives a `Promise`.

A decoder is an adapter, as a device is: it goes in a module with its library,
never in `base`.

| Port | Ogg Vorbis | MP3 |
|---|---|---|
| cpp | libvorbisfile (chocolate-doom already uses it: `OggMusicDecoder`) | to be chosen: libmpg123 or minimp3 |
| typescript | `AudioContext.decodeAudioData` (not in every browser) | `AudioContext.decodeAudioData` |
| java | a service provider of Java Sound, or a library to be chosen | the same |

Steps for the first one:

1. The module (`cpp/vorbis`, library `vitral_vorbis`) with its `AudioDecoder`,
   optional in CMake as the others.
2. The reader of the headers in `base` (the identification header of Vorbis in
   the first page of Ogg, the header of the first frame of an MP3), so that
   the sample rate and the channels are known without decoding.
3. A long piece of music should not be decoded whole: add a `SoundSource` that
   decodes while it sounds. The layers of section 2 stay as they are.

## 6. Plan: the audio of chocolate-doom on these libraries

Not started. chocolate-doom has its own layer in `idBase/src/main/media/sound`,
from which the devices of Vitral were written. Its classes have other names,
so both live together while the change is made, except `WavPersistence`.

| chocolate-doom | Vitral | What changes |
|---|---|---|
| `AudioDevice` | `SoundDevice` | `open` also takes the channels; chocolate-doom asks for 2 |
| `AudioSource.mix(int16_t*, frames)` adds | `SoundSource.fill(short*, frames)` writes | `AudioMixer` becomes a `SoundSource` whose `fill` clears the frames and mixes |
| `NativeAudioDevice` | `NativeSoundDevice::create` | The owner deletes the device |
| `AlsaAudioDevice` | `AlsaSoundDevice` (`vitral_alsa`) | Deleted |
| `CoreAudioDevice` | `CoreAudioSoundDevice` (`vitral_coreaudio`) | Deleted |
| `WavPersistence::write` | `WavPersistence::exportWav` | Same class name: its own is deleted in the same step, with its test and its use in `AudioFiles.cpp` |
| `AudioMixer`, `OplMixer`, `PcSoundMixer`, the music | none | Stay: they have the arithmetic of SDL_mixer |

Steps:

1. Sync `base/` with the audio classes of Vitral, and copy `alsa/` and
   `coreaudio/` next to `glfw/` and `opengl4/`, from the same commit. The sync
   can not bring `WavPersistence` before the one of `idBase` is gone.
2. `cmake/Platform.cmake`: the platform adds the subdirectory and links
   `vitral_audio` in place of `ALSA::ALSA` and of the two frameworks.
3. `AudioMixer` takes a `SoundDevice` and is a `SoundSource`. `AudioSystem`,
   `MixerSound`, `LevelAudio` (`DoomPreviewLevels`) make the device with
   `NativeSoundDevice::create`.
4. Check that the device gives what the game asked for: two channels, and the
   sample rate that `AudioMixer` reads back. `AlsaSoundDevice` takes the
   nearest channels of the card, where `AlsaAudioDevice` required two.
5. Delete the devices of `idBase`, and update `doc/externalLibraries.md`,
   `doc/macPortPlan.md` and `doc/architectureLevels.md`.
6. The differences to hear: none is expected, since the loop, the periods (2)
   and the recovery of ALSA are the same. `BlockingSoundDevice` adds a wait
   only when a device takes the samples faster than the clock.

Later, if it is worth it: `PcSoundMixer` on `PcSpeakerSoundSynthesizer`, and
`OggMusicDecoder` as the `AudioDecoder` of section 5.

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

- The renderers of the bar for `jogl4` and `jogl2`, and the player in the
  `DoomExample` of Java, over `JavaSoundDevice`. The bar is in the `base` of
  the four ports, and `@vitral/webgl`, `opengl4` and `opengl1` (C++ and
  Turbo C++) draw it.
- `turboc`: `WavPersistence` and a device. Its `DoomExample` shows the bar
  and plays in silence (`SilentPcmSoundOutput`).
