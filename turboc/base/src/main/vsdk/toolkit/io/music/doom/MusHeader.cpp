#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/io/music/doom/MusHeader.h"

MusHeader::MusHeader(long inScoreLength, long inScoreStart, long inPrimaryChannels, long inSecondaryChannels,
                     const ArrayList<int> &inInstruments)
    : scoreLength(inScoreLength), scoreStart(inScoreStart), primaryChannels(inPrimaryChannels),
      secondaryChannels(inSecondaryChannels), instruments(inInstruments)
{
}

long MusHeader::getInstrumentCount() const
{
    return instruments.size();
}

int MusHeader::getInstrument(long index) const
{
    return instruments.get(index);
}
