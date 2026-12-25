#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.h"

// Definitions of the constants (needed by C++11 when they are odr-used)
constexpr double RotateGizmo3DPainter::ARC_OPACITY;

RotateGizmo3DPainter::RotateGizmo3DPainter()
{
}

void RotateGizmo3DPainter::paint(GizmoPrimitiveSink* outRef,
                                 const RotateGizmo* gizmoRef)
{
    if ( outRef == nullptr || gizmoRef == nullptr ) {
        return;
    }
    for ( int ring = 0; ring < RotateGizmo::RING_COUNT; ring++ ) {
        ColorRgb color = gizmoRef->getRingColor(ring);
        java::ArrayList<java::ArrayList<Vector3Dd> > strips =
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
