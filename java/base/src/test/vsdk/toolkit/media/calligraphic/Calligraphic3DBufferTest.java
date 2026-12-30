package vsdk.toolkit.media.calligraphic;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

class Calligraphic3DBufferTest
{
    @Test
    void given_lines_when_added_then_theyAreReadInOrder()
    {
        // 1. Arrange
        final Calligraphic3DBuffer buffer = new Calligraphic3DBuffer();

        // Action
        buffer.add3DLine(new Vector3Dd(1, 2, 3), new Vector3Dd(4, 5, 6));
        buffer.add3DLine(7, 8, 9, 10, 11, 12);

        // Assert
        assertThat(buffer.getNumLines()).isEqualTo(2);
        assertThat(buffer.get3DLine(0))
            .containsExactly(new Vector3Dd(1, 2, 3), new Vector3Dd(4, 5, 6));
        assertThat(buffer.get3DLine(1))
            .containsExactly(new Vector3Dd(7, 8, 9), new Vector3Dd(10, 11, 12));
    }

    @Test
    void given_usedBuffer_when_init_then_itIsEmptyAndReusable()
    {
        // 1. Arrange
        final Calligraphic3DBuffer buffer = new Calligraphic3DBuffer();
        buffer.add3DLine(new Vector3Dd(1, 2, 3), new Vector3Dd(4, 5, 6));

        // Action
        buffer.init();
        final int linesAfterInit = buffer.getNumLines();
        buffer.add3DLine(7, 8, 9, 10, 11, 12);

        // Assert
        assertThat(linesAfterInit).isZero();
        assertThat(buffer.getNumLines()).isEqualTo(1);
        assertThat(buffer.get3DLine(0)[0]).isEqualTo(new Vector3Dd(7, 8, 9));
    }
}
