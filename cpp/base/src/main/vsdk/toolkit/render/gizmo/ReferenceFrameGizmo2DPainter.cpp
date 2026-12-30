#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/gui/viewport/ViewportElementScaler.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DProjector.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainter.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo3DPainter.h"

ReferenceFrameGizmo2DPainter::ReferenceFrameGizmo2DPainter()
{
}

Matrix4x4d ReferenceFrameGizmo2DPainter::calculateAreaProjection(
    const ReferenceFrameGizmo* gizmoRef, int viewportWidth, int viewportHeight)
{
    double sx = (double)gizmoRef->getSizeInPixels() / viewportWidth;
    double sy = (double)gizmoRef->getSizeInPixels() / viewportHeight;

    return Matrix4x4d::identityMatrix()
        .withVal(0, 0, sx).withVal(0, 3, sx - 1.0)
        .withVal(1, 1, sy).withVal(1, 3, sy - 1.0);
}

void ReferenceFrameGizmo2DPainter::paint(Gizmo2DDrawList* outRef,
    const ReferenceFrameGizmo* gizmoRef, const Matrix4x4d& cameraRotation,
    int viewportWidth, int viewportHeight,
    const ViewportElementScaler* scalerRef)
{
    if ( outRef == nullptr || gizmoRef == nullptr ) {
        return;
    }
    Gizmo2DProjector projector(
        calculateAreaProjection(gizmoRef, viewportWidth, viewportHeight),
        viewportWidth, viewportHeight, outRef);

    ReferenceFrameGizmo3DPainter::paint(&projector, gizmoRef, cameraRotation);
    paintLabels(outRef, gizmoRef, cameraRotation, viewportHeight, scalerRef);
}

void ReferenceFrameGizmo2DPainter::paintLabels(Gizmo2DDrawList* outRef,
    const ReferenceFrameGizmo* gizmoRef, const Matrix4x4d& cameraRotation,
    int viewportHeight, const ViewportElementScaler* scalerRef)
{
    if ( outRef == nullptr || gizmoRef == nullptr || !gizmoRef->isVisible() ) {
        return;
    }
    Matrix4x4d orientation = gizmoRef->estimateOrientation(cameraRotation);
    int size = gizmoRef->getSizeInPixels();
    int fontSize = scalerRef->scaleSize(BASE_LABEL_FONT_SIZE);

    for ( int axis = 0; axis < ReferenceFrameGizmo::NUMBER_OF_AXES; axis++ ) {
        Vector3Dd p = orientation.multiply(gizmoRef->getLabelPosition(axis));
        // Canonical space [-1, 1] covers the area of the gizmo
        outRef->addOverlayLabel((p.x() + 1) * size / 2,
            viewportHeight - (p.y() + 1) * size / 2,
            gizmoRef->getAxisLabel(axis), gizmoRef->getAxisColor(axis), fontSize,
            Gizmo2DDrawList::Alignment::LOWER_LEFT);
    }
}
