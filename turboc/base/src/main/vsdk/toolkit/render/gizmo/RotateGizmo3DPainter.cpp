#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.h"

const double RotateGizmo3DPainter::ARC_OPACITY = 0.35;

RotateGizmo3DPainter::RotateGizmo3DPainter()
{
}

void RotateGizmo3DPainter::paint(GizmoPrimitiveSink* outRef,
                                 const RotateGizmo* gizmoRef)
{
    if ( outRef == NULL || gizmoRef == NULL ) {
        return;
    }
    for ( int ring = 0; ring < RotateGizmo::RING_COUNT; ring++ ) {
        ColorRgb color = gizmoRef->getRingColor(ring);
        ArrayList<ArrayList<Vector3Dd> > strips =
            gizmoRef->buildRingStrips(ring);

        for ( long i = 0; i < strips.size(); i++ ) {
            outRef->addStrip(strips.get(i), color, 1.0);
        }
    }
    outRef->addStrip(gizmoRef->buildCameraRingStrip(), gizmoRef->getCameraRingColor(),
                  1.0);

    //- Translucent arc ---------------------------------------------------
    outRef->addFanAsPolygon(gizmoRef->buildArcFan(), gizmoRef->getArcColor(),
                         ARC_OPACITY);
}
