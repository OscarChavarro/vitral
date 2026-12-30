import type { MatrixNxM } from "../../mathCore/linealAlgebra/MatrixNxM.js";
export interface InverseStrategy {
    id(): string;
    inverse(matrix: MatrixNxM): MatrixNxM;
}
