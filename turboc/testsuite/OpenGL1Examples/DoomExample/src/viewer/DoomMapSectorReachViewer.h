#ifndef __DOOM_EXAMPLE_REACH_VIEWER__
#define __DOOM_EXAMPLE_REACH_VIEWER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomMapLineRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomSectorReachPairRenderer.h"

class Camera;
class DoomMap;
class DoomMapMedia;
class DoomSectorReachPair;
class LabelImageProvider;
class OpenGL1DoomImageRenderer;
class OpenGL1DoomSurfaceListRenderer;
class RendererConfiguration;

/**
The REJECT matrix of a map of the Doom engine (`DoomSectorReachRejectionTable`) in the scene of the map that
`DoomMapViewer` shows. The matrix itself is drawn by its host (a presenter of hexViewer draws it with
`DoomSectorReachRejectionTablePainter`), which chooses one of its cells: a pair of sectors (`DoomSectorReachPair`).

With a cell chosen it draws the map in two parts, as `DoomMapSectorViewer` does for one sector: the two sectors with
their surfaces (`DoomMapSurfaces::ofSectors`) with their images and without wires, whatever the configuration of the
viewer says, and the rest of the map (`DoomMapSurfaces::withoutSectors`) as the configuration says, which in its plan
view is only its wires. Over them the sight line from the center of the first sector to the center of the second one
is a yellow line of the map with the numbers of both sectors at its ends (`OpenGL1DoomMapLineRenderer`), and the HUD
says which sectors they are and what the bit of the pair says (`OpenGL1DoomSectorReachPairRenderer`). With the matrix
selected and no cell chosen it draws nothing, and the viewer draws its map as the configuration says.

The plan view (`DoomViewerPlanView`) frames both sectors with what is around them, or the whole map.

C++ port of the `DoomMapSectorReachViewer` of the TypeScript port, with the OpenGL 1 renderers
(`OpenGL1DoomSurfaceListRenderer`, `OpenGL1DoomMapLineRenderer`, `OpenGL1DoomSectorReachPairRenderer`).
*/
class DoomMapSectorReachViewer
{
  public:
    /// The distance from the sectors to the side of the box that the view frames, in map units
    static const double PAIR_MARGIN;

  private:
    OpenGL1DoomMapLineRenderer lineRenderer;
    OpenGL1DoomSectorReachPairRenderer pairRenderer;
    /// The map, its media and its images, not owned, or NULL
    const DoomMap *map;
    const DoomMapMedia *media;
    OpenGL1DoomImageRenderer *images;
    /// Whether the matrix is selected
    BOOLEAN selected;
    /// The chosen cell, owned, or NULL
    DoomSectorReachPair *pair;
    /// The surfaces of the two sectors of the cell, and those of the rest of the map, owned, or NULL
    OpenGL1DoomSurfaceListRenderer *sectors;
    OpenGL1DoomSurfaceListRenderer *rest;
    /// The renderers of a selection before, owned, whose GPU copies are released with the next frame
    ArrayList<OpenGL1DoomSurfaceListRenderer *> stale;

    void releaseStale();

    DoomMapSectorReachViewer(const DoomMapSectorReachViewer &other);
    DoomMapSectorReachViewer &operator=(const DoomMapSectorReachViewer &other);

  public:
    /**
    @param provider rasterizer of the numbers of the sectors and of the rows of the HUD (not owned)
    */
    explicit DoomMapSectorReachViewer(LabelImageProvider *provider);
    ~DoomMapSectorReachViewer();

    /**
    Takes the REJECT matrix of a map, not selected
    @param inImages the images of the map, as its renderer has them; the map, the media and the images must outlive the
    selection
    */
    void setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL1DoomImageRenderer &inImages);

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
    void selectPair(long from, long to);

    void unselectAll();

    BOOLEAN hasSelection() const;

    /**
    Whether a cell is what is selected, or the matrix alone with -1
    */
    BOOLEAN isSelected(long from, long to) const;

    /**
    Whether a cell is chosen, so that this viewer draws the map
    */
    BOOLEAN drawsTheMap() const;

    /**
    The chosen cell, or NULL
    */
    const DoomSectorReachPair *getPair() const;

    /**
    Whether a wall of the two sectors scrolls
    */
    BOOLEAN hasScrollingSurfaces() const;

    /**
    Whether an image of the two sectors is animated
    */
    BOOLEAN hasAnimatedImages() const;

    /**
    Puts a camera over the two sectors of the chosen cell, or over the whole map, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the map with the two sectors of the chosen cell: first the sectors with their surfaces, so that the rest of
    the map, drawn as the configuration says, is hidden behind them and not over them. PRE: an OpenGL 1 context is
    current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    void drawMap(Camera *camera, const RendererConfiguration *quality, long tic);

    /**
    Draws the sight line of the chosen cell over everything that was drawn before, with the numbers of its sectors.
    PRE: an OpenGL 1 context is current.
    */
    void draw(Camera *camera);

    /**
    Draws the rows of the chosen cell in the upper left corner of the view. PRE: an OpenGL 1 context is current.
    */
    void drawHud(int viewportWidth, int viewportHeight);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the matrix is current.
    */
    void dispose();
};

#endif
