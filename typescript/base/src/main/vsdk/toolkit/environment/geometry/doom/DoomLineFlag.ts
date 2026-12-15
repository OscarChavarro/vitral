/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomLineFlag`. A Java enum whose constants carry fields is a class with one
frozen instance per constant, in declaration order, so that `values()`, `name()` and `ordinal()` answer what the Java
ones answer.

The flags of a record of the LINEDEFS lump (DoomLine.getFlags) that the engine itself uses; each one is a bit. The other
bits are kept in the number, and each game gives them a meaning.
*/
export class DoomLineFlag {
    /** It blocks the moves */
    public static readonly BLOCKS = new DoomLineFlag("BLOCKS", 0, 1);
    /** It blocks the moves of the monsters */
    public static readonly BLOCKS_MONSTERS = new DoomLineFlag("BLOCKS_MONSTERS", 1, 2);
    /** It has two sides */
    public static readonly TWO_SIDED = new DoomLineFlag("TWO_SIDED", 2, 4);
    /** Its upper texture hangs from the ceiling of its front sector */
    public static readonly UPPER_TEXTURE_UNPEGGED = new DoomLineFlag("UPPER_TEXTURE_UNPEGGED", 3, 8);
    /** Its lower texture (or its middle texture) is placed from the bottom */
    public static readonly LOWER_TEXTURE_UNPEGGED = new DoomLineFlag("LOWER_TEXTURE_UNPEGGED", 4, 16);
    /** The automap shows it as a wall of one side (the secret doors, ML_SECRET) */
    public static readonly SECRET = new DoomLineFlag("SECRET", 5, 32);

    private static readonly VALUES: readonly DoomLineFlag[] = [
        DoomLineFlag.BLOCKS,
        DoomLineFlag.BLOCKS_MONSTERS,
        DoomLineFlag.TWO_SIDED,
        DoomLineFlag.UPPER_TEXTURE_UNPEGGED,
        DoomLineFlag.LOWER_TEXTURE_UNPEGGED,
        DoomLineFlag.SECRET,
    ];

    private constructor(
        private readonly constantName: string,
        private readonly constantOrdinal: number,
        private readonly mask: number,
    ) {
        Object.freeze(this);
    }

    public static values(): DoomLineFlag[] {
        return [...DoomLineFlag.VALUES];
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
    The bit of the flag in the flags of a line
    */
    public getMask(): number {
        return this.mask;
    }

    /**
    Whether the flags of a line have this one
    */
    public isIn(flags: number): boolean {
        return (flags & this.mask) !== 0;
    }
}
