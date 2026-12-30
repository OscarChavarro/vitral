import { Double } from "../../../../../java/lang/Double.js";
import type { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { CsgExactTransform } from "./CsgExactTransform.js";

// Exact sufficient conversion of a local oriented plane to world coefficients.
// Returns false when any binary64 intermediate is not exactly representable.
export class CsgExactPlane {
    /// BORROW: `localRef`, `resultRef`: valid during the call
    public static world(localRef: readonly number[] | null, forward: Matrix4x4d, resultRef: number[] | null): boolean {
        if (localRef === null || resultRef === null) return false;
        for (let i = 0; i < 4; ++i) if (!Double.isFinite(localRef[i]!)) return false;
        if (localRef[0] === 0 && localRef[1] === 0 && localRef[2] === 0) return false;
        const inverse: number[][] = [
            [0, 0, 0, 0],
            [0, 0, 0, 0],
            [0, 0, 0, 0],
            [0, 0, 0, 0],
        ];
        if (!CsgExactTransform.inverseNumerator(forward, inverse)) return false;
        const candidate: number[] = [0, 0, 0, 0];
        const holder: number[] = [0];
        for (let i = 0; i < 4; ++i) {
            const column: number[] = [inverse[0]![i]!, inverse[1]![i]!, inverse[2]![i]!, inverse[3]![i]!];
            if (!CsgExactTransform.exactSum(column, localRef, 4, holder)) return false;
            candidate[i] = holder[0]!;
        }
        const sign = inverse[3]![3]! < 0 ? -1 : 1;
        for (let i = 0; i < 4; ++i) resultRef[i] = sign * candidate[i]!;
        return true;
    }
}
