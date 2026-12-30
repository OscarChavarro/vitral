#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ColoredPrimitiveRenderer.h"
#include "render/OpenGL1Md2ViewerSelectionRenderer.h"

const float OpenGL1Md2ViewerSelectionRenderer::SURFACE_OPACITY = 0.8f;

static const float FILL[4] = {0.9f, 0.05f, 0.05f, 0.35f};
static const float EDGE[4] = {0.9f, 0.0f, 0.0f, 1.0f};
static const float UNDERLAY_FILL[4] = {1.0f, 0.0f, 0.0f, 1.0f};
static const float UNDERLAY_POLYGON_OFFSET = 2.0f;

static ArrayList<float>
colors(const ArrayList<float> &positions, const float *color)
{
    ArrayList<float> values;
    long vertices = positions.size() / 3;
    long i;
    int c;

    values.ensureCapacity(vertices * 4);
    for ( i = 0; i < vertices; i++ ) {
        for ( c = 0; c < 4; c++ ) {
            values.add(color[c]);
        }
    }
    return values;
}

static void
drawTriangles(Camera *camera, const Md2ViewerSelectionGeometry *geometry,
              const float *fill, const float *edge)
{
    Matrix4x4d mvp = camera->calculateProjectionMatrix();

    OpenGL1ColoredPrimitiveRenderer::draw(mvp, GL_TRIANGLES, geometry->getTriangles(),
                                          colors(geometry->getTriangles(), fill));
    OpenGL1ColoredPrimitiveRenderer::draw(mvp, GL_LINES, geometry->getEdges(),
                                          colors(geometry->getEdges(), edge));
}

void
OpenGL1Md2ViewerSelectionRenderer::drawUnderlay(Camera *camera,
                                                const Md2ViewerSelectionGeometry *geometry)
{
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(UNDERLAY_POLYGON_OFFSET, UNDERLAY_POLYGON_OFFSET);
    drawTriangles(camera, geometry, UNDERLAY_FILL, EDGE);
    glPolygonOffset(0.0f, 0.0f);
    glDisable(GL_POLYGON_OFFSET_FILL);
}

void
OpenGL1Md2ViewerSelectionRenderer::draw(Camera *camera,
                                        const Md2ViewerSelectionGeometry *geometry)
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

void
OpenGL1Md2ViewerSelectionRenderer::beginTranslucentSurface()
{
#ifndef _WIN32
    glEnable(GL_BLEND);
    glBlendColor(0.0f, 0.0f, 0.0f, SURFACE_OPACITY);
    glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
#endif
}

void
OpenGL1Md2ViewerSelectionRenderer::endTranslucentSurface()
{
    glBlendFunc(GL_ONE, GL_ZERO);
    glDisable(GL_BLEND);
}
