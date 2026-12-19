package vsdk.toolkit.media.music.synthesis;

import vsdk.toolkit.media.music.GeneralMidi;
import vsdk.toolkit.media.music.MidiEvent;
import vsdk.toolkit.media.music.MidiEventController;

/**
Plays the messages of the 16 channels of MIDI with the voices of a synthesizer. It keeps the program, the controllers
and the bend of each channel, and chooses which voice plays each note.

Which instrument plays a note is of each family of synthesizers (`FmNotes`, `SampledNotes`), and how a voice sounds, of
each synthesizer.
*/
abstract class MidiNotes
{
    /// The decibels that leave a note in silence
    static final double SILENCE = 96.0;
    /// What `takeVoice` gives when the note has to do without the voice
    protected static final int NO_VOICE = -1;

    /// The decibels lost when a volume or a velocity is ten times lower
    private static final double DECIBELS_PER_DECADE = 40.0;

    private final int voiceCount;
    private final int[] programs;
    private final int[] volumes;
    private final int[] expressions;
    private final int[] pans;
    /// The bend of each channel, in semitones
    private final double[] bends;
    private final boolean[] audible;
    private int notesStarted;

    protected MidiNotes(int inVoiceCount)
    {
        voiceCount = inVoiceCount;
        programs = new int[GeneralMidi.CHANNELS];
        volumes = new int[GeneralMidi.CHANNELS];
        expressions = new int[GeneralMidi.CHANNELS];
        pans = new int[GeneralMidi.CHANNELS];
        bends = new double[GeneralMidi.CHANNELS];
        audible = new boolean[GeneralMidi.CHANNELS];
        notesStarted = 0;
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            audible[i] = true;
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
            for ( int i = 0; i < voiceCount; i++ ) {
                if ( getPlayedVoice(i).getChannel() == channel ) {
                    getPlayedVoice(i).release();
                    getPlayedVoice(i).silence();
                }
            }
            break;
          default:
            break;
        }
    }

    private void changePlaces(int channel)
    {
        for ( int i = 0; i < voiceCount; i++ ) {
            if ( getPlayedVoice(i).isActive() && getPlayedVoice(i).getChannel() == channel ) {
                getPlayedVoice(i).setPlace(pans[channel], audible[channel]);
            }
        }
    }

    private void changeLosses(int channel)
    {
        for ( int i = 0; i < voiceCount; i++ ) {
            if ( getPlayedVoice(i).isActive() && getPlayedVoice(i).getChannel() == channel ) {
                getPlayedVoice(i).setLoss(lossOf(channel, getPlayedVoice(i).getVelocity()));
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
        return part <= 0.0 ? SILENCE : Math.min(SILENCE, -DECIBELS_PER_DECADE * Math.log10(part));
    }

    /**
    The voice that is missed the least: one without a note, or else the oldest one of the released notes, of the second
    voices of the instruments, or of all of them
    */
    private int findVoice()
    {
        int found = 0;
        for ( int i = 1; i < voiceCount; i++ ) {
            final int better = worthOf(getPlayedVoice(i)) - worthOf(getPlayedVoice(found));
            if ( better < 0 || (better == 0 && getPlayedVoice(i).getOrder() < getPlayedVoice(found).getOrder()) ) {
                found = i;
            }
        }
        return found;
    }

    private static int worthOf(PlayedVoice voice)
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
        for ( int i = 0; i < voiceCount; i++ ) {
            final PlayedVoice voice = getPlayedVoice(i);
            if ( voice.isActive() && !voice.isReleased() && voice.getChannel() == channel && voice.getKey() == key ) {
                voice.release();
            }
        }
    }

    /**
    A voice of the synthesizer, from 0 to its count
    */
    protected abstract PlayedVoice getPlayedVoice(int index);

    /**
    Plays a note with the instrument that the channel has for it, or does nothing when there is none: each voice of it
    is taken (`takeVoice`), started and settled (`settleVoice`)
    */
    protected abstract void startNote(int channel, int key, int velocity);

    /**
    A voice for a note, which is of the note from now on, or NO_VOICE: a note is heard without its second voice rather
    than another one lost
    */
    protected int takeVoice(int channel, int key, int velocity, boolean second)
    {
        final int index = findVoice();
        final PlayedVoice voice = getPlayedVoice(index);
        if ( second && voice.isActive() && !voice.isReleased() && !voice.isSecond() ) {
            return NO_VOICE;
        }
        voice.take(channel, key, velocity, notesStarted, second);
        return index;
    }

    /**
    Gives a voice that was started the volume and the place of its channel
    */
    protected void settleVoice(int index)
    {
        final PlayedVoice voice = getPlayedVoice(index);
        final int channel = voice.getChannel();
        voice.setLoss(lossOf(channel, voice.getVelocity()));
        voice.setPlace(pans[channel], audible[channel]);
    }

    protected int getProgram(int channel)
    {
        return programs[channel];
    }

    protected double getBend(int channel)
    {
        return bends[channel];
    }

    /**
    Silence, with the values of General MIDI; the channels that are not audible stay so
    */
    void reset()
    {
        notesStarted = 0;
        for ( int i = 0; i < voiceCount; i++ ) {
            getPlayedVoice(i).release();
            getPlayedVoice(i).silence();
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
            releaseNotes(channel, event.getData(0));
            startNote(channel, event.getData(0), event.getData(1));
            notesStarted++;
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
            for ( int i = 0; i < voiceCount; i++ ) {
                if ( getPlayedVoice(i).isActive() && getPlayedVoice(i).getChannel() == channel ) {
                    getPlayedVoice(i).setBend(bends[channel]);
                }
            }
            break;
          default:
            break;
        }
    }
}
