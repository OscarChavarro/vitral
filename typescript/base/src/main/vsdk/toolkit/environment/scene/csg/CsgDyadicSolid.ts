import { Double } from "../../../../../java/lang/Double.js";
import type { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { CsgDyadic } from "./CsgDyadic.js";
import { CsgDyadicTransform } from "./CsgDyadicTransform.js";

// Exact sufficient certificates; failure never establishes non-equivalence.
export class CsgDyadicSolid {
    private static square(n: number): CsgDyadic[][] {
        const result: CsgDyadic[][] = new Array<CsgDyadic[]>(n);
        for (let i = 0; i < n; i++) result[i] = CsgDyadic.newArray(n);
        return result;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private static proportional(aRef: readonly CsgDyadic[], bRef: readonly CsgDyadic[], count: number): boolean {
        let pivot = -1;
        for (let i = 0; i < count; ++i)
            if (aRef[i]!.getSign() || bRef[i]!.getSign()) {
                pivot = i;
                break;
            }
        if (pivot < 0 || !aRef[pivot]!.getSign() || aRef[pivot]!.getSign() !== bRef[pivot]!.getSign()) return false;
        for (let i = 0; i < count; ++i) {
            const x = new CsgDyadic();
            const y = new CsgDyadic();
            if (
                !CsgDyadic.multiply(aRef[i]!, bRef[pivot]!, x) ||
                !CsgDyadic.multiply(bRef[i]!, aRef[pivot]!, y) ||
                !x.equals(y)
            )
                return false;
        }
        return true;
    }

    /// BORROW: `localRef`, `resultRef`: valid during the call
    private static planeWorld(
        localRef: readonly number[] | null,
        forward: Matrix4x4d,
        resultRef: CsgDyadic[] | null,
    ): boolean {
        if (localRef === null || resultRef === null || (localRef[0] === 0 && localRef[1] === 0 && localRef[2] === 0))
            return false;
        const input = CsgDyadic.newArray(4);
        const inverse = CsgDyadicSolid.square(4);
        const candidate = CsgDyadic.newArray(4);
        for (let i = 0; i < 4; ++i) if (!CsgDyadic.fromDouble(localRef[i]!, input[i]!)) return false;
        if (!CsgDyadicTransform.inverseNumerator(forward, inverse)) return false;
        for (let i = 0; i < 4; ++i) {
            const column = CsgDyadic.newArray(4);
            for (let j = 0; j < 4; ++j) column[j]!.assign(inverse[j]![i]!);
            if (!CsgDyadicTransform.dot(column, input, 4, candidate[i]!)) return false;
            if (inverse[3]![3]!.getSign() < 0) candidate[i]!.negate();
        }
        for (let i = 0; i < 4; ++i) resultRef[i]!.assign(candidate[i]!);
        return true;
    }

    /// BORROW: `localRef`, `resultRef`: valid during the call
    private static quadricLocal(localRef: readonly number[] | null, resultRef: CsgDyadic[] | null): boolean {
        if (localRef === null || resultRef === null) return false;
        const candidate = CsgDyadic.newArray(10);
        for (let i = 0; i < 10; ++i) if (!CsgDyadic.fromDouble(localRef[i]!, candidate[i]!)) return false;
        for (let i = 0; i < 10; ++i) resultRef[i]!.assign(candidate[i]!);
        return true;
    }

    /// BORROW: `localRef`, `resultRef`: valid during the call
    private static quadricWorld(
        localRef: readonly CsgDyadic[] | null,
        forward: Matrix4x4d,
        resultRef: CsgDyadic[] | null,
    ): boolean {
        if (localRef === null || resultRef === null) return false;
        const inverse = CsgDyadicSolid.square(4);
        if (!CsgDyadicTransform.inverseNumerator(forward, inverse)) return false;
        // Use twice the homogeneous coefficient matrix, avoiding any division.
        const q = CsgDyadicSolid.square(4);
        const intermediate = CsgDyadicSolid.square(4);
        const world = CsgDyadicSolid.square(4);
        for (let i = 0; i < 3; ++i) if (!CsgDyadic.add(localRef[i]!, localRef[i]!, q[i]![i]!)) return false;
        if (!CsgDyadic.add(localRef[9]!, localRef[9]!, q[3]![3]!)) return false;
        const row: number[] = [0, 0, 1, 0, 1, 2];
        const col: number[] = [1, 2, 2, 3, 3, 3];
        for (let i = 0; i < 6; ++i) {
            q[col[i]!]![row[i]!]!.assign(localRef[3 + i]!);
            q[row[i]!]![col[i]!]!.assign(q[col[i]!]![row[i]!]!);
        }
        for (let i = 0; i < 4; ++i)
            for (let j = 0; j < 4; ++j) {
                const column = CsgDyadic.newArray(4);
                for (let k = 0; k < 4; ++k) column[k]!.assign(inverse[k]![j]!);
                if (!CsgDyadicTransform.dot(q[i]!, column, 4, intermediate[i]![j]!)) return false;
            }
        for (let i = 0; i < 4; ++i)
            for (let j = 0; j < 4; ++j) {
                const column = CsgDyadic.newArray(4);
                const values = CsgDyadic.newArray(4);
                for (let k = 0; k < 4; ++k) {
                    column[k]!.assign(inverse[k]![i]!);
                    values[k]!.assign(intermediate[k]![j]!);
                }
                if (!CsgDyadicTransform.dot(column, values, 4, world[i]![j]!)) return false;
            }
        resultRef[0]!.assign(world[0]![0]!);
        resultRef[1]!.assign(world[1]![1]!);
        resultRef[2]!.assign(world[2]![2]!);
        for (let i = 0; i < 6; ++i) resultRef[3 + i]!.assign(world[row[i]!]![col[i]!]!);
        resultRef[9]!.assign(world[3]![3]!);
        return true;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    public static samePlanes(
        aRef: readonly number[] | null,
        pa: Matrix4x4d,
        bRef: readonly number[] | null,
        pb: Matrix4x4d,
    ): boolean {
        const x = CsgDyadic.newArray(4);
        const y = CsgDyadic.newArray(4);
        return (
            CsgDyadicSolid.planeWorld(aRef, pa, x) &&
            CsgDyadicSolid.planeWorld(bRef, pb, y) &&
            CsgDyadicSolid.proportional(x, y, 4)
        );
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    public static sameQuadrics(
        aRef: readonly number[] | null,
        pa: Matrix4x4d,
        bRef: readonly number[] | null,
        pb: Matrix4x4d,
    ): boolean {
        const qa = CsgDyadic.newArray(10);
        const qb = CsgDyadic.newArray(10);
        const x = CsgDyadic.newArray(10);
        const y = CsgDyadic.newArray(10);
        return (
            CsgDyadicSolid.quadricLocal(aRef, qa) &&
            CsgDyadicSolid.quadricLocal(bRef, qb) &&
            CsgDyadicSolid.quadricWorld(qa, pa, x) &&
            CsgDyadicSolid.quadricWorld(qb, pb, y) &&
            CsgDyadicSolid.proportional(x, y, 10)
        );
    }

    /// BORROW: `qRef`: valid during the call
    public static sphereQuadric(
        radius: number,
        ps: Matrix4x4d,
        qRef: readonly number[] | null,
        pq: Matrix4x4d,
    ): boolean {
        if (!Double.isFinite(radius) || radius <= 0) return false;
        const local = CsgDyadic.newArray(10);
        const quadric = CsgDyadic.newArray(10);
        const x = CsgDyadic.newArray(10);
        const y = CsgDyadic.newArray(10);
        const r = new CsgDyadic();
        if (!CsgDyadic.fromDouble(1, local[0]!) || !CsgDyadic.fromDouble(radius, r)) return false;
        local[2]!.assign(local[0]!);
        local[1]!.assign(local[2]!);
        if (!CsgDyadic.multiply(r, r, local[9]!)) return false;
        local[9]!.negate();
        return (
            CsgDyadicSolid.quadricLocal(qRef, quadric) &&
            CsgDyadicSolid.quadricWorld(local, ps, x) &&
            CsgDyadicSolid.quadricWorld(quadric, pq, y) &&
            CsgDyadicSolid.proportional(x, y, 10)
        );
    }

    public static sameEllipsoids(ra: number, pa: Matrix4x4d, rb: number, pb: Matrix4x4d): boolean {
        if (!Double.isFinite(ra) || !Double.isFinite(rb) || ra <= 0 || rb <= 0) return false;
        for (let i = 0; i < 3; ++i) if (pa.get(i, 3) !== pb.get(i, 3)) return false;
        const rA = new CsgDyadic();
        const rB = new CsgDyadic();
        const x = CsgDyadicSolid.square(3);
        const y = CsgDyadicSolid.square(3);
        if (!CsgDyadic.fromDouble(ra, rA) || !CsgDyadic.fromDouble(rb, rB)) return false;
        for (let i = 0; i < 3; ++i)
            for (let j = 0; j < 3; ++j) {
                const a = new CsgDyadic();
                const b = new CsgDyadic();
                if (
                    !CsgDyadic.fromDouble(pa.get(i, j), a) ||
                    !CsgDyadic.fromDouble(pb.get(i, j), b) ||
                    !CsgDyadic.multiply(a, rA, x[i]![j]!) ||
                    !CsgDyadic.multiply(b, rB, y[i]![j]!)
                )
                    return false;
            }
        for (let i = 0; i < 3; ++i)
            for (let j = i; j < 3; ++j) {
                const a = new CsgDyadic();
                const b = new CsgDyadic();
                if (
                    !CsgDyadicTransform.dot(x[i]!, x[j]!, 3, a) ||
                    !CsgDyadicTransform.dot(y[i]!, y[j]!, 3, b) ||
                    !a.equals(b)
                )
                    return false;
            }
        return true;
    }
}
