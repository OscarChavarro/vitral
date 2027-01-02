#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/render/BinaryTreeLayout.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeSource.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceListRenderer.h"
#include "viewer/DoomMapNodeViewer.h"

constexpr double DoomMapNodeViewer::NODE_MARGIN;
constexpr int DoomMapNodeViewer::NONE;
constexpr int DoomMapNodeViewer::ALL;

DoomMapNodeViewer::DoomMapNodeViewer()
    : labelImageProvider(), renderer(&labelImageProvider), map(nullptr), media(nullptr), images(nullptr),
      tree(nullptr), layout(nullptr), window(), height(0.0), selected(NONE), partition(nullptr), subtree(nullptr),
      rest(nullptr), stale()
{
}

DoomMapNodeViewer::~DoomMapNodeViewer()
{
    unselectAll();
    for ( int i = 0; i < stale.size(); i++ ) {
        delete stale.get(i);
    }
    delete layout;
    delete tree;
}

void DoomMapNodeViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL4DoomImageRenderer &inImages)
{
    unselectAll();
    map = &inMap;
    media = &inMedia;
    images = &inImages;
    delete layout;
    delete tree;
    tree = new DoomBspTree(inMap.getNodes());
    layout = new BinaryTreeLayout(DoomBspTreeSource(*tree));
    window = inMap.calculateVertexBounds();
    double highest = 0.0;
    for ( int i = 0; i < inMap.getSectors().size(); i++ ) {
        const double ceiling = inMap.getSectors().get(i).getCeilingHeight();
        highest = i == 0 ? ceiling : java::Math::max(highest, ceiling);
    }
    height = highest;
}

const DoomBspTree *DoomMapNodeViewer::getTree() const
{
    return tree;
}

void DoomMapNodeViewer::selectAllNodes()
{
    unselectAll();
    selected = ALL;
    prepareTheDrawnNode();
}

void DoomMapNodeViewer::selectNode(int index)
{
    unselectAll();
    if ( tree == nullptr || index < 0 || index >= tree->getNumberOfNodes() ) {
        return;
    }
    selected = index;
    prepareTheDrawnNode();
}

void DoomMapNodeViewer::prepareTheDrawnNode()
{
    const int index = getDrawnIndex();
    if ( index < 0 || map == nullptr || media == nullptr || images == nullptr ) {
        return;
    }
    partition = DoomBspPartitionLine::clip(tree->getNode(index), window);
    const java::ArrayList<int> leaves = tree->getSubtreeLeaves(index);
    subtree = new OpenGL4DoomSurfaceListRenderer(DoomMapSurfaces::ofLeaves(*map, *media, leaves), *images);
    rest = new OpenGL4DoomSurfaceListRenderer(DoomMapSurfaces::withoutLeaves(*map, *media, leaves), *images);
}

void DoomMapNodeViewer::unselectAll()
{
    selected = NONE;
    delete partition;
    partition = nullptr;
    if ( subtree != nullptr ) {
        stale.add(subtree);
    }
    if ( rest != nullptr ) {
        stale.add(rest);
    }
    subtree = nullptr;
    rest = nullptr;
}

bool DoomMapNodeViewer::hasSelection() const
{
    return selected != NONE;
}

bool DoomMapNodeViewer::drawsTheMap() const
{
    return subtree != nullptr && rest != nullptr;
}

bool DoomMapNodeViewer::isSelected(int node) const
{
    return hasSelection() && selected == (node < 0 ? ALL : node);
}

const DoomBspNode *DoomMapNodeViewer::getSelectedNode() const
{
    return tree == nullptr || selected < 0 ? nullptr : &tree->getNode(selected);
}

int DoomMapNodeViewer::getDrawnIndex() const
{
    if ( tree == nullptr || selected == NONE ) {
        return DoomBspTree::NO_NODE;
    }
    return selected == ALL ? tree->getRoot() : selected;
}

bool DoomMapNodeViewer::hasScrollingSurfaces() const
{
    return subtree != nullptr && subtree->hasScrollingSurfaces();
}

bool DoomMapNodeViewer::hasAnimatedImages() const
{
    return subtree != nullptr && subtree->hasAnimatedImages();
}

void DoomMapNodeViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    const DoomBspNode *node = getSelectedNode();
    if ( node == nullptr ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    const Bounds2Di &right = node->getRightBounds();
    const Bounds2Di &left = node->getLeftBounds();
    DoomViewerPlanView::frame(camera,
        Vector3Dd(java::Math::min(right.getMinimum().x(), left.getMinimum().x()) - NODE_MARGIN,
            java::Math::min(right.getMinimum().y(), left.getMinimum().y()) - NODE_MARGIN, minimum.z()),
        Vector3Dd(java::Math::max(right.getMaximum().x(), left.getMaximum().x()) + NODE_MARGIN,
            java::Math::max(right.getMaximum().y(), left.getMaximum().y()) + NODE_MARGIN, maximum.z()));
}

void DoomMapNodeViewer::drawMap(Camera *camera, const RendererConfiguration &quality, int tic)
{
    releaseStale();
    if ( subtree == nullptr || rest == nullptr ) {
        return;
    }
    const RendererConfiguration surfaces = surfacesOf(quality);
    subtree->draw(camera, &surfaces, tic);
    rest->draw(camera, &quality, tic);
}

void DoomMapNodeViewer::draw(Camera *camera)
{
    const int index = getDrawnIndex();
    if ( tree == nullptr || index < 0 ) {
        return;
    }
    renderer.draw(camera, index, index == tree->getRoot(), tree->getNode(index), partition, height,
        layout->getChildColor(index, 0), layout->getChildColor(index, 1));
}

RendererConfiguration DoomMapNodeViewer::surfacesOf(const RendererConfiguration &quality)
{
    RendererConfiguration surfaces = quality.clone();
    surfaces.setSurfaces(true);
    surfaces.setWires(false);
    surfaces.setPoints(false);
    surfaces.setBoundingVolume(false);
    surfaces.setNormals(false);
    surfaces.setTrianglesNormals(false);
    surfaces.setSelectionCorners(false);
    return surfaces;
}

void DoomMapNodeViewer::releaseStale()
{
    for ( int i = 0; i < stale.size(); i++ ) {
        stale.get(i)->release();
        delete stale.get(i);
    }
    stale.clear();
}

void DoomMapNodeViewer::dispose()
{
    unselectAll();
    releaseStale();
    renderer.disposeGlResources();
}
