#ifndef __DOOM_EXAMPLE_DOOM_MAP_SECTOR_REACH_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_SECTOR_REACH_VIEWER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/GlfwLabelImageProvider.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomMapLineRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomSectorReachPairRenderer.h"

class Camera;
class DoomMap;
class DoomMapMedia;
class DoomSectorReachPair;
class OpenGL4DoomImageRenderer;
class OpenGL4DoomSurfaceListRenderer;
class RendererConfiguration;

/**
The REJECT matrix of a map of the Doom engine (`DoomSectorReachRejectionTable`) in the scene of the map that
`DoomMapViewer` shows. The matrix itself is drawn by its host (a presenter of hexViewer draws it with
`DoomSectorReachRejectionTablePainter`), which chooses one of its cells: a pair of sectors (`DoomSectorReachPair`).

With a cell chosen it draws the map in two parts, as `DoomMapSectorViewer` does for one sector: the two sectors with their
surfaces (`DoomMapSurfaces::ofSectors`) with their images and without wires, whatever the configuration of the viewer
says, and the rest of the map (`DoomMapSurfaces::withoutSectors`) as the configuration says, which in its plan view is
only its wires. Over them the sight line from the center of the first sector to the center of the second one is a yellow
line of the map with the numbers of both sectors at its ends (`OpenGL4DoomMapLineRenderer`), and the HUD says which
sectors they are and what the bit of the pair says (`OpenGL4DoomSectorReachPairRenderer`). With the matrix selected and
no cell chosen it draws nothing, and the viewer draws its map as the configuration says.

The plan view (`DoomViewerPlanView`) frames both sectors with what is around them, or the whole map.

C++ port of TypeScript's `DoomMapSectorReachViewer`.
C++ port note: the chosen cell is owned, and the renderers of a selection before are kept until the next frame or
`dispose`, which release their GPU copies with the context current, and the destructor deletes them.
*/
class DoomMapSectorReachViewer
{
  public:
    /// The distance from the sectors to the side of the box that the view frames, in map units
    static constexpr double PAIR_MARGIN = 256.0;

  private:
    GlfwLabelImageProvider labelImageProvider;
    OpenGL4DoomMapLineRenderer lineRenderer;
    OpenGL4DoomSectorReachPairRenderer pairRenderer;
    const DoomMap *map;
    const DoomMapMedia *media;
    OpenGL4DoomImageRenderer *images;
    /// Whether the matrix is selected
    bool selected;
    /// The chosen cell, or null
    DoomSectorReachPair *pair;
    /// The surfaces of the two sectors of the cell, and those of the rest of the map, or null
    OpenGL4DoomSurfaceListRenderer *sectors;
    OpenGL4DoomSurfaceListRenderer *rest;
    /// The renderers of a selection before, whose GPU copies are released with the next frame
    java::ArrayList<OpenGL4DoomSurfaceListRenderer *> stale;

    void releaseStale();

    DoomMapSectorReachViewer(const DoomMapSectorReachViewer &other);
    DoomMapSectorReachViewer &operator=(const DoomMapSectorReachViewer &other);

  public:
    DoomMapSectorReachViewer();
    ~DoomMapSectorReachViewer();

    /**
    Takes the REJECT matrix of a map, not selected. The map, its media and its images must outlive the selection
    @param inImages the images of the map, as its renderer has them
    */
    void setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL4DoomImageRenderer &inImages);

    /**
    Selects the matrix without a cell
    */
    void selectTable();

    /**
    Selects the matrix with one of its cells; a pair that is not a cell (DoomSectorReachPair::isValid) selects the
    matrix alone
    @param from the sector where the monster is, the row of the cell
    @param to the sector of its target, the column of the cell
    */
    void selectPair(int from, int to);

    void unselectAll();

    bool hasSelection() const;

    /**
    Whether a cell is what is selected, or the matrix alone with -1
    */
    bool isSelected(int from, int to) const;

    /**
    Whether a cell is chosen, so that this viewer draws the map
    */
    bool drawsTheMap() const;

    /**
    The chosen cell, or null
    */
    const DoomSectorReachPair *getPair() const;

    /**
    Whether a wall of the two sectors scrolls
    */
    bool hasScrollingSurfaces() const;

    /**
    Whether an image of the two sectors is animated
    */
    bool hasAnimatedImages() const;

    /**
    Puts a camera over the two sectors of the chosen cell, or over the whole map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the map with the two sectors of the chosen cell: first the sectors with their surfaces, so that the rest of
    the map, drawn as the configuration says, is hidden behind them and not over them. PRE: an OpenGL 4 context is
    current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    void drawMap(Camera *camera, const RendererConfiguration &quality, int tic);

    /**
    Draws the sight line of the chosen cell over everything that was drawn before, with the numbers of its sectors.
    PRE: an OpenGL 4 context is current.
    */
    void draw(Camera *camera);

    /**
    Draws the rows of the chosen cell in the upper left corner of the view. PRE: an OpenGL 4 context is current.
    */
    void drawHud(int viewportWidth, int viewportHeight);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the matrix is current.
    */
    void dispose();
};

#endif
