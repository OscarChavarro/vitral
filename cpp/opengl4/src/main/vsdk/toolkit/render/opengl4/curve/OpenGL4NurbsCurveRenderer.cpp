#include "java/util/ArrayList.txx"
#include <glad/gl.h>

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/render/ParametricCurvePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MinMaxRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4SelectionCornersRenderer.h"
#include "vsdk/toolkit/render/opengl4/curve/OpenGL4NurbsCurveRenderer.h"

void OpenGL4NurbsCurveRenderer::draw(NurbsCurve* curve, Camera* camera,
    const RendererConfiguration* quality, const Matrix4x4d& localTransform)
{
    if ( curve == nullptr || camera == nullptr || quality == nullptr ) {
        return;
    }
    Matrix4x4d mvp = camera->calculateProjectionMatrix().multiply(localTransform);
    Gizmo3DDrawList lines;
    /// OWN: deleted in this function.
    Calligraphic3DBuffer* segments = curve->exportToCalligraphic3DBuffer();

    for ( int i = 0; i < segments->getNumLines(); i++ ) {
        Vector3Dd start;
        Vector3Dd end;
        segments->get3DLine(i, start, end);
        lines.addSegment(start, end, quality->getWireColor(),
            ParametricCurvePainter::LINE_WIDTH, 0.0);
    }
    delete segments;
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    OpenGL4LineRenderer::drawLineList(mvp, lines);
    if ( quality->isBoundingVolumeSet() ) {
        OpenGL4MinMaxRenderer::draw(curve, camera, localTransform);
    }
    if ( quality->isSelectionCornersSet() ) {
        OpenGL4SelectionCornersRenderer::draw(curve, camera, localTransform);
    }
    glDepthFunc(GL_LESS);
}
