import { MatrixNxM } from "../../mathCore/linealAlgebra/MatrixNxM.js";
import { MatrixDimensionMismatchException } from "../../mathCore/linealAlgebra/exceptions/MatrixDimensionMismatchException.js";
import { MatrixNotSquareException } from "../../mathCore/linealAlgebra/exceptions/MatrixNotSquareException.js";
import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";

export class MatrixAlgorithmsSupport {
    private static readonly SINGULARITY_TOLERANCE = 1e-14;

    private constructor() {}
    public static requireNonNull(matrix: MatrixNxM | null): asserts matrix is MatrixNxM {
        if (matrix === null) throw new IllegalArgumentException("matrix cannot be null");
    }
    public static requireSquare(matrix: MatrixNxM | null): asserts matrix is MatrixNxM {
        this.requireNonNull(matrix);
        if (matrix.getNumRows() !== matrix.getNumColumns()) throw new MatrixNotSquareException("Matrix must be square");
    }
    /**
    Largest magnitude of each column, the reference to decide if a pivot of
    that column is zero regardless of the scale of the matrix.
    */
    public static columnScales(values: number[][]): number[] {
        return values[0]!.map((_, column) => values.reduce((scale, row) => Math.max(scale, Math.abs(row[column]!)), 0));
    }
    public static isNullPivot(pivot: number, columnScale: number): boolean {
        return !(Math.abs(pivot) > MatrixAlgorithmsSupport.SINGULARITY_TOLERANCE * columnScale);
    }
    public static toArray(matrix: MatrixNxM): number[][] {
        const values = Array.from({ length: matrix.getNumRows() }, () => new Array<number>(matrix.getNumColumns()));
        for (let i = 0; i < matrix.getNumRows(); i++)
            for (let j = 0; j < matrix.getNumColumns(); j++) values[i]![j] = matrix.getVal(i, j);
        return values;
    }
    public static fromArray(values: number[][] | null): MatrixNxM {
        if (values === null || values.length === 0 || values[0] === undefined || values[0].length === 0)
            throw new MatrixDimensionMismatchException("values cannot be null or empty");
        const columns = values[0].length;
        let result = new MatrixNxM(values.length, columns);
        for (let i = 0; i < values.length; i++) {
            if (values[i] === undefined || values[i]!.length !== columns)
                throw new MatrixDimensionMismatchException("all rows must have the same length");
            for (let j = 0; j < columns; j++) result = result.withVal(i, j, values[i]![j]!);
        }
        return result;
    }
}
