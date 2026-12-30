import { MatrixNxM } from "../../mathCore/linealAlgebra/MatrixNxM.js";
import { MatrixSingularException } from "../../mathCore/linealAlgebra/exceptions/MatrixSingularException.js";
import type { DeterminantStrategy } from "./DeterminantStrategy.js";
import type { InverseStrategy } from "./InverseStrategy.js";
import { MatrixAlgorithmsSupport } from "./MatrixAlgorithmsSupport.js";

export class LuDecomposition {
    public constructor(
        private readonly factors: number[][],
        private readonly pivots: number[],
        private readonly pivotSign: number,
    ) {}

    public getFactors(): number[][] {
        return this.factors;
    }

    public getPivots(): number[] {
        return this.pivots;
    }

    public getPivotSign(): number {
        return this.pivotSign;
    }
}
export class LuCpuStrategy implements DeterminantStrategy, InverseStrategy {
    public id(): string {
        return "lu-cpu";
    }
    public determinant(matrix: MatrixNxM): number {
        MatrixAlgorithmsSupport.requireSquare(matrix);
        /// OWN: released at the end of this function
        const decomposition = this.decompose(MatrixAlgorithmsSupport.toArray(matrix));
        if (decomposition === null) return 0;
        let determinant = decomposition.getPivotSign();
        for (let i = 0; i < decomposition.getFactors().length; i++) determinant *= decomposition.getFactors()[i]![i]!;
        return determinant;
    }
    public inverse(matrix: MatrixNxM): MatrixNxM {
        MatrixAlgorithmsSupport.requireSquare(matrix);
        /// OWN: released at the end of this function
        const decomposition = this.decompose(MatrixAlgorithmsSupport.toArray(matrix));
        if (decomposition === null) throw new MatrixSingularException("Matrix is singular during LU decomposition");
        const n = decomposition.getFactors().length;
        const inverse = Array.from({ length: n }, () => new Array<number>(n).fill(0));
        for (let column = 0; column < n; column++) {
            const e = new Array<number>(n).fill(0);
            e[column] = 1;
            const x = this.solve(decomposition, e);
            for (let row = 0; row < n; row++) inverse[row]![column] = x[row]!;
        }
        return MatrixAlgorithmsSupport.fromArray(inverse);
    }
    /** @return the decomposition, or null if the matrix is singular */
    /// OWN (return): new object; the caller owns it
    private decompose(source: number[][]): LuDecomposition | null {
        const n = source.length,
            scales = MatrixAlgorithmsSupport.columnScales(source),
            lu = source.map((row) => row.slice()),
            piv = Array.from({ length: n }, (_, i) => i);
        let pivotSign = 1;
        for (let k = 0; k < n; k++) {
            let p = k,
                max = Math.abs(lu[k]![k]!);
            for (let i = k + 1; i < n; i++)
                if (Math.abs(lu[i]![k]!) > max) {
                    max = Math.abs(lu[i]![k]!);
                    p = i;
                }
            if (MatrixAlgorithmsSupport.isNullPivot(max, scales[k]!)) return null;
            if (p !== k) {
                [lu[p], lu[k]] = [lu[k]!, lu[p]!];
                [piv[p], piv[k]] = [piv[k]!, piv[p]!];
                pivotSign = -pivotSign;
            }
            for (let i = k + 1; i < n; i++) {
                lu[i]![k]! /= lu[k]![k]!;
                for (let j = k + 1; j < n; j++) lu[i]![j]! -= lu[i]![k]! * lu[k]![j]!;
            }
        }
        return new LuDecomposition(lu, piv, pivotSign);
    }
    /// BORROW: `decompositionRef`: valid during the call
    private solve(decompositionRef: LuDecomposition, b: number[]): number[] {
        const n = decompositionRef.getFactors().length,
            x = Array.from({ length: n }, (_, i) => b[decompositionRef.getPivots()[i]!]!);
        for (let i = 0; i < n; i++) for (let j = 0; j < i; j++) x[i]! -= decompositionRef.getFactors()[i]![j]! * x[j]!;
        for (let i = n - 1; i >= 0; i--) {
            for (let j = i + 1; j < n; j++) x[i]! -= decompositionRef.getFactors()[i]![j]! * x[j]!;
            x[i]! /= decompositionRef.getFactors()[i]![i]!;
        }
        return x;
    }
}
