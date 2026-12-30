package vsdk.toolkit.mathCore.linealAlgebra;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixDimensionMismatchException;
import vsdk.toolkit.mathCore.linealAlgebra.exceptions.MatrixIndexOutOfBoundsException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class VectorNDdTest
{
    @Test
    void given_sizeOrValues_when_constructing_then_componentsAreZeroOrACopy()
    {
        // 1. Arrange
        double[] values = {1.0, -2.0, 3.0, 4.0, 5.0};

        // Action
        VectorNDd zero = new VectorNDd(5);
        VectorNDd vector = new VectorNDd(5, values);
        values[1] = 100.0;

        // Assert
        assertThat(zero.getNumComponents()).isEqualTo(5);
        assertThat(zero.length()).isEqualTo(0.0);
        assertThat(vector.getNumComponents()).isEqualTo(5);
        assertThat(vector.getVal(0)).isEqualTo(1.0);
        assertThat(vector.getVal(1)).isEqualTo(-2.0);
        assertThat(vector.getVal(4)).isEqualTo(5.0);
    }

    @Test
    void given_vector_when_withVal_then_theOriginalDoesNotChange()
    {
        // 1. Arrange
        VectorNDd vector = new VectorNDd(3);

        // Action
        VectorNDd changed = vector.withVal(2, 7.0);

        // Assert
        assertThat(changed.getVal(2)).isEqualTo(7.0);
        assertThat(vector.getVal(2)).isEqualTo(0.0);
    }

    @Test
    void given_vectors_when_operating_then_componentsMatch()
    {
        // 1. Arrange
        double[] valuesA = {1.0, 2.0, 3.0, 4.0, 5.0};
        double[] valuesB = {2.0, 0.0, -1.0, 0.5, 1.0};
        double[] sum = {3.0, 2.0, 2.0, 4.5, 6.0};
        double[] difference = {-1.0, 2.0, 4.0, 3.5, 4.0};
        double[] scaled = {2.0, 4.0, 6.0, 8.0, 10.0};
        VectorNDd a = new VectorNDd(5, valuesA);
        VectorNDd b = new VectorNDd(5, valuesB);

        // Action / Assert
        assertThat(a.add(b).equals(new VectorNDd(5, sum))).isTrue();
        assertThat(a.subtract(b).equals(new VectorNDd(5, difference))).isTrue();
        assertThat(a.multiply(2.0).equals(new VectorNDd(5, scaled))).isTrue();
        assertThat(a.dotProduct(b)).isEqualTo(6.0);
        assertThat(a.lengthSquared()).isEqualTo(55.0);
    }

    @Test
    void given_vectors_when_normalized_then_lengthIsOneExceptForTheZeroVector()
    {
        // 1. Arrange
        double[] values = {1.0, 1.0, 1.0, 1.0};
        double[] expected = {0.5, 0.5, 0.5, 0.5};
        VectorNDd vector = new VectorNDd(4, values);
        VectorNDd zero = new VectorNDd(4);

        // Action
        VectorNDd unitVector = vector.normalized();

        // Assert
        assertThat(vector.length()).isEqualTo(2.0);
        assertThat(unitVector.epsilonEquals(new VectorNDd(4, expected), 1.0e-12)).isTrue();
        assertThat(zero.normalized().equals(zero)).isTrue();
    }

    @Test
    void given_invalidOperations_when_executing_then_throwsTypedExceptions()
    {
        // 1. Arrange
        VectorNDd a = new VectorNDd(3);
        VectorNDd b = new VectorNDd(4);

        // Action / Assert
        assertThatThrownBy(() -> new VectorNDd(0)).isInstanceOf(MatrixDimensionMismatchException.class);
        assertThatThrownBy(() -> new VectorNDd(-1)).isInstanceOf(MatrixDimensionMismatchException.class);
        assertThatThrownBy(() -> a.getVal(-1)).isInstanceOf(MatrixIndexOutOfBoundsException.class);
        assertThatThrownBy(() -> a.getVal(3)).isInstanceOf(MatrixIndexOutOfBoundsException.class);
        assertThatThrownBy(() -> a.withVal(3, 1.0)).isInstanceOf(MatrixIndexOutOfBoundsException.class);
        assertThatThrownBy(() -> a.add(b)).isInstanceOf(MatrixDimensionMismatchException.class);
        assertThatThrownBy(() -> a.subtract(b)).isInstanceOf(MatrixDimensionMismatchException.class);
        assertThatThrownBy(() -> a.dotProduct(b)).isInstanceOf(MatrixDimensionMismatchException.class);
        assertThatThrownBy(() -> a.epsilonEquals(a, -1.0)).isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_vectors_when_comparing_then_sizeAndToleranceCount()
    {
        // 1. Arrange
        double[] values = {1.0, 2.0};
        VectorNDd a = new VectorNDd(2, values);
        VectorNDd close = a.withVal(1, 2.0 + 1.0e-7);
        VectorNDd copy = VectorNDd.copyOf(a);

        // Action / Assert
        assertThat(a.epsilonEquals(close, 1.0e-6)).isTrue();
        assertThat(a.epsilonEquals(close, 1.0e-9)).isFalse();
        assertThat(a.epsilonEquals(new VectorNDd(3), 10.0)).isFalse();
        assertThat(a.equals(close)).isFalse();
        assertThat(a.equals(new VectorNDd(3))).isFalse();
        assertThat(copy.equals(a)).isTrue();
        assertThat(copy.hashCode()).isEqualTo(a.hashCode());
    }

    @Test
    void given_vector_when_convertedToString_then_componentsAreListed()
    {
        // 1. Arrange
        VectorNDd vector = new VectorNDd(4, new double[] {1.0, 2.0, 3.0, 4.0});

        // Action
        String text = vector.toString();

        // Assert
        assertThat(text).isEqualTo(new Vector4Dd(1.0, 2.0, 3.0, 4.0).toString());
    }

    @Test
    void given_wrongNumberOfValues_when_constructing_then_itIsRejected()
    {
        // Action / Assert
        assertThatThrownBy(() -> new VectorNDd(3, new double[] {1.0, 2.0}))
            .isInstanceOf(MatrixDimensionMismatchException.class);
    }
}
