package vsdk.toolkit.common.memoryManagement;

import java.nio.ByteBuffer;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class HeapArrayAllocatorTest
{
    @Test
    void given_length_when_allocated_then_arraysHaveItAndAreFilledWithZeros()
    {
        // 1. Arrange
        final ArrayAllocator allocator = HeapArrayAllocator.getInstance();

        // Action
        final double[] doubles = allocator.allocateFloat64(3);
        final float[] floats = allocator.allocateFloat32(3);
        final int[] integers = allocator.allocateInt32(3);
        final byte[] bytes = allocator.allocateUint8(3);
        final int[] unsignedIntegers = allocator.allocateUint32(3);
        final ByteBuffer buffer = allocator.allocateUint8Buffer(3);

        // Assert
        assertThat(doubles).containsExactly(0.0, 0.0, 0.0);
        assertThat(floats).containsExactly(0.0f, 0.0f, 0.0f);
        assertThat(integers).containsExactly(0, 0, 0);
        assertThat(bytes).containsExactly(0, 0, 0);
        assertThat(unsignedIntegers).containsExactly(0, 0, 0);
        assertThat(buffer.isDirect()).isTrue();
        assertThat(buffer.capacity()).isEqualTo(3);
        assertThat(buffer.get(0) | buffer.get(1) | buffer.get(2)).isZero();
    }

    @Test
    void given_sameRequest_when_repeated_then_eachCallReturnsItsOwnArray()
    {
        // 1. Arrange
        final ArrayAllocator allocator = HeapArrayAllocator.getInstance();
        final double[] first = allocator.allocateFloat64(2);

        // Action
        final double[] second = allocator.allocateFloat64(2);
        second[0] = 1.0;

        // Assert
        assertThat(first).containsExactly(0.0, 0.0);
    }
}
