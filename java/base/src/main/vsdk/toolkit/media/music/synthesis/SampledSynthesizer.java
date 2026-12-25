package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiSynthesizer;

/**
Plays MIDI with recorded sounds, the wave table synthesis of the cards that came after the ones of FM (Gravis
UltraSound, Sound Blaster AWE32...), with the instruments of a `SampledInstrumentBank`: each note is the sound of its
key, faster or slower until it has its pitch, with the loop, the envelope, the tremolo and the vibrato of its region.

It is not an emulator of a card: it has neither the memory, the voices nor the rates of one, and it interpolates the
samples with curves.
*/
public class SampledSynthesizer implements MidiSynthesizer
{
    /// The notes at once
    public static final int VOICES = 64;
    /// The samples between two values of the envelopes
    public static final int BLOCK = 32;

    /// The gain of a voice, which makes the music as loud as the one of `FmSynthesizer`
    private static final double VOICE_GAIN = 0.48;

    private final SampledSynthesizerVoice[] voices;
    private final SampledNotes notes;
    private final double[] leftSide;
    private final double[] rightSide;

    public SampledSynthesizer(SampledInstrumentBank bank)
    {
        voices = new SampledSynthesizerVoice[VOICES];
        for ( int i = 0; i < VOICES; i++ ) {
            voices[i] = new SampledSynthesizerVoice();
        }
        notes = new SampledNotes(bank, voices);
        leftSide = new double[BLOCK];
        rightSide = new double[BLOCK];
        reset(44100);
    }

    /// BORROW: `samplesRef`: valid during the call.
    private void renderBlock(short[] samplesRef, int firstFrame, int frames)
    {
        for ( int i = 0; i < frames; i++ ) {
            leftSide[i] = 0.0;
            rightSide[i] = 0.0;
        }
        for ( int i = 0; i < VOICES; i++ ) {
            final SampledSynthesizerVoice voice = voices[i];
            if ( voice.isActive() ) {
                // The same power at any place between both sides
                final double angle = 0.5 * Math.PI * voice.getPan() / GeneralMidi.LAST_VALUE;
                final double gain = voice.isAudible() ? VOICE_GAIN : 0.0;
                voice.addTo(leftSide, rightSide, frames, gain * Math.cos(angle), gain * Math.sin(angle));
            }
        }
        for ( int i = 0; i < frames; i++ ) {
            samplesRef[2 * (firstFrame + i)] = toSample(leftSide[i]);
            samplesRef[2 * (firstFrame + i) + 1] = toSample(rightSide[i]);
        }
    }

    private static short toSample(double value)
    {
        return (short)Math.round(32767.0 * Math.max(-1.0, Math.min(1.0, value)));
    }

    @Override
    public void reset(int sampleRate)
    {
        for ( int i = 0; i < VOICES; i++ ) {
            voices[i].setSampleRate(sampleRate);
        }
        notes.reset();
    }

    @Override
    public void setChannelAudible(int channel, boolean audible)
    {
        notes.setChannelAudible(channel, audible);
    }

    @Override
    public void processEvent(MidiEvent event)
    {
        notes.processEvent(event);
    }

    /// BORROW: `samplesRef`: valid during the call.
    @Override
    public void render(short[] samplesRef, int firstFrame, int frames)
    {
        for ( int done = 0; done < frames; done += BLOCK ) {
            renderBlock(samplesRef, firstFrame + done, Math.min(BLOCK, frames - done));
        }
    }
}
