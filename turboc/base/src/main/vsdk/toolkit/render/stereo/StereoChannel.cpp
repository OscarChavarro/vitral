#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/stereo/StereoChannel.h"


BOOLEAN StereoChannel::isLeftEye(BOOLEAN leftChannel, BOOLEAN swapChannels)
{
    return leftChannel != swapChannels;
}

void StereoChannel::calculateSideBySideViewport(const int viewport[4],
                                                BOOLEAN leftEye,
                                                int outViewport[4])
{
    int halfWidth = viewport[2] / 2;

    if ( leftEye ) {
        outViewport[0] = viewport[0];
        outViewport[1] = viewport[1];
        outViewport[2] = halfWidth;
        outViewport[3] = viewport[3];
        return;
    }
    outViewport[0] = viewport[0] + halfWidth;
    outViewport[1] = viewport[1];
    outViewport[2] = halfWidth;
    outViewport[3] = viewport[3];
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
