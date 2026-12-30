package vsdk.toolkit.mathCore.linealAlgebra;

import java.util.stream.Stream;

import org.assertj.core.data.Offset;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.Arguments;
import org.junit.jupiter.params.provider.CsvSource;
import org.junit.jupiter.params.provider.MethodSource;
import vsdk.toolkit.common.VSDKFatalException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class Matrix4x4dTest
{
    private static final double EPS = 1.0e-9;

    @ParameterizedTest
    @MethodSource("translationCases")
    void given_translationMatrix_when_multiplyingPoint_then_coordinatesAreTranslated(
        Matrix4x4d translation, Vector3Dd point, Vector3Dd expected)
    {
        // Action
        Vector3Dd moved = translation.multiply(point);

        // Assert
        assertThat(moved.epsilonEquals(expected, 1.0e-9)).isTrue();
    }

    private static Stream<Arguments> translationCases()
    {
        return Stream.of(
            Arguments.of(new Matrix4x4d().translation(5.0, -2.0, 1.5),
                new Vector3Dd(1.0, 2.0, 3.0), new Vector3Dd(6.0, 0.0, 4.5)),
            Arguments.of(new Matrix4x4d().translation(0.0, 0.0, 0.0),
                new Vector3Dd(1.0e-12, -1.0e-12, 0.0), new Vector3Dd(1.0e-12, -1.0e-12, 0.0))
        );
    }

    @ParameterizedTest
    @MethodSource("axisRotationCases")
    void given_axisRotation_when_axisIsDegenerateOrValid_then_itBehavesAsExpected(
        double angle, Vector3Dd axis, Vector3Dd input, Vector3Dd expected)
    {
        // Action
        Matrix4x4d rotation = new Matrix4x4d().axisRotation(angle, axis);
        Vector3Dd result = rotation.multiply(input);

        // Assert
        assertThat(result.epsilonEquals(expected, 1.0e-8)).isTrue();
    }

    private static Stream<Arguments> axisRotationCases()
    {
        return Stream.of(
            Arguments.of(Math.PI / 2.0, new Vector3Dd(0.0, 0.0, 1.0),
                new Vector3Dd(1.0, 0.0, 0.0), new Vector3Dd(0.0, 1.0, 0.0)),
            Arguments.of(Math.PI / 3.0, new Vector3Dd(0.0, 0.0, 0.0),
                new Vector3Dd(2.0, -1.0, 0.5), new Vector3Dd(2.0, -1.0, 0.5))
        );
    }

    @Test
    void given_rotationMatrix_when_convertingToQuaternionAndBack_then_rotationStaysEquivalent()
    {
        // 1. Arrange
        Matrix4x4d rotation = new Matrix4x4d().axisRotation(Math.PI / 3.0, 0.0, 0.0, 1.0);

        Vector3Dd ref = new Vector3Dd(1.0, 0.0, 0.0);

        // Action
        Quaterniond q = rotation.exportToQuaternion().normalized();
        Matrix4x4d rebuilt = new Matrix4x4d().importFromQuaternion(q);
        Vector3Dd r1 = rotation.multiply(ref);
        Vector3Dd r2 = rebuilt.multiply(ref);

        // Assert
        assertThat(r2.epsilonEquals(r1, 1.0e-6)).isTrue();
    }

    @Test
    void given_affineMatrix_when_inverting_then_productIsIdentity()
    {
        // 1. Arrange
        Matrix4x4d matrix = new Matrix4x4d()
            .scale(2.0, 3.0, 4.0)
            .multiply(new Matrix4x4d().translation(5.0, -1.0, 2.0));

        // Action
        Matrix4x4d inverse = matrix.invert();
        Matrix4x4d identity = matrix.multiply(inverse);

        // Assert
        assertThat(identity.epsilonEquals(new Matrix4x4d(), 1.0e-6)).isTrue();
    }

    @Test
    void given_matrix_when_withoutTranslation_then_translationIsRemovedOnly()
    {
        // 1. Arrange
        Matrix4x4d matrix = new Matrix4x4d().translation(3.0, -2.0, 5.0)
            .multiply(new Matrix4x4d().scale(2.0, 2.0, 2.0));

        // Action
        Matrix4x4d noTranslation = matrix.withoutTranslation();

        Vector3Dd translation = noTranslation.extractTranslation();

        // Assert
        assertThat(translation.epsilonEquals(new Vector3Dd(0.0, 0.0, 0.0), EPS)).isTrue();
    }

    @Test
    void given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Matrix4x4d a = new Matrix4x4d();
        Matrix4x4d b = a.withVal(0, 1, 1.0e-7);

        // Action
        boolean isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-6);
        boolean isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-9);

        // Assert
        assertThat(isFirstWithinTolerance).isTrue();
        assertThat(isSecondWithinTolerance).isFalse();

        // Action / Assert
        assertThatThrownBy(() -> a.epsilonEquals(b, -1.0))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_identityMatrix_when_multiplied_then_itActsAsNeutralElement()
    {
        // 1. Arrange
        Matrix4x4d identity = Matrix4x4d.identityMatrix();
        Matrix4x4d matrix = new Matrix4x4d().translation(2.0, -3.0, 1.0)
            .multiply(new Matrix4x4d().scale(1.5, 2.0, 0.5));

        // Action
        Matrix4x4d identityProduct = identity.multiply(matrix);
        Matrix4x4d matrixProduct = matrix.multiply(identity);

        // Assert
        assertThat(identityProduct.epsilonEquals(matrix, EPS)).isTrue();
        assertThat(matrixProduct.epsilonEquals(matrix, EPS)).isTrue();
    }

    @Test
    void given_identityAndScale_when_checkingDeterminant_then_valuesAreExpected()
    {
        // 1. Arrange
        Matrix4x4d identity = Matrix4x4d.identityMatrix();
        Matrix4x4d scale = new Matrix4x4d().scale(2.0, 3.0, 4.0);

        // Action
        double identityDeterminant = identity.determinant();
        double scaleDeterminant = scale.determinant();

        // Assert
        assertThat(identityDeterminant).isCloseTo(1.0, org.assertj.core.data.Offset.offset(EPS));
        assertThat(scaleDeterminant).isCloseTo(24.0, org.assertj.core.data.Offset.offset(1.0e-9));
    }

    @Test
    void given_anyMatrix_when_transposedTwice_then_originalIsRecovered()
    {
        // 1. Arrange
        Matrix4x4d matrix = new Matrix4x4d()
            .withVal(0, 1, 2.0)
            .withVal(1, 2, -3.0)
            .withVal(2, 3, 4.0)
            .withVal(3, 0, -1.0);

        // Action
        Matrix4x4d rebuilt = matrix.transpose().transpose();

        // Assert
        assertThat(rebuilt.epsilonEquals(matrix, EPS)).isTrue();
    }

    private static Matrix4x4d sequentialMatrix()
    {
        Matrix4x4d matrix = new Matrix4x4d();
        for ( int row = 0; row < 4; row++ ) {
            for ( int column = 0; column < 4; column++ ) {
                matrix = matrix.withVal(row, column, 10 * row + column);
            }
        }
        return matrix;
    }

    @Test
    void given_matrix_when_exportedToArrays_then_rowAndColumnOrdersAreRespected()
    {
        // 1. Arrange
        final Matrix4x4d matrix = sequentialMatrix();

        // Action
        final double[] rowDoubles = matrix.exportToDoubleArrayRowOrder();
        final float[] rowFloats = matrix.exportToFloatArrayRowOrder();
        final double[] columnDoubles = matrix.exportToDoubleArrayColumnOrder();
        final float[] columnFloats = matrix.exportToFloatArrayColumnOrder();

        // Assert
        assertThat(rowDoubles).containsExactly(
            0, 1, 2, 3, 10, 11, 12, 13, 20, 21, 22, 23, 30, 31, 32, 33);
        assertThat(rowFloats).containsExactly(
            0, 1, 2, 3, 10, 11, 12, 13, 20, 21, 22, 23, 30, 31, 32, 33);
        assertThat(columnDoubles).containsExactly(
            0, 10, 20, 30, 1, 11, 21, 31, 2, 12, 22, 32, 3, 13, 23, 33);
        assertThat(columnFloats).containsExactly(
            0, 10, 20, 30, 1, 11, 21, 31, 2, 12, 22, 32, 3, 13, 23, 33);
    }

    @Test
    void given_matrix_when_copied_then_copiesAreEqualAndIndependentOfTheSourceArray()
    {
        // 1. Arrange
        final Matrix4x4d matrix = sequentialMatrix();
        final double[][] values = matrix.toArrayCopy();

        // Action
        final Matrix4x4d fromArray = Matrix4x4d.copyOf(values);
        final Matrix4x4d fromMatrix = Matrix4x4d.copyOf(matrix);
        values[2][1] = -1;

        // Assert
        assertThat(fromArray).isEqualTo(matrix).hasSameHashCodeAs(matrix);
        assertThat(fromMatrix).isEqualTo(matrix).isNotSameAs(matrix);
        assertThat(matrix.get(2, 1)).isEqualTo(21);
        assertThat(fromArray.get(2, 1)).isEqualTo(21);
    }

    @Test
    void given_matrices_when_comparedWithEquals_then_everyElementCounts()
    {
        // 1. Arrange
        final Matrix4x4d matrix = sequentialMatrix();

        for ( int row = 0; row < 4; row++ ) {
            for ( int column = 0; column < 4; column++ ) {
                // Action
                final Matrix4x4d changed = matrix.withVal(row, column, -7);

                // Assert
                assertThat(changed).isNotEqualTo(matrix);
                assertThat(changed.epsilonEquals(matrix)).isFalse();
            }
        }
        assertThat(matrix).isEqualTo(matrix).isNotEqualTo(null).isNotEqualTo("matrix");
        assertThat(matrix.epsilonEquals(sequentialMatrix())).isTrue();
        assertThat(matrix.epsilonEquals(null)).isFalse();
    }

    @Test
    void given_arrayThatIsNot4x4_when_copied_then_itIsRejected()
    {
        // 1. Arrange
        final double[][] missingRow = new double[3][4];
        final double[][] shortRow = new double[4][];
        shortRow[0] = new double[4];
        shortRow[1] = new double[3];
        final double[][] nullRow = new double[4][];

        // Action / Assert
        assertThatThrownBy(() -> Matrix4x4d.copyOf((double[][])null))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> Matrix4x4d.copyOf(missingRow))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> Matrix4x4d.copyOf(shortRow))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("row 1");
        assertThatThrownBy(() -> Matrix4x4d.copyOf(nullRow))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("row 0");
        assertThatThrownBy(() -> Matrix4x4d.copyOf((Matrix4x4d)null))
            .isInstanceOf(NullPointerException.class);
    }

    @ParameterizedTest
    @CsvSource({"-1, 0", "4, 0", "0, -1", "0, 4"})
    void given_positionOutsideTheMatrix_when_accessed_then_itIsRejected(int row, int column)
    {
        // 1. Arrange
        final Matrix4x4d matrix = new Matrix4x4d();

        // Action / Assert
        assertThatThrownBy(() -> matrix.get(row, column))
            .isInstanceOf(IndexOutOfBoundsException.class);
        assertThatThrownBy(() -> matrix.withVal(row, column, 1))
            .isInstanceOf(IndexOutOfBoundsException.class);
    }

    /**
    Rotations of half a turn or nearly so have negative or null trace, so each
    axis exercises the branch of its largest diagonal element.
    */
    @ParameterizedTest
    @CsvSource({
        "1, 0, 0, 180", "0, 1, 0, 180", "0, 0, 1, 180",
        "3, 1, -1, 170", "-1, 3, 1, 170", "1, -1, 3, 170",
        "1, 1, 1, 120", "1, 2, 3, 75"
    })
    void given_rotationOfAnyAngle_when_convertedToQuaternion_then_itIsTheHalfAngleQuaternion(
        double x, double y, double z, double degrees)
    {
        // 1. Arrange
        final double angle = Math.toRadians(degrees);
        final Matrix4x4d rotation = new Matrix4x4d().axisRotation(angle, x, y, z);
        final Vector3Dd axis = new Vector3Dd(x, y, z).normalized();

        // Action
        final Quaterniond quaternion = rotation.exportToQuaternion();
        final Matrix4x4d rebuilt = new Matrix4x4d().importFromQuaternion(quaternion);

        // Assert
        assertThat(quaternion.length()).isCloseTo(1.0, Offset.offset(1.0e-7));
        assertThat(Math.abs(quaternion.magnitude())).isCloseTo(
            Math.cos(angle / 2.0), Offset.offset(1.0e-7));
        assertThat(Math.abs(quaternion.direction().dotProduct(axis))).isCloseTo(
            Math.sin(angle / 2.0), Offset.offset(1.0e-7));
        assertThat(rebuilt.epsilonEquals(rotation, 1.0e-7)).isTrue();
    }

    @ParameterizedTest
    @CsvSource({
        "0, 0, 0", "30, 20, 10", "30, 20, -10", "150, -60, 100", "-150, 60, -100",
        "-45, 0, 0", "0, -45, 0", "0, 0, 45"
    })
    void given_eulerAngles_when_recoveredFromTheirRotation_then_theyAreTheSame(
        double yaw, double pitch, double roll)
    {
        // 1. Arrange
        final Offset<Double> tolerance =
            Offset.offset(1.0e-7);
        final Matrix4x4d rotation = new Matrix4x4d().eulerAnglesRotation(
            Math.toRadians(yaw), Math.toRadians(pitch), Math.toRadians(roll));

        // Action
        final double recoveredYaw = rotation.obtainEulerYawAngle();
        final double recoveredPitch = rotation.obtainEulerPitchAngle();
        final double recoveredRoll = rotation.obtainEulerRollAngle();

        // Assert
        assertThat(recoveredYaw).isCloseTo(Math.toRadians(yaw), tolerance);
        assertThat(recoveredPitch).isCloseTo(Math.toRadians(pitch), tolerance);
        assertThat(recoveredRoll).isCloseTo(Math.toRadians(roll), tolerance);
    }

    /**
    With the local x axis on the vertical, yaw and roll turn around the same
    line: the angles are not unique but the rotation they build is.
    */
    @ParameterizedTest
    @CsvSource({"90, 40, 0", "90, -120, 0", "-90, 40, 0", "-90, -120, 0"})
    void given_verticalDirection_when_eulerAnglesAreRecovered_then_theyBuildTheSameRotation(
        double pitch, double yaw, double roll)
    {
        // 1. Arrange
        final Matrix4x4d rotation = new Matrix4x4d().eulerAnglesRotation(
            Math.toRadians(yaw), Math.toRadians(pitch), Math.toRadians(roll));

        // Action
        final Matrix4x4d rebuilt = new Matrix4x4d().eulerAnglesRotation(
            rotation.obtainEulerYawAngle(), rotation.obtainEulerPitchAngle(),
            rotation.obtainEulerRollAngle());

        // Assert
        assertThat(rebuilt.epsilonEquals(rotation, 1.0e-7)).isTrue();
    }

    /**
    The canonical perspective projects over the plane z = 0 from an eye at
    distance 1: eye, point and image are on one line.
    */
    @Test
    void given_point_when_canonicalPerspectiveProjection_then_imageIsOnTheLineToTheEye()
    {
        // 1. Arrange
        final Matrix4x4d projection = new Matrix4x4d().canonicalPerspectiveProjection();
        final Vector4Dd point = new Vector4Dd(2, -3, -4, 1);

        // Action
        final Vector4Dd image = projection.multiply(point).dividedByW();

        // Assert
        // From (0, 0, 1), z = 0 is reached at 1 / 5 of the way to z = -4
        assertThat(image.epsilonEquals(
            new Vector4Dd(0.4, -0.6, 0, 1), 1.0e-12)).isTrue();
    }

    /// The determinants are 1.25e-7, 1e-9 and 1e12
    @ParameterizedTest
    @CsvSource({"0.005", "0.001", "10000"})
    void given_scaleOfAnySize_when_inverted_then_itIsTheInverseScale(double factor)
    {
        // 1. Arrange
        final Matrix4x4d scale = new Matrix4x4d().scale(factor, factor, factor);

        // Action
        final Matrix4x4d inverse = scale.invert();

        // Assert
        for ( int i = 0; i < 3; i++ ) {
            assertThat(inverse.get(i, i) * factor).isCloseTo(1.0, Offset.offset(1.0e-9));
        }
        assertThat(inverse.get(3, 3)).isCloseTo(1.0, Offset.offset(1.0e-9));
    }

    @Test
    void given_singularMatrix_when_inverted_then_exceptionIsThrown()
    {
        // 1. Arrange
        final Matrix4x4d flat = new Matrix4x4d().scale(1.0, 1.0, 0.0);
        // The third row is the sum of the other ones
        final Matrix4x4d dependent = new Matrix4x4d(new double[][] {
            {0.1, 0.2, 0.3, 0}, {0.4, 0.5, 0.7, 0}, {0.5, 0.7, 1.0, 0}, {0, 0, 0, 1}});

        // Action / Assert
        assertThatThrownBy(flat::invert)
            .isInstanceOf(VSDKFatalException.class)
            .hasMessageContaining("determinant");
        assertThatThrownBy(dependent::invert).isInstanceOf(VSDKFatalException.class);
    }

    @Test
    void given_matrix_when_written_then_thereIsALinePerRow()
    {
        // 1. Arrange
        final Matrix4x4d matrix = new Matrix4x4d().withVal(0, 1, 2.5).withVal(3, 2, -1.0);

        // Action
        final String text = matrix.toString();

        // Assert
        assertThat(text).isEqualTo("\n------------------------------\n1.00 2.50 0.00 0.00 \n0.00 1.00 0.00 0.00 \n"
            + "0.00 0.00 1.00 0.00 \n0.00 0.00 -1.00 1.00 \n------------------------------\n");
    }

    @Test
    void given_equalMatrices_when_hashed_then_theyHaveTheSameCode()
    {
        // 1. Arrange
        final Matrix4x4d first = new Matrix4x4d().withVal(0, 1, 2.5).withVal(3, 2, -1.0);
        final Matrix4x4d second = new Matrix4x4d().withVal(0, 1, 2.5).withVal(3, 2, -1.0);

        // Action / Assert
        assertThat(first.hashCode()).isEqualTo(second.hashCode());
        assertThat(first.hashCode()).isNotEqualTo(new Matrix4x4d().hashCode());
        assertThat(first.hashCode()).isNotEqualTo(second.withVal(3, 3, 7.0).hashCode());
    }

    /// A point moves with the translation of the last row; a direction does not
    @Test
    void given_rowVector_when_transformed_then_onlyPointsAreTranslated()
    {
        // 1. Arrange
        final Matrix4x4d matrix = new Matrix4x4d().withVal(0, 1, 2.0).withVal(3, 0, 10.0).withVal(3, 1, 20.0)
            .withVal(3, 2, 30.0);
        final Vector3Dd v = new Vector3Dd(1, 2, 3);

        // Action / Assert
        assertThat(matrix.transformPoint(v)).isEqualTo(new Vector3Dd(11, 24, 33));
        assertThat(matrix.transformDirection(v)).isEqualTo(new Vector3Dd(1, 4, 3));
    }
}
