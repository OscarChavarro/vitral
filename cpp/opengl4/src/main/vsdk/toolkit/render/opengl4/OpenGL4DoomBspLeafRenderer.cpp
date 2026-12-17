#include <glad/gl.h>

#include "vsdk/toolkit/render/opengl4/OpenGL4DoomBspLeafRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo3DDrawListRenderer.h"

OpenGL4DoomBspLeafRenderer::OpenGL4DoomBspLeafRenderer(
    LabelImageProvider* provider)
    : labelRenderer(provider), solids(), labels()
{
}

void OpenGL4DoomBspLeafRenderer::draw(
    Camera* camera, const DoomMap& map,
    const java::ArrayList<const DoomBspLeafBoundary*>& boundaries, bool alone,
    int selectedLineSegment)
{
    camera->updateVectors();
    solids.clear();
    labels.clear();
    for ( int i = 0; i < boundaries.size(); i++ ) {
        const DoomBspLeafBoundary& boundary = *boundaries.get(i);
        const double height =
            DoomBspLeafPainter::getFigureHeight(map, boundary.getLeaf());
        DoomBspLeafPainter::paintLeaf(&solids, map, boundary, height, camera,
            alone);
        DoomBspLeafPainter::paintLabels(&labels, map, boundary, height,
            camera, alone);
    }
    if ( alone && boundaries.size() == 1 ) {
        DoomBspLeafPainter::paintHud(&labels, map, *boundaries.get(0),
            selectedLineSegment);
    }
    const GLboolean depthTest = glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_DEPTH_TEST);
    OpenGL4Gizmo3DDrawListRenderer::draw(solids,
        camera->calculateProjectionMatrix());
    if ( depthTest ) {
        glEnable(GL_DEPTH_TEST);
    }
    labelRenderer.draw(labels, 0, 0,
        static_cast<int>(camera->getViewportXSize()),
        static_cast<int>(camera->getViewportYSize()), 0, 0);
}

void OpenGL4DoomBspLeafRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
