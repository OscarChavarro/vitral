import { describe, expect, it } from "vitest";
import { Matrix3x3d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix3x3d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { MatrixSingularException } from "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixSingularException.js";

const A = new Matrix3x3d(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 10.0);
const V = new Vector3Dd(1.0, -2.0, 3.0);

const expectVector = (v: Vector3Dd, x: number, y: number, z: number): void => {
    expect(v.x() === x).toBe(true);
    expect(v.y() === y).toBe(true);
    expect(v.z() === z).toBe(true);
};

describe("Matrix3x3dTest", () => {
    it("identity zero and diagonal", () => {
        expect(new Matrix3x3d().equals(new Matrix3x3d(1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0))).toBe(true);
        expect(Matrix3x3d.identityMatrix().equals(new Matrix3x3d())).toBe(true);
        expectVector(Matrix3x3d.zeroMatrix().multiply(V), 0.0, 0.0, 0.0);
        expectVector(Matrix3x3d.diagonal(2.0, 3.0, 4.0).multiply(V), 2.0, -6.0, 12.0);
    });

    it("rows and columns", () => {
        expect(A.get(1, 2)).toBe(6.0);
        expect(A.get(2, 1)).toBe(8.0);
        expectVector(A.getRow(1), 4.0, 5.0, 6.0);
        expectVector(A.getColumn(1), 2.0, 5.0, 8.0);
        expect(Matrix3x3d.fromRows(A.getRow(0), A.getRow(1), A.getRow(2)).equals(A)).toBe(true);
        expect(Matrix3x3d.fromColumns(A.getColumn(0), A.getColumn(1), A.getColumn(2)).equals(A)).toBe(true);
    });

    it("with val keeps the original", () => {
        const b = A.withVal(0, 2, -1.0);

        expect(b.get(0, 2)).toBe(-1.0);
        expect(b.get(2, 0)).toBe(7.0);
        expect(A.get(0, 2)).toBe(3.0);
    });

    it("add subtract and scale", () => {
        expect(A.add(A).equals(A.multiply(2.0))).toBe(true);
        expect(A.subtract(A).equals(Matrix3x3d.zeroMatrix())).toBe(true);
    });

    it("multiply vector as column", () => {
        expectVector(A.multiply(V), 6.0, 12.0, 21.0);
    });

    it("multiply composes", () => {
        const b = new Matrix3x3d(0.0, 1.0, 0.0, 0.0, 0.0, 2.0, 1.0, 0.0, 0.0);
        const stepwise = A.multiply(b.multiply(V));

        expectVector(A.multiply(b).multiply(V), stepwise.x(), stepwise.y(), stepwise.z());
        expect(A.multiply(b).equals(b.multiply(A))).toBe(false);
        expect(A.multiply(new Matrix3x3d()).equals(A)).toBe(true);
    });

    it("transpose and determinant", () => {
        expect(A.transpose().equals(new Matrix3x3d(1.0, 4.0, 7.0, 2.0, 5.0, 8.0, 3.0, 6.0, 10.0))).toBe(true);
        expect(A.determinant()).toBe(-3.0);
    });

    it("cross and outer product", () => {
        const w = new Vector3Dd(4.0, 5.0, -6.0);
        const cross = V.crossProduct(w);
        const projected = V.multiply(V.dotProduct(w));

        expectVector(Matrix3x3d.crossProductMatrix(V).multiply(w), cross.x(), cross.y(), cross.z());
        expectVector(Matrix3x3d.outerProduct(V).multiply(w), projected.x(), projected.y(), projected.z());
    });

    it("axis rotation is counterclockwise and normalizes the axis", () => {
        const r = Matrix3x3d.axisRotation(Math.PI / 2.0, new Vector3Dd(0.0, 0.0, 5.0));
        const g = Matrix3x3d.axisRotation(0.7, V);

        expect(r.epsilonEquals(new Matrix3x3d(0.0, -1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0), 1e-15)).toBe(true);
        expect(g.multiply(g.transpose()).epsilonEquals(new Matrix3x3d(), 1e-15)).toBe(true);
        expect(Math.abs(g.determinant() - 1.0)).toBeLessThanOrEqual(1e-15);
        expect(g.multiply(V).subtract(V).length()).toBeLessThan(1e-15);
    });

    it("inverse", () => {
        expect(A.multiply(A.inverse()).epsilonEquals(new Matrix3x3d(), 1e-14)).toBe(true);
        expect(A.inverse().multiply(A).epsilonEquals(new Matrix3x3d(), 1e-14)).toBe(true);
    });

    it("singularity does not depend on the scale", () => {
        const singular = new Matrix3x3d(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0);

        expect(A.multiply(1e-80).isInvertible()).toBe(true);
        expect(singular.multiply(1e80).isInvertible()).toBe(false);
        expect(Matrix3x3d.zeroMatrix().isInvertible()).toBe(false);
        expect(() => singular.inverse()).toThrow(MatrixSingularException);
    });

    it("epsilon equals", () => {
        expect(A.epsilonEquals(A.withVal(1, 1, 5.001), 0.01)).toBe(true);
        expect(A.epsilonEquals(A.withVal(1, 1, 5.1), 0.01)).toBe(false);
    });
});
