package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiSynthesizer;

/**
Plays MIDI by FM synthesis, the one of the cards of the games of the nineties
(Adlib, Sound Blaster...), with the instruments of an `FmInstrumentBank`: one or
two voices for each note, each one of a modulator and a carrier, and the
percussion of the channel 10.

It computes the waves of the operators with floating point numbers, with the
times and the depths of the chips of the OPL family. It is not an emulator of a
chip: it does not give its samples one by one, has more voices than it, and
places each channel anywhere between both sides.
*/
public class FmSynthesizer implements MidiSynthesizer
{
    /// The notes at once, or half of them for the instruments of two voices
    public static final int VOICES = 48;
    /// The samples with the same envelopes
    public static final int BLOCK = 32;

    /// The gain of a voice: several of them are heard at once
    private static final double VOICE_GAIN = 0.2;
    private static final double TREMOLO_FREQUENCY = 3.7;
    private static final double VIBRATO_FREQUENCY = 6.1;
    /// The frequency of the key 0
    private static final double FIRST_FREQUENCY = 8.1758;
    private static final int KEYS_OF_OCTAVE = 12;
    /// The keys that the chips play: the other ones go up or down by octaves to them
    private static final int FIRST_KEY = 12;
    private static final int LAST_KEY = 107;

    private final FmSynthesizerVoice[] voices;
    private final FmNotes notes;
    private final double[] leftSide;
    private final double[] rightSide;
    private double sampleRate;
    private double time;

    public FmSynthesizer(FmInstrumentBank inBank)
    {
        voices = new FmSynthesizerVoice[VOICES];
        for ( int i = 0; i < VOICES; i++ ) {
            voices[i] = new FmSynthesizerVoice();
        }
        notes = new FmNotes(inBank, voices);
        leftSide = new double[BLOCK];
        rightSide = new double[BLOCK];
        sampleRate = 44100.0;
        time = 0.0;
        reset(44100);
    }

    /**
    The frequency of a pitch, in semitones from the key 0
    */
    public static double frequencyOf(double pitch)
    {
        return FIRST_FREQUENCY * Math.pow(2.0, pitch / KEYS_OF_OCTAVE);
    }

    /**
    The pitch, in semitones from the key 0, that a voice of an instrument gives to a key: the fixed key of the
    instrument or the one of the note, with the offset of the voice, in the octaves that the chips play, and with the
    detune of the second voice
    @param voice 0 for the first voice and 1 for the second one
    */
    public static double pitchOf(FmInstrument instrument, int voice, int key)
    {
        int sounded = (instrument.hasFixedKey() ? instrument.getFixedKey() : key) +
            instrument.getVoice(voice).getKeyOffset();
        while ( sounded < FIRST_KEY ) {
            sounded += KEYS_OF_OCTAVE;
        }
        while ( sounded > LAST_KEY ) {
            sounded -= KEYS_OF_OCTAVE;
        }
        return sounded + (voice == 0 ? 0.0 : instrument.getDetune());
    }

    @Override
    public void reset(int inSampleRate)
    {
        sampleRate = inSampleRate;
        time = 0.0;
        for ( int i = 0; i < VOICES; i++ ) {
            voices[i].setSampleRate(inSampleRate);
        }
        notes.reset();
    }

    @Override
    public void setChannelAudible(int channel, boolean inAudible)
    {
        notes.setChannelAudible(channel, inAudible);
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

    /// BORROW: `samplesRef`: valid during the call.
    private void renderBlock(short[] samplesRef, int firstFrame, int frames)
    {
        for ( int i = 0; i < frames; i++ ) {
            leftSide[i] = 0.0;
            rightSide[i] = 0.0;
        }
        final double tremolo = 0.5 - 0.5 * Math.cos(2.0 * Math.PI * TREMOLO_FREQUENCY * time);
        final double vibrato = Math.sin(2.0 * Math.PI * VIBRATO_FREQUENCY * time);
        for ( int i = 0; i < VOICES; i++ ) {
            final FmSynthesizerVoice voice = voices[i];
            if ( voice.isActive() ) {
                // The same power at any place between both sides
                final double angle = 0.5 * Math.PI * voice.getPan() / GeneralMidi.LAST_VALUE;
                final double gain = voice.isAudible() ? VOICE_GAIN : 0.0;
                voice.addTo(leftSide, rightSide, frames, gain * Math.cos(angle), gain * Math.sin(angle), tremolo,
                    vibrato);
            }
        }
        for ( int i = 0; i < frames; i++ ) {
            samplesRef[2 * (firstFrame + i)] = toSample(leftSide[i]);
            samplesRef[2 * (firstFrame + i) + 1] = toSample(rightSide[i]);
        }
        time += frames / sampleRate;
    }

    private static short toSample(double value)
    {
        return (short)Math.round(32767.0 * Math.max(-1.0, Math.min(1.0, value)));
    }
}
