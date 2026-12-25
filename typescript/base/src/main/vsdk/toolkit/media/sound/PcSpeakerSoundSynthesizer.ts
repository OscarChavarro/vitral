import { PcmSound } from "./PcmSound.js";
import { PcSpeakerSound } from "./PcSpeakerSound.js";

/**
Plays a sound of the PC speaker into a digitized sound, as chocolate-doom
emulates the speaker (PcSoundModule and PcSoundMixer): each tone lasts
1000 / 140 milliseconds, rounded down to 7, and so (7 * sampleRate) / 1000
samples; its frequency is TIMER_FREQUENCY over the divisor of the tone in the
table of DMX, and the tone 0, the ones out of the table and the ones whose
divisor is 0 are silence. The wave is square, of amplitude
SQUARE_WAVE_AMPLITUDE: the sample n of a frequency f is positive when
(n * f * 2) / sampleRate is even and negative when it is odd, n counted from
the last change of the frequency, and 0 in the silence.

The sound given is mono, with signed samples of 16 bits, little endian, as
chocolate-doom mixes them.
*/
export class PcSpeakerSoundSynthesizer {
    /// The frequency of the clock of the timer of the PC, in hertz
    public static readonly TIMER_FREQUENCY = 1193181;
    public static readonly SQUARE_WAVE_AMPLITUDE = 0x2000;
    /// The milliseconds of a tone, rounded down as DMX rounds them
    public static readonly TONE_MILLISECONDS = Math.floor(1000 / PcSpeakerSound.TONES_PER_SECOND);
    public static readonly BITS_PER_SAMPLE = 16;

    /// The divisors of the timer of the tones of DMX
    private static readonly DIVISORS: readonly number[] = [
        0, 6818, 6628, 6449, 6279, 6087, 5906, 5736, 5575, 5423, 5279, 5120, 4971, 4830, 4697, 4554, 4435, 4307, 4186,
        4058, 3950, 3836, 3728, 3615, 3519, 3418, 3323, 3224, 3131, 3043, 2960, 2875, 2794, 2711, 2633, 2560, 2485,
        2415, 2348, 2281, 2213, 2153, 2089, 2032, 1975, 1918, 1864, 1810, 1757, 1709, 1659, 1612, 1565, 1521, 1478,
        1435, 1395, 1355, 1316, 1280, 1242, 1207, 1173, 1140, 1107, 1075, 1045, 1015, 986, 959, 931, 905, 879, 854, 829,
        806, 783, 760, 739, 718, 697, 677, 658, 640, 621, 604, 586, 570, 553, 538, 522, 507, 493, 479, 465, 452, 439,
        427, 415, 403, 391, 380, 369, 359, 348, 339, 329, 319, 310, 302, 293, 285, 276, 269, 261, 253, 246, 239, 232,
        226, 219, 213, 207, 201, 195, 190, 184, 179,
    ];

    private constructor() {}

    /**
    The number of tones of the table of DMX
    */
    public static getToneCount(): number {
        return PcSpeakerSoundSynthesizer.DIVISORS.length;
    }

    /**
    The frequency of a tone in hertz, rounded down, or 0 for the silence
    */
    public static frequencyOf(tone: number): number {
        const divisors = PcSpeakerSoundSynthesizer.DIVISORS;
        if (tone < 0 || tone >= divisors.length || divisors[tone] === 0) {
            return 0;
        }
        return Math.floor(PcSpeakerSoundSynthesizer.TIMER_FREQUENCY / divisors[tone]!);
    }

    /**
    The samples of a tone at a sample rate
    */
    public static samplesPerTone(sampleRate: number): number {
        return Math.trunc((PcSpeakerSoundSynthesizer.TONE_MILLISECONDS * sampleRate) / 1000);
    }

    /**
    The sample of the square wave of a frequency: its sample phaseOffset,
    counted from the last change of the frequency; 0 for the frequency 0
    */
    public static squareWaveAt(phaseOffset: number, frequency: number, sampleRate: number): number {
        if (frequency === 0) {
            return 0;
        }
        const amplitude = PcSpeakerSoundSynthesizer.SQUARE_WAVE_AMPLITUDE;
        return Math.floor((phaseOffset * frequency * 2) / sampleRate) % 2 === 0 ? amplitude : -amplitude;
    }

    /**
    The sound at a positive sample rate: mono, signed samples of 16 bits, one
    run of samplesPerTone(sampleRate) samples for each tone
    */
    /// OWN (return): new object; the caller owns it
    public static toPcmSound(sound: PcSpeakerSound, sampleRate: number): PcmSound {
        const self = PcSpeakerSoundSynthesizer;
        const perTone = self.samplesPerTone(sampleRate);
        const samples = new Int16Array(perTone * sound.getLength());
        let at = 0;
        let currentFrequency = 0;
        let phaseOffset = 0;
        for (let i = 0; i < sound.getLength(); i++) {
            const frequency = self.frequencyOf(sound.getTone(i));
            if (frequency !== currentFrequency) {
                currentFrequency = frequency;
                phaseOffset = 0;
            }
            for (let j = 0; j < perTone; j++) {
                samples[at] = self.squareWaveAt(phaseOffset, currentFrequency, sampleRate);
                phaseOffset++;
                at++;
            }
        }
        return PcmSound.ofSamples(sampleRate, 1, samples);
    }
}
