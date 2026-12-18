// Port of java/base/src/test/vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizerTest.java
import { describe, it } from "vitest";
import { expectEq } from "../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import type { PcmSound } from "vsdk/toolkit/media/sound/PcmSound.js";
import { PcSpeakerSound } from "vsdk/toolkit/media/sound/PcSpeakerSound.js";
import { PcSpeakerSoundSynthesizer } from "vsdk/toolkit/media/sound/PcSpeakerSoundSynthesizer.js";

/**
The tests of PcSpeakerSoundSynthesizer, with their helpers.
*/
describe("PcSpeakerSoundSynthesizerTest", () => {
    /// A sample rate at which the tone 1 (175 Hz) changes its sign every 20 samples
    const RATE = 7000;

    const soundOf = (...tones: number[]): PcSpeakerSound => {
        return new PcSpeakerSound(new ArrayList<number>(tones));
    };

    /**
    The signed sample of 16 bits of a frame
    */
    const sampleAt = (sound: PcmSound, frame: number): number => {
        return sound.getSample(frame, 0) * 32768.0;
    };

    it("GivesTheFrequenciesOfTheTableOfDmx", () => {
        // Action and assert: the timer over the divisor, rounded down; 0 for the silence and out of the table
        expectEq(128, PcSpeakerSoundSynthesizer.getToneCount());
        expectEq(0, PcSpeakerSoundSynthesizer.frequencyOf(0));
        expectEq(175, PcSpeakerSoundSynthesizer.frequencyOf(1));
        expectEq(6665, PcSpeakerSoundSynthesizer.frequencyOf(127));
        expectEq(0, PcSpeakerSoundSynthesizer.frequencyOf(128));
        expectEq(0, PcSpeakerSoundSynthesizer.frequencyOf(255));
    });

    it("RoundsTheDurationOfATone", () => {
        // Action and assert: 1000 / 140 is 7 milliseconds, and then the samples are rounded down
        expectEq(7, PcSpeakerSoundSynthesizer.TONE_MILLISECONDS);
        expectEq(77, PcSpeakerSoundSynthesizer.samplesPerTone(11025));
        expectEq(308, PcSpeakerSoundSynthesizer.samplesPerTone(44100));
        expectEq(49, PcSpeakerSoundSynthesizer.samplesPerTone(RATE));
    });

    it("PlaysTheSilence", () => {
        // Arrange
        const sound = soundOf(0, 0, 200);

        // Action
        const pcm = PcSpeakerSoundSynthesizer.toPcmSound(sound, 11025);

        // Assert: mono, 16 bits, 77 samples per tone, all of them 0
        expectEq(11025, pcm.getSampleRate());
        expectEq(1, pcm.getChannels());
        expectEq(16, pcm.getBitsPerSample());
        expectEq(3 * 77, pcm.getFrameCount());
        for (let i = 0; i < pcm.getFrameCount(); i++) {
            expectEq(0, sampleAt(pcm, i));
        }
    });

    it("PlaysTheSquareWaveOfATone", () => {
        // Arrange
        const sound = soundOf(1);

        // Action
        const pcm = PcSpeakerSoundSynthesizer.toPcmSound(sound, RATE);

        // Assert: 20 samples up, 20 down, and up again, as little endian bytes
        expectEq(49, pcm.getFrameCount());
        for (let i = 0; i < 49; i++) {
            const expected = Math.trunc(i / 20) % 2 === 0 ? 0x2000 : -0x2000;
            expectEq(expected, sampleAt(pcm, i));
        }
        expectEq(0x00, pcm.getData()[0]!);
        expectEq(0x20, pcm.getData()[1]!);
        expectEq(0x00, pcm.getData()[40]!);
        expectEq(0xe0, pcm.getData()[41]!);
    });

    it("ResetsThePhaseWhenTheFrequencyChanges", () => {
        // Arrange: the same tone twice, and with a silence between them
        const repeated = soundOf(1, 1);
        const separated = soundOf(1, 0, 1);

        // Action
        const fromRepeated = PcSpeakerSoundSynthesizer.toPcmSound(repeated, RATE);
        const fromSeparated = PcSpeakerSoundSynthesizer.toPcmSound(separated, RATE);

        // Assert: the repeated tone goes on with its wave (the sample 60 is down), the separated one starts again
        expectEq(-0x2000, sampleAt(fromRepeated, 60));
        expectEq(0, sampleAt(fromSeparated, 60));
        expectEq(0x2000, sampleAt(fromSeparated, 98 + 11));
        expectEq(-0x2000, sampleAt(fromSeparated, 98 + 20));
    });

    it("givesASampleOfTheSquareWave", () => {
        expectEq(0x2000, PcSpeakerSoundSynthesizer.squareWaveAt(0, 175, RATE));
        expectEq(0x2000, PcSpeakerSoundSynthesizer.squareWaveAt(19, 175, RATE));
        expectEq(-0x2000, PcSpeakerSoundSynthesizer.squareWaveAt(20, 175, RATE));
        expectEq(0x2000, PcSpeakerSoundSynthesizer.squareWaveAt(40, 175, RATE));
        expectEq(0, PcSpeakerSoundSynthesizer.squareWaveAt(20, 0, RATE));
        // More than 32 bits while it is counted
        expectEq(0x2000, PcSpeakerSoundSynthesizer.squareWaveAt(4000000000, 175, RATE));
    });
});
