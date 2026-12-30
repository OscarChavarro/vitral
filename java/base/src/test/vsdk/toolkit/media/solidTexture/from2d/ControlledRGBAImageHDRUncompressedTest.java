package vsdk.toolkit.media.solidTexture.from2d;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.image.IndexedColorImageHDRUncompressed;

import static org.assertj.core.api.Assertions.assertThat;

class ControlledRGBAImageHDRUncompressedTest
{
    @Test
    void given_newImage_when_read_then_itIsARepeatedPlanarMapOfColors()
    {
        // Action
        final ControlledRGBAImageHDRUncompressed image = new ControlledRGBAImageHDRUncompressed();

        // Assert
        assertThat(image.getMapTypeEnum()).isEqualTo(ImageToSolidTextureProjectionMethods.PLANAR_MAP);
        assertThat(image.getInterpolationTypeEnum())
            .isEqualTo(ImageToSolidTextureInterpolationTypes.NO_INTERPOLATION);
        assertThat(image.getOnceFlag()).isFalse();
        assertThat(image.getUseColorFlag()).isTrue();
        assertThat(image.getIndexedData()).isNull();
        assertThat(image.getImageGradient()).isEqualTo(new Vector3Dd());
    }

    @Test
    void given_controlsAsNumbersOrConstants_when_set_then_bothViewsAgree()
    {
        // 1. Arrange
        final ControlledRGBAImageHDRUncompressed image = new ControlledRGBAImageHDRUncompressed();
        final IndexedColorImageHDRUncompressed indexed = new IndexedColorImageHDRUncompressed();

        // Action
        image.setMapType(5);
        image.setInterpolationType(ImageToSolidTextureInterpolationTypes.BI_LINEAR);
        image.setOnceFlag(true);
        image.setUseColorFlag(false);
        image.setImageGradient(new Vector3Dd(1, -1, 0));
        image.setIndexedData(indexed);
        final int interpolation = image.getInterpolationType();
        image.setInterpolationType(4);

        // Assert
        assertThat(image.getMapType()).isEqualTo(5);
        assertThat(image.getMapTypeEnum()).isEqualTo(ImageToSolidTextureProjectionMethods.TORUS_MAP);
        assertThat(interpolation).isEqualTo(2);
        assertThat(image.getInterpolationTypeEnum())
            .isEqualTo(ImageToSolidTextureInterpolationTypes.NORMALIZED_DIST);
        assertThat(image.getOnceFlag()).isTrue();
        assertThat(image.getUseColorFlag()).isFalse();
        assertThat(image.getImageGradient()).isEqualTo(new Vector3Dd(1, -1, 0));
        assertThat(image.getIndexedData()).isSameAs(indexed);
    }
}
