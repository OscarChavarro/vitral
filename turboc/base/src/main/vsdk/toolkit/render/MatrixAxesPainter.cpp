#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/MatrixAxesPainter.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb MatrixAxesPainter::X_COLOR(1, 0, 0);
const ColorRgb MatrixAxesPainter::Y_COLOR(0, 1, 0);
const ColorRgb MatrixAxesPainter::Z_COLOR(0, 0, 1);

void MatrixAxesPainter::paint(GizmoPrimitiveSink* outRef, const Matrix4x4d& a)
{
    if ( outRef == NULL ) {
        return;
    }
    Vector3Dd origin(a.get(0, 3), a.get(1, 3), a.get(2, 3));

    addAxis(outRef, a, origin, 0, X_COLOR);
    addAxis(outRef, a, origin, 1, Y_COLOR);
    addAxis(outRef, a, origin, 2, Z_COLOR);
}

void MatrixAxesPainter::addAxis(GizmoPrimitiveSink* outRef, const Matrix4x4d& a,
                                const Vector3Dd& origin, int column,
                                const ColorRgb& color)
{
    Vector3Dd end(origin.x() + a.get(0, column),
        origin.y() + a.get(1, column), origin.z() + a.get(2, column));

    outRef->addSegment(origin, end, color, 1.0, 0.0);
}
