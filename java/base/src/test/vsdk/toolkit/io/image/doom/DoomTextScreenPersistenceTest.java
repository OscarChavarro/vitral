package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.doom.DoomTextScreen;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of DoomTextScreenPersistence, with their helpers.
*/
class DoomTextScreenPersistenceTest
{
    /**
    A lump of size bytes, all spaces with a white character on black, but the cell of the column x and the row y
    */
    static ArrayList<Integer> lumpOf(int size, int x, int y, int character, int attribute)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < size; i++ ) {
            bytes.add(i % 2 == 0 ? (int)' ' : 0x07);
        }
        final int cell = 2 * (y * DoomTextScreen.WIDTH + x);
        if ( cell + 1 < size ) {
            bytes.set(cell, character & 0xFF);
            bytes.set(cell + 1, attribute & 0xFF);
        }
        return bytes;
    }

    private static byte[] toArray(ArrayList<Integer> bytes)
    {
        byte[] array = new byte[bytes.size()];
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = (byte)(int)bytes.get(i);
        }
        return array;
    }

    static DoomTextScreen read(ArrayList<Integer> bytes)
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        DoomTextScreen screen = null;
        try {
            screen = DoomTextScreenPersistence.importTextScreen(in, bytes.size());
        }
        catch ( IOException e ) {
            screen = null;
        }
        return screen;
    }

    @Test
    void readsTheCharacterAndTheColorsOfEachCell()
    {
        // Arrange: a blinking yellow 'D' on blue at the column 79 of the row 24
        final ArrayList<Integer> bytes = lumpOf(DoomTextScreenPersistence.SIZE, 79, 24, 'D', 0x9E);

        // Action
        DoomTextScreen screen = read(bytes);

        // Assert
        expectNe(null, screen);
        expectEq((int)'D', screen.getCharacter(79, 24));
        expectEq(0x0E, screen.getForeground(79, 24));
        expectEq(1, screen.getBackground(79, 24));
        expectTrue(screen.isBlinking(79, 24));
        expectEq((int)' ', screen.getCharacter(0, 0));
        expectFalse(screen.isBlinking(0, 0));
    }

    @Test
    void aLumpShorterThanAScreenIsNotRead()
    {
        // Arrange
        final ArrayList<Integer> bytes = lumpOf(DoomTextScreenPersistence.SIZE - 1, 0, 0, ' ', 0x07);

        // Action
        DoomTextScreen screen = read(bytes);

        // Assert
        expectEq(null, screen);
    }
}
