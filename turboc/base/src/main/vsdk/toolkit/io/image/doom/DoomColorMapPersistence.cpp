#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

/**
C++ port note: NULL, with the message of the IOException of the cpp port in
`outProblem`, when the lump can not be read (Turbo C++ 3.0 has no exceptions)
*/
DoomColorMaps *DoomColorMapPersistence::importColorMaps(PersistenceElement &in, long length, String *outProblem)
{
    String problem;
    const DoomLumpBytes lump(in, length, "DoomColorMapPersistence", "vsdk.toolkit.media.doom.DoomColorMaps",
                             "colormap", &problem);
    const long size = lump.size() / DoomColorMaps::COLORS * DoomColorMaps::COLORS;
    long i;

    if (size == 0)
    {
        lump.fail("no whole map");
    }
    if (lump.hasFailed())
    {
        *outProblem = problem;
        return NULL;
    }

    ArrayList<unsigned char> indexes;
    for (i = 0; i < size; i++)
    {
        indexes.add(((unsigned char)(lump.readUnsignedByte(i))));
    }
    return new DoomColorMaps(indexes);
}
