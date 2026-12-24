#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/element/PlanarFaceTable.h"

PlanarFaceTable::PlanarFaceTable() : values(), kinds(), runEnds()
{
}

int
PlanarFaceTable::addFace(const PlanarFace &face)
{
    const Vector3Dd normal = face.getNormal();
    values.add(normal.x());
    values.add(normal.y());
    values.add(normal.z());
    values.add(face.getPlaneConstant());
    const int numberOfVertices = face.getNumberOfVertices();
    for ( int i = 0; i < 4; i++ ) {
        double a = 0.0;
        double b = 0.0;
        if ( i < numberOfVertices ) {
            face.projectedPosition(i, &a, &b);
        }
        values.add(a);
        values.add(b);
    }
    kinds.add((numberOfVertices == 3 ? TRIANGLE_YZ : QUADRILATERAL_YZ) + face.getDominantAxis());
    runEnds.add(getNumberOfFaces());
    return getNumberOfFaces() - 1;
}

void
PlanarFaceTable::close()
{
    for ( int i = getNumberOfFaces() - 2; i >= 0; i-- ) {
        runEnds.set(i, kinds.get(i) == kinds.get(i + 1) ? runEnds.get(i + 1) : i + 1);
    }
}
