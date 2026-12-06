#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/stereo/StereoWiggleSchedule.h"


StereoWiggleSchedule::StereoWiggleSchedule(double timeLimit) :
    clock(),
    timeLimit(timeLimit),
    channelToShow(LEFT_CHANNEL),
    inFrame(FALSE)
{
    clock.start();
}

double StereoWiggleSchedule::getTimeLimit() const
{
    return timeLimit;
}

int StereoWiggleSchedule::getChannelToShow() const
{
    return channelToShow;
}

BOOLEAN StereoWiggleSchedule::isInFrame() const
{
    return inFrame;
}

void StereoWiggleSchedule::beginFrame()
{
    inFrame = TRUE;
}

void StereoWiggleSchedule::endFrame()
{
    inFrame = FALSE;
}

BOOLEAN StereoWiggleSchedule::showChannel(int channel)
{
    if ( !inFrame || channelToShow != channel ) {
        return FALSE;
    }
    inFrame = FALSE;
    checkTime();
    return TRUE;
}

void StereoWiggleSchedule::checkTime()
{
    clock.stop();
    if ( clock.getElapsedRealTime() > timeLimit ) {
        clock.start();
        channelToShow = channelToShow == LEFT_CHANNEL ? RIGHT_CHANNEL :
            LEFT_CHANNEL;
    }
}
