# Times of the cycle of playing and listening

What `DistributedAudioAgent` measures in one computer: how long passes from the order
to play a sound until the program hears it, and how exact the time of a sound is. All
the times are in **milliseconds**. The meaning of each one is in the
[README](../README.md#what-measure-tells).

## Summary

| Question | Answer |
|---|---|
| Order by WebSocket and its answer, inside the computer | 0.12 to 0.37, for a command that does nothing else |
| From the order to the program noticing the sound, period of 64 frames | 29.4 (median) |
| The same, period of 256 frames | 38.4 |
| A sound asked for 100 ms after the order | Heard at 99.997, by the clock of the card; recorded with a deviation of 0.021 |
| Two echoes, at 50 and 120.5 | Measured at 49.994 and 120.487 |
| Path that the devices do not tell: monitor, loudspeaker, air, microphone and its input | 14 to 16.7. **It wanders slowly, up to 1.6 in one session with the output direct to the card, and 2.6 through the sound server** |

## Computer

| Element | Specification |
|---|---|
| CPU | 2 Intel Xeon Gold 6154 at 3.00 GHz (3.7 GHz maximum): 36 cores, 72 threads. Governor `powersave` |
| Memory | 187 GiB |
| GPU, which has the sound output | NVIDIA GeForce RTX 3060, driver 595.112.07 |
| System | Ubuntu 22.04.5 LTS, Linux 6.2.16 with a custom configuration: `PREEMPT_VOLUNTARY` with dynamic preemption, 250 Hz, clock source `tsc` |
| Real-time priority | Not allowed to the user: the threads of the sound run as common ones |
| Sound | ALSA of the kernel 6.2.16, alsa-lib 1.2.6.1; PulseAudio 15.99.1 |
| Compiler | GCC 11.4.0, `Release` |

| Path of the sound | Device | Format |
|---|---|---|
| Output | Monitor BenQ SW321C on the digital output of the GPU (`hw:CARD=NVidia,DEV=3`), and two loudspeakers behind it, connected to the monitor | 48,000 Hz, stereo, 16 bits |
| Input | Microphone of a USB headset Poly Blackwire 3320, **through PulseAudio** (`default`) | 16,000 Hz, mono, 16 bits |

Output and input are different cards, each one with its own clock.

## Conditions

- The sound is a recorded gunshot, 0.3 s long, with 2.6 ms before its attack, played at half
  amplitude. The distance from the loudspeakers to the microphone was not measured.
- Each series opens the devices again. Before measuring, the agent plays the sound until it
  recognizes it twice, which also wakes up the monitor.
- Each order is given at a random moment of the periods of the cards.
- The computer was not idle: other programs were compiling, with a load average of
  75 to 97 in series C to F. It was not noted in the others.
- No repetition of these series was missed, late or cut.
- The output is direct to the card, but in series A, which goes through PulseAudio.

## As soon as possible

Output and input with periods of 64 frames (series D):

| From the order to | Runs | Minimum | Median | Mean | Maximum | Deviation |
|---|---|---|---|---|---|---|
| `taken`: the card asks for the sound | 20 | 0.086 | 0.712 | 0.781 | 1.799 | 0.496 |
| `heard`: heard, as the card tells | 20 | 1.979 | 2.983 | 2.816 | 3.585 | 0.537 |
| `recorded`: recorded, as the input tells | 20 | 18.340 | 19.407 | 19.242 | 19.995 | 0.541 |
| `delivered`: the program has it | 20 | 22.321 | 28.561 | 28.110 | 32.927 | 3.475 |
| `noticed`: the program sees it | 20 | 23.716 | 29.404 | 29.161 | 32.942 | 3.141 |

Output with periods of 256 frames, input with 64 (series C):

| From the order to | Runs | Minimum | Median | Mean | Maximum | Deviation |
|---|---|---|---|---|---|---|
| `taken`: the card asks for the sound | 20 | 0.231 | 2.971 | 2.958 | 5.152 | 1.285 |
| `heard`: heard, as the card tells | 20 | 10.888 | 12.982 | 13.151 | 15.266 | 1.234 |
| `recorded`: recorded, as the input tells | 20 | 27.100 | 29.158 | 29.321 | 31.461 | 1.246 |
| `delivered`: the program has it | 20 | 30.868 | 36.505 | 36.759 | 42.115 | 3.492 |
| `noticed`: the program sees it | 19 | 33.844 | 38.381 | 38.143 | 43.790 | 3.177 |

In both, about 16 ms are of the path and 7 to 9 pass from the recording to the program,
probably most of them in the sound server of the input. One value of `noticed` of series C is left out: it was the
end of the repetition before, not the sound.

## At a chosen time

A sound asked to be heard 100 ms after the order, with periods of 1024 frames (series F):

| From the order to | Runs | Minimum | Median | Mean | Maximum | Deviation |
|---|---|---|---|---|---|---|
| `taken`: the card asks for the sound | 12 | 38.104 | 45.999 | 46.783 | 57.691 | 5.771 |
| `heard`: heard, as the card tells | 12 | 99.991 | 99.997 | 99.999 | 100.009 | 0.006 |
| `recorded`: recorded, as the input tells | 12 | 115.250 | 115.286 | 115.287 | 115.318 | 0.021 |
| `delivered`: the program has it | 12 | 118.351 | 124.869 | 123.861 | 128.531 | 3.034 |
| `noticed`: the program sees it | 12 | 121.879 | 125.397 | 126.093 | 131.810 | 2.869 |

- `heard` is not an independent proof: it is the time that the agent computes from the clock of
  the card. Its deviation is the rounding to a frame, of 0.021 ms.
- `recorded` is: another card hears the sound, and repeats within 0.068 ms.

## Impulse responses

| Response | Asked | Measured (median) | Error | Deviation | Runs |
|---|---|---|---|---|---|
| Second echo after the first arrival, gain 0.6 | 50 | 49.994 | -0.006 | 0.002 | 10 |
| Third echo after the first arrival, gain 0.4 | 120.5 | 120.487 | -0.013 | 0.005 | 10 |
| Only one arrival, delayed; against the sound without delay | 50 | 49.956 | -0.044 | 0.017 | 12 and 12 |

A frame of the input lasts 0.0625 ms: the errors are smaller. The echoes of one
repetition are in the same recording, so what the path wanders does not reach them.

## The path that the devices do not tell

`recorded` less `heard`:

| Series, output, period | Runs | Minimum | Median | Mean | Maximum | Deviation |
|---|---|---|---|---|---|---|
| A, sound server, 256 | 20 | 14.047 | 15.748 | 15.623 | 16.690 | 0.854 |
| B, direct, 256 | 20 | 16.351 | 16.414 | 16.452 | 16.655 | 0.103 |
| C, direct, 256 | 20 | 16.088 | 16.187 | 16.170 | 16.233 | 0.044 |
| D, direct, 64 | 20 | 16.354 | 16.431 | 16.426 | 16.489 | 0.044 |
| E, direct, 1024 | 15 | 14.942 | 16.248 | 15.933 | 16.377 | 0.528 |
| E, echoes, direct, 1024 | 10 | 14.764 | 14.841 | 14.880 | 15.120 | 0.122 |
| F, direct, 1024 | 12 | 15.254 | 15.289 | 15.288 | 15.314 | 0.019 |
| G, left, direct, 1024 | 8 | 15.659 | 15.735 | 15.736 | 15.821 | 0.069 |
| G, right, direct, 1024 | 8 | 15.263 | 15.275 | 15.282 | 15.311 | 0.020 |

The deviation of one series is small, but the path **moves slowly** and not at random.
These are the repetitions of series E in order, during one opening of the devices:

- the shot: 16.38, 16.36, 16.34, 16.24, 16.29, 16.30, 16.31, 16.25, 16.27, 15.99, 15.67, 15.40, 15.20, 15.06, 14.94;
- then its echoes: 14.83, 14.80, 14.76, 14.76, 14.80, 14.85, 14.88, 14.95, 15.05, 15.12.

So a single calibration at the start of a session is not enough with this input. The
cause is not known. The suspect is the time that PulseAudio gives for the microphone, as
all the series use it; the direct input (`hw:CARD=Series,DEV=0`) has not been measured,
as another program had it open. Series A, with PulseAudio also in the output, is the
least stable.

The two loudspeakers differ by 0.46 ms in series G. It is less than what the path wanders, so it
says nothing of their distances.

## Limits

- Short buffers are fragile without real-time priority. In other runs in this computer,
  periods of 64 and of 256 frames had cuts, and one with 64 could not be measured. Periods of 1024 had
  none, and a sound asked for a time needs no short buffer.
- The place of a sound is found by its likeness with the original one, which the
  loudspeakers and the microphone change. All the values of `path` of one series may have the same error
  of some tenths of millisecond.
- The series are short, of 8 to 20 repetitions: they do not tell the rare worst cases.

## To repeat it

```bash
./run.sh --sounds /path/to/sounds
./runClient.sh \
  '{"command": "openOutput", "device": "hw:CARD=NVidia,DEV=3", "period": 1024}' \
  '{"command": "openInput", "sampleRate": 16000, "period": 128}' \
  '{"command": "load", "sound": "shot", "file": "shot.wav", "duration": 0.3}' \
  '{"command": "measure", "sound": "shot", "repetitions": 12, "gain": 0.5, "lead": 100000000, "window": 80000000, "pause": 80000000}'
```
