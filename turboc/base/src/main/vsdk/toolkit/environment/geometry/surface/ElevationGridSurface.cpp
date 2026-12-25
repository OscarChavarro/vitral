#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/ElevationGridSurface.h"

ElevationGridSurface::ElevationGridSurface(int xDimension, int zDimension,
    double xSpacing, double zSpacing, const ArrayList<double>& heights) :
    PolygonalSurface(buildMesh(xDimension, zDimension, xSpacing, zSpacing,
        heights, ArrayList<Vector3Dd>(), TRUE, ArrayList<ColorRgb>(), TRUE,
        ArrayList<Vector2Dd>(), TRUE)),
    xDimension(xDimension), zDimension(zDimension), xSpacing(xSpacing),
    zSpacing(zSpacing), heights(heights), normals(),
    normalPerVertex(TRUE), colors(),
    colorPerVertex(TRUE), textureCoordinates(), ccw(TRUE), solid(TRUE),
    creaseAngle(0.0)
{
}

ElevationGridSurface::ElevationGridSurface(int xDimension, int zDimension,
    double xSpacing, double zSpacing, const ArrayList<double>& heights,
    const ArrayList<Vector3Dd>& normals, BOOLEAN normalPerVertex,
    const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
    const ArrayList<Vector2Dd>& textureCoordinates, BOOLEAN ccw, BOOLEAN solid,
    double creaseAngle) :
    PolygonalSurface(buildMesh(xDimension, zDimension, xSpacing, zSpacing,
        heights, normals, normalPerVertex, colors, colorPerVertex, textureCoordinates, ccw)),
    xDimension(xDimension), zDimension(zDimension), xSpacing(xSpacing),
    zSpacing(zSpacing), heights(heights), normals(normals),
    normalPerVertex(normalPerVertex), colors(colors),
    colorPerVertex(colorPerVertex), textureCoordinates(textureCoordinates), ccw(ccw), solid(solid),
    creaseAngle(creaseAngle)
{
}

BOOLEAN
ElevationGridSurface::isValid(int xDimension, int zDimension,
    const ArrayList<double>& heights,
    const ArrayList<Vector3Dd>& normals, BOOLEAN normalPerVertex,
    const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
    const ArrayList<Vector2Dd>& textureCoordinates)
{
    if ( xDimension < 0 || zDimension < 0 ) {
        return FALSE;
    }
    long points = (long)xDimension * zDimension;
    long cells = xDimension > 1 && zDimension > 1 ?
        (long)(xDimension - 1) * (zDimension - 1) : 0;
    return heights.size() == points &&
        (normals.size() == 0 || normals.size() == (normalPerVertex ? points : cells)) &&
        (colors.size() == 0 || colors.size() == (colorPerVertex ? points : cells)) &&
        (textureCoordinates.size() == 0 || textureCoordinates.size() == points);
}

PolygonMesh
ElevationGridSurface::buildMesh(int xDimension, int zDimension,
    double xSpacing, double zSpacing, const ArrayList<double>& heights,
    const ArrayList<Vector3Dd>& normals, BOOLEAN normalPerVertex,
    const ArrayList<ColorRgb>& colors, BOOLEAN colorPerVertex,
    const ArrayList<Vector2Dd>& textureCoordinates, BOOLEAN ccw)
{
    ArrayList<Vector3Dd> positions;
    ArrayList<ArrayList<int> > triangles;
    ArrayList<Vector3Dd> pointNormals;
    ArrayList<Vector2Dd> pointTextureCoordinates;
    if ( !isValid(xDimension, zDimension, heights, normals, normalPerVertex,
             colors, colorPerVertex, textureCoordinates) ) {
        return PolygonMesh(positions, triangles);
    }
    int j;
    for ( j = 0; j < zDimension; j++ ) {
        for ( int i = 0; i < xDimension; i++ ) {
            int k = i + j * xDimension;
            positions.add(Vector3Dd(i * xSpacing, heights.get(k), j * zSpacing));
            if ( textureCoordinates.size() > 0 ) {
                pointTextureCoordinates.add(textureCoordinates.get(k));
            } else {
                pointTextureCoordinates.add(Vector2Dd(xDimension > 1 ? i / (double)(xDimension - 1) : 0,
                    zDimension > 1 ? j / (double)(zDimension - 1) : 0));
            }
            if ( normals.size() > 0 && normalPerVertex ) {
                pointNormals.add(normals.get(k));
            }
        }
    }
    for ( j = 0; j + 1 < zDimension; j++ ) {
        for ( int i = 0; i + 1 < xDimension; i++ ) {
            // Corners a = (i, j), b = (i, j + 1), c = (i + 1, j + 1),
            // d = (i + 1, j): a, b, c, d is counterclockwise seen from +Y
            int a = i + j * xDimension;
            int b = a + xDimension;
            int c = b + 1;
            int d = a + 1;
            int first[3] = { a, b, d };
            int second[3] = { b, c, d };
            ArrayList<int> t1;
            ArrayList<int> t2;
            for ( int k = 0; k < 3; k++ ) {
                t1.add(ccw ? first[k] : first[2 - k]);
                t2.add(ccw ? second[k] : second[2 - k]);
            }
            triangles.add(t1);
            triangles.add(t2);
        }
    }
    return PolygonMesh(positions, triangles, pointNormals,
        ArrayList<ColorRgb>(), pointTextureCoordinates, TRUE, FALSE, 0.0);
}

void
ElevationGridSurface::refineDetail(int face, BOOLEAN normalReversed, RayHit* hitRef) const
{
    if ( normals.size() == 0 || normalPerVertex || !hitRef->needsNormal() ) {
        return;
    }
    Vector3Dd normal = normals.get(face / 2);
    if ( normal.length() > 0 ) {
        normal = normal.normalized();
        hitRef->setNormal(normalReversed ? normal.multiply(-1) : normal);
        hitRef->markDetailAvailable(RayHit::DETAIL_NORMAL);
    }
}

int ElevationGridSurface::getXDimension() const { return xDimension; }
int ElevationGridSurface::getZDimension() const { return zDimension; }
double ElevationGridSurface::getXSpacing() const { return xSpacing; }
double ElevationGridSurface::getZSpacing() const { return zSpacing; }
double ElevationGridSurface::getHeight(int i, int j) const { return heights.get(i + j * xDimension); }
const ArrayList<double>& ElevationGridSurface::getHeights() const { return heights; }
const ArrayList<Vector3Dd>& ElevationGridSurface::getNormals() const { return normals; }
BOOLEAN ElevationGridSurface::isNormalPerVertex() const { return normalPerVertex; }
const ArrayList<ColorRgb>& ElevationGridSurface::getColors() const { return colors; }
BOOLEAN ElevationGridSurface::isColorPerVertex() const { return colorPerVertex; }
const ArrayList<Vector2Dd>& ElevationGridSurface::getTextureCoordinates() const { return textureCoordinates; }
BOOLEAN ElevationGridSurface::isCcw() const { return ccw; }
BOOLEAN ElevationGridSurface::isSolid() const { return solid; }
double ElevationGridSurface::getCreaseAngle() const { return creaseAngle; }

BOOLEAN
ElevationGridSurface::isValid() const
{
    return isValid(xDimension, zDimension, heights, normals, normalPerVertex,
        colors, colorPerVertex, textureCoordinates);
}

Geometry*
ElevationGridSurface::copyGeometry() const
{
    return new ElevationGridSurface(xDimension, zDimension, xSpacing, zSpacing,
        heights, normals, normalPerVertex, colors, colorPerVertex, textureCoordinates, ccw,
        solid, creaseAngle);
}

void
ElevationGridSurface::getBounds(GeometryBounds& result) const
{
    if ( !isValid() ) {
        result.setIndeterminate();
        return;
    }
    PolygonalSurface::getBounds(result);
}

const Class ElevationGridSurface::CLASS = { "ElevationGridSurface", &PolygonalSurface::CLASS };

const Class *
ElevationGridSurface::getClass() const
{
    return &CLASS;
}
