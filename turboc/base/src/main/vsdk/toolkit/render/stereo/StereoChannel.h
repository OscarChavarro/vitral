#ifndef __STEREO_CHANNEL__
#define __STEREO_CHANNEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"

/**
Channel arithmetic shared by the stereo strategies: which eye a channel
shows, and the region of the frame (half viewport or interlaced rows) that
each eye uses. The left channel shows the left eye unless the channels are
swapped.

C++ counterpart of Java's `vsdk.toolkit.render.stereo.StereoChannel`. C++
port note: Java's returned `int[]` viewport is an output array of 4.
*/
class StereoChannel {
public:
    /// Rows marked by the interlace pattern: 0, INTERLACE_ROW_STEP, ...
    enum { INTERLACE_ROW_STEP = 2 };

    /**
    @param leftChannel TRUE for the left channel
    @param swapChannels TRUE if the channels are swapped
    @return TRUE if the channel shows the left eye
    */
    static BOOLEAN isLeftEye(BOOLEAN leftChannel, BOOLEAN swapChannels);

    /**
    @param viewportRef x, y, width, height of the whole viewport
    @param leftEye TRUE for the left eye
    @param outViewportRef receives x, y, width, height of the half of the
    viewport for the eye (the left half for the left eye), side by side
    */
    /// BORROW: `viewportRef`, `outViewportRef`: valid during the call; never deleted here.
    static void calculateSideBySideViewport(const int viewportRef[4],
                                            BOOLEAN leftEye,
                                            int outViewportRef[4]);

    /**
    @param viewportHeight height of the viewport, in rows
    @return the rows marked by the interlace pattern (from the bottom): 0,
    2, 4... below the height
    */
    static ArrayList<int> calculateInterlaceMarkedRows(
        int viewportHeight);

    /**
    @param leftEye TRUE for the left eye
    @return TRUE if the eye is drawn on the marked rows of the interlace
    pattern (the right eye), FALSE if on the other rows (the left eye)
    */
    static BOOLEAN isDrawnOnMarkedRows(BOOLEAN leftEye);

private:
    StereoChannel();
};

#endif
