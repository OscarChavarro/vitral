package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.doom.DoomPicture;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;

/**
The tests of DoomPicturePersistence, with their helpers.
*/
class DoomPicturePersistenceTest
{
    private static byte[] toArray(ArrayList<Integer> bytes)
    {
        byte[] array = new byte[bytes.size()];
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = (byte)(int)bytes.get(i);
        }
        return array;
    }

    /**
    The picture of the bytes
    */
    static DoomPicture importPicture(ArrayList<Integer> bytes) throws IOException
    {
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));
        return DoomPicturePersistence.importPicture(in, bytes.size());
    }

    static void addShort(ArrayList<Integer> bytes, int value)
    {
        bytes.add(value & 0xff);
        bytes.add((value >> 8) & 0xff);
    }

    static void addInt(ArrayList<Integer> bytes, int value)
    {
        addShort(bytes, value & 0xffff);
        addShort(bytes, (value >> 16) & 0xffff);
    }

    static void addBytes(ArrayList<Integer> bytes, int[] values, int count)
    {
        for ( int i = 0; i < count; i++ ) {
            bytes.add(values[i] & 0xFF);
        }
    }

    @Test
    void readsAPictureByColumnsOfPosts() throws IOException
    {
        // Arrange: 3 x 4 texels, offsets (1, 2); the column 0 has a post of 2
        // texels at the row 1, the column 1 none, the column 2 a texel at the
        // rows 0 and 3
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        addShort(bytes, 3);
        addShort(bytes, 4);
        addShort(bytes, 1);
        addShort(bytes, 2);
        addInt(bytes, 20);
        addInt(bytes, 27);
        addInt(bytes, 28);
        final int[] columns = { 1, 2, 0, 5, 6, 0, 255, 255, 0, 1, 0, 7, 0, 3, 1, 0, 8, 0, 255 };
        addBytes(bytes, columns, 19);

        // Action
        final DoomPicture picture = importPicture(bytes);

        // Assert
        expectEq(3, picture.getWidth());
        expectEq(4, picture.getHeight());
        expectEq(1, picture.getLeftOffset());
        expectEq(2, picture.getTopOffset());
        expectFalse(picture.isOpaque(0, 0));
        expectEq(5, picture.getIndex(0, 1));
        expectEq(6, picture.getIndex(0, 2));
        expectFalse(picture.isOpaque(0, 3));
        for ( int y = 0; y < 4; y++ ) {
            expectFalse(picture.isOpaque(1, y));
        }
        expectEq(7, picture.getIndex(2, 0));
        expectFalse(picture.isOpaque(2, 1));
        expectEq(8, picture.getIndex(2, 3));
    }

    @Test
    void aPictureWithoutWidthIsNotRead()
    {
        // Arrange
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < 4; i++ ) {
            addShort(bytes, 0);
        }

        // Action
        String message = "";
        try {
            importPicture(bytes);
        }
        catch ( IOException e ) {
            message = e.getMessage();
        }

        // Assert
        expectEq("DoomPicturePersistence: the size of the picture is not valid", message);
    }

    @Test
    void aPostPastTheEndOfTheLumpIsNotRead()
    {
        // Arrange: a column whose post is longer than the lump
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        addShort(bytes, 1);
        addShort(bytes, 8);
        addShort(bytes, 0);
        addShort(bytes, 0);
        addInt(bytes, 12);
        final int[] column = { 0, 8, 0, 1, 2 };
        addBytes(bytes, column, 5);

        // Action
        String message = "";
        try {
            importPicture(bytes);
        }
        catch ( IOException e ) {
            message = e.getMessage();
        }

        // Assert
        expectEq("DoomPicturePersistence: read past the end of the lump", message);
    }

    @Test
    void readsAFlatByRowsOf64Texels() throws IOException
    {
        // Arrange
        ArrayList<Integer> bytes = new ArrayList<Integer>();
        for ( int i = 0; i < 64 * 64; i++ ) {
            bytes.add((i / 64) & 0xFF);
        }
        FilePersistenceElement in = FilePersistenceElement.ofBytes(toArray(bytes));

        // Action
        final DoomPicture flat = DoomPicturePersistence.importFlat(in, bytes.size());

        // Assert
        expectEq(64, flat.getWidth());
        expectEq(64, flat.getHeight());
        expectEq(0, flat.getIndex(63, 0));
        expectEq(17, flat.getIndex(5, 17));
        expectFalse(flat.hasTransparency());
    }
}
