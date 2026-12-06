#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.h"
#include "vsdk/toolkit/gui/gizmo/RotateGizmo.h"
#include "vsdk/toolkit/gui/gizmo/ScaleGizmo.h"
#include "vsdk/toolkit/gui/gizmo/TranslateGizmo.h"
#include "vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/ReferenceFrameGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.h"
#include "vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ColoredPrimitiveRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo3DDrawListRenderer.h"

OpenGL4Gizmo3DDrawListRenderer::OpenGL4Gizmo3DDrawListRenderer()
{
}

void OpenGL4Gizmo3DDrawListRenderer::draw(const Gizmo3DDrawList& list,
    const Matrix4x4d& modelViewProjection)
{
    java::ArrayList<Gizmo3DDrawList::Primitive> primitives =
        list.getPrimitivesInDrawingOrder();
    bool translucentPass = false;

    glDisable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    for ( long i = 0; i < primitives.size(); i++ ) {
        const Gizmo3DDrawList::Primitive& p = primitives.get(i);

        if ( p.isTranslucent() && !translucentPass ) {
            translucentPass = true;
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
        }
        if ( p.getKind() == Gizmo3DDrawList::Kind::LINES ) {
            OpenGL4LineRenderer::drawLines(modelViewProjection,
                p.buildPositions(), p.buildRgbColors(),
                (float)p.getLineWidth(), (float)p.getDepthBias());
        }
        else if ( p.getKind() == Gizmo3DDrawList::Kind::POINTS ) {
            OpenGL4LineRenderer::drawPoints(modelViewProjection,
                p.buildPositions(), p.buildRgbColors(),
                (float)p.getPointSize(), (float)p.getDepthBias());
        }
        else {
            OpenGL4ColoredPrimitiveRenderer::draw(modelViewProjection,
                primitiveType(p.getKind()), p.buildPositions(),
                p.buildRgbaColors(), (float)p.getDepthBias());
        }
    }
    if ( translucentPass ) {
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
}

unsigned int OpenGL4Gizmo3DDrawListRenderer::primitiveType(
    Gizmo3DDrawList::Kind kind)
{
    switch ( kind ) {
      case Gizmo3DDrawList::Kind::TRIANGLES: return GL_TRIANGLES;
      case Gizmo3DDrawList::Kind::TRIANGLE_STRIP: return GL_TRIANGLE_STRIP;
      case Gizmo3DDrawList::Kind::TRIANGLE_FAN: return GL_TRIANGLE_FAN;
      case Gizmo3DDrawList::Kind::LINES: return GL_LINES;
      case Gizmo3DDrawList::Kind::POINTS: return GL_POINTS;
    }
    return GL_TRIANGLES;
}

void OpenGL4Gizmo3DDrawListRenderer::drawWithDepthTest(
    const Gizmo3DDrawList& list, const Camera* camera)
{
    glEnable(GL_DEPTH_TEST);
    draw(list, camera->calculateProjectionMatrix());
}

void OpenGL4Gizmo3DDrawListRenderer::drawTranslateGizmo(TranslateGizmo* gizmo,
    const Camera* camera)
{
    if ( gizmo == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo3DDrawList list;

    TranslateGizmo3DPainter::paint(&list, gizmo);
    drawWithDepthTest(list, camera);
}

void OpenGL4Gizmo3DDrawListRenderer::drawRotateGizmo(const RotateGizmo* gizmo,
    const Camera* camera)
{
    if ( gizmo == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo3DDrawList list;

    RotateGizmo3DPainter::paint(&list, gizmo);
    drawWithDepthTest(list, camera);
}

void OpenGL4Gizmo3DDrawListRenderer::drawScaleGizmo(ScaleGizmo* gizmo,
    const Camera* camera)
{
    if ( gizmo == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo3DDrawList list;

    ScaleGizmo3DPainter::paint(&list, gizmo);
    drawWithDepthTest(list, camera);
}

void OpenGL4Gizmo3DDrawListRenderer::drawInfinitePlaneGizmo(
    const InfinitePlaneGizmo* gizmo, Camera* camera)
{
    if ( gizmo == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo3DDrawList list;

    InfinitePlaneGizmo3DPainter::paint(&list, gizmo, camera);
    drawWithDepthTest(list, camera);
}

void OpenGL4Gizmo3DDrawListRenderer::drawReferenceFrameGizmo(
    const ReferenceFrameGizmo* gizmo, const Matrix4x4d& cameraRotation,
    int pixelStartX, int pixelStartY)
{
    if ( gizmo == nullptr || !gizmo->isVisible() ) {
        return;
    }
    Gizmo3DDrawList list;
    GLint previousViewport[4];
    int size = gizmo->getSizeInPixels();

    ReferenceFrameGizmo3DPainter::paint(&list, gizmo, cameraRotation);
    glGetIntegerv(GL_VIEWPORT, previousViewport);
    glViewport(pixelStartX, pixelStartY, size, size);
    glDisable(GL_DEPTH_TEST);
    // The primitives are already in the canonical space of the gizmo
    draw(list, Matrix4x4d::identityMatrix());
    glViewport(previousViewport[0], previousViewport[1], previousViewport[2],
               previousViewport[3]);
    glEnable(GL_DEPTH_TEST);
}

void OpenGL4Gizmo3DDrawListRenderer::dispose()
{
    OpenGL4LineRenderer::release();
    OpenGL4ColoredPrimitiveRenderer::release();
}
