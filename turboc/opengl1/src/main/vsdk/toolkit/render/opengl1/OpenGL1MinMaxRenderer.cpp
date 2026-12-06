#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/render/BoundingBoxPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MinMaxRenderer.h"

void OpenGL1MinMaxRenderer::draw(Geometry* geometry, Camera* camera,
                                 const Matrix4x4d& local)
{
    if ( geometry != NULL ) {
        draw(geometry->getMinMax(), camera, local);
    }
}

/**
Draws the edges of a bounding box (see `BoundingBoxPainter::paintEdges`).
*/
void OpenGL1MinMaxRenderer::draw(const double* minmax, Camera* camera,
                                 const Matrix4x4d& local)
{
    if ( minmax == NULL || camera == NULL ) {
        return;
    }
    Gizmo3DDrawList lines;

    BoundingBoxPainter::paintEdges(&lines, minmax);
    OpenGL1LineRenderer::drawLineList(
        camera->calculateProjectionMatrix().multiply(local), lines);
}

void OpenGL1MinMaxRenderer::dispose()
{
    OpenGL1LineRenderer::release();
}
