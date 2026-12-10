package vsdk.toolkit.media.music;

/**
A line of the table of patches of the Gravis UltraSound of DMX (the DMXGUS lump): an instrument (the General MIDI
programs, then 128 plus the note of each percussion), the instrument whose patch plays it with each amount of
memory of the card (256, 512, 768 and 1024 KB), and the name of its patch
*/
public class DmxGusPatch
{
    /// The amounts of memory of the card
    public static final int MEMORY_SIZES = 4;
    /// The first instrument of the percussion: 128 plus the note
    public static final int FIRST_PERCUSSION = 128;

    private final int instrument;
    private final int[] patches;
    private final String name;

    /**
    The instrument 0 played by itself without a name, for the lists
    */
    public DmxGusPatch()
    {
        this(0, new int[MEMORY_SIZES], "");
    }

    public DmxGusPatch(int inInstrument, int[] inPatches, String inName)
    {
        instrument = inInstrument;
        patches = new int[MEMORY_SIZES];
        for ( int i = 0; i < MEMORY_SIZES; i++ ) {
            patches[i] = inPatches[i];
        }
        name = inName;
    }

    public int getInstrument()
    {
        return instrument;
    }

    /**
    The instrument whose patch plays this one with the memory memorySize: 0 for 256 KB to 3 for 1024 KB
    */
    public int getPatch(int memorySize)
    {
        return patches[memorySize];
    }

    /**
    The name of the patch file, without its extension
    */
    public String getName()
    {
        return name;
    }
}
