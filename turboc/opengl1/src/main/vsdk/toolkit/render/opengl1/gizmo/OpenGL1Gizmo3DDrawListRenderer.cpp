#include "vsdk/toolkit/common/VSDK.h"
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
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MatrixState.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.h"

OpenGL1Gizmo3DDrawListRenderer::OpenGL1Gizmo3DDrawListRenderer()
{
}

void OpenGL1Gizmo3DDrawListRenderer::draw(const Gizmo3DDrawList& list,
    const Matrix4x4d& modelViewProjection)
{
    ArrayList<Gizmo3DDrawList::Primitive> primitives =
        list.getPrimitivesInDrawingOrder();
    BOOLEAN translucentPass = FALSE;

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_LINE_BIT | GL_POINT_BIT | GL_POLYGON_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    for ( long k = 0; k < primitives.size(); k++ ) {
        const Gizmo3DDrawList::Primitive& p = primitives.get(k);

        if ( p.isTranslucent() && !translucentPass ) {
            translucentPass = TRUE;
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
        }
        // The depth bias moves the primitive along z in clip space
        OpenGL1MatrixState::load(GL_PROJECTION,
            OpenGL1MatrixState::depthBias(p.getDepthBias())
                .multiply(modelViewProjection));
        glMatrixMode(GL_MODELVIEW);
        if ( p.getKind() == Gizmo3DDrawList::Kind::LINES ) {
            glLineWidth((float)p.getLineWidth());
        }
        else if ( p.getKind() == Gizmo3DDrawList::Kind::POINTS ) {
            glPointSize((float)p.getPointSize());
        }
        glBegin(primitiveType(p.getKind()));
        for ( int i = 0; i < p.getNumberOfVertices(); i++ ) {
            const ColorRgb& c = p.getColor(i);
            const Vector3Dd& v = p.getVertex(i);
            glColor4d(c.r(), c.g(), c.b(), p.getOpacity());
            glVertex3d(v.x(), v.y(), v.z());
        }
        glEnd();
    }
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
}

unsigned int OpenGL1Gizmo3DDrawListRenderer::primitiveType(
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

void OpenGL1Gizmo3DDrawListRenderer::drawWithDepthTest(
    const Gizmo3DDrawList& list, const Camera* camera)
{
    glEnable(GL_DEPTH_TEST);
    draw(list, camera->calculateProjectionMatrix());
}

void OpenGL1Gizmo3DDrawListRenderer::drawTranslateGizmo(TranslateGizmo* gizmo,
    const Camera* camera)
{
    if ( gizmo == NULL || camera == NULL ) {
        return;
    }
    Gizmo3DDrawList list;

    TranslateGizmo3DPainter::paint(&list, gizmo);
    drawWithDepthTest(list, camera);
}

void OpenGL1Gizmo3DDrawListRenderer::drawRotateGizmo(const RotateGizmo* gizmo,
    const Camera* camera)
{
    if ( gizmo == NULL || camera == NULL ) {
        return;
    }
    Gizmo3DDrawList list;

    RotateGizmo3DPainter::paint(&list, gizmo);
    drawWithDepthTest(list, camera);
}

void OpenGL1Gizmo3DDrawListRenderer::drawScaleGizmo(ScaleGizmo* gizmo,
    const Camera* camera)
{
    if ( gizmo == NULL || camera == NULL ) {
        return;
    }
    Gizmo3DDrawList list;

    ScaleGizmo3DPainter::paint(&list, gizmo);
    drawWithDepthTest(list, camera);
}

void OpenGL1Gizmo3DDrawListRenderer::drawInfinitePlaneGizmo(
    const InfinitePlaneGizmo* gizmo, Camera* camera)
{
    if ( gizmo == NULL || camera == NULL ) {
        return;
    }
    Gizmo3DDrawList list;

    InfinitePlaneGizmo3DPainter::paint(&list, gizmo, camera);
    drawWithDepthTest(list, camera);
}

void OpenGL1Gizmo3DDrawListRenderer::drawReferenceFrameGizmo(
    const ReferenceFrameGizmo* gizmo, const Matrix4x4d& cameraRotation,
    int pixelStartX, int pixelStartY)
{
    if ( gizmo == NULL || !gizmo->isVisible() ) {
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
