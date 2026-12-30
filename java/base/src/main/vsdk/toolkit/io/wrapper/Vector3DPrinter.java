package vsdk.toolkit.io.wrapper;

import java.io.PrintStream;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Prints the coordinates of a vector, separated by spaces, as
`Double.toString` writes them (the same text in all the ports).
*/
public final class Vector3DPrinter {
    private Vector3DPrinter() {
    }

    /// BORROW: `streamRef`: valid during the call.
    public static void print(Vector3Dd vector, PrintStream streamRef) {
        if ( streamRef == null ) {
            return;
        }
        streamRef.print(Double.toString(vector.x()) + " " +
                     Double.toString(vector.y()) + " " +
                     Double.toString(vector.z()));
    }
}
