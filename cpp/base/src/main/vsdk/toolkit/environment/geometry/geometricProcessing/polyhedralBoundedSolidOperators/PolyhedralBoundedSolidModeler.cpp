#include "vsdk/toolkit/mathCore/statistics/PolyhedralBoundedSolidStatistics.h"
#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperandAligner.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/common/VSDK.h"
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
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

namespace {

// Weld tolerance for glyph/poly-line simplification, expressed as a
// fraction of the contour bounding-box diagonal.
const double GLYPH_WELD_RELATIVE_FACTOR = 1.0e-2;

class BoundaryRepresentationFromCurveBuildState {
private:
    /// OWN: deleted in the destructor when `createBrepFromParametricCurve` throws; null once it is
    /// returned to the caller.
    PolyhedralBoundedSolid* solid;
    bool firstLoop;
    bool beginningOfLoop;
    int nextVertexId;
    int lastLoopStartVertexId;
    int nextFaceId;
    Vector3Dd firstPointInLoop;
    Vector3Dd lastAcceptedPoint;
    bool hasLastAcceptedPoint;
    double weldEpsilon;
    int verticesInCurrentLoop;

public:
    BoundaryRepresentationFromCurveBuildState()
        : solid(new PolyhedralBoundedSolid()), firstLoop(true),
          beginningOfLoop(true), nextVertexId(1), lastLoopStartVertexId(1),
          nextFaceId(1), hasLastAcceptedPoint(false),
          weldEpsilon(PolyhedralBoundedSolidNumericPolicy::BREP_BIG_EPSILON),
          verticesInCurrentLoop(0)
    {
    }
    BoundaryRepresentationFromCurveBuildState(
        const BoundaryRepresentationFromCurveBuildState&) = delete;
    BoundaryRepresentationFromCurveBuildState& operator=(
        const BoundaryRepresentationFromCurveBuildState&) = delete;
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
        solid = nullptr;
        return released;
    }
    bool isFirstLoop() const { return firstLoop; }
    void setFirstLoop(bool value) { firstLoop = value; }
    bool isBeginningOfLoop() const { return beginningOfLoop; }
    void setBeginningOfLoop(bool value) { beginningOfLoop = value; }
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
    void setHasLastAcceptedPoint(bool value) { hasLastAcceptedPoint = value; }
    double getWeldEpsilon() const { return weldEpsilon; }
    void setWeldEpsilon(double value) { weldEpsilon = value; }
    int getVerticesInCurrentLoop() const { return verticesInCurrentLoop; }
    void setVerticesInCurrentLoop(int value) { verticesInCurrentLoop = value; }
};

double distance(const Vector3Dd& a, const Vector3Dd& b)
{
    return a.subtract(b).length();
}

/// BORROW: `solidRef`, `outFirstRef`, `outLastRef`: valid during the call; never deleted here.
void findWireSweepEnds(PolyhedralBoundedSolid* solidRef,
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

bool isOnXAxis(const Vector3Dd& p, double tolerance)
{
    return std::fabs(p.y()) <= tolerance && std::fabs(p.z()) <= tolerance;
}

/// BORROW: `faceRef`: valid during the call; never deleted here.
void collapseFaceToAxisVertex(_PolyhedralBoundedSolidFace* faceRef, double x)
{
    if ( faceRef == nullptr ) {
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
        if ( heRef == nullptr ) {
            continue;
        }
        do {
            heRef->getStartingVertex()->setPosition(Vector3Dd(x, 0.0, 0.0));
            heRef = heRef->next();
        } while ( heRef != nullptr && heRef != startRef );
    }
}

/// BORROW: `curveRef`: valid during the call; never deleted here.
bool isBreakMarker(ParametricCurve* curveRef, int segmentIndex)
{
    return curveRef->getPointType(segmentIndex) == ParametricCurve::BREAK;
}

/// BORROW: `curveRef`: valid during the call; never deleted here.
java::ArrayList<Vector3Dd> sampleCurveSegment(ParametricCurve* curveRef,
                                              int segmentIndex)
{
    // Approximate one parametric segment as a polyLine.
    return curveRef->calculatePoints(segmentIndex, false);
}

void startLoopWithSeedPoint(BoundaryRepresentationFromCurveBuildState& state,
                            const Vector3Dd& point)
{
    state.setBeginningOfLoop(false);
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
    state.setHasLastAcceptedPoint(true);
    state.setVerticesInCurrentLoop(1);
}

bool shouldAcceptPolyLinePoint(
    const BoundaryRepresentationFromCurveBuildState& state,
    const Vector3Dd& point)
{
    return distance(point, state.getLastAcceptedPoint()) > state.getWeldEpsilon() &&
        distance(point, state.getFirstPointInLoop()) > state.getWeldEpsilon();
}

void appendPointToCurrentLoop(BoundaryRepresentationFromCurveBuildState& state,
                              const Vector3Dd& point)
{
    PolyhedralBoundedSolidEulerOperators::smev(state.getSolid(), 1,
        state.getNextVertexId()-1, state.getNextVertexId(), point);
    state.setNextVertexId(state.getNextVertexId() + 1);
    state.setLastAcceptedPoint(point);
    state.setHasLastAcceptedPoint(true);
    state.setVerticesInCurrentLoop(state.getVerticesInCurrentLoop() + 1);
}

void processSampledSegment(BoundaryRepresentationFromCurveBuildState& state,
                           const java::ArrayList<Vector3Dd>& polyline)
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

void closeLoopWithMef(BoundaryRepresentationFromCurveBuildState& state)
{
    if ( state.getVerticesInCurrentLoop() < 3 ) {
        Logger::reportMessage(java::String(), Logger::WARNING,
            "closeLoopWithMef",
            java::String("Degenerate glyph loop with ") +
            java::String::valueOf(state.getVerticesInCurrentLoop()) +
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
    state.setFirstLoop(false);
    state.setBeginningOfLoop(true);
    state.setHasLastAcceptedPoint(false);
    state.setVerticesInCurrentLoop(0);
}

}

void PolyhedralBoundedSolidModeler::applyTransformation(
    PolyhedralBoundedSolid* solidRef, const Matrix4x4d& transformation)
{
    if ( solidRef == nullptr ) {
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
    if ( solidRef == nullptr || solidRef->getPolygonsList().size() < 1 ||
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
    bool firstEndpointOnAxis = isOnXAxis(firstEndpointPosition,
        axisTolerance);
    bool lastEndpointOnAxis = isOnXAxis(lastEndpointPosition,
        axisTolerance);

    /// BORROW: `firstRef`, result of `_PolyhedralBoundedSolidHalfEdge::previous`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* cfirstRef;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* scanRef = nullptr;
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

    PolyhedralBoundedSolidValidationEngine::validateIntermediate(solidRef, false);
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

    if ( minMax == nullptr ) {
        Logger::reportMessage(java::String(), Logger::WARNING,
            "createBrepFromParametricCurve",
            "Glyph bbox unavailable, falling back to BREP_BIG_EPSILON weld.");
    }
    else {
        dx = minMax[3] - minMax[0];
        dy = minMax[4] - minMax[1];
        dz = minMax[5] - minMax[2];
        bboxDiagonal = std::sqrt(dx * dx + dy * dy + dz * dz);
        if ( std::isfinite(bboxDiagonal) && bboxDiagonal > 0.0 ) {
            state.setWeldEpsilon(std::fmax(
                PolyhedralBoundedSolidNumericPolicy::BREP_BIG_EPSILON,
                GLYPH_WELD_RELATIVE_FACTOR * bboxDiagonal));
        }
        else {
            Logger::reportMessage(java::String(), Logger::WARNING,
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
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        state.getSolid(), false);
    /// OWN: returned to the caller.
    PolyhedralBoundedSolid* result = state.releaseSolid();
    return result;
}

/**
Serializes the public set operations and splits: the kernel keeps per-call
state in static fields (Fable5.2Analysis.md Stage F step 3).
*/
java::ReentrantLock PolyhedralBoundedSolidModeler::kernelLock;

void PolyhedralBoundedSolidModeler::split(
    PolyhedralBoundedSolid* inSolidRef,
    const InfinitePlane& inSplittingPlane,
    java::ArrayList<PolyhedralBoundedSolid*>& outSolidsAbove,
    java::ArrayList<PolyhedralBoundedSolid*>& outSolidsBelow)
{
    ReentrantLockGuard guard(kernelLock);
    try {
        _PolyhedralBoundedSolidSplitter::split(inSolidRef,
            inSplittingPlane, outSolidsAbove, outSolidsBelow);
    }
    catch ( const VSDKFatalException& e ) {
        throw SolidOperationFailedException(
            java::String("Split failed: ") + e.getMessage(), e);
    }
}

/**
Regularized set operation ([MANT1988] Ch. 15) with configurable strict
result validation. The operands are not modified: the operation runs on
structural copies of them ([MANT1988] Sec. 15.8, `scopy`).
*/
PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::setOp(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    ReentrantLockGuard guard(kernelLock);
    /// OWN: new solid; returned to the caller, or deleted here when it is empty and can not be.
    PolyhedralBoundedSolid* result;

    PolyhedralBoundedSolidStatistics::recordSetOpCall(op);
    /// OWN: working copy of an operand; deleted here.
    PolyhedralBoundedSolid* copyA =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidARef);
    /// OWN: working copy of an operand; deleted here.
    PolyhedralBoundedSolid* copyB =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidBRef);
    try {
        result = runSetOp(copyA, copyB, op, withDebug, maximizeResultFaces,
            doStrictValidation);
    }
    catch ( ... ) {
        // C++ ownership: the copies are released (Java: garbage collector)
        delete copyA;
        delete copyB;
        throw;
    }
    // C++ ownership: setOp left the result as the only owner of its nodes
    delete copyA;
    delete copyB;
    if ( isEmptyResult(result) &&
         resultCannotBeEmpty(inSolidARef, inSolidBRef, op) ) {
        delete result;
        /// BORROW: result of `PolyhedralBoundedSolidModeler::getLastSetOpResultPath`; valid in this
        /// function; never deleted here.
        const java::String* pathRef = getLastSetOpResultPath();
        throw SolidOperationFailedException(
            java::String("Boolean operation lost the solid: op=") +
            operationName(op) + " returned an empty solid but " +
            "the operands prove the result is not empty (path=" +
            (pathRef != nullptr ? *pathRef : java::String("null")) + ")");
    }
    return result;
}

/**
Destructive form of `setOp`: no copies are made and the operands are
consumed ([MANT1988] Sec. 15.8: "the parts of A and B not required in the
final result will remain in the original solids"). After the call the
operands hold fragments and must not be used. The empty-result witness
check is not done, since it needs intact operands.
*/
PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::setOpDestructive(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    ReentrantLockGuard guard(kernelLock);
    PolyhedralBoundedSolidStatistics::recordSetOpCall(op);
    return runSetOp(inSolidARef, inSolidBRef, op, withDebug,
        maximizeResultFaces, doStrictValidation);
}

/**
True for the empty solid a set operation or a split returns when the
regularized result is empty: no faces at all.
*/
bool PolyhedralBoundedSolidModeler::isEmptyResult(PolyhedralBoundedSolid* resultRef)
{
    return resultRef != nullptr && resultRef->getPolygonsList().size() == 0;
}

PolyhedralBoundedSolid* PolyhedralBoundedSolidModeler::runSetOp(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    try {
        return _PolyhedralBoundedSolidSetOperator::setOp(inSolidARef,
            inSolidBRef, op, withDebug, maximizeResultFaces,
            doStrictValidation);
    }
    catch ( const VSDKFatalException& e ) {
        /// BORROW: result of `PolyhedralBoundedSolidModeler::getLastSetOpResultPath`; valid in this
        /// function; never deleted here.
        const java::String* pathRef = getLastSetOpResultPath();
        throw SolidOperationFailedException(
            java::String("Boolean operation failed: op=") + operationName(op) +
            " (path=" + (pathRef != nullptr ? *pathRef : java::String("null")) +
            "): " + e.getMessage(), e);
    }
}

/**
Witnesses that the regularized result of `op` on the intact operands is
not empty. Only sufficient conditions are used, so false means "could be
empty", never "is empty".
*/
bool PolyhedralBoundedSolidModeler::resultCannotBeEmpty(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op)
{
    bool emptyA = inSolidARef == nullptr || isEmptyResult(inSolidARef);
    bool emptyB = inSolidBRef == nullptr || isEmptyResult(inSolidBRef);
    /// OWN: working copy of an operand; deleted here.
    PolyhedralBoundedSolid* copyA = nullptr;
    /// OWN: working copy of an operand; deleted here.
    PolyhedralBoundedSolid* copyB = nullptr;
    bool answer = false;

    if ( op == UNION ) {
        return !emptyA || !emptyB;
    }
    if ( emptyA || (emptyB && op == INTERSECTION) ) {
        return false;
    }
    if ( !emptyB ) {
        // The operation aligned B with A inside the tolerance band
        // before deciding anything; the witnesses are looked for in
        // the same operands, on copies. Judged on the operands as
        // given, a solid that sticks out of the other by one tolerance
        // "proved" that an empty difference was wrong.
        copyA = PolyhedralBoundedSolidStructuralCopy::copy(inSolidARef);
        copyB = PolyhedralBoundedSolidStructuralCopy::copy(inSolidBRef);
        inSolidARef = copyA;
        inSolidBRef = copyB;
        delete _PolyhedralBoundedSolidSetOperandAligner::align(inSolidARef,
            inSolidBRef);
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
    // C++ ownership: the copies are released
    delete copyA;
    delete copyB;
    return answer;
}

java::String PolyhedralBoundedSolidModeler::operationName(int op)
{
    switch ( op ) {
      case UNION: return "UNION";
      case INTERSECTION: return "INTERSECTION";
      case SUBTRACT: return "SUBTRACT";
      default: return java::String("op#") + java::String::valueOf(op);
    }
}

/**
Reports which path produced the last `setOp` result on the calling thread.
@return null before the first call or when the last call failed before
producing a result
*/
const java::String* PolyhedralBoundedSolidModeler::getLastSetOpResultPath()
{
    return _PolyhedralBoundedSolidSetOperator::getLastResultPath();
}
