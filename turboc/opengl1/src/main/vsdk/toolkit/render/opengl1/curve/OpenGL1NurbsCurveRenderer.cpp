#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/render/ParametricCurvePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MinMaxRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1SelectionCornersRenderer.h"
#include "vsdk/toolkit/render/opengl1/curve/OpenGL1NurbsCurveRenderer.h"

void OpenGL1NurbsCurveRenderer::draw(NurbsCurve* curve, Camera* camera,
    const RendererConfiguration* quality, const Matrix4x4d& localTransform)
{
    if ( curve == NULL || camera == NULL || quality == NULL ) {
        return;
    }
    Matrix4x4d mvp = camera->calculateProjectionMatrix().multiply(localTransform);
    Gizmo3DDrawList lines;
    /// OWN: deleted in this function.
    Calligraphic3DBuffer* segments = curve->exportToCalligraphic3DBuffer();

    for ( int i = 0; i < segments->getNumLines(); i++ ) {
        Vector3Dd ends[2];
        segments->get3DLine(i, ends);
        lines.addSegment(ends[0], ends[1], quality->getWireColor(),
            ParametricCurvePainter::LINE_WIDTH, 0.0);
    }
    delete segments;
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    OpenGL1LineRenderer::drawLineList(mvp, lines);
    if ( quality->isBoundingVolumeSet() ) {
        OpenGL1MinMaxRenderer::draw(curve, camera, localTransform);
    }
    if ( quality->isSelectionCornersSet() ) {
        OpenGL1SelectionCornersRenderer::draw(curve, camera, localTransform);
    }
    glDepthFunc(GL_LESS);
}
