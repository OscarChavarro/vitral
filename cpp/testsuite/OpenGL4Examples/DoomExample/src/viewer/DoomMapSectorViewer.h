#ifndef __DOOM_EXAMPLE_DOOM_MAP_SECTOR_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_SECTOR_VIEWER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

class Camera;
class DoomMap;
class DoomMapMedia;
class DoomSector;
class OpenGL4DoomImageRenderer;
class OpenGL4DoomSurfaceListRenderer;
class RendererConfiguration;

/**
The sectors of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows. With one sector selected it
draws the map itself, in two parts: the sector with its surfaces (its floor, its ceiling and the walls that face it,
`DoomMapSurfaces::ofSector`) with their images and without wires, whatever the configuration of the viewer says, and the
rest of the map (`DoomMapSurfaces::withoutSector`) as the configuration says, which in the plan view of the sectors is
only its wires. With all of them selected it draws nothing, and the viewer draws its map as the configuration says.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map or the selected
sector with what is around it, and `pick` finds the sector of the surface under the pointer (`DoomMapWallPicker`), in the
plan view and at the eyes of the player.

C++ port of TypeScript's `DoomMapSectorViewer`.
C++ port note: the renderers of a selection before are kept until the next frame or `dispose`, which release their GPU
copies with the context current, and the destructor deletes them.
*/
class DoomMapSectorViewer
{
  public:
    /// The distance from a sector to the side of the box that the view frames, in map units
    static constexpr double SECTOR_MARGIN = 256.0;

  private:
    static constexpr int NONE = -2;
    static constexpr int ALL = -1;

    const DoomMap *map;
    const DoomMapMedia *media;
    OpenGL4DoomImageRenderer *images;
    int selected;
    /// The surfaces of the selected sector, and those of the rest of the map, or null
    OpenGL4DoomSurfaceListRenderer *sector;
    OpenGL4DoomSurfaceListRenderer *rest;
    /// The renderers of a selection before, whose GPU copies are released with the next frame
    java::ArrayList<OpenGL4DoomSurfaceListRenderer *> stale;

    void releaseStale();

    DoomMapSectorViewer(const DoomMapSectorViewer &other);
    DoomMapSectorViewer &operator=(const DoomMapSectorViewer &other);

  public:
    DoomMapSectorViewer();
    ~DoomMapSectorViewer();

    /**
    The configuration of a sector alone: the one of the viewer, with its surfaces and nothing else, which the viewer of
    the REJECT matrix also gives to its two sectors
    */
    static RendererConfiguration surfacesOf(const RendererConfiguration &quality);

    /**
    Takes the sectors of a map, none of them selected. The map, its media and its images must outlive the selection
    @param inImages the images of the map, as its renderer has them
    */
    void setMap(const DoomMap &inMap, const DoomMapMedia &inMedia, OpenGL4DoomImageRenderer &inImages);

    void selectAllSectors();

    /**
    Selects only a sector, by its index among the sectors of the map; an index out of them selects none
    */
    void selectSector(int index);

    void unselectAll();

    bool hasSelection() const;

    /**
    Whether one sector is selected, so that this viewer draws the map
    */
    bool drawsTheMap() const;

    /**
    The selected sector, when there is only one, or null
    */
    const DoomSector *getSelectedSector() const;

    /**
    Whether a sector, or all of them with -1, is what is selected
    */
    bool isSelected(int sectorIndex) const;

    /**
    Whether a wall of the selected sector scrolls
    */
    bool hasScrollingSurfaces() const;

    /**
    Whether an image of the selected sector is animated
    */
    bool hasAnimatedImages() const;

    /**
    The sector of the surface under the pointer, in any view of the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @return the index of the sector among the sectors of the map, or -1 when there is none
    */
    int pick(Camera *camera, double x, double y) const;

    /**
    Puts a camera over the selected sectors, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    void lookFromAbove(Camera *camera, const Vector3Dd &minimum, const Vector3Dd &maximum) const;

    /**
    Draws the map with its selected sector: first the sector with its surfaces, so that the rest of the map, drawn as
    the configuration says, is hidden behind it and not over it. PRE: an OpenGL 4 context is current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    void draw(Camera *camera, const RendererConfiguration &quality, int tic);

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the sectors is current.
    */
    void dispose();
};

#endif
