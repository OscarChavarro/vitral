#ifndef __MATRIX_AXES_PAINTER__
#define __MATRIX_AXES_PAINTER__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class GizmoPrimitiveSink;
class Matrix4x4d;
class Vector3Dd;

/**
Presentation of a transformation matrix, shared by every adapter that draws
it: the images of its three unit axes, from its translation, as one pixel
wide segments in `X_COLOR`, `Y_COLOR` and `Z_COLOR`.

C++ counterpart of Java's `vsdk.toolkit.render.MatrixAxesPainter`.
*/
class MatrixAxesPainter {
public:
    static const ColorRgb X_COLOR;
    static const ColorRgb Y_COLOR;
    static const ColorRgb Z_COLOR;

    /**
    Adds the segments of the x, y and z axes, in that order.
    @param outRef sink receiving the segments
    @param a the matrix
    */
    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void paint(GizmoPrimitiveSink* outRef, const Matrix4x4d& a);

private:
    MatrixAxesPainter();

    /// BORROW: `outRef`: valid during the call; never deleted here.
    static void addAxis(GizmoPrimitiveSink* outRef, const Matrix4x4d& a,
                        const Vector3Dd& origin, int column,
                        const ColorRgb& color);
};

#endif
