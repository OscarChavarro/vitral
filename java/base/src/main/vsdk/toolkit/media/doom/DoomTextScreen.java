package vsdk.toolkit.media.doom;

import java.util.ArrayList;

/**
A screen of the text mode of the PC, as the Doom engine shows it when it ends (the ENDOOM lump of Doom, ENDTEXT of
Heretic and Hexen, ENDSTRF of Strife): 25 rows of 80 cells, each one with a character of the code page 437 and an
attribute with the colors of the character and of its background, and the blink.
*/
public class DoomTextScreen
{
    public static final int WIDTH = 80;
    public static final int HEIGHT = 25;

    // A character and its attribute for each cell, row by row (unsigned bytes)
    private final ArrayList<Integer> cells;

    /**
    cells has the character and the attribute of each of the WIDTH * HEIGHT cells, row by row
    */
    public DoomTextScreen(ArrayList<Integer> inCells)
    {
        cells = new ArrayList<Integer>(inCells);
    }

    /**
    The character of the cell, in the code page 437
    */
    public int getCharacter(int x, int y)
    {
        return cells.get(2 * (y * WIDTH + x));
    }

    /**
    The attribute of the cell: the color of the character in the low 4 bits, the color of the background in the next
    3 and the blink in the high one
    */
    public int getAttribute(int x, int y)
    {
        return cells.get(2 * (y * WIDTH + x) + 1);
    }

    /**
    The color of the character, from 0 to 15 in the palette of the text mode
    */
    public int getForeground(int x, int y)
    {
        return getAttribute(x, y) & 0x0F;
    }

    /**
    The color of the background, from 0 to 7
    */
    public int getBackground(int x, int y)
    {
        return (getAttribute(x, y) >> 4) & 0x07;
    }

    public boolean isBlinking(int x, int y)
    {
        return (getAttribute(x, y) & 0x80) != 0;
    }

    /**
    The character and the attribute of each cell, row by row, as the memory
    of the text mode of the PC keeps them (a VgaTextScreenDump)
    */
    public byte[] toBytes()
    {
        byte[] bytes = new byte[cells.size()];
        for ( int i = 0; i < bytes.length; i++ ) {
            bytes[i] = (byte)(int)cells.get(i);
        }
        return bytes;
    }
}
