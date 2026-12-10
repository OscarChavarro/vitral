#include "vsdk/toolkit/media/music/DmxGusPatchTable.h"

/**
The index of the first line of the instrument, or -1 when the table does not have it
*/
long DmxGusPatchTable::find(long instrument) const
{
    for (long i = 0; i < getCount(); i++)
    {
        if (patches.get(i).getInstrument() == instrument)
        {
            return i;
        }
    }
    return -1;
}
