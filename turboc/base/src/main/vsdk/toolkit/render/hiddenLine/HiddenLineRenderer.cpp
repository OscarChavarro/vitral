#include <math.h>

#include "java/lang/Math.h"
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
#include "vsdk/toolkit/common/Cpp98Support.h"

class AppelEdgeSegment;

/**
Orders segments by line parameter, with an `VSDK::EPSILON` tolerance (the
`compareTo` of the Java `_AppelEdgeSegment`).
*/
class AppelEdgeSegmentOrder : public Comparator<AppelEdgeSegment> {
public:
    int compare(const AppelEdgeSegment& a, const AppelEdgeSegment& b) const;
};

class AppelEdgeSegment {
private:
    double lineParameter;
    int deltaQI;

public:
    AppelEdgeSegment() : lineParameter(0.0), deltaQI(0) {}

    double getLineParameter() const { return lineParameter; }
    void setLineParameter(double value) { lineParameter = value; }
    int getDeltaQI() const { return deltaQI; }
    void addDeltaQI(int value) { deltaQI += value; }

    BOOLEAN samePosition(const AppelEdgeSegment& other) const
    {
        return Cpp98Support::abs(lineParameter - other.lineParameter) <= VSDK::EPSILON;
    }
};

int AppelEdgeSegmentOrder::compare(const AppelEdgeSegment& a,
    const AppelEdgeSegment& b) const
{
    if (a.getLineParameter() < b.getLineParameter() - VSDK::EPSILON) return -1;
    if (a.getLineParameter() > b.getLineParameter() + VSDK::EPSILON) return 1;
    return 0;
}

class AppelEdgeCache {
public:
    enum {
        HIDDEN_LINE = 0,
        VISIBLE_LINE = 1,
        CONTOUR_LINE = 2
    };

private:
    int edgeType;
    BOOLEAN onSequence;
    Vector3Dd start;
    Vector3Dd end;
    Vector3Dd direction;
    /// BORROW: body of the scene of the caller; must outlive the rendering; never deleted here.
    SimpleBody* ownerBodyRef;
    /// BORROW: solid kept in the query solids of the rendering; valid until it ends; never deleted
    /// here.
    PolyhedralBoundedSolid* ownerSolidRef;
    /// ARENA: face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace* visibleEdgeForContourLineRef;
    /// BORROW: body of the scene of the caller; must outlive the rendering; never deleted here.
    SimpleBody* visibleEdgeBodyRef;
    /// ARENA: face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace* leftFaceRef;
    /// ARENA: face of the B-rep solid of its body; deleted with the solid.
    _PolyhedralBoundedSolidFace* rightFaceRef;
    int edgeIndex;

public:
    AppelEdgeCache()
        : edgeType(VISIBLE_LINE),
          onSequence(FALSE),
          start(),
          end(),
          direction(),
          ownerBodyRef(0),
          ownerSolidRef(0),
          visibleEdgeForContourLineRef(0),
          visibleEdgeBodyRef(0),
          leftFaceRef(0),
          rightFaceRef(0),
          edgeIndex(-1)
    {
    }

    void setStart(const Vector3Dd& s) { start = Vector3Dd(s); }
    void setEnd(const Vector3Dd& e) { end = Vector3Dd(e); }

    int getEdgeType() const { return edgeType; }
    void setEdgeType(int value) { edgeType = value; }
    void setOnSequence(BOOLEAN value) { onSequence = value; }
    /// BORROW: `valueRef`: kept in attribute `ownerBodyRef` (see its owner); never deleted
    /// here.
    void setOwnerBody(SimpleBody* valueRef) { ownerBodyRef = valueRef; }
    /// BORROW: `valueRef`: kept in attribute `ownerSolidRef` (see its owner); never deleted
    /// here.
    void setOwnerSolid(PolyhedralBoundedSolid* valueRef) { ownerSolidRef = valueRef; }
    /// ARENA: `valueRef`: face of the B-rep solid of its body; deleted with the solid.
    void setVisibleEdgeForContourLine(_PolyhedralBoundedSolidFace* valueRef)
    { visibleEdgeForContourLineRef = valueRef; }
    /// BORROW: `valueRef`: kept in attribute `visibleEdgeBodyRef` (see its owner); never deleted
    /// here.
    void setVisibleEdgeBody(SimpleBody* valueRef) { visibleEdgeBodyRef = valueRef; }
    /// ARENA: `valueRef`: face of the B-rep solid of its body; deleted with the solid.
    void setLeftFace(_PolyhedralBoundedSolidFace* valueRef) { leftFaceRef = valueRef; }
    /// ARENA: `valueRef`: face of the B-rep solid of its body; deleted with the solid.
    void setRightFace(_PolyhedralBoundedSolidFace* valueRef) { rightFaceRef = valueRef; }
    void setEdgeIndex(int value) { edgeIndex = value; }
    const Vector3Dd& getDirection() const { return direction; }
    void setDirection(const Vector3Dd& value) { direction = value; }
    const Vector3Dd& getStart() const { return start; }
    const Vector3Dd& getEnd() const { return end; }
};

/// `edgeIndex` of the free lines, which are not edges of any solid
static const int FREE_LINE_EDGE_INDEX = -2;

/**
Projects a segment to the normalized device coordinates of the camera and
adds the part of it inside the view volume to a line set.
*/
/// BORROW: `lineSetRef`, `cameraRef`: valid during the call; never deleted here.
static void addProjectedLine(
    Calligraphic2DBuffer* lineSetRef,
    const Vector3Dd& point0,
    const Vector3Dd& point1,
    const Camera* cameraRef)
{
    if (lineSetRef == 0 || cameraRef == 0) {
        return;
    }
    ClipSpaceLineProjector(cameraRef).addSegment(lineSetRef, point0, point1);
}

/// BORROW: `bodyRef`: valid during the call; never deleted here.
static Vector3Dd transformToWorld(SimpleBody* bodyRef, const Vector3Dd& localPoint)
{
    if (bodyRef == 0) {
        return localPoint;
    }
    return bodyRef->getTransformationMatrix().multiply(localPoint);
}

/// BORROW: `bodyRef`: valid during the call; never deleted here.
static Vector3Dd transformToLocal(SimpleBody* bodyRef, const Vector3Dd& worldPoint)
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

    double x = Cpp98Support::abs(scale.x()) > VSDK::EPSILON ? rotatedPoint.x() / scale.x() : 0.0;
    double y = Cpp98Support::abs(scale.y()) > VSDK::EPSILON ? rotatedPoint.y() / scale.y() : 0.0;
    double z = Cpp98Support::abs(scale.z()) > VSDK::EPSILON ? rotatedPoint.z() / scale.z() : 0.0;
    return Vector3Dd(x, y, z);
}

/// BORROW: `faceRef`, `bodyRef`: valid during the call; never deleted here.
/// OWN (return): new object; the caller deletes it.
static InfinitePlane* getWorldContainingPlane(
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
    BOOLEAN foundPoint = FALSE;
    for (long int i = 0; i < faceRef->getBoundariesList().size() && !foundPoint; ++i) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef =
            loopRef != 0 ? loopRef->getBoundaryStartHalfEdge() : 0;
        if (heRef != 0 && heRef->getStartingVertex() != 0) {
            pointOnFace = heRef->getStartingVertex()->getPosition();
            foundPoint = TRUE;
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
static int isFaceVisibleFromCameraTransformed(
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

/// BORROW: `bodyRef`: kept in attribute `ownerBodyRef`, `visibleEdgeBodyRef`, `bodyRef` (see its
/// owner); never deleted here.
/// BORROW: `solidRef`: kept in the query solid; it belongs to the body or to `runAppelAlgorithm`;
/// never deleted here.
/// BORROW: `cameraRef`: valid during the call; never deleted here.
static void buildCache(
    ArrayList<HiddenLineQuerySolid>& solids,
    SimpleBody* bodyRef,
    PolyhedralBoundedSolid* solidRef,
    ArrayList<AppelEdgeCache>& cache,
    ArrayList<AppelEdgeCache*>& contourCache,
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
    BOOLEAN hasPrevEnd = FALSE;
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
        BOOLEAN f1 = isFaceVisibleFromCameraTransformed(face1Ref, bodyRef, cameraRef) >= 0;
        BOOLEAN f2 = isFaceVisibleFromCameraTransformed(face2Ref, bodyRef, cameraRef) >= 0;

        cache.add(AppelEdgeCache());
        AppelEdgeCache& materialLine = cache.get(cache.size() - 1);
        materialLine.setStart(startPosition);
        materialLine.setEnd(endPosition);
        materialLine.setDirection(endPosition.subtract(startPosition));
        materialLine.setOwnerBody(bodyRef);
        materialLine.setOwnerSolid(solidRef);
        materialLine.setLeftFace(face1Ref);
        materialLine.setRightFace(face2Ref);
        materialLine.setEdgeIndex(((int)(i)));
        materialLine.setOnSequence(hasPrevEnd &&
            prevEnd.subtract(startPosition).length() < VSDK::EPSILON);

        if (!f1 && !f2) {
            materialLine.setEdgeType(AppelEdgeCache::HIDDEN_LINE);
        }
        else if ((f1 && !f2) || (!f1 && f2)) {
            materialLine.setEdgeType(AppelEdgeCache::CONTOUR_LINE);
            materialLine.setVisibleEdgeForContourLine(f1 ? face1Ref : face2Ref);
            materialLine.setVisibleEdgeBody(bodyRef);
            // C++ port note: the pointer to the cache entry is added to
            // `contourCache` by `executeAppelAlgorithm` once the cache is
            // complete, as growing `cache` moves its entries
        }
        else {
            materialLine.setEdgeType(AppelEdgeCache::VISIBLE_LINE);
        }

        prevEnd = Vector3Dd::copyOf(endPosition);
        hasPrevEnd = TRUE;
    }
}

/// BORROW: `cameraRef`: valid during the call; never deleted here.
static int computeMidpointQuantitativeInvisibility(
    ArrayList<HiddenLineQuerySolid>& solids,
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

static BOOLEAN isUnitInterval(double t)
{
    return t >= VSDK::EPSILON && t <= 1.0 - VSDK::EPSILON;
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
/// BORROW: `inCameraRef`: valid during the call; never deleted here.
static void addContourCrossings(
    AppelEdgeCache& inEdge,
    const Vector3Dd& sp1a,
    const Vector3Dd& sp1b,
    const Vector3Dd& sp1c,
    const Camera* inCameraRef,
    ArrayList<AppelEdgeCache*>& contourCache,
    ArrayList<AppelEdgeSegment>& segments)
{
    Vector3Dd sp2c = inCameraRef->getPosition();

    long i;
    for (i = 0; i < contourCache.size(); ++i) {
        /// BORROW: element of `contourCache`; valid in this function; never deleted here.
        AppelEdgeCache* clRef = contourCache.get(i);
        if (clRef == 0 || clRef == &inEdge) {
            continue;
        }

        // The contour is extended by a tolerance at both ends: a contour
        // that crosses the edge in the image at one of its vertices (where
        // it meets the next contour) must still split the edge, and neither
        // of the two contours would if they were shortened. A split at an end
        // of the edge, as from a contour that shares a vertex with it, is
        // dropped by isUnitInterval. As Java, `withDirection` keeps the
        // contour direction unnormalized (the constructors normalize it), so
        // `t0` is the contour length
        Ray ray = Ray()
            .withOrigin(clRef->getStart().subtract(clRef->getDirection().multiply(3 * VSDK::EPSILON)))
            .withDirection(clRef->getDirection());
        double t0 = ray.getDirection().length() + 6 * VSDK::EPSILON;
        ray = ray.withDirection(ray.getDirection().normalized());
        /// OWN: deleted in this function.
        Intersection* hit = Triangle::doIntersectionWithTriangle(
            ray, sp1a, sp1b, sp1c);
        if (hit != 0 && hit->getT() < t0) {
            InfinitePlane plane(clRef->getStart(), clRef->getEnd(), sp2c);
            Ray edgeRay(inEdge.getStart(), inEdge.getDirection().normalized());
            /// OWN: deleted in this function.
            Ray* planeHit = plane.doIntersectionFirstHit(edgeRay);
            if (planeHit != 0) {
                AppelEdgeSegment segment;
                segment.setLineParameter(planeHit->getT() / inEdge.getDirection().length());
                if (isUnitInterval(segment.getLineParameter())) {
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
static void sortAndMergeSegments(ArrayList<AppelEdgeSegment>& segments)
{
    long i;

    segments.sort(AppelEdgeSegmentOrder());

    for (i = 0; i + 1 < segments.size(); ) {
        if (segments.get(i).samePosition(segments.get(i + 1))) {
            segments.get(i + 1).addDeltaQI(segments.get(i).getDeltaQI());
            segments.remove(i);
        }
        else {
            ++i;
        }
    }
}

/// BORROW: `minmaxRef`: valid during the call; never deleted here.
static BOOLEAN segmentOverlapsMinMax(const Vector3Dd& a, const Vector3Dd& b,
                                     const double* minmaxRef)
{
    double tolerance = 10*VSDK::EPSILON;

    if (minmaxRef == 0) {
        return TRUE;
    }
    return Math::max(a.x(), b.x()) >= minmaxRef[0] - tolerance &&
           Math::min(a.x(), b.x()) <= minmaxRef[3] + tolerance &&
           Math::max(a.y(), b.y()) >= minmaxRef[1] - tolerance &&
           Math::min(a.y(), b.y()) <= minmaxRef[4] + tolerance &&
           Math::max(a.z(), b.z()) >= minmaxRef[2] - tolerance &&
           Math::min(a.z(), b.z()) <= minmaxRef[5] + tolerance;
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

C++ port note: the solids carry their boundary representations, the
Java list `breps`; the bounds and planes returned by the solids are
deleted here.
*/
static void addSolidPiercings(
    ArrayList<HiddenLineQuerySolid>& solids,
    AppelEdgeCache& inLine,
    ArrayList<AppelEdgeSegment>& segments)
{
    long i;
    long j;

    for (i = 0; i < solids.size(); i++) {
        /// BORROW: result of `HiddenLineQuerySolid::getBody`; valid in this function; never deleted
        /// here.
        SimpleBody* bodyRef = solids.get(i).getBody();
        /// BORROW: result of `HiddenLineQuerySolid::getSolid`; valid in this function; never
        /// deleted here.
        PolyhedralBoundedSolid* brepRef = solids.get(i).getSolid();
        if (bodyRef == 0 || brepRef == 0) {
            continue;
        }
        Vector3Dd a = transformToLocal(bodyRef, inLine.getStart());
        Vector3Dd b = transformToLocal(bodyRef, inLine.getEnd());

        /// OWN: deleted in this function.
        double* minmax = brepRef->getMinMax();
        BOOLEAN overlaps = segmentOverlapsMinMax(a, b, minmax);
        delete[] minmax;
        if (!overlaps) {
            continue;
        }
        for (j = 0; j < brepRef->getPolygonsList().size(); j++) {
            /// OWN: deleted in this function.
            InfinitePlane* plane =
                brepRef->getPolygonsList().get(j)->getContainingPlane();
            if (plane == 0) {
                continue;
            }
            double da = plane->pointDistance(a);
            double db = plane->pointDistance(b);
            delete plane;
            if (da * db >= 0.0) {
                // Both ends at the same side, or one of them on the plane
                // (then it is a breaking point of the line already)
                continue;
            }
            double t = da / (da - db);
            if (!isUnitInterval(t)) {
                continue;
            }
            Vector3Dd p = a.add(b.subtract(a).multiply(t));
            if (brepRef->doContainmentTest(p, 10*VSDK::EPSILON) != Geometry::LIMIT) {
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
/// BORROW: `inCameraRef`, `outVisibleLineSetRef`, `outHiddenLineSetRef`: valid during the call;
/// never deleted here.
static void processFreeLineToBeDrawn(
    ArrayList<HiddenLineQuerySolid>& solids,
    AppelEdgeCache& inLine,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    ArrayList<AppelEdgeCache*>& contourCache)
{
    ArrayList<AppelEdgeSegment> segments;
    AppelEdgeSegment segment;
    long i;

    if (inLine.getDirection().length() < VSDK::EPSILON) {
        return;
    }

    segment.setLineParameter(0);
    segments.add(segment);
    addContourCrossings(inLine, inLine.getStart(), inLine.getEnd(),
        inCameraRef->getPosition(), inCameraRef, contourCache, segments);
    addSolidPiercings(solids, inLine, segments);
    segment = AppelEdgeSegment();
    segment.setLineParameter(1);
    segments.add(segment);
    sortAndMergeSegments(segments);

    for (i = 0; i < segments.size()-1; i++) {
        double val1 = segments.get(i).getLineParameter();
        double val2 = segments.get(i+1).getLineParameter();
        Vector3Dd pos1 = inLine.getStart().add(inLine.getDirection().multiply(val1));
        Vector3Dd pos2 = inLine.getStart().add(inLine.getDirection().multiply(val2));
        Vector3Dd posx = inLine.getStart().add(inLine.getDirection().multiply((val1+val2)/2));

        if (computeMidpointQuantitativeInvisibility(solids, inCameraRef,
                posx) == 0) {
            addProjectedLine(outVisibleLineSetRef, pos1, pos2, inCameraRef);
        }
        else {
            addProjectedLine(outHiddenLineSetRef, pos1, pos2, inCameraRef);
        }
    }
}

/// BORROW: `inCameraRef`, `outVisibleContourLineSetRef`, `outVisibleNonContourLineSetRef`,
/// `outHiddenLineSetRef`: valid during the call; never deleted here.
static void processLineToBeDrawn(
    ArrayList<HiddenLineQuerySolid>& solids,
    AppelEdgeCache& inEdge,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    ArrayList<AppelEdgeCache*>& contourCache)
{
    //- 1. Compute the sweep plane triangle ---------------------------
    // Defines plane "SP1" on figure [APPE1967].5.
    Vector3Dd sp1a = inEdge.getStart();
    Vector3Dd sp1b = inEdge.getEnd();
    Vector3Dd sp1c = inCameraRef->getPosition();

    //- 2. Break current edge into segments ---------------------------
    ArrayList<AppelEdgeSegment> segments;
    long i;

    segments.add(AppelEdgeSegment());
    addContourCrossings(inEdge, sp1a, sp1b, sp1c, inCameraRef, contourCache,
        segments);
    AppelEdgeSegment endSegment;
    endSegment.setLineParameter(1.0);
    segments.add(endSegment);

    //- 3. Sort segment set -------------------------------------------
    sortAndMergeSegments(segments);

    for (i = 0; i + 1 < segments.size(); ++i) {
        double t1 = segments.get(i).getLineParameter();
        double t2 = segments.get(i + 1).getLineParameter();
        Vector3Dd pos1 = inEdge.getStart().add(inEdge.getDirection().multiply(t1));
        Vector3Dd pos2 = inEdge.getStart().add(inEdge.getDirection().multiply(t2));
        Vector3Dd midpoint = inEdge.getStart().add(
            inEdge.getDirection().multiply((t1 + t2) * 0.5));

        int midpointQi =
            computeMidpointQuantitativeInvisibility(solids, inCameraRef, midpoint);

        if (midpointQi == 0) {
            if (inEdge.getEdgeType() == AppelEdgeCache::CONTOUR_LINE) {
                addProjectedLine(outVisibleContourLineSetRef, pos1, pos2, inCameraRef);
            }
            else {
                addProjectedLine(outVisibleNonContourLineSetRef, pos1, pos2, inCameraRef);
            }
        }
        else {
            addProjectedLine(outHiddenLineSetRef, pos1, pos2, inCameraRef);
        }
    }
}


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

void HiddenLineRenderer::executeAppelAlgorithm(
    ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef)
{
    runAppelAlgorithm(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef, 0, 0, 0);
}

void HiddenLineRenderer::executeAppelAlgorithm(
    ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
    ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
    ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets)
{
    runAppelAlgorithm(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef, &inFreeLineSets,
        &outVisibleFreeLineSets, &outHiddenFreeLineSets);
}

/// BORROW: `inCameraRef`: valid during the call; never deleted here.
static void processFreeLineSets(
    ArrayList<HiddenLineQuerySolid>& solids,
    const Camera* inCameraRef,
    ArrayList<AppelEdgeCache*>& contourCache,
    ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
    ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
    ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets)
{
    long i;
    int j;

    for (i = 0; i < inFreeLineSets.size(); i++) {
        /// BORROW: element of `inFreeLineSets`; valid in this function; never deleted here.
        Calligraphic3DBuffer* linesRef = inFreeLineSets.get(i);
        for (j = 0; j < linesRef->getNumLines(); j++) {
            Vector3Dd ends[2];
            linesRef->get3DLine(j, ends);
            AppelEdgeCache freeLine;
            freeLine.setStart(ends[0]);
            freeLine.setEnd(ends[1]);
            freeLine.setDirection(freeLine.getEnd().subtract(freeLine.getStart()));
            freeLine.setEdgeType(AppelEdgeCache::VISIBLE_LINE);
            // Not an edge of a solid (nor selectable by debugEdgeIndex)
            freeLine.setEdgeIndex(FREE_LINE_EDGE_INDEX);
            processFreeLineToBeDrawn(solids, freeLine, inCameraRef,
                outVisibleFreeLineSets.get(i), outHiddenFreeLineSets.get(i),
                contourCache);
        }
    }
}

/**
C++ port note: the free line lists are null when there are no free lines.
*/
void HiddenLineRenderer::runAppelAlgorithm(
    ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    ArrayList<Calligraphic3DBuffer*>* inFreeLineSetsRef,
    ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSetsRef,
    ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSetsRef)
{
    if (inCameraRef == 0 || outVisibleContourLineSetRef == 0 ||
        outVisibleNonContourLineSetRef == 0 || outHiddenLineSetRef == 0) {
        return;
    }

    ArrayList<HiddenLineQuerySolid> querySolids;
    /// OWN: solids exported by the volumes that are not B-reps; elements deleted at the end of this
    /// function.
    ArrayList<PolyhedralBoundedSolid*> ownedSolids;
    ArrayList<AppelEdgeCache> cache;
    ArrayList<AppelEdgeCache*> contourCache;

    long int i;
    for (i = 0; i < inSimpleBodyArray.size(); ++i) {
        /// BORROW: element of `inSimpleBodyArray`; valid in this function; never deleted here.
        SimpleBody* bodyRef = inSimpleBodyArray.get(i);
        if (bodyRef == 0 || bodyRef->getGeometry() == 0) {
            continue;
        }
        /// BORROW: result of `SceneSolid::getGeometry`; valid in this function; never deleted here.
        Volume* volumeRef = (bodyRef->getGeometry() != NULL && bodyRef->getGeometry()->instanceOf(Volume::CLASS) ? (Volume*)bodyRef->getGeometry() : NULL);
        if (volumeRef == 0) {
            continue;
        }

        /// BORROW: geometry of the body or element of `ownedSolids`; never deleted by this name.
        PolyhedralBoundedSolid* solidRef;
        if (volumeRef->instanceOf(PolyhedralBoundedSolid::CLASS)) {
            solidRef = (PolyhedralBoundedSolid*)volumeRef;
        }
        else {
            solidRef = volumeRef->exportToPolyhedralBoundedSolid();
            if (solidRef == 0) {
                continue;
            }
            ownedSolids.add(solidRef);
        }

        buildCache(
            querySolids,
            bodyRef,
            solidRef,
            cache,
            contourCache,
            inCameraRef);
    }

    for (i = 0; i < cache.size(); ++i) {
        if (cache.get(i).getEdgeType() == AppelEdgeCache::CONTOUR_LINE) {
            contourCache.add(&cache.get(i));
        }
    }

    for (i = 0; i < querySolids.size(); ++i) {
        if (querySolids.get(i).getSolid() != 0) {
            querySolids.get(i).getSolid()->beginVisibilityQueries();
        }
    }

    for (i = 0; i < cache.size(); ++i) {
        AppelEdgeCache& edge = cache.get(i);
        switch (edge.getEdgeType()) {
          case AppelEdgeCache::HIDDEN_LINE:
          case AppelEdgeCache::CONTOUR_LINE:
          case AppelEdgeCache::VISIBLE_LINE:
            processLineToBeDrawn(querySolids, edge, inCameraRef,
                outVisibleContourLineSetRef, outVisibleNonContourLineSetRef,
                outHiddenLineSetRef, contourCache);
            break;
          default:
            break;
        }
    }
    if (inFreeLineSetsRef != 0) {
        processFreeLineSets(querySolids, inCameraRef, contourCache,
            *inFreeLineSetsRef, *outVisibleFreeLineSetsRef, *outHiddenFreeLineSetsRef);
    }

    for (i = 0; i < querySolids.size(); ++i) {
        if (querySolids.get(i).getSolid() != 0) {
            querySolids.get(i).getSolid()->endVisibilityQueries();
        }
    }
    for (i = 0; i < ownedSolids.size(); ++i) {
        delete ownedSolids.get(i);
    }
}
