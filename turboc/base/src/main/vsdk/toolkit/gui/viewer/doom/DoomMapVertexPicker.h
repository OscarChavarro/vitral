#ifndef __DOOM_MAP_VERTEX_PICKER__
#define __DOOM_MAP_VERTEX_PICKER__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomMapVertexPick.h"

class Camera;
class DoomSurface;

/**
The vertices of the 3D model of a map of the Doom engine, to find the one the user points to in a view of the map: the
ones that come from a vertex of its VERTEXES lump (DoomMapVertexColumn) and the ones that only the model has, which are
the corners of the polygons of the leaves of the BSP, cut by its partition lines, and the ends of the pieces of the
textures with holes.

pick has gravity: it gives the vertex whose pixel is the nearest to the pointer, up to GRAVITY pixels from it. A vertex
of the lump wins a tie, and a vertex of the model at less than SAME_PLACE map units of it in the plan is that vertex.

C++ port of Java's `vsdk.toolkit.gui.viewer.doom.DoomMapVertexPicker`.
*/
class DoomMapVertexPicker {
public:
    /// The greatest distance from the pointer to the vertex it picks, in pixels
    static const double GRAVITY;
    /// The distance in the plan under which two vertices are the same, in map units
    static const double SAME_PLACE;

private:
    ArrayList<DoomMapVertexColumn> columns;
    ArrayList<DoomMapVertexPick> modelVertices;

    BOOLEAN isOfTheMap(const Vector3Dd& position) const;
    /// BORROW: `cameraRef`: valid during the call; never deleted here.
    static double squaredDistance(Camera* cameraRef, const Vector3Dd& position,
                                  double x, double y);

public:
    /**
    @param inColumns the columns of all the vertices of the map, copied
    */
    explicit DoomMapVertexPicker(
        const ArrayList<DoomMapVertexColumn>& inColumns);

    /**
    Adds the vertices of a surface of the map that only the model has.
    */
    void addSurface(const DoomSurface& surface);

    /**
    @param cameraRef the camera that shows the map
    @param x the pointer in the viewport of the camera, in pixels from its left
    @param y the pointer in the viewport of the camera, in pixels from its top
    @param outPickRef receives the nearest vertex to the pointer, if any
    @return FALSE when no vertex is near (Java: null)
    */
    /// BORROW: `cameraRef`, `outPickRef`: valid during the call; never deleted here.
    BOOLEAN pick(Camera* cameraRef, double x, double y,
              DoomMapVertexPick* outPickRef) const;
};

#endif
