#ifndef __BREP_MEASURES__
#define __BREP_MEASURES__

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

/**
Measures of a boundary representation, independent of the library. Port of
the Java test helper `BrepMeasures`, except that both are always calculated.
*/
class BrepMeasures {
public:
    /// With sign: positive when the faces look outwards
    double volume;
    double minMax[6];

    explicit BrepMeasures(PolyhedralBoundedSolid* solid) : volume(0)
    {
        for ( int i = 0; i < 3; i++ ) {
            minMax[i] = java::Double::MAX_VALUE;
            minMax[i + 3] = -java::Double::MAX_VALUE;
        }
        for ( int i = 0; i < solid->getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace* face = solid->getPolygonsList().get(i);
            for ( int j = 0; j < face->getBoundariesList().size(); j++ ) {
                addLoop(face->getBoundariesList().get(j)->getBoundaryStartHalfEdge());
            }
        }
    }

private:
    void addLoop(_PolyhedralBoundedSolidHalfEdge* first)
    {
        const Vector3Dd loopStart = first->getStartingVertex()->getPosition();
        _PolyhedralBoundedSolidHalfEdge* he = first;
        do {
            const Vector3Dd start = he->getStartingVertex()->getPosition();
            const Vector3Dd end = he->next()->getStartingVertex()->getPosition();
            const double p[3] = { start.x(), start.y(), start.z() };
            volume += loopStart.dotProduct(start.crossProduct(end)) / 6;
            for ( int i = 0; i < 3; i++ ) {
                minMax[i] = java::Math::min(minMax[i], p[i]);
                minMax[i + 3] = java::Math::max(minMax[i + 3], p[i]);
            }
            he = he->next();
        } while ( he != first );
    }
};

#endif
