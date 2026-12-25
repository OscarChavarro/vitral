#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/stereo/StereoChannel.h"

constexpr int StereoChannel::INTERLACE_ROW_STEP;

bool StereoChannel::isLeftEye(bool leftChannel, bool swapChannels)
{
    return leftChannel != swapChannels;
}

void StereoChannel::calculateSideBySideViewport(const int viewportRef[4],
                                                bool leftEye,
                                                int outViewportRef[4])
{
    int halfWidth = viewportRef[2] / 2;

    if ( leftEye ) {
        outViewportRef[0] = viewportRef[0];
        outViewportRef[1] = viewportRef[1];
        outViewportRef[2] = halfWidth;
        outViewportRef[3] = viewportRef[3];
        return;
    }
    outViewportRef[0] = viewportRef[0] + halfWidth;
    outViewportRef[1] = viewportRef[1];
    outViewportRef[2] = halfWidth;
    outViewportRef[3] = viewportRef[3];
}

java::ArrayList<int> StereoChannel::calculateInterlaceMarkedRows(
    int viewportHeight)
{
    int count = viewportHeight <= 0 ? 0 :
        (viewportHeight + INTERLACE_ROW_STEP - 1) / INTERLACE_ROW_STEP;
    java::ArrayList<int> rows;

    for ( int i = 0; i < count; i++ ) {
        rows.add(i * INTERLACE_ROW_STEP);
    }
    return rows;
}

bool StereoChannel::isDrawnOnMarkedRows(bool leftEye)
{
    return !leftEye;
}
