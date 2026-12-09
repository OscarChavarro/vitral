#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomLumpBytes.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

DoomColorMaps *DoomColorMapPersistence::importColorMaps(PersistenceElement &in, int length)
{
    const DoomLumpBytes lump(in, length, "DoomColorMapPersistence", "vsdk.toolkit.media.doom.DoomColorMaps",
                             "colormap");
    const int size = lump.size() / DoomColorMaps::COLORS * DoomColorMaps::COLORS;
    if (size == 0)
    {
        lump.fail("no whole map");
    }
    java::ArrayList<unsigned char> indexes;
    for (int i = 0; i < size; i++)
    {
        indexes.add(static_cast<unsigned char>(lump.readUnsignedByte(i)));
    }
    return new DoomColorMaps(indexes);
}
