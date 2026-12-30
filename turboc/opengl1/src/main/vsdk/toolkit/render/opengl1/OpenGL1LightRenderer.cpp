#include <math.h>

#include <java/lang/Math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/gizmo/LightGizmo3DPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LightRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
double OpenGL1LightRenderer::scale = 1.0;

void OpenGL1LightRenderer::drawLines(const Matrix4x4d& mvp,
                                     const Gizmo3DDrawList& lines)
{
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LEQUAL);
    OpenGL1LineRenderer::drawLineList(mvp, lines);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
}

void OpenGL1LightRenderer::draw(const Light* light)
{
    draw(light, NULL, LightGizmoStyle::CROSS);
}

void OpenGL1LightRenderer::draw(const Light* light, Camera* camera)
{
    draw(light, camera, LightGizmoStyle::CROSS);
}

void OpenGL1LightRenderer::draw(const Light* light, Camera* camera, LightGizmoStyle lightGizmoStyle)
{
    draw(light, camera, lightGizmoStyle, FALSE);
}

/**
Draws the gizmo of a light (see `LightGizmo3DPainter`). A selected light is
drawn in the selection color and with thicker lines.
*/
void OpenGL1LightRenderer::draw(const Light* light, Camera* camera,
                                LightGizmoStyle lightGizmoStyle, BOOLEAN selected)
{
    if ( light == NULL ) {
        return;
    }
    int viewport[4] = {0, 0, 1, 1};
    glGetIntegerv(GL_VIEWPORT, viewport);

    int viewportWidth = Math::max(viewport[2], 1);
    int viewportHeight = Math::max(viewport[3], 1);
    Matrix4x4d mvp = Matrix4x4d::identityMatrix();

    if ( camera != NULL ) {
        camera->updateViewportResize(viewportWidth, viewportHeight);
        mvp = camera->calculateProjectionMatrix();
    }
    Gizmo3DDrawList lines;

    LightGizmo3DPainter::paint(&lines, light, camera, lightGizmoStyle,
        selected, viewportWidth, viewportHeight, scale);
    drawLines(mvp, lines);
}

double OpenGL1LightRenderer::getScale()
{
    return scale;
}

void OpenGL1LightRenderer::setScale(double newScale)
{
    scale = newScale;
}

void OpenGL1LightRenderer::dispose()
{
    OpenGL1LineRenderer::release();
}
