package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the line sets that show the normals of triangle arrays.
*/
class MeshNormalLinesTest
{
    private static final double EPS = 1.0e-5;

    /// A triangle on the plane z = 1, clockwise seen from +z
    private static final float[] POSITIONS = {
        0, 0, 1,   0, 1, 1,   1, 0, 1
    };
    private static final float[] NORMALS = {
        0, 0, 1,   0, 0, 1,   0, 0, 1
    };

    @Test
    void given_triangle_when_vertexNormalLinesBuilt_then_oneLinePerVertex()
    {
        // 1. Arrange
        double size = 10;

        // Action
        float[] lines = MeshNormalLines.buildVertexNormalLines(POSITIONS,
            NORMALS, 3, size);

        // Assert
        assertThat(lines).hasSize(3 * 6);
        double epsilon = size * MeshNormalLines.NORMAL_START_EPSILON;
        double length = size * MeshNormalLines.VERTEX_NORMAL_SCALE;
        assertThat((double)lines[2]).isCloseTo(1 + epsilon, offset(EPS));
        assertThat((double)lines[5]).isCloseTo(1 + epsilon + length, offset(EPS));
        assertThat((double)lines[6]).isCloseTo(0, offset(EPS));
        assertThat((double)lines[7]).isCloseTo(1, offset(EPS));
    }

    @Test
    void given_triangleFacingTheOrigin_when_triangleNormalLinesBuilt_then_pointsAwayFromIt()
    {
        // 1. Arrange
        double size = 10;

        // Action
        float[] lines = MeshNormalLines.buildTriangleNormalLines(POSITIONS, 3,
            size);

        // Assert
        assertThat(lines).hasSize(6);
        double epsilon = size * MeshNormalLines.NORMAL_START_EPSILON;
        double length = size * MeshNormalLines.TRIANGLE_NORMAL_SCALE;
        assertThat((double)lines[0]).isCloseTo(1.0 / 3, offset(EPS));
        assertThat((double)lines[1]).isCloseTo(1.0 / 3, offset(EPS));
        assertThat((double)lines[2]).isCloseTo(1 + epsilon, offset(EPS));
        assertThat((double)lines[5]).isCloseTo(1 + epsilon + length, offset(EPS));
    }

    @Test
    void given_color_when_uniformColorsBuilt_then_everyVertexHasIt()
    {
        // 1. Arrange
        int vertexCount = 4;

        // Action
        float[] colors = MeshNormalLines.buildUniformColors(vertexCount,
            MeshNormalLines.TRIANGLE_NORMAL_COLOR);

        // Assert
        assertThat(colors).containsExactly(0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1);
    }
}
