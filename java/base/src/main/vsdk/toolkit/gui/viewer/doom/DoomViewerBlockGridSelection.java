package vsdk.toolkit.gui.viewer.doom;

/**
The BLOCKMAP of a map selected in a viewer of the WAD files of the Doom engine
(DoomViewerElementPath): the name of the lump of the map and what the user
selected in it: the whole grid (block and list -1), the offset of a block,
or a list of lines, and maybe one of its words.
*/
public class DoomViewerBlockGridSelection
{
    private final String lump;
    private final int block;
    private final int list;
    private final int word;

    /**
    @param inLump the name of the lump of the map, such as "E1M1"
    @param inBlock the block of the selected offset, or -1
    @param inList the index of the selected list, in the order of the lump, or -1
    @param inWord the index of the selected word of the list, from its head, or -1
    */
    public DoomViewerBlockGridSelection(String inLump, int inBlock, int inList, int inWord)
    {
        lump = inLump;
        block = inBlock;
        list = inList;
        word = inWord;
    }

    public String getLump()
    {
        return lump;
    }

    public int getBlock()
    {
        return block;
    }

    public int getList()
    {
        return list;
    }

    public int getWord()
    {
        return word;
    }
}
