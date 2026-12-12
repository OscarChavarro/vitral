#ifndef __DOOM_EXAMPLE_DOOM_MAP_THING_VIEWER__
#define __DOOM_EXAMPLE_DOOM_MAP_THING_VIEWER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/render/doom/DoomMapThingPainter.h"

class Camera;
class DoomMap;
class DoomPlayerMotion;

/**
The things of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows: the blocks of
`DoomMapThingPainter`, drawn with `OpenGL4DoomMapThingRenderer`, standing on the floor of the sector of each thing and
facing its angle. It draws the things that are selected (all of them, one of them or none) and, when it is given one,
the player that walks on the map: a yellow arrow three times as long as the arrow of a start of a player, where the
player is and facing where it looks. A host that shows the scene from above (the free camera) draws them over it,
clearing the depth buffer first so that the walls and the ceilings do not hide them; at the eyes of the player they
are in the scene, behind the walls that are in front of them.

C++ port note: the things of the map are copied, where Java shares the list
of the scene.
*/
class DoomMapThingViewer
{
  public:
    /// The length of the arrow of the player, in map units
    static constexpr double PLAYER_SIZE = 192.0;
    /// The length of the block of a thing, in map units
    static constexpr double THING_SIZE = 64.0;

  private:
    DoomMapThingPainter playerPainter;
    DoomMapThingPainter thingPainter;
    java::ArrayList<DoomMapThing> things;
    /// The height of the floor under each thing
    java::ArrayList<int> floors;
    /// The indexes of the selected things, in the order of the map
    java::ArrayList<int> selected;

    DoomMapThingViewer(const DoomMapThingViewer &other);
    DoomMapThingViewer &operator=(const DoomMapThingViewer &other);

  public:
    DoomMapThingViewer();

    /**
    Takes the things of a map, none of them selected
    */
    void setMap(const DoomMap &map, const java::ArrayList<DoomMapThing> &inThings);

    /**
    The height of the floor of the sector where a point of a map is
    */
    static int floorHeightAt(const DoomMap &map, const Vector2Di &point);

    void selectAllThings();

    /**
    Selects only a thing, by its index among the things of the map; an index out of them selects none
    */
    void selectThing(int index);

    void unselectAllThings();

    int getSelectedThingCount() const;

    /**
    Draws the selected things and the player, if any. PRE: an OpenGL 4 context is current.
    @param player the player that walks on the map, or null to draw no arrow for it
    @param overTheScene whether the depth buffer is cleared first, so that what was drawn before does not hide them
    */
    void draw(Camera *camera, const DoomPlayerMotion *player, bool overTheScene);

    /**
    Releases the GPU objects of the blocks. PRE: the OpenGL context that drew them is current.
    */
    void dispose();
};

#endif
