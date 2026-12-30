package vsdk.toolkit.environment.background;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.camera.CameraRaySampler;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class FixedBackgroundTest
{
    private static final int WIDTH = 60;
    private static final int HEIGHT = 40;

    /// Red and green grow with the column and the row
    private static RGBAImageUncompressed gradient(int width, int height)
    {
        final RGBAImageUncompressed image = new RGBAImageUncompressed();

        image.init(width, height);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                image.putPixel(x, y, VSDK.unsigned8BitInteger2signedByte(4*x),
                    VSDK.unsigned8BitInteger2signedByte(4*y),
                    VSDK.unsigned8BitInteger2signedByte(255),
                    VSDK.unsigned8BitInteger2signedByte(255));
            }
        }
        return image;
    }

    private static Camera camera()
    {
        final Camera camera = new Camera();

        camera.setPosition(new Vector3Dd(3, -2, 1));
        camera.setFov(50);
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 4, 2));
        camera.updateViewportResize(WIDTH, HEIGHT);
        return camera;
    }

    /// An image of the size of the viewport is seen pixel by pixel
    @ParameterizedTest
    @CsvSource({"0, 0", "59, 0", "0, 39", "59, 39", "30, 20", "17, 5"})
    void given_anImageOfTheViewportSize_when_sampledByAProjector_then_itGivesThePixel(int x, int y)
    {
        // 1. Arrange
        final Camera camera = camera();
        final FixedBackground background = new FixedBackground(camera, gradient(WIDTH, HEIGHT));
        final Vector3Dd direction = new CameraRaySampler(camera).generateRay(x, y).getDirection().multiply(3);

        // Action
        final ColorRgb color = background.colorInDireccion(direction);

        // Assert
        assertThat(color.r()*255/4).isCloseTo(x, within(1.0e-6));
        assertThat(color.g()*255/4).isCloseTo(y, within(1.0e-6));
        assertThat(color.b()).isCloseTo(1, within(1.0e-9));
    }

    @Test
    void given_aSmallerImage_when_sampled_then_itIsStretchedToTheViewport()
    {
        // 1. Arrange
        final Camera camera = camera();
        final FixedBackground background = new FixedBackground(camera, gradient(WIDTH/2, HEIGHT/4));

        // Action
        final ColorRgb color = background.colorInDireccion(new CameraRaySampler(camera).generateRay(20, 16).getDirection());

        // Assert
        assertThat(color.r()*255/4).isCloseTo(10, within(1.0e-6));
        assertThat(color.g()*255/4).isCloseTo(4, within(1.0e-6));
    }

    @ParameterizedTest
    @CsvSource({"-2, 20", "62, 20", "30, -3", "30, 42"})
    void given_aDirectionOutsideTheViewport_when_sampled_then_itIsBlack(int x, int y)
    {
        // 1. Arrange
        final Camera camera = camera();
        final FixedBackground background = new FixedBackground(camera, gradient(WIDTH, HEIGHT));

        // Action
        final ColorRgb color = background.colorInDireccion(new CameraRaySampler(camera).generateRay(x, y).getDirection());

        // Assert
        assertThat(color).isEqualTo(new ColorRgb(0, 0, 0));
    }

    @Test
    void given_aDirectionNotInFrontOfTheCamera_when_sampled_then_itIsBlack()
    {
        // 1. Arrange
        final Camera camera = camera();
        final FixedBackground background = new FixedBackground(camera, gradient(WIDTH, HEIGHT));

        // Action
        final ColorRgb behind = background.colorInDireccion(camera.getFront().multiply(-1));
        final ColorRgb aside = background.colorInDireccion(camera.getLeft());

        // Assert
        assertThat(behind).isEqualTo(new ColorRgb(0, 0, 0));
        assertThat(aside).isEqualTo(new ColorRgb(0, 0, 0));
    }

    @Test
    void given_aBackground_when_replacingItsImage_then_itIsUsed()
    {
        // 1. Arrange
        final Camera camera = camera();
        final FixedBackground background = new FixedBackground(camera, gradient(2, 2));
        final RGBAImageUncompressed image = gradient(WIDTH, HEIGHT);

        // Action
        background.setImage(image);

        // Assert
        assertThat(background.getImage()).isSameAs(image);
        assertThat(background.getCamera()).isSameAs(camera);
    }
}
