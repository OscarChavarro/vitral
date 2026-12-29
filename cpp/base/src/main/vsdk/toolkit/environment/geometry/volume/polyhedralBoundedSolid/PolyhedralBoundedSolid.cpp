#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include <cfloat>
#include <cmath>
#include "java/lang/StringBuilder.h"

#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Vertex2D.h"
#include "vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.h"
#include "vsdk/toolkit/processing/ComputationalGeometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicates.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralDistanceField.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
namespace {

/// BORROW: string constant; never deleted.
const char* const SOLID_WITH_MESSAGE = "Solid with ";

Vector3Dd dropCoordinate(const Vector3Dd& in, int coordinate)
{
    switch ( coordinate ) {
      case 1:
        return Vector3Dd(in.y(), in.z(), 0);
      case 2:
        return Vector3Dd(in.x(), in.z(), 0);
      default:
        return Vector3Dd(in.x(), in.y(), 0);
    }
}

/// BORROW: `planeRef`: valid during the call; never deleted here.
int dominantCoordinateForPlane(const InfinitePlane* planeRef)
{
    Vector3Dd n = planeRef->getNormal();

    if ( std::fabs(n.x()) >= std::fabs(n.y()) &&
         std::fabs(n.x()) >= std::fabs(n.z()) ) {
        return 1;
    }
    if ( std::fabs(n.y()) >= std::fabs(n.x()) &&
         std::fabs(n.y()) >= std::fabs(n.z()) ) {
        return 2;
    }
    return 3;
}

/**
Point in face test used by ray intersection: each loop is classified with
`Polygon2D::isPointInsideContour` in the dominant projection plane,
and the point is inside when it is inside an odd number of loops.
@param faceRef face to test
@param planeRef containing plane of `faceRef`
@param point point over the containing plane
@param tolerance distance under which the point is at the face border
@return Geometry::INSIDE, Geometry::LIMIT or Geometry::OUTSIDE
*/
/// BORROW: `faceRef`, `planeRef`: valid during the call; never deleted here.
int testPointInsideForRayIntersection(
    _PolyhedralBoundedSolidFace* faceRef,
    const InfinitePlane* planeRef,
    const Vector3Dd& point,
    double tolerance)
{
    int dominantCoordinate;
    int insideLoopCount;
    long int i;
    Vector3Dd projectedPoint;

    if ( faceRef == 0 || planeRef == 0 ) {
        return Geometry::OUTSIDE;
    }

    dominantCoordinate = dominantCoordinateForPlane(planeRef);
    projectedPoint = dropCoordinate(point, dominantCoordinate);
    Vertex2D projectedPoint2D(projectedPoint.x(), projectedPoint.y());
    insideLoopCount = 0;

    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef;
        java::ArrayList<Vertex2D> projectedLoopVertices;
        signed char loopStatus;

        if ( heRef == 0 ) {
            return Geometry::OUTSIDE;
        }
        startRef = heRef;

        do {
            if ( point.subtract(heRef->getStartingVertex()->getPosition()).length()
                 < 2 * tolerance ) {
                return Geometry::LIMIT;
            }
            if ( ComputationalGeometry::lineSegmentContainmentTest(
                     heRef->getStartingVertex()->getPosition(),
                     heRef->next()->getStartingVertex()->getPosition(),
                     point, tolerance) == Geometry::LIMIT ) {
                return Geometry::LIMIT;
            }

            projectedPoint = dropCoordinate(heRef->getStartingVertex()->getPosition(),
                dominantCoordinate);
            projectedLoopVertices.add(
                Vertex2D(projectedPoint.x(), projectedPoint.y()));
            heRef = heRef->next();
        } while ( heRef != startRef );

        loopStatus = Polygon2D::isPointInsideContour(
            projectedPoint2D, projectedLoopVertices);
        if ( loopStatus == 0 ) {
            return Geometry::LIMIT;
        }
        if ( loopStatus > 0 ) {
            insideLoopCount++;
        }
    }

    return ((insideLoopCount % 2) == 1) ?
        Geometry::INSIDE : Geometry::OUTSIDE;
}

java::String intPreSpaces(int val, int fieldSize)
{
    java::String cad = java::String::valueOf(val);
    java::String sb;
    int remain = fieldSize - (int)cad.length();

    for ( ; remain > 0; remain-- ) {
        sb += " ";
    }
    sb += cad;
    return java::String(sb.c_str());
}

} // namespace

PolyhedralBoundedSolid::PolyhedralBoundedSolid()
    : maxVertexId(-1),
      maxFaceId(-1),
      modelIsValid(false),
      queryPlaneCache(0),
      queryFaceAabb(0),
      queryNumericContext(0),
      queryFaceCount(0),
      distanceField(0)
{
}

PolyhedralBoundedSolid::~PolyhedralBoundedSolid()
{
    delete distanceField;
    clearVisibilityQueryCache();
    for (long int i = 0; i < polygonsList.size(); ++i) delete polygonsList.get(i);
    for (long int i = 0; i < edgesList.size(); ++i) delete edgesList.get(i);
    for (long int i = 0; i < verticesList.size(); ++i) delete verticesList.get(i);
    for (long int i = 0; i < retiredFaces.size(); ++i) delete retiredFaces.get(i);
    for (long int i = 0; i < retiredLoops.size(); ++i) delete retiredLoops.get(i);
    for (long int i = 0; i < retiredHalfEdges.size(); ++i) delete retiredHalfEdges.get(i);
    for (long int i = 0; i < retiredEdges.size(); ++i) delete retiredEdges.get(i);
    for (long int i = 0; i < retiredVertices.size(); ++i) delete retiredVertices.get(i);
}

namespace {

template <typename T>
void collectNodes(java::TreeSet<T*>& set, const CircularArrayList<T*>& live,
    const java::ArrayList<T*>& retired)
{
    long int i;
    for ( i = 0; i < live.size(); i++ ) set.add(live.get(i));
    for ( i = 0; i < retired.size(); i++ ) set.add(retired.get(i));
}

template <typename T>
void removeListed(CircularArrayList<T*>& list, java::TreeSet<T*>& set)
{
    int i = 0;
    while ( i < list.size() ) {
        if ( set.contains(list.get(i)) ) list.remove(i);
        else i++;
    }
}

template <typename T>
void removeListed(java::ArrayList<T*>& list, java::TreeSet<T*>& set)
{
    int i = 0;
    while ( i < list.size() ) {
        if ( set.contains(list.get(i)) ) list.remove(i);
        else i++;
    }
}

} // namespace

void PolyhedralBoundedSolid::unlistNodesOwnedBy(PolyhedralBoundedSolid* referenceRef)
{
    if ( referenceRef == 0 || referenceRef == this ) return;
    java::TreeSet<_PolyhedralBoundedSolidFace*> faces;
    java::TreeSet<_PolyhedralBoundedSolidEdge*> edges;
    java::TreeSet<_PolyhedralBoundedSolidVertex*> vertices;
    java::TreeSet<_PolyhedralBoundedSolidLoop*> loops;
    java::TreeSet<_PolyhedralBoundedSolidHalfEdge*> halfEdges;
    long int i;

    collectNodes(faces, referenceRef->polygonsList, referenceRef->retiredFaces);
    collectNodes(edges, referenceRef->edgesList, referenceRef->retiredEdges);
    collectNodes(vertices, referenceRef->verticesList, referenceRef->retiredVertices);
    for ( i = 0; i < referenceRef->retiredLoops.size(); i++ ) {
        loops.add(referenceRef->retiredLoops.get(i));
    }
    for ( i = 0; i < referenceRef->retiredHalfEdges.size(); i++ ) {
        halfEdges.add(referenceRef->retiredHalfEdges.get(i));
    }
    removeListed(polygonsList, faces);
    removeListed(edgesList, edges);
    removeListed(verticesList, vertices);
    removeListed(retiredFaces, faces);
    removeListed(retiredEdges, edges);
    removeListed(retiredVertices, vertices);
    removeListed(retiredLoops, loops);
    removeListed(retiredHalfEdges, halfEdges);
}

void PolyhedralBoundedSolid::retireFace(_PolyhedralBoundedSolidFace* face)
{
    if ( face == 0 ) return;
    face->getBoundariesList().clear();
    retiredFaces.add(face);
}

void PolyhedralBoundedSolid::retireLoop(_PolyhedralBoundedSolidLoop* loop)
{
    if ( loop == 0 ) return;
    loop->getHalfEdgesList().clear();
    retiredLoops.add(loop);
}

void PolyhedralBoundedSolid::retireHalfEdge(_PolyhedralBoundedSolidHalfEdge* he)
{
    if ( he == 0 ) return;
    retiredHalfEdges.add(he);
}

void PolyhedralBoundedSolid::retireEdge(_PolyhedralBoundedSolidEdge* edge)
{
    if ( edge == 0 ) return;
    retiredEdges.add(edge);
}

void PolyhedralBoundedSolid::retireVertex(_PolyhedralBoundedSolidVertex* vertex)
{
    if ( vertex == 0 ) return;
    retiredVertices.add(vertex);
}

_PolyhedralBoundedSolidFace* PolyhedralBoundedSolid::findFace(int id)
{
    for (long int i = 0; i < polygonsList.size(); ++i) {
        if (polygonsList.get(i) != 0 && polygonsList.get(i)->getId() == id) {
            return polygonsList.get(i);
        }
    }
    return 0;
}

_PolyhedralBoundedSolidVertex* PolyhedralBoundedSolid::findVertex(int id)
{
    for (long int i = 0; i < verticesList.size(); ++i) {
        if (verticesList.get(i) != 0 && verticesList.get(i)->getId() == id) {
            return verticesList.get(i);
        }
    }
    return 0;
}

CircularArrayList<_PolyhedralBoundedSolidFace*>&
PolyhedralBoundedSolid::getPolygonsList()
{
    return polygonsList;
}

void PolyhedralBoundedSolid::setPolygonsList(
    CircularArrayList<_PolyhedralBoundedSolidFace*>& v)
{
    polygonsList.clear();
    for (long int i = 0; i < v.size(); ++i) {
        polygonsList.add(v.get(i));
    }
}

CircularArrayList<_PolyhedralBoundedSolidEdge*>&
PolyhedralBoundedSolid::getEdgesList()
{
    return edgesList;
}

void PolyhedralBoundedSolid::setEdgesList(
    CircularArrayList<_PolyhedralBoundedSolidEdge*>& v)
{
    edgesList.clear();
    for (long int i = 0; i < v.size(); ++i) {
        edgesList.add(v.get(i));
    }
}

CircularArrayList<_PolyhedralBoundedSolidVertex*>&
PolyhedralBoundedSolid::getVerticesList()
{
    return verticesList;
}

void PolyhedralBoundedSolid::setVerticesList(
    CircularArrayList<_PolyhedralBoundedSolidVertex*>& v)
{
    verticesList.clear();
    for (long int i = 0; i < v.size(); ++i) {
        verticesList.add(v.get(i));
    }
}

int PolyhedralBoundedSolid::getMaxVertexId() const { return maxVertexId; }
void PolyhedralBoundedSolid::setMaxVertexId(int v) { maxVertexId = v; }
int PolyhedralBoundedSolid::getMaxFaceId() const { return maxFaceId; }
void PolyhedralBoundedSolid::setMaxFaceId(int v) { maxFaceId = v; }

Ray* PolyhedralBoundedSolid::doIntersectionFirstHit(const Ray& inOutRay) const
{
    RayHit hit(RayHit::DETAIL_NONE, true);
    if (doIntersectionFirstHit(inOutRay, &hit) && hit.getRay() != 0) {
        return new Ray(*hit.getRay());
    }
    return 0;
}

bool PolyhedralBoundedSolid::doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const
{
    double minT = DBL_MAX;
    RayHit bestInfo;
    bool found = false;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext numericContext =
        PolyhedralBoundedSolidNumericPolicy::forSolid(this);

    for (long int i = 0; i < polygonsList.size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = polygonsList.get(i);
        if (faceRef == 0) {
            continue;
        }

        /// OWN: deleted in this function.
        InfinitePlane* containingPlane = faceRef->getContainingPlane();
        if (containingPlane == 0) {
            continue;
        }

        RayHit planeHit;
        bool hitsPlane = containingPlane->doIntersectionFirstHit(inRay, &planeHit);
        if (hitsPlane && planeHit.getRay() != 0 && planeHit.getRay()->getT() < minT) {
            Ray hit = *(planeHit.getRay());
            hit = hit.withDirection(hit.getDirection().normalized());
            Vector3Dd p = hit.getOrigin().add(hit.getDirection().multiply(hit.getT()));
            int pos = testPointInsideForRayIntersection(
                faceRef, containingPlane, p, numericContext.bigEpsilon());
            if (pos == Geometry::INSIDE || pos == Geometry::LIMIT) {
                minT = hit.getT();
                bestInfo = planeHit;
                found = true;
            }
        }

        delete containingPlane;
    }

    if (!found) {
        return false;
    }

    if (outHitRef != 0) {
        outHitRef->clone(bestInfo);
        outHitRef->setRay(inRay.withT(minT));
    }
    return true;
}

void PolyhedralBoundedSolid::doExtraInformation(
    const Ray& inRay,
    double inT,
    RayHit* outDataRef) const
{
    if (outDataRef == 0) {
        return;
    }
    doIntersectionFirstHit(inRay.withT(inT), outDataRef);
}

void PolyhedralBoundedSolid::getBounds(GeometryBounds& result) const
{
    double minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
    bool first = true;
    for (long int i = 0; i < verticesList.size(); i++) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        const _PolyhedralBoundedSolidVertex* vertexRef = verticesList.get(i);
        if (vertexRef == 0) continue;
        const double x = vertexRef->getPosition().x();
        const double y = vertexRef->getPosition().y();
        const double z = vertexRef->getPosition().z();
        if (!java::Double::isFinite(x) || !java::Double::isFinite(y) || !java::Double::isFinite(z)) {
            result.setIndeterminate(); return;
        }
        if (first) {
            minX = maxX = x; minY = maxY = y; minZ = maxZ = z;
            first = false;
        }
        minX = java::Math::min(minX, x); minY = java::Math::min(minY, y); minZ = java::Math::min(minZ, z);
        maxX = java::Math::max(maxX, x); maxY = java::Math::max(maxY, y); maxZ = java::Math::max(maxZ, z);
    }
    if (first) result.setEmpty();
    else result.setFinite(Vector3Dd(minX, minY, minZ), Vector3Dd(maxX, maxY, maxZ));
}

double* PolyhedralBoundedSolid::getMinMax() const
{
    /// OWN: returned to the caller.
    double* minMax = new double[6];
    double minX = DBL_MAX;
    double minY = DBL_MAX;
    double minZ = DBL_MAX;
    double maxX = -DBL_MAX;
    double maxY = -DBL_MAX;
    double maxZ = -DBL_MAX;

    for (long int i = 0; i < verticesList.size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = verticesList.get(i);
        if (vRef == 0) {
            continue;
        }
        double x = vRef->getPosition().x();
        double y = vRef->getPosition().y();
        double z = vRef->getPosition().z();

        if ( x < minX ) minX = x;
        if ( y < minY ) minY = y;
        if ( z < minZ ) minZ = z;
        if ( x > maxX ) maxX = x;
        if ( y > maxY ) maxY = y;
        if ( z > maxZ ) maxZ = z;
    }

    minMax[0] = minX;
    minMax[1] = minY;
    minMax[2] = minZ;
    minMax[3] = maxX;
    minMax[4] = maxY;
    minMax[5] = maxZ;
    return minMax;
}

void PolyhedralBoundedSolid::prepareSignedDistance()
{
    if ( distanceField == 0 || !distanceField->describes(*this) ) {
        delete distanceField;
        distanceField = 0;
        distanceField = new PolyhedralDistanceField(*this);
    }
}

SignedDistanceQuality PolyhedralBoundedSolid::getSignedDistanceQuality() const
{
    return distanceField != 0 && distanceField->isClosed() ? SignedDistanceQuality::Exact :
        SignedDistanceQuality::Unsupported;
}

double PolyhedralBoundedSolid::signedDistance(const Vector3Dd& point) const
{
    return distanceField != 0 ? distanceField->signedDistance(point) : java::Double::NaN;
}

bool PolyhedralBoundedSolid::isSignedDistanceConvex() const
{
    return distanceField != 0 && distanceField->isConvex();
}

/**
The data of `doExtraInformation`, for the nearest face to the point instead of
the first one of the ray, which can be the one that the ray leaves.
*/
void PolyhedralBoundedSolid::doSignedDistanceInformation(const Ray& ray, double t, RayHit* outHitRef) const
{
    if ( distanceField == 0 || outHitRef == 0 ) {
        return;
    }
    const Vector3Dd point = ray.getOrigin().add(ray.getDirection().multiply(t));
    InfinitePlane(distanceField->normalAt(point, ray.getDirection()), point).doExtraInformation(ray, t, outHitRef);
}

bool PolyhedralBoundedSolid::isValid() const { return modelIsValid; }
void PolyhedralBoundedSolid::setValidationState(bool flag) { modelIsValid = flag; }

void PolyhedralBoundedSolid::merge(PolyhedralBoundedSolid* otherRef)
{
    if (otherRef == 0) return;
    int offsetFacesId = getMaxFaceId();
    int offsetVertexId = getMaxVertexId();

    while (otherRef->getPolygonsList().size() != 0) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* fRef = otherRef->getPolygonsList().get(0);
        fRef->setId(fRef->getId() + offsetFacesId);
        // The merged face now belongs to this solid: Euler operators
        // (i.e. `lkfmrh` when gluing) check `parentSolid`
        fRef->setParentSolid(this);
        if (fRef->getId() > maxFaceId) maxFaceId = fRef->getId();
        polygonsList.add(fRef);
        otherRef->getPolygonsList().remove(0);
    }
    while (otherRef->getEdgesList().size() != 0) {
        edgesList.add(otherRef->getEdgesList().get(0));
        otherRef->getEdgesList().remove(0);
    }
    while (otherRef->getVerticesList().size() != 0) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = otherRef->getVerticesList().get(0);
        vRef->setId(vRef->getId() + offsetVertexId);
        if (vRef->getId() > maxVertexId) maxVertexId = vRef->getId();
        verticesList.add(vRef);
        otherRef->getVerticesList().remove(0);
    }
}

void PolyhedralBoundedSolid::computeFaceAabb(
    _PolyhedralBoundedSolidFace* faceRef,
    int index)
{
    double minX = DBL_MAX;
    double minY = DBL_MAX;
    double minZ = DBL_MAX;
    double maxX = -DBL_MAX;
    double maxY = -DBL_MAX;
    double maxZ = -DBL_MAX;

    if (faceRef != 0) {
        for (long int b = 0; b < faceRef->getBoundariesList().size(); ++b) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(b);
            if (loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0) {
                continue;
            }

            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* startRef = heRef;
            do {
                if (heRef->getStartingVertex() != 0) {
                    Vector3Dd q = heRef->getStartingVertex()->getPosition();
                    minX = java::Math::min(minX, q.x());
                    minY = java::Math::min(minY, q.y());
                    minZ = java::Math::min(minZ, q.z());
                    maxX = java::Math::max(maxX, q.x());
                    maxY = java::Math::max(maxY, q.y());
                    maxZ = java::Math::max(maxZ, q.z());
                }
                heRef = heRef->next();
            } while (heRef != 0 && heRef != startRef);
        }
    }

    if (minX == DBL_MAX) {
        minX = minY = minZ = maxX = maxY = maxZ = 0.0;
    }

    int o = index * 6;
    queryFaceAabb[o] = minX;
    queryFaceAabb[o + 1] = minY;
    queryFaceAabb[o + 2] = minZ;
    queryFaceAabb[o + 3] = maxX;
    queryFaceAabb[o + 4] = maxY;
    queryFaceAabb[o + 5] = maxZ;
}

bool PolyhedralBoundedSolid::rayReachesFaceAabb(
    const Vector3Dd& origin,
    double dirX,
    double dirY,
    double dirZ,
    double maxT,
    int faceIndex,
    double pad)
{
    int o = faceIndex * 6;
    double tMin = 0.0;
    double tMax = maxT;

    if (std::abs(dirX) < 1.0e-12) {
        if (origin.x() < queryFaceAabb[o] - pad ||
            origin.x() > queryFaceAabb[o + 3] + pad) {
            return false;
        }
    }
    else {
        double t1 = (queryFaceAabb[o] - pad - origin.x()) / dirX;
        double t2 = (queryFaceAabb[o + 3] + pad - origin.x()) / dirX;
        if (t1 > t2) { double swap = t1; t1 = t2; t2 = swap; }
        if (t1 > tMin) tMin = t1;
        if (t2 < tMax) tMax = t2;
        if (tMin > tMax) return false;
    }

    if (std::abs(dirY) < 1.0e-12) {
        if (origin.y() < queryFaceAabb[o + 1] - pad ||
            origin.y() > queryFaceAabb[o + 4] + pad) {
            return false;
        }
    }
    else {
        double t1 = (queryFaceAabb[o + 1] - pad - origin.y()) / dirY;
        double t2 = (queryFaceAabb[o + 4] + pad - origin.y()) / dirY;
        if (t1 > t2) { double swap = t1; t1 = t2; t2 = swap; }
        if (t1 > tMin) tMin = t1;
        if (t2 < tMax) tMax = t2;
        if (tMin > tMax) return false;
    }

    if (std::abs(dirZ) < 1.0e-12) {
        if (origin.z() < queryFaceAabb[o + 2] - pad ||
            origin.z() > queryFaceAabb[o + 5] + pad) {
            return false;
        }
    }
    else {
        double t1 = (queryFaceAabb[o + 2] - pad - origin.z()) / dirZ;
        double t2 = (queryFaceAabb[o + 5] + pad - origin.z()) / dirZ;
        if (t1 > t2) { double swap = t1; t1 = t2; t2 = swap; }
        if (t1 > tMin) tMin = t1;
        if (t2 < tMax) tMax = t2;
        if (tMin > tMax) return false;
    }

    return true;
}

void PolyhedralBoundedSolid::clearVisibilityQueryCache()
{
    if (queryPlaneCache != 0) {
        for (int i = 0; i < queryFaceCount; ++i) {
            delete queryPlaneCache[i];
        }
        delete[] queryPlaneCache;
        queryPlaneCache = 0;
    }
    delete[] queryFaceAabb;
    queryFaceAabb = 0;
    delete queryNumericContext;
    queryNumericContext = 0;
    queryFaceCount = 0;
}

void PolyhedralBoundedSolid::beginVisibilityQueries()
{
    clearVisibilityQueryCache();

    queryNumericContext = new PolyhedralBoundedSolidNumericPolicy::ToleranceContext(
        PolyhedralBoundedSolidNumericPolicy::forSolid(this));
    queryFaceCount = static_cast<int>(polygonsList.size());
    queryPlaneCache = new InfinitePlane*[queryFaceCount];
    queryFaceAabb = new double[queryFaceCount * 6];

    for (int i = 0; i < queryFaceCount; ++i) {
        queryPlaneCache[i] = 0;
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = polygonsList.get(i);
        if (faceRef != 0) {
            queryPlaneCache[i] = faceRef->getContainingPlane();
        }
        computeFaceAabb(faceRef, i);
    }
}

void PolyhedralBoundedSolid::endVisibilityQueries()
{
    clearVisibilityQueryCache();
}

bool PolyhedralBoundedSolid::visibilityQueriesActive() const
{
    return queryPlaneCache != 0;
}

InfinitePlane* PolyhedralBoundedSolid::cachedFacePlane(int faceIndex,
    InfinitePlane& outStorage)
{
    if (queryPlaneCache != 0 &&
        faceIndex >= 0 &&
        faceIndex < queryFaceCount) {
        return queryPlaneCache[faceIndex];
    }
    if (faceIndex < 0 || faceIndex >= polygonsList.size()) {
        return 0;
    }
    /// OWN: deleted in this function; may be null.
    InfinitePlane* plane = polygonsList.get(faceIndex)->getContainingPlane();
    if (plane == 0) {
        return 0;
    }
    outStorage = *plane;
    delete plane;
    return &outStorage;
}

PolyhedralBoundedSolidNumericPolicy::ToleranceContext
PolyhedralBoundedSolid::queryToleranceContext()
{
    if (queryNumericContext != 0) {
        return *queryNumericContext;
    }
    return PolyhedralBoundedSolidNumericPolicy::forSolid(this);
}

bool PolyhedralBoundedSolid::queryRayReachesFace(
    const Vector3Dd& origin,
    double dirX,
    double dirY,
    double dirZ,
    double maxT,
    int faceIndex,
    double pad)
{
    if (queryFaceAabb == 0) {
        return true;
    }
    return rayReachesFaceAabb(
        origin, dirX, dirY, dirZ, maxT, faceIndex, pad);
}

bool PolyhedralBoundedSolid::queryPointNearFace(
    const Vector3Dd& point,
    int faceIndex,
    double pad)
{
    if (queryFaceAabb == 0) {
        return true;
    }
    int o = faceIndex * 6;
    return point.x() >= queryFaceAabb[o] - pad &&
        point.x() <= queryFaceAabb[o + 3] + pad &&
        point.y() >= queryFaceAabb[o + 1] - pad &&
        point.y() <= queryFaceAabb[o + 4] + pad &&
        point.z() >= queryFaceAabb[o + 2] - pad &&
        point.z() <= queryFaceAabb[o + 5] + pad;
}

/**
Check the general interface contract in superclass method
Geometry.doContainmentTest. Delegated to the robust predicate layer
(`PolyhedralBoundedSolidPredicates::classifyPoint`): a point on a face is
`LIMIT`, any other is classified by a ray-cast parity test.

C++ port note: the point is a reference, so the Java check for a null
point is not needed.
@param p point to classify, in the space of the solid
@param distanceTolerance distance to the faces under which the point is
classified as `LIMIT`
@return INSIDE, OUTSIDE or LIMIT constant value
*/
int PolyhedralBoundedSolid::doContainmentTest(const Vector3Dd& p,
                                              double distanceTolerance)
{
    return PolyhedralBoundedSolidPredicates::classifyPoint(this, p,
        distanceTolerance);
}

int PolyhedralBoundedSolid::computeQuantitativeInvisibility(
    const Vector3Dd& origin,
    const Vector3Dd& p)
{
    return PolyhedralBoundedSolidPredicates::quantitativeInvisibility(
        this, origin, p);
}

int PolyhedralBoundedSolid::compareValue(double a, double b, double tolerance)
{
    double delta = std::abs(a - b);
    if (delta < tolerance) return 0;
    return (a > b) ? 1 : -1;
}

void PolyhedralBoundedSolid::revert()
{
    for (long int i = 0; i < polygonsList.size(); ++i) {
        if (polygonsList.get(i) != 0) {
            polygonsList.get(i)->revert();
        }
    }
}

java::String PolyhedralBoundedSolid::toString()
{
    java::StringBuilder msg;
    long int i;
    long int j;

    msg.append("= POLYHEDRAL BOUNDED SOLID STRUCTURE ==========================================\n");
    msg.append(SOLID_WITH_MESSAGE).append(verticesList.size()).append(" vertices:\n");
    for ( i = 0; i < verticesList.size(); i++ ) {
        msg.append("  - ").append(verticesList.get(i)->toString().c_str()).append("\n");
    }

    msg.append(SOLID_WITH_MESSAGE).append(edgesList.size()).append(" edges:\n");
    for ( i = 0; i < edgesList.size(); i++ ) {
        msg.append("  - ").append(edgesList.get(i)->toString().c_str()).append("\n");
    }
    msg.append(SOLID_WITH_MESSAGE).append(polygonsList.size()).append(" faces:\n");

    for ( i = 0; i < polygonsList.size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceRef = polygonsList.get(i);
        msg.append("  - ").append(faceRef->toString().c_str()).append("\n");
        for ( j = 0; j < faceRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopRef;
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
            /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heRef;
            /// BORROW: `heRef`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidHalfEdge* heStartRef;

            msg.append("    . Loop ").append(j).append(", with half-edges: \n");
            loopRef = faceRef->getBoundariesList().get(j);

            msg.append("      | HeID  | StartVertex | End Vertex | nccw He | pccw He | parentEdge | mirror He | neighbor face\n");
            msg.append("      +-------+-------------+------------+---------+---------+------------+-----------+-------------+\n");

            heRef = loopRef->getBoundaryStartHalfEdge();
            if ( heRef == 0 ) {
                msg.append("<Loop without starting half-edge!>\n");
                continue;
            }
            heStartRef = heRef;
            do {
                heRef = heRef->next();
                if ( heRef == 0 ) {
                    // Loop is not closed!
                    msg.append("      |  - (not closed loop)\n");
                    break;
                }

                msg.append("      | ").append(intPreSpaces(heRef->getId(), 4).c_str()).append(((heRef == loopRef->getBoundaryStartHalfEdge()) ? "*" : " ")).append(" | ").append(intPreSpaces(heRef->getStartingVertex()->getId(), 11).c_str()).append(" | ").append(intPreSpaces(heRef->next()->getStartingVertex()->getId(), 10).c_str()).append(" | ").append(intPreSpaces(heRef->next()->getId(), 7).c_str()).append(" | ").append(intPreSpaces(heRef->previous()->getId(), 7).c_str()).append(" | ");
                msg.append(((heRef->getParentEdge() != 0) ?
                    intPreSpaces(heRef->getParentEdge()->getId(), 10) :
                    java::String("    <null>")).c_str());
                msg.append(" | ");
                if ( heRef->mirrorHalfEdge() != 0 ) {
                    msg.append(intPreSpaces(heRef->mirrorHalfEdge()->getId(), 9).c_str()).append(" | ").append(intPreSpaces(heRef->mirrorHalfEdge()->getParentLoop()->getParentFace()->getId(), 11).c_str()).append(" | ");
                }
                else {
                    msg.append(" No Mirror Half Edge!   | ");
                }

                msg.append("\n");

            } while ( heRef != heStartRef );
        }
    }
    msg.append("= END OF POLYHEDRAL BOUNDED SOLID STRUCTURE ===================================\n");
    return msg.toString();
}

PolyhedralBoundedSolid* PolyhedralBoundedSolid::exportToPolyhedralBoundedSolid()
{
    return PolyhedralBoundedSolidStructuralCopy::copy(this);
}
