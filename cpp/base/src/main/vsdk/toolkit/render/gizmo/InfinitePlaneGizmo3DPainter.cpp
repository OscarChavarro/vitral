#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"
#include "vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainter.h"

// Definitions of the constants (needed by C++11 when they are odr-used)
constexpr double InfinitePlaneGizmo3DPainter::LINE_WIDTH;

InfinitePlaneGizmo3DPainter::InfinitePlaneGizmo3DPainter()
{
}

void InfinitePlaneGizmo3DPainter::paint(GizmoPrimitiveSink* outRef,
    const InfinitePlaneGizmo* gizmoRef, Camera* cameraRef)
{
    if ( outRef == nullptr || gizmoRef == nullptr || cameraRef == nullptr ||
         !gizmoRef->isVisible() ) {
        return;
    }
    Vector3Dd corners[4];

    if ( !gizmoRef->buildFrameCorners(cameraRef, corners) ) {
        return;
    }
    // C++ port note: the frame color is a value, never null
    ColorRgb color = gizmoRef->getFrameColor();

    for ( int i = 0; i < 4; i++ ) {
        outRef->addSegment(corners[i], corners[(i + 1) % 4], color, LINE_WIDTH,
                        0.0);
    }
}
