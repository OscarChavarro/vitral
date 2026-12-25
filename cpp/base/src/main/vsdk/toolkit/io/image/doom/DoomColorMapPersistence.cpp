#include "java/io/IOException.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/media/doom/DoomColorMap.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

constexpr const char *DoomColorMapPersistence::MAPS_TYPE;
constexpr const char *DoomColorMapPersistence::MAP_TYPE;

DoomColorMaps *DoomColorMapPersistence::importColorMaps(PersistenceElement &in, int length)
{
    const int count = length / DoomColorMaps::COLORS;
    if (count <= 0)
    {
        throw java::IOException("DoomColorMapPersistence: no whole map");
    }
    /// OWN: deleted in this function, returned to the caller.
    DoomColorMaps *maps = new DoomColorMaps();
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *mapsLabelRef = in.startLabel(MAPS_TYPE, "colorMaps");
    try
    {
        for (int k = 0; k < count; k++)
        {
            maps->add(importColorMap(in));
        }
    }
    catch (const java::IOException &)
    {
        in.endLabel(mapsLabelRef);
        delete maps;
        throw;
    }
    in.endLabel(mapsLabelRef);
    return maps;
}

DoomColorMap DoomColorMapPersistence::importColorMap(PersistenceElement &in)
{
    java::ArrayList<unsigned char> indexes;
    for (int color = 0; color < DoomColorMaps::COLORS; color++)
    {
        indexes.add(0);
    }
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef = in.startLabel(MAP_TYPE, "colorMap");
    const int status = in.readBytes(&indexes.get(0), 0, DoomColorMaps::COLORS);
    in.endLabel(labelRef);
    if (status != PERSISTENCE_OK)
    {
        throw java::IOException("DoomColorMapPersistence: can not read the lump");
    }
    return DoomColorMap(indexes);
}
