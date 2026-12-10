package vsdk.toolkit.io.image.doom;

import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.media.doom.DoomPicture;

/**
Reads the images of the Doom engine:
- a picture (patches and sprites): width, height, left and top offsets (4
  shorts), the offset of each column in the lump (ints), and each column as
  posts: the row of the post (a byte, 255 ends the column), its length, a
  padding byte, its texels and another padding byte;
- a flat: rows of 64 texels, without transparent texels.
A lump that is not an image throws IOException.
*/
public final class DoomPicturePersistence
{
    public static final int FLAT_WIDTH = 64;
    // The largest width and height of a picture
    public static final int MAXIMUM_SIZE = 4096;

    private DoomPicturePersistence()
    {
    }

    public static DoomPicture importPicture(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DoomPicturePersistence",
            "vsdk.toolkit.media.doom.DoomPicture", "picture");
        final int width = lump.readShort(0);
        final int height = lump.readShort(2);
        if ( width <= 0 || height <= 0 || width > MAXIMUM_SIZE || height > MAXIMUM_SIZE ) {
            lump.fail("the size of the picture is not valid");
        }
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int i = 0; i < width * height; i++ ) {
            indexes.add(0);
            opaque.add(0);
        }
        for ( int x = 0; x < width; x++ ) {
            int position = lump.readInt(8 + 4 * x);
            for ( int row = lump.readUnsignedByte(position); row != 0xff; row = lump.readUnsignedByte(position) ) {
                final int count = lump.readUnsignedByte(position + 1);
                for ( int i = 0; i < count; i++ ) {
                    final int y = row + i;
                    if ( y < height ) {
                        indexes.set(y * width + x, lump.readUnsignedByte(position + 3 + i));
                        opaque.set(y * width + x, 1);
                    }
                }
                position += count + 4;
            }
        }
        return new DoomPicture(width, height, lump.readShort(4), lump.readShort(6), indexes, opaque);
    }

    public static DoomPicture importFlat(PersistenceElement in, int length) throws IOException
    {
        final DoomLumpBytes lump = new DoomLumpBytes(in, length, "DoomPicturePersistence",
            "vsdk.toolkit.media.doom.DoomPicture", "flat");
        final int height = lump.size() / FLAT_WIDTH;
        if ( height == 0 ) {
            lump.fail("the flat has no rows");
        }
        ArrayList<Integer> indexes = new ArrayList<Integer>();
        ArrayList<Integer> opaque = new ArrayList<Integer>();
        for ( int i = 0; i < FLAT_WIDTH * height; i++ ) {
            indexes.add(lump.readUnsignedByte(i));
            opaque.add(1);
        }
        return new DoomPicture(FLAT_WIDTH, height, 0, 0, indexes, opaque);
    }
}
