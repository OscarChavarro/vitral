import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { WrlTransformDecomposition } from "vsdk/toolkit/io/geometry/vrml/WrlTransformDecomposition.js";

class WrlTransformDecompositionTest {
    private static expectMatrixNear(
        a: Matrix4x4d,
        b: Matrix4x4d,
        tolerance: number = WrlTransformDecompositionTest.TOLERANCE,
    ): void {
        for (let row: number = 0; row < 4; row++) {
            for (let column: number = 0; column < 4; column++) {
                expect(
                    JavaMath.abs(a.get(row, column) - b.get(row, column)),
                    String(row + ", " + column),
                ).toBeLessThanOrEqual(tolerance);
            }
        }
    }

    /**
    T x R x SR x S x -SR, as a Transform with its center at the origin
    */
    private static transformOf(
        translation: Vector3Dd,
        angle: number,
        axis: Vector3Dd,
        scale: Vector3Dd,
        scaleAngle: number,
        scaleAxis: Vector3Dd,
    ): Matrix4x4d {
        let sr: Matrix4x4d = new Matrix4x4d().axisRotation(scaleAngle, scaleAxis.normalized());
        return new Matrix4x4d()
            .translation(translation)
            .multiply(new Matrix4x4d().axisRotation(angle, axis.normalized()))
            .multiply(sr)
            .multiply(new Matrix4x4d().scale(scale))
            .multiply(sr.transpose());
    }

    private static readonly TOLERANCE: number = 1e-12;

    public IdentityGivesTheDefaultFields(): void {
        let decomposition: WrlTransformDecomposition = new WrlTransformDecomposition(new Matrix4x4d());
        expect(decomposition.isWritable()).toBe(true);
        expect(decomposition.getRotationAngle()).toEqual(0.0);
        expect(decomposition.getScaleOrientationAngle()).toEqual(0.0);
        expect(decomposition.getScale().x()).toEqual(1.0);
        expect(decomposition.getScale().y()).toEqual(1.0);
        expect(decomposition.getScale().z()).toEqual(1.0);
        expect(decomposition.getTranslation().length()).toEqual(0.0);
    }

    public RotationAndTranslationKeepAUnitScale(): void {
        let map: Matrix4x4d = WrlTransformDecompositionTest.transformOf(
            new Vector3Dd(1, -2, 3),
            2.0,
            new Vector3Dd(1, 2, 3),
            new Vector3Dd(1, 1, 1),
            0,
            new Vector3Dd(0, 0, 1),
        );
        let decomposition: WrlTransformDecomposition = new WrlTransformDecomposition(map);
        expect(decomposition.isWritable()).toBe(true);
        expect(JavaMath.abs(decomposition.getScale().x() - 1.0)).toBeLessThanOrEqual(
            WrlTransformDecompositionTest.TOLERANCE,
        );
        expect(JavaMath.abs(decomposition.getScale().y() - 1.0)).toBeLessThanOrEqual(
            WrlTransformDecompositionTest.TOLERANCE,
        );
        expect(JavaMath.abs(decomposition.getScale().z() - 1.0)).toBeLessThanOrEqual(
            WrlTransformDecompositionTest.TOLERANCE,
        );
        expect(decomposition.getScaleOrientationAngle()).toEqual(0.0);
        expect(JavaMath.abs(decomposition.getRotationAngle() - 2.0)).toBeLessThanOrEqual(
            WrlTransformDecompositionTest.TOLERANCE,
        );
        let axis: Vector3Dd = new Vector3Dd(1, 2, 3).normalized();
        expect(JavaMath.abs(decomposition.getRotationAxis().dotProduct(axis) - 1.0)).toBeLessThanOrEqual(
            WrlTransformDecompositionTest.TOLERANCE,
        );
        WrlTransformDecompositionTest.expectMatrixNear(decomposition.compose(), map);
    }

    public UniformScaleNeedsNoScaleOrientation(): void {
        let map: Matrix4x4d = WrlTransformDecompositionTest.transformOf(
            new Vector3Dd(0, 0, 0),
            0.7,
            new Vector3Dd(0, 1, 0),
            new Vector3Dd(2.5, 2.5, 2.5),
            0,
            new Vector3Dd(0, 0, 1),
        );
        let decomposition: WrlTransformDecomposition = new WrlTransformDecomposition(map);
        expect(decomposition.isWritable()).toBe(true);
        expect(decomposition.getScaleOrientationAngle()).toEqual(0.0);
        expect(JavaMath.abs(decomposition.getScale().x() - 2.5)).toBeLessThanOrEqual(
            WrlTransformDecompositionTest.TOLERANCE,
        );
        WrlTransformDecompositionTest.expectMatrixNear(decomposition.compose(), map);
    }

    public NonUniformScaleAlongRotatedAxes(): void {
        let map: Matrix4x4d = WrlTransformDecompositionTest.transformOf(
            new Vector3Dd(4, 5, -6),
            1.1,
            new Vector3Dd(-1, 0.5, 2),
            new Vector3Dd(0.5, 3, 7),
            0.6,
            new Vector3Dd(2, -1, 1),
        );
        let decomposition: WrlTransformDecomposition = new WrlTransformDecomposition(map);
        expect(decomposition.isWritable()).toBe(true);
        let scales: Float64Array = new Float64Array([
            decomposition.getScale().x(),
            decomposition.getScale().y(),
            decomposition.getScale().z(),
        ]);
        scales.sort();
        expect(JavaMath.abs(scales[0]! - 0.5)).toBeLessThanOrEqual(WrlTransformDecompositionTest.TOLERANCE);
        expect(JavaMath.abs(scales[1]! - 3.0)).toBeLessThanOrEqual(WrlTransformDecompositionTest.TOLERANCE);
        expect(JavaMath.abs(scales[2]! - 7.0)).toBeLessThanOrEqual(WrlTransformDecompositionTest.TOLERANCE);
        WrlTransformDecompositionTest.expectMatrixNear(decomposition.compose(), map);
    }

    public AnyShearWithPositiveDeterminantIsWritable(): void {
        let values: Float64Array[] = [
            new Float64Array([1.0, 0.8, -0.3, 2]),
            new Float64Array([0.1, 2.0, 0.5, 3]),
            new Float64Array([-0.4, 0.2, 0.7, 4]),
            new Float64Array([0, 0, 0, 1]),
        ];
        let map: Matrix4x4d = new Matrix4x4d(values.map((row) => Array.from(row)));
        expect(map.determinant()).toBeGreaterThan(0.0);
        let decomposition: WrlTransformDecomposition = new WrlTransformDecomposition(map);
        expect(decomposition.isWritable()).toBe(true);
        WrlTransformDecompositionTest.expectMatrixNear(decomposition.compose(), map);
    }

    public ReflectionsAndSingularMapsAreNotWritable(): void {
        expect(new WrlTransformDecomposition(new Matrix4x4d().scale(1, -1, 1)).isWritable()).toBe(false);
        expect(new WrlTransformDecomposition(new Matrix4x4d().scale(1, 0, 1)).isWritable()).toBe(false);
    }

    public AxisAndAngleOfRotationsNearAHalfTurn(): void {
        let angles: Float64Array = new Float64Array([0.0, 1e-9, 0.5, Math.PI / 2.0, 3.0, Math.PI - 1e-9, Math.PI]);
        let axes: Vector3Dd[] = [
            new Vector3Dd(1, 0, 0),
            new Vector3Dd(0, 1, 0),
            new Vector3Dd(0, 0, 1),
            new Vector3Dd(1, -2, 2),
        ];
        for (const angle of angles) {
            for (const direction of axes) {
                let rotation: Matrix4x4d = new Matrix4x4d().axisRotation(angle, direction.normalized());
                let axis: Vector3Dd[] = [new Vector3Dd()];
                let recovered: Float64Array = new Float64Array(1);
                WrlTransformDecomposition.axisAngleOf(rotation, axis, recovered);
                expect(recovered[0]).toBeGreaterThanOrEqual(0.0);
                expect(recovered[0]).toBeLessThanOrEqual(Math.PI);
                WrlTransformDecompositionTest.expectMatrixNear(
                    new Matrix4x4d().axisRotation(recovered[0]!, axis[0]!),
                    rotation,
                    1e-9,
                );
            }
        }
    }
}

describe("WrlTransformDecompositionTest", () => {
    it("IdentityGivesTheDefaultFields", () => {
        new WrlTransformDecompositionTest().IdentityGivesTheDefaultFields();
    });
    it("RotationAndTranslationKeepAUnitScale", () => {
        new WrlTransformDecompositionTest().RotationAndTranslationKeepAUnitScale();
    });
    it("UniformScaleNeedsNoScaleOrientation", () => {
        new WrlTransformDecompositionTest().UniformScaleNeedsNoScaleOrientation();
    });
    it("NonUniformScaleAlongRotatedAxes", () => {
        new WrlTransformDecompositionTest().NonUniformScaleAlongRotatedAxes();
    });
    it("AnyShearWithPositiveDeterminantIsWritable", () => {
        new WrlTransformDecompositionTest().AnyShearWithPositiveDeterminantIsWritable();
    });
    it("ReflectionsAndSingularMapsAreNotWritable", () => {
        new WrlTransformDecompositionTest().ReflectionsAndSingularMapsAreNotWritable();
    });
    it("AxisAndAngleOfRotationsNearAHalfTurn", () => {
        new WrlTransformDecompositionTest().AxisAndAngleOfRotationsNearAHalfTurn();
    });
});
