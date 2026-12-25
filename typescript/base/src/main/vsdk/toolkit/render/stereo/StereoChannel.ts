/**
Port of `vsdk.toolkit.render.stereo.StereoChannel`.

Channel arithmetic shared by the stereo strategies: which eye a channel
shows, and the region of the frame (half viewport or interlaced rows) that
each eye uses. The left channel shows the left eye unless the channels are
swapped.

Java's `int[]` results are `Int32Array`s here (Java's integer division).
*/
export class StereoChannel {
    /// Rows marked by the interlace pattern: 0, INTERLACE_ROW_STEP, ...
    public static readonly INTERLACE_ROW_STEP: number = 2;

    private constructor() {}

    /**
    @param leftChannel true for the left channel
    @param swapChannels true if the channels are swapped
    @return true if the channel shows the left eye
    */
    public static isLeftEye(leftChannel: boolean, swapChannels: boolean): boolean {
        return leftChannel !== swapChannels;
    }

    /**
    @param viewportRef x, y, width, height of the whole viewport
    @param leftEye true for the left eye
    @return x, y, width, height of the half of the viewport for the eye (the
    left half for the left eye), side by side
    */
    /// BORROW: `viewportRef`: valid during the call
    public static calculateSideBySideViewport(viewportRef: ArrayLike<number>, leftEye: boolean): Int32Array {
        const halfWidth: number = Math.trunc(viewportRef[2]! / 2);

        if (leftEye) {
            return Int32Array.of(viewportRef[0]!, viewportRef[1]!, halfWidth, viewportRef[3]!);
        }
        return Int32Array.of(viewportRef[0]! + halfWidth, viewportRef[1]!, halfWidth, viewportRef[3]!);
    }

    /**
    @param viewportHeight height of the viewport, in rows
    @return the rows marked by the interlace pattern (from the bottom): 0,
    2, 4... below the height
    */
    public static calculateInterlaceMarkedRows(viewportHeight: number): Int32Array {
        const count: number =
            viewportHeight <= 0
                ? 0
                : Math.trunc(
                      (viewportHeight + StereoChannel.INTERLACE_ROW_STEP - 1) / StereoChannel.INTERLACE_ROW_STEP,
                  );
        const rows: Int32Array = new Int32Array(count);

        for (let i: number = 0; i < count; i++) {
            rows[i] = i * StereoChannel.INTERLACE_ROW_STEP;
        }
        return rows;
    }

    /**
    @param leftEye true for the left eye
    @return true if the eye is drawn on the marked rows of the interlace
    pattern (the right eye), false if on the other rows (the left eye)
    */
    public static isDrawnOnMarkedRows(leftEye: boolean): boolean {
        return !leftEye;
    }
}
