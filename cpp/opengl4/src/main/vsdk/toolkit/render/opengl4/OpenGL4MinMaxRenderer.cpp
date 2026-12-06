#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/render/BoundingBoxPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MinMaxRenderer.h"

void OpenGL4MinMaxRenderer::draw(Geometry* geometry, Camera* camera,
                                 const Matrix4x4d& local)
{
    if ( geometry != nullptr ) {
        draw(geometry->getMinMax(), camera, local);
    }
}

/**
Draws the edges of a bounding box (see `BoundingBoxPainter::paintEdges`).
*/
void OpenGL4MinMaxRenderer::draw(const double* minmax, Camera* camera,
                                 const Matrix4x4d& local)
{
    if ( minmax == nullptr || camera == nullptr ) {
        return;
    }
    Gizmo3DDrawList lines;

    BoundingBoxPainter::paintEdges(&lines, minmax);
    OpenGL4LineRenderer::drawLineList(
        camera->calculateProjectionMatrix().multiply(local), lines);
}

void OpenGL4MinMaxRenderer::dispose()
{
    OpenGL4LineRenderer::release();
}
