package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventController;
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
    /// The decibels lost when a volume or a velocity is ten times lower
    private static final double DECIBELS_PER_DECADE = 40.0;
    /// The frequency of the key 0
    private static final double FIRST_FREQUENCY = 8.1758;
    private static final int KEYS_OF_OCTAVE = 12;
    /// The keys that the chips play: the other ones go up or down by octaves to them
    private static final int FIRST_KEY = 12;
    private static final int LAST_KEY = 107;

    private final FmInstrumentBank bank;
    private final FmSynthesizerVoice[] voices;
    private final int[] programs;
    private final int[] volumes;
    private final int[] expressions;
    private final int[] pans;
    /// The bend of each channel, in semitones
    private final double[] bends;
    private final boolean[] audible;
    private final double[] leftSide;
    private final double[] rightSide;
    private double sampleRate;
    private double time;
    private int notesStarted;

    public FmSynthesizer(FmInstrumentBank inBank)
    {
        bank = inBank;
        voices = new FmSynthesizerVoice[VOICES];
        for ( int i = 0; i < VOICES; i++ ) {
            voices[i] = new FmSynthesizerVoice();
        }
        programs = new int[GeneralMidi.CHANNELS];
        volumes = new int[GeneralMidi.CHANNELS];
        expressions = new int[GeneralMidi.CHANNELS];
        pans = new int[GeneralMidi.CHANNELS];
        bends = new double[GeneralMidi.CHANNELS];
        audible = new boolean[GeneralMidi.CHANNELS];
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            audible[i] = true;
        }
        leftSide = new double[BLOCK];
        rightSide = new double[BLOCK];
        sampleRate = 44100.0;
        time = 0.0;
        notesStarted = 0;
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
        notesStarted = 0;
        for ( int i = 0; i < VOICES; i++ ) {
            voices[i].silence();
        }
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            programs[i] = 0;
            volumes[i] = GeneralMidi.DEFAULT_VOLUME;
            expressions[i] = GeneralMidi.FULL_EXPRESSION;
            pans[i] = GeneralMidi.CENTERED_PAN;
            bends[i] = 0.0;
        }
    }

    @Override
    public void setChannelAudible(int channel, boolean inAudible)
    {
        audible[channel] = inAudible;
    }

    @Override
    public void processEvent(MidiEvent event)
    {
        final int channel = event.getChannel();
        if ( event.isKeyPress() ) {
            startNote(channel, event.getData(0), event.getData(1));
            return;
        }
        if ( event.isKeyRelease() ) {
            releaseNotes(channel, event.getData(0));
            return;
        }
        switch ( event.getCommand() ) {
          case PROGRAM_CHANGE:
            programs[channel] = event.getData(0);
            break;
          case CONTROL_CHANGE:
            changeController(channel, event.getController(), event.getData(1));
            break;
          case PITCH_BEND:
            bends[channel] = (double)(event.getBend() - GeneralMidi.CENTERED_BEND) * GeneralMidi.BEND_RANGE /
                GeneralMidi.CENTERED_BEND;
            for ( int i = 0; i < VOICES; i++ ) {
                if ( voices[i].isActive() && voices[i].getChannel() == channel ) {
                    voices[i].setBend(bends[channel]);
                }
            }
            break;
          default:
            break;
        }
    }

    private void changeController(int channel, MidiEventController controller, int value)
    {
        switch ( controller ) {
          case VOLUME:
            volumes[channel] = value;
            changeLosses(channel);
            break;
          case EXPRESSION:
            expressions[channel] = value;
            changeLosses(channel);
            break;
          case PAN:
            pans[channel] = value;
            break;
          case ALL_NOTES_OFF:
            for ( int key = 0; key < GeneralMidi.KEYS; key++ ) {
                releaseNotes(channel, key);
            }
            break;
          case ALL_SOUNDS_OFF:
            for ( int i = 0; i < VOICES; i++ ) {
                if ( voices[i].getChannel() == channel ) {
                    voices[i].silence();
                }
            }
            break;
          default:
            break;
        }
    }

    private void changeLosses(int channel)
    {
        for ( int i = 0; i < VOICES; i++ ) {
            if ( voices[i].isActive() && voices[i].getChannel() == channel ) {
                voices[i].setLoss(lossOf(channel, voices[i].getVelocity()));
            }
        }
    }

    /**
    The decibels that a velocity, and the volume and the expression of a channel,
    take from a note
    */
    private double lossOf(int channel, int velocity)
    {
        final double part = (double)velocity * volumes[channel] * expressions[channel] /
            (GeneralMidi.LAST_VALUE * GeneralMidi.LAST_VALUE * GeneralMidi.LAST_VALUE);
        return part <= 0.0 ? FmSynthesizerOperator.SILENCE :
            Math.min(FmSynthesizerOperator.SILENCE, -DECIBELS_PER_DECADE * Math.log10(part));
    }

    private void startNote(int channel, int key, int velocity)
    {
        final boolean percussion = channel == GeneralMidi.PERCUSSION_CHANNEL;
        if ( percussion && !bank.hasPercussion(key) ) {
            return;
        }
        releaseNotes(channel, key);
        final FmInstrument instrument = percussion ? bank.getPercussion(key) : bank.getProgram(programs[channel]);
        startVoice(instrument, 0, channel, key, velocity);
        if ( instrument.isDoubleVoice() ) {
            startVoice(instrument, 1, channel, key, velocity);
        }
        notesStarted++;
    }

    private void startVoice(FmInstrument instrument, int index, int channel, int key, int velocity)
    {
        final FmSynthesizerVoice voice = findVoice();
        voice.start(instrument.getVoice(index), channel, key, velocity, pitchOf(instrument, index, key),
            bends[channel], sampleRate, notesStarted);
        voice.setLoss(lossOf(channel, velocity));
    }

    /**
    A voice without a note, or else the one of the oldest released note, or of
    the oldest one
    */
    private FmSynthesizerVoice findVoice()
    {
        FmSynthesizerVoice found = voices[0];
        for ( int i = 0; i < VOICES; i++ ) {
            final FmSynthesizerVoice voice = voices[i];
            if ( !voice.isActive() ) {
                return voice;
            }
            if ( voice.isReleased() == found.isReleased() ? voice.getOrder() < found.getOrder() :
                 voice.isReleased() ) {
                found = voice;
            }
        }
        return found;
    }

    private void releaseNotes(int channel, int key)
    {
        for ( int i = 0; i < VOICES; i++ ) {
            final FmSynthesizerVoice voice = voices[i];
            if ( voice.isActive() && !voice.isReleased() && voice.getChannel() == channel && voice.getKey() == key ) {
                voice.release();
            }
        }
    }

    @Override
    public void render(short[] samples, int firstFrame, int frames)
    {
        for ( int done = 0; done < frames; done += BLOCK ) {
            renderBlock(samples, firstFrame + done, Math.min(BLOCK, frames - done));
        }
    }

    private void renderBlock(short[] samples, int firstFrame, int frames)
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
                final int channel = voice.getChannel();
                // The same power at any place between both sides
                final double angle = 0.5 * Math.PI * pans[channel] / GeneralMidi.LAST_VALUE;
                final double gain = audible[channel] ? VOICE_GAIN : 0.0;
                voice.addTo(leftSide, rightSide, frames, gain * Math.cos(angle), gain * Math.sin(angle), tremolo,
                    vibrato);
            }
        }
        for ( int i = 0; i < frames; i++ ) {
            samples[2 * (firstFrame + i)] = toSample(leftSide[i]);
            samples[2 * (firstFrame + i) + 1] = toSample(rightSide[i]);
        }
        time += frames / sampleRate;
    }

    private static short toSample(double value)
    {
        return (short)Math.round(32767.0 * Math.max(-1.0, Math.min(1.0, value)));
    }
}
