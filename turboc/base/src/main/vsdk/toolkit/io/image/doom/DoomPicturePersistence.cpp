#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/io/image/doom/DoomPicturePersistence.h"

BOOLEAN DoomPicturePersistence::importPicture(PersistenceElement &in, long length, DoomPicture *outPictureRef,
                                              String *outProblemRef)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DoomPicturePersistence", "vsdk.toolkit.media.doom.DoomPicture", "picture",
                             &problem);
    const long width = lump.readShort(0);
    const long height = lump.readShort(2);
    long i;
    long x;

    if (width <= 0 || height <= 0 || width > MAXIMUM_SIZE || height > MAXIMUM_SIZE)
    {
        lump.fail("the size of the picture is not valid");
    }
    if (lump.hasFailed())
    {
        *outProblemRef = problem;
        return FALSE;
    }

    ArrayList<unsigned char> indexes;
    ArrayList<unsigned char> opaque;
    for (i = 0; i < width * height; i++)
    {
        indexes.add(0);
        opaque.add(0);
    }

    for (x = 0; x < width && !lump.hasFailed(); x++)
    {
        long position = lump.readInt(8 + 4 * x);
        long row;

        for (row = lump.readUnsignedByte(position); row != 0xff && !lump.hasFailed();
             row = lump.readUnsignedByte(position))
        {
            const long count = lump.readUnsignedByte(position + 1);

            for (i = 0; i < count; i++)
            {
                const long y = row + i;

                if (y < height)
                {
                    indexes.set(y * width + x, ((unsigned char)(lump.readUnsignedByte(position + 3 + i))));
                    opaque.set(y * width + x, 1);
                }
            }
            position += count + 4;
        }
    }

    const long leftOffset = lump.readShort(4);
    const long topOffset = lump.readShort(6);
    if (lump.hasFailed())
    {
        *outProblemRef = problem;
        return FALSE;
    }
    *outPictureRef = DoomPicture(width, height, leftOffset, topOffset, indexes, opaque);
    return TRUE;
}

BOOLEAN DoomPicturePersistence::importFlat(PersistenceElement &in, long length, DoomPicture *outPictureRef,
                                           String *outProblemRef)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DoomPicturePersistence", "vsdk.toolkit.media.doom.DoomPicture", "flat",
                             &problem);
    const long height = lump.size() / FLAT_WIDTH;
    long i;

    if (height == 0)
    {
        lump.fail("the flat has no rows");
    }
    if (lump.hasFailed())
    {
        *outProblemRef = problem;
        return FALSE;
    }

    ArrayList<unsigned char> indexes;
    ArrayList<unsigned char> opaque;
    for (i = 0; i < FLAT_WIDTH * height; i++)
    {
        indexes.add(((unsigned char)(lump.readUnsignedByte(i))));
        opaque.add(1);
    }
    *outPictureRef = DoomPicture(FLAT_WIDTH, height, 0, 0, indexes, opaque);
    return TRUE;
}
