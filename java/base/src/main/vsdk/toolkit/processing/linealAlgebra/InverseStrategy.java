package vsdk.toolkit.processing.linealAlgebra;

import vsdk.toolkit.mathCore.linealAlgebra.MatrixNxM;

public interface InverseStrategy
{
    String id();

    MatrixNxM inverse(MatrixNxM matrix);
}
