#include "java/lang/Math.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Intersection.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Volume.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/render/ClipSpaceLineProjector.h"
#include "vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.h"
#include "vsdk/toolkit/render/hiddenLine/_AppelRenderGeneration.h"
#include "java/lang/String.h"
#include "java/lang/System.h"
#include <pthread.h>

int HiddenLineRenderer::debugEdgeIndex = -1;

namespace {

/// `edgeIndex` of the free lines, which are not edges of any solid
const int FREE_LINE_EDGE_INDEX = -2;

/// BORROW: `outputRef`: valid during the call; never deleted here.
void debugSplit(_AppelEdgeOutput* outputRef, int debugEdge, int edgeIndex,
                const java::String& message)
{
    if ( edgeIndex == debugEdge ) {
        java::String line = java::String("[AppelSplit e") +
            java::String::valueOf(edgeIndex) + "] " + message;
        if ( outputRef != 0 && outputRef->getDebugMessages() != 0 ) {
            outputRef->getDebugMessages()->add(line);
        }
        else {
            java::System::out.println(line.c_str());
        }
    }
}

/**
Owners of the visibility-query caches of the solids
(`PolyhedralBoundedSolid::beginVisibilityQueries`), which belong to the
solids: a rendering that clears them (`endVisibilityQueries`) must not do it
while another one is still querying the same solid. Each rendering takes all
its solids before beginning their caches and gives them back after ending
them; one that needs a solid taken by another rendering waits for it.
*/
class _AppelQueryCacheOwners {
private:
    class Entry {
    public:
        /// BORROW: solid being queried, used only as a key; removed in `release`; never deleted
        /// here.
        const PolyhedralBoundedSolid* solidRef;
        /// BORROW: address of the rendering that took the solids, used only as a key; never deleted
        /// here.
        const void* ownerRef;

        Entry() : solidRef(0), ownerRef(0) {}
        /// BORROW: `solidRef`: kept in attribute `solidRef` (see its owner); never deleted here.
        /// BORROW: `ownerRef`: kept in attribute `ownerRef` (see its owner); never deleted here.
        Entry(const PolyhedralBoundedSolid* solidRef, const void* ownerRef)
            : solidRef(solidRef), ownerRef(ownerRef) {}
    };

    static pthread_mutex_t mutex;
    static pthread_cond_t released;
    /// The solids being queried by all the renderings of the process, or null when there are none;
    /// guarded by `mutex`
    /// OWN: created in `acquire`; deleted in `release` when it becomes empty.
    static java::ArrayList<Entry>* entries;

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static long int find(const PolyhedralBoundedSolid* solidRef)
    {
        for ( long int i = 0; entries != 0 && i < entries->size(); i++ ) {
            if ( entries->get(i).solidRef == solidRef ) {
                return i;
            }
        }
        return -1;
    }

    /// BORROW: `ownerRef`: valid during the call; never deleted here.
    static bool isAnyTaken(
        const java::ArrayList<PolyhedralBoundedSolid*>& solids,
        const void* ownerRef)
    {
        for ( long int i = 0; i < solids.size(); i++ ) {
            long int index = find(solids.get(i));
            if ( index >= 0 && entries->get(index).ownerRef != ownerRef ) {
                return true;
            }
        }
        return false;
    }

public:
    /// BORROW: `ownerRef`: kept in attribute `ownerRef` (see its owner); never deleted here.
    static void acquire(const java::ArrayList<PolyhedralBoundedSolid*>& solids,
                        const void* ownerRef)
    {
        pthread_mutex_lock(&mutex);
        while ( isAnyTaken(solids, ownerRef) ) {
            pthread_cond_wait(&released, &mutex);
        }
        // After the wait: `release` may have deleted the list
        if ( entries == 0 ) {
            entries = new java::ArrayList<Entry>();
        }
        for ( long int i = 0; i < solids.size(); i++ ) {
            if ( find(solids.get(i)) < 0 ) {
                entries->add(Entry(solids.get(i), ownerRef));
            }
        }
        pthread_mutex_unlock(&mutex);
    }

    /// BORROW: `ownerRef`: valid during the call; never deleted here.
    static void release(const java::ArrayList<PolyhedralBoundedSolid*>& solids,
                        const void* ownerRef)
    {
        pthread_mutex_lock(&mutex);
        for ( long int i = 0; i < solids.size(); i++ ) {
            long int index = find(solids.get(i));
            if ( index >= 0 && entries->get(index).ownerRef == ownerRef ) {
                entries->remove(index);
            }
        }
        if ( entries != 0 && entries->size() == 0 ) {
            delete entries;
            entries = 0;
        }
        pthread_cond_broadcast(&released);
        pthread_mutex_unlock(&mutex);
    }

    /// BORROW: `solidRef`: valid during the call; never deleted here.
    static bool isTaken(const PolyhedralBoundedSolid* solidRef)
    {
        pthread_mutex_lock(&mutex);
        bool taken = find(solidRef) >= 0;
        pthread_mutex_unlock(&mutex);
        return taken;
    }
};

pthread_mutex_t _AppelQueryCacheOwners::mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t _AppelQueryCacheOwners::released = PTHREAD_COND_INITIALIZER;
java::ArrayList<_AppelQueryCacheOwners::Entry>* _AppelQueryCacheOwners::entries = 0;

/**
Ends the visibility queries of a rendering when it goes out of scope, also
when its processing throws.
*/
class _AppelVisibilityQueryScope {
private:
    /// BORROW: solids owned by the generation or by their bodies; valid during the rendering; never
    /// deleted here.
    java::ArrayList<PolyhedralBoundedSolid*>& querySolids;
    /// BORROW: address of the rendering that took the solids, used only as a key; never deleted
    /// here.
    const void* ownerRef;

    _AppelVisibilityQueryScope(const _AppelVisibilityQueryScope& other);
    _AppelVisibilityQueryScope& operator=(const _AppelVisibilityQueryScope& other);

public:
    /// BORROW: `ownerRef`: kept in attribute `ownerRef` (see its owner); never deleted here.
    _AppelVisibilityQueryScope(java::ArrayList<PolyhedralBoundedSolid*>& querySolids,
                               const void* ownerRef)
        : querySolids(querySolids), ownerRef(ownerRef)
    {
    }

    ~_AppelVisibilityQueryScope()
    {
        HiddenLineRenderer::endVisibilityQueries(querySolids, ownerRef);
    }
};

java::String format5(double value)
{
    return java::String::format("%.5f", value);
}

class AppelEdgeSegment {
private:
    double lineParameter;
    int deltaQI;

public:
    AppelEdgeSegment() : lineParameter(0.0), deltaQI(0) {}

    bool samePosition(const AppelEdgeSegment& other) const
    {
        return std::abs(lineParameter - other.lineParameter) <= VSDK::EPSILON;
    }

    double getLineParameter() const { return lineParameter; }
    void setLineParameter(double value) { lineParameter = value; }
    int getDeltaQI() const { return deltaQI; }
    void addDeltaQI(int value) { deltaQI += value; }
};

/**
Projects a segment to the normalized device coordinates of the camera and
adds the part of it inside the view volume to a line set.
*/
/// BORROW: `lineSetRef`, `projectorRef`: valid during the call; never deleted here.
void addProjectedLine(
    Calligraphic2DBuffer* lineSetRef,
    const Vector3Dd& point0,
    const Vector3Dd& point1,
    const ClipSpaceLineProjector* projectorRef)
{
    if (lineSetRef == 0 || projectorRef == 0) {
        return;
    }
    projectorRef->addSegment(lineSetRef, point0, point1);
}

/// BORROW: `bodyRef`: valid during the call; never deleted here.
Vector3Dd transformToWorld(SimpleBody* bodyRef, const Vector3Dd& localPoint)
{
    if (bodyRef == 0) {
        return localPoint;
    }
    return bodyRef->getTransformationMatrix().multiply(localPoint);
}

/// BORROW: `bodyRef`: valid during the call; never deleted here.
Vector3Dd transformToLocal(SimpleBody* bodyRef, const Vector3Dd& worldPoint)
{
    if (bodyRef == 0) {
        return worldPoint;
    }
    if (!bodyRef->supportsDecomposedPlacement()) {
        // An affine placement with a shear: it has no rotation nor scale
        Matrix4x4d forward;
        Matrix4x4d inverse;
        bodyRef->queryAffinePlacement(forward, inverse);
        return inverse.multiply(worldPoint);
    }

    Vector3Dd translatedPoint = worldPoint.subtract(bodyRef->getPosition());
    Vector3Dd rotatedPoint = bodyRef->getRotationInverse().multiply(translatedPoint);
    Vector3Dd scale = bodyRef->getScale();

    double x = std::abs(scale.x()) > VSDK::EPSILON ? rotatedPoint.x() / scale.x() : 0.0;
    double y = std::abs(scale.y()) > VSDK::EPSILON ? rotatedPoint.y() / scale.y() : 0.0;
    double z = std::abs(scale.z()) > VSDK::EPSILON ? rotatedPoint.z() / scale.z() : 0.0;
    return Vector3Dd(x, y, z);
}

/// BORROW: `faceRef`, `bodyRef`: valid during the call; never deleted here.
/// OWN (return): new object; the caller deletes it.
InfinitePlane* getWorldContainingPlane(
    _PolyhedralBoundedSolidFace* faceRef,
    SimpleBody* bodyRef)
{
    if (faceRef == 0) {
        return 0;
    }

    /// OWN: deleted in this function.
    InfinitePlane* localPlane = faceRef->getContainingPlane();
    if (localPlane == 0) {
        return 0;
    }

    Vector3Dd pointOnFace;
    bool foundPoint = false;
    for (long int i = 0; i < faceRef->getBoundariesList().size() && !foundPoint; ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef =
            loopRef != 0 ? loopRef->getBoundaryStartHalfEdge() : 0;
        if (heRef != 0 && heRef->getStartingVertex() != 0) {
            pointOnFace = heRef->getStartingVertex()->getPosition();
            foundPoint = true;
        }
    }

    if (!foundPoint) {
        delete localPlane;
        return 0;
    }

    Vector3Dd worldPoint = transformToWorld(bodyRef, pointOnFace);
    Vector3Dd localNormal = localPlane->getNormal();
    delete localPlane;

    Vector3Dd worldNormal = bodyRef == 0 ?
        localNormal : bodyRef->transformNormalToWorld(localNormal);

    if (worldNormal.length() <= VSDK::EPSILON) {
        return 0;
    }

    return new InfinitePlane(worldNormal.normalized(), worldPoint);
}

/// BORROW: `faceRef`, `bodyRef`, `cameraRef`: valid during the call; never deleted here.
int isFaceVisibleFromCameraTransformed(
    _PolyhedralBoundedSolidFace* faceRef,
    SimpleBody* bodyRef,
    const Camera* cameraRef)
{
    if (faceRef == 0 || cameraRef == 0) {
        return 0;
    }

    Vector3Dd iv(1, 0, 0);
    Vector3Dd viewingVector = cameraRef->getRotation().multiply(iv);
    /// OWN: deleted in this function.
    InfinitePlane* plane = getWorldContainingPlane(faceRef, bodyRef);
    if (plane == 0) {
        return 0;
    }
    Vector3Dd n = plane->getNormal().normalized();
    delete plane;

    if (cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL) {
        viewingVector = viewingVector.normalized();
        double dot = n.dotProduct(viewingVector);
        if (dot > VSDK::EPSILON) {
            return -1;
        }
        else if (dot < -VSDK::EPSILON) {
            return 1;
        }
        return 0;
    }

    Vector3Dd cameraPosition = cameraRef->getPosition();
    for (long int i = 0; i < faceRef->getBoundariesList().size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if (loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0) {
            continue;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heStartRef = heRef;
        do {
            heRef = heRef->next();
            if (heRef == 0 || heRef->getStartingVertex() == 0) {
                break;
            }
            Vector3Dd p = transformToWorld(bodyRef, heRef->getStartingVertex()->getPosition());
            Vector3Dd t = p.subtract(cameraPosition).multiply(-1).normalized();
            if (t.dotProduct(n) > 0.0) {
                return 1;
            }
        } while (heRef != heStartRef);
    }
    return -1;
}

/// BORROW: `bodyRef`: kept in attribute `bodyRef`, `ownerBodyRef`, `visibleEdgeBodyRef` (see its
/// owner); never deleted here.
/// BORROW: `solidRef`: kept in the query solid; it belongs to the body or to the generation; never
/// deleted here.
/// BORROW: `cameraRef`: valid during the call; never deleted here.
void buildCache(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    SimpleBody* bodyRef,
    PolyhedralBoundedSolid* solidRef,
    java::ArrayList<_AppelEdgeCache*>& cache,
    java::ArrayList<_AppelEdgeCache*>& contourCache,
    const Camera* cameraRef)
{
    if (bodyRef == 0 || solidRef == 0) {
        return;
    }

    HiddenLineQuerySolid querySolid;
    querySolid.setBody(bodyRef);
    querySolid.setSolid(solidRef);
    solids.add(querySolid);

    Vector3Dd prevEnd;
    bool hasPrevEnd = false;
    CircularArrayList<_PolyhedralBoundedSolidEdge*>& edges = solidRef->getEdgesList();

    for (long int i = 0; i < edges.size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* edgeRef = edges.get(i);
        if (edgeRef == 0 || edgeRef->getLeftHalf() == 0 || edgeRef->getRightHalf() == 0 ||
            edgeRef->getLeftHalf()->getStartingVertex() == 0 ||
            edgeRef->getRightHalf()->getStartingVertex() == 0) {
            continue;
        }

        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
        /// never deleted here.
        _PolyhedralBoundedSolidFace* face1Ref = edgeRef->getLeftHalf()->getParentLoop() != 0 ?
            edgeRef->getLeftHalf()->getParentLoop()->getParentFace() : 0;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getParentFace`; valid in this function;
        /// never deleted here.
        _PolyhedralBoundedSolidFace* face2Ref = edgeRef->getRightHalf()->getParentLoop() != 0 ?
            edgeRef->getRightHalf()->getParentLoop()->getParentFace() : 0;
        if (face1Ref == 0 || face2Ref == 0) {
            continue;
        }

        Vector3Dd startPosition =
            transformToWorld(bodyRef, edgeRef->getLeftHalf()->getStartingVertex()->getPosition());
        Vector3Dd endPosition =
            transformToWorld(bodyRef, edgeRef->getRightHalf()->getStartingVertex()->getPosition());
        bool f1 = isFaceVisibleFromCameraTransformed(face1Ref, bodyRef, cameraRef) >= 0;
        bool f2 = isFaceVisibleFromCameraTransformed(face2Ref, bodyRef, cameraRef) >= 0;

        // On the heap, as the references of the Java version: contourCache
        // keeps pointers to them while cache grows.
        cache.add(new _AppelEdgeCache());
        _AppelEdgeCache& materialLine = *cache.get(cache.size() - 1);
        materialLine.setStart(startPosition);
        materialLine.setEnd(endPosition);
        materialLine.setDirection(endPosition.subtract(startPosition));
        materialLine.setOwnerBody(bodyRef);
        materialLine.setOwnerSolid(solidRef);
        materialLine.setLeftFace(face1Ref);
        materialLine.setRightFace(face2Ref);
        materialLine.setEdgeIndex(static_cast<int>(i));
        materialLine.setOrdinal(static_cast<int>(cache.size() - 1));
        materialLine.setOnSequence(hasPrevEnd &&
            prevEnd.subtract(startPosition).length() < VSDK::EPSILON);

        if (!f1 && !f2) {
            materialLine.setEdgeType(_AppelEdgeCache::HIDDEN_LINE);
        }
        else if ((f1 && !f2) || (!f1 && f2)) {
            materialLine.setEdgeType(_AppelEdgeCache::CONTOUR_LINE);
            materialLine.setVisibleEdgeForContourLine(f1 ? face1Ref : face2Ref);
            materialLine.setVisibleEdgeBody(bodyRef);
            contourCache.add(&materialLine);
        }
        else {
            materialLine.setEdgeType(_AppelEdgeCache::VISIBLE_LINE);
        }

        prevEnd = Vector3Dd::copyOf(endPosition);
        hasPrevEnd = true;
    }
}

/// BORROW: `cameraRef`: valid during the call; never deleted here.
int computeMidpointQuantitativeInvisibility(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    const Camera* cameraRef,
    const Vector3Dd& midpoint)
{
    int qi = 0;
    for (long int i = 0; i < solids.size(); ++i) {
        // As Java, through the body: its own world to object transform
        // (and the quantitative invisibility of its own geometry)
        /// BORROW: result of `HiddenLineQuerySolid::getBody`; valid in this function; never deleted
        /// here.
        SimpleBody* bodyRef = solids.get(i).getBody();
        if (bodyRef == 0) {
            continue;
        }
        qi += bodyRef->computeQuantitativeInvisibility(
            cameraRef->getPosition(), midpoint);
    }
    return qi;
}

bool isUnitInterval(double t)
{
    return t >= VSDK::EPSILON && t <= 1.0 - VSDK::EPSILON;
}

/// OWN (return): new object; the caller deletes it.
HiddenLineRenderer::AppelEdgeDump* createEdgeDump(const _AppelEdgeCache& edge)
{
    /// OWN: returned to the caller.
    HiddenLineRenderer::AppelEdgeDump* dump =
        new HiddenLineRenderer::AppelEdgeDump();
    dump->setEdgeIndex(edge.getEdgeIndex());
    dump->setEdgeType(edge.getEdgeType());
    dump->setEdgeTypeName(HiddenLineRenderer::edgeTypeName(edge.getEdgeType()));
    dump->setFace1Id(edge.getLeftFace() != 0 ? edge.getLeftFace()->getId() : -1);
    dump->setFace2Id(edge.getRightFace() != 0 ? edge.getRightFace()->getId() : -1);
    dump->setStart(Vector3Dd(edge.getStart()));
    dump->setEnd(Vector3Dd(edge.getEnd()));
    return dump;
}

/**
Adds to `segments` the line parameters where an edge (or a free line) is
crossed in the image by a contour line: the piercing points of the
sweeping planes "SP2" of the contours (from the eye along each contour
line, figure [APPE1967].5) with the edge, for the contours that pierce
the sweeping plane "SP1" of the edge (the triangle `sp1a`, `sp1b`,
`sp1c`). The quantitative invisibility of a line of a solid can only
change at those points.
*/
/// BORROW: `inCameraRef`, `outputRef`: valid during the call; never deleted here.
void addContourCrossings(
    _AppelEdgeCache& inEdge,
    const Vector3Dd& sp1a,
    const Vector3Dd& sp1b,
    const Vector3Dd& sp1c,
    const Camera* inCameraRef,
    java::ArrayList<_AppelEdgeCache*>& contourCache,
    java::ArrayList<AppelEdgeSegment>& segments,
    int debugEdge,
    _AppelEdgeOutput* outputRef)
{
    Vector3Dd sp2c = inCameraRef->getPosition();

    for (long int i = 0; i < contourCache.size(); ++i) {
        /// BORROW: element of `contourCache`; valid in this function; never deleted here.
        _AppelEdgeCache* clRef = contourCache.get(i);
        if (clRef == 0 || clRef == &inEdge) {
            continue;
        }

        // As Java, `withDirection` keeps the contour direction unnormalized
        // (the constructors normalize it), so `t0` is the contour length
        // The contour is extended by a tolerance at both ends: a contour
        // that crosses the edge in the image at one of its vertices (where
        // it meets the next contour) must still split the edge, and neither
        // of the two contours would if they were shortened. A split at an end
        // of the edge, as from a contour that shares a vertex with it, is
        // dropped by isUnitInterval.
        Ray ray = Ray()
            .withOrigin(clRef->getStart().subtract(clRef->getDirection().multiply(3 * VSDK::EPSILON)))
            .withDirection(clRef->getDirection());
        double t0 = ray.getDirection().length() + 6 * VSDK::EPSILON;
        ray = ray.withDirection(ray.getDirection().normalized());
        /// OWN: deleted in this function.
        Intersection* hit = Triangle::doIntersectionWithTriangle(
            ray, sp1a, sp1b, sp1c);
        if (inEdge.getEdgeIndex() == debugEdge && hit != 0) {
            debugSplit(outputRef, debugEdge, inEdge.getEdgeIndex(),
                java::String("contour cl.edgeIndex=") +
                java::String::valueOf(clRef->getEdgeIndex()) + " sweepHit t=" +
                format5(hit->getT()) + " t0=" + format5(t0) + " accepted=" +
                (hit->getT() < t0 ? "true" : "false"));
        }
        if (hit != 0 && hit->getT() < t0) {
            InfinitePlane plane(clRef->getStart(), clRef->getEnd(), sp2c);
            Ray edgeRay(inEdge.getStart(), inEdge.getDirection().normalized());
            /// OWN: deleted in this function.
            Ray* planeHit = plane.doIntersectionFirstHit(edgeRay);
            if (planeHit == 0) {
                debugSplit(outputRef, debugEdge, inEdge.getEdgeIndex(),
                    java::String("  cl=") +
                    java::String::valueOf(clRef->getEdgeIndex()) +
                    " DISCARDED: edge/SP2 plane intersection null");
            }
            else {
                AppelEdgeSegment segment;
                segment.setLineParameter(planeHit->getT() / inEdge.getDirection().length());
                if (!isUnitInterval(segment.getLineParameter())) {
                    debugSplit(outputRef, debugEdge, inEdge.getEdgeIndex(),
                        java::String("  cl=") +
                        java::String::valueOf(clRef->getEdgeIndex()) +
                        " DISCARDED: split t=" + format5(segment.getLineParameter()) +
                        " outside unit interval");
                }
                else {
                    debugSplit(outputRef, debugEdge, inEdge.getEdgeIndex(),
                        java::String("  cl=") +
                        java::String::valueOf(clRef->getEdgeIndex()) +
                        " ADDED split t=" + format5(segment.getLineParameter()));
                    segments.add(segment);
                }
                delete planeHit;
            }
        }
        delete hit;
    }
}

/**
Sorts the breaking points of a line by their line parameter.
*/
void sortAndMergeSegments(java::ArrayList<AppelEdgeSegment>& segments)
{
    segments.sort([](const AppelEdgeSegment& a, const AppelEdgeSegment& b) {
            if (a.getLineParameter() < b.getLineParameter() - VSDK::EPSILON) return true;
            if (a.getLineParameter() > b.getLineParameter() + VSDK::EPSILON) return false;
            return false;
        });

    for (size_t i = 0; i + 1 < static_cast<size_t>(segments.size()); ) {
        if (segments.get(i).samePosition(segments.get(i + 1))) {
            segments.get(i + 1).addDeltaQI(segments.get(i).getDeltaQI());
            segments.remove(static_cast<long>(i));
        }
        else {
            ++i;
        }
    }
}

/// BORROW: `minmaxRef`: valid during the call; never deleted here.
bool segmentOverlapsMinMax(const Vector3Dd& a, const Vector3Dd& b,
                           const double* minmaxRef)
{
    double tolerance = 10*VSDK::EPSILON;

    if ( minmaxRef == 0 ) {
        return true;
    }
    return java::Math::max(a.x(), b.x()) >= minmaxRef[0] - tolerance &&
           java::Math::min(a.x(), b.x()) <= minmaxRef[3] + tolerance &&
           java::Math::max(a.y(), b.y()) >= minmaxRef[1] - tolerance &&
           java::Math::min(a.y(), b.y()) <= minmaxRef[4] + tolerance &&
           java::Math::max(a.z(), b.z()) >= minmaxRef[2] - tolerance &&
           java::Math::min(a.z(), b.z()) <= minmaxRef[5] + tolerance;
}

/**
Adds to `segments` the line parameters where a free line pierces the
boundary of a solid: unlike the edges of the solids, which never cross
other faces (see `buildCache`), a free line can pass through a solid (i.e.
a reference grid through the solids standing on it), and its quantitative
invisibility also changes there, where its visible part enters into the
solid.
The test is made in the coordinates of each solid, where the line
parameter is the same (it is preserved by affine transformations): the
crossing with the containing plane of each face is a piercing point if it
lies on the boundary of the solid.
(C++ port: the boundary representation of each solid is the one kept with
its body in `solids`.)
*/
void addSolidPiercings(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    _AppelEdgeCache& inLine,
    java::ArrayList<AppelEdgeSegment>& segments)
{
    long int i;
    int j;

    for ( i = 0; i < solids.size(); i++ ) {
        /// BORROW: result of `HiddenLineQuerySolid::getBody`; valid in this function; never deleted
        /// here.
        SimpleBody* bodyRef = solids.get(i).getBody();
        /// BORROW: result of `HiddenLineQuerySolid::getSolid`; valid in this function; never
        /// deleted here.
        PolyhedralBoundedSolid* brepRef = solids.get(i).getSolid();
        Vector3Dd a = transformToLocal(bodyRef, inLine.getStart());
        Vector3Dd b = transformToLocal(bodyRef, inLine.getEnd());

        /// OWN: deleted in this function.
        double* minmax = brepRef->getMinMax();
        bool overlaps = segmentOverlapsMinMax(a, b, minmax);
        delete[] minmax;
        if ( !overlaps ) {
            continue;
        }
        for ( j = 0; j < brepRef->getPolygonsList().size(); j++ ) {
            /// OWN: deleted in this function.
            InfinitePlane* plane =
                brepRef->getPolygonsList().get(j)->getContainingPlane();
            if ( plane == 0 ) {
                continue;
            }
            double da = plane->pointDistance(a);
            double db = plane->pointDistance(b);
            delete plane;
            if ( da * db >= 0.0 ) {
                // Both ends at the same side, or one of them on the plane
                // (then it is a breaking point of the line already)
                continue;
            }
            double t = da / (da - db);
            if ( !isUnitInterval(t) ) {
                continue;
            }
            Vector3Dd p = a.add(b.subtract(a).multiply(t));
            if ( brepRef->doContainmentTest(p, 10*VSDK::EPSILON) != Geometry::LIMIT ) {
                continue;
            }
            AppelEdgeSegment segment;
            segment.setLineParameter(t);
            segments.add(segment);
        }
    }
}

/**
Draws a free line: a line that is not an edge of any of the solids (i.e.
a curve or a reference grid), so it is hidden by the solids but does not
hide anything, nor is a contour. As the lines of the solids, it is broken
where its quantitative invisibility can change (where contour lines cross
it in the image, and where it pierces a solid), and each sub-segment is
classified by the quantitative invisibility of its midpoint.
*/
/// BORROW: `inCameraRef`, `projectorRef`, `outVisibleLineSetRef`, `outHiddenLineSetRef`: valid
/// during the call; never deleted here.
void processFreeLineToBeDrawn(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    _AppelEdgeCache& inLine,
    const Camera* inCameraRef,
    const ClipSpaceLineProjector* projectorRef,
    Calligraphic2DBuffer* outVisibleLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    java::ArrayList<_AppelEdgeCache*>& contourCache,
    int debugEdge)
{
    if ( inLine.getDirection().length() < VSDK::EPSILON ) {
        return;
    }

    java::ArrayList<AppelEdgeSegment> segments;
    segments.add(AppelEdgeSegment());
    addContourCrossings(inLine, inLine.getStart(), inLine.getEnd(),
        inCameraRef->getPosition(), inCameraRef, contourCache, segments,
        debugEdge, 0);
    addSolidPiercings(solids, inLine, segments);
    AppelEdgeSegment endSegment;
    endSegment.setLineParameter(1.0);
    segments.add(endSegment);
    sortAndMergeSegments(segments);

    for (long int i = 0; i + 1 < segments.size(); ++i) {
        double val1 = segments.get(i).getLineParameter();
        double val2 = segments.get(i + 1).getLineParameter();
        Vector3Dd pos1 = inLine.getStart().add(inLine.getDirection().multiply(val1));
        Vector3Dd pos2 = inLine.getStart().add(inLine.getDirection().multiply(val2));
        Vector3Dd posx = inLine.getStart().add(
            inLine.getDirection().multiply((val1 + val2) / 2));

        if ( computeMidpointQuantitativeInvisibility(solids, inCameraRef,
                 posx) == 0 ) {
            addProjectedLine(outVisibleLineSetRef, pos1, pos2, projectorRef);
        }
        else {
            addProjectedLine(outHiddenLineSetRef, pos1, pos2, projectorRef);
        }
    }
}

/// BORROW: `inCameraRef`, `projectorRef`, `outVisibleContourLineSetRef`,
/// `outVisibleNonContourLineSetRef`, `outHiddenLineSetRef`, `edgeDumpRef`, `outputRef`: valid
/// during the call; never deleted here.
void processLineToBeDrawn(
    java::ArrayList<HiddenLineQuerySolid>& solids,
    _AppelEdgeCache& inEdge,
    const Camera* inCameraRef,
    const ClipSpaceLineProjector* projectorRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    java::ArrayList<_AppelEdgeCache*>& contourCache,
    HiddenLineRenderer::AppelEdgeDump* edgeDumpRef,
    int debugEdge,
    _AppelEdgeOutput* outputRef)
{
    //- 1. Compute the sweep plane triangle ---------------------------
    // Defines plane "SP1" on figure [APPE1967].5.
    Vector3Dd sp1a = inEdge.getStart();
    Vector3Dd sp1b = inEdge.getEnd();
    Vector3Dd sp1c = inCameraRef->getPosition();

    //- 2. Break current edge into segments ---------------------------
    java::ArrayList<AppelEdgeSegment> segments;
    segments.add(AppelEdgeSegment());
    addContourCrossings(inEdge, sp1a, sp1b, sp1c, inCameraRef, contourCache,
        segments, debugEdge, outputRef);
    AppelEdgeSegment endSegment;
    endSegment.setLineParameter(1.0);
    segments.add(endSegment);

    //- 3. Sort segment set -------------------------------------------
    sortAndMergeSegments(segments);

    for (size_t i = 0; i + 1 < static_cast<size_t>(segments.size()); ++i) {
        double t1 = segments.get(i).getLineParameter();
        double t2 = segments.get(i + 1).getLineParameter();
        Vector3Dd pos1 = inEdge.getStart().add(inEdge.getDirection().multiply(t1));
        Vector3Dd pos2 = inEdge.getStart().add(inEdge.getDirection().multiply(t2));
        Vector3Dd midpoint = inEdge.getStart().add(
            inEdge.getDirection().multiply((t1 + t2) * 0.5));

        int midpointQi =
            computeMidpointQuantitativeInvisibility(solids, inCameraRef, midpoint);

        if (midpointQi == 0) {
            if (inEdge.getEdgeType() == _AppelEdgeCache::CONTOUR_LINE) {
                addProjectedLine(outVisibleContourLineSetRef, pos1, pos2, projectorRef);
            }
            else {
                addProjectedLine(outVisibleNonContourLineSetRef, pos1, pos2, projectorRef);
            }
        }
        else {
            addProjectedLine(outHiddenLineSetRef, pos1, pos2, projectorRef);
        }

        if (edgeDumpRef != 0) {
            HiddenLineRenderer::AppelSegmentDump segmentDump;
            segmentDump.setTStart(t1);
            segmentDump.setTEnd(t2);
            segmentDump.setStart(Vector3Dd(pos1));
            segmentDump.setEnd(Vector3Dd(pos2));
            segmentDump.setMidpoint(Vector3Dd(midpoint));
            segmentDump.setMidpointQuantitativeInvisibility(midpointQi);
            segmentDump.setClassification(midpointQi == 0 ? "visible" : "hidden");
            edgeDumpRef->getSegments().add(segmentDump);
        }
    }
}

} // namespace

int HiddenLineRenderer::isFaceVisibleFromCamera(
    _PolyhedralBoundedSolidFace* faceRef,
    const Camera* cameraRef)
{
    if (faceRef == 0 || cameraRef == 0) {
        return 0;
    }

    Vector3Dd iv(1, 0, 0);
    Vector3Dd viewingVector = cameraRef->getRotation().multiply(iv);
    /// OWN: deleted in this function.
    InfinitePlane* plane = faceRef->getContainingPlane();
    if (plane == 0) {
        return 0;
    }
    Vector3Dd n = plane->getNormal().normalized();
    delete plane;

    if (cameraRef->getProjectionMode() == Camera::PROJECTION_MODE_ORTHOGONAL) {
        viewingVector = viewingVector.normalized();
        double dot = n.dotProduct(viewingVector);
        if (dot > VSDK::EPSILON) {
            return -1;
        }
        else if (dot < -VSDK::EPSILON) {
            return 1;
        }
        return 0;
    }

    Vector3Dd cameraPosition = cameraRef->getPosition();
    for (long int i = 0; i < faceRef->getBoundariesList().size(); ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        if (loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0) {
            continue;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
        /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getBoundaryStartHalfEdge();
        /// BORROW: `heRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heStartRef = heRef;
        do {
            heRef = heRef->next();
            if (heRef == 0 || heRef->getStartingVertex() == 0) {
                break;
            }
            Vector3Dd p = heRef->getStartingVertex()->getPosition();
            Vector3Dd t = p.subtract(cameraPosition).multiply(-1).normalized();
            if (t.dotProduct(n) > 0.0) {
                return 1;
            }
        } while (heRef != heStartRef);
    }
    return -1;
}

java::String HiddenLineRenderer::edgeTypeName(int edgeType)
{
    switch ( edgeType ) {
      case _AppelEdgeCache::HIDDEN_LINE: return "hidden";
      case _AppelEdgeCache::CONTOUR_LINE: return "contour";
      case _AppelEdgeCache::VISIBLE_LINE: return "visible";
      default: return "unknown";
    }
}

/**
Given a viewing camera and a set of bodies, this method generates three
sets of lines for visible/hidden line rendering, as described in
paper [APPE1967] and section [FOLE1992].15.3.2. The resulting line sets
are projected to 2D calligraphic buffers and separated into visible
contour, visible non-contour and hidden segments.
*/
void HiddenLineRenderer::executeAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef)
{
    // Rendering path: do not collect the per-edge diagnostic dump
    AppelAlgorithmDump unusedDump;
    runAppelAlgorithm(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef, false, unusedDump,
        0, 0, 0);
}

/**
As `executeAppelAlgorithm`, also presenting sets of free lines: lines
that are not edges of the solids (i.e. curves, or a reference grid), given
in world coordinates, which are hidden by the solids but do not hide
anything. The visible and hidden parts of the lines of
`inFreeLineSets[i]` are reported in `outVisibleFreeLineSets[i]` and
`outHiddenFreeLineSets[i]`, so each set can be drawn with its own style.
*/
void HiddenLineRenderer::executeAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets)
{
    AppelAlgorithmDump unusedDump;
    runAppelAlgorithm(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef, false, unusedDump,
        &inFreeLineSets, &outVisibleFreeLineSets, &outHiddenFreeLineSets);
}

void HiddenLineRenderer::executeAppelAlgorithmWithDiagnostics(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    AppelAlgorithmDump& outDump)
{
    runAppelAlgorithm(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef, true, outDump,
        0, 0, 0);
}

void HiddenLineRenderer::runAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    bool collectDiagnostics,
    AppelAlgorithmDump& outDump,
    const java::ArrayList<Calligraphic3DBuffer*>* inFreeLineSetsRef,
    java::ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSetsRef,
    java::ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSetsRef)
{
    if (inCameraRef == 0 || outVisibleContourLineSetRef == 0 ||
        outVisibleNonContourLineSetRef == 0 || outHiddenLineSetRef == 0) {
        return;
    }

    // Declared before the scope of the queries: its solids are deleted
    // after their queries end
    _AppelRenderGeneration generation;
    prepareGeneration(inSimpleBodyArray, inCameraRef, collectDiagnostics,
        generation);
    _AppelEdgeOutput output(outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef);
    output.setEdgeDumps(collectDiagnostics ? &outDump.getEdges() : 0);

    java::ArrayList<PolyhedralBoundedSolid*> querySolids;
    beginVisibilityQueries(generation, &generation, querySolids);
    _AppelVisibilityQueryScope queries(querySolids, &generation);

    processEdgeRange(generation, 0, static_cast<int>(generation.getCache().size()),
        output);
    if ( inFreeLineSetsRef != 0 ) {
        processFreeLineSets(generation, *inFreeLineSetsRef,
            *outVisibleFreeLineSetsRef, *outHiddenFreeLineSetsRef);
    }
}

_AppelRenderGeneration::_AppelRenderGeneration()
    : solids(),
      cache(),
      contourCache(),
      cameraRef(0),
      projector(0),
      collectDiagnostics(false),
      debugEdgeIndex(-1),
      onlyPolyhedralBoundedSolids(true)
{
}

_AppelRenderGeneration::~_AppelRenderGeneration()
{
    for (long int i = 0; i < ownedSolids.size(); ++i) {
        delete ownedSolids.get(i);
    }
    for (long int i = 0; i < cache.size(); ++i) {
        delete cache.get(i);
    }
    delete projector;
}

void HiddenLineRenderer::prepareGeneration(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    bool collectDiagnostics,
    _AppelRenderGeneration& outGeneration)
{
    outGeneration.setCamera(inCameraRef);
    outGeneration.setCollectDiagnostics(collectDiagnostics);
    outGeneration.setDebugEdgeIndex(debugEdgeIndex);
    outGeneration.setOnlyPolyhedralBoundedSolids(true);

    for (long int i = 0; i < inSimpleBodyArray.size(); ++i) {
        /// BORROW: element of `inSimpleBodyArray`; valid in this function; never deleted here.
        SimpleBody* bodyRef = inSimpleBodyArray.get(i);
        if (bodyRef == 0 || bodyRef->getGeometry() == 0) {
            continue;
        }
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Volume* volumeRef = dynamic_cast<Volume*>(bodyRef->getGeometry());
        if (volumeRef == 0) {
            continue;
        }

        /// BORROW: geometry of the body or solid given to the generation; never deleted here.
        PolyhedralBoundedSolid* solidRef = dynamic_cast<PolyhedralBoundedSolid*>(volumeRef);
        if (solidRef == 0) {
            solidRef = volumeRef->exportToPolyhedralBoundedSolid();
            if (solidRef == 0) {
                continue;
            }
            outGeneration.ownSolid(solidRef);
            outGeneration.setOnlyPolyhedralBoundedSolids(false);
        }
        buildCache(
            outGeneration.getSolids(),
            bodyRef,
            solidRef,
            outGeneration.getCache(),
            outGeneration.getContourCache(),
            inCameraRef);
    }
    outGeneration.setProjector(new ClipSpaceLineProjector(inCameraRef));
}

void HiddenLineRenderer::beginVisibilityQueries(
    _AppelRenderGeneration& generation,
    const void* ownerRef,
    java::ArrayList<PolyhedralBoundedSolid*>& outQuerySolids)
{
    for (long int i = 0; i < generation.getSolids().size(); ++i) {
        /// BORROW: result of `HiddenLineQuerySolid::getSolid`; valid in this function; never
        /// deleted here.
        PolyhedralBoundedSolid* solidRef = generation.getSolids().get(i).getSolid();
        bool seen = false;
        for (long int j = 0; j < outQuerySolids.size() && !seen; ++j) {
            seen = outQuerySolids.get(j) == solidRef;
        }
        if (solidRef != 0 && !seen) {
            outQuerySolids.add(solidRef);
        }
    }
    _AppelQueryCacheOwners::acquire(outQuerySolids, ownerRef);
    try {
        for (long int i = 0; i < outQuerySolids.size(); ++i) {
            outQuerySolids.get(i)->beginVisibilityQueries();
        }
    }
    catch (...) {
        endVisibilityQueries(outQuerySolids, ownerRef);
        outQuerySolids.clear();
        throw;
    }
}

void HiddenLineRenderer::endVisibilityQueries(
    java::ArrayList<PolyhedralBoundedSolid*>& querySolids,
    const void* ownerRef)
{
    for (long int i = 0; i < querySolids.size(); ++i) {
        querySolids.get(i)->endVisibilityQueries();
    }
    _AppelQueryCacheOwners::release(querySolids, ownerRef);
}

bool HiddenLineRenderer::isQueryingSolid(const PolyhedralBoundedSolid* solidRef)
{
    return _AppelQueryCacheOwners::isTaken(solidRef);
}

void HiddenLineRenderer::processEdgeRange(
    _AppelRenderGeneration& generation,
    int firstEdge,
    int endEdge,
    _AppelEdgeOutput& output)
{
    for (int i = firstEdge; i < endEdge; ++i) {
        _AppelEdgeCache& edge = *generation.getCache().get(i);
        /// OWN: deleted in this function.
        AppelEdgeDump* edgeDump =
            generation.isCollectDiagnostics() ? createEdgeDump(edge) : 0;
        // Every cached edge is resolved through the quantitative
        // invisibility test, hidden ones included (see Java)
        switch (edge.getEdgeType()) {
          case _AppelEdgeCache::HIDDEN_LINE:
          case _AppelEdgeCache::CONTOUR_LINE:
          case _AppelEdgeCache::VISIBLE_LINE:
            processLineToBeDrawn(generation.getSolids(), edge, generation.getCamera(),
                generation.getProjector(), output.getVisibleContourLines(),
                output.getVisibleNonContourLines(), output.getHiddenLines(),
                generation.getContourCache(), edgeDump,
                generation.getDebugEdgeIndex(), &output);
            break;
          default:
            break;
        }
        if (edgeDump != 0) {
            if (output.getEdgeDumps() != 0) {
                output.getEdgeDumps()->add(*edgeDump);
            }
            delete edgeDump;
        }
    }
}

void HiddenLineRenderer::processFreeLineSets(
    _AppelRenderGeneration& generation,
    const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets)
{
    long int i;
    int j;

    for ( i = 0; i < inFreeLineSets.size(); i++ ) {
        /// BORROW: element of `inFreeLineSets`; valid in this function; never deleted here.
        Calligraphic3DBuffer* linesRef = inFreeLineSets.get(i);
        for ( j = 0; j < linesRef->getNumLines(); j++ ) {
            Vector3Dd end0;
            Vector3Dd end1;
            linesRef->get3DLine(j, end0, end1);
            _AppelEdgeCache freeLine;
            freeLine.setStart(end0);
            freeLine.setEnd(end1);
            freeLine.setDirection(freeLine.getEnd().subtract(freeLine.getStart()));
            freeLine.setEdgeType(_AppelEdgeCache::VISIBLE_LINE);
            // Not an edge of a solid (nor selectable by debugEdgeIndex)
            freeLine.setEdgeIndex(FREE_LINE_EDGE_INDEX);
            processFreeLineToBeDrawn(generation.getSolids(), freeLine,
                generation.getCamera(), generation.getProjector(),
                outVisibleFreeLineSets.get(i), outHiddenFreeLineSets.get(i),
                generation.getContourCache(), generation.getDebugEdgeIndex());
        }
    }
}
