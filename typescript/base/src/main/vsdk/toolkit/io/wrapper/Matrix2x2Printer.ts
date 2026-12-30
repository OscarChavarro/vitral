import { PrintStream } from "../../../../java/io/PrintStream.js";
import { Matrix2x2 } from "../../mathCore/linealAlgebra/Matrix2x2.js";

export class Matrix2x2Printer {
    /// BORROW: `streamRef`: valid during the call
    public static print(matrix: Matrix2x2, streamRef: PrintStream | null): void {
        if (streamRef === null) {
            return;
        }
        streamRef.printf("\t%f %f    %f\n", matrix.get(0, 0), matrix.get(0, 1), matrix.getTranslation(0));
        streamRef.printf("\t%f %f    %f\n", matrix.get(1, 0), matrix.get(1, 1), matrix.getTranslation(1));
    }
}
