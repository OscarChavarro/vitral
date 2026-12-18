#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomLineBlockGridRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/doom/DoomLineBlockGridPainter.h"
#include "vsdk/toolkit/render/opengl1/gizmo/OpenGL1Gizmo3DDrawListRenderer.h"

OpenGL1DoomLineBlockGridRenderer::OpenGL1DoomLineBlockGridRenderer(
    LabelImageProvider* provider)
    : labelRenderer(provider), solids(), labels()
{
}

void OpenGL1DoomLineBlockGridRenderer::draw(
    Camera* camera, const DoomLineBlockGrid& grid, const DoomMap& map,
    const ArrayList<long>& blocks, const ArrayList<long>& lines,
    long selectedLine, double height)
{
    const BOOLEAN whole = blocks.isEmpty();
    double width = DoomLineBlockGridPainter::BLOCK_LINE_WIDTH;
    const ArrayList<long> noLines;

    if ( whole ) {
        width = DoomLineBlockGridPainter::LINE_WIDTH;
    }
    camera->updateVectors();
    solids.clear();
    labels.clear();
    DoomLineBlockGridPainter::paintGrid(&solids, grid, height, *camera);
    DoomLineBlockGridPainter::paintBlocks(&solids, grid, blocks, height,
        *camera);
    DoomLineBlockGridPainter::paintLines(&solids, map, lines, selectedLine,
        width, height, *camera);
    if ( whole ) {
        DoomLineBlockGridPainter::paintLabels(&labels, grid, map, blocks,
            noLines, selectedLine, height, camera);
    }
    else {
        DoomLineBlockGridPainter::paintLabels(&labels, grid, map, blocks,
            lines, selectedLine, height, camera);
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

void OpenGL1DoomLineBlockGridRenderer::drawHud(
    const DoomLineBlockGrid& grid, const DoomMap& map, long block,
    long list, long word, int viewportWidth, int viewportHeight)
{
    labels.clear();
    DoomLineBlockGridPainter::paintHud(&labels, grid, map, block, list,
        word);
    labelRenderer.draw(labels, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL1DoomLineBlockGridRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
