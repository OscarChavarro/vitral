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
    Camera* camera, const java::ArrayList<DoomMapVertexColumn>& columns,
    bool emphasized, const Vector3Dd* notePosition, const java::String& note)
{
    if ( columns.isEmpty() && notePosition == nullptr ) {
        return;
    }
    const double boxSize = DoomMapVertexPainter::getBoxSize(*camera);
    camera->updateVectors();
    solids.clear();
    labels.clear();
    for ( int i = 0; i < columns.size(); i++ ) {
        DoomMapVertexPainter::paintBox(&solids, columns.get(i), boxSize,
            emphasized);
    }
    for ( int i = 0; i < columns.size(); i++ ) {
        DoomMapVertexPainter::paintPoints(&solids, columns.get(i), emphasized);
        DoomMapVertexPainter::paintLabel(&labels, columns.get(i), camera,
            boxSize, emphasized);
    }
    if ( notePosition != nullptr ) {
        DoomMapVertexPainter::paintNote(&labels, *notePosition, note, camera,
            labelRenderer.getLabelImageCache());
    }
    OpenGL1LineRenderer::drawLineList(camera->calculateProjectionMatrix(),
        solids);
    labelRenderer.draw(labels, 0, 0,
        static_cast<int>(camera->getViewportXSize()),
        static_cast<int>(camera->getViewportYSize()), 0, 0);
}

void OpenGL1DoomMapVertexRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
