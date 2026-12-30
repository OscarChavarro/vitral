#include "vsdk/toolkit/media/sound/SoundDevice.h"

SoundDevice::~SoundDevice()
{
}

bool SoundDevice::getTimestamp(SoundTimestamp &) const
{
    return false;
}

long long SoundDevice::getUnderrunCount() const
{
    return 0;
}
