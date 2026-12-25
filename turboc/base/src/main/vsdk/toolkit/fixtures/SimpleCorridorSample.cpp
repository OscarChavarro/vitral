#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/fixtures/SimpleCorridorSample.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/gizmo/GizmoPrimitiveSink.h"

const ColorRgb SimpleCorridorSample::FLOOR_COLOR(0.5, 0.5, 0.9);
const ColorRgb SimpleCorridorSample::CEILING_COLOR(0.0, 0.0, 1.0);
const ColorRgb SimpleCorridorSample::END_WALL_COLORS[4] = {
    ColorRgb(0.9, 0.5, 0.5),
    ColorRgb(0.5, 0.9, 0.5),
    ColorRgb(1.0, 0.0, 0.0),
    ColorRgb(0.0, 1.0, 0.0)
};
const ColorRgb SimpleCorridorSample::SIDE_WALL_COLOR(0.9, 0.5, 0.8);
const double SimpleCorridorSample::ROOM_FLOOR_OFFSET = 0.005;
const double SimpleCorridorSample::CORRIDOR_FLOOR_OFFSET = 0.001;

SimpleCorridorSample::SimpleCorridorSample()
    : width(6), widthTiles(6), length(20), lengthTiles(20), height(4),
      heightTiles(4), interSpace(0.05)
{
}

double SimpleCorridorSample::getWidth() const
{
    return width;
}

int SimpleCorridorSample::getWidthTiles() const
{
    return widthTiles;
}

double SimpleCorridorSample::getLength() const
{
    return length;
}

int SimpleCorridorSample::getLengthTiles() const
{
    return lengthTiles;
}

double SimpleCorridorSample::getHeight() const
{
    return height;
}

int SimpleCorridorSample::getHeightTiles() const
{
    return heightTiles;
}

double SimpleCorridorSample::getInterSpace() const
{
    return interSpace;
}

void SimpleCorridorSample::paint(GizmoPrimitiveSink* outRef) const
{
    if ( outRef == NULL ) {
        return;
    }
    ArrayList<Vector3Dd> t;
    int i;

    addTilesCenter(t, 0, FALSE, 0);
    flush(outRef, t, FLOOR_COLOR);
    for ( i = 0; i < 4; i++ ) {
        addTilesLong(t, 90 * i, FALSE, 0);
        flush(outRef, t, FLOOR_COLOR);
    }

    addTilesCenter(t, 0, TRUE, height);
    flush(outRef, t, CEILING_COLOR);
    for ( i = 0; i < 4; i++ ) {
        addTilesLong(t, 90 * i, TRUE, height);
        flush(outRef, t, CEILING_COLOR);
    }

    for ( i = 0; i < 4; i++ ) {
        addTilesWallA(t, 90 * i);
        flush(outRef, t, END_WALL_COLORS[i]);
    }

    for ( i = 0; i < 4; i++ ) {
        addTilesWallB(t, 90 * i);
        flush(outRef, t, SIDE_WALL_COLOR);
        addTilesWallC(t, 90 * i);
        flush(outRef, t, SIDE_WALL_COLOR);
    }
}

void SimpleCorridorSample::flush(GizmoPrimitiveSink* outRef,
                                 ArrayList<Vector3Dd>& t,
                                 const ColorRgb& color)
{
    outRef->addTriangles(t, color, 1.0);
    t.clear();
}

void SimpleCorridorSample::addTilesCenter(ArrayList<Vector3Dd>& t,
    double rotZDeg, BOOLEAN flipYZ, double translateZ) const
{
    double da = width / ((double)widthTiles);
    double e = ROOM_FLOOR_OFFSET;
    double s = interSpace / 2;

    for ( int i = 0; i < widthTiles; i++ ) {
        double x = -width/2 + i * da;
        for ( int j = 0; j < widthTiles; j++ ) {
            double y = -width/2 + j * da;
            addQuad(t,
                x + s, y + s, -e,
                x + da - s, y + s, -e,
                x + da - s, y + da - s, -e,
                x + s, y + da - s, -e,
                rotZDeg, flipYZ, translateZ);
        }
    }
}

void SimpleCorridorSample::addTilesLong(ArrayList<Vector3Dd>& t,
    double rotZDeg, BOOLEAN flipYZ, double translateZ) const
{
    double da = width / ((double)widthTiles);
    double db = length / ((double)lengthTiles);
    double e = CORRIDOR_FLOOR_OFFSET;
    double s = interSpace / 2;

    for ( int i = 0; i < lengthTiles; i++ ) {
        double x = -width/2 - length + i * db;
        for ( int j = 0; j < widthTiles; j++ ) {
            double y = -width/2 + j * da;
            addQuad(t,
                x + s, y + s, -e,
                x + da - s, y + s, -e,
                x + da - s, y + da - s, -e,
                x + s, y + da - s, -e,
                rotZDeg, flipYZ, translateZ);
        }
    }
}

void SimpleCorridorSample::addTilesWallA(ArrayList<Vector3Dd>& t,
                                         double rotZDeg) const
{
    double da = width / ((double)widthTiles);
    double dc = height / ((double)heightTiles);
    double s = interSpace / 2;
    double x = -width/2 - length;

    for ( int i = 0; i < heightTiles; i++ ) {
        double z = i * dc;
        for ( int j = 0; j < widthTiles; j++ ) {
            double y = -width/2 + j * da;
            addQuad(t,
                x, y + s, z + dc - s,
                x, y + s, z + s,
                x, y + da - s, z + s,
                x, y + da - s, z + dc - s,
                rotZDeg, FALSE, 0);
        }
    }
}

void SimpleCorridorSample::addTilesWallB(ArrayList<Vector3Dd>& t,
                                         double rotZDeg) const
{
    double db = length / ((double)lengthTiles);
    double dc = height / ((double)heightTiles);
    double s = interSpace / 2;
    double x = -width/2;

    for ( int i = 0; i < heightTiles; i++ ) {
        double z = i * dc;
        for ( int j = 0; j < lengthTiles; j++ ) {
            double y = width/2 + j * db;
            addQuad(t,
                x, y + s, z + dc - s,
                x, y + s, z + s,
                x, y + db - s, z + s,
                x, y + db - s, z + dc - s,
                rotZDeg, FALSE, 0);
        }
    }
}

void SimpleCorridorSample::addTilesWallC(ArrayList<Vector3Dd>& t,
                                         double rotZDeg) const
{
    double db = length / ((double)lengthTiles);
    double dc = height / ((double)heightTiles);
    double s = interSpace / 2;
    double y = width/2;

    for ( int i = 0; i < lengthTiles; i++ ) {
        double x = -width/2 - length + i * db;
        for ( int j = 0; j < heightTiles; j++ ) {
            double z = j * dc;
            addQuad(t,
                x + s, y, z + s,
                x + db - s, y, z + s,
                x + db - s, y, z + dc - s,
                x + s, y, z + dc - s,
                rotZDeg, FALSE, 0);
        }
    }
}

/**
Adds a quad as the triangles (1, 2, 3) and (1, 3, 4).
*/
void SimpleCorridorSample::addQuad(ArrayList<Vector3Dd>& t,
    double x1, double y1, double z1,
    double x2, double y2, double z2,
    double x3, double y3, double z3,
    double x4, double y4, double z4,
    double rotZDeg, BOOLEAN flipYZ, double translateZ)
{
    Vector3Dd p1 = place(x1, y1, z1, rotZDeg, flipYZ, translateZ);
    Vector3Dd p2 = place(x2, y2, z2, rotZDeg, flipYZ, translateZ);
    Vector3Dd p3 = place(x3, y3, z3, rotZDeg, flipYZ, translateZ);
    Vector3Dd p4 = place(x4, y4, z4, rotZDeg, flipYZ, translateZ);

    t.add(p1);
    t.add(p2);
    t.add(p3);
    t.add(p1);
    t.add(p3);
    t.add(p4);
}

/**
@return the point turned 180 degrees around x (if flipYZ), then rotZDeg
degrees around z, then raised translateZ along z
*/
Vector3Dd SimpleCorridorSample::place(double x, double y, double z,
                                      double rotZDeg, BOOLEAN flipYZ,
                                      double translateZ)
{
    double ty = flipYZ ? -y : y;
    double tz = flipYZ ? -z : z;
    double angle = Math::toRadians(rotZDeg);
    double cosAngle = Math::cos(angle);
    double sinAngle = Math::sin(angle);

    return Vector3Dd(x * cosAngle - ty * sinAngle,
                     x * sinAngle + ty * cosAngle, tz + translateZ);
}
