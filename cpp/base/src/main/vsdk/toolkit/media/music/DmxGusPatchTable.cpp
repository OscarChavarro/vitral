#include "vsdk/toolkit/media/music/DmxGusPatchTable.h"

/**
The index of the first line of the instrument, or -1 when the table does not have it
*/
int DmxGusPatchTable::find(int instrument) const
{
    for (int i = 0; i < getCount(); i++)
    {
        if (patches.get(i).getInstrument() == instrument)
        {
            return i;
        }
    }
    return -1;
}
