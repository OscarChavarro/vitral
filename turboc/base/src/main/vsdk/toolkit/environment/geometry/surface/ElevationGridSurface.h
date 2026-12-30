#ifndef __ELEVATION_GRID_SURFACE__
#define __ELEVATION_GRID_SURFACE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Class.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/PolygonalSurface.h"

/**
A height field as a surface, as the VRML 97 `ElevationGrid` (6.17): a grid
of `xDimension` x `zDimension` points where point (i, j) is at
(i * xSpacing, height[i + j * xDimension], j * zSpacing). VITRAL's
`HeightFieldSolid`, by contrast, is the solid block below a height field.

Each grid cell (i, j)-(i + 1, j + 1) is the pair of triangles split along
its diagonal from (i + 1, j) to (i, j + 1), as in `HeightFieldSolid`: the
surface is exact for any heights, also where the four corners are not on a
plane. With `ccw` true the front of the surface looks at +Y.

Optional data, kept as given:
  - normals per point or per cell (`normalPerVertex`); per point they are
    interpolated over each triangle, per cell they are constant;
  - colors per point or per cell (`colorPerVertex`);
  - texture coordinates per point; without them, s goes from 0 to 1 along
    +X and t from 0 to 1 along +Z;
  - `solid` and `creaseAngle` (radians, not applied: without normals the
    triangles are shaded flat).

The surface index of a hit is 2 * (i + j * (xDimension - 1)) for the
triangle at (i, j) and that plus 1 for the one at (i + 1, j + 1).

It is valid when the lists have the sizes of the grid; an invalid one has
no polygons and indeterminate bounds. Grids with fewer than 2 points along
a side have no polygons. The surface is immutable.
*/
class ElevationGridSurface : public PolygonalSurface {
private:
    int xDimension;
    int zDimension;
    double xSpacing;
    double zSpacing;
    ArrayList<double> heights;
    ArrayList<Vector3Dd> normals;
    BOOLEAN normalPerVertex;
    ArrayList<ColorRgb> colors;
    BOOLEAN colorPerVertex;
    ArrayList<Vector2Dd> textureCoordinates;
    BOOLEAN ccw;
    BOOLEAN solid;
    double creaseAngle;

    static BOOLEAN isValid(int xDimension, int zDimension,
        const ArrayList<double>& heights,
        const ArrayList<Vector3Dd>& normals, BOOLEAN normalPerVertex,
        const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
        const ArrayList<Vector2Dd>& textureCoordinates);
    static PolygonMesh buildMesh(int xDimension, int zDimension,
        double xSpacing, double zSpacing,
        const ArrayList<double>& heights,
        const ArrayList<Vector3Dd>& normals, BOOLEAN normalPerVertex,
        const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
        const ArrayList<Vector2Dd>& textureCoordinates, BOOLEAN ccw);

protected:
    /** The normal of the cell, when the normals are given per cell. */
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    void refineDetail(int face, BOOLEAN normalReversed, RayHit* hitRef) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /**
    A grid without optional data, `ccw` and `solid` true, crease angle 0
    (the defaults of VRML 97).
    */
    ElevationGridSurface(int xDimension, int zDimension, double xSpacing,
        double zSpacing, const ArrayList<double>& heights);
    ElevationGridSurface(int xDimension, int zDimension, double xSpacing,
        double zSpacing, const ArrayList<double>& heights,
        const ArrayList<Vector3Dd>& normals, BOOLEAN normalPerVertex,
        const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
        const ArrayList<Vector2Dd>& textureCoordinates, BOOLEAN ccw, BOOLEAN solid,
        double creaseAngle);
    virtual ~ElevationGridSurface() {}

    int getXDimension() const;
    int getZDimension() const;
    double getXSpacing() const;
    double getZSpacing() const;
    /** @return the height of point (i, j) */
    double getHeight(int i, int j) const;
    const ArrayList<double>& getHeights() const;
    const ArrayList<Vector3Dd>& getNormals() const;
    BOOLEAN isNormalPerVertex() const;
    const ArrayList<ColorRgb>& getColors() const;
    BOOLEAN isColorPerVertex() const;
    const ArrayList<Vector2Dd>& getTextureCoordinates() const;
    BOOLEAN isCcw() const;
    BOOLEAN isSolid() const;
    double getCreaseAngle() const;
    BOOLEAN isValid() const;

    /// OWN (return): new object; the caller deletes it.
    Geometry* copyGeometry() const;
    void getBounds(GeometryBounds& result) const;
};

#endif
