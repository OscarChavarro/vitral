package vsdk.toolkit.environment.geometry.doom;

/**
The flags of a record of the LINEDEFS lump (DoomLine.getFlags) that the engine itself uses; each one is a bit. The other
bits are kept in the number, and each game gives them a meaning.
*/
public enum DoomLineFlag
{
    /** It blocks the moves */
    BLOCKS(1),
    /** It blocks the moves of the monsters */
    BLOCKS_MONSTERS(2),
    /** It has two sides */
    TWO_SIDED(4),
    /** Its upper texture hangs from the ceiling of its front sector */
    UPPER_TEXTURE_UNPEGGED(8),
    /** Its lower texture (or its middle texture) is placed from the bottom */
    LOWER_TEXTURE_UNPEGGED(16),
    /** The automap shows it as a wall of one side (the secret doors, ML_SECRET) */
    SECRET(32);

    private final int mask;

    DoomLineFlag(int inMask)
    {
        mask = inMask;
    }

    /**
    The bit of the flag in the flags of a line
    */
    public int getMask()
    {
        return mask;
    }

    /**
    Whether the flags of a line have this one
    */
    public boolean isIn(int flags)
    {
        return (flags & mask) != 0;
    }
}
