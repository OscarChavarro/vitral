package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the widening of segments into the triangles of lines of a given
width in pixels.
*/
class ThickLineTessellatorTest
{
    private static final double EPS = 1.0e-6;

    @Test
    void given_horizontalSegment_when_tessellated_then_isARectangleOfTheWidth()
    {
        // 1. Arrange
        float[] positions = {-0.5f, 0.0f, 0.25f, 0.5f, 0.0f, 0.25f};
        float[] colors = {1, 0, 0, 0, 0, 1};

        // Action
        // A width of 10 pixels in a viewport of 100 x 200 pixels
        ThickLineTessellator lines = new ThickLineTessellator(
            Matrix4x4d.identityMatrix(), positions, colors, 10.0, 100, 200);

        // Assert
        float[] p = lines.getPositions();
        float[] c = lines.getColors();
        assertThat(p).hasSize(18);
        assertThat(c).hasSize(18);
        double minY = Double.MAX_VALUE;
        double maxY = -Double.MAX_VALUE;
        for ( int i = 0; i < 6; i++ ) {
            minY = Math.min(minY, p[3*i + 1]);
            maxY = Math.max(maxY, p[3*i + 1]);
            assertThat((double)p[3*i + 2]).isCloseTo(0.25, offset(EPS));
            // Red at the start, blue at the end
            if ( p[3*i] < 0 ) {
                assertThat(c[3*i]).isEqualTo(1.0f);
            }
            else {
                assertThat(c[3*i + 2]).isEqualTo(1.0f);
            }
        }
        // 10 pixels are 0.1 units of the 2 units of the height of 200 pixels
        assertThat(maxY - minY).isCloseTo(0.1, offset(EPS));
    }

    @Test
    void given_segmentsOutsideOrDegenerate_when_tessellated_then_areSkipped()
    {
        // 1. Arrange
        float[] positions = {
            2.0f, 2.0f, 0.0f,  3.0f, 2.0f, 0.0f,
            0.1f, 0.1f, 0.0f,  0.1f, 0.1f, 0.0f,
            -2.0f, 0.0f, 0.0f,  0.0f, 0.0f, 0.0f
        };
        float[] colors = new float[positions.length];

        // Action
        ThickLineTessellator lines = new ThickLineTessellator(
            Matrix4x4d.identityMatrix(), positions, colors, 3.0, 100, 100);

        // Assert
        // Only the third one, clipped at x = -1
        float[] p = lines.getPositions();
        assertThat(p).hasSize(18);
        for ( int i = 0; i < 6; i++ ) {
            assertThat((double)p[3*i]).isBetween(-1.0 - EPS, 0.0 + EPS);
        }
    }
}
