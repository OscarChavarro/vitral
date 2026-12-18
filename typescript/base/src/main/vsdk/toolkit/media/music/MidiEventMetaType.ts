/**
Port of `vsdk.toolkit.media.music.MidiEventMetaType`. A Java enum whose constants carry fields is a class with one
frozen instance per constant, in declaration order, so that `values()`, `name()` and `ordinal()` answer what the Java
ones answer.

What a meta event of a `MidiEvent` says. The event keeps the number of the ones
that are OTHER (`MidiEvent.getMetaNumber`).
*/
export class MidiEventMetaType {
    /** The name of its track, as a text */
    public static readonly TRACK_NAME = new MidiEventMetaType("TRACK_NAME", 0, 0x03);
    /** The last event of each track */
    public static readonly END_OF_TRACK = new MidiEventMetaType("END_OF_TRACK", 1, 0x2f);
    /** The microseconds of a quarter note from its tick on */
    public static readonly TEMPO = new MidiEventMetaType("TEMPO", 2, 0x51);
    /** Any other type: texts, time signatures, key signatures... */
    public static readonly OTHER = new MidiEventMetaType("OTHER", 3, -1);
    /** The event is not a meta one */
    public static readonly NONE = new MidiEventMetaType("NONE", 4, -1);

    private static readonly VALUES: readonly MidiEventMetaType[] = [
        MidiEventMetaType.TRACK_NAME,
        MidiEventMetaType.END_OF_TRACK,
        MidiEventMetaType.TEMPO,
        MidiEventMetaType.OTHER,
        MidiEventMetaType.NONE,
    ];

    private constructor(
        private readonly constantName: string,
        private readonly constantOrdinal: number,
        private readonly number: number,
    ) {
        Object.freeze(this);
    }

    public static values(): MidiEventMetaType[] {
        return [...MidiEventMetaType.VALUES];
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
    The number in the file, or -1 for OTHER and NONE
    */
    public getNumber(): number {
        return this.number;
    }

    /**
    The type of a number of a file, or OTHER
    */
    public static ofNumber(number: number): MidiEventMetaType {
        const types = MidiEventMetaType.values();
        for (let i = 0; i < types.length; i++) {
            if (types[i]!.number === number) {
                return types[i]!;
            }
        }
        return MidiEventMetaType.OTHER;
    }
}
