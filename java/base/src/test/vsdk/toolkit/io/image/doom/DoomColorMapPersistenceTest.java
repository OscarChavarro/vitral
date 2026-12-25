package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.doom.DoomColorMaps;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNe;

/**
The tests of DoomColorMapPersistence, with their helpers.
*/
class DoomColorMapPersistenceTest
{
    /**
    A lump of size bytes: the byte i is the map (i / 256) plus the color (i % 256), modulo 256
    */
    static ArrayList<Integer> lumpOf(int size)
    {
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < size; i++ ) {
            bytes.add((i / 256 + i % 256) & 0xFF);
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

    static DoomColorMaps read(ArrayList<Integer> bytes)
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        DoomColorMaps maps = null;
        try {
            maps = DoomColorMapPersistence.importColorMaps(in, bytes.size());
        }
        catch ( IOException e ) {
            maps = null;
        }
        return maps;
    }

    @Test
    void readsTheWholeMaps()
    {
        // Arrange: 34 maps, as Doom has, and part of another one
        final ArrayList<Integer> bytes = lumpOf(34 * 256 + 100);

        // Action
        DoomColorMaps maps = read(bytes);

        // Assert
        expectNe(null, maps);
        expectEq(34, maps.getCount());
        expectEq(7, maps.getIndex(0, 7));
        expectEq(40, maps.getIndex(33, 7));
    }

    @Test
    void aLumpWithoutAWholeMapIsNotRead()
    {
        // Arrange
        final ArrayList<Integer> bytes = lumpOf(255);

        // Action
        DoomColorMaps maps = read(bytes);

        // Assert
        expectEq(null, maps);
    }

    @Test
    void aLumpThatEndsBeforeItsLengthIsReported()
    {
        // Arrange: a map and a half
        final FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(lumpOf(256 + 128)));

        // Action
        String message = "";
        try {
            DoomColorMapPersistence.importColorMaps(in, 2 * 256);
        }
        catch ( IOException e ) {
            message = e.getMessage();
        }

        // Assert
        expectEq("DoomColorMapPersistence: can not read the lump", message);
    }
}
