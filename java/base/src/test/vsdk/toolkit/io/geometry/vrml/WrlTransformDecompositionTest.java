package vsdk.toolkit.io.geometry.vrml;

import java.util.Arrays;
import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

class WrlTransformDecompositionTest
{
    private static void expectMatrixNear(Matrix4x4d a, Matrix4x4d b)
    {
        expectMatrixNear(a, b, TOLERANCE);
    }

    private static void expectMatrixNear(Matrix4x4d a, Matrix4x4d b, double tolerance)
    {
        for ( int row = 0; row < 4; row++ ) {
            for ( int column = 0; column < 4; column++ ) {
                assertThat(a.get(row, column)).as(String.valueOf(row + ", " + column)).isCloseTo(b.get(row, column), within(tolerance));
            }
        }
    }

    /**
    T x R x SR x S x -SR, as a Transform with its center at the origin
    */
    private static Matrix4x4d transformOf(Vector3Dd translation, double angle, Vector3Dd axis, Vector3Dd scale, double scaleAngle, Vector3Dd scaleAxis)
    {
        Matrix4x4d sr = new Matrix4x4d().axisRotation(scaleAngle, scaleAxis.normalized());
        return new Matrix4x4d().translation(translation)
            .multiply(new Matrix4x4d().axisRotation(angle, axis.normalized()))
            .multiply(sr)
            .multiply(new Matrix4x4d().scale(scale))
            .multiply(sr.transpose());
    }

    private static final double TOLERANCE = 1e-12;

    @Test
    void IdentityGivesTheDefaultFields()
    {
        WrlTransformDecomposition decomposition = new WrlTransformDecomposition((new Matrix4x4d()));
        assertThat(decomposition.isWritable()).isTrue();
        assertThat(decomposition.getRotationAngle()).isEqualTo(0.0);
        assertThat(decomposition.getScaleOrientationAngle()).isEqualTo(0.0);
        assertThat(decomposition.getScale().x()).isEqualTo(1.0);
        assertThat(decomposition.getScale().y()).isEqualTo(1.0);
        assertThat(decomposition.getScale().z()).isEqualTo(1.0);
        assertThat(decomposition.getTranslation().length()).isEqualTo(0.0);
    }

    @Test
    void RotationAndTranslationKeepAUnitScale()
    {
        Matrix4x4d map = transformOf(new Vector3Dd(1, -2, 3), 2.0, new Vector3Dd(1, 2, 3), new Vector3Dd(1, 1, 1), 0, new Vector3Dd(0, 0, 1));
        WrlTransformDecomposition decomposition = new WrlTransformDecomposition(map);
        assertThat(decomposition.isWritable()).isTrue();
        assertThat(decomposition.getScale().x()).isCloseTo(1.0, within(TOLERANCE));
        assertThat(decomposition.getScale().y()).isCloseTo(1.0, within(TOLERANCE));
        assertThat(decomposition.getScale().z()).isCloseTo(1.0, within(TOLERANCE));
        assertThat(decomposition.getScaleOrientationAngle()).isEqualTo(0.0);
        assertThat(decomposition.getRotationAngle()).isCloseTo(2.0, within(TOLERANCE));
        Vector3Dd axis = new Vector3Dd(1, 2, 3).normalized();
        assertThat(decomposition.getRotationAxis().dotProduct(axis)).isCloseTo(1.0, within(TOLERANCE));
        expectMatrixNear(decomposition.compose(), map);
    }

    @Test
    void UniformScaleNeedsNoScaleOrientation()
    {
        Matrix4x4d map = transformOf(new Vector3Dd(0, 0, 0), 0.7, new Vector3Dd(0, 1, 0), new Vector3Dd(2.5, 2.5, 2.5), 0,
            new Vector3Dd(0, 0, 1));
        WrlTransformDecomposition decomposition = new WrlTransformDecomposition(map);
        assertThat(decomposition.isWritable()).isTrue();
        assertThat(decomposition.getScaleOrientationAngle()).isEqualTo(0.0);
        assertThat(decomposition.getScale().x()).isCloseTo(2.5, within(TOLERANCE));
        expectMatrixNear(decomposition.compose(), map);
    }

    @Test
    void NonUniformScaleAlongRotatedAxes()
    {
        Matrix4x4d map = transformOf(new Vector3Dd(4, 5, -6), 1.1, new Vector3Dd(-1, 0.5, 2), new Vector3Dd(0.5, 3, 7), 0.6,
            new Vector3Dd(2, -1, 1));
        WrlTransformDecomposition decomposition = new WrlTransformDecomposition(map);
        assertThat(decomposition.isWritable()).isTrue();
        double[] scales = { decomposition.getScale().x(), decomposition.getScale().y(), decomposition.getScale().z() };
        Arrays.sort(scales);
        assertThat(scales[0]).isCloseTo(0.5, within(TOLERANCE));
        assertThat(scales[1]).isCloseTo(3.0, within(TOLERANCE));
        assertThat(scales[2]).isCloseTo(7.0, within(TOLERANCE));
        expectMatrixNear(decomposition.compose(), map);
    }

    @Test
    void AnyShearWithPositiveDeterminantIsWritable()
    {
        double[][] values = {
            { 1.0, 0.8, -0.3, 2 },
            { 0.1, 2.0, 0.5, 3 },
            { -0.4, 0.2, 0.7, 4 },
            { 0, 0, 0, 1 }
        };
        Matrix4x4d map = new Matrix4x4d(values);
        assertThat(map.determinant()).isGreaterThan(0.0);
        WrlTransformDecomposition decomposition = new WrlTransformDecomposition(map);
        assertThat(decomposition.isWritable()).isTrue();
        expectMatrixNear(decomposition.compose(), map);
    }

    @Test
    void ReflectionsAndSingularMapsAreNotWritable()
    {
        assertThat(new WrlTransformDecomposition(new Matrix4x4d().scale(1, -1, 1)).isWritable()).isFalse();
        assertThat(new WrlTransformDecomposition(new Matrix4x4d().scale(1, 0, 1)).isWritable()).isFalse();
    }

    @Test
    void AxisAndAngleOfRotationsNearAHalfTurn()
    {
        double[] angles = { 0.0, 1e-9, 0.5, Math.PI / 2.0, 3.0, Math.PI - 1e-9, Math.PI };
        Vector3Dd[] axes = { new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1), new Vector3Dd(1, -2, 2) };
        for ( double angle : angles ) {
            for ( Vector3Dd direction : axes ) {
                Matrix4x4d rotation = new Matrix4x4d().axisRotation(angle, direction.normalized());
                Vector3Dd[] axis = {new Vector3Dd()};
                double[] recovered = new double[1];
                WrlTransformDecomposition.axisAngleOf(rotation, axis, recovered);
                assertThat(recovered[0]).isGreaterThanOrEqualTo(0.0);
                assertThat(recovered[0]).isLessThanOrEqualTo(Math.PI);
                expectMatrixNear(new Matrix4x4d().axisRotation(recovered[0], axis[0]), rotation, 1e-9);
            }
        }
    }
}
