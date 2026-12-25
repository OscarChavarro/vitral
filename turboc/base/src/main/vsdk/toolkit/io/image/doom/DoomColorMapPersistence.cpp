#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/media/doom/DoomColorMap.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

const char *const DoomColorMapPersistence::MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
const char *const DoomColorMapPersistence::MAP_TYPE = "vsdk.toolkit.media.doom.DoomColorMap";

/**
C++ port note: NULL, with the message of the IOException of the cpp port in
`outProblemRef`, when the lump can not be read (Turbo C++ 3.0 has no exceptions)
*/
DoomColorMaps *DoomColorMapPersistence::importColorMaps(PersistenceElement &in, long length, String *outProblemRef)
{
    const long count = length / DoomColorMaps::COLORS;
    /// OWN: deleted in this function, returned to the caller.
    DoomColorMaps *maps;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *mapsLabelRef;
    long k;

    if (count <= 0)
    {
        *outProblemRef = "DoomColorMapPersistence: no whole map";
        return NULL;
    }
    maps = new DoomColorMaps();
    if (maps == NULL)
    {
        *outProblemRef = "DoomColorMapPersistence: out of memory";
        return NULL;
    }
    mapsLabelRef = in.startLabel(MAPS_TYPE, "colorMaps");
    for (k = 0; k < count; k++)
    {
        DoomColorMap map;
        if (!importColorMap(in, &map, outProblemRef))
        {
            in.endLabel(mapsLabelRef);
            delete maps;
            return NULL;
        }
        maps->add(map);
    }
    in.endLabel(mapsLabelRef);
    return maps;
}

BOOLEAN DoomColorMapPersistence::importColorMap(PersistenceElement &in, DoomColorMap *outMapRef, String *outProblemRef)
{
    ArrayList<unsigned char> indexes;
    /// BORROW: label owned by the persistence element `in`; valid until its `endLabel`; never
    /// deleted here.
    PersistenceLabel *labelRef;
    long color;
    int status;

    for (color = 0; color < DoomColorMaps::COLORS; color++)
    {
        indexes.add(0);
    }
    labelRef = in.startLabel(MAP_TYPE, "colorMap");
    status = in.readBytes(&indexes.get(0), 0, DoomColorMaps::COLORS);
    in.endLabel(labelRef);
    if (status != PERSISTENCE_OK)
    {
        *outProblemRef = "DoomColorMapPersistence: can not read the lump";
        return FALSE;
    }
    *outMapRef = DoomColorMap(indexes);
    return TRUE;
}
