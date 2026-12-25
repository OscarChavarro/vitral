#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/stereo/StereoChannel.h"


BOOLEAN StereoChannel::isLeftEye(BOOLEAN leftChannel, BOOLEAN swapChannels)
{
    return leftChannel != swapChannels;
}

void StereoChannel::calculateSideBySideViewport(const int viewportRef[4],
                                                BOOLEAN leftEye,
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

ArrayList<int> StereoChannel::calculateInterlaceMarkedRows(
    int viewportHeight)
{
    int count = viewportHeight <= 0 ? 0 :
        (viewportHeight + INTERLACE_ROW_STEP - 1) / INTERLACE_ROW_STEP;
    ArrayList<int> rows;

    for ( int i = 0; i < count; i++ ) {
        rows.add(i * INTERLACE_ROW_STEP);
    }
    return rows;
}

BOOLEAN StereoChannel::isDrawnOnMarkedRows(BOOLEAN leftEye)
{
    return !leftEye;
}
