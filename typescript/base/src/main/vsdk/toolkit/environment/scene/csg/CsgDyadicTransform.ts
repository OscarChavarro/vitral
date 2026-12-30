import type { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { CsgDyadic } from "./CsgDyadic.js";

// Exact homogeneous inverse numerator; no intermediate binary64 rounding.
export class CsgDyadicTransform {
    /// BORROW: `aRef`, `bRef`: valid during the call
    public static dot(
        aRef: readonly CsgDyadic[] | null,
        bRef: readonly CsgDyadic[] | null,
        count: number,
        result: CsgDyadic,
    ): boolean {
        if (aRef === null || bRef === null || count <= 0 || count > 4) return false;
        const sum = new CsgDyadic();
        for (let i = 0; i < count; ++i) {
            const product = new CsgDyadic();
            const next = new CsgDyadic();
            if (!CsgDyadic.multiply(aRef[i]!, bRef[i]!, product) || !CsgDyadic.add(sum, product, next)) return false;
            sum.assign(next);
        }
        result.assign(sum);
        return true;
    }

    /// BORROW: `resultRef`: valid during the call
    public static inverseNumerator(forward: Matrix4x4d, resultRef: CsgDyadic[][] | null): boolean {
        if (
            resultRef === null ||
            forward.get(3, 0) !== 0 ||
            forward.get(3, 1) !== 0 ||
            forward.get(3, 2) !== 0 ||
            forward.get(3, 3) !== 1
        )
            return false;
        const matrix: CsgDyadic[][] = [CsgDyadic.newArray(3), CsgDyadic.newArray(3), CsgDyadic.newArray(3)];
        const translation: CsgDyadic[] = CsgDyadic.newArray(3);
        const cofactors: CsgDyadic[][] = [CsgDyadic.newArray(3), CsgDyadic.newArray(3), CsgDyadic.newArray(3)];
        const candidate: CsgDyadic[][] = [
            CsgDyadic.newArray(4),
            CsgDyadic.newArray(4),
            CsgDyadic.newArray(4),
            CsgDyadic.newArray(4),
        ];
        for (let i = 0; i < 3; ++i) {
            if (!CsgDyadic.fromDouble(-forward.get(i, 3), translation[i]!)) return false;
            for (let j = 0; j < 3; ++j) if (!CsgDyadic.fromDouble(forward.get(i, j), matrix[i]![j]!)) return false;
        }
        for (let i = 0; i < 3; ++i)
            for (let j = 0; j < 3; ++j) {
                const r = (i + 1) % 3;
                const s = (i + 2) % 3;
                const c = (j + 1) % 3;
                const d = (j + 2) % 3;
                const first = new CsgDyadic();
                const second = new CsgDyadic();
                if (
                    !CsgDyadic.multiply(matrix[r]![c]!, matrix[s]![d]!, first) ||
                    !CsgDyadic.multiply(matrix[r]![d]!, matrix[s]![c]!, second) ||
                    !CsgDyadic.subtract(first, second, cofactors[i]![j]!)
                )
                    return false;
            }
        const determinant = new CsgDyadic();
        if (!CsgDyadicTransform.dot(matrix[0]!, cofactors[0]!, 3, determinant) || determinant.getSign() === 0)
            return false;
        for (let i = 0; i < 3; ++i) {
            for (let j = 0; j < 3; ++j) candidate[i]![j]!.assign(cofactors[j]![i]!);
            if (!CsgDyadicTransform.dot(candidate[i]!, translation, 3, candidate[i]![3]!)) return false;
        }
        candidate[3]![3]!.assign(determinant);
        for (let i = 0; i < 4; ++i) for (let j = 0; j < 4; ++j) resultRef[i]![j]!.assign(candidate[i]![j]!);
        return true;
    }
}
