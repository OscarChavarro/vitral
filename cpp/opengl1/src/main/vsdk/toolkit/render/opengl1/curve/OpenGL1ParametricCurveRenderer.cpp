#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/ParametricCurvePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MinMaxRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1SelectionCornersRenderer.h"
#include "vsdk/toolkit/render/opengl1/curve/OpenGL1ParametricCurveRenderer.h"

void OpenGL1ParametricCurveRenderer::draw(ParametricCurve* curve,
    Camera* camera, const RendererConfiguration* quality,
    const Matrix4x4d& localTransform)
{
    // C++ port note: the wire color of a configuration is never null
    ColorRgb color = quality != nullptr ?
        quality->getWireColor() : ColorRgb(1, 1, 1);
    draw(curve, camera, quality, localTransform, color);
}

void OpenGL1ParametricCurveRenderer::draw(ParametricCurve* curve,
    Camera* camera, const RendererConfiguration* quality,
    const Matrix4x4d& localTransform, const ColorRgb& color)
{
    if ( curve == nullptr || camera == nullptr || quality == nullptr ||
         curve->getPointSize() < 2 ) {
        return;
    }
    const Matrix4x4d& local = localTransform;
    Matrix4x4d mvp = camera->calculateProjectionMatrix().multiply(local);
    Gizmo3DDrawList lines;

    ParametricCurvePainter::paintPolylines(&lines, curve, color);
    if ( quality->isPointsSet() ) {
        ParametricCurvePainter::paintVertexCrosses(&lines, curve);
    }
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    OpenGL1LineRenderer::drawLineList(mvp, lines);
    if ( quality->isBoundingVolumeSet() ) {
        OpenGL1MinMaxRenderer::draw(curve, camera, local);
    }
    if ( quality->isSelectionCornersSet() ) {
        OpenGL1SelectionCornersRenderer::draw(curve, camera, local);
    }
    glDepthFunc(GL_LESS);
}
