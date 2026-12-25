//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

#include "java/lang/Exception.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include <cstdio>
#include <exception>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetFinisher.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/InvalidOperandException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/InvalidSolidResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperandAligner.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetOperator SetOperator;

_PolyhedralBoundedSolidIdNamespace SetOperator::currentNamespace;
const char* const SetOperator::REJECTED_NON_MANIFOLD_PATH =
    "rejected-non-manifold-union";
thread_local java::String SetOperator::lastResultPath;
thread_local bool SetOperator::hasLastResultPath = false;
thread_local java::ArrayList<java::String> SetOperator::lastConnectInvariantViolations;
thread_local bool SetOperator::hasLastConnectInvariantViolations = false;

namespace {

/** Parts of the usual reach with which an operation is tried. */
const double REACH_FACTORS[3] = { 1.0, 0.1, 0.01 };
const int NUMBER_OF_REACH_FACTORS = 3;

java::String str(long long value)
{
    return java::String::valueOf(value);
}

void tracePipelineSummary(const java::String& message)
{
    _SetOperationTrace::tracePipelineSummary(message.c_str());
}

/**
Emulates Java `Arrays.toString(double[])` for the six bounds values.
*/
/// BORROW: `boundsRef`: valid during the call; never deleted here.
java::String boundsText(const double* boundsRef)
{
    java::String text = "[";
    for ( int i = 0; i < 6; i++ ) {
        if ( i > 0 ) {
            text += ", ";
        }
        text += java::Double::toString(boundsRef[i]).c_str();
    }
    return text + "]";
}

}

//= Configuration and helpers =======================================

void SetOperator::updmaxnames(PolyhedralBoundedSolid* solidToUpdateRef,
    PolyhedralBoundedSolid* referenceSolidRef)
{
    _PolyhedralBoundedSolidIdNamespace::updmaxnames(solidToUpdateRef, referenceSolidRef);
}

/**
Initial vertex intersection detector for the set operations algorithm
(big phase 0).
Following program [MANT1988].15.2.
*/
void SetOperator::setOpGenerate(_SetOperationContext& ctx,
    PolyhedralBoundedSolid* inSolidARef, PolyhedralBoundedSolid* inSolidBRef)
{
    _PolyhedralBoundedSolidSetIntersector::GenerationResult generation =
        _PolyhedralBoundedSolidSetIntersector::setOpGenerate(inSolidARef,
            inSolidBRef, ctx.getReachFactor());

    ctx.setSonvv(generation.sonvv());
    ctx.setSonva(generation.sonva());
    ctx.setSonvb(generation.sonvb());
}

void SetOperator::weldCoincidentVerticesOfOperand(
    PolyhedralBoundedSolid* solidRef, const char* nameRef)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solidRef);
    java::String ignored;

    if ( PolyhedralBoundedSolidGeometricValidator
            ::validateNoCoincidentVertices(solidRef, context, &ignored) ) {
        return;
    }
    int welded = PolyhedralBoundedSolidTopologyEditing
        ::weldCoincidentVertices(solidRef, context);
    tracePipelineSummary(java::String("setOp operand ") + nameRef +
        " had coincident vertices; welded " + str(welded) + " pair(s)");
}

void SetOperator::debugSolid(PolyhedralBoundedSolid* solidRef, const char* patternRef)
{
    printf("**** DEBUGGING SOLID INFORMATION WRITEN TO FILES %s ****\n", patternRef);
    java::String fileName = java::String(patternRef) + ".txt";
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fdRef = fopen(fileName.c_str(), "w");
    if ( fdRef == 0 ) {
        return;
    }
    fprintf(fdRef, "%s\n", solidRef->toString().c_str());
    fclose(fdRef);
}

/**
Following program [MANT1988].15.1.
*/
void SetOperator::postProcessResult(PolyhedralBoundedSolid* resRef,
    bool maximizeResultFaces)
{
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(resRef, false);
    PolyhedralBoundedSolidTopologyEditing::compactIds(resRef);
    if ( maximizeResultFaces ) {
        PolyhedralBoundedSolidTopologyEditing::maximizeFaces(resRef);
        _PolyhedralBoundedSolidSetFinisher::triangulateNonPlanarFaces(resRef);
        PolyhedralBoundedSolidTopologyEditing::compactIds(resRef);
    }
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(resRef, false);
}

void SetOperator::setLastResultPath(const char* pathRef)
{
    if ( pathRef == nullptr ) {
        hasLastResultPath = false;
        lastResultPath = java::String();
        return;
    }
    hasLastResultPath = true;
    lastResultPath = pathRef;
}

/**
Name of the path that produced the last setOp result on the calling
thread: "normal-pipeline" for the [MANT1988] Ch. 15 pipeline, or the name
of the case that answered instead. Recorded before the strict
postcondition runs, so it is also available after a strict validation
failure. Fable5.2Analysis.md Stage A step 4.
@return null when no path was recorded
*/
const java::String* SetOperator::getLastResultPath()
{
    return hasLastResultPath ? &lastResultPath : nullptr;
}

/**
Violations of the post-connect invariant found on the last setOp of the
calling thread that reached connect (empty list: none; null: connect was
not reached). See `checkConnectInvariant`.
*/
const java::ArrayList<java::String>* SetOperator::getLastConnectInvariantViolations()
{
    return hasLastConnectInvariantViolations ?
        &lastConnectInvariantViolations : nullptr;
}

/**
Post-connect invariant ([MANT1988] Sec. 14.7 and 15.7; Fable5.2Analysis.md
Stage C step 1), checked when connect left no loose ends:
- every null face recorded for finish (sonfa, sonfb) has exactly two loops,
  the two copies of its section curve;
- no other face carries two loops that coincide vertex by vertex. A section
  ring strictly inside a face must leave that face with the ring as a hole
  and the disk as a separate face; two coincident loops in one face mean
  the hole was moved into the disk (B-01).
*/
java::ArrayList<java::String> SetOperator::checkConnectInvariant(
    PolyhedralBoundedSolid* inSolidARef, PolyhedralBoundedSolid* inSolidBRef,
    _SetOperationContext& ctx)
{
    java::ArrayList<java::String> violations;

    collectNullFaceViolations("A", ctx.getSonfa(), violations);
    collectNullFaceViolations("B", ctx.getSonfb(), violations);
    collectCoincidentLoopViolations("A", inSolidARef, ctx.getSonfa(), violations);
    collectCoincidentLoopViolations("B", inSolidBRef, ctx.getSonfb(), violations);
    return violations;
}

void SetOperator::collectNullFaceViolations(const char* labelRef,
    const java::ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces,
    java::ArrayList<java::String>& violations)
{
    int i;

    for ( i = 0; i < nullFaces.size(); i++ ) {
        /// BORROW: element of `nullFaces`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* fRef = nullFaces.get(i);
        // A null face collapsed to a single point (only zero-length
        // strut rings, left where the section curve runs straight
        // through a vertex of one face) bounds no section and is
        // discarded by finish; it is not a section-curve face.
        if ( fRef->getBoundariesList().size() != 2 && !isPointLikeFace(fRef) ) {
            violations.add(java::String(labelRef) + ": null face " +
                str(fRef->getId()) + " has " + str(fRef->getBoundariesList().size()) +
                " loops instead of 2");
        }
    }
}

bool SetOperator::isPointLikeFace(_PolyhedralBoundedSolidFace* fRef)
{
    Vector3Dd first;
    bool hasFirst = false;
    int i;

    for ( i = 0; i < fRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef =
            fRef->getBoundariesList().get(i)->getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = startRef;
        if ( startRef == nullptr ) {
            continue;
        }
        do {
            Vector3Dd p = heRef->getStartingVertex()->getPosition();
            if ( !hasFirst ) {
                first = p;
                hasFirst = true;
            }
            else if ( Vector3Dd::distance(first, p) >
                      numericContext.bigEpsilon() ) {
                return false;
            }
            heRef = heRef->next();
        } while ( heRef != startRef );
    }
    return true;
}

void SetOperator::collectCoincidentLoopViolations(const char* labelRef,
    PolyhedralBoundedSolid* solidRef,
    const java::ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces,
    java::ArrayList<java::String>& violations)
{
    int i;
    int j;
    int k;

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* fRef = solidRef->getPolygonsList().get(i);
        if ( fRef->getBoundariesList().size() < 2 || nullFaces.contains(fRef) ) {
            continue;
        }
        for ( j = 0; j < fRef->getBoundariesList().size(); j++ ) {
            for ( k = j + 1; k < fRef->getBoundariesList().size(); k++ ) {
                if ( loopsCoincide(fRef->getBoundariesList().get(j),
                         fRef->getBoundariesList().get(k)) ) {
                    violations.add(java::String(labelRef) + ": face " +
                        str(fRef->getId()) + " has coincident loops " + str(j) +
                        " and " + str(k));
                }
            }
        }
    }
}

bool SetOperator::loopsCoincide(_PolyhedralBoundedSolidLoop* aRef,
    _PolyhedralBoundedSolidLoop* bRef)
{
    int i;
    int j;

    if ( aRef->getHalfEdgesList().size() != bRef->getHalfEdgesList().size() ||
         aRef->getHalfEdgesList().size() < 3 ) {
        return false;
    }
    for ( i = 0; i < aRef->getHalfEdgesList().size(); i++ ) {
        Vector3Dd p = aRef->getHalfEdgesList().get(i)->getStartingVertex()->getPosition();
        bool found = false;
        for ( j = 0; j < bRef->getHalfEdgesList().size() && !found; j++ ) {
            found = PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                p, bRef->getHalfEdgesList().get(j)->getStartingVertex()->getPosition(),
                numericContext);
        }
        if ( !found ) {
            return false;
        }
    }
    return true;
}

/**
Detects result pieces that touch only along an edge or at a vertex: two
distinct vertices at the same point, or two distinct edges joining the
same two points. A manifold boundary has neither. Both solids have the
same position at a contact, so a small tolerance is enough, and details
as small as the usual one are not taken for contacts.
@return false (Java null) when there is no contact; otherwise true, with a
short description of the first contact found in `descriptionRef`
*/
bool SetOperator::findNonManifoldContact(PolyhedralBoundedSolid* resultRef,
    java::String* descriptionRef)
{
    double tolerance = numericContext.epsilon();
    int nv = resultRef->getVerticesList().size();
    int ne = resultRef->getEdgesList().size();
    int i;
    int j;

    for ( i = 0; i < nv; i++ ) {
        Vector3Dd p = resultRef->getVerticesList().get(i)->getPosition();
        for ( j = i + 1; j < nv; j++ ) {
            if ( Vector3Dd::distance(p,
                     resultRef->getVerticesList().get(j)->getPosition()) <=
                 tolerance ) {
                *descriptionRef = java::String("vertices ") +
                    str(resultRef->getVerticesList().get(i)->getId()) + " and " +
                    str(resultRef->getVerticesList().get(j)->getId()) +
                    " coincide at " + positionText(p);
                return true;
            }
        }
    }
    for ( i = 0; i < ne; i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* eRef = resultRef->getEdgesList().get(i);
        for ( j = i + 1; j < ne; j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidEdge* fRef = resultRef->getEdgesList().get(j);
            if ( sameEndpoints(eRef, fRef) ) {
                *descriptionRef = java::String("edges ") + str(eRef->getId()) +
                    " and " + str(fRef->getId()) + " join the same points " +
                    positionText(eRef->getRightHalf()->getStartingVertex()->getPosition()) +
                    " - " +
                    positionText(eRef->getLeftHalf()->getStartingVertex()->getPosition());
                return true;
            }
        }
    }
    return false;
}

bool SetOperator::sameEndpoints(_PolyhedralBoundedSolidEdge* eRef,
    _PolyhedralBoundedSolidEdge* fRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* e1Ref = eRef->getRightHalf()->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* e2Ref = eRef->getLeftHalf()->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* f1Ref = fRef->getRightHalf()->getStartingVertex();
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::getStartingVertex`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* f2Ref = fRef->getLeftHalf()->getStartingVertex();

    return (e1Ref == f1Ref && e2Ref == f2Ref) || (e1Ref == f2Ref && e2Ref == f1Ref);
}

/**
C++ port note: on every exception thrown here the result is deleted (Java
leaves it to the garbage collector); the caller has already unlisted its
nodes from the operands.
*/
PolyhedralBoundedSolid* SetOperator::completeSetOpResult(
    PolyhedralBoundedSolid* result,
    const java::String& operandADiagnostics,
    const java::String& operandBDiagnostics,
    int op,
    const char* resultPathRef,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    setLastResultPath(resultPathRef);
    if ( result == 0 ) {
        throw SolidOperationFailedException(java::String("Boolean operation returned null: op=") +
            operationName(op).c_str() + ", path=" + resultPathRef);
    }
    if ( result->getPolygonsList().size() > 0 ) {
        postProcessResult(result, maximizeResultFaces);
    }
    java::String contact;
    if ( findNonManifoldContact(result, &contact) ) {
        delete result;
        // Same policy as B-04: pieces of the result that touch only
        // along an edge or at a vertex form a non-manifold solid.
        throw NonManifoldBooleanResultException(
            operationName(op) + " result is non-manifold (" + contact +
            "); rejected (path=" + resultPathRef + ")");
    }
    if ( doStrictValidation ) {
        java::String strictMessage;
        if ( !PolyhedralBoundedSolidValidationEngine::validateStrict(
                 result, &strictMessage) ) {
            PolyhedralBoundedSolidTopologySummary topology =
                PolyhedralBoundedSolidTopologySummary::from(result);
            java::String message =
                java::String("Strict boolean result validation failed: op=") +
                operationName(op).c_str() + ", path=" + resultPathRef +
                ", operandA=" + operandADiagnostics.c_str() +
                ", operandB=" + operandBDiagnostics.c_str() +
                ", result=" + cardinalitiesAndBounds(result).c_str() +
                ", " + topology.toString().c_str() + "\n" +
                strictMessage.c_str();
            delete result;
            throw InvalidSolidResultException(message);
        }
    }
    return result;
}

java::String SetOperator::operationName(int op)
{
    if ( op == UNION ) {
        return "UNION";
    }
    if ( op == INTERSECTION ) {
        return "INTERSECTION";
    }
    if ( op == SUBTRACT ) {
        return "SUBTRACT";
    }
    return ("UNKNOWN(" + str(op) + ")").c_str();
}

java::String SetOperator::cardinalitiesAndBounds(PolyhedralBoundedSolid* solidRef)
{
    if ( solidRef == 0 ) {
        return "null";
    }
    /// OWN: deleted in this function.
    double* bounds = solidRef->getMinMax();
    java::String text = "{faces=" + str(solidRef->getPolygonsList().size()) +
        ", edges=" + str(solidRef->getEdgesList().size()) +
        ", vertices=" + str(solidRef->getVerticesList().size()) +
        ", bounds=" + boundsText(bounds) + "}";
    delete[] bounds;
    return text.c_str();
}

void SetOperator::unlistSharedNodes(PolyhedralBoundedSolid* fromRef,
    PolyhedralBoundedSolid* referenceRef)
{
    if ( fromRef == 0 || referenceRef == 0 || fromRef == referenceRef ) {
        return;
    }
    fromRef->unlistNodesOwnedBy(referenceRef);
}

void SetOperator::releaseCopy(PolyhedralBoundedSolid* copy,
    PolyhedralBoundedSolid* resultRef)
{
    unlistSharedNodes(copy, resultRef);
    delete copy;
}

//= Main algorithm ==================================================

/**
Runs a boolean operation following program [MANT1988].15.1, with
configurable strict B-Rep validation as a final result postcondition.
*/
PolyhedralBoundedSolid* SetOperator::setOp(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    int op,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    setLastResultPath(nullptr);
    hasLastConnectInvariantViolations = false;
    lastConnectInvariantViolations.clear();
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(inSolidARef, inSolidBRef);
    setNumericContext(&context);

    if ( withDebug ) {
        printf("= [START OF SETOP REPORT] =================================================================================================================================\n");
        printf("Dumping debug log for _PolyhedralBoundedSolidSetOperator.setOp.\n");
        printf("The algorithm structure is:\n");
        printf("  0. Calculate vertex/face and vertex/vertex crossings.\n");
        printf("  1. Classify and split for vertex/face cases.\n");
        printf("  2. Classify and split for vertex/vertex cases.\n");
        printf("  3. Connect.\n");
        printf("  4. Finish.\n");
    }

    //-----------------------------------------------------------------
    java::String operandADiagnostics;
    java::String operandBDiagnostics;
    java::String failurePath;
    int i;

    operandADiagnostics = cardinalitiesAndBounds(inSolidARef);
    operandBDiagnostics = cardinalitiesAndBounds(inSolidBRef);

    //-----------------------------------------------------------------
    if ( withDebug ) {
        debugSolid(inSolidARef, "outputA_stage00");
        debugSolid(inSolidBRef, "outputB_stage00");
    }

    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidARef);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidBRef);
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(inSolidARef);
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(inSolidBRef);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidARef);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidBRef);
    // Operand preparation, on the copies this operation owns: edges
    // shorter than the tolerance are collapsed, so that generate does
    // not meet two vertices at one point. Validation, below, only
    // reads (plan-stage11 Phase C).
    weldCoincidentVerticesOfOperand(inSolidARef, "A");
    weldCoincidentVerticesOfOperand(inSolidBRef, "B");
    // Faces of B inside the tolerance band of a parallel face of A are
    // put on its plane, so that every stage below takes the same
    // decision about them (see the aligner).
    /// OWN: deleted in this function.
    Vector3Dd* alignment =
        _PolyhedralBoundedSolidSetOperandAligner::align(inSolidARef, inSolidBRef);
    if ( alignment != nullptr ) {
        tracePipelineSummary(java::String("setOp operand B moved by ") +
            positionText(*alignment) +
            " to align faces inside the tolerance band");
        delete alignment;
    }
    java::String booleanInputMsg;
    bool validInputs = PolyhedralBoundedSolidValidationEngine
        ::validateBooleanInputs(inSolidARef, inSolidBRef, &booleanInputMsg);
    if ( !validInputs ) {
        throw InvalidOperandException(
            java::String("Boolean operands are not valid solids:\n") +
            booleanInputMsg);
    }
    if ( booleanInputMsg.length() > 0 ) {
        Logger::reportMessage(java::String(), Logger::DEBUG, "setOp",
            java::String("Boolean input pre-processing:\n") + booleanInputMsg);
    }
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidARef);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidBRef);
    updmaxnames(inSolidBRef, inSolidARef);
    if ( withDebug ) {
        debugSolid(inSolidARef, "outputA_stage01");
        debugSolid(inSolidBRef, "outputB_stage01");
    }

    // Generate and classify edit the operands (vertices on edges and
    // faces, null edges), so there is a copy of them for what needs
    // them as they are now.
    /// OWN: copy of an operand before any change; deleted here through `releaseCopy`.
    PolyhedralBoundedSolid* untouchedA =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidARef);
    /// OWN: copy of an operand before any change; deleted here through `releaseCopy`.
    PolyhedralBoundedSolid* untouchedB =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidBRef);

    // When the operands are almost, but not quite, in contact over some
    // area, a part of its corners can be inside the reach and the rest
    // outside, and no intersection curve agrees with that. Such a
    // contact is settled with a shorter reach.
    /// OWN: new solid; returned to the caller.
    PolyhedralBoundedSolid* res = nullptr;
    std::exception_ptr failure;
    for ( i = 0; i < NUMBER_OF_REACH_FACTORS && res == nullptr; i++ ) {
        /// OWN: working copy of an operand, null in the first pass; deleted here through
        /// `releaseCopy`.
        PolyhedralBoundedSolid* copyA = i == 0 ? nullptr :
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedA);
        /// OWN: working copy of an operand, null in the first pass; deleted here through
        /// `releaseCopy`.
        PolyhedralBoundedSolid* copyB = i == 0 ? nullptr :
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedB);
        try {
            res = runPipeline(i == 0 ? inSolidARef : copyA,
                i == 0 ? inSolidBRef : copyB, untouchedA, untouchedB, op,
                REACH_FACTORS[i], operandADiagnostics, operandBDiagnostics,
                withDebug, maximizeResultFaces, doStrictValidation);
        }
        catch ( const PolyhedralBoundedSolidOperationException& e ) {
            tracePipelineSummary(
                java::String("setOp failed with the reach factor ") +
                java::Double::toString(REACH_FACTORS[i]) + ": " +
                e.getMessage());
            if ( !failure ) {
                failure = std::current_exception();
                failurePath = lastResultPath;
            }
        }
        catch ( ... ) {
            delete copyA;
            delete copyB;
            delete untouchedA;
            delete untouchedB;
            throw;
        }
        delete copyA;
        delete copyB;
    }
    delete untouchedA;
    delete untouchedB;
    if ( res == nullptr ) {
        setLastResultPath(failurePath.c_str());
        std::rethrow_exception(failure);
    }
    return res;
}

/**
One attempt, with one reach. It uses up the two operands.

C++ port note: the result owns its nodes alone when this method returns,
and it is deleted when this method throws; the operands can be deleted in
both cases.
*/
PolyhedralBoundedSolid* SetOperator::runPipeline(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    PolyhedralBoundedSolid* untouchedARef,
    PolyhedralBoundedSolid* untouchedBRef,
    int op,
    double reachFactor,
    const java::String& operandADiagnostics,
    const java::String& operandBDiagnostics,
    bool withDebug,
    bool maximizeResultFaces,
    bool doStrictValidation)
{
    /// OWN: new solid; returned to the caller.
    PolyhedralBoundedSolid* res = new PolyhedralBoundedSolid();
    /// BORROW: result of `_PolyhedralBoundedSolidSetOperator::buildResult`, string constant; valid
    /// in this function; never deleted here.
    const char* resultPathRef = "normal-pipeline";

    // As Java, the namespace stays active after this operation (until the
    // next one replaces it)
    currentNamespace = _PolyhedralBoundedSolidIdNamespace(inSolidARef,
        inSolidBRef);
    setIdNamespace(&currentNamespace);
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(inSolidARef, inSolidBRef);
    setNumericContext(&context);

    setLastResultPath(resultPathRef);
    try {
        resultPathRef = buildResult(inSolidARef, inSolidBRef, untouchedARef, untouchedBRef,
            res, op, reachFactor, withDebug);
    }
    catch ( ... ) {
        unlistSharedNodes(inSolidARef, res);
        unlistSharedNodes(inSolidBRef, res);
        delete res;
        throw;
    }
    unlistSharedNodes(inSolidARef, res);
    unlistSharedNodes(inSolidBRef, res);

    res = completeSetOpResult(res, operandADiagnostics, operandBDiagnostics,
        op, resultPathRef, maximizeResultFaces, doStrictValidation);

    if ( withDebug ) {
        debugSolid(res, "outputR_stage07");
        printf("= [END OF SETOP REPORT] ===================================================================================================================================\n");
    }

    return res;
}

/**
The big phases of `runPipeline`.

C++ port note: part of `runPipeline` in Java, apart here so that the result
is released in one place when a phase fails.
@return the name of the path that filled `resRef`
*/
const char* SetOperator::buildResult(
    PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef,
    PolyhedralBoundedSolid* untouchedARef,
    PolyhedralBoundedSolid* untouchedBRef,
    PolyhedralBoundedSolid* resRef,
    int op,
    double reachFactor,
    bool withDebug)
{
    _SetOperationContext ctx(reachFactor);

    setOpGenerate(ctx, inSolidARef, inSolidBRef);

    if ( withDebug ) {
        debugSolid(inSolidARef, "outputA_stage02");
        debugSolid(inSolidBRef, "outputB_stage02");
    }

    // Big phases 1 and 2 ([MANT1988] Sec. 15.5 and 15.6)
    try {
        _PolyhedralBoundedSolidSetNeighborhoodClassifier::classify(op,
            inSolidARef, inSolidBRef, ctx);
    }
    catch ( const NonManifoldBooleanResultException& e ) {
        setLastResultPath(REJECTED_NON_MANIFOLD_PATH);
        throw;
    }

    if ( withDebug ) {
        debugSolid(inSolidARef, "outputA_stage03");
        debugSolid(inSolidBRef, "outputB_stage03");
    }

    // [MANT1988] Sec. 15.4: without null edges the surfaces do not cross
    // and there is nothing to connect. The result has whole shells of
    // the operands, or none.
    if ( ctx.getSonea().isEmpty() ) {
        setLastResultPath("no-intersection-after-classify");
        /// OWN: copy of an operand; deleted here through `releaseCopy`.
        PolyhedralBoundedSolid* shellsA =
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedARef);
        /// OWN: copy of an operand; deleted here through `releaseCopy`.
        PolyhedralBoundedSolid* shellsB =
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedBRef);
        try {
            _PolyhedralBoundedSolidSetFinisher::finishWithoutCurve(shellsA,
                shellsB, resRef, op);
        }
        catch ( ... ) {
            releaseCopy(shellsA, resRef);
            releaseCopy(shellsB, resRef);
            throw;
        }
        releaseCopy(shellsA, resRef);
        releaseCopy(shellsB, resRef);
        if ( op == INTERSECTION && resRef->getPolygonsList().size() == 0 ) {
            _PolyhedralBoundedSolidSetNonIntersectingClassifier
                ::appendContactLaminae(untouchedARef, untouchedBRef, resRef);
        }
        return "no-intersection-after-classify";
    }

    // Big phase 3 ([MANT1988] Sec. 15.7)
    _PolyhedralBoundedSolidSetNullEdgesConnector::connect(ctx);
    lastConnectInvariantViolations =
        checkConnectInvariant(inSolidARef, inSolidBRef, ctx);
    hasLastConnectInvariantViolations = true;

    if ( withDebug ) {
        debugSolid(inSolidARef, "outputA_stage05");
        debugSolid(inSolidBRef, "outputB_stage05");
    }

    // [MANT1988] Sec. 15.8: finish builds the result from the null
    // faces. Every answer comes from this pipeline; there is no
    // shape-specific fallback behind it.
    _PolyhedralBoundedSolidSetFinisher::finish(inSolidARef, inSolidBRef,
        untouchedARef, untouchedBRef, resRef, op, ctx);

    if ( withDebug ) {
        debugSolid(inSolidARef, "outputA_stage06");
        debugSolid(inSolidBRef, "outputB_stage06");
        debugSolid(resRef, "outputR_stage06");
    }
    return "normal-pipeline";
}
