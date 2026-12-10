#include "vsdk/toolkit/io/geometry/doom/wad/WadDirectory.h"

long WadDirectory::findLump(const String &name) const
{
    for (long i = getLumpCount() - 1; i >= 0; i--)
    {
        if (lumps.get(i).getName().equalsIgnoreCase(name))
        {
            return i;
        }
    }
    return -1;
}
