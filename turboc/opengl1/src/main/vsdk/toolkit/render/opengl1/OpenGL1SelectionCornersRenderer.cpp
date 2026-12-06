#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/render/BoundingBoxPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1SelectionCornersRenderer.h"

void OpenGL1SelectionCornersRenderer::draw(Geometry* geometry, Camera* camera,
                                           const Matrix4x4d& local)
{
    if ( geometry != NULL ) {
        draw(geometry->getMinMax(), camera, local);
    }
}

/**
Draws the mark around a bounding box (see
`BoundingBoxPainter::paintSelectionCorners`).
*/
void OpenGL1SelectionCornersRenderer::draw(const double* minmax,
                                           Camera* camera,
                                           const Matrix4x4d& local)
{
    if ( camera == NULL ) {
        return;
    }
    Gizmo3DDrawList lines;

    BoundingBoxPainter::paintSelectionCorners(&lines, minmax);
    if ( lines.getPrimitives().isEmpty() ) {
        return;
    }
    OpenGL1LineRenderer::drawLineList(
        camera->calculateProjectionMatrix().multiply(local), lines);
}
