#include "vsdk/toolkit/media/doom/DoomColorMaps.h"

DoomColorMaps::DoomColorMaps(const ArrayList<unsigned char> &inIndexes)
    : maps()
{
    ArrayList<unsigned char> map;
    long i;
    long color;
    for (i = 0; i + COLORS <= inIndexes.size(); i += COLORS)
    {
        map.clear();
        for (color = 0; color < COLORS; color++)
        {
            map.add(inIndexes.get(i + color));
        }
        maps.add(DoomColorMap(map));
    }
}
