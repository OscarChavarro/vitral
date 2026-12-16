package vsdk.toolkit.render.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.scene.doom.DoomLineSideElevationPart;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;

/**
The tests of DoomLineSideElevationPainter.
*/
class DoomLineSideElevationPainterTest
{
    private static DoomLineSideElevationPart part(boolean scrolling)
    {
        return new DoomLineSideElevationPart("WALL", 0.0, 64.0, 0.0, 32.0, 8.0, 72.0, 48.0, 16.0, scrolling,
            DoomMapDynamicState.MIDDLE);
    }

    @Test
    void theRowsOfTheTextureGoUp()
    {
        // Action
        final double[] uv = DoomLineSideElevationPainter.calculateTextureCoordinates(part(false), 64, 128, 40);

        // Assert: a part that does not scroll ignores the tic
        expectDoubleEq(8.0 / 64.0, uv[0]);
        expectDoubleEq(1.0 - 16.0 / 128.0, uv[1]);
        expectDoubleEq(72.0 / 64.0, uv[2]);
        expectDoubleEq(1.0 - 48.0 / 128.0, uv[3]);
    }

    @Test
    void aScrollingPartIsOneColumnFurtherAtEachTic()
    {
        // Action and assert: it starts again with the width of the texture
        expectDoubleEq(18.0 / 64.0,
            DoomLineSideElevationPainter.calculateTextureCoordinates(part(true), 64, 128, 10)[0]);
        expectDoubleEq(18.0 / 64.0,
            DoomLineSideElevationPainter.calculateTextureCoordinates(part(true), 64, 128, 74)[0]);
    }
}
