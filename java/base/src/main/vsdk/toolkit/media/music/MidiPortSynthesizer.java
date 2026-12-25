package vsdk.toolkit.media.music;

/**
The synthesizer at the other side of a `MidiOutputPort`, as a `MidiSynthesizer`:
it has the instruments and the loudspeaker, so this one gives silence, and what
it sends are the messages, each one with the time of its frame. The device of
its `MidiPlayer` only has to ask for the frames at their pace.

The values of the channels before the first note are sent once, and not one by
one: going to a position does not send all the messages before it.

A channel that is not audible has the volume 0 in the port.
*/
public class MidiPortSynthesizer implements MidiSynthesizer
{
    private static final int NOT_GIVEN = -1;
    private static final int BITS_OF_A_NUMBER = 7;

    private final MidiOutputPort port;
    private final int[] programs;
    private final int[] bends;
    /// The values of the controllers of each channel, one channel after the other
    private final int[] controllers;
    private final boolean[] audible;
    /// Whether the port received something in the channel after it was silenced
    private final boolean[] used;
    /// Whether the port does not have the values of the channel yet
    private final boolean[] pending;
    private double sampleRate;
    /// The time of the port for the frame 0, known when the first ones are asked for
    private double origin;
    private boolean started;
    private long frames;

    public MidiPortSynthesizer(MidiOutputPort inPort)
    {
        port = inPort;
        programs = new int[GeneralMidi.CHANNELS];
        bends = new int[GeneralMidi.CHANNELS];
        controllers = new int[GeneralMidi.CHANNELS * (GeneralMidi.LAST_VALUE + 1)];
        audible = new boolean[GeneralMidi.CHANNELS];
        used = new boolean[GeneralMidi.CHANNELS];
        pending = new boolean[GeneralMidi.CHANNELS];
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            audible[i] = true;
            used[i] = false;
        }
        sampleRate = 44100.0;
        origin = 0.0;
        started = false;
        frames = 0;
        forgetValues();
    }

    private void forgetValues()
    {
        for ( int i = 0; i < controllers.length; i++ ) {
            controllers[i] = NOT_GIVEN;
        }
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            programs[i] = 0;
            bends[i] = GeneralMidi.CENTERED_BEND;
            controllers[indexOf(i, MidiEventController.VOLUME.getNumber())] = GeneralMidi.DEFAULT_VOLUME;
            controllers[indexOf(i, MidiEventController.PAN.getNumber())] = GeneralMidi.CENTERED_PAN;
            pending[i] = true;
        }
    }

    private static int indexOf(int channel, int controller)
    {
        return channel * (GeneralMidi.LAST_VALUE + 1) + controller;
    }

    @Override
    public void reset(int inSampleRate)
    {
        for ( int i = 0; i < GeneralMidi.CHANNELS; i++ ) {
            if ( used[i] ) {
                sendController(i, MidiEventController.ALL_NOTES_OFF.getNumber(), 0);
                sendController(i, MidiEventController.ALL_SOUNDS_OFF.getNumber(), 0);
                used[i] = false;
            }
        }
        sampleRate = inSampleRate;
        started = false;
        frames = 0;
        forgetValues();
    }

    /**
    The time of the port for the next frame. The frames that are asked for late
    move the next ones, which keep their distances.
    */
    private double timeOfTheNextFrame()
    {
        final double now = port.getTime();
        final double seconds = frames / sampleRate;
        if ( !started || origin + seconds < now ) {
            origin = now - seconds;
            started = true;
        }
        return origin + seconds;
    }

    private void sendController(int channel, int controller, int value)
    {
        sendMessage(MidiEventCommand.CONTROL_CHANGE, channel, controller, value);
    }

    private void sendMessage(MidiEventCommand command, int channel, int first, int second)
    {
        final byte[] message = new byte[1 + command.getNumberCount()];
        message[0] = (byte)(command.getStatus() | channel);
        message[1] = (byte)first;
        if ( message.length > 2 ) {
            message[2] = (byte)second;
        }
        port.send(message, timeOfTheNextFrame());
    }

    private void sendVolume(int channel)
    {
        final int volume = MidiEventController.VOLUME.getNumber();
        sendController(channel, volume, audible[channel] ? controllers[indexOf(channel, volume)] : 0);
    }

    private void sendBend(int channel)
    {
        sendMessage(MidiEventCommand.PITCH_BEND, channel, bends[channel] & GeneralMidi.LAST_VALUE,
            bends[channel] >> BITS_OF_A_NUMBER);
    }

    /**
    Sends the values of a channel that the port does not have
    */
    private void sendPendingValues(int channel)
    {
        if ( !pending[channel] ) {
            return;
        }
        pending[channel] = false;
        used[channel] = true;
        sendController(channel, MidiEventController.RESET_ALL.getNumber(), 0);
        for ( int i = 0; i <= GeneralMidi.LAST_VALUE; i++ ) {
            final int value = controllers[indexOf(channel, i)];
            if ( value != NOT_GIVEN && i != MidiEventController.VOLUME.getNumber() ) {
                sendController(channel, i, value);
            }
        }
        sendVolume(channel);
        // After the banks of instruments, which are controllers
        sendMessage(MidiEventCommand.PROGRAM_CHANGE, channel, programs[channel], 0);
        sendBend(channel);
    }

    @Override
    public void processEvent(MidiEvent event)
    {
        if ( !event.isOfChannel() ) {
            return;
        }
        final int channel = event.getChannel();
        switch ( event.getCommand() ) {
          case PROGRAM_CHANGE:
            programs[channel] = event.getData(0);
            if ( !pending[channel] ) {
                sendMessage(MidiEventCommand.PROGRAM_CHANGE, channel, programs[channel], 0);
            }
            break;
          case PITCH_BEND:
            bends[channel] = event.getBend();
            if ( !pending[channel] ) {
                sendBend(channel);
            }
            break;
          case CONTROL_CHANGE:
            changeController(channel, event);
            break;
          default:
            sendPendingValues(channel);
            sendMessage(event.getCommand(), channel, event.getData(0),
                event.getDataCount() > 1 ? event.getData(1) : 0);
            break;
        }
    }

    private void changeController(int channel, MidiEvent event)
    {
        final int number = event.getData(0);
        // The last ones are orders to the channel, and not values that it keeps
        if ( number < MidiEventController.ALL_SOUNDS_OFF.getNumber() ) {
            controllers[indexOf(channel, number)] = event.getData(1);
        }
        if ( pending[channel] ) {
            return;
        }
        if ( event.getController() == MidiEventController.VOLUME ) {
            sendVolume(channel);
        }
        else {
            sendController(channel, number, event.getData(1));
        }
    }

    @Override
    public void setChannelAudible(int channel, boolean inAudible)
    {
        if ( audible[channel] == inAudible ) {
            return;
        }
        audible[channel] = inAudible;
        if ( !pending[channel] ) {
            sendVolume(channel);
        }
    }

    /**
    Silence: what is heard comes from the port
    */
    /// BORROW: `samplesRef`: valid during the call.
    @Override
    public void render(short[] samplesRef, int firstFrame, int inFrames)
    {
        timeOfTheNextFrame();
        for ( int i = 2 * firstFrame; i < 2 * (firstFrame + inFrames); i++ ) {
            samplesRef[i] = 0;
        }
        frames += inFrames;
    }
}
