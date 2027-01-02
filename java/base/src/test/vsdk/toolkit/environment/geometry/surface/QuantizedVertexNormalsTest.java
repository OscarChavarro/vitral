package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

class QuantizedVertexNormalsTest
{
    @Test
    void given_theTable_when_read_then_eachNormalHasLengthOneAndIsDifferent()
    {
        for ( int i = 0; i < QuantizedVertexNormals.COUNT; i++ ) {
            final Vector3Dd normal = QuantizedVertexNormals.get(i);
            assertThat(normal.length()).isCloseTo(1.0, offset(2.0e-6));
            for ( int j = 0; j < i; j++ ) {
                assertThat(normal.dotProduct(QuantizedVertexNormals.get(j))).isLessThan(0.999);
            }
        }
    }

    @Test
    void given_indexesOfTheFiles_when_read_then_theyHaveTheirDirections()
    {
        // The direction up, the first one and the last one
        assertThat(QuantizedVertexNormals.get(5).z()).isEqualTo(1.0);
        assertThat(QuantizedVertexNormals.get(0).x()).isEqualTo(-0.525731);
        assertThat(QuantizedVertexNormals.get(161).y()).isEqualTo(-0.587785);
    }
}
