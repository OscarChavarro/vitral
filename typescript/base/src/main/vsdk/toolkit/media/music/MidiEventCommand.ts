/**
Port of `vsdk.toolkit.media.music.MidiEventCommand`. A Java enum whose constants carry fields is a class with one
frozen instance per constant, in declaration order, so that `values()`, `name()` and `ordinal()` answer what the Java
ones answer.

What a `MidiEvent` is: the command of a message of a channel, which is in the
high four bits of its status byte, or the whole status byte of the other events.
*/
export class MidiEventCommand {
    /** A key is released */
    public static readonly NOTE_OFF = new MidiEventCommand("NOTE_OFF", 0, 0x80, 2);
    /** A key is pressed, or released when its velocity is 0 */
    public static readonly NOTE_ON = new MidiEventCommand("NOTE_ON", 1, 0x90, 2);
    /** A pressed key is pressed harder or softer */
    public static readonly KEY_PRESSURE = new MidiEventCommand("KEY_PRESSURE", 2, 0xa0, 2);
    /** A `MidiEventController` takes a value */
    public static readonly CONTROL_CHANGE = new MidiEventCommand("CONTROL_CHANGE", 3, 0xb0, 2);
    /** The channel takes an instrument */
    public static readonly PROGRAM_CHANGE = new MidiEventCommand("PROGRAM_CHANGE", 4, 0xc0, 1);
    /** All the pressed keys of the channel are pressed harder or softer */
    public static readonly CHANNEL_PRESSURE = new MidiEventCommand("CHANNEL_PRESSURE", 5, 0xd0, 1);
    /** The wheel that bends the pitch moves */
    public static readonly PITCH_BEND = new MidiEventCommand("PITCH_BEND", 6, 0xe0, 2);
    /** A message of a maker of instruments, whose data are its bytes */
    public static readonly SYSTEM_EXCLUSIVE = new MidiEventCommand("SYSTEM_EXCLUSIVE", 7, 0xf0, 0);
    /** What follows a system exclusive message */
    public static readonly SYSTEM_EXCLUSIVE_REST = new MidiEventCommand("SYSTEM_EXCLUSIVE_REST", 8, 0xf7, 0);
    /** An event only of files, with its `MidiEventMetaType` and its bytes */
    public static readonly META = new MidiEventCommand("META", 9, 0xff, 0);
    /** The status bytes that no event of a file has */
    public static readonly UNKNOWN = new MidiEventCommand("UNKNOWN", 10, 0, 0);

    private static readonly VALUES: readonly MidiEventCommand[] = [
        MidiEventCommand.NOTE_OFF,
        MidiEventCommand.NOTE_ON,
        MidiEventCommand.KEY_PRESSURE,
        MidiEventCommand.CONTROL_CHANGE,
        MidiEventCommand.PROGRAM_CHANGE,
        MidiEventCommand.CHANNEL_PRESSURE,
        MidiEventCommand.PITCH_BEND,
        MidiEventCommand.SYSTEM_EXCLUSIVE,
        MidiEventCommand.SYSTEM_EXCLUSIVE_REST,
        MidiEventCommand.META,
        MidiEventCommand.UNKNOWN,
    ];
    private static readonly COMMAND_BITS = 0xf0;

    private constructor(
        private readonly constantName: string,
        private readonly constantOrdinal: number,
        private readonly status: number,
        private readonly numberCount: number,
    ) {
        Object.freeze(this);
    }

    public static values(): MidiEventCommand[] {
        return [...MidiEventCommand.VALUES];
    }

    public name(): string {
        return this.constantName;
    }

    public ordinal(): number {
        return this.constantOrdinal;
    }

    public toString(): string {
        return this.constantName;
    }

    /**
    The status byte, with the channel 0 in the messages of a channel
    */
    public getStatus(): number {
        return this.status;
    }

    /**
    How many data numbers follow the status of a message of a channel; 0 for the
    other events, whose length is in the file
    */
    public getNumberCount(): number {
        return this.numberCount;
    }

    /**
    Whether it is a message of a channel
    */
    public isOfChannel(): boolean {
        return this.numberCount > 0;
    }

    /**
    The command of a status byte, whatever its channel is, or UNKNOWN
    */
    public static ofStatus(status: number): MidiEventCommand {
        const wanted =
            status < MidiEventCommand.SYSTEM_EXCLUSIVE.status ? status & MidiEventCommand.COMMAND_BITS : status;
        const commands = MidiEventCommand.values();
        for (let i = 0; i < commands.length; i++) {
            if (commands[i]!.status === wanted) {
                return commands[i]!;
            }
        }
        return MidiEventCommand.UNKNOWN;
    }
}
