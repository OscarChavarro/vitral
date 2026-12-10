package vsdk.toolkit.io.geometry.doom.wad;

/**
An entry of the directory of a WAD file: the name of a lump and where its
bytes are in the file.
*/
public class WadLump
{
    // Up to 8 characters, without the null characters of the file
    private final String name;
    // Bytes from the start of the file
    private final int position;
    private final int size;

    public WadLump()
    {
        this("", 0, 0);
    }

    public WadLump(String inName, int inPosition, int inSize)
    {
        name = inName;
        position = inPosition;
        size = inSize;
    }

    public String getName()
    {
        return name;
    }

    public int getPosition()
    {
        return position;
    }

    public int getSize()
    {
        return size;
    }
}
