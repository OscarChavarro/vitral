#include <cmath>

#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ColoredPrimitiveRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo2DDrawListRenderer.h"

namespace {
const float QUAD_UVS[12] = {
    0, 0,  1, 0,  1, 1,
    0, 0,  1, 1,  0, 1
};
}

OpenGL1Gizmo2DDrawListRenderer::OpenGL1Gizmo2DDrawListRenderer(
    LabelImageProvider* provider) : labels(provider)
{
}

LabelImageCache* OpenGL1Gizmo2DDrawListRenderer::getLabelImageCache()
{
    return &labels;
}

void OpenGL1Gizmo2DDrawListRenderer::draw(const Gizmo2DDrawList& list,
    int viewportStartX, int viewportStartY, int viewportWidth,
    int viewportHeight, int surfaceWidth, int surfaceHeight)
{
    GLint currentViewport[4];
    GLint previousScissor[4];

    glGetIntegerv(GL_VIEWPORT, currentViewport);
    if ( surfaceWidth <= 0 || surfaceHeight <= 0 ) {
        surfaceWidth = currentViewport[0] + currentViewport[2];
        surfaceHeight = currentViewport[1] + currentViewport[3];
    }
    GLboolean scissorWasEnabled = glIsEnabled(GL_SCISSOR_TEST);
    glGetIntegerv(GL_SCISSOR_BOX, previousScissor);

    glViewport(0, 0, surfaceWidth, surfaceHeight);
    glEnable(GL_SCISSOR_TEST);
    glScissor(viewportStartX, viewportStartY, viewportWidth, viewportHeight);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Pixels of the viewport (from its upper left corner) to clip space
    Matrix4x4d toClip = Matrix4x4d::identityMatrix()
        .withVal(0, 0, 2.0 / surfaceWidth)
        .withVal(0, 3, 2.0 * viewportStartX / surfaceWidth - 1.0)
        .withVal(1, 1, -2.0 / surfaceHeight)
        .withVal(1, 3, 2.0 * (viewportStartY + viewportHeight) /
                 surfaceHeight - 1.0);

    java::ArrayList<Gizmo2DDrawList::Primitive> primitives =
        list.getPrimitivesInDrawingOrder();
    for ( long i = 0; i < primitives.size(); i++ ) {
        const Gizmo2DDrawList::Primitive& p = primitives.get(i);

        switch ( p.getKind() ) {
          case Gizmo2DDrawList::Kind::POLYGON: drawPolygon(toClip, p); break;
          case Gizmo2DDrawList::Kind::LINE: drawLine(toClip, p); break;
          case Gizmo2DDrawList::Kind::LABEL: drawLabel(toClip, p); break;
        }
    }

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glScissor(previousScissor[0], previousScissor[1], previousScissor[2],
              previousScissor[3]);
    if ( !scissorWasEnabled ) {
        glDisable(GL_SCISSOR_TEST);
    }
    glViewport(currentViewport[0], currentViewport[1], currentViewport[2],
               currentViewport[3]);
    unload(labels.releaseUnused());
}

void OpenGL1Gizmo2DDrawListRenderer::drawPolygon(const Matrix4x4d& toClip,
    const Gizmo2DDrawList::Primitive& p)
{
    int n = p.getNumberOfVertices();
    java::ArrayList<float> positions;
    java::ArrayList<float> colors;
    const ColorRgb& c = p.getColor();

    positions.ensureCapacity(n * 3);
    colors.ensureCapacity(n * 4);
    for ( int i = 0; i < n; i++ ) {
        positions.add((float)p.getX(i));
        positions.add((float)p.getY(i));
        positions.add(0.0f);
        colors.add((float)c.r());
        colors.add((float)c.g());
        colors.add((float)c.b());
        colors.add((float)p.getOpacity());
    }
    OpenGL1ColoredPrimitiveRenderer::draw(toClip, GL_TRIANGLE_FAN, positions,
                                          colors);
}

void OpenGL1Gizmo2DDrawListRenderer::drawLine(const Matrix4x4d& toClip,
    const Gizmo2DDrawList::Primitive& p)
{
    const ColorRgb& c = p.getColor();
    java::ArrayList<float> positions;
    java::ArrayList<float> colors;

    positions.add((float)p.getX(0));
    positions.add((float)p.getY(0));
    positions.add(0.0f);
    positions.add((float)p.getX(1));
    positions.add((float)p.getY(1));
    positions.add(0.0f);
    for ( int i = 0; i < 2; i++ ) {
        colors.add((float)c.r());
        colors.add((float)c.g());
        colors.add((float)c.b());
    }
    OpenGL1LineRenderer::drawLines(toClip, positions, colors,
                                   (float)p.getWidth());
}

void OpenGL1Gizmo2DDrawListRenderer::drawLabel(const Matrix4x4d& toClip,
    const Gizmo2DDrawList::Primitive& p)
{
    RGBAImageUncompressed* image = labels.get(p.getText(), p.getColor(),
                                              p.getFontSize());
    if ( image == nullptr ) {
        return;
    }
    double width = image->getXSize();
    double height = image->getYSize();
    double x0 = p.getX(0);
    double y1 = p.getY(0);

    if ( p.getAlignment() == Gizmo2DDrawList::Alignment::CENTER ) {
        x0 -= width / 2;
        y1 += height / 2;
    }
    // As Java Math.round
    x0 = std::floor(x0 + 0.5);
    y1 = std::floor(y1 + 0.5);
    double x1 = x0 + width;
    double y0 = y1 - height;
    // The rows of the image go up: its first row is the lower one
    float positions[18] = {
        (float)x0, (float)y1, 0,
        (float)x1, (float)y1, 0,
        (float)x1, (float)y0, 0,
        (float)x0, (float)y1, 0,
        (float)x1, (float)y0, 0,
        (float)x0, (float)y0, 0
    };
    float* matrix = toClip.exportToFloatArrayColumnOrder();
    int texture = OpenGL1ImageRenderer::activate(image);

    OpenGL1ImageRenderer::drawTexturedQuad(texture, matrix, positions, 6,
        QUAD_UVS, 6, 1.0f, 1.0f, 1.0f);
    delete[] matrix;
}

void OpenGL1Gizmo2DDrawListRenderer::unload(
    java::ArrayList<RGBAImageUncompressed*> images)
{
    for ( long i = 0; i < images.size(); i++ ) {
        OpenGL1ImageRenderer::unload(images.get(i));
        delete images.get(i);
    }
}

void OpenGL1Gizmo2DDrawListRenderer::disposeGlResources()
{
    unload(labels.releaseAll());
}

void OpenGL1Gizmo2DDrawListRenderer::invalidateGlResources()
{
    java::ArrayList<RGBAImageUncompressed*> images = labels.releaseAll();

    for ( long i = 0; i < images.size(); i++ ) {
        OpenGL1ImageRenderer::forget(images.get(i));
        delete images.get(i);
    }
}
