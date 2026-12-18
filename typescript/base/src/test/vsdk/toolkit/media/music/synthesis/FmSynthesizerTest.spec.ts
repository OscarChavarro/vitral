// Translation of java/base/src/test/vsdk/toolkit/media/music/synthesis/FmSynthesizerTest.java
import { describe, it } from "vitest";
import { expectEq, expectGt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FmInstrument } from "vsdk/toolkit/media/music/synthesis/FmInstrument.js";
import { FmInstrumentBank } from "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.js";
import { FmSynthesizer } from "vsdk/toolkit/media/music/synthesis/FmSynthesizer.js";
import { FmWaveform } from "vsdk/toolkit/media/music/synthesis/FmWaveform.js";
import { GeneralMidi } from "vsdk/toolkit/media/music/GeneralMidi.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiEventController } from "vsdk/toolkit/media/music/MidiEventController.js";
import { OplRegisters } from "vsdk/toolkit/media/music/synthesis/OplRegisters.js";

/**
The tests of FmSynthesizer and OplRegisters
*/
describe("FmSynthesizerTest", () => {
    const RATE = 44100;

    /**
    Instruments of one wave that starts and ends at once: their modulators are silent
    */
    const synthesizerOf = (waveform: number): FmSynthesizer => {
        const voice = OplRegisters.voiceOf(
            OplRegisters.operatorOf(0x21, 0x3f, 0xf0, 0x0f, 0),
            OplRegisters.operatorOf(0x21, 0x00, 0xf0, 0x0f, waveform),
            0,
            0,
        );
        const programs = new ArrayList<FmInstrument>();
        for (let i = 0; i < GeneralMidi.PROGRAMS; i++) {
            programs.add(new FmInstrument("wave", FmInstrument.NO_FIXED_KEY, voice, voice, false, 0.0));
        }
        return new FmSynthesizer(new FmInstrumentBank(programs, new ArrayList<FmInstrument>(), 35));
    };

    const crossingsOf = (samples: Int16Array, side: number): number => {
        let crossings = 0;
        for (let i = 1; i < samples.length / 2; i++) {
            if (samples[2 * i - 2 + side]! < 0 && samples[2 * i + side]! >= 0) {
                crossings++;
            }
        }
        return crossings;
    };

    const loudestOf = (samples: Int16Array, side: number): number => {
        let loudest = 0;
        for (let i = side; i < samples.length; i += 2) {
            loudest = Math.max(loudest, Math.abs(samples[i]!));
        }
        return loudest;
    };

    const second = (synthesizer: FmSynthesizer): Int16Array => {
        const samples: Int16Array = new Int16Array(2 * RATE);
        synthesizer.render(samples, 0, RATE);
        return samples;
    };

    it("PlaysAKeyAtItsFrequency", () => {
        // Arrange
        const synthesizer = synthesizerOf(0);

        // Action: the A of 440 Hz, and bent two semitones
        const silence = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        const note: Int16Array = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PITCH_BEND, 0, 127, 127));
        const bent: Int16Array = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 0, 69, 0));
        second(synthesizer);
        const after: Int16Array = second(synthesizer);

        // Assert
        expectEq(0, silence);
        expectNear(440.0, crossingsOf(note, 0), 2.0);
        expectGt(loudestOf(note, 0), 1000);
        expectNear(493.9, crossingsOf(bent, 0), 2.0);
        expectEq(0, loudestOf(after, 0));
    });

    it("HasTheEightWavesOfTheOpl3", () => {
        for (let waveform = 0; waveform < 8; waveform++) {
            // Arrange
            const synthesizer = synthesizerOf(waveform);

            // Action
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
            const note: Int16Array = second(synthesizer);

            // Assert: the waves 1, 2, 3 and 5 are never under zero
            const signed = waveform === 0 || waveform === 4 || waveform > 5;
            expectEq(waveform, OplRegisters.waveformOf(OplRegisters.operatorOf(0, 0, 0, 0, waveform)));
            expectGt(loudestOf(note, 0), 1000);
            expectNear(signed ? 440.0 : 0.0, crossingsOf(note, 0), 2.0);
        }
    });

    it("ObeysTheControllersOfTheChannel", () => {
        // Arrange
        const synthesizer = synthesizerOf(0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 2, 60, 127));
        const whole = loudestOf(second(synthesizer), 0);

        // Action
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.PAN, 0));
        second(synthesizer);
        const left: Int16Array = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 50));
        second(synthesizer);
        const softer = loudestOf(second(synthesizer), 0);
        synthesizer.setChannelAudible(2, false);
        second(synthesizer);
        const muted = loudestOf(second(synthesizer), 0);

        // Assert
        expectGt(loudestOf(left, 0), whole);
        expectEq(0, loudestOf(left, 1));
        expectTrue(softer > 0 && softer < loudestOf(left, 0) / 2);
        expectEq(0, muted);
    });

    it("TheRegistersOfAnOperatorComeBack", () => {
        // Arrange and action: the factors 11, 13 and 14 of the chip are the ones of 10, 12 and 15
        const operator = OplRegisters.operatorOf(0xb7, 0x9c, 0xd4, 0xf6, 2);
        const repeated = OplRegisters.operatorOf(0x0b, 0, 0, 0, 0);

        // Assert
        expectTrue(operator.hasTremolo());
        expectTrue(operator.getWaveform() === FmWaveform.ABSOLUTE_SINE);
        expectNear(21.0, operator.getLevel(), 1.0e-9);
        expectEq(0xb7, OplRegisters.flagsOf(operator));
        expectEq(0x9c, OplRegisters.levelsOf(operator));
        expectEq(0xd4, OplRegisters.attackAndDecayOf(operator));
        expectEq(0xf6, OplRegisters.sustainAndReleaseOf(operator));
        expectEq(2, OplRegisters.waveformOf(operator));
        expectEq(0x0a, OplRegisters.flagsOf(repeated));
    });
});
