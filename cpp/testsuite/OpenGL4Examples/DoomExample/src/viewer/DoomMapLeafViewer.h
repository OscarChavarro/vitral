#ifndef __DOOM_EXAMPLE_DOOM_MAP_LEAF_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_LEAF_VIEWER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomBspLeafRenderer.h"

class Camera;
class DoomBspLeafBoundary;
class DoomBspTree;
class DoomMap;
class DoomMapMedia;
class OpenGL4DoomImageRenderer;
class OpenGL4DoomSurfaceListRenderer;
class RendererConfiguration;

/**
The leaves of the BSP of a map of the Doom engine (its sub sectors) in the scene of the map that `DoomMapViewer` shows.
It keeps the boundary of each leaf (`DoomBspLeafBoundary`: the walls, on its line segments, and the openings, on the
partition lines of the nodes above it), made from their convex polygons (`DoomBspLeafPolygons`) the first time they are
selected.

With one leaf selected it draws the map itself, in two parts: the leaf (`DoomMapSurfaces::ofLeaves`) with its surfaces
and images and without wires, whatever the configuration of the viewer says, and the rest of the map
(`DoomMapSurfaces::withoutLeaves`) as the configuration says, which in the plan view of the leaves is only its wires.
Over them it draws the figure of the leaf (`DoomBspLeafPainter`, with `OpenGL4DoomBspLeafRenderer`): its walls in
yellow with a mark into the leaf, its openings in dashed cyan with the node of each one, its name at its center, and its
table in the upper left corner. With all of them selected it draws the whole map with its surfaces and every leaf over
it, thin, with the names of those that are wide enough on the screen.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map, or the selected
leaf with what is around it, and `pick` finds the leaf of the surface under the pointer (`DoomMapWallPicker`), in the
plan view and at the eyes of the player.

C++ port of TypeScript's `DoomMapLeafViewer`.
C++ port note: the renderers of a selection before are kept until the next frame or `dispose`, which release their GPU
copies with the context current, and the destructor deletes them; the tree and the boundaries are owned.
*/
class DoomMapLeafViewer
{
  public:
    /// The distance from a leaf to the side of the box that the view frames, in map units
    static constexpr double LEAF_MARGIN = 256.0;

  private:
    static constexpr int NONE = -2;
    static constexpr int ALL = -1;

    GlfwLabelImageProvider labelImageProvider;
    OpenGL4DoomBspLeafRenderer renderer;
    const DoomMap *map;
    const DoomMapMedia *media;
    OpenGL4DoomImageRenderer *images;
    DoomBspTree *tree;
    /// The boundaries of the leaves, made the first time a leaf is selected, or empty before
    java::ArrayList<const DoomBspLeafBoundary *> boundaries;
    int selected;
    /// The surfaces of the selected leaves, and those of the rest of the map, or null
    OpenGL4DoomSurfaceListRenderer *leaves;
    OpenGL4DoomSurfaceListRenderer *rest;
    /// The renderers of a selection before, whose GPU copies are released with the next frame
    java::ArrayList<OpenGL4DoomSurfaceListRenderer *> stale;

    /**
    The boundaries of the leaves, and the surfaces of the selected ones and of the rest of the map
    */
    void prepareTheSurfaces();
    void ensureBoundaries();
    void deleteBoundaries();

    /**
    The configuration of the selected leaves: the one of the viewer, with its surfaces and nothing else
    */
    static RendererConfiguration surfacesOf(const RendererConfiguration &quality);
    void releaseStale();

    DoomMapLeafViewer(const DoomMapLeafViewer &other);
    DoomMapLeafViewer &operator=(const DoomMapLeafViewer &other);

  public:
    DoomMapLeafViewer();
    ~DoomMapLeafViewer();

    /**
    Takes the leaves of a map, none of them selected. The map, its media and its images must outlive the selection
    @param inImages the images of the map, as its renderer has them
    */
    void setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL4DoomImageRenderer &inImages);

    void selectAllLeaves();

    /**
    Selects only a leaf, by its index among the leaves of the map; an index out of them selects none
    */
    void selectLeaf(int index);

    void unselectAll();

    bool hasSelection() const;

    /**
    Whether leaves are drawn, so that this viewer draws the map
    */
    bool drawsTheMap() const;

    /**
    Whether a leaf, or all of them with -1, is what is selected
    */
    bool isSelected(int leaf) const;

    /**
    The boundary of the selected leaf, when there is only one, or null
    */
    const DoomBspLeafBoundary *getSelectedBoundary() const;

    /**
    Whether a wall of the selected leaves scrolls
    */
    bool hasScrollingSurfaces() const;

    /**
    Whether an image of the selected leaves is animated
    */
    bool hasAnimatedImages() const;

    /**
    The leaf of the surface under a pixel, in the plan view and at the eyes of the player
    @return the index of the leaf among the leaves of the map, or -1 for none
    */
    int pick(Camera *camera, double x, double y) const;

    /**
    Puts a camera over the selected leaves, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the map with the selected leaves: first the leaves with their surfaces, so that the rest of the map, drawn as
    the configuration says, is hidden behind them and not over them. PRE: an OpenGL 4 context is current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    void drawMap(Camera *camera, const RendererConfiguration &quality, int tic);

    /**
    Draws the figures of the selected leaves over what was drawn before, or nothing. PRE: an OpenGL 4 context is
    current.
    @param selectedLineSegment a line segment of the selected leaf whose row of its table is white, or -1 for none
    */
    void draw(Camera *camera, int selectedLineSegment = -1);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the leaves is current.
    */
    void dispose();
};

#endif
