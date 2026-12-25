package vsdk.toolkit.render.stereo;

/**
Channel arithmetic shared by the stereo strategies: which eye a channel
shows, and the region of the frame (half viewport or interlaced rows) that
each eye uses. The left channel shows the left eye unless the channels are
swapped.
*/
public final class StereoChannel
{
    /// Rows marked by the interlace pattern: 0, INTERLACE_ROW_STEP, ...
    public static final int INTERLACE_ROW_STEP = 2;

    private StereoChannel()
    {
    }

    /**
    @param leftChannel true for the left channel
    @param swapChannels true if the channels are swapped
    @return true if the channel shows the left eye
    */
    public static boolean isLeftEye(boolean leftChannel, boolean swapChannels)
    {
        return leftChannel != swapChannels;
    }

    /**
    @param viewportRef x, y, width, height of the whole viewport
    @param leftEye true for the left eye
    @return x, y, width, height of the half of the viewport for the eye (the
    left half for the left eye), side by side
    */
    /// BORROW: `viewportRef`: valid during the call.
    public static int[] calculateSideBySideViewport(int[] viewportRef,
                                                    boolean leftEye)
    {
        int halfWidth = viewportRef[2] / 2;

        if ( leftEye ) {
            return new int[] { viewportRef[0], viewportRef[1], halfWidth, viewportRef[3] };
        }
        return new int[] { viewportRef[0] + halfWidth, viewportRef[1], halfWidth,
            viewportRef[3] };
    }

    /**
    @param viewportHeight height of the viewport, in rows
    @return the rows marked by the interlace pattern (from the bottom): 0,
    2, 4... below the height
    */
    public static int[] calculateInterlaceMarkedRows(int viewportHeight)
    {
        int count = viewportHeight <= 0 ? 0 :
            (viewportHeight + INTERLACE_ROW_STEP - 1) / INTERLACE_ROW_STEP;
        int[] rows = new int[count];

        for ( int i = 0; i < count; i++ ) {
            rows[i] = i * INTERLACE_ROW_STEP;
        }
        return rows;
    }

    /**
    @param leftEye true for the left eye
    @return true if the eye is drawn on the marked rows of the interlace
    pattern (the right eye), false if on the other rows (the left eye)
    */
    public static boolean isDrawnOnMarkedRows(boolean leftEye)
    {
        return !leftEye;
    }
}
