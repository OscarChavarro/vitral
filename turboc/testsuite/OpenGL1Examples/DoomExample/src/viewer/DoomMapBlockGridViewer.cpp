#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/doom/DoomLineBlockGridPainter.h"
#include "viewer/DoomMapBlockGridViewer.h"

const double DoomMapBlockGridViewer::BLOCK_MARGIN = 384.0;

DoomMapBlockGridViewer::DoomMapBlockGridViewer(LabelImageProvider *provider)
    : renderer(provider), map(NULL), height(0.0), selected(FALSE), block(-1), list(-1), word(-1), blocks(), lines(),
      selectedLine(-1)
{
}

void DoomMapBlockGridViewer::setMap(const DoomMap &inMap)
{
    long i;

    unselectAll();
    map = &inMap;
    height = 0.0;
    for ( i = 0; i < inMap.getSectors().size(); i++ ) {
        const double ceiling = inMap.getSectors().get(i).getCeilingHeight();
        if ( i == 0 || ceiling > height ) {
            height = ceiling;
        }
    }
}

void DoomMapBlockGridViewer::select(long inBlock, long inList, long inWord)
{
    unselectAll();
    if ( map == NULL ) {
        return;
    }
    const DoomLineBlockGrid &grid = map->getLineBlockGrid();
    selected = TRUE;
    block = inBlock;
    list = inList;
    word = inWord;
    const ArrayList<long> named = DoomLineBlockGridPainter::getSelectedBlocks(grid, inBlock, inList);
    if ( inBlock >= 0 || inList >= 0 ) {
        blocks = named;
    }
    lines = grid.getLinesOf(named);
    selectedLine = DoomLineBlockGridPainter::getSelectedLine(grid, inList, inWord);
}

void DoomMapBlockGridViewer::unselectAll()
{
    selected = FALSE;
    block = -1;
    list = -1;
    word = -1;
    blocks.clear();
    lines.clear();
    selectedLine = -1;
}

BOOLEAN DoomMapBlockGridViewer::hasSelection() const
{
    return selected;
}

BOOLEAN DoomMapBlockGridViewer::isSelected(long inBlock, long inList, long inWord) const
{
    return selected && block == inBlock && list == inList && word == inWord;
}

void DoomMapBlockGridViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    long i;
    double lowX = 0.0;
    double lowY = 0.0;
    double highX = 0.0;
    double highY = 0.0;

    if ( map == NULL || !map->getLineBlockGrid().hasHeader() ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    const DoomLineBlockGrid &grid = map->getLineBlockGrid();
    if ( blocks.isEmpty() ) {
        const Bounds2Di bounds = grid.getBounds();
        lowX = minimum.x();
        lowY = minimum.y();
        highX = maximum.x();
        highY = maximum.y();
        if ( bounds.getMinimum().x() < lowX ) {
            lowX = bounds.getMinimum().x();
        }
        if ( bounds.getMinimum().y() < lowY ) {
            lowY = bounds.getMinimum().y();
        }
        if ( bounds.getMaximum().x() > highX ) {
            highX = bounds.getMaximum().x();
        }
        if ( bounds.getMaximum().y() > highY ) {
            highY = bounds.getMaximum().y();
        }
        DoomViewerPlanView::frame(camera, Vector3Dd(lowX, lowY, minimum.z()), Vector3Dd(highX, highY, maximum.z()));
        return;
    }
    for ( i = 0; i < blocks.size(); i++ ) {
        const Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
        if ( i == 0 || bounds.getMinimum().x() < lowX ) {
            lowX = bounds.getMinimum().x();
        }
        if ( i == 0 || bounds.getMinimum().y() < lowY ) {
            lowY = bounds.getMinimum().y();
        }
        if ( i == 0 || bounds.getMaximum().x() > highX ) {
            highX = bounds.getMaximum().x();
        }
        if ( i == 0 || bounds.getMaximum().y() > highY ) {
            highY = bounds.getMaximum().y();
        }
    }
    DoomViewerPlanView::frame(camera, Vector3Dd(lowX - BLOCK_MARGIN, lowY - BLOCK_MARGIN, minimum.z()),
                              Vector3Dd(highX + BLOCK_MARGIN, highY + BLOCK_MARGIN, maximum.z()));
}

void DoomMapBlockGridViewer::draw(Camera *camera)
{
    if ( !selected || map == NULL ) {
        return;
    }
    renderer.draw(camera, map->getLineBlockGrid(), *map, blocks, lines, selectedLine, height);
}

void DoomMapBlockGridViewer::drawHud(int viewportWidth, int viewportHeight)
{
    if ( !selected || map == NULL ) {
        return;
    }
    renderer.drawHud(map->getLineBlockGrid(), *map, block, list, word, viewportWidth, viewportHeight);
}

void DoomMapBlockGridViewer::dispose()
{
    unselectAll();
    renderer.disposeGlResources();
}
