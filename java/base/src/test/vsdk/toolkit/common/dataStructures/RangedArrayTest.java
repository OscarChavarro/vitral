package vsdk.toolkit.common.dataStructures;

import java.util.Arrays;
import java.util.IntSummaryStatistics;
import java.util.Random;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class RangedArrayTest
{
    @Test
    void DefaultConstructor()
    {
        RangedArrayOfInts array = new RangedArrayOfInts();

        assertThat(array.getLength()).isEqualTo(0);
        assertThat(array.isEmpty()).isTrue();
        assertThat(array.getLower()).isEqualTo(1);
        assertThat(array.getUpper()).isEqualTo(0);
    }

    @Test
    void EmptyRanges()
    {
        RangedArrayOfInts array = new RangedArrayOfInts();

        int count = 0;
        for (int index = array.getLower(); index <= array.getUpper(); index++) {
            count++;
        }
        assertThat(count).isEqualTo(0);
    }

    @Test
    void ConstructorWithBounds()
    {
        // Test constructor with explicit bounds
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);
        assertThat(array.size()).isEqualTo(5);
        assertThat(array.getLower()).isEqualTo(1);
        assertThat(array.getUpper()).isEqualTo(5);
    }

    @Test
    void ConstructorWithSizeTUpperUsesBounds()
    {
        int upper = 3;
        RangedArrayOfInts array = new RangedArrayOfInts(1, upper);

        assertThat(array.isDeletable()).isTrue();
        assertThat(array.size()).isEqualTo(3);
        assertThat(array.getLower()).isEqualTo(1);
        assertThat(array.getUpper()).isEqualTo(3);

        array.setValue(1, 10);
        array.setValue(2, 20);
        array.setValue(3, 30);

        assertThat(array.getValue(1)).isEqualTo(10);
        assertThat(array.getValue(2)).isEqualTo(20);
        assertThat(array.getValue(3)).isEqualTo(30);
    }

    @Test
    void ReferenceSizeConstructorRequiresExplicitBufferPolicy()
    {
        int[] buffer = {1, 2, 3};

        RangedArrayOfInts view = new RangedArrayOfInts(buffer, 3);
        assertThat(view.isDeletable()).isFalse();
        assertThat(view.getLower()).isEqualTo(0);
        assertThat(view.getUpper()).isEqualTo(2);
        assertThat(view.getData()).isSameAs(buffer);
        view.setAt(1, 20);
        assertThat(buffer[1]).isEqualTo(20);

        RangedArrayOfInts owned = new RangedArrayOfInts(view);
        assertThat(owned.isDeletable()).isTrue();
        assertThat(owned.getLower()).isEqualTo(0);
        assertThat(owned.getUpper()).isEqualTo(2);
        assertThat(owned.getData()).isNotSameAs(buffer);
    }

    @Test
    void ConstructorWithNegativeBounds()
    {
        // Test constructor with negative bounds
        RangedArrayOfInts array = new RangedArrayOfInts(-3, 2);
        assertThat(array.size()).isEqualTo(6);
        assertThat(array.getLower()).isEqualTo(-3);
        assertThat(array.getUpper()).isEqualTo(2);
    }

    @Test
    void AssignmentValue()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);

        // Initialize array
        for (int i = array.getLower(); i <= array.getUpper(); i++) {
            array.setValue(i, i * 10);
        }

        // Verify values
        for (int i = array.getLower(); i <= array.getUpper(); i++) {
            assertThat(i * 10).isEqualTo(array.getValue(i));
        }
    }

    @Test
    void CopyConstructor()
    {
        RangedArrayOfInts array1 = new RangedArrayOfInts(1, 5);

        // Initialize array
        for (int i = array1.getLower(); i <= array1.getUpper(); i++) {
            array1.setValue(i, i * 10);
        }

        // Copy construct
        RangedArrayOfInts array2 = new RangedArrayOfInts(array1);

        // Verify copy
        assertThat(array1.getLength()).isEqualTo(array2.getLength());
        assertThat(array1.getLower()).isEqualTo(array2.getLower());
        assertThat(array1.getUpper()).isEqualTo(array2.getUpper());

        for (int i = array1.getLower(); i <= array1.getUpper(); i++) {
            assertThat(array1.getValue(i)).isEqualTo(array2.getValue(i));
        }

        // Modify original to ensure deep copy
        array1.setValue(3, 999);
        assertThat(array1.getValue(3)).isNotEqualTo(array2.getValue(3));
    }

    @Test
    void ValueAccess()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);

        // Set values
        for (int i = 1; i <= 5; i++) {
            array.setValue(i, i * 10);
        }

        // Check values
        for (int i = 1; i <= 5; i++) {
            assertThat(i * 10).isEqualTo(array.getValue(i));
            assertThat(i * 10).isEqualTo(array.getValue(i));
        }
    }

    @Test
    void ChangeValueAccess()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);

        // Set values using changeValue
        for (int i = 1; i <= 5; i++) {
            array.setValue(i, i * 10);
        }

        // Check values
        for (int i = 1; i <= 5; i++) {
            assertThat(i * 10).isEqualTo(array.getValue(i));
        }

        // Modify values through references
        for (int i = 1; i <= 5; i++) {
            array.setValue(i, array.getValue(i) + 5);
        }

        // Check modified values
        for (int i = 1; i <= 5; i++) {
            assertThat(i * 10 + 5).isEqualTo(array.getValue(i));
        }
    }

    @Test
    void AssignmentOperator()
    {
        RangedArrayOfInts array1 = new RangedArrayOfInts(1, 5);

        // Initialize array
        for (int i = array1.getLower(); i <= array1.getUpper(); i++) {
            array1.setValue(i, i * 10);
        }

        // Test assignment
        RangedArrayOfInts array2 = new RangedArrayOfInts(11, 15);
        array2.assign(array1);

        // Verify assignment result
        assertThat(array1.getLength()).isEqualTo(array2.getLength());
        assertThat(array1.getLower()).isEqualTo(array2.getLower());
        assertThat(array1.getUpper()).isEqualTo(array2.getUpper());

        for (int i = array1.getLower(); i <= array1.getUpper(); i++) {
            assertThat(array1.getValue(i)).isEqualTo(array2.getValue(i));
        }
    }

    @Test
    void AssignmentOperatorDifferentSize()
    {
        RangedArrayOfInts array1 = new RangedArrayOfInts(5, 8);
        for (int index = array1.getLower(); index <= array1.getUpper(); index++) {
            array1.setValue(index, index * 10);
        }

        RangedArrayOfInts array2 = new RangedArrayOfInts(1, 2);
        array2.assign(array1);

        assertThat(array2.getLength()).isEqualTo(4);
        assertThat(array2.getLower()).isEqualTo(5);
        assertThat(array2.getUpper()).isEqualTo(8);
        for (int index = array1.getLower(); index <= array1.getUpper(); index++) {
            assertThat(array1.getValue(index)).isEqualTo(array2.getValue(index));
        }
    }

    @Test
    void AssignmentOperatorReusesSameSizeOwnedStorage()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 6);
        int[] initialData = array.getData();

        RangedArrayOfInts source = new RangedArrayOfInts(20, 25);
        for (int index = source.getLower(); index <= source.getUpper(); index++) {
            source.setValue(index, index * 10);
        }

        array.assign(source);

        assertThat(array.getData()).isSameAs(initialData);
        assertThat(array.getLower()).isEqualTo(20);
        assertThat(array.getUpper()).isEqualTo(25);
        for (int index = source.getLower(); index <= source.getUpper(); index++) {
            assertThat(source.getValue(index)).isEqualTo(array.getValue(index));
        }
    }

    @Test
    void AssignmentOperatorReusesSameSizeExternalBuffer()
    {
        int[] buffer = {0, 0, 0};

        RangedArrayOfInts array = new RangedArrayOfInts(buffer, 3);
        RangedArrayOfInts source = new RangedArrayOfInts(7, 9);
        for (int index = source.getLower(); index <= source.getUpper(); index++) {
            source.setValue(index, index * 10);
        }

        array.assign(source);

        assertThat(array.isDeletable()).isFalse();
        assertThat(array.getLower()).isEqualTo(7);
        assertThat(array.getUpper()).isEqualTo(9);
        assertThat(buffer[0]).isEqualTo(70);
        assertThat(buffer[1]).isEqualTo(80);
        assertThat(buffer[2]).isEqualTo(90);
    }

    @Test
    void AssignmentOperatorDetachesDifferentSizeExternalBuffer()
    {
        int[] buffer = {1, 2, 3};

        RangedArrayOfInts array = new RangedArrayOfInts(buffer, 3);
        RangedArrayOfInts source = new RangedArrayOfInts(7, 10);
        for (int index = source.getLower(); index <= source.getUpper(); index++) {
            source.setValue(index, index * 10);
        }

        array.assign(source);

        assertThat(array.isDeletable()).isTrue();
        assertThat(array.getData()).isNotSameAs(buffer);
        assertThat(array.getLower()).isEqualTo(7);
        assertThat(array.getUpper()).isEqualTo(10);
        assertThat(buffer[0]).isEqualTo(1);
        assertThat(buffer[1]).isEqualTo(2);
        assertThat(buffer[2]).isEqualTo(3);
        for (int index = source.getLower(); index <= source.getUpper(); index++) {
            assertThat(source.getValue(index)).isEqualTo(array.getValue(index));
        }
    }

    @Test
    void AssignmentOperatorEmptySource()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);
        RangedArrayOfInts empty = new RangedArrayOfInts();

        array.assign(empty);

        assertThat(array.getLength()).isEqualTo(0);
        assertThat(array.getLower()).isEqualTo(1);
        assertThat(array.isEmpty()).isTrue();
    }

    @Test
    void CopyValuesPreservesBounds()
    {
        RangedArrayOfInts source = new RangedArrayOfInts(1, 5);
        for (int index = source.getLower(); index <= source.getUpper(); index++) {
            source.setValue(index, index * 10);
        }

        RangedArrayOfInts array = new RangedArrayOfInts(11, 15);
        array.copyValues(source);

        assertThat(array.getLower()).isEqualTo(11);
        assertThat(array.getUpper()).isEqualTo(15);
        for (int index = 0; index < array.getLength(); index++) {
            assertThat(source.getValue(source.getLower() + index)).isEqualTo(array.getValue(array.getLower() + index));
        }
    }

    @Test
    void CopyValuesDifferentSize()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);
        RangedArrayOfInts source = new RangedArrayOfInts(1, 4);
        if (RangedArrayOfInts.CHECKED) {
            assertThatThrownBy(() -> array.copyValues(source)).isInstanceOf(IllegalArgumentException.class);
        }
    }

    @Test
    void Move()
    {
        RangedArrayOfInts array1 = new RangedArrayOfInts(1, 5);

        // Initialize array
        for (int i = array1.getLower(); i <= array1.getUpper(); i++) {
            array1.setValue(i, i * 10);
        }

        // Test Move method
        RangedArrayOfInts array2 = new RangedArrayOfInts(11, 15);
        array2.move(array1);

        // Verify move result
        assertThat(array2.getLength()).isEqualTo(5);
        assertThat(array2.getLower()).isEqualTo(1);
        assertThat(array2.getUpper()).isEqualTo(5);

        // Original array is not keep referencing the same data
        assertThat(array1.getLength()).isEqualTo(0);
        assertThat(array1.getLower()).isEqualTo(1);
    }

    @Test
    void Init()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);

        // Test Init method
        array.init(42);

        // Verify all values initialized
        for (int i = array.getLower(); i <= array.getUpper(); i++) {
            assertThat(array.getValue(i)).isEqualTo(42);
        }
    }

    @Test
    void SetValue()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);

        // Test setValue method
        array.setValue(3, 123);

        // Verify value set
        assertThat(array.getValue(3)).isEqualTo(123);
    }

    @Test
    void FirstLast()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(5, 10);

        array.setValue(5, 55);
        array.setValue(10, 1010);

        // Test First and Last methods
        assertThat(array.getFirst()).isEqualTo(55);
        assertThat(array.getLast()).isEqualTo(1010);

        // Change First and Last
        array.setFirst(555);
        array.setLast(10101);

        assertThat(array.getFirst()).isEqualTo(555);
        assertThat(array.getLast()).isEqualTo(10101);
    }

    @Test
    void STLIteration()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);
        for (int i = array.getLower(); i <= array.getUpper(); i++) {
            array.setValue(i, i * 10);
        }

        int firstPosition = array.getPosition(array.getLower());
        int index = 1;
        for (int value : Arrays.copyOfRange(array.getData(), firstPosition, firstPosition + array.size())) {
            assertThat(value).isEqualTo(index * 10);
            index++;
        }
        assertThat(index).isEqualTo(6);
    }

    @Test
    void Resize()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);
        for (int i = array.getLower(); i <= array.getUpper(); i++) {
            array.setValue(i, i * 10);
        }

        // Test Resize method - increasing size
        array.resize(1, 10, true);

        // Check new size
        assertThat(array.getLength()).isEqualTo(10);
        assertThat(array.getLower()).isEqualTo(1);
        assertThat(array.getUpper()).isEqualTo(10);

        // Verify original data preserved
        for (int i = 1; i <= 5; i++) {
            assertThat(i * 10).isEqualTo(array.getValue(i));
        }

        // Test Resize method - decreasing size
        RangedArrayOfInts array2 = new RangedArrayOfInts(1, 10);
        for (int i = array2.getLower(); i <= array2.getUpper(); i++) {
            array2.setValue(i, i * 10);
        }

        array2.resize(1, 5, true);

        // Check new size
        assertThat(array2.getLength()).isEqualTo(5);
        assertThat(array2.getLower()).isEqualTo(1);
        assertThat(array2.getUpper()).isEqualTo(5);

        // Verify original data preserved
        for (int i = 1; i <= 5; i++) {
            assertThat(i * 10).isEqualTo(array2.getValue(i));
        }
    }

    @Test
    void ChangeValue()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);
        array.init(42);

        // Test changeValue method
        array.setValue(3, 123);

        // Verify value changed
        assertThat(array.getValue(3)).isEqualTo(123);

        // Verify other values unchanged
        assertThat(array.getValue(1)).isEqualTo(42);
        assertThat(array.getValue(2)).isEqualTo(42);
        assertThat(array.getValue(4)).isEqualTo(42);
        assertThat(array.getValue(5)).isEqualTo(42);
    }

    @Test
    void IteratorAccess()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(1, 5);
        for (int i = array.getLower(); i <= array.getUpper(); i++) {
            array.setValue(i, i * 10);
        }

        int firstPosition = array.getPosition(array.getLower());
        int index = 1;
        for (int value : Arrays.copyOfRange(array.getData(), firstPosition, firstPosition + array.size())) {
            assertThat(value).isEqualTo(index * 10);
            index++;
        }
        assertThat(index).isEqualTo(6);
    }

    @Test
    void STLAlgorithmCompatibility_MinMax()
    {
        int size = 100;
        RangedArrayOfInts array = new RangedArrayOfInts(1, size);
        int[] vector = new int[size];
        Random generator = new Random(1); // Fixed seed for reproducible tests
        for (int index = 1; index <= size; index++) {
            int value = generator.nextInt(Integer.MAX_VALUE);
            array.setValue(index, value);
            vector[index - 1] = value;
        }

        int firstPosition = array.getPosition(1);
        IntSummaryStatistics values = Arrays.stream(array.getData(), firstPosition, firstPosition + size)
            .summaryStatistics();
        IntSummaryStatistics expected = Arrays.stream(vector).summaryStatistics();

        assertThat(values.getMin()).isEqualTo(expected.getMin());
        assertThat(values.getMax()).isEqualTo(expected.getMax());
    }

    @Test
    void STLAlgorithmCompatibility_Replace()
    {
        int size = 100;
        RangedArrayOfInts array = new RangedArrayOfInts(1, size);
        int[] vector = new int[size];
        Random generator = new Random(1); // Fixed seed for reproducible tests
        for (int index = 1; index <= size; index++) {
            int value = generator.nextInt(Integer.MAX_VALUE);
            array.setValue(index, value);
            vector[index - 1] = value;
        }

        int firstPosition = array.getPosition(1);
        int targetValue = vector[size - 1];
        int newValue = -1;
        for (int offset = 0; offset < size; offset++) {
            if (array.getData()[firstPosition + offset] == targetValue) {
                array.getData()[firstPosition + offset] = newValue;
            }
            if (vector[offset] == targetValue) {
                vector[offset] = newValue;
            }
        }

        for (int index = 1; index <= size; index++) {
            assertThat(array.getValue(index)).isEqualTo(vector[index - 1]);
        }
    }

    @Test
    void STLAlgorithmCompatibility_Sort()
    {
        int size = 100;
        RangedArrayOfInts array = new RangedArrayOfInts(1, size);
        int[] vector = new int[size];
        Random generator = new Random(1); // Fixed seed for reproducible tests
        for (int index = 1; index <= size; index++) {
            int value = generator.nextInt(Integer.MAX_VALUE);
            array.setValue(index, value);
            vector[index - 1] = value;
        }

        int firstPosition = array.getPosition(1);
        Arrays.sort(array.getData(), firstPosition, firstPosition + size);
        Arrays.sort(vector);

        for (int index = 1; index <= size; index++) {
            assertThat(array.getValue(index)).isEqualTo(vector[index - 1]);
        }
    }

    // ============================================================================
    // Zero-based construction
    // ============================================================================

    @Test
    void SizeConstructor_AllocatesCorrectly()
    {
        int size = 10;
        RangedArrayOfInts array = new RangedArrayOfInts(size);

        assertThat(size).isEqualTo(array.size());
        assertThat(array.getLower()).isEqualTo(0);
        assertThat(size - 1).isEqualTo(array.getUpper());
        assertThat(array.isEmpty()).isFalse();
        assertThat(array.isDeletable()).isTrue();
    }

    @Test
    void SizeConstructor_ZeroSize()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(0);

        assertThat(array.size()).isEqualTo(0);
        assertThat(array.isEmpty()).isTrue();
    }

    @Test
    void SizeConstructor_AtAccess()
    {
        int size = 5;
        RangedArrayOfInts array = new RangedArrayOfInts(size);

        for (int i = 0; i < size; i++) {
            array.setAt(i, i * 10);
        }

        for (int i = 0; i < size; i++) {
            assertThat(i * 10).isEqualTo(array.at(i));
        }
    }

    @Test
    void SizeConstructor_IteratorAccess()
    {
        int size = 6;
        RangedArrayOfInts array = new RangedArrayOfInts(size);

        int fill = 0;
        for (int index = 0; index < array.size(); index++) {
            array.setAt(index, fill++);
        }

        int check = 0;
        for (int index = 0; index < array.size(); index++) {
            assertThat(array.at(index)).isEqualTo(check++);
        }
        assertThat(check).isEqualTo(size);
    }

    @Test
    void SizeConstructor_LegacyValueOperator()
    {
        // When the lower bound is 0, getValue(i) also works 0-based
        int size = 4;
        RangedArrayOfInts array = new RangedArrayOfInts(size);
        for (int i = 0; i < size; i++) {
            array.setValue(i, i + 100);
        }
        for (int i = 0; i < size; i++) {
            assertThat(i + 100).isEqualTo(array.getValue(i));
        }
    }

    @Test
    void SizeConstructor_BufferReuse_NotOwner()
    {
        int[] buf = {10, 20, 30, 40, 50, 60, 70, 80};
        RangedArrayOfInts array = new RangedArrayOfInts(buf, 8);

        assertThat(array.isDeletable()).isFalse();
        assertThat(array.size()).isEqualTo(8);
        assertThat(array.getLower()).isEqualTo(0);
        assertThat(array.getUpper()).isEqualTo(7);
    }

    @Test
    void SizeConstructor_BufferReuse_DataPreserved()
    {
        int[] buf = {1, 2, 3, 4, 5};
        RangedArrayOfInts array = new RangedArrayOfInts(buf, 5);

        for (int i = 0; i < 5; i++) {
            assertThat(i + 1).isEqualTo(array.at(i));
        }
    }

    @Test
    void SizeConstructor_BufferReuse_WritesGoToBuffer()
    {
        int[] buf = {0, 0, 0, 0};
        {
            RangedArrayOfInts array = new RangedArrayOfInts(buf, 4);
            for (int i = 0; i < 4; i++) {
                array.setAt(i, i + 7);
            }
        }
        // After array goes out of scope, buffer should still hold written values
        for (int i = 0; i < 4; i++) {
            assertThat(i + 7).isEqualTo(buf[i]);
        }
    }

    @Test
    void SizeConstructor_StdVectorBufferReuse()
    {
        int[] vector = {1, 2, 3, 4};
        RangedArrayOfInts array = new RangedArrayOfInts(vector, vector.length);

        assertThat(array.isDeletable()).isFalse();
        assertThat(array.size()).isEqualTo(vector.length);
        array.setAt(2, 30);
        assertThat(vector[2]).isEqualTo(30);
    }

    @Test
    void SizeConstructor_Resize_Grow()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(3);
        array.setAt(0, 10);
        array.setAt(1, 20);
        array.setAt(2, 30);

        array.resize(5, true);

        assertThat(array.size()).isEqualTo(5);
        assertThat(array.at(0)).isEqualTo(10);
        assertThat(array.at(1)).isEqualTo(20);
        assertThat(array.at(2)).isEqualTo(30);
    }

    @Test
    void SizeConstructor_Resize_Shrink()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(5);
        for (int i = 0; i < 5; i++) {
            array.setAt(i, i);
        }

        array.resize(3, true);

        assertThat(array.size()).isEqualTo(3);
        assertThat(array.at(0)).isEqualTo(0);
        assertThat(array.at(1)).isEqualTo(1);
        assertThat(array.at(2)).isEqualTo(2);
    }

    @Test
    void SizeConstructor_Resize_NoData()
    {
        RangedArrayOfInts array = new RangedArrayOfInts(4);
        array.setAt(0, 99);

        array.resize(6, false);

        assertThat(array.size()).isEqualTo(6);
        assertThat(array.isDeletable()).isTrue();
    }

    @Test
    void SizeConstructor_MoveSemantics()
    {
        RangedArrayOfInts anSrc = new RangedArrayOfInts(3);
        anSrc.setAt(0, 1);
        anSrc.setAt(1, 2);
        anSrc.setAt(2, 3);

        RangedArrayOfInts anDst = new RangedArrayOfInts();
        anDst.move(anSrc);

        assertThat(anDst.size()).isEqualTo(3);
        assertThat(anDst.at(0)).isEqualTo(1);
        assertThat(anDst.at(1)).isEqualTo(2);
        assertThat(anDst.at(2)).isEqualTo(3);
        assertThat(anSrc.size()).isEqualTo(0);
        assertThat(anSrc.isEmpty()).isTrue();
    }

    @Test
    void InclusiveIntegerBounds()
    {
        int min = Integer.MIN_VALUE;
        int max = Integer.MAX_VALUE;
        assertThat(RangedArrayOfInts.getRangeSize(min, min + 2)).isEqualTo(3);
        assertThat(RangedArrayOfInts.getRangeSize(max - 2, max)).isEqualTo(3);
        assertThat(RangedArrayOfInts.getRangeSize(-2, 2)).isEqualTo(5);
        assertThat(RangedArrayOfInts.getRangeSize(5, 4)).isEqualTo(0);
    }
}
