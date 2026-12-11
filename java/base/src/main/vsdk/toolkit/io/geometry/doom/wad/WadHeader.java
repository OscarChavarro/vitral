package vsdk.toolkit.io.geometry.doom.wad;

/**
The header of a WAD file: its type, how many lumps its directory has and
where the directory is in the file.
*/
public class WadHeader
{
    // "IWAD" (the data of a game) or "PWAD" (a patch over it)
    private final String identification;
    private final int lumpCount;
    // Bytes from the start of the file
    private final int directoryPosition;

    public WadHeader(String inIdentification, int inLumpCount, int inDirectoryPosition)
    {
        identification = inIdentification;
        lumpCount = inLumpCount;
        directoryPosition = inDirectoryPosition;
    }

    public String getIdentification()
    {
        return identification;
    }

    public int getLumpCount()
    {
        return lumpCount;
    }

    public int getDirectoryPosition()
    {
        return directoryPosition;
    }
}
