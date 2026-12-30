#ifndef __OPN_GL_1_DOOM_THING_VWR_RND__
#define __OPN_GL_1_DOOM_THING_VWR_RND__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/render/doom/DoomMapThingPainter.h"

class Camera;
class DoomMap;
class DoomPlayerMotion;

/**
The OpenGL 1 member of the family of the `DoomMapThingViewerRenderer`s (`Jogl4DoomMapThingViewerRenderer`,
`WebGLDoomMapThingViewerRenderer`, `OpenGL4DoomMapThingViewerRenderer`, `OpenGL1DoomMapThingViewerRenderer`).

The things of a map of the Doom engine in the scene of the map that a `DoomMapViewer` shows: the blocks of
`DoomMapThingPainter`, drawn with `OpenGL1DoomMapThingRenderer`, standing on the floor of the sector of each thing
and facing its angle. It draws the things that are selected (all of them, one of them or none) and, when it is given
one, the player that walks on the map: a yellow arrow three times as long as the arrow of a start of a player, where
the player is and facing where it looks. A host that shows the scene from above (the free camera) draws them over
it, clearing the depth buffer first so that the walls and the ceilings do not hide them; at the eyes of the player
they are in the scene, behind the walls that are in front of them.

C++ port note: counterpart, for the fixed function pipeline, of Java's
`vsdk.toolkit.render.jogl.Jogl4DoomMapThingViewerRenderer` and of the
`OpenGL4DoomMapThingViewerRenderer` of the cpp port.
C++ port note: the things are not copied nor owned: the scene of the map
keeps them, and `setMap` is called again when the scene changes.
*/
class OpenGL1DoomMapThingViewerRenderer
{
  public:
    /// The length of the arrow of the player, in map units
    static const double PLAYER_SIZE;
    /// The length of the block of a thing, in map units
    static const double THING_SIZE;

  private:
    DoomMapThingPainter playerPainter;
    DoomMapThingPainter thingPainter;
    const ArrayList<DoomMapThing> *things;
    /// The height of the floor under each thing
    ArrayList<long> floors;
    /// The indexes of the selected things, in the order of the map
    ArrayList<long> selected;

    long thingCount() const;

    // C++ port note: not copied (`= delete` in the cpp port): declared, private, not defined
    OpenGL1DoomMapThingViewerRenderer(const OpenGL1DoomMapThingViewerRenderer &other);
    OpenGL1DoomMapThingViewerRenderer &operator=(const OpenGL1DoomMapThingViewerRenderer &other);

  public:
    OpenGL1DoomMapThingViewerRenderer();

    /**
    Takes the things of a map, none of them selected
    @param inThings the things, not owned: they must outlive their use here
    */
    void setMap(const DoomMap &map, const ArrayList<DoomMapThing> &inThings);

    /**
    The height of the floor of the sector where a point of a map is
    */
    static long floorHeightAt(const DoomMap &map, const Vector2Di &point);

    void selectAllThings();

    /**
    Selects only a thing, by its index among the things of the map; an index out of them selects none
    */
    void selectThing(long index);

    void unselectAllThings();

    long getSelectedThingCount() const;

    /**
    Draws the selected things and the player, if any. PRE: an OpenGL 1 context is current.
    @param player the player that walks on the map, or NULL to draw no arrow for it
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    void draw(Camera *camera, const DoomPlayerMotion *player, BOOLEAN overTheScene);

    /**
    Releases the GPU objects of the blocks. PRE: the OpenGL context that drew them is current.
    */
    void dispose();
};

#endif
