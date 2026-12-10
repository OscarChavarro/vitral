#include "vsdk/toolkit/media/music/DmxGusPatch.h"

/**
The instrument 0 played by itself without a name, for the lists

C++ port note: the constructors are defined here, not inline in the header
(Turbo C++ 3.0 rejects a loop in an inline constructor defined out of its
class)
*/
DmxGusPatch::DmxGusPatch()
    : instrument(0), name()
{
    long i;

    for (i = 0; i < MEMORY_SIZES; i++)
    {
        patches[i] = 0;
    }
}

DmxGusPatch::DmxGusPatch(long inInstrument, const long inPatches[MEMORY_SIZES], const String &inName)
    : instrument(inInstrument), name(inName)
{
    long i;

    for (i = 0; i < MEMORY_SIZES; i++)
    {
        patches[i] = inPatches[i];
    }
}
