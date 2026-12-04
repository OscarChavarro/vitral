package vsdk.toolkit.common.dataStructures;

import java.util.Arrays;
import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

class ArrayListOfIntsTest
{
    private static int[] contents(ArrayListOfInts list)
    {
        final int[] values = new int[list.size()];
        for ( int i = 0; i < values.length; i++ ) {
            values[i] = list.get(i);
        }
        return values;
    }

    @Test
    void given_moreElementsThanTheInitialSize_when_added_then_allAreKeptInOrder()
    {
        // 1. Arrange
        final ArrayListOfInts list = new ArrayListOfInts(2);
        final int[] expected = new int[7];

        // Action
        for ( int i = 0; i < expected.length; i++ ) {
            expected[i] = (int)(10 - 3 * i);
            list.add(expected[i]);
        }

        // Assert
        assertThat(contents(list)).containsExactly(expected);
    }

    @Test
    void given_list_when_elementIsReplaced_then_onlyThatPositionChanges()
    {
        // 1. Arrange
        final ArrayListOfInts list = new ArrayListOfInts(4);
        list.add((int)1);
        list.add((int)2);
        list.add((int)3);

        // Action
        list.set(1, (int)-9);

        // Assert
        assertThat(contents(list)).containsExactly(new int[] {1, -9, 3});
    }

    @Test
    void given_listWithElements_when_cleaned_then_itIsEmptyAndReusable()
    {
        // 1. Arrange
        final ArrayListOfInts list = new ArrayListOfInts(2);
        list.add((int)1);
        list.add((int)2);

        // Action
        list.clean();
        final int sizeAfterClean = list.size();
        list.add((int)5);

        // Assert
        assertThat(sizeAfterClean).isZero();
        assertThat(contents(list)).containsExactly(new int[] {5});
    }

    @ParameterizedTest
    @ValueSource(ints = {1, 2, 3, 50, 400})
    void given_unorderedElements_when_sorted_then_orderMatchesTheJdkSort(int size)
    {
        // 1. Arrange
        // Few different values, so that there are repetitions
        final Random random = new Random(20261204L + size);
        final ArrayListOfInts list = new ArrayListOfInts(3);
        final int[] expected = new int[size];
        for ( int i = 0; i < size; i++ ) {
            expected[i] = (int)(random.nextInt(101) - 50);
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
        final int[] increasing = {1, 2, 3, 4, 5};
        final int[] decreasing = {5, 4, 3, 2, 1};

        // Action
        ArrayListOfInts.quicksort(increasing, 0, 4);
        ArrayListOfInts.quicksort(decreasing, 0, 4);

        // Assert
        assertThat(increasing).containsExactly(new int[] {1, 2, 3, 4, 5});
        assertThat(decreasing).containsExactly(new int[] {1, 2, 3, 4, 5});
    }

    @Test
    void given_partOfAnArray_when_quicksort_then_theRestIsNotTouched()
    {
        // 1. Arrange
        final int[] values = {9, 4, 3, 2, 0};

        // Action
        ArrayListOfInts.quicksort(values, 1, 3);

        // Assert
        assertThat(values).containsExactly(new int[] {9, 2, 3, 4, 0});
    }

    @Test
    void given_lessThanTwoElements_when_sorted_then_nothingChanges()
    {
        // 1. Arrange
        final ArrayListOfInts empty = new ArrayListOfInts(4);
        final ArrayListOfInts single = new ArrayListOfInts(4);
        single.add((int)7);

        // Action
        empty.sort();
        single.sort();

        // Assert
        assertThat(contents(empty)).isEmpty();
        assertThat(contents(single)).containsExactly(new int[] {7});
    }
}
