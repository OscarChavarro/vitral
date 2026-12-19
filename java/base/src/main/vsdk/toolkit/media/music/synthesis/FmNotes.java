package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventController;

/**
Plays the messages of the 16 channels of MIDI with the voices of a synthesizer of FM and the instruments of an
`FmInstrumentBank`: one or two voices for each note, and the percussion of the channel 10. It keeps the program, the
controllers and the bend of each channel, and chooses which voice plays each note.

How a voice sounds is of each synthesizer.
*/
final class FmNotes
{
    /// The decibels lost when a volume or a velocity is ten times lower
    private static final double DECIBELS_PER_DECADE = 40.0;

    private final FmInstrumentBank bank;
    private final FmPlayedVoice[] voices;
    private final int[] programs;
    private final int[] volumes;
    private final int[] expressions;
    private final int[] pans;
    /// The bend of each channel, in semitones
    private final double[] bends;
    private final boolean[] audible;
    private int notesStarted;

    /**
    @param inVoices the ones of the synthesizer, which keeps them too
    */
    FmNotes(FmInstrumentBank inBank, FmPlayedVoice[] inVoices)
    {
        bank = inBank;
        voices = inVoices;
        programs = new int[GeneralMidi.CHANNELS];
        volumes = new int[GeneralMidi.CHANNELS];
        expressions = new int[GeneralMidi.CHANNELS];
        pans = new int[GeneralMidi.CHANNELS];
        bends = new double[GeneralMidi.CHANNELS];
        audible = new boolean[GeneralMidi.CHANNELS];
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            audible[i] = true;
        }
        notesStarted = 0;
    }

    /**
    Silence, with the values of General MIDI; the channels that are not audible stay so
    */
    void reset()
    {
        notesStarted = 0;
        for ( int i = 0; i < voices.length; i++ ) {
            voices[i].release();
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

    void setChannelAudible(int channel, boolean inAudible)
    {
        audible[channel] = inAudible;
        changePlaces(channel);
    }

    void processEvent(MidiEvent event)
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
            for ( int i = 0; i < voices.length; i++ ) {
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
            changePlaces(channel);
            break;
          case ALL_NOTES_OFF:
            for ( int key = 0; key < GeneralMidi.KEYS; key++ ) {
                releaseNotes(channel, key);
            }
            break;
          case ALL_SOUNDS_OFF:
            for ( int i = 0; i < voices.length; i++ ) {
                if ( voices[i].getChannel() == channel ) {
                    voices[i].release();
                    voices[i].silence();
                }
            }
            break;
          default:
            break;
        }
    }

    private void changePlaces(int channel)
    {
        for ( int i = 0; i < voices.length; i++ ) {
            if ( voices[i].isActive() && voices[i].getChannel() == channel ) {
                voices[i].setPlace(pans[channel], audible[channel]);
            }
        }
    }

    private void changeLosses(int channel)
    {
        for ( int i = 0; i < voices.length; i++ ) {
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
        final FmPlayedVoice voice = findVoice();
        if ( index > 0 && voice.isActive() && !voice.isReleased() && !voice.isSecond() ) {
            // The note is heard without its second voice rather than another one lost
            return;
        }
        voice.take(channel, key, velocity, notesStarted, index > 0);
        voice.start(instrument.getVoice(index), FmSynthesizer.pitchOf(instrument, index, key), bends[channel]);
        voice.setLoss(lossOf(channel, velocity));
        voice.setPlace(pans[channel], audible[channel]);
    }

    /**
    The voice that is missed the least: one without a note, or else the oldest one of the released notes, of the second
    voices of the instruments, or of all of them
    */
    private FmPlayedVoice findVoice()
    {
        FmPlayedVoice found = voices[0];
        for ( int i = 1; i < voices.length; i++ ) {
            final int better = worthOf(voices[i]) - worthOf(found);
            if ( better < 0 || better == 0 && voices[i].getOrder() < found.getOrder() ) {
                found = voices[i];
            }
        }
        return found;
    }

    private static int worthOf(FmPlayedVoice voice)
    {
        if ( !voice.isActive() ) {
            return 0;
        }
        if ( voice.isReleased() ) {
            return 1;
        }
        return voice.isSecond() ? 2 : 3;
    }

    private void releaseNotes(int channel, int key)
    {
        for ( int i = 0; i < voices.length; i++ ) {
            final FmPlayedVoice voice = voices[i];
            if ( voice.isActive() && !voice.isReleased() && voice.getChannel() == channel && voice.getKey() == key ) {
                voice.release();
            }
        }
    }
}
