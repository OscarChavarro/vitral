#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/media/sound/SilentPcmSoundOutput.h"

SilentPcmSoundOutput::SilentPcmSoundOutput(double inDuration)
    : duration(inDuration), started(FALSE), firstPosition(0.0), startTime(0.0)
{
}

double SilentPcmSoundOutput::now() const
{
    return (double)(System::currentTimeMillis()) / 1000.0;
}

BOOLEAN SilentPcmSoundOutput::start(double seconds)
{
    firstPosition = seconds;
    startTime = now();
    started = TRUE;
    return TRUE;
}

void SilentPcmSoundOutput::stop()
{
    started = FALSE;
}

BOOLEAN SilentPcmSoundOutput::isPlaying() const
{
    return started && getPosition() < duration;
}

double SilentPcmSoundOutput::getPosition() const
{
    return firstPosition + now() - startTime;
}

void SilentPcmSoundOutput::dispose()
{
    stop();
}
