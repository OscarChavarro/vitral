#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomMapVertexRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomMapVertexPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"

OpenGL1DoomMapVertexRenderer::OpenGL1DoomMapVertexRenderer(
    LabelImageProvider* provider)
    : labelRenderer(provider), solids(), labels()
{
}

void OpenGL1DoomMapVertexRenderer::draw(
    Camera* camera, const ArrayList<DoomMapVertexColumn>& columns,
    BOOLEAN emphasized, const Vector3Dd* notePosition, const String& note)
{
    long i;

    if ( columns.isEmpty() && notePosition == NULL ) {
        return;
    }
    const double boxSize = DoomMapVertexPainter::getBoxSize(*camera);
    camera->updateVectors();
    solids.clear();
    labels.clear();
    for ( i = 0; i < columns.size(); i++ ) {
        DoomMapVertexPainter::paintBox(&solids, columns.get(i), boxSize,
            emphasized);
    }
    for ( i = 0; i < columns.size(); i++ ) {
        DoomMapVertexPainter::paintPoints(&solids, columns.get(i), emphasized);
        DoomMapVertexPainter::paintLabel(&labels, columns.get(i), camera,
            boxSize, emphasized);
    }
    if ( notePosition != NULL ) {
        DoomMapVertexPainter::paintNote(&labels, *notePosition, note, camera,
            labelRenderer.getLabelImageCache());
    }
    OpenGL1LineRenderer::drawLineList(camera->calculateProjectionMatrix(),
        solids);
    labelRenderer.draw(labels, 0, 0,
        (int)camera->getViewportXSize(),
        (int)camera->getViewportYSize(), 0, 0);
}

void OpenGL1DoomMapVertexRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
