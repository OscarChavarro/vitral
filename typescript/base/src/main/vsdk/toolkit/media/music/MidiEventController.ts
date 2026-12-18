/**
Port of `vsdk.toolkit.media.music.MidiEventController`. A Java enum whose constants carry fields is a class with one
frozen instance per constant, in declaration order, so that `values()`, `name()` and `ordinal()` answer what the Java
ones answer.

What a CONTROL_CHANGE of a `MidiEvent` changes in its channel, with the number
that General MIDI gives it. The event keeps the number of the ones that are
OTHER (its first data number).
*/
export class MidiEventController {
    public static readonly BANK = new MidiEventController("BANK", 0, 0, "bank");

    public static readonly MODULATION = new MidiEventController("MODULATION", 1, 1, "modulation");

    public static readonly VOLUME = new MidiEventController("VOLUME", 2, 7, "volume");
    /** From 0 (left) to 127 (right) */
    public static readonly PAN = new MidiEventController("PAN", 3, 10, "pan");
    /** A part of the volume, for the changes inside a music */
    public static readonly EXPRESSION = new MidiEventController("EXPRESSION", 4, 11, "expression");

    public static readonly BANK_LOW_BITS = new MidiEventController("BANK_LOW_BITS", 5, 32, "bank, low bits");

    public static readonly SUSTAIN_PEDAL = new MidiEventController("SUSTAIN_PEDAL", 6, 64, "sustain pedal");

    public static readonly SOFT_PEDAL = new MidiEventController("SOFT_PEDAL", 7, 67, "soft pedal");

    public static readonly REVERB = new MidiEventController("REVERB", 8, 91, "reverb");

    public static readonly CHORUS = new MidiEventController("CHORUS", 9, 93, "chorus");

    public static readonly ALL_SOUNDS_OFF = new MidiEventController("ALL_SOUNDS_OFF", 10, 120, "all sounds off");

    public static readonly RESET_ALL = new MidiEventController("RESET_ALL", 11, 121, "reset all controllers");

    public static readonly ALL_NOTES_OFF = new MidiEventController("ALL_NOTES_OFF", 12, 123, "all notes off");

    public static readonly MONO = new MidiEventController("MONO", 13, 126, "mono");

    public static readonly POLY = new MidiEventController("POLY", 14, 127, "poly");
    /** Any other controller */
    public static readonly OTHER = new MidiEventController("OTHER", 15, -1, "controller");
    /** The event does not change a controller */
    public static readonly NONE = new MidiEventController("NONE", 16, -1, "");

    private static readonly VALUES: readonly MidiEventController[] = [
        MidiEventController.BANK,
        MidiEventController.MODULATION,
        MidiEventController.VOLUME,
        MidiEventController.PAN,
        MidiEventController.EXPRESSION,
        MidiEventController.BANK_LOW_BITS,
        MidiEventController.SUSTAIN_PEDAL,
        MidiEventController.SOFT_PEDAL,
        MidiEventController.REVERB,
        MidiEventController.CHORUS,
        MidiEventController.ALL_SOUNDS_OFF,
        MidiEventController.RESET_ALL,
        MidiEventController.ALL_NOTES_OFF,
        MidiEventController.MONO,
        MidiEventController.POLY,
        MidiEventController.OTHER,
        MidiEventController.NONE,
    ];

    private constructor(
        private readonly constantName: string,
        private readonly constantOrdinal: number,
        private readonly number: number,
        private readonly label: string,
    ) {
        Object.freeze(this);
    }

    public static values(): MidiEventController[] {
        return [...MidiEventController.VALUES];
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
    The first data number of its events, or -1 for OTHER and NONE
    */
    public getNumber(): number {
        return this.number;
    }

    /**
    Its name in words
    */
    public getLabel(): string {
        return this.label;
    }

    /**
    The controller of the first data number of an event, or OTHER
    */
    public static ofNumber(number: number): MidiEventController {
        const controllers = MidiEventController.values();
        for (let i = 0; i < controllers.length; i++) {
            if (controllers[i]!.number === number) {
                return controllers[i]!;
            }
        }
        return MidiEventController.OTHER;
    }
}
