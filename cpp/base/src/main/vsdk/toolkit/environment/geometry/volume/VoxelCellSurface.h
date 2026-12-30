//= References:                                                             =
//= [HANS2022] Hansson Soderlund, Herman, Evans, Alex and Akenine-Moller,   =
//=     Tomas. "Ray Tracing of Signed Distance Function Grids", Journal of  =
//=     Computer Graphics Techniques 11(3), 2022.                           =
//=     PDF: doc/references/[HANS2022]_*.pdf                                =

#ifndef __VOXEL_CELL_SURFACE__
#define __VOXEL_CELL_SURFACE__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
The surface inside a cell of a grid of signed distances: the zeros of the
trilinear function of its eight corners, in the coordinates of the cell, from 0
to 1 ([HANS2022], section 2).

Along a ray that function is a cubic polynomial. The interval of the ray in the
cell is divided where the derivative is zero, and the first part whose ends have
different sides has one crossing (figure 4 of the paper).

Departures from the paper:
- The crossing is refined by Newton-Raphson steps, from the linear
  interpolation of the ends (its method NR), but a step that leaves the interval
  known to have the crossing is replaced by its middle. The closed solution of
  the cubic loses its digits when the term of third degree is small, which is
  the usual case: it is zero in the rays parallel to a face.
- The ray may start inside of the solid, and then looks for the exit.
*/
class VoxelCellSurface {
  private:
    static const int MAXIMUM_REFINEMENTS = 50;

    double coefficients[8]; // k in equation 3
    bool inside; // Some corner is inside
    bool outside;

    static double evaluate(const double c[4], double t) { return ((c[3] * t + c[2]) * t + c[1]) * t + c[0]; }
    static double refine(const double c[4], double start, double end);

  public:
    /** @param corners the distances, by x, y and z */
    /// BORROW: `corners`: eight values; valid during the call; never deleted here.
    explicit VoxelCellSurface(const double* corners);

    /** @return true if the corners are on both sides: other cells have no surface */
    bool hasSurface() const { return inside && outside; }
    bool isInside() const { return inside; }

    /** @return the trilinear function (equation 2) */
    double evaluate(const Vector3Dd& p) const;

    /** @return the gradient of the trilinear function (section 3.1), also outside of the cell */
    Vector3Dd gradient(const Vector3Dd& p) const;

    /**
    The first change of side of a ray in the cell.
    @param origin where the ray enters in the cell, or starts
    @param length of the ray in the cell, in units of `direction`
    @param startsInside the side of the ray. If the origin is on the other
    one, the crossing was lost between two cells, and it is at the origin (the
    additional test of section 2)
    @return the position in units of `direction`, or infinite
    */
    double firstCrossing(const Vector3Dd& origin, const Vector3Dd& direction, double length,
        bool startsInside) const;
};

#endif
