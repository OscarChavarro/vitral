package vsdk.toolkit.common.dataStructures;

import java.util.Arrays;
import java.util.Random;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

class ArrayListOfDoublesTest
{
    private static double[] contents(ArrayListOfDoubles list)
    {
        final double[] values = new double[list.size()];
        for ( int i = 0; i < values.length; i++ ) {
            values[i] = list.get(i);
        }
        return values;
    }

    @Test
    void given_moreElementsThanTheInitialSize_when_added_then_allAreKeptInOrder()
    {
        // 1. Arrange
        final ArrayListOfDoubles list = new ArrayListOfDoubles(2);
        final double[] expected = new double[7];

        // Action
        for ( int i = 0; i < expected.length; i++ ) {
            expected[i] = (double)(10 - 3 * i);
            list.add(expected[i]);
        }

        // Assert
        assertThat(contents(list)).containsExactly(expected);
    }

    @Test
    void given_list_when_elementIsReplaced_then_onlyThatPositionChanges()
    {
        // 1. Arrange
        final ArrayListOfDoubles list = new ArrayListOfDoubles(4);
        list.add((double)1);
        list.add((double)2);
        list.add((double)3);

        // Action
        list.set(1, (double)-9);

        // Assert
        assertThat(contents(list)).containsExactly(new double[] {1, -9, 3});
    }

    @Test
    void given_listWithElements_when_cleaned_then_itIsEmptyAndReusable()
    {
        // 1. Arrange
        final ArrayListOfDoubles list = new ArrayListOfDoubles(2);
        list.add((double)1);
        list.add((double)2);

        // Action
        list.clean();
        final int sizeAfterClean = list.size();
        list.add((double)5);

        // Assert
        assertThat(sizeAfterClean).isZero();
        assertThat(contents(list)).containsExactly(new double[] {5});
    }

    @ParameterizedTest
    @ValueSource(ints = {0, 1, 2, 3, 50, 400})
    void given_unorderedElements_when_sorted_then_orderMatchesTheJdkSort(int size)
    {
        // 1. Arrange
        // Few different values, so that there are repetitions
        final Random random = new Random(20261204L + size);
        final ArrayListOfDoubles list = new ArrayListOfDoubles(3);
        final double[] expected = new double[size];
        for ( int i = 0; i < size; i++ ) {
            expected[i] = (double)(random.nextInt(101) - 50);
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
        final double[] increasing = {1, 2, 3, 4, 5};
        final double[] decreasing = {5, 4, 3, 2, 1};

        // Action
        ArrayListOfDoubles.quicksort(increasing, 0, 4);
        ArrayListOfDoubles.quicksort(decreasing, 0, 4);

        // Assert
        assertThat(increasing).containsExactly(new double[] {1, 2, 3, 4, 5});
        assertThat(decreasing).containsExactly(new double[] {1, 2, 3, 4, 5});
    }

    @Test
    void given_partOfAnArray_when_quicksort_then_theRestIsNotTouched()
    {
        // 1. Arrange
        final double[] values = {9, 4, 3, 2, 0};

        // Action
        ArrayListOfDoubles.quicksort(values, 1, 3);

        // Assert
        assertThat(values).containsExactly(new double[] {9, 2, 3, 4, 0});
    }
}
