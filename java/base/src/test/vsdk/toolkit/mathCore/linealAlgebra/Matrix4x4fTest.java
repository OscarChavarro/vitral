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
import static vsdk.toolkit.GTestAssertions.*;

class Matrix4x4fTest
{
    private static final float EPS = 1.0e-5f;

    @ParameterizedTest
    @MethodSource("translationCases")
    void given_translationMatrix_when_multiplyingPoint_then_coordinatesAreTranslated(
        Matrix4x4f translation, Vector3Df point, Vector3Df expected)
    {
        // Action
        Vector3Df moved = translation.multiply(point);

        // Assert
        assertThat(moved.epsilonEquals(expected, 1.0e-4f)).isTrue();
    }

    private static Stream<Arguments> translationCases()
    {
        return Stream.of(
            Arguments.of(new Matrix4x4f().translation(5.0f, -2.0f, 1.5f),
                new Vector3Df(1.0f, 2.0f, 3.0f), new Vector3Df(6.0f, 0.0f, 4.5f)),
            Arguments.of(new Matrix4x4f().translation(0.0f, 0.0f, 0.0f),
                new Vector3Df(1.0e-5f, -1.0e-5f, 0.0f), new Vector3Df(1.0e-5f, -1.0e-5f, 0.0f))
        );
    }

    @ParameterizedTest
    @MethodSource("axisRotationCases")
    void given_axisRotation_when_axisIsDegenerateOrValid_then_itBehavesAsExpected(
        float angle, Vector3Df axis, Vector3Df input, Vector3Df expected)
    {
        // Action
        Matrix4x4f rotation = new Matrix4x4f().axisRotation(angle, axis);
        Vector3Df result = rotation.multiply(input);

        // Assert
        assertThat(result.epsilonEquals(expected, 1.0e-4f)).isTrue();
    }

    private static Stream<Arguments> axisRotationCases()
    {
        return Stream.of(
            Arguments.of((float) (Math.PI / 2.0), new Vector3Df(0.0f, 0.0f, 1.0f),
                new Vector3Df(1.0f, 0.0f, 0.0f), new Vector3Df(0.0f, 1.0f, 0.0f)),
            Arguments.of((float) (Math.PI / 3.0), new Vector3Df(0.0f, 0.0f, 0.0f),
                new Vector3Df(2.0f, -1.0f, 0.5f), new Vector3Df(2.0f, -1.0f, 0.5f))
        );
    }

    @Test
    void given_rotationMatrix_when_convertingToQuaternionAndBack_then_rotationStaysEquivalent()
    {
        // 1. Arrange
        Matrix4x4f rotation = new Matrix4x4f().axisRotation((float) (Math.PI / 3.0), 0.0f, 0.0f, 1.0f);

        Vector3Df ref = new Vector3Df(1.0f, 0.0f, 0.0f);

        // Action
        Quaterniond q = rotation.exportToQuaternion().normalized();
        Matrix4x4f rebuilt = new Matrix4x4f().importFromQuaternion(q);
        Vector3Df r1 = rotation.multiply(ref);
        Vector3Df r2 = rebuilt.multiply(ref);

        // Assert
        assertThat(r2.epsilonEquals(r1, 1.0e-4f)).isTrue();
    }

    @Test
    void given_affineMatrix_when_inverting_then_productIsIdentity()
    {
        // 1. Arrange
        Matrix4x4f matrix = new Matrix4x4f()
            .scale(2.0f, 3.0f, 4.0f)
            .multiply(new Matrix4x4f().translation(5.0f, -1.0f, 2.0f));

        // Action
        Matrix4x4f inverse = matrix.invert();
        Matrix4x4f identity = matrix.multiply(inverse);

        // Assert
        assertThat(identity.epsilonEquals(new Matrix4x4f(), 1.0e-4f)).isTrue();
    }

    @Test
    void given_matrix_when_withoutTranslation_then_translationIsRemovedOnly()
    {
        // 1. Arrange
        Matrix4x4f matrix = new Matrix4x4f().translation(3.0f, -2.0f, 5.0f)
            .multiply(new Matrix4x4f().scale(2.0f, 2.0f, 2.0f));

        // Action
        Matrix4x4f noTranslation = matrix.withoutTranslation();

        final Vector3Df translation = noTranslation.extractTranslation();

        // Assert
        assertThat(translation.epsilonEquals(new Vector3Df(0.0f, 0.0f, 0.0f), EPS)).isTrue();
    }

    @Test
    void given_closeMatrices_when_epsilonEquals_then_itDependsOnTolerance()
    {
        // 1. Arrange
        Matrix4x4f a = new Matrix4x4f();
        Matrix4x4f b = a.withVal(0, 1, 1.0e-4f);

        // Action
        final boolean isFirstWithinTolerance = a.epsilonEquals(b, 1.0e-3f);
        final boolean isSecondWithinTolerance = a.epsilonEquals(b, 1.0e-6f);

        // Assert
        assertThat(isFirstWithinTolerance).isTrue();
        assertThat(isSecondWithinTolerance).isFalse();

        // Action / Assert
        assertThatThrownBy(() -> a.epsilonEquals(b, -1.0f))
            .isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_identityMatrix_when_multiplied_then_itActsAsNeutralElement()
    {
        // 1. Arrange
        Matrix4x4f identity = Matrix4x4f.identityMatrix();
        Matrix4x4f matrix = new Matrix4x4f().translation(2.0f, -3.0f, 1.0f)
            .multiply(new Matrix4x4f().scale(1.5f, 2.0f, 0.5f));

        // Action
        final Matrix4x4f identityProduct = identity.multiply(matrix);
        final Matrix4x4f matrixProduct = matrix.multiply(identity);

        // Assert
        assertThat(identityProduct.epsilonEquals(matrix, EPS)).isTrue();
        assertThat(matrixProduct.epsilonEquals(matrix, EPS)).isTrue();
    }

    @Test
    void given_identityAndScale_when_checkingDeterminant_then_valuesAreExpected()
    {
        // 1. Arrange
        Matrix4x4f identity = Matrix4x4f.identityMatrix();
        Matrix4x4f scale = new Matrix4x4f().scale(2.0f, 3.0f, 4.0f);

        // Action
        final float identityDeterminant = identity.determinant();
        final float scaleDeterminant = scale.determinant();

        // Assert
        assertThat(identityDeterminant).isCloseTo(1.0f, org.assertj.core.data.Offset.offset(EPS));
        assertThat(scaleDeterminant).isCloseTo(24.0f, org.assertj.core.data.Offset.offset(1.0e-3f));
    }

    @Test
    void given_anyMatrix_when_transposedTwice_then_originalIsRecovered()
    {
        // 1. Arrange
        Matrix4x4f matrix = new Matrix4x4f()
            .withVal(0, 1, 2.0f)
            .withVal(1, 2, -3.0f)
            .withVal(2, 3, 4.0f)
            .withVal(3, 0, -1.0f);

        // Action
        Matrix4x4f rebuilt = matrix.transpose().transpose();

        // Assert
        assertThat(rebuilt.epsilonEquals(matrix, EPS)).isTrue();
    }

    // Cases of
    // `cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4fTest.cpp`,
    // with the same names.

    @Test
    void StoresFloatsExactly()
    {
        // 1. Arrange
        // 0.1f is not a double-rounded value: it must come back bit for bit
        final float[][] values = {
            {0.1f, 0.2f, 0.3f, 0.4f},
            {1.0f / 3.0f, 2.0f, 3.0f, 4.0f},
            {5.0f, 6.0f, 7.0f, 8.0f},
            {9.0f, 10.0f, 11.0f, 12.0f}
        };
        final Matrix4x4f m = new Matrix4x4f(values);

        // Action
        final Matrix4x4f updated = m.withVal(2, 1, 0.7f);

        // Assert
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                expectEq(m.get(i, j), values[i][j]);
            }
        }
        expectEq(updated.get(2, 1), 0.7f);
    }

    @Test
    void ProductsComputeInFloatFromTheFirstTerm()
    {
        // 1. Arrange
        final float[][] a = {
            {0.1f, 0.2f, 0.3f, 0.4f},
            {0.5f, 0.6f, 0.7f, 0.8f},
            {0.9f, 1.1f, 1.2f, 1.3f},
            {1.4f, 1.5f, 1.6f, 1.7f}
        };
        final float[][] b = {
            {1.7f, 0.3f, 0.11f, 2.0f},
            {0.13f, 1.9f, 0.4f, 0.5f},
            {0.6f, 0.23f, 1.3f, 0.7f},
            {0.8f, 0.9f, 0.31f, 1.0f}
        };

        // Action
        final Matrix4x4f p = new Matrix4x4f(a).multiply(new Matrix4x4f(b));
        final Vector4Df v = new Matrix4x4f(a).multiply(new Vector4Df(0.3f, -1.1f, 2.5f, 1.0f));

        // Assert
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                final float expected = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j] + a[i][3] * b[3][j];
                expectEq(p.get(i, j), expected);
            }
        }
        expectEq(v.x(), a[0][0] * 0.3f + a[0][1] * -1.1f + a[0][2] * 2.5f + a[0][3] * 1.0f);
        expectEq(v.w(), a[3][0] * 0.3f + a[3][1] * -1.1f + a[3][2] * 2.5f + a[3][3] * 1.0f);
    }

    @Test
    void RotationProjectionAndInverse()
    {
        // 1. Arrange
        final Matrix4x4f r = new Matrix4x4f().axisRotation((float) (Math.PI / 2.0), 0, 0, 1);
        final Matrix4x4d od = new Matrix4x4d().orthogonalProjection(-2, 2, -1, 1, 1, 10);

        // Action
        final Vector3Df firstProduct = r.multiply(new Vector3Df(1, 0, 0));
        final Matrix4x4f secondProduct = r.multiply(r.transpose());

        // Assert
        expectTrue(firstProduct.epsilonEquals(new Vector3Df(0, 1, 0), 1e-6f));
        expectTrue(secondProduct.epsilonEquals(new Matrix4x4f(), 1e-6f));

        // Action
        final Matrix4x4f o = new Matrix4x4f().orthogonalProjection(-2, 2, -1, 1, 1, 10);
        final Matrix4x4f m = new Matrix4x4f().axisRotation(0.3f, 1, 2, 3).multiply(new Matrix4x4f().translation(1, -2, 0.5f));
        final Matrix4x4f thirdProduct = m.multiply(m.invert());
        final float determinant = m.determinant();
        final Vector3Df translation = m.withoutTranslation().extractTranslation();

        // Assert
        for ( int i = 0; i < 4; i++ ) {
            for ( int j = 0; j < 4; j++ ) {
                expectNear(o.get(i, j), od.get(i, j), 1e-6);
            }
        }
        expectTrue(thirdProduct.epsilonEquals(new Matrix4x4f(), 1e-5f));
        expectNear(determinant, 1.0f, 1e-5f);
        expectTrue(translation.equals(new Vector3Df(0, 0, 0)));
    }

    @Test
    void QuaternionRoundTrip()
    {
        // 1. Arrange
        final Matrix4x4f r = new Matrix4x4f().axisRotation(0.7f, 0.0f, 1.0f, 0.0f);

        // Action
        final Matrix4x4f fromQuaternion = r.importFromQuaternion(r.exportToQuaternion());

        // Assert
        expectTrue(fromQuaternion.epsilonEquals(r, 1e-5f));
    }

    private static Matrix4x4f sequentialMatrix()
    {
        Matrix4x4f matrix = new Matrix4x4f();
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
        final Matrix4x4f matrix = sequentialMatrix();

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
        final Matrix4x4f matrix = sequentialMatrix();
        final float[][] values = matrix.toArrayCopy();

        // Action
        final Matrix4x4f fromArray = Matrix4x4f.copyOf(values);
        final Matrix4x4f fromMatrix = Matrix4x4f.copyOf(matrix);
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
        final Matrix4x4f matrix = sequentialMatrix();

        for ( int row = 0; row < 4; row++ ) {
            for ( int column = 0; column < 4; column++ ) {
                // Action
                final Matrix4x4f changed = matrix.withVal(row, column, -7);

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
        final float[][] missingRow = new float[3][4];
        final float[][] shortRow = new float[4][];
        shortRow[0] = new float[4];
        shortRow[1] = new float[3];
        final float[][] nullRow = new float[4][];

        // Action / Assert
        assertThatThrownBy(() -> Matrix4x4f.copyOf((float[][])null))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> Matrix4x4f.copyOf(missingRow))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> Matrix4x4f.copyOf(shortRow))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("row 1");
        assertThatThrownBy(() -> Matrix4x4f.copyOf(nullRow))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("row 0");
        assertThatThrownBy(() -> Matrix4x4f.copyOf((Matrix4x4f)null))
            .isInstanceOf(NullPointerException.class);
    }

    @ParameterizedTest
    @CsvSource({"-1, 0", "4, 0", "0, -1", "0, 4"})
    void given_positionOutsideTheMatrix_when_accessed_then_itIsRejected(int row, int column)
    {
        // 1. Arrange
        final Matrix4x4f matrix = new Matrix4x4f();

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
        float x, float y, float z, float degrees)
    {
        // 1. Arrange
        final double angle = Math.toRadians(degrees);
        final Matrix4x4f rotation = new Matrix4x4f().axisRotation((float)angle, x, y, z);
        final Vector3Dd axis = new Vector3Dd(x, y, z).normalized();

        // Action
        final Quaterniond quaternion = rotation.exportToQuaternion();
        final Matrix4x4f rebuilt = new Matrix4x4f().importFromQuaternion(quaternion);

        // Assert
        assertThat(quaternion.length()).isCloseTo(1.0, Offset.offset(1.0e-3));
        assertThat(Math.abs(quaternion.magnitude())).isCloseTo(
            Math.cos(angle / 2.0), Offset.offset(1.0e-3));
        assertThat(Math.abs(quaternion.direction().dotProduct(axis))).isCloseTo(
            Math.sin(angle / 2.0), Offset.offset(1.0e-3));
        assertThat(rebuilt.epsilonEquals(rotation, 1.0e-3f)).isTrue();
    }

    @ParameterizedTest
    @CsvSource({
        "0, 0, 0", "30, 20, 10", "30, 20, -10", "150, -60, 100", "-150, 60, -100",
        "-45, 0, 0", "0, -45, 0", "0, 0, 45"
    })
    void given_eulerAngles_when_recoveredFromTheirRotation_then_theyAreTheSame(
        float yaw, float pitch, float roll)
    {
        // 1. Arrange
        final Offset<Float> tolerance =
            Offset.offset(1.0e-3f);
        final Matrix4x4f rotation = new Matrix4x4f().eulerAnglesRotation(
            (float)Math.toRadians(yaw), (float)Math.toRadians(pitch), (float)Math.toRadians(roll));

        // Action
        final float recoveredYaw = rotation.obtainEulerYawAngle();
        final float recoveredPitch = rotation.obtainEulerPitchAngle();
        final float recoveredRoll = rotation.obtainEulerRollAngle();

        // Assert
        assertThat(recoveredYaw).isCloseTo((float)Math.toRadians(yaw), tolerance);
        assertThat(recoveredPitch).isCloseTo((float)Math.toRadians(pitch), tolerance);
        assertThat(recoveredRoll).isCloseTo((float)Math.toRadians(roll), tolerance);
    }

    /**
    With the local x axis on the vertical, yaw and roll turn around the same
    line: the angles are not unique but the rotation they build is.
    */
    @ParameterizedTest
    @CsvSource({"90, 40, 0", "90, -120, 0", "-90, 40, 0", "-90, -120, 0"})
    void given_verticalDirection_when_eulerAnglesAreRecovered_then_theyBuildTheSameRotation(
        float pitch, float yaw, float roll)
    {
        // 1. Arrange
        final Matrix4x4f rotation = new Matrix4x4f().eulerAnglesRotation(
            (float)Math.toRadians(yaw), (float)Math.toRadians(pitch), (float)Math.toRadians(roll));

        // Action
        final Matrix4x4f rebuilt = new Matrix4x4f().eulerAnglesRotation(
            rotation.obtainEulerYawAngle(), rotation.obtainEulerPitchAngle(),
            rotation.obtainEulerRollAngle());

        // Assert
        assertThat(rebuilt.epsilonEquals(rotation, 2.0e-3f)).isTrue();
    }

    /**
    The canonical perspective projects over the plane z = 0 from an eye at
    distance 1: eye, point and image are on one line.
    */
    @Test
    void given_point_when_canonicalPerspectiveProjection_then_imageIsOnTheLineToTheEye()
    {
        // 1. Arrange
        final Matrix4x4f projection = new Matrix4x4f().canonicalPerspectiveProjection();
        final Vector4Df point = new Vector4Df(2, -3, -4, 1);

        // Action
        final Vector4Df image = projection.multiply(point).dividedByW();

        // Assert
        // From (0, 0, 1), z = 0 is reached at 1 / 5 of the way to z = -4
        assertThat(image.epsilonEquals(
            new Vector4Df(0.4f, -0.6f, 0, 1), 1.0e-6f)).isTrue();
    }

    @Test
    void given_frustum_when_projected_then_itsCornersReachTheCornersOfTheUnitCube()
    {
        // 1. Arrange
        final Matrix4x4f projection =
            new Matrix4x4f().frustumProjection(-1.0f, 3.0f, -2.0f, 1.0f, 2.0f, 10.0f);

        // Action
        final Vector3Df nearCorner = projection.multiply(new Vector3Df(-1.0f, -2.0f, -2.0f));
        final Vector3Df farCorner = projection.multiply(new Vector3Df(15.0f, 5.0f, -10.0f));

        // Assert
        assertThat(nearCorner.epsilonEquals(new Vector3Df(-1.0f, -1.0f, -1.0f), EPS)).isTrue();
        assertThat(farCorner.epsilonEquals(new Vector3Df(1.0f, 1.0f, 1.0f), EPS)).isTrue();
    }

    @Test
    void given_pointOnTheEyePlane_when_multiplied_then_itIsNotDividedByTheNullW()
    {
        // 1. Arrange
        final Matrix4x4f projection =
            new Matrix4x4f().frustumProjection(-1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 3.0f);

        // Action
        final Vector3Df image = projection.multiply(new Vector3Df(2.0f, -3.0f, 0.0f));

        // Assert
        assertThat(image.epsilonEquals(new Vector3Df(2.0f, -3.0f, -3.0f), EPS)).isTrue();
    }

    @Test
    void given_vectors_when_usedToBuildTransformations_then_theyMatchTheComponentVersions()
    {
        // 1. Arrange
        final Vector3Df v = new Vector3Df(2.0f, -3.0f, 4.0f);

        // Action
        final Matrix4x4f scale = new Matrix4x4f().scale(v);
        final Matrix4x4f translation = new Matrix4x4f().translation(v);
        final Matrix4x4f replaced = scale.withTranslation(v);

        // Assert
        assertThat(scale.multiply(new Vector3Df(1.0f, 1.0f, 1.0f)).epsilonEquals(v, 0.0f)).isTrue();
        assertThat(translation.multiply(new Vector3Df()).epsilonEquals(v, 0.0f)).isTrue();
        assertThat(translation.inverse().multiply(v).epsilonEquals(new Vector3Df(), EPS)).isTrue();
        assertThat(replaced.extractTranslation().epsilonEquals(v, 0.0f)).isTrue();
        assertThat(replaced.withoutTranslation()).isEqualTo(scale);
    }

    @Test
    void given_singularMatrix_when_inverted_then_exceptionIsThrown()
    {
        // 1. Arrange
        final Matrix4x4f flat = new Matrix4x4f().scale(1.0f, 1.0f, 0.0f);

        // Action / Assert
        assertThatThrownBy(flat::invert)
            .isInstanceOf(VSDKFatalException.class)
            .hasMessageContaining("determinant");
    }

    /// The determinants are 1.25e-7, 1e-9 and 1e12
    @ParameterizedTest
    @CsvSource({"0.005", "0.001", "10000"})
    void given_scaleOfAnySize_when_inverted_then_itIsTheInverseScale(float factor)
    {
        // 1. Arrange
        final Matrix4x4f scale = new Matrix4x4f().scale(factor, factor, factor);

        // Action
        final Matrix4x4f inverse = scale.invert();

        // Assert
        for ( int i = 0; i < 3; i++ ) {
            assertThat(inverse.get(i, i) * factor).isCloseTo(1.0f, Offset.offset(1.0e-3f));
        }
        assertThat(inverse.get(3, 3)).isCloseTo(1.0f, Offset.offset(1.0e-3f));
    }

    @Test
    void given_matrix_when_written_then_thereIsALinePerRow()
    {
        // 1. Arrange
        final Matrix4x4f matrix = new Matrix4x4f().withVal(0, 1, 2.5f).withVal(3, 2, -1.0f);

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
        final Matrix4x4f first = new Matrix4x4f().withVal(0, 1, 2.5f).withVal(3, 2, -1.0f);
        final Matrix4x4f second = new Matrix4x4f().withVal(0, 1, 2.5f).withVal(3, 2, -1.0f);

        // Action / Assert
        assertThat(first.hashCode()).isEqualTo(second.hashCode());
        assertThat(first.hashCode()).isNotEqualTo(new Matrix4x4f().hashCode());
        assertThat(first.hashCode()).isNotEqualTo(second.withVal(3, 3, 7.0f).hashCode());
    }

    /// This quaternion takes x to y, y to z and z to x
    @Test
    void given_quaternionAndTranslation_when_converted_then_itHasTheAxesOfTheTurnAndTheTranslation()
    {
        // 1. Arrange
        final Quaternionf turn = new Quaternionf(new Vector3Df(0.5f, 0.5f, 0.5f), 0.5f);

        // Action
        final Matrix4x4f matrix = Matrix4x4f.fromQuaternion(turn, new Vector3Df(5.0f, -2.0f, 1.5f));

        // Assert
        assertThat(matrix.toArrayCopy()).isDeepEqualTo(new float[][] {
            {0.0f, 0.0f, 1.0f, 5.0f},
            {1.0f, 0.0f, 0.0f, -2.0f},
            {0.0f, 1.0f, 0.0f, 1.5f},
            {0.0f, 0.0f, 0.0f, 1.0f}
        });
    }

    @ParameterizedTest
    @MethodSource("unitQuaternions")
    void given_unitQuaternions_when_converted_then_pointsTurnAndThenMove(Quaternionf turn)
    {
        // 1. Arrange
        final Vector3Df translation = new Vector3Df(10.0f, -20.0f, 0.25f);
        final Vector3Df point = new Vector3Df(1.0f, 2.0f, -3.0f);

        // Action
        final Vector3Df moved = Matrix4x4f.fromQuaternion(turn, translation).multiply(point);

        // Assert
        assertThat(moved.epsilonEquals(turn.rotate(point).add(translation), 1.0e-5f)).isTrue();
    }

    private static Stream<Quaternionf> unitQuaternions()
    {
        return Stream.of(
            new Quaternionf(new Vector3Df(0.0f, 0.0f, 0.0f), 1.0f),
            Quaternionf.axisRotation(0.7f, new Vector3Df(1.0f, 0.0f, 0.0f)),
            Quaternionf.axisRotation(-2.1f, new Vector3Df(1.0f, -2.0f, 3.0f)),
            Quaternionf.eulerAnglesRotation(3.0f, -0.4f, 1.2f)
        );
    }

    /// The second quaternion does not have length 1
    @ParameterizedTest
    @CsvSource({"0.1, -0.7, 0.5, 0.5", "1, 2, 3, 4"})
    void given_quaternionAndTranslation_when_converted_then_itIsTheSameAsInTwoSteps(
        double x, double y, double z, double magnitude)
    {
        // 1. Arrange
        final Quaterniond quaternion = new Quaterniond(new Vector3Dd(x, y, z), magnitude);
        final Vector3Df translation = new Vector3Df(0.1f, 0.2f, 0.3f);

        // Action
        final Matrix4x4f inOneStep = Matrix4x4f.fromQuaternion(new Quaternionf(quaternion), translation);
        final Matrix4x4f inTwoSteps = new Matrix4x4f().importFromQuaternion(quaternion).withTranslation(translation);

        // Assert
        assertThat(inOneStep).isEqualTo(inTwoSteps);
        assertThat(inOneStep.extractTranslation()).isEqualTo(translation);
    }

    @Test
    void given_nullQuaternionOrTranslation_when_converted_then_itIsRejected()
    {
        // 1. Arrange
        final Quaternionf turn = new Quaternionf(new Vector3Df(0.0f, 0.0f, 0.0f), 1.0f);
        final Vector3Df translation = new Vector3Df(1.0f, 2.0f, 3.0f);

        // Action / Assert
        assertThatThrownBy(() -> Matrix4x4f.fromQuaternion(null, translation))
            .isInstanceOf(NullPointerException.class);
        assertThatThrownBy(() -> Matrix4x4f.fromQuaternion(turn, null))
            .isInstanceOf(NullPointerException.class);
    }
}
