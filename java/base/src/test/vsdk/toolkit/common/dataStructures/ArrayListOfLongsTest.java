package vsdk.toolkit.common.dataStructures;

import java.util.Arrays;
import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

class ArrayListOfLongsTest
{
    private static long[] contents(ArrayListOfLongs list)
    {
        final long[] values = new long[list.size()];
        for ( int i = 0; i < values.length; i++ ) {
            values[i] = list.get(i);
        }
        return values;
    }

    @Test
    void given_moreElementsThanTheInitialSize_when_added_then_allAreKeptInOrder()
    {
        // 1. Arrange
        final ArrayListOfLongs list = new ArrayListOfLongs(2);
        final long[] expected = new long[7];

        // Action
        for ( int i = 0; i < expected.length; i++ ) {
            expected[i] = (long)(10 - 3 * i);
            list.add(expected[i]);
        }

        // Assert
        assertThat(contents(list)).containsExactly(expected);
    }

    @Test
    void given_list_when_elementIsReplaced_then_onlyThatPositionChanges()
    {
        // 1. Arrange
        final ArrayListOfLongs list = new ArrayListOfLongs(4);
        list.add((long)1);
        list.add((long)2);
        list.add((long)3);

        // Action
        list.set(1, (long)-9);

        // Assert
        assertThat(contents(list)).containsExactly(new long[] {1, -9, 3});
    }

    @Test
    void given_listWithElements_when_cleaned_then_itIsEmptyAndReusable()
    {
        // 1. Arrange
        final ArrayListOfLongs list = new ArrayListOfLongs(2);
        list.add((long)1);
        list.add((long)2);

        // Action
        list.clean();
        final int sizeAfterClean = list.size();
        list.add((long)5);

        // Assert
        assertThat(sizeAfterClean).isZero();
        assertThat(contents(list)).containsExactly(new long[] {5});
    }

    @ParameterizedTest
    @ValueSource(ints = {1, 2, 3, 50, 400})
    void given_unorderedElements_when_sorted_then_orderMatchesTheJdkSort(int size)
    {
        // 1. Arrange
        // Few different values, so that there are repetitions
        final Random random = new Random(20261204L + size);
        final ArrayListOfLongs list = new ArrayListOfLongs(3);
        final long[] expected = new long[size];
        for ( int i = 0; i < size; i++ ) {
            expected[i] = (long)(random.nextInt(101) - 50);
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
        final long[] increasing = {1, 2, 3, 4, 5};
        final long[] decreasing = {5, 4, 3, 2, 1};

        // Action
        ArrayListOfLongs.quicksort(increasing, 0, 4);
        ArrayListOfLongs.quicksort(decreasing, 0, 4);

        // Assert
        assertThat(increasing).containsExactly(new long[] {1, 2, 3, 4, 5});
        assertThat(decreasing).containsExactly(new long[] {1, 2, 3, 4, 5});
    }

    @Test
    void given_partOfAnArray_when_quicksort_then_theRestIsNotTouched()
    {
        // 1. Arrange
        final long[] values = {9, 4, 3, 2, 0};

        // Action
        ArrayListOfLongs.quicksort(values, 1, 3);

        // Assert
        assertThat(values).containsExactly(new long[] {9, 2, 3, 4, 0});
    }

    @Test
    void given_lessThanTwoElements_when_sorted_then_nothingChanges()
    {
        // 1. Arrange
        final ArrayListOfLongs empty = new ArrayListOfLongs(4);
        final ArrayListOfLongs single = new ArrayListOfLongs(4);
        single.add((long)7);

        // Action
        empty.sort();
        single.sort();

        // Assert
        assertThat(contents(empty)).isEmpty();
        assertThat(contents(single)).containsExactly(new long[] {7});
    }
}
