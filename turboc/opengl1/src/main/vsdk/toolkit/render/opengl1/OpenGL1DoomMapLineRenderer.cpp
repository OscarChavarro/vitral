#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomMapLineRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/doom/DoomMapLinePainter.h"
#include "vsdk/toolkit/render/doom/DoomMapVertexPainter.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.h"

OpenGL1DoomMapLineRenderer::OpenGL1DoomMapLineRenderer(
    LabelImageProvider* provider)
    : labelRenderer(provider), solids(), labels()
{
}

void OpenGL1DoomMapLineRenderer::drawAll(
    Camera* camera, const ArrayList<DoomMapLineFrame>& frames,
    const ArrayList<DoomMapVertexColumn>& columns,
    const Vector3Dd* notePosition, const String& note)
{
    camera->updateVectors();
    solids.clear();
    labels.clear();
    DoomMapLinePainter::paintFrames(&solids, frames, *camera, FALSE);
    paintColumns(columns, camera);
    drawLists(camera, notePosition, note);
}

void OpenGL1DoomMapLineRenderer::drawOne(
    Camera* camera, const DoomMapLineFrame& frame,
    const Vector3Dd* notePosition, const String& note)
{
    ArrayList<DoomMapLineFrame> frames;

    frames.add(frame);
    camera->updateVectors();
    solids.clear();
    labels.clear();
    DoomMapLinePainter::paintFrames(&solids, frames, *camera, TRUE);
    paintEnds(frame, camera);
    drawLists(camera, notePosition, note);
}

void OpenGL1DoomMapLineRenderer::drawAllSides(
    Camera* camera, const ArrayList<DoomMapLineSideFrame>& sides,
    const ArrayList<DoomMapVertexColumn>& columns,
    const Vector3Dd* notePosition, const String& note)
{
    camera->updateVectors();
    solids.clear();
    labels.clear();
    DoomMapLinePainter::paintSides(&solids, sides, *camera,
        DoomMapLinePainter::WIDTH, DoomMapLinePainter::MARK_LENGTH);
    paintColumns(columns, camera);
    drawLists(camera, notePosition, note);
}

void OpenGL1DoomMapLineRenderer::drawSide(
    Camera* camera, const ArrayList<DoomMapLineSideFrame>& sides,
    const ArrayList<DoomMapLineSideFrame>& sectorSides,
    const Vector3Dd* notePosition, const String& note)
{
    long i;

    camera->updateVectors();
    solids.clear();
    labels.clear();
    DoomMapLinePainter::paintSides(&solids, sectorSides, *camera,
        DoomMapLinePainter::RING_SIDE_WIDTH, DoomMapLinePainter::MARK_LENGTH);
    DoomMapLinePainter::paintSides(&solids, sides, *camera,
        DoomMapLinePainter::SELECTED_SIDE_WIDTH,
        DoomMapLinePainter::EMPHASIZED_MARK_LENGTH);
    for ( i = 0; i < sides.size(); i++ ) {
        paintEnds(sides.get(i).getFrame(), camera);
    }
    drawLists(camera, notePosition, note);
}

void OpenGL1DoomMapLineRenderer::paintColumns(
    const ArrayList<DoomMapVertexColumn>& columns, Camera* camera)
{
    long i;

    for ( i = 0; i < columns.size(); i++ ) {
        DoomMapVertexPainter::paintPoints(&solids, columns.get(i), FALSE);
        DoomMapVertexPainter::paintLabel(&labels, columns.get(i), camera, 0.0,
            FALSE);
    }
}

void OpenGL1DoomMapLineRenderer::paintEnds(const DoomMapLineFrame& frame,
                                           Camera* camera)
{
    DoomMapVertexPainter::paintPoints(&solids, frame.getStart(), TRUE);
    DoomMapVertexPainter::paintPoints(&solids, frame.getEnd(), TRUE);
    DoomMapLinePainter::paintLabels(&labels, frame, camera,
        labelRenderer.getLabelImageCache());
}

void OpenGL1DoomMapLineRenderer::drawLists(
    Camera* camera, const Vector3Dd* notePosition, const String& note)
{
    if ( notePosition != NULL ) {
        DoomMapVertexPainter::paintNote(&labels, *notePosition, note, camera,
            labelRenderer.getLabelImageCache());
    }
    OpenGL1Gizmo3DDrawListRenderer::draw(solids,
        camera->calculateProjectionMatrix());
    labelRenderer.draw(labels, 0, 0,
        (int)camera->getViewportXSize(),
        (int)camera->getViewportYSize(), 0, 0);
}

void OpenGL1DoomMapLineRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
