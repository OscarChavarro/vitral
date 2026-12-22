package vsdk.framework.shapeMatching.plugins;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.util.HashMap;
import java.awt.image.BufferedImage;
import javax.imageio.ImageIO;

import org.junit.jupiter.api.Test;

import vsdk.framework.shapeMatching.ShapeDescriptor2DGenerator;
import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.media.shapeDescriptor.FourierShapeDescriptor;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.media.shapeDescriptor.ShapeDescriptor;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The descriptor of a distance field given as the contents of a PNG file.
*/
class ShapeDescriptor2DGeneratorFourierTest
{
    /**
    @return a gray PNG file of the size given, white on the columns before
    `whiteColumns` and black on the rest (written with the JDK, as base has
    no PNG writer of its own)
    */
    private static byte[] png(int size, int whiteColumns) throws Exception
    {
        BufferedImage image = new BufferedImage(size, size, BufferedImage.TYPE_BYTE_GRAY);
        for ( int y = 0; y < size; y++ ) {
            for ( int x = 0; x < size; x++ ) {
                image.getRaster().setSample(x, y, 0, x < whiteColumns ? 255 : 0);
            }
        }
        ByteArrayOutputStream output = new ByteArrayOutputStream();
        ImageIO.write(image, "png", output);
        return output.toByteArray();
    }

    @Test
    void given_pngOfADistanceField_when_calculatingItsDescriptor_then_isTheOneOfItsImage()
        throws Exception
    {
        // 1. Arrange
        ShapeDescriptor2DGeneratorFourier generator = new ShapeDescriptor2DGeneratorFourier();
        IndexedColorImageUncompressed image = new IndexedColorImageUncompressed();
        image.init(64, 64);
        for ( int y = 0; y < 64; y++ ) {
            for ( int x = 0; x < 64; x++ ) {
                image.putPixel(x, y, x < 32 ? 255 : 0);
            }
        }
        FourierShapeDescriptor expected = new ShapeDescriptor2DGenerator()
            .calculateCircularHarmonicsShapeDescriptor(image, "expected");

        // Action
        ShapeDescriptor descriptor = generator.calculateShapeDescriptor(
            new ByteArrayInputStream(png(64, 32)), "field.png", new HashMap<>());

        // Assert
        assertThat(descriptor).isInstanceOf(FourierShapeDescriptor.class);
        assertThat(descriptor.getLabel()).isEqualTo("DETACHED_DATA");
        assertThat(descriptor.getFeatureVector()).containsExactly(expected.getFeatureVector());
    }

    @Test
    void given_imageOfAnotherSize_when_calculatingItsDescriptor_then_hasNone()
        throws Exception
    {
        // 1. Arrange
        ShapeDescriptor2DGeneratorFourier generator = new ShapeDescriptor2DGeneratorFourier();

        // Action
        ShapeDescriptor descriptor = generator.calculateShapeDescriptor(
            new ByteArrayInputStream(png(32, 16)), "small.png", new HashMap<>());

        // Assert
        assertThat(descriptor).isNull();
    }

    @Test
    void given_contentsThatAreNotAnImage_when_calculatingTheirDescriptor_then_reportsAFatalError()
    {
        // 1. Arrange
        ShapeDescriptor2DGeneratorFourier generator = new ShapeDescriptor2DGeneratorFourier();
        byte[] text = "not an image".getBytes();

        // Action / Assert
        assertThatThrownBy(() -> generator.calculateShapeDescriptor(
            new ByteArrayInputStream(text), "text.png", new HashMap<>()))
            .isInstanceOf(VSDKFatalException.class);
    }
}
