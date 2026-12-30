package vsdk.toolkit.environment.background;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Df;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Each face is an image whose red and green channels grow with the column and
the row, and whose blue channel identifies the face.
*/
class CubeMapBackgroundTest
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

    private static CubeMapBackground cubemap(Camera camera)
    {
        return new CubeMapBackground(camera, face(FRONT), face(RIGHT), face(BACK), face(LEFT),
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
        final CubeMapBackground background = cubemap(new Camera());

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
        final CubeMapBackground background = cubemap(camera);

        // Action
        final Camera initial = background.getCamera();
        background.setCamera(other);

        // Assert
        assertThat(initial).isSameAs(camera);
        assertThat(background.getCamera()).isSameAs(other);
        assertThat(background.getImages()).hasSize(6).doesNotContainNull();
    }

    @Test
    void MissingFaceAndZeroDirectionReturnBlack()
    {
        final CubeMapBackground background = new CubeMapBackground(null, null, null, null, null, null, null);
        for ( Vector3Dd direction : new Vector3Dd[] {new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0)} ) {
            final ColorRgb color = background.colorInDireccion(direction);
            assertThat(color.r()).isZero();
            assertThat(color.g()).isZero();
            assertThat(color.b()).isZero();
        }
    }

    /** Six images of 2 x 2 pixels, whose red is 10*side + 1, 2, 3 and 4 from the top left one */
    private static RGBAImageUncompressed[] smallImages()
    {
        final RGBAImageUncompressed[] images = new RGBAImageUncompressed[CubeMapBackground.SIDE_COUNT];
        for ( int i = 0; i < CubeMapBackground.SIDE_COUNT; i++ ) {
            images[i] = new RGBAImageUncompressed();
            assertThat(images[i].init(2, 2)).isTrue();
            for ( int j = 0; j < 4; j++ ) {
                images[i].putPixel(j % 2, j / 2, (byte)(10*i + j + 1), (byte)0, (byte)0, (byte)255);
            }
        }
        return images;
    }

    private static int redOf(RGBAImageUncompressed image, int x, int y)
    {
        final RGBAPixel pixel = new RGBAPixel();
        image.getPixelRgba(x, y, pixel);
        return pixel.getR();
    }

    @Test
    void given_theCornersOfASide_when_sampled_then_theOppositeBorderIsNotMixed()
    {
        final RGBAImageUncompressed[] images = smallImages();
        final CubeMapBackground background = new CubeMapBackground(null, images[0], images[1], images[2],
            images[3], images[4], images[5]);
        final float in = 0.9999f;
        // Top left and bottom right of each image, as seen from inside
        final Vector3Df[][] corners = {
            {new Vector3Df(-in, 1, in), new Vector3Df(in, 1, -in)},
            {new Vector3Df(1, in, in), new Vector3Df(1, -in, -in)},
            {new Vector3Df(in, -1, in), new Vector3Df(-in, -1, -in)},
            {new Vector3Df(-1, -in, in), new Vector3Df(-1, in, -in)},
            {new Vector3Df(-in, in, -1), new Vector3Df(in, -in, -1)},
            {new Vector3Df(-in, -in, 1), new Vector3Df(in, in, 1)}};
        for ( int i = 0; i < CubeMapBackground.SIDE_COUNT; i++ ) {
            assertThat((int)background.sampleInsideImage(corners[i][0]).getR()).as("side " + i).isEqualTo(10*i + 1);
            assertThat((int)background.sampleInsideImage(corners[i][1]).getR()).as("side " + i).isEqualTo(10*i + 4);
        }
    }

    @Test
    void given_aSide_when_itIsAFaceOfTheCard_then_onlyTheOnesAroundAreTurned()
    {
        final RGBAImageUncompressed[] images = smallImages();
        final CubeMapBackground background = new CubeMapBackground(null, images[0], images[1], images[2],
            images[3], images[4], null);
        for ( int i = 0; i < CubeMapBackground.UP; i++ ) {
            final RGBAImageUncompressed face = background.createCubeMapFace(i);
            assertThat(face).isNotNull();
            assertThat(redOf(face, 0, 0)).isEqualTo(10*i + (i == CubeMapBackground.DOWN ? 1 : 4));
            assertThat(redOf(face, 1, 0)).isEqualTo(10*i + (i == CubeMapBackground.DOWN ? 2 : 3));
        }
        assertThat(background.createCubeMapFace(CubeMapBackground.UP)).isNull();
        assertThat((int)background.sampleInsideImage(new Vector3Df(0, 0, 1)).getA()).isZero();
    }
}
