#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspPartitionLine.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPlanView.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/render/BinaryTreeLayout.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeSource.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceListRenderer.h"
#include "viewer/DoomMapNodeViewer.h"

const double DoomMapNodeViewer::NODE_MARGIN = 256.0;

DoomMapNodeViewer::DoomMapNodeViewer(LabelImageProvider *provider)
    : renderer(provider), map(NULL), media(NULL), images(NULL), tree(NULL), layout(NULL), window(), height(0.0),
      selected(NONE), partition(NULL), subtree(NULL), rest(NULL), stale()
{
}

DoomMapNodeViewer::~DoomMapNodeViewer()
{
    long i;

    delete tree;
    delete layout;
    delete partition;
    delete subtree;
    delete rest;
    for ( i = 0; i < stale.size(); i++ ) {
        delete stale.get(i);
    }
}

void DoomMapNodeViewer::setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL1DoomImageRenderer &inImages)
{
    long i;
    double highest = 0.0;

    unselectAll();
    map = &inMap;
    media = &inMedia;
    images = &inImages;
    delete tree;
    delete layout;
    tree = new DoomBspTree(inMap.getNodes());
    layout = new BinaryTreeLayout(DoomBspTreeSource(*tree));
    window = inMap.calculateVertexBounds();
    for ( i = 0; i < inMap.getSectors().size(); i++ ) {
        const double ceiling = inMap.getSectors().get(i).getCeilingHeight();
        if ( i == 0 || ceiling > highest ) {
            highest = ceiling;
        }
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

void DoomMapNodeViewer::selectNode(long index)
{
    unselectAll();
    if ( tree == NULL || index < 0 || index >= tree->getNumberOfNodes() ) {
        return;
    }
    selected = index;
    prepareTheDrawnNode();
}

void DoomMapNodeViewer::prepareTheDrawnNode()
{
    const long index = getDrawnIndex();

    if ( index < 0 || map == NULL || media == NULL || images == NULL ) {
        return;
    }
    partition = DoomBspPartitionLine::clip(tree->getNode(index), window);
    const ArrayList<long> leaves = tree->getSubtreeLeaves(index);
    subtree = new OpenGL1DoomSurfaceListRenderer(DoomMapSurfaces::ofLeaves(*map, *media, leaves), *images);
    rest = new OpenGL1DoomSurfaceListRenderer(DoomMapSurfaces::withoutLeaves(*map, *media, leaves), *images);
}

void DoomMapNodeViewer::unselectAll()
{
    selected = NONE;
    delete partition;
    partition = NULL;
    if ( subtree != NULL ) {
        stale.add(subtree);
    }
    if ( rest != NULL ) {
        stale.add(rest);
    }
    subtree = NULL;
    rest = NULL;
}

BOOLEAN DoomMapNodeViewer::hasSelection() const
{
    return selected != NONE;
}

BOOLEAN DoomMapNodeViewer::drawsTheMap() const
{
    return subtree != NULL && rest != NULL;
}

BOOLEAN DoomMapNodeViewer::isSelected(long node) const
{
    return hasSelection() && selected == (node < 0 ? (long)ALL : node);
}

const DoomBspNode *DoomMapNodeViewer::getSelectedNode() const
{
    if ( tree == NULL || selected < 0 ) {
        return NULL;
    }
    return &tree->getNode(selected);
}

long DoomMapNodeViewer::getDrawnIndex() const
{
    if ( tree == NULL || selected == NONE ) {
        return DoomBspTree::NO_NODE;
    }
    if ( selected == ALL ) {
        return tree->getRoot();
    }
    return selected;
}

BOOLEAN DoomMapNodeViewer::hasScrollingSurfaces() const
{
    return subtree != NULL && subtree->hasScrollingSurfaces();
}

BOOLEAN DoomMapNodeViewer::hasAnimatedImages() const
{
    return subtree != NULL && subtree->hasAnimatedImages();
}

void DoomMapNodeViewer::lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const
{
    const DoomBspNode *node = getSelectedNode();

    if ( node == NULL ) {
        DoomViewerPlanView::frame(camera, minimum, maximum);
        return;
    }
    const Bounds2Di &right = node->getRightBounds();
    const Bounds2Di &left = node->getLeftBounds();
    DoomViewerPlanView::frame(camera,
        Vector3Dd(Math::min(right.getMinimum().x(), left.getMinimum().x()) - NODE_MARGIN,
                  Math::min(right.getMinimum().y(), left.getMinimum().y()) - NODE_MARGIN, minimum.z()),
        Vector3Dd(Math::max(right.getMaximum().x(), left.getMaximum().x()) + NODE_MARGIN,
                  Math::max(right.getMaximum().y(), left.getMaximum().y()) + NODE_MARGIN, maximum.z()));
}

void DoomMapNodeViewer::drawMap(Camera *camera, const RendererConfiguration *quality, long tic)
{
    releaseStale();
    if ( subtree == NULL || rest == NULL ) {
        return;
    }
    RendererConfiguration surfaces;
    surfacesOf(*quality, &surfaces);
    subtree->draw(camera, &surfaces, tic);
    rest->draw(camera, quality, tic);
}

void DoomMapNodeViewer::draw(Camera *camera)
{
    const long index = getDrawnIndex();
    ColorRgb rightColor;
    ColorRgb leftColor;

    if ( tree == NULL || index < 0 ) {
        return;
    }
    const BOOLEAN hasRightColor = layout->getChildColor(index, 0, &rightColor);
    const BOOLEAN hasLeftColor = layout->getChildColor(index, 1, &leftColor);
    renderer.draw(camera, index, index == tree->getRoot(), tree->getNode(index), partition, height,
                  hasRightColor ? &rightColor : NULL, hasLeftColor ? &leftColor : NULL);
}

void DoomMapNodeViewer::surfacesOf(const RendererConfiguration &quality, RendererConfiguration *outSurfaces)
{
    outSurfaces->cloneFrom(quality);
    outSurfaces->setSurfaces(TRUE);
    outSurfaces->setWires(FALSE);
    outSurfaces->setPoints(FALSE);
    outSurfaces->setBoundingVolume(FALSE);
    outSurfaces->setNormals(FALSE);
    outSurfaces->setTrianglesNormals(FALSE);
    outSurfaces->setSelectionCorners(FALSE);
}

void DoomMapNodeViewer::releaseStale()
{
    long i;

    for ( i = 0; i < stale.size(); i++ ) {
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
