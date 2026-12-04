package vsdk.toolkit.common.dataStructures;

import java.util.Arrays;
import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

class ArrayListOfBytesTest
{
    private static byte[] contents(ArrayListOfBytes list)
    {
        final byte[] values = new byte[list.size()];
        for ( int i = 0; i < values.length; i++ ) {
            values[i] = list.get(i);
        }
        return values;
    }

    @Test
    void given_moreElementsThanTheInitialSize_when_added_then_allAreKeptInOrder()
    {
        // 1. Arrange
        final ArrayListOfBytes list = new ArrayListOfBytes(2);
        final byte[] expected = new byte[7];

        // Action
        for ( int i = 0; i < expected.length; i++ ) {
            expected[i] = (byte)(10 - 3 * i);
            list.add(expected[i]);
        }

        // Assert
        assertThat(contents(list)).containsExactly(expected);
    }

    @Test
    void given_list_when_elementIsReplaced_then_onlyThatPositionChanges()
    {
        // 1. Arrange
        final ArrayListOfBytes list = new ArrayListOfBytes(4);
        list.add((byte)1);
        list.add((byte)2);
        list.add((byte)3);

        // Action
        list.set(1, (byte)-9);

        // Assert
        assertThat(contents(list)).containsExactly(new byte[] {1, -9, 3});
    }

    @Test
    void given_listWithElements_when_cleaned_then_itIsEmptyAndReusable()
    {
        // 1. Arrange
        final ArrayListOfBytes list = new ArrayListOfBytes(2);
        list.add((byte)1);
        list.add((byte)2);

        // Action
        list.clean();
        final int sizeAfterClean = list.size();
        list.add((byte)5);

        // Assert
        assertThat(sizeAfterClean).isZero();
        assertThat(contents(list)).containsExactly(new byte[] {5});
    }

    @ParameterizedTest
    @ValueSource(ints = {1, 2, 3, 50, 400})
    void given_unorderedElements_when_sorted_then_orderMatchesTheJdkSort(int size)
    {
        // 1. Arrange
        // Few different values, so that there are repetitions
        final Random random = new Random(20261204L + size);
        final ArrayListOfBytes list = new ArrayListOfBytes(3);
        final byte[] expected = new byte[size];
        for ( int i = 0; i < size; i++ ) {
            expected[i] = (byte)(random.nextInt(101) - 50);
            list.add(expected[i]);
        }
        Arrays.sort(expected);

        // Action
        list.sort();

        // Assert
        assertThat(contents(list)).containsExactly(expected);
    }

    @Test
    void given_orderedElements_when_sortedInAnyDirection_then_orderIsIncreasing()
    {
        // 1. Arrange
        final byte[] increasing = {1, 2, 3, 4, 5};
        final byte[] decreasing = {5, 4, 3, 2, 1};

        // Action
        ArrayListOfBytes.quicksort(increasing, 0, 4);
        ArrayListOfBytes.quicksort(decreasing, 0, 4);

        // Assert
        assertThat(increasing).containsExactly(new byte[] {1, 2, 3, 4, 5});
        assertThat(decreasing).containsExactly(new byte[] {1, 2, 3, 4, 5});
    }

    @Test
    void given_partOfAnArray_when_quicksort_then_theRestIsNotTouched()
    {
        // 1. Arrange
        final byte[] values = {9, 4, 3, 2, 0};

        // Action
        ArrayListOfBytes.quicksort(values, 1, 3);

        // Assert
        assertThat(values).containsExactly(new byte[] {9, 2, 3, 4, 0});
    }

    @Test
    void given_list_when_getRawArray_then_itStartsWithTheElements()
    {
        // 1. Arrange
        final ArrayListOfBytes list = new ArrayListOfBytes(2);
        for ( int i = 1; i <= 3; i++ ) {
            list.add((byte)i);
        }

        // Action
        final byte[] array = list.getRawArray();

        // Assert
        assertThat(array).startsWith(1, 2, 3);
    }

    @Test
    void given_lessThanTwoElements_when_sorted_then_nothingChanges()
    {
        // 1. Arrange
        final ArrayListOfBytes empty = new ArrayListOfBytes(4);
        final ArrayListOfBytes single = new ArrayListOfBytes(4);
        single.add((byte)7);

        // Action
        empty.sort();
        single.sort();

        // Assert
        assertThat(contents(empty)).isEmpty();
        assertThat(contents(single)).containsExactly(new byte[] {7});
    }
}
