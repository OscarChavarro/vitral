#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/gizmo/CameraControlGizmo.h"
#include "vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1CameraControlGizmoRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.h"

void OpenGL1CameraControlGizmoRenderer::draw(CameraControlGizmo* gizmo,
    int viewportStartX, int viewportStartY, int viewportSizeY,
    float lineWidth)
{
    if ( gizmo == NULL || !gizmo->isVisible() ) {
        return;
    }

    //-----------------------------------------------------------------
    int size = gizmo->getSizeInPixels();
    int x = viewportStartX + gizmo->getHudX();
    int y = viewportStartY + viewportSizeY - gizmo->getHudY() - size;
    GLint previousViewport[4];
    BOOLEAN scissorWasEnabled = glIsEnabled(GL_SCISSOR_TEST) == GL_TRUE;
    BOOLEAN blendWasEnabled = glIsEnabled(GL_BLEND) == GL_TRUE;
    GLint previousScissor[4];

    glGetIntegerv(GL_VIEWPORT, previousViewport);
    glGetIntegerv(GL_SCISSOR_BOX, previousScissor);

    // Own depth for the area of the gizmo
    glEnable(GL_SCISSOR_TEST);
    glScissor(x, y, size, size);
    glClear(GL_DEPTH_BUFFER_BIT);
    glViewport(x, y, size, size);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    double opacity = gizmo->getOpacity();
    if ( opacity < 1.0 ) {
#ifndef _WIN32
        glEnable(GL_BLEND);
        glBlendColor(0.0f, 0.0f, 0.0f, (float)opacity);
        glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
#endif
    }

    //-----------------------------------------------------------------
    Camera* hud = gizmo->getHudCamera();
    RendererConfiguration quality =
        CameraControlGizmo3DPainter::createPartsQuality();
    Matrix4x4d projection = hud->calculateProjectionMatrix();

    // All the surfaces first, so their depth hides the edges behind them
    for ( int p = 0; p < CameraControlGizmo::NUMBER_OF_PARTS; p++ ) {
        SimpleBody* part = gizmo->getParts().get(p);
        Matrix4x4d local = Matrix4x4d().translation(part->getPosition());

        // No lights: the pipeline uses a light at the camera
        OpenGL1GeometryRenderer::draw(part->getGeometry(), hud,
            (const ArrayList<Light*>*)NULL, part->getMaterial(),
            &quality, NULL, NULL, local);
    }
    Gizmo3DDrawList edges;
    CameraControlGizmo3DPainter::paintEdges(&edges, gizmo, lineWidth);
    OpenGL1Gizmo3DDrawListRenderer::draw(edges, projection);

    //-----------------------------------------------------------------
    glViewport(previousViewport[0], previousViewport[1],
        previousViewport[2], previousViewport[3]);
    glScissor(previousScissor[0], previousScissor[1],
        previousScissor[2], previousScissor[3]);
    if ( !scissorWasEnabled ) {
        glDisable(GL_SCISSOR_TEST);
    }
    if ( opacity < 1.0 ) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        if ( !blendWasEnabled ) {
            glDisable(GL_BLEND);
        }
    }

    glEnable(GL_DEPTH_TEST);
}
