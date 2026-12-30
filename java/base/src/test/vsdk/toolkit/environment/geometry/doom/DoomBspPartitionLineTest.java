package vsdk.toolkit.environment.geometry.doom;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Partition lines clipped to the window from (0, 0) to (128, 64).
*/
class DoomBspPartitionLineTest
{
    private static final double EPS = 1.0e-9;
    private static final Bounds2Di WINDOW = new Bounds2Di(new Vector2Di(0, 0), new Vector2Di(128, 64));

    private static DoomBspNode node(int x, int y, int dx, int dy)
    {
        return new DoomBspNode(new Vector2Di(x, y), new Vector2Di(dx, dy), new Bounds2Di(), new Bounds2Di(), 0, 0);
    }

    private static void expectPoint(double x, double y, double expectedX, double expectedY)
    {
        assertThat(x).isCloseTo(expectedX, offset(EPS));
        assertThat(y).isCloseTo(expectedY, offset(EPS));
    }

    @Test
    void verticalLineCrossesTheWindow()
    {
        // Action
        final DoomBspPartitionLine line = DoomBspPartitionLine.clip(node(32, 16, 0, -8), WINDOW);

        // Assert: from the top to the bottom, as the direction goes
        expectPoint(line.getStart().x(), line.getStart().y(), 32.0, 64.0);
        expectPoint(line.getEnd().x(), line.getEnd().y(), 32.0, 0.0);
    }

    @Test
    void diagonalLineFromOutsideTheWindow()
    {
        // Action: the line y = x, through (-100, -100) with direction (16, 16)
        final DoomBspPartitionLine line = DoomBspPartitionLine.clip(node(-100, -100, 16, 16), WINDOW);

        // Assert
        expectPoint(line.getStart().x(), line.getStart().y(), 0.0, 0.0);
        expectPoint(line.getEnd().x(), line.getEnd().y(), 64.0, 64.0);
    }

    @Test
    void lineThatMissesTheWindowOrHasNoDirection()
    {
        // Assert
        assertThat(DoomBspPartitionLine.clip(node(0, 100, 1, 0), WINDOW)).isNull();
        assertThat(DoomBspPartitionLine.clip(node(10, 10, 0, 0), WINDOW)).isNull();
    }
}
