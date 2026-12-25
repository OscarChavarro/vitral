package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.doom.DoomTextScreen;

/**
Reads the screens of the text mode of the Doom engine (ENDOOM, ENDTEXT, ENDSTRF): the character and the attribute of
each cell, row by row, as the memory of the text mode of the PC keeps them
*/
public final class DoomTextScreenPersistence
{
    /// The bytes of a screen: two for each cell
    public static final int SIZE = 2 * DoomTextScreen.WIDTH * DoomTextScreen.HEIGHT;

    private DoomTextScreenPersistence()
    {
    }

    /**
    The screen of the lump; the bytes after SIZE are not read into it. Throws
    IOException when the lump can not be read or is shorter than SIZE.
    */
    /// OWN (return): new object; the caller holds it.
    public static DoomTextScreen importTextScreen(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DoomTextScreenPersistence",
            "vsdk.toolkit.media.doom.DoomTextScreen", "textScreen");
        if ( lump.size() < SIZE ) {
            lump.fail("shorter than a screen");
        }
        ArrayList<Integer> cells = new ArrayList<Integer>();
        for ( int i = 0; i < SIZE; i++ ) {
            cells.add(lump.readUnsignedByte(i));
        }
        return new DoomTextScreen(cells);
    }
}
