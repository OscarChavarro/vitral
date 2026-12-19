// Translation of java/base/src/test/vsdk/toolkit/media/music/synthesis/FmVoiceWaveTest.java
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectGt, expectLt, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { FmEnvelopeCurve } from "vsdk/toolkit/media/music/synthesis/FmEnvelopeCurve.js";
import { FmInstrument } from "vsdk/toolkit/media/music/synthesis/FmInstrument.js";
import { FmSynthesizer } from "vsdk/toolkit/media/music/synthesis/FmSynthesizer.js";
import { FmSynthesizerOperator } from "vsdk/toolkit/media/music/synthesis/FmSynthesizerOperator.js";
import type { FmVoice } from "vsdk/toolkit/media/music/synthesis/FmVoice.js";
import { FmVoiceMonitor } from "vsdk/toolkit/media/music/synthesis/FmVoiceMonitor.js";
import { FmVoiceWave } from "vsdk/toolkit/media/music/synthesis/FmVoiceWave.js";
import { OplRegisterText } from "vsdk/toolkit/media/music/synthesis/OplRegisterText.js";
import { OplRegisters } from "vsdk/toolkit/media/music/synthesis/OplRegisters.js";

/**
The tests of FmVoiceWave, FmEnvelopeCurve, FmVoiceMonitor and OplRegisterText: what is seen of a voice.
*/

function voiceOf(modulatorLevels: number, connection: number): FmVoice {
    return OplRegisters.voiceOf(
        OplRegisters.operatorOf(0x22, modulatorLevels, 0xf0, 0x0f, 0),
        OplRegisters.operatorOf(0x21, 0x00, 0xf0, 0x0f, 0),
        connection,
        0,
    );
}

describe("FmVoiceWaveTest", () => {
    it("showsWhatTheModulatorDoesToTheCarrier", () => {
        // Action: a silent modulator, one that moves the phase, and one that is heard
        const still = new FmVoiceWave(voiceOf(0, 0), FmSynthesizerOperator.SILENCE, 0.0, 2, 64);
        const moved = FmVoiceWave.atTheTop(voiceOf(0, 0), 2, 64);
        const added = FmVoiceWave.atTheTop(voiceOf(0, 1), 2, 64);

        // Assert
        expectEq(128, still.getSampleCount());
        let difference = 0.0;
        for (let i = 0; i < 128; i++) {
            const sine = Math.sin((2.0 * Math.PI * i) / 64.0);
            const twice = Math.sin((4.0 * Math.PI * i) / 64.0);
            expectNear(0.0, still.getModulator(i), 1.0e-9);
            expectNear(sine, still.getSound(i), 1.0e-9);
            expectNear(twice, moved.getModulator(i), 1.0e-9);
            expectNear(sine, moved.getCarrier(i), 1.0e-9);
            expectNear(sine + twice, added.getSound(i), 1.0e-9);
            difference = Math.max(difference, Math.abs(moved.getSound(i) - sine));
        }
        expectGt(difference, 0.5);
    });

    it("drawsTheEnvelopeOfANote", () => {
        // Arrange: an instant attack, no decay, and a release
        const held = OplRegisters.operatorOf(0x21, 0x10, 0xf0, 0x08, 0);
        const struck = OplRegisters.operatorOf(0x01, 0x00, 0xf6, 0x86, 0);

        // Action
        const heldCurve = new FmEnvelopeCurve(held, 440.0, 1.0, 1.0, 101);
        const struckCurve = new FmEnvelopeCurve(struck, 440.0, 1.0, 1.0, 101);

        // Assert: the first one stays at its level until the key is released, and the other one falls before
        expectEq(101, heldCurve.getPointCount());
        expectNear(FmSynthesizerOperator.SILENCE, heldCurve.getLoss(0), 1.0e-9);
        expectNear(12.0, heldCurve.getLoss(1), 1.0e-9);
        expectNear(12.0, heldCurve.getLoss(50), 1.0e-9);
        expectGt(heldCurve.getLoss(60), 12.5);
        expectNear(FmSynthesizerOperator.SILENCE, heldCurve.getLoss(100), 1.0e-9);
        expectGt(struckCurve.getLoss(49), struckCurve.getLoss(10) + 1.0);
    });

    it("followsANoteUntilItIsSilent", () => {
        // Arrange
        const voice = voiceOf(0x10, 0);
        const instrument = new FmInstrument("wave", FmInstrument.NO_FIXED_KEY, voice, voice, false, 0.5);
        const monitor = new FmVoiceMonitor();

        // Action
        monitor.start(instrument, 0, 60);
        monitor.advance(0.1);
        const modulatorLoss = monitor.getModulatorLoss();
        const carrierLoss = monitor.getCarrierLoss();
        const activeWhilePressed = monitor.isActive();
        monitor.release();
        for (let i = 0; i < 40; i++) {
            monitor.advance(0.1);
        }

        // Assert
        expectTrue(activeWhilePressed);
        expectNear(12.0, modulatorLoss, 1.0e-9);
        expectNear(0.0, carrierLoss, 1.0e-9);
        expectNear(0.1, monitor.getPressedSeconds(), 1.0e-9);
        expectFalse(monitor.isActive());
        expectNear(60.5, FmSynthesizer.pitchOf(instrument, 1, 60), 1.0e-9);
        expectLt(FmSynthesizer.pitchOf(instrument, 0, 127), 108.0);
    });

    it("tellsWhatTheRegistersSay", () => {
        expectEq("0x21: factor 1, held", OplRegisterText.withByte(0x21, OplRegisterText.describeFlags(0x21)));
        expectEq("factor 0.5, not held, tremolo, vibrato, rates by pitch", OplRegisterText.describeFlags(0xd0));
        expectEq("attack 15, decay 2", OplRegisterText.describeAttackAndDecay(0xf2));
        expectEq("sustain -93 dB, release 4", OplRegisterText.describeSustainAndRelease(0xf4));
        expectEq("sustain 0 dB, release 0", OplRegisterText.describeSustainAndRelease(0x00));
        expectEq("half sine", OplRegisterText.describeWaveform(1));
        expectEq("-3 dB in each octave", OplRegisterText.describeScaling(0x40));
        expectEq("-12.75 dB", OplRegisterText.describeLevel(17));
        expectEq("-1.5 dB", OplRegisterText.describeLevel(2));
        expectEq("0 dB", OplRegisterText.describeLevel(0xc0));
        expectEq("the modulator moves the carrier, feedback 7", OplRegisterText.describeConnection(0x0e));
        expectEq("both operators heard, feedback 0", OplRegisterText.describeConnection(0x01));
    });
});
