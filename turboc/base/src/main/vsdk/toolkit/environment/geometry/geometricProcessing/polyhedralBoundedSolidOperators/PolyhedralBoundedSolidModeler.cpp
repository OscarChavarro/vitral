#include <stddef.h>
#include "vsdk/toolkit/mathCore/statistics/PolyhedralBoundedSolidStatistics.h"
#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperandAligner.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"


// Weld tolerance for glyph/poly-line simplification, expressed as a
// fraction of the contour bounding-box diagonal.
static const double GLYPH_WELD_RELATIVE_FACTOR = 1.0e-2;

class BoundaryRepresentationFromCurveBuildState {
private:
    /// OWN: deleted in the destructor when `createBrepFromParametricCurve` throws; null once it is
    /// returned to the caller.
    PolyhedralBoundedSolid* solid;
    BOOLEAN firstLoop;
    BOOLEAN beginningOfLoop;
    int nextVertexId;
    int lastLoopStartVertexId;
    int nextFaceId;
    Vector3Dd firstPointInLoop;
    Vector3Dd lastAcceptedPoint;
    BOOLEAN hasLastAcceptedPoint;
    double weldEpsilon;
    int verticesInCurrentLoop;

public:
    BoundaryRepresentationFromCurveBuildState()
        : solid(new PolyhedralBoundedSolid()), firstLoop(TRUE),
          beginningOfLoop(TRUE), nextVertexId(1), lastLoopStartVertexId(1),
          nextFaceId(1), hasLastAcceptedPoint(FALSE),
          weldEpsilon(PolyhedralBoundedSolidNumericPolicy::BREP_BIG_EPSILON),
          verticesInCurrentLoop(0)
    {
    }
    ~BoundaryRepresentationFromCurveBuildState()
    {
        delete solid;
    }

    /// BORROW (return): the attribute `solid`; deleted by this state.
    PolyhedralBoundedSolid* getSolid() const { return solid; }
    /// OWN (return): the solid passes to the caller, that deletes it; this state keeps none.
    PolyhedralBoundedSolid* releaseSolid()
    {
        /// OWN: returned to the caller.
        PolyhedralBoundedSolid* released = solid;
        solid = NULL;
        return released;
    }
    BOOLEAN isFirstLoop() const { return firstLoop; }
    void setFirstLoop(BOOLEAN value) { firstLoop = value; }
    BOOLEAN isBeginningOfLoop() const { return beginningOfLoop; }
    void setBeginningOfLoop(BOOLEAN value) { beginningOfLoop = value; }
    int getNextVertexId() const { return nextVertexId; }
    void setNextVertexId(int value) { nextVertexId = value; }
    int getLastLoopStartVertexId() const { return lastLoopStartVertexId; }
    void setLastLoopStartVertexId(int value) { lastLoopStartVertexId = value; }
    int getNextFaceId() const { return nextFaceId; }
    void setNextFaceId(int value) { nextFaceId = value; }
    const Vector3Dd& getFirstPointInLoop() const { return firstPointInLoop; }
    void setFirstPointInLoop(const Vector3Dd& value) { firstPointInLoop = value; }
    const Vector3Dd& getLastAcceptedPoint() const { return lastAcceptedPoint; }
    void setLastAcceptedPoint(const Vector3Dd& value) { lastAcceptedPoint = value; }
    void setHasLastAcceptedPoint(BOOLEAN value) { hasLastAcceptedPoint = value; }
    double getWeldEpsilon() const { return weldEpsilon; }
    void setWeldEpsilon(double value) { weldEpsilon = value; }
    int getVerticesInCurrentLoop() const { return verticesInCurrentLoop; }
    void setVerticesInCurrentLoop(int value) { verticesInCurrentLoop = value; }
private:
    // Not copyable: declared and not defined
    BoundaryRepresentationFromCurveBuildState(const BoundaryRepresentationFromCurveBuildState&);
    BoundaryRepresentationFromCurveBuildState& operator=(const BoundaryRepresentationFromCurveBuildState&);
};

static double distance(const Vector3Dd& a, const Vector3Dd& b)
{
    return a.subtract(b).length();
}

/// BORROW: `solidRef`, `outFirstRef`, `outLastRef`: valid during the call; never deleted here.
static void findWireSweepEnds(PolyhedralBoundedSolid* solidRef,
                       _PolyhedralBoundedSolidHalfEdge** outFirstRef,
                       _PolyhedralBoundedSolidHalfEdge** outLastRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* lastRef;

    firstRef = solidRef->getPolygonsList().get(0)->getBoundariesList().get(0)
        ->getBoundaryStartHalfEdge();
    while ( firstRef->getParentEdge() != firstRef->next()->getParentEdge() ) {
        firstRef = firstRef->next();
    }
    lastRef = firstRef->next();
    while ( lastRef->getParentEdge() != lastRef->next()->getParentEdge() ) {
        lastRef = lastRef->next();
    }
    *outFirstRef = firstRef;
    *outLastRef = lastRef;
}

static BOOLEAN isOnXAxis(const Vector3Dd& p, double tolerance)
{
    return fabs(p.y()) <= tolerance && fabs(p.z()) <= tolerance;
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
static void collapseFaceToAxisVertex(_PolyhedralBoundedSolidFace* faceRef, double x)
{
    if ( faceRef == NULL ) {
        return;
    }

    int i;
    for ( i = 0; i < faceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef = loopRef->getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
        if ( heRef == NULL ) {
            continue;
        }
        do {
            heRef->getStartingVertex()->setPosition(Vector3Dd(x, 0.0, 0.0));
            heRef = heRef->next();
        } while ( heRef != NULL && heRef != startRef );
    }
}

/// BORROW: `curveRef`: valid during the call; never deleted here.
static BOOLEAN isBreakMarker(ParametricCurve* curveRef, int segmentIndex)
{
    return curveRef->getPointType(segmentIndex) == ParametricCurve::BREAK;
}

/// BORROW: `curveRef`: valid during the call; never deleted here.
static ArrayList<Vector3Dd> sampleCurveSegment(ParametricCurve* curveRef,
                                              int segmentIndex)
{
    // Approximate one parametric segment as a polyLine.
    return curveRef->calculatePoints(segmentIndex, FALSE);
}

static void startLoopWithSeedPoint(BoundaryRepresentationFromCurveBuildState& state,
                            const Vector3Dd& point)
{
    state.setBeginningOfLoop(FALSE);
    if ( state.isFirstLoop() ) {
        // [MANT1988] 12.2: first contour starts with MVFS.
        PolyhedralBoundedSolidEulerOperators::mvfs(state.getSolid(), point,
            state.getNextVertexId(), state.getNextFaceId());
        state.setNextVertexId(state.getNextVertexId() + 1);
        state.setNextFaceId(state.getNextFaceId() + 1);
    }
    else {
        // Additional contours are connected and converted into rings.
        PolyhedralBoundedSolidEulerOperators::smev(state.getSolid(), 1,
            state.getNextVertexId()-1, state.getNextVertexId(), point);
        state.setNextVertexId(state.getNextVertexId() + 1);
        PolyhedralBoundedSolidEulerOperators::kemr(state.getSolid(), 1, 1,
            state.getNextVertexId()-2, state.getNextVertexId()-1,
            state.getNextVertexId()-1, state.getNextVertexId()-2);
        state.setLastLoopStartVertexId(state.getNextVertexId()-1);
    }

    state.setFirstPointInLoop(point);
    state.setLastAcceptedPoint(point);
    state.setHasLastAcceptedPoint(TRUE);
    state.setVerticesInCurrentLoop(1);
}

static BOOLEAN shouldAcceptPolyLinePoint(
    const BoundaryRepresentationFromCurveBuildState& state,
    const Vector3Dd& point)
{
    return distance(point, state.getLastAcceptedPoint()) > state.getWeldEpsilon() &&
        distance(point, state.getFirstPointInLoop()) > state.getWeldEpsilon();
}

static void appendPointToCurrentLoop(BoundaryRepresentationFromCurveBuildState& state,
                              const Vector3Dd& point)
{
    PolyhedralBoundedSolidEulerOperators::smev(state.getSolid(), 1,
        state.getNextVertexId()-1, state.getNextVertexId(), point);
    state.setNextVertexId(state.getNextVertexId() + 1);
    state.setLastAcceptedPoint(point);
    state.setHasLastAcceptedPoint(TRUE);
    state.setVerticesInCurrentLoop(state.getVerticesInCurrentLoop() + 1);
}

static void processSampledSegment(BoundaryRepresentationFromCurveBuildState& state,
                           const ArrayList<Vector3Dd>& polyline)
{
    int j;
    for ( j = 0; j < polyline.size(); j++ ) {
        Vector3Dd point = polyline.get(j);
        if ( state.isBeginningOfLoop() ) {
            startLoopWithSeedPoint(state, point);
        }
        else if ( shouldAcceptPolyLinePoint(state, point) ) {
            appendPointToCurrentLoop(state, point);
        }
    }
}

static void closeLoopWithMef(BoundaryRepresentationFromCurveBuildState& state)
{
    if ( state.getVerticesInCurrentLoop() < 3 ) {
        Logger::reportMessage(String(), Logger::WARNING,
            "closeLoopWithMef",
            String("Degenerate glyph loop with ") +
            String::valueOf(state.getVerticesInCurrentLoop()) +
            " distinct vertices after welding; result may be invalid.");
    }

    // [MANT1988] 12.2: close current wire by creating the face boundary.
    PolyhedralBoundedSolidEulerOperators::mef(state.getSolid(), 1, 1,
        state.getLastLoopStartVertexId(), state.getLastLoopStartVertexId()+1,
        state.getNextVertexId()-1, state.getNextVertexId()-2, state.getNextFaceId());
    state.setNextFaceId(state.getNextFaceId() + 1);

    if ( !state.isFirstLoop() ) {
        // For inner contours, merge ring into the first face.
        PolyhedralBoundedSolidEulerOperators::kfmrh(state.getSolid(), 2,
            state.getNextFaceId()-1);
    }
    state.setFirstLoop(FALSE);
    state.setBeginningOfLoop(TRUE);
    state.setHasLastAcceptedPoint(FALSE);
    state.setVerticesInCurrentLoop(0);
}


void PolyhedralBoundedSolidModeler::applyTransformation(
    PolyhedralBoundedSolid* solidRef, const Matrix4x4d& transformation)
{
    if ( solidRef == NULL ) {
        Logger::reportMessage("PolyhedralBoundedSolidModeler",
            Logger::WARNING, "applyTransformation",
            "Null solid given, transformation ignored.");
        return;
    }
    int i;
    for ( i = 0; i < solidRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vertexRef =
            solidRef->getVerticesList().get(i);
        vertexRef->setPosition(transformation.multiply(vertexRef->getPosition()));
    }
}

void PolyhedralBoundedSolidModeler::rotationalSweepExtrudeWireAroundXAxis(
    PolyhedralBoundedSolid* solidRef, int numberOfFaces)
{
    if ( solidRef == NULL || solidRef->getPolygonsList().size() < 1 ||
         numberOfFaces < 3 ) {
        return;
    }

    /// ARENA: half-edge of the `halfEdgesList` of its loop; deleted with the solid.
    _PolyhedralBoundedSolidHalfEdge* firstRef;
    /// BORROW: `scanRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* lastRef;
    findWireSweepEnds(solidRef, &firstRef, &lastRef);
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* headfRef = solidRef->getPolygonsList().get(0);

    double axisTolerance = VSDK::EPSILON * 100.0;
    Vector3Dd firstEndpointPosition(firstRef->next()->getStartingVertex()->getPosition());
    Vector3Dd lastEndpointPosition(lastRef->next()->getStartingVertex()->getPosition());
    BOOLEAN firstEndpointOnAxis = isOnXAxis(firstEndpointPosition,
        axisTolerance);
    BOOLEAN lastEndpointOnAxis = isOnXAxis(lastEndpointPosition,
        axisTolerance);

    /// BORROW: `firstRef`, result of `_PolyhedralBoundedSolidHalfEdge::previous`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* cfirstRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* scanRef = NULL;
    /// ARENA: face of the solid's `polygonsList`; deleted with the solid.
    _PolyhedralBoundedSolidFace* tailfRef;
    Vector3Dd v;
    Matrix4x4d rotation;

    cfirstRef = firstRef;
    rotation = rotation.axisRotation((2*M_PI) / numberOfFaces, 1, 0, 0);

    int i;
    for ( i = 0; i < numberOfFaces-1; i++ ) {
        v = rotation.multiply(cfirstRef->next()->getStartingVertex()->getPosition());
        PolyhedralBoundedSolidEulerOperators::lmev(solidRef, cfirstRef->next(),
            cfirstRef->next(), solidRef->getMaxVertexId()+1, v);
        scanRef = cfirstRef->next();

        while ( scanRef != lastRef->next() ) {
            v = rotation.multiply(scanRef->previous()->getStartingVertex()->getPosition());
            PolyhedralBoundedSolidEulerOperators::lmev(solidRef,
                scanRef->previous(), scanRef->previous(),
                solidRef->getMaxVertexId()+1, v);
            PolyhedralBoundedSolidEulerOperators::lmef(solidRef,
                scanRef->previous()->previous(), scanRef->next(),
                solidRef->getMaxFaceId()+1);
            scanRef = (scanRef->next()->next())->mirrorHalfEdge();
        }
        lastRef = scanRef;
        cfirstRef = (cfirstRef->next()->next())->mirrorHalfEdge();
    }

    tailfRef = PolyhedralBoundedSolidEulerOperators::lmef(solidRef, cfirstRef->next(),
        firstRef->mirrorHalfEdge(), solidRef->getMaxFaceId()+1);
    while ( cfirstRef != scanRef ) {
        PolyhedralBoundedSolidEulerOperators::lmef(solidRef, cfirstRef,
            cfirstRef->next()->next()->next(), solidRef->getMaxFaceId()+1);
        cfirstRef = (cfirstRef->previous())->mirrorHalfEdge()->previous();
    }

    // [MANT1988] 12.2: if a profile endpoint lies on the rotation axis,
    // cap vertices collapse to a single pole instead of leaving a
    // degenerate ring of coincident points. The face of the wire becomes
    // the cap of its last endpoint, and the face that closes the sweep
    // the one of the first.
    if ( firstEndpointOnAxis ) {
        collapseFaceToAxisVertex(tailfRef, firstEndpointPosition.x());
    }
    if ( lastEndpointOnAxis ) {
        collapseFaceToAxisVertex(headfRef, lastEndpointPosition.x());
    }
    if ( firstEndpointOnAxis || lastEndpointOnAxis ) {
        PolyhedralBoundedSolidTopologyEditing::maximizeFaces(solidRef);
    }

    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solidRef, FALSE);
}

PolyhedralBoundedSolid*
PolyhedralBoundedSolidModeler::createBrepFromParametricCurve(
    ParametricCurve* curveRef)
{
    int i;
    BoundaryRepresentationFromCurveBuildState state;
    /// OWN: deleted in this function.
    double* minMax = curveRef->getMinMax();
    double dx;
    double dy;
    double dz;
    double bboxDiagonal;

    if ( minMax == NULL ) {
        Logger::reportMessage(String(), Logger::WARNING,
            "createBrepFromParametricCurve",
            "Glyph bbox unavailable, falling back to BREP_BIG_EPSILON weld.");
    }
    else {
        dx = minMax[3] - minMax[0];
        dy = minMax[4] - minMax[1];
        dz = minMax[5] - minMax[2];
        bboxDiagonal = sqrt(dx * dx + dy * dy + dz * dz);
        if ( Cpp98Support::isFinite(bboxDiagonal) && bboxDiagonal > 0.0 ) {
            state.setWeldEpsilon(Cpp98Support::fmax(
                PolyhedralBoundedSolidNumericPolicy::BREP_BIG_EPSILON,
                GLYPH_WELD_RELATIVE_FACTOR * bboxDiagonal));
        }
        else {
            Logger::reportMessage(String(), Logger::WARNING,
                "createBrepFromParametricCurve",
                "Glyph bbox degenerate, falling back to BREP_BIG_EPSILON weld.");
        }
        delete[] minMax;
    }

    for ( i = 1; i < curveRef->getPointSize(); i++ ) {
        if ( isBreakMarker(curveRef, i) ) {
            i++;
            closeLoopWithMef(state);
            continue;
        }
        processSampledSegment(state, sampleCurveSegment(curveRef, i));
    }

    closeLoopWithMef(state);
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(state.getSolid(), FALSE);
    /// OWN: returned to the caller.
    PolyhedralBoundedSolid* result = state.releaseSolid();
    return result;
}

/**
Serializes the public set operations and splits: the kernel keeps
per-call state in static fields (Fable5.2Analysis.md Stage F step 3).
C++ port note: Java synchronizes on a lock object; here a recursive lock
held by a guard object.
*/
static ReentrantLock& kernelLock()
{
    static ReentrantLock lock;
    return lock;
}

void PolyhedralBoundedSolidModeler::split(
    PolyhedralBoundedSolid* inSolidRef,
    const InfinitePlane& inSplittingPlane,
    ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
    ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow)
{
    ReentrantLockGuard guard(kernelLock());
#ifndef VSDK_WITHOUT_EXCEPTIONS
    try {
#endif
        _PolyhedralBoundedSolidSplitter::split(inSolidRef,
            inSplittingPlane, outSolidsAbove, outSolidsBelow);
#ifndef VSDK_WITHOUT_EXCEPTIONS
    }
    catch ( const VSDKFatalException& e ) {
        String message = String("Split failed: ") + e.getMessage();
        throw SolidOperationFailedException(message, e);
    }
#endif
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::setOp(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op,
    BOOLEAN withDebug,
    BOOLEAN maximizeResultFaces,
    BOOLEAN doStrictValidation)
{
    ReentrantLockGuard guard(kernelLock());
    /// OWN: new solid; returned to the caller, or deleted here when it is empty and can not be.
    PolyhedralBoundedSolid* result;
    /// OWN: working copy of an operand; deleted here.
    PolyhedralBoundedSolid* copyA;
    /// OWN: working copy of an operand; deleted here.
    PolyhedralBoundedSolid* copyB;

    PolyhedralBoundedSolidStatistics::recordSetOpCall(op);
    copyA = PolyhedralBoundedSolidStructuralCopy::copy(inSolidARef);
    copyB = PolyhedralBoundedSolidStructuralCopy::copy(inSolidBRef);
    // C++ port note: the copies are released here once the result is
    // built, or when the operation throws; the result owns its own nodes
    // (see the set operator).
#ifndef VSDK_WITHOUT_EXCEPTIONS
    try {
#endif
        result = runSetOp(copyA, copyB, op, withDebug, maximizeResultFaces,
            doStrictValidation);
#ifndef VSDK_WITHOUT_EXCEPTIONS
    }
    catch ( ... ) {
        delete copyA;
        delete copyB;
        throw;
    }
#endif
    delete copyA;
    delete copyB;
    if ( isEmptyResult(result) &&
         resultCannotBeEmpty(inSolidARef, inSolidBRef, op) ) {
        String path = "null";
        /// BORROW: result of `PolyhedralBoundedSolidModeler::getLastSetOpResultPath`; valid in this
        /// function; never deleted here.
        const String* lastPathRef = getLastSetOpResultPath();
        if ( lastPathRef != NULL ) {
            path = *lastPathRef;
        }
        String message = "Boolean operation lost the solid: op=" +
            operationName(op) + " returned an empty solid but " +
            "the operands prove the result is not empty (path=" +
            path + ")";
        delete result;
        throw SolidOperationFailedException(message);
    }
    return result;
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::setOpDestructive(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op,
    BOOLEAN withDebug,
    BOOLEAN maximizeResultFaces,
    BOOLEAN doStrictValidation)
{
    ReentrantLockGuard guard(kernelLock());

    PolyhedralBoundedSolidStatistics::recordSetOpCall(op);
    return runSetOp(inSolidARef, inSolidBRef, op, withDebug,
        maximizeResultFaces, doStrictValidation);
}

BOOLEAN PolyhedralBoundedSolidModeler::isEmptyResult(
    PolyhedralBoundedSolid* resultRef)
{
    return resultRef != NULL && resultRef->getPolygonsList().size() == 0;
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::runSetOp(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op,
    BOOLEAN withDebug,
    BOOLEAN maximizeResultFaces,
    BOOLEAN doStrictValidation)
{
#ifndef VSDK_WITHOUT_EXCEPTIONS
    try {
#endif
        return _PolyhedralBoundedSolidSetOperator::setOp(inSolidARef,
            inSolidBRef, op, withDebug, maximizeResultFaces,
            doStrictValidation);
#ifndef VSDK_WITHOUT_EXCEPTIONS
    }
    catch ( const VSDKFatalException& e ) {
        String path = "null";
        /// BORROW: result of `PolyhedralBoundedSolidModeler::getLastSetOpResultPath`; valid in this
        /// function; never deleted here.
        const String* lastPathRef = getLastSetOpResultPath();
        if ( lastPathRef != NULL ) {
            path = *lastPathRef;
        }
        String message = "Boolean operation failed: op=" +
            operationName(op) + " (path=" + path + "): " + e.getMessage();
        throw SolidOperationFailedException(message, e);
    }
#endif
}

/**
Witnesses that the regularized result of `op` on the intact operands
is not empty. Only sufficient conditions are used, so false means
"could be empty", never "is empty".
*/
BOOLEAN PolyhedralBoundedSolidModeler::resultCannotBeEmpty(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op)
{
    BOOLEAN emptyA = inSolidARef == NULL || isEmptyResult(inSolidARef);
    BOOLEAN emptyB = inSolidBRef == NULL || isEmptyResult(inSolidBRef);
    /// OWN: working copy of an operand; deleted here.
    PolyhedralBoundedSolid* copyA = NULL;
    /// OWN: working copy of an operand; deleted here.
    PolyhedralBoundedSolid* copyB = NULL;
    BOOLEAN answer = FALSE;

    if ( op == UNION ) {
        return !emptyA || !emptyB;
    }
    if ( emptyA || (emptyB && op == INTERSECTION) ) {
        return FALSE;
    }
    if ( !emptyB ) {
        // The operation aligned B with A inside the tolerance band
        // before deciding anything; the witnesses are looked for in
        // the same operands, on copies. Judged on the operands as
        // given, a solid that sticks out of the other by one tolerance
        // "proved" that an empty difference was wrong.
        Vector3Dd ignored;
        copyA = PolyhedralBoundedSolidStructuralCopy::copy(inSolidARef);
        copyB = PolyhedralBoundedSolidStructuralCopy::copy(inSolidBRef);
        _PolyhedralBoundedSolidSetOperandAligner::align(copyA, copyB,
            ignored);
        inSolidARef = copyA;
        inSolidBRef = copyB;
    }
    if ( op == INTERSECTION ) {
        answer = _PolyhedralBoundedSolidSetNonIntersectingClassifier
            ::interiorsOverlap(inSolidARef, inSolidBRef);
    }
    else if ( op == SUBTRACT ) {
        answer = emptyB ||
            _PolyhedralBoundedSolidSetNonIntersectingClassifier
                ::hasBoundaryPointOutside(inSolidARef, inSolidBRef);
    }
    delete copyA;
    delete copyB;
    return answer;
}

String PolyhedralBoundedSolidModeler::operationName(int op)
{
    switch ( op ) {
      case UNION: return "UNION";
      case INTERSECTION: return "INTERSECTION";
      case SUBTRACT: return "SUBTRACT";
      default: break;
    }
    return String("op#") + Cpp98Support::toString(op);
}

const String* PolyhedralBoundedSolidModeler::getLastSetOpResultPath()
{
    return _PolyhedralBoundedSolidSetOperator::getLastResultPath();
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
