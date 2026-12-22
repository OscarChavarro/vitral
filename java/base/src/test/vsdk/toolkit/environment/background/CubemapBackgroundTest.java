package vsdk.toolkit.environment.background;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Each face is an image whose red and green channels grow with the column and
the row, and whose blue channel identifies the face.
*/
class CubemapBackgroundTest
{
    private static final int SIZE = 64;
    private static final int FRONT = 0;
    private static final int RIGHT = 1;
    private static final int BACK = 2;
    private static final int LEFT = 3;
    private static final int DOWN = 4;
    private static final int UP = 5;

    private static RGBAImageUncompressed face(int index)
    {
        final RGBAImageUncompressed image = new RGBAImageUncompressed();

        image.init(SIZE, SIZE);
        for ( int y = 0; y < SIZE; y++ ) {
            for ( int x = 0; x < SIZE; x++ ) {
                image.putPixel(x, y, VSDK.unsigned8BitInteger2signedByte(4*x),
                    VSDK.unsigned8BitInteger2signedByte(4*y),
                    VSDK.unsigned8BitInteger2signedByte(40*index),
                    VSDK.unsigned8BitInteger2signedByte(255));
            }
        }
        return image;
    }

    private static CubemapBackground cubemap(Camera camera)
    {
        return new CubemapBackground(camera, face(FRONT), face(RIGHT), face(BACK), face(LEFT),
            face(DOWN), face(UP));
    }

    /// Columns grow to the right and rows downwards, for an observer at the center
    @ParameterizedTest
    @CsvSource({
        "0, 1, 0, 0, 32, 32", "0.5, 1, 0, 0, 48, 32", "0, 1, 0.5, 0, 32, 16",
        "1, 0, 0, 1, 32, 32", "1, 0.5, 0, 1, 16, 32", "1, 0, 0.5, 1, 32, 16",
        "0, -1, 0, 2, 32, 32", "0.5, -1, 0, 2, 16, 32", "0, -1, 0.5, 2, 32, 16",
        "-1, 0, 0, 3, 32, 32", "-1, 0.5, 0, 3, 48, 32", "-1, 0, 0.5, 3, 32, 16",
        "0, 0, -1, 4, 32, 32", "0.5, 0, -1, 4, 48, 32", "0, 0.5, -1, 4, 32, 16",
        "0, 0, 1, 5, 32, 32", "0.5, 0, 1, 5, 48, 32", "0, 0.5, 1, 5, 32, 48",
        "0, 20, 10, 0, 32, 16"})
    void given_aDirection_when_sampled_then_itGivesTheTexelOfItsFace(
        double dx, double dy, double dz, int face, double column, double row)
    {
        // 1. Arrange
        final CubemapBackground background = cubemap(new Camera());

        // Action
        final ColorRgb color = background.colorInDireccion(new Vector3Dd(dx, dy, dz));

        // Assert
        assertThat(color.b()*255/40).isCloseTo(face, within(1.0e-9));
        assertThat(color.r()*255/4).isCloseTo(column, within(1.0e-6));
        assertThat(color.g()*255/4).isCloseTo(row, within(1.0e-6));
    }

    @Test
    void given_aCubemap_when_readingItsParts_then_theyAreTheGivenOnes()
    {
        // 1. Arrange
        final Camera camera = new Camera();
        final Camera other = new Camera();
        final CubemapBackground background = cubemap(camera);

        // Action
        final Camera initial = background.getCamera();
        background.setCamera(other);

        // Assert
        assertThat(initial).isSameAs(camera);
        assertThat(background.getCamera()).isSameAs(other);
        assertThat(background.getImages()).hasSize(6).doesNotContainNull();
    }
}
