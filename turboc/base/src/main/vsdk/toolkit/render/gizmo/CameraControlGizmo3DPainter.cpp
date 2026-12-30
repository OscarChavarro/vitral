#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const double CameraControlGizmo3DPainter::EDGE_DEPTH_BIAS = -0.0005;

CameraControlGizmo3DPainter::CameraControlGizmo3DPainter()
{
}

RendererConfiguration CameraControlGizmo3DPainter::createPartsQuality()
{
    RendererConfiguration quality;

    quality.setSurfaces(TRUE);
    quality.setWires(FALSE);
    quality.setTexture(FALSE);
    quality.setBumpMap(FALSE);
    quality.setNormals(FALSE);
    quality.setShadingType(RendererConfiguration::SHADING_TYPE_GOURAUD);
    return quality;
}

void CameraControlGizmo3DPainter::paintEdges(GizmoPrimitiveSink* outRef,
    CameraControlGizmo* gizmoRef, double lineWidth)
{
    if ( outRef == NULL || gizmoRef == NULL || !gizmoRef->isVisible() ) {
        return;
    }
    ColorRgb lineColor = gizmoRef->getLineColor();

    for ( int p = 0; p < CameraControlGizmo::NUMBER_OF_PARTS; p++ ) {
        ArrayList<float> positions = gizmoRef->getEdgeSegments(p);

        for ( long i = 0; i + 5 < positions.size(); i += 6 ) {
            outRef->addSegment(
                Vector3Dd(positions.get(i), positions.get(i + 1),
                          positions.get(i + 2)),
                Vector3Dd(positions.get(i + 3), positions.get(i + 4),
                          positions.get(i + 5)),
                lineColor, lineWidth, EDGE_DEPTH_BIAS);
        }
    }
}
