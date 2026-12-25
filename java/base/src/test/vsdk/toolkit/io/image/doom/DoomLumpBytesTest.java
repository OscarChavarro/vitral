package vsdk.toolkit.io.image.doom;

import java.io.IOException;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.FilePersistenceElement;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectThrow;

/**
The tests of DoomLumpBytes, with their helpers.
*/
class DoomLumpBytesTest
{
    /**
    The message of the reading of a lump of a length from the bytes, or an empty text
    */
    private static String messageOf(byte[] bytes, int length)
    {
        try {
            new DoomLumpBytes(FilePersistenceElement.ofBytes(bytes), length, "Reader", "byte[]", "lump");
        }
        catch ( IOException e ) {
            return e.getMessage();
        }
        return "";
    }

    @Test
    void readsNumbersAndNames() throws IOException
    {
        // Arrange: -2 in 16 bits, then 0x80000001 in 32 bits, a name that ends in a zero and one of 8 characters
        final byte[] bytes = { (byte)0xFE, (byte)0xFF, 1, 0, 0, (byte)0x80, 'S', 'K', 'Y', '1', 0, 'x', 'x', 'x',
                               'S', 'T', 'A', 'R', 'T', 'A', 'N', '3' };

        // Action
        final DoomLumpBytes lump = new DoomLumpBytes(FilePersistenceElement.ofBytes(bytes), bytes.length, "Reader",
            "byte[]", "lump");

        // Assert
        expectEq(22, lump.size());
        expectEq(0xFE, lump.readUnsignedByte(0));
        expectEq(-2, lump.readShort(0));
        expectEq(1, lump.readShort(2));
        expectEq(-2147483647, lump.readInt(2));
        expectEq("SKY1", lump.readName(6));
        expectEq("STARTAN3", lump.readName(14));
        expectEq("KY", lump.readText(7, 2));
        expectThrow(IOException.class, () -> lump.readUnsignedByte(-1));
        expectThrow(IOException.class, () -> lump.readShort(21));
        expectThrow(IOException.class, () -> lump.readName(15));
    }

    @Test
    void reportsWhatItCanNotRead()
    {
        // Arrange
        final byte[] bytes = { 1, 2, 3 };

        // Action and assert: the messages start with the reader of the lump
        expectEq("", messageOf(bytes, 3));
        expectEq("", messageOf(bytes, 0));
        expectEq("Reader: can not read the lump", messageOf(bytes, 4));
        expectEq("Reader: negative length", messageOf(bytes, -1));
    }
}
