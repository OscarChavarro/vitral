#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/image/doom/DoomColorMapPersistence.h"
#include "vsdk/toolkit/media/doom/DoomColorMap.h"
#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

const char *const DoomColorMapPersistence::MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
const char *const DoomColorMapPersistence::MAP_TYPE = "vsdk.toolkit.media.doom.DoomColorMap";

/**
C++ port note: NULL, with the message of the IOException of the cpp port in
`outProblem`, when the lump can not be read (Turbo C++ 3.0 has no exceptions)
*/
DoomColorMaps *DoomColorMapPersistence::importColorMaps(PersistenceElement &in, long length, String *outProblem)
{
    const long count = length / DoomColorMaps::COLORS;
    DoomColorMaps *maps;
    PersistenceLabel *mapsLabel;
    long k;

    if (count <= 0)
    {
        *outProblem = "DoomColorMapPersistence: no whole map";
        return NULL;
    }
    maps = new DoomColorMaps();
    if (maps == NULL)
    {
        *outProblem = "DoomColorMapPersistence: out of memory";
        return NULL;
    }
    mapsLabel = in.startLabel(MAPS_TYPE, "colorMaps");
    for (k = 0; k < count; k++)
    {
        DoomColorMap map;
        if (!importColorMap(in, &map, outProblem))
        {
            in.endLabel(mapsLabel);
            delete maps;
            return NULL;
        }
        maps->add(map);
    }
    in.endLabel(mapsLabel);
    return maps;
}

BOOLEAN DoomColorMapPersistence::importColorMap(PersistenceElement &in, DoomColorMap *outMap, String *outProblem)
{
    ArrayList<unsigned char> indexes;
    PersistenceLabel *label;
    long color;
    int status;

    for (color = 0; color < DoomColorMaps::COLORS; color++)
    {
        indexes.add(0);
    }
    label = in.startLabel(MAP_TYPE, "colorMap");
    status = in.readBytes(&indexes.get(0), 0, DoomColorMaps::COLORS);
    in.endLabel(label);
    if (status != PERSISTENCE_OK)
    {
        *outProblem = "DoomColorMapPersistence: can not read the lump";
        return FALSE;
    }
    *outMap = DoomColorMap(indexes);
    return TRUE;
}
