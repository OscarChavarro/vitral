package vsdk.toolkit.processing.linealAlgebra;

import vsdk.toolkit.mathCore.linealAlgebra.MatrixNxM;

public interface DeterminantStrategy
{
    String id();

    double determinant(MatrixNxM matrix);
}
