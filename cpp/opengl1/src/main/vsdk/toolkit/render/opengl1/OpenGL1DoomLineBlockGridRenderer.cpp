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
    const java::ArrayList<int>& blocks, const java::ArrayList<int>& lines,
    int selectedLine, double height)
{
    const bool whole = blocks.isEmpty();
    camera->updateVectors();
    solids.clear();
    labels.clear();
    DoomLineBlockGridPainter::paintGrid(&solids, grid, height, camera);
    DoomLineBlockGridPainter::paintBlocks(&solids, grid, blocks, height,
        camera);
    DoomLineBlockGridPainter::paintLines(&solids, map, lines, selectedLine,
        whole ? DoomLineBlockGridPainter::LINE_WIDTH :
            DoomLineBlockGridPainter::BLOCK_LINE_WIDTH,
        height, camera);
    DoomLineBlockGridPainter::paintLabels(&labels, grid, map, blocks,
        whole ? java::ArrayList<int>() : lines, selectedLine, height, camera);
    const GLboolean depthTest = glIsEnabled(GL_DEPTH_TEST);
    glDisable(GL_DEPTH_TEST);
    OpenGL1Gizmo3DDrawListRenderer::draw(solids,
        camera->calculateProjectionMatrix());
    if ( depthTest ) {
        glEnable(GL_DEPTH_TEST);
    }
    labelRenderer.draw(labels, 0, 0,
        static_cast<int>(camera->getViewportXSize()),
        static_cast<int>(camera->getViewportYSize()), 0, 0);
}

void OpenGL1DoomLineBlockGridRenderer::drawHud(const DoomLineBlockGrid& grid,
                                               const DoomMap& map, int block,
                                               int list, int word,
                                               int viewportWidth,
                                               int viewportHeight)
{
    labels.clear();
    DoomLineBlockGridPainter::paintHud(&labels, grid, map, block, list, word);
    labelRenderer.draw(labels, 0, 0, viewportWidth, viewportHeight, 0, 0);
}

void OpenGL1DoomLineBlockGridRenderer::disposeGlResources()
{
    labelRenderer.disposeGlResources();
}
