#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/sound/SoundSource.h"

SoundSource::~SoundSource()
{
}

BOOLEAN SoundSource::isLive() const
{
    return FALSE;
}
