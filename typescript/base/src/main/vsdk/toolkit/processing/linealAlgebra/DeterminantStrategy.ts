import type { MatrixNxM } from "../../mathCore/linealAlgebra/MatrixNxM.js";
export interface DeterminantStrategy {
    id(): string;
    determinant(matrix: MatrixNxM): number;
}
