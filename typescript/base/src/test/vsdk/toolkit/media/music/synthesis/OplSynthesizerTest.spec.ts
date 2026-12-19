// Translation of java/base/src/test/vsdk/toolkit/media/music/synthesis/OplSynthesizerTest.java
import { describe, it } from "vitest";
import { expectEq, expectGt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { FmInstrument } from "vsdk/toolkit/media/music/synthesis/FmInstrument.js";
import { FmInstrumentBank } from "vsdk/toolkit/media/music/synthesis/FmInstrumentBank.js";
import { GeneralMidi } from "vsdk/toolkit/media/music/GeneralMidi.js";
import { MidiEvent } from "vsdk/toolkit/media/music/MidiEvent.js";
import { MidiEventCommand } from "vsdk/toolkit/media/music/MidiEventCommand.js";
import { MidiEventController } from "vsdk/toolkit/media/music/MidiEventController.js";
import { OplRegisters } from "vsdk/toolkit/media/music/synthesis/OplRegisters.js";
import { OplSynthesizer } from "vsdk/toolkit/media/music/synthesis/OplSynthesizer.js";

const RATE = 44100;
/// What the channels without a note give, as the ones of the chip
const NOISE = 20.0;

/**
Instruments of a sine that starts and ends at once: their modulators are silent
*/
function synthesizerOf(doubleVoice: boolean, opl3: boolean): OplSynthesizer {
    const voice = OplRegisters.voiceOf(
        OplRegisters.operatorOf(0x21, 0x3f, 0xf0, 0x0f, 0),
        OplRegisters.operatorOf(0x21, 0x00, 0xf0, 0x0f, 0),
        0,
        0,
    );
    let programs = new ArrayList<FmInstrument>();
    for (let i = 0; i < GeneralMidi.PROGRAMS; i++) {
        programs.add(new FmInstrument("wave", FmInstrument.NO_FIXED_KEY, voice, voice, doubleVoice, 0.0));
    }
    const synthesizer = new OplSynthesizer(new FmInstrumentBank(programs, new ArrayList<FmInstrument>(), 35), opl3);
    synthesizer.reset(RATE);
    return synthesizer;
}

function crossingsOf(samples: Int16Array, side: number): number {
    let crossings = 0;
    for (let i = 1; i < samples.length / 2; i++) {
        if (samples[2 * i - 2 + side] < 0 && samples[2 * i + side] >= 0) {
            crossings++;
        }
    }
    return crossings;
}

function loudestOf(samples: Int16Array, side: number): number {
    let loudest = 0;
    for (let i = side; i < samples.length; i += 2) {
        loudest = Math.max(loudest, Math.abs(samples[i]));
    }
    return loudest;
}

function second(synthesizer: OplSynthesizer): Int16Array {
    const samples = new Int16Array(2 * RATE);
    synthesizer.render(samples, 0, RATE);
    return samples;
}

describe("OplSynthesizerTest", () => {
    it("PlaysAKeyAtItsFrequency", () => {
        // Arrange
        const synthesizer = synthesizerOf(false, true);

        // Action: the A of 440 Hz, and bent two semitones
        const silence = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        const note = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.PITCH_BEND, 0, 127, 127));
        const bent = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 0, 69, 0));
        second(synthesizer);
        const after = loudestOf(second(synthesizer), 0);

        // Assert
        expectNear(0.0, silence, NOISE);
        expectNear(440.0, crossingsOf(note, 0), 2.0);
        expectGt(loudestOf(note, 0), 1000);
        expectNear(493.9, crossingsOf(bent, 0), 2.0);
        expectNear(0.0, after, NOISE);
    });

    it("ObeysTheControllersOfTheChannel", () => {
        // Arrange
        const synthesizer = synthesizerOf(false, true);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 2, 60, 127));

        // Action
        const both = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.PAN, 0));
        second(synthesizer);
        const left = second(synthesizer);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 50));
        second(synthesizer);
        const softer = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 0));
        second(synthesizer);
        const silent = loudestOf(second(synthesizer), 0);
        synthesizer.processEvent(MidiEvent.ofController(0, 2, MidiEventController.VOLUME, 127));
        synthesizer.setChannelAudible(2, false);
        second(synthesizer);
        const muted = loudestOf(second(synthesizer), 0);
        synthesizer.setChannelAudible(2, true);

        // Assert: the note goes on while its channel is not heard
        expectNear(loudestOf(both, 0), loudestOf(both, 1), NOISE);
        expectNear(0.0, loudestOf(left, 1), NOISE);
        expectTrue(softer > NOISE && softer < loudestOf(left, 0) / 2);
        expectNear(0.0, silent, NOISE);
        expectNear(0.0, muted, NOISE);
        expectGt(loudestOf(second(synthesizer), 0), 1000);
    });

    it("TheNotesThatDoNotFitTakeTheSecondVoicesFirst", () => {
        // Arrange: nine notes of two voices take the 18 channels
        const synthesizer = synthesizerOf(true, true);
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));
        synthesizer.processEvent(MidiEvent.ofController(0, 1, MidiEventController.PAN, 127));
        for (let i = 0; i < 12; i++) {
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 1, 40 + i, 127));
        }

        // Action: the channel 0 is the only one heard at the left
        const samples = second(synthesizer);

        // Assert: its first note is heard yet
        expectNear(440.0, crossingsOf(samples, 0), 2.0);
        expectGt(loudestOf(samples, 0), 1000);
    });

    it("TheOpl2HasNineChannelsAndOneSide", () => {
        // Arrange
        const synthesizer = synthesizerOf(false, false);
        synthesizer.processEvent(MidiEvent.ofController(0, 0, MidiEventController.PAN, 0));
        synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 0, 69, 127));

        // Action: a note at the left, then muted, and then nine notes more
        const note = second(synthesizer);
        synthesizer.setChannelAudible(0, false);
        second(synthesizer);
        const muted = loudestOf(second(synthesizer), 0);
        for (let i = 0; i < 9; i++) {
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_ON, 1, 40 + i, 127));
        }
        for (let i = 0; i < 9; i++) {
            synthesizer.processEvent(MidiEvent.ofChannel(0, MidiEventCommand.NOTE_OFF, 1, 40 + i, 0));
        }
        synthesizer.setChannelAudible(0, true);
        second(synthesizer);

        // Assert: the sides are equal, what is muted has the last level, and the last note took its channel
        expectNear(440.0, crossingsOf(note, 1), 2.0);
        expectEq(loudestOf(note, 0), loudestOf(note, 1));
        expectGt(loudestOf(note, 0), 1000);
        expectTrue(muted < loudestOf(note, 0) / 100);
        expectNear(0.0, loudestOf(second(synthesizer), 0), NOISE);
    });
});
