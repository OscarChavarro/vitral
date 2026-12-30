package vsdk.toolkit.io.wrapper;

import java.io.PrintStream;
import java.util.Locale;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix2x2;

public final class Matrix2x2Printer {
    private Matrix2x2Printer() {
    }

    /// BORROW: `streamRef`: valid during the call.
    public static void print(Matrix2x2 matrix, PrintStream streamRef) {
        if ( streamRef == null ) {
            return;
        }
        streamRef.printf(Locale.ROOT, "\t%f %f    %f\n", matrix.get(0, 0), matrix.get(0, 1), matrix.getTranslation(0));
        streamRef.printf(Locale.ROOT, "\t%f %f    %f\n", matrix.get(1, 0), matrix.get(1, 1), matrix.getTranslation(1));
    }
}
