package vsdk.toolkit.media.music;

/**
What a `MidiEvent` is: the command of a message of a channel, which is in the
high four bits of its status byte, or the whole status byte of the other events.
*/
public enum MidiEventCommand
{
    /** A key is released */
    NOTE_OFF(0x80, 2),
    /** A key is pressed, or released when its velocity is 0 */
    NOTE_ON(0x90, 2),
    /** A pressed key is pressed harder or softer */
    KEY_PRESSURE(0xA0, 2),
    /** A `MidiEventController` takes a value */
    CONTROL_CHANGE(0xB0, 2),
    /** The channel takes an instrument */
    PROGRAM_CHANGE(0xC0, 1),
    /** All the pressed keys of the channel are pressed harder or softer */
    CHANNEL_PRESSURE(0xD0, 1),
    /** The wheel that bends the pitch moves */
    PITCH_BEND(0xE0, 2),
    /** A message of a maker of instruments, whose data are its bytes */
    SYSTEM_EXCLUSIVE(0xF0, 0),
    /** What follows a system exclusive message */
    SYSTEM_EXCLUSIVE_REST(0xF7, 0),
    /** An event only of files, with its `MidiEventMetaType` and its bytes */
    META(0xFF, 0),
    /** The status bytes that no event of a file has */
    UNKNOWN(0, 0);

    private static final int COMMAND_BITS = 0xF0;

    private final int status;
    private final int numberCount;

    MidiEventCommand(int inStatus, int inNumberCount)
    {
        status = inStatus;
        numberCount = inNumberCount;
    }

    /**
    The status byte, with the channel 0 in the messages of a channel
    */
    public int getStatus()
    {
        return status;
    }

    /**
    How many data numbers follow the status of a message of a channel; 0 for the
    other events, whose length is in the file
    */
    public int getNumberCount()
    {
        return numberCount;
    }

    /**
    Whether it is a message of a channel
    */
    public boolean isOfChannel()
    {
        return numberCount > 0;
    }

    /**
    The command of a status byte, whatever its channel is, or UNKNOWN
    */
    public static MidiEventCommand ofStatus(int status)
    {
        final int wanted = status < SYSTEM_EXCLUSIVE.status ? status & COMMAND_BITS : status;
        final MidiEventCommand[] commands = values();
        for ( int i = 0; i < commands.length; i++ ) {
            if ( commands[i].status == wanted ) {
                return commands[i];
            }
        }
        return UNKNOWN;
    }
}
