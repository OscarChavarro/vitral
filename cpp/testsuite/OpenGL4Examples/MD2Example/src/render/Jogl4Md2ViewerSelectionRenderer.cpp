#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ColoredPrimitiveRenderer.h"
#include "render/Jogl4Md2ViewerSelectionRenderer.h"

const float Jogl4Md2ViewerSelectionRenderer::SURFACE_OPACITY = 0.8f;

const float Jogl4Md2ViewerSelectionRenderer::FILL[4] = {0.9f, 0.05f, 0.05f, 0.35f};
const float Jogl4Md2ViewerSelectionRenderer::EDGE[4] = {0.9f, 0.0f, 0.0f, 1.0f};
const float Jogl4Md2ViewerSelectionRenderer::UNDERLAY_FILL[4] = {1.0f, 0.0f, 0.0f, 1.0f};
const float Jogl4Md2ViewerSelectionRenderer::UNDERLAY_POLYGON_OFFSET = 2.0f;

void Jogl4Md2ViewerSelectionRenderer::drawUnderlay(Camera* camera,
    const Md2ViewerSelectionGeometry& geometry)
{
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(UNDERLAY_POLYGON_OFFSET, UNDERLAY_POLYGON_OFFSET);
    drawTriangles(camera, geometry, UNDERLAY_FILL, EDGE);
    glPolygonOffset(0, 0);
    glDisable(GL_POLYGON_OFFSET_FILL);
}

void Jogl4Md2ViewerSelectionRenderer::draw(Camera* camera,
    const Md2ViewerSelectionGeometry& geometry)
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);
    drawTriangles(camera, geometry, FILL, EDGE);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glBlendFunc(GL_ONE, GL_ZERO);
    glDisable(GL_BLEND);
}

void Jogl4Md2ViewerSelectionRenderer::beginTranslucentSurface()
{
    glEnable(GL_BLEND);
    glBlendColor(0, 0, 0, SURFACE_OPACITY);
    glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
}

void Jogl4Md2ViewerSelectionRenderer::endTranslucentSurface()
{
    glBlendFunc(GL_ONE, GL_ZERO);
    glDisable(GL_BLEND);
}

void Jogl4Md2ViewerSelectionRenderer::drawTriangles(Camera* camera,
    const Md2ViewerSelectionGeometry& geometry, const float fill[4],
    const float edge[4])
{
    Matrix4x4d mvp = camera->calculateProjectionMatrix();
    OpenGL4ColoredPrimitiveRenderer::draw(mvp, GL_TRIANGLES,
        geometry.getTriangles(), colors(geometry.getTriangles(), fill));
    OpenGL4ColoredPrimitiveRenderer::draw(mvp, GL_LINES,
        geometry.getEdges(), colors(geometry.getEdges(), edge));
}

java::ArrayList<float> Jogl4Md2ViewerSelectionRenderer::colors(
    const java::ArrayList<float>& positions, const float color[4])
{
    java::ArrayList<float> colors;
    long count = (positions.size() / 3) * 4;
    for ( long i = 0; i < count; i += 4 ) {
        colors.add(color[0]);
        colors.add(color[1]);
        colors.add(color[2]);
        colors.add(color[3]);
    }
    return colors;
}
