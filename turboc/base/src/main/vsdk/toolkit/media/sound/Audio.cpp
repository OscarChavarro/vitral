#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/sound/Audio.h"

const Class Audio::CLASS = { "Audio", &MediaEntity::CLASS };

const Class *
Audio::getClass() const
{
    return &CLASS;
}

double Audio::getDuration() const
{
    return getSampleRate() > 0 ? ((double)(getFrameCount())) / getSampleRate() : 0.0;
}

String Audio::nameOfChannels(long channels)
{
    String name;

    if (channels == 1)
    {
        return String("mono");
    }
    if (channels == 2)
    {
        return String("stereo");
    }
    name = String::valueOf(channels);
    name += " channels";
    return name;
}
