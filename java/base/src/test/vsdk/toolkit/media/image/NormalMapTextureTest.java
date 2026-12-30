package vsdk.toolkit.media.image;

import java.nio.FloatBuffer;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

class NormalMapTextureTest
{
    @Test
    void given_normals_when_textureIsCreated_then_samplesAreExactAndBottomUp()
    {
        // 1. Arrange
        final NormalMap map = new NormalMap();
        map.init(1, 2);
        map.putNormal(0, 0, new Vector3Dd(0, 0, 3));
        map.putNormal(0, 1, new Vector3Dd(-2, 0, 0));

        // Action
        final NormalMapTexture texture = new NormalMapTexture(map);
        map.putNormal(0, 0, new Vector3Dd(1, 0, 0));
        final FloatBuffer samples = texture.getFloatSamples();

        // Assert
        final float[] values = new float[samples.remaining()];
        samples.get(values);
        assertThat(samples.isReadOnly()).isTrue();
        assertThat(values).containsExactly(0.0f, 0.5f, 0.5f, 0.5f, 0.5f, 1.0f);
        assertThat(texture.getPixel(0, 0)).hasToString("<127, 127, 255>");
        assertThat(texture.getPixel(0, 1)).hasToString("<0, 127, 127>");
        // Each request has its own position
        assertThat(texture.getFloatSamples().remaining()).isEqualTo(6);
    }
}
