#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/doom/DoomLineBlockGridPainter.h"
#include "viewer/DoomMapBlockGridViewer.h"

constexpr double DoomMapBlockGridViewer::BLOCK_MARGIN;

DoomMapBlockGridViewer::DoomMapBlockGridViewer()
    : labelImageProvider(), renderer(&labelImageProvider), map(nullptr), height(0.0), selected(false), block(-1),
      list(-1), word(-1), blocks(), lines(), selectedLine(-1)
{
}

void DoomMapBlockGridViewer::setMap(const DoomMap &inMap)
{
    unselectAll();
    map = &inMap;
    double highest = 0.0;
    for ( int i = 0; i < inMap.getSectors().size(); i++ ) {
        const double ceiling = inMap.getSectors().get(i).getCeilingHeight();
        highest = i == 0 ? ceiling : java::Math::max(highest, ceiling);
    }
    height = highest;
}

void DoomMapBlockGridViewer::select(int inBlock, int inList, int inWord)
{
    unselectAll();
    if ( map == nullptr ) {
        return;
    }
    const DoomLineBlockGrid &grid = map->getLineBlockGrid();
    selected = true;
    block = inBlock;
    list = inList;
    word = inWord;
    const java::ArrayList<int> named = DoomLineBlockGridPainter::getSelectedBlocks(grid, inBlock, inList);
    blocks = inBlock < 0 && inList < 0 ? java::ArrayList<int>() : named;
    lines = grid.getLinesOf(named);
    selectedLine = DoomLineBlockGridPainter::getSelectedLine(grid, inList, inWord);
}

void DoomMapBlockGridViewer::unselectAll()
{
    selected = false;
    block = -1;
    list = -1;
    word = -1;
    blocks.clear();
    lines.clear();
    selectedLine = -1;
}

bool DoomMapBlockGridViewer::hasSelection() const
{
    return selected;
}

bool DoomMapBlockGridViewer::isSelected(int inBlock, int inList, int inWord) const
{
    return selected && block == inBlock && list == inList && word == inWord;
}

void DoomMapBlockGridViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    if ( map == nullptr || !map->getLineBlockGrid().hasHeader() ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    const DoomLineBlockGrid &grid = map->getLineBlockGrid();
    if ( blocks.isEmpty() ) {
        const Bounds2Di bounds = grid.getBounds();
        DoomViewerPlanView::frame(camera,
            Vector3Dd(java::Math::min(minimum.x(), static_cast<double>(bounds.getMinimum().x())),
                java::Math::min(minimum.y(), static_cast<double>(bounds.getMinimum().y())), minimum.z()),
            Vector3Dd(java::Math::max(maximum.x(), static_cast<double>(bounds.getMaximum().x())),
                java::Math::max(maximum.y(), static_cast<double>(bounds.getMaximum().y())), maximum.z()));
        return;
    }
    double lowX = java::Double::POSITIVE_INFINITY;
    double lowY = java::Double::POSITIVE_INFINITY;
    double highX = java::Double::NEGATIVE_INFINITY;
    double highY = java::Double::NEGATIVE_INFINITY;
    for ( int i = 0; i < blocks.size(); i++ ) {
        const Bounds2Di bounds = grid.getBlockBounds(blocks.get(i));
        lowX = java::Math::min(lowX, static_cast<double>(bounds.getMinimum().x()));
        lowY = java::Math::min(lowY, static_cast<double>(bounds.getMinimum().y()));
        highX = java::Math::max(highX, static_cast<double>(bounds.getMaximum().x()));
        highY = java::Math::max(highY, static_cast<double>(bounds.getMaximum().y()));
    }
    DoomViewerPlanView::frame(camera,
        Vector3Dd(lowX - BLOCK_MARGIN, lowY - BLOCK_MARGIN, minimum.z()),
        Vector3Dd(highX + BLOCK_MARGIN, highY + BLOCK_MARGIN, maximum.z()));
}

void DoomMapBlockGridViewer::draw(Camera *camera)
{
    if ( !selected || map == nullptr ) {
        return;
    }
    renderer.draw(camera, map->getLineBlockGrid(), *map, blocks, lines, selectedLine, height);
}

void DoomMapBlockGridViewer::drawHud(int viewportWidth, int viewportHeight)
{
    if ( !selected || map == nullptr ) {
        return;
    }
    renderer.drawHud(map->getLineBlockGrid(), *map, block, list, word, viewportWidth, viewportHeight);
}

void DoomMapBlockGridViewer::dispose()
{
    unselectAll();
    renderer.disposeGlResources();
}
