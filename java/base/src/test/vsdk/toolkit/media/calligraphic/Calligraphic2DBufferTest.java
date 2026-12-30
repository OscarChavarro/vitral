package vsdk.toolkit.media.calligraphic;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

class Calligraphic2DBufferTest
{
    @Test
    void given_lines_when_added_then_theyAreReadInOrderWithoutDepth()
    {
        // 1. Arrange
        final Calligraphic2DBuffer buffer = new Calligraphic2DBuffer();

        // Action
        buffer.add2DLine(new Vector3Dd(1, 2, 3), new Vector3Dd(4, 5, 6));
        buffer.add2DLine(7, 8, 10, 11);

        // Assert
        assertThat(buffer.getNumLines()).isEqualTo(2);
        assertThat(buffer.get2DLine(0))
            .containsExactly(new Vector3Dd(1, 2, 0), new Vector3Dd(4, 5, 0));
        assertThat(buffer.get2DLine(1))
            .containsExactly(new Vector3Dd(7, 8, 0), new Vector3Dd(10, 11, 0));
    }

    @Test
    void given_usedBuffer_when_init_then_itIsEmptyAndReusable()
    {
        // 1. Arrange
        final Calligraphic2DBuffer buffer = new Calligraphic2DBuffer();
        buffer.add2DLine(new Vector3Dd(1, 2, 3), new Vector3Dd(4, 5, 6));

        // Action
        buffer.init();
        final int linesAfterInit = buffer.getNumLines();
        buffer.add2DLine(7, 8, 10, 11);

        // Assert
        assertThat(linesAfterInit).isZero();
        assertThat(buffer.getNumLines()).isEqualTo(1);
        assertThat(buffer.get2DLine(0)[0]).isEqualTo(new Vector3Dd(7, 8, 0));
    }
}
