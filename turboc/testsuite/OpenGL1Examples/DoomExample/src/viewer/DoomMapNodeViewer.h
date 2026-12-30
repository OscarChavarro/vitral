#ifndef __DOOM_EXAMPLE_NODE_VIEWER__
#define __DOOM_EXAMPLE_NODE_VIEWER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Bounds2Di.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomBspNodeRenderer.h"

class Camera;
class DoomBspNode;
class DoomBspPartitionLine;
class DoomBspTree;
class DoomBspTreeLayout;
class DoomMap;
class DoomMapMedia;
class LabelImageProvider;
class OpenGL1DoomImageRenderer;
class OpenGL1DoomSurfaceListRenderer;
class RendererConfiguration;

/**
The nodes of the BSP of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows. It keeps the nodes
of the map as a binary tree (`DoomBspTree`), with its root and its drawing (`DoomBspTreeLayout`), and the box of the
vertices of the map (`DoomMap::calculateVertexBounds`), which is the window of the partition lines.

With one node selected it draws the map itself, in two parts: the sub sectors of the subtree of the node
(`DoomBspTree::getSubtreeLeaves`, `DoomMapSurfaces::ofLeaves`) with their surfaces and images and without wires,
whatever the configuration of the viewer says, and the rest of the map (`DoomMapSurfaces::withoutLeaves`) as the
configuration says, which in the plan view of the nodes is only its wires. Over them it draws the figure of the node
(`DoomBspNodePainter`, with `OpenGL1DoomBspNodeRenderer`): the frames of the boxes of its children, of the colors of
their boxes in the drawing of the tree, its partition line clipped to the box of the vertices (`DoomBspPartitionLine`),
and the arrow of its direction from the square of its origin, over the highest ceiling of the map. With all of them
selected it does the same with the root of the tree, the node where the engine starts to walk the BSP, whose subtree is
the whole map. The number of the root says `(root)`.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map, or the boxes of the
children of the selected node with what is around them.

C++ port of the `DoomMapNodeViewer` of the TypeScript port, with the OpenGL 1 renderers
(`OpenGL1DoomSurfaceListRenderer`, `OpenGL1DoomBspNodeRenderer`).
*/
class DoomMapNodeViewer
{
  public:
    /// The distance from the boxes of a node to the side of the box that the view frames, in map units
    static const double NODE_MARGIN;

  private:
    enum { NONE = -2, ALL = -1 };

    OpenGL1DoomBspNodeRenderer renderer;
    /// The map, its media and its images, not owned, or NULL
    const DoomMap *map;
    const DoomMapMedia *media;
    OpenGL1DoomImageRenderer *images;
    /// The tree of the nodes of the map and its drawing, owned, or NULL before a map
    DoomBspTree *tree;
    DoomBspTreeLayout *layout;
    Bounds2Di window;
    /// The height of the plane of the figures: the highest ceiling of the map
    double height;
    long selected;
    /// The part of the partition line of the drawn node in the window, owned, or NULL
    DoomBspPartitionLine *partition;
    /// The surfaces of the subtree of the drawn node, and those of the rest of the map, owned, or NULL
    OpenGL1DoomSurfaceListRenderer *subtree;
    OpenGL1DoomSurfaceListRenderer *rest;
    /// The renderers of a selection before, owned, whose GPU copies are released with the next frame
    ArrayList<OpenGL1DoomSurfaceListRenderer *> stale;

    /**
    The partition line and the surfaces of the subtree of the drawn node
    */
    void prepareTheDrawnNode();

    /**
    The configuration of the subtree: the one of the viewer, with its surfaces and nothing else
    */
    static void surfacesOf(const RendererConfiguration &quality, RendererConfiguration *outSurfaces);

    void releaseStale();

    DoomMapNodeViewer(const DoomMapNodeViewer &other);
    DoomMapNodeViewer &operator=(const DoomMapNodeViewer &other);

  public:
    /**
    @param provider rasterizer of the number of the node and of the words of its frames (not owned)
    */
    explicit DoomMapNodeViewer(LabelImageProvider *provider);
    ~DoomMapNodeViewer();

    /**
    Takes the nodes of a map, none of them selected
    @param inImages the images of the map, as its renderer has them; the map, the media and the images must outlive the
    selection
    */
    void setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL1DoomImageRenderer &inImages);

    /**
    The tree of the nodes of the map, or NULL before a map
    */
    const DoomBspTree *getTree() const;

    void selectAllNodes();

    /**
    Selects only a node, by its index among the nodes of the map; an index out of them selects none
    */
    void selectNode(long index);

    void unselectAll();

    BOOLEAN hasSelection() const;

    /**
    Whether a node is drawn, so that this viewer draws the map
    */
    BOOLEAN drawsTheMap() const;

    /**
    Whether a node, or all of them with -1, is what is selected
    */
    BOOLEAN isSelected(long node) const;

    /**
    The selected node, when there is only one, or NULL
    */
    const DoomBspNode *getSelectedNode() const;

    /**
    The index of the node that is drawn: the selected one, the root of the tree when all of them are selected, or
    DoomBspTree::NO_NODE
    */
    long getDrawnIndex() const;

    /**
    Whether a wall of the subtree of the drawn node scrolls
    */
    BOOLEAN hasScrollingSurfaces() const;

    /**
    Whether an image of the subtree of the drawn node is animated
    */
    BOOLEAN hasAnimatedImages() const;

    /**
    Puts a camera over the selected nodes, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the map with the subtree of the drawn node: first the subtree with its surfaces, so that the rest of the map,
    drawn as the configuration says, is hidden behind it and not over it. PRE: an OpenGL 1 context is current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    void drawMap(Camera *camera, const RendererConfiguration *quality, long tic);

    /**
    Draws the figure of the drawn node over what was drawn before, or nothing. PRE: an OpenGL 1 context is current.
    */
    void draw(Camera *camera);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the nodes is current.
    */
    void dispose();
};

#endif
