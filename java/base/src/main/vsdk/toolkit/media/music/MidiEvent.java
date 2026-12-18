package vsdk.toolkit.media.music;

/**
One event of a MIDI track (Standard MIDI Files 1.0), at a tick counted from
the start of the track. It is one of:
- a message of a channel: its status has the command in the high four bits
  (`MidiEventCommand`) and the channel, from 0 to 15, in the low
  ones, and it has one or two data numbers, from 0 to 127;
- a system exclusive message (`SYSTEM_EXCLUSIVE`, or `SYSTEM_EXCLUSIVE_REST`
  for what follows it), whose data are its bytes;
- a meta event (`META`), only of files, with its type and its bytes: the
  tempo, the name of a track, its end...

It does not change once it is made. `GeneralMidi` gives the names of what its
numbers mean.
*/
public final class MidiEvent
{
    private final int tick;
    private final MidiEventCommand command;
    private final int channel;
    private final int metaNumber;
    private final int[] data;

    private MidiEvent(int inTick, MidiEventCommand inCommand, int inChannel, int inMetaNumber, int[] inData)
    {
        tick = inTick;
        command = inCommand;
        channel = inChannel;
        metaNumber = inMetaNumber;
        data = inData.clone();
    }

    /**
    A message of a channel with two data numbers; the second one is ignored
    for the commands that have only one
    */
    public static MidiEvent ofChannel(int tick, MidiEventCommand command, int channel, int first, int second)
    {
        final int[] numbers = command.getNumberCount() == 1 ? new int[] { first } : new int[] { first, second };
        return new MidiEvent(tick, command, channel, -1, numbers);
    }

    /**
    A CONTROL_CHANGE
    */
    public static MidiEvent ofController(int tick, int channel, MidiEventController controller, int value)
    {
        return ofChannel(tick, MidiEventCommand.CONTROL_CHANGE, channel, controller.getNumber(), value);
    }

    public static MidiEvent ofMeta(int tick, MidiEventMetaType type, int[] bytes)
    {
        return ofMetaNumber(tick, type.getNumber(), bytes);
    }

    /**
    A meta event with the number of its type in a file, which may be OTHER
    */
    public static MidiEvent ofMetaNumber(int tick, int number, int[] bytes)
    {
        return new MidiEvent(tick, MidiEventCommand.META, -1, number, bytes);
    }

    /**
    command is SYSTEM_EXCLUSIVE or SYSTEM_EXCLUSIVE_REST
    */
    public static MidiEvent ofSystemExclusive(int tick, MidiEventCommand command, int[] bytes)
    {
        return new MidiEvent(tick, command, -1, -1, bytes);
    }

    public int getTick()
    {
        return tick;
    }

    /**
    The status byte, as the files have it
    */
    public int getStatus()
    {
        return isOfChannel() ? command.getStatus() | channel : command.getStatus();
    }

    public boolean isOfChannel()
    {
        return command.isOfChannel();
    }

    public MidiEventCommand getCommand()
    {
        return command;
    }

    /**
    The channel, from 0 to 15, of a message of a channel; -1 for the others
    */
    public int getChannel()
    {
        return channel;
    }

    /**
    The type of a meta event, or NONE
    */
    public MidiEventMetaType getMetaType()
    {
        return command == MidiEventCommand.META ? MidiEventMetaType.ofNumber(metaNumber) : MidiEventMetaType.NONE;
    }

    /**
    The number of the type of a meta event in a file, or -1
    */
    public int getMetaNumber()
    {
        return metaNumber;
    }

    /**
    The controller that a CONTROL_CHANGE changes, or NONE
    */
    public MidiEventController getController()
    {
        return command == MidiEventCommand.CONTROL_CHANGE ? MidiEventController.ofNumber(data[0]) :
            MidiEventController.NONE;
    }

    public int getDataCount()
    {
        return data.length;
    }

    /**
    A data number, from 0: the key and the velocity of a note, the number and
    the value of a controller, the program...
    */
    public int getData(int index)
    {
        return data[index];
    }

    /**
    Whether a key is pressed: a NOTE_ON with the velocity 0 releases it
    */
    public boolean isKeyPress()
    {
        return command == MidiEventCommand.NOTE_ON && data[1] > 0;
    }

    public boolean isKeyRelease()
    {
        return command == MidiEventCommand.NOTE_OFF || (command == MidiEventCommand.NOTE_ON && data[1] == 0);
    }

    /**
    The position of the wheel of a PITCH_BEND, from 0 to 16383
    */
    public int getBend()
    {
        return data[0] | (data[1] << 7);
    }

    /**
    The microseconds of a quarter note of a TEMPO
    */
    public int getTempo()
    {
        return data.length < 3 ? MidiTempoMap.DEFAULT_TEMPO : (data[0] << 16) | (data[1] << 8) | data[2];
    }

    /**
    The bytes of a meta event as a text
    */
    public String getText()
    {
        StringBuilder text = new StringBuilder();
        for ( int i = 0; i < data.length; i++ ) {
            text.append((char)data[i]);
        }
        return text.toString();
    }

    /**
    What the event does, in words: `channel 2: note on E2, velocity 120`. The
    channel is counted from 1, as the lists of General MIDI do.
    */
    public String describe()
    {
        if ( isOfChannel() ) {
            return "channel " + (channel + 1) + ": " + describeMessage();
        }
        if ( command != MidiEventCommand.META ) {
            return "system exclusive, " + data.length + " bytes";
        }
        switch ( getMetaType() ) {
          case TRACK_NAME:
            return "track name " + getText();
          case END_OF_TRACK:
            return "end of track";
          case TEMPO:
            return "tempo " + getTempo() + " microseconds per quarter note";
          default:
            return "meta event " + metaNumber + ", " + data.length + " bytes";
        }
    }

    private String describeMessage()
    {
        switch ( command ) {
          case NOTE_OFF:
            return "note off " + GeneralMidi.getKeyName(channel, data[0]);
          case NOTE_ON:
            return "note on " + GeneralMidi.getKeyName(channel, data[0]) + ", velocity " + data[1];
          case KEY_PRESSURE:
            return "key pressure " + GeneralMidi.getKeyName(channel, data[0]) + ", " + data[1];
          case CONTROL_CHANGE:
            return describeController() + " " + data[1];
          case PROGRAM_CHANGE:
            return "program " + data[0] + " " + GeneralMidi.getProgramName(data[0]);
          case CHANNEL_PRESSURE:
            return "channel pressure " + data[0];
          default:
            return "pitch bend " + (getBend() - GeneralMidi.CENTERED_BEND);
        }
    }

    private String describeController()
    {
        final MidiEventController controller = getController();
        return controller == MidiEventController.OTHER ? controller.getLabel() + " " + data[0] : controller.getLabel();
    }
}
