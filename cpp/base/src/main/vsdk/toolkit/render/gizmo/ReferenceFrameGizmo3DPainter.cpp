#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo3DPainter.h"

ReferenceFrameGizmo3DPainter::ReferenceFrameGizmo3DPainter()
{
}

void ReferenceFrameGizmo3DPainter::paint(GizmoPrimitiveSink* outRef,
    const ReferenceFrameGizmo* gizmoRef, const Matrix4x4d& cameraRotation)
{
    if ( outRef == nullptr || gizmoRef == nullptr || !gizmoRef->isVisible() ) {
        return;
    }
    for ( int axis = 0; axis < ReferenceFrameGizmo::NUMBER_OF_AXES; axis++ ) {
        Vector3Dd strip[4];
        java::ArrayList<Vector3Dd> list;

        gizmoRef->buildAxisStrip(axis, cameraRotation, strip);
        for ( int i = 0; i < 4; i++ ) {
            list.add(strip[i]);
        }
        outRef->addStrip(list, gizmoRef->getAxisColor(axis), 1.0);
    }
}
