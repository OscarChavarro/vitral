package vsdk.toolkit.media.music.synthesis;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of FmVoiceWave, FmEnvelopeCurve, FmVoiceMonitor and OplRegisterText: what is seen of a voice.
*/
class FmVoiceWaveTest
{
    private static FmVoice voiceOf(int modulatorLevels, int connection)
    {
        return OplRegisters.voiceOf(OplRegisters.operatorOf(0x22, modulatorLevels, 0xF0, 0x0F, 0),
            OplRegisters.operatorOf(0x21, 0x00, 0xF0, 0x0F, 0), connection, 0);
    }

    @Test
    void showsWhatTheModulatorDoesToTheCarrier()
    {
        // Action: a silent modulator, one that moves the phase, and one that is heard
        final FmVoiceWave still = new FmVoiceWave(voiceOf(0, 0), FmSynthesizerOperator.SILENCE, 0.0, 2, 64);
        final FmVoiceWave moved = FmVoiceWave.atTheTop(voiceOf(0, 0), 2, 64);
        final FmVoiceWave added = FmVoiceWave.atTheTop(voiceOf(0, 1), 2, 64);

        // Assert
        expectEq(128, still.getSampleCount());
        double difference = 0.0;
        for ( int i = 0; i < 128; i++ ) {
            final double sine = Math.sin(2.0 * Math.PI * i / 64.0);
            final double twice = Math.sin(4.0 * Math.PI * i / 64.0);
            expectNear(0.0, still.getModulator(i), 1.0e-9);
            expectNear(sine, still.getSound(i), 1.0e-9);
            expectNear(twice, moved.getModulator(i), 1.0e-9);
            expectNear(sine, moved.getCarrier(i), 1.0e-9);
            expectNear(sine + twice, added.getSound(i), 1.0e-9);
            difference = Math.max(difference, Math.abs(moved.getSound(i) - sine));
        }
        expectGt(difference, 0.5);
    }

    @Test
    void drawsTheEnvelopeOfANote()
    {
        // Arrange: an instant attack, no decay, and a release
        final FmOperator held = OplRegisters.operatorOf(0x21, 0x10, 0xF0, 0x08, 0);
        final FmOperator struck = OplRegisters.operatorOf(0x01, 0x00, 0xF6, 0x86, 0);

        // Action
        final FmEnvelopeCurve heldCurve = new FmEnvelopeCurve(held, 440.0, 1.0, 1.0, 101);
        final FmEnvelopeCurve struckCurve = new FmEnvelopeCurve(struck, 440.0, 1.0, 1.0, 101);

        // Assert: the first one stays at its level until the key is released, and the other one falls before
        expectEq(101, heldCurve.getPointCount());
        expectNear(FmSynthesizerOperator.SILENCE, heldCurve.getLoss(0), 1.0e-9);
        expectNear(12.0, heldCurve.getLoss(1), 1.0e-9);
        expectNear(12.0, heldCurve.getLoss(50), 1.0e-9);
        expectGt(heldCurve.getLoss(60), 12.5);
        expectNear(FmSynthesizerOperator.SILENCE, heldCurve.getLoss(100), 1.0e-9);
        expectGt(struckCurve.getLoss(49), struckCurve.getLoss(10) + 1.0);
    }

    @Test
    void followsANoteUntilItIsSilent()
    {
        // Arrange
        final FmVoice voice = voiceOf(0x10, 0);
        final FmInstrument instrument = new FmInstrument("wave", FmInstrument.NO_FIXED_KEY, voice, voice, false, 0.5);
        final FmVoiceMonitor monitor = new FmVoiceMonitor();

        // Action
        monitor.start(instrument, 0, 60);
        monitor.advance(0.1);
        final double modulatorLoss = monitor.getModulatorLoss();
        final double carrierLoss = monitor.getCarrierLoss();
        final boolean activeWhilePressed = monitor.isActive();
        monitor.release();
        for ( int i = 0; i < 40; i++ ) {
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
    }

    @Test
    void tellsWhatTheRegistersSay()
    {
        expectEq("0x21: factor 1, held", OplRegisterText.withByte(0x21, OplRegisterText.describeFlags(0x21)));
        expectEq("factor 0.5, not held, tremolo, vibrato, rates by pitch", OplRegisterText.describeFlags(0xD0));
        expectEq("attack 15, decay 2", OplRegisterText.describeAttackAndDecay(0xF2));
        expectEq("sustain -93 dB, release 4", OplRegisterText.describeSustainAndRelease(0xF4));
        expectEq("sustain 0 dB, release 0", OplRegisterText.describeSustainAndRelease(0x00));
        expectEq("half sine", OplRegisterText.describeWaveform(1));
        expectEq("-3 dB in each octave", OplRegisterText.describeScaling(0x40));
        expectEq("-12.75 dB", OplRegisterText.describeLevel(17));
        expectEq("-1.5 dB", OplRegisterText.describeLevel(2));
        expectEq("0 dB", OplRegisterText.describeLevel(0xC0));
        expectEq("the modulator moves the carrier, feedback 7", OplRegisterText.describeConnection(0x0E));
        expectEq("both operators heard, feedback 0", OplRegisterText.describeConnection(0x01));
    }
}
