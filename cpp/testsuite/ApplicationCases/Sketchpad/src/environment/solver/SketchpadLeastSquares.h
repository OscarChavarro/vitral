#ifndef __SKETCHPAD_LEAST_SQUARES__
#define __SKETCHPAD_LEAST_SQUARES__

/**
Least squares for one variable: accumulates the rows of `J d = -r` and gives
the smallest change `d` among the best ones, from the eigenvalues of the
normal equations.
*/
class SketchpadLeastSquares {
  public:
    static const int MAXIMUM_SIZE = 7;

  private:
    int size;
    double normal[MAXIMUM_SIZE][MAXIMUM_SIZE];
    double right[MAXIMUM_SIZE];
    double vectors[MAXIMUM_SIZE][MAXIMUM_SIZE];
    bool diagonal;

    void diagonalize();

  public:
    explicit SketchpadLeastSquares(int inSize);
    /// BORROW: `rowRef`: `size` numbers, valid during the call; never deleted here.
    void addRow(const double *rowRef, double residual);
    /**
    Can be called many times, after all the rows are added.
    @param damping 0 for the least squares; a greater one gives a shorter
    change, nearer to the direction where the error falls faster
    @return the rank of the rows
    */
    /// BORROW: `outChangeRef`: `size` numbers, valid during the call; never deleted here.
    int solve(double damping, double *outChangeRef);
};

#endif
