#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomBspLeafRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafBoundary.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/doom/DoomBspLeafPainter.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.h"

OpenGL1DoomBspLeafRenderer::OpenGL1DoomBspLeafRenderer(
    LabelImageProvider* provider)
    : labelRenderer(provider), solids(), labels()
{
}

void OpenGL1DoomBspLeafRenderer::draw(
    Camera* camera, const DoomMap& map,
    const ArrayList<DoomBspLeafBoundary>& boundaries, BOOLEAN alone,
    long selectedLineSegment)
{
    long i;

    camera->updateVectors();
    solids.clear();
    labels.clear();
    for ( i = 0; i < boundaries.size(); i++ ) {
        const DoomBspLeafBoundary& boundary = boundaries.get(i);
        const double height =
            DoomBspLeafPainter::getFigureHeight(map, boundary.getLeaf());
        DoomBspLeafPainter::paintLeaf(&solids, map, boundary, height,
            *camera, alone);
        DoomBspLeafPainter::paintLabels(&labels, map, boundary, height,
            camera, alone);
    }
    if ( alone && boundaries.size() == 1 ) {
        DoomBspLeafPainter::paintHud(&labels, map, boundaries.get(0),
            selectedLineSegment);
    }
    const GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_DEPTH_TEST);
    OpenGL1Gizmo3DDrawListRenderer::draw(solids,
        camera->calculateProjectionMatrix());
    if ( depthTestWasEnabled ) {
        glEnable(GL_DEPTH_TEST);
    }
    labelRenderer.draw(labels, 0, 0,
        (int)camera->getViewportXSize(),
        (int)camera->getViewportYSize(), 0, 0);
}

void OpenGL1DoomBspLeafRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
