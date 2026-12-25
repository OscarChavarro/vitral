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
#include "vsdk/toolkit/common/Cpp98Support.h"
#include <math.h>
#include <stdio.h>

#include "java/io/File.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.h"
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

_PolyhedralBoundedSolidIdNamespace* SetOperator::ownedNamespace = 0;
const char* const SetOperator::REJECTED_NON_MANIFOLD_PATH =
    "rejected-non-manifold-union";
String SetOperator::lastResultPath;
BOOLEAN SetOperator::hasLastResultPath = FALSE;
ArrayList<String> SetOperator::lastConnectInvariantViolations;
BOOLEAN SetOperator::hasLastConnectInvariantViolations = FALSE;

/** Parts of the usual reach with which an operation is tried. */
static const double REACH_FACTORS[3] = { 1.0, 0.1, 0.01 };
static const int NUMBER_OF_REACH_FACTORS = 3;

/**
C++ port note: what ended an attempt. The first failure is thrown again when
all the attempts fail, and C++98 cannot keep a caught exception.
*/
enum AttemptFailure {
    NO_FAILURE,
    NON_MANIFOLD_RESULT,
    INVALID_RESULT,
    OPERATION_FAILED
};

static String str(long value)
{
    return Cpp98Support::toString(value);
}

/** Java `Vector3Dd.distance` (same evaluation order). */
static double pointDistance(const Vector3Dd& a, const Vector3Dd& b)
{
    return sqrt((a.x() - b.x())*(a.x() - b.x()) +
                (a.y() - b.y())*(a.y() - b.y()) +
                (a.z() - b.z())*(a.z() - b.z()));
}

static void tracePipelineSummary(const String& message)
{
    _SetOperationTrace::tracePipelineSummary(message.c_str());
}

/**
Emulates Java `Arrays.toString(double[])` for the six bounds values.
*/
static String boundsText(const double* bounds)
{
    String text = "[";
    for ( int i = 0; i < 6; i++ ) {
        if ( i > 0 ) {
            text += ", ";
        }
        text += Double::toString(bounds[i]).c_str();
    }
    return text + "]";
}

//= Configuration and helpers =======================================

void SetOperator::updmaxnames(PolyhedralBoundedSolid* solidToUpdate,
    PolyhedralBoundedSolid* referenceSolid)
{
    _PolyhedralBoundedSolidIdNamespace::updmaxnames(solidToUpdate, referenceSolid);
}

/**
Initial vertex intersection detector for the set operations algorithm
(big phase 0).
Following program [MANT1988].15.2.
*/
void SetOperator::setOpGenerate(_SetOperationContext& ctx,
    PolyhedralBoundedSolid* inSolidA, PolyhedralBoundedSolid* inSolidB)
{
    _PolyhedralBoundedSolidSetIntersector::GenerationResult generation =
        _PolyhedralBoundedSolidSetIntersector::setOpGenerate(inSolidA,
            inSolidB, ctx.getReachFactor());

    ctx.setSonvv(generation.sonvv());
    ctx.setSonva(generation.sonva());
    ctx.setSonvb(generation.sonvb());
}

void SetOperator::weldCoincidentVerticesOfOperand(
    PolyhedralBoundedSolid* solid, const char* name)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid);
    String ignored;

    if ( PolyhedralBoundedSolidGeometricValidator
            ::validateNoCoincidentVertices(solid, context, &ignored) ) {
        return;
    }
    int welded = PolyhedralBoundedSolidTopologyEditing
        ::weldCoincidentVertices(solid, context);
    tracePipelineSummary(String("setOp operand ") + name +
        " had coincident vertices; welded " + str(welded) + " pair(s)");
}

void SetOperator::debugSolid(PolyhedralBoundedSolid* solid, const char* pattern)
{
    printf("**** DEBUGGING SOLID INFORMATION WRITEN TO FILES %s ****\n", pattern);
    String fileName = String(pattern) + ".txt";
    const String platformName = File::toPlatformName(fileName);
    FILE* fd = fopen(platformName.c_str(), "w");
    if ( fd == 0 ) {
        return;
    }
    fprintf(fd, "%s\n", solid->toString().c_str());
    fclose(fd);
}

/**
Following program [MANT1988].15.1.
*/
void SetOperator::postProcessResult(PolyhedralBoundedSolid* res,
    BOOLEAN maximizeResultFaces)
{
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(res, FALSE);
    PolyhedralBoundedSolidTopologyEditing::compactIds(res);
    if ( maximizeResultFaces ) {
        PolyhedralBoundedSolidTopologyEditing::maximizeFaces(res);
        _PolyhedralBoundedSolidSetFinisher::triangulateNonPlanarFaces(res);
        PolyhedralBoundedSolidTopologyEditing::compactIds(res);
    }
    PolyhedralBoundedSolidValidationEngine::validateIntermediate(res, FALSE);
}

void SetOperator::setLastResultPath(const char* path)
{
    if ( path == NULL ) {
        hasLastResultPath = FALSE;
        lastResultPath = String();
        return;
    }
    hasLastResultPath = TRUE;
    lastResultPath = path;
}

/**
Name of the path that produced the last setOp result:
"normal-pipeline" for the [MANT1988] Ch. 15 pipeline, or the name of the
case that answered instead. Recorded before the strict
postcondition runs, so it is also available after a strict validation
failure. Fable5.2Analysis.md Stage A step 4.
@return NULL (Java null) when no path was recorded
*/
const String* SetOperator::getLastResultPath()
{
    return hasLastResultPath ? &lastResultPath : NULL;
}

/**
Violations of the post-connect invariant found on the last setOp that
reached connect (empty list: none; NULL (Java null): connect was not
reached). See `checkConnectInvariant`.
*/
const ArrayList<String>* SetOperator::getLastConnectInvariantViolations()
{
    return hasLastConnectInvariantViolations ?
        &lastConnectInvariantViolations : NULL;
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
void SetOperator::checkConnectInvariant(PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB, _SetOperationContext& ctx,
    ArrayList<String>& violations)
{
    violations.clear();
    collectNullFaceViolations("A", ctx.getSonfa(), violations);
    collectNullFaceViolations("B", ctx.getSonfb(), violations);
    collectCoincidentLoopViolations("A", inSolidA, ctx.getSonfa(), violations);
    collectCoincidentLoopViolations("B", inSolidB, ctx.getSonfb(), violations);
}

void SetOperator::collectNullFaceViolations(const char* label,
    const ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces,
    ArrayList<String>& violations)
{
    int i;

    for ( i = 0; i < nullFaces.size(); i++ ) {
        _PolyhedralBoundedSolidFace* f = nullFaces.get(i);
        // A null face collapsed to a single point (only zero-length
        // strut rings, left where the section curve runs straight
        // through a vertex of one face) bounds no section and is
        // discarded by finish; it is not a section-curve face.
        if ( f->getBoundariesList().size() != 2 && !isPointLikeFace(f) ) {
            violations.add(String(label) + ": null face " +
                str(f->getId()) + " has " + str(f->getBoundariesList().size()) +
                " loops instead of 2");
        }
    }
}

BOOLEAN SetOperator::isPointLikeFace(_PolyhedralBoundedSolidFace* f)
{
    Vector3Dd first;
    BOOLEAN hasFirst = FALSE;
    int i;

    for ( i = 0; i < f->getBoundariesList().size(); i++ ) {
        _PolyhedralBoundedSolidHalfEdge* start =
            f->getBoundariesList().get(i)->getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge* he = start;
        if ( start == NULL ) {
            continue;
        }
        do {
            Vector3Dd p = he->getStartingVertex()->getPosition();
            if ( !hasFirst ) {
                first = p;
                hasFirst = TRUE;
            }
            else if ( pointDistance(first, p) >
                      numericContext.bigEpsilon() ) {
                return FALSE;
            }
            he = he->next();
        } while ( he != start );
    }
    return TRUE;
}

void SetOperator::collectCoincidentLoopViolations(const char* label,
    PolyhedralBoundedSolid* solid,
    const ArrayList<_PolyhedralBoundedSolidFace*>& nullFaces,
    ArrayList<String>& violations)
{
    int i;
    int j;
    int k;

    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* f = solid->getPolygonsList().get(i);
        if ( f->getBoundariesList().size() < 2 || nullFaces.contains(f) ) {
            continue;
        }
        for ( j = 0; j < f->getBoundariesList().size(); j++ ) {
            for ( k = j + 1; k < f->getBoundariesList().size(); k++ ) {
                if ( loopsCoincide(f->getBoundariesList().get(j),
                         f->getBoundariesList().get(k)) ) {
                    violations.add(String(label) + ": face " +
                        str(f->getId()) + " has coincident loops " + str(j) +
                        " and " + str(k));
                }
            }
        }
    }
}

BOOLEAN SetOperator::loopsCoincide(_PolyhedralBoundedSolidLoop* a,
    _PolyhedralBoundedSolidLoop* b)
{
    int i;
    int j;

    if ( a->getHalfEdgesList().size() != b->getHalfEdgesList().size() ||
         a->getHalfEdgesList().size() < 3 ) {
        return FALSE;
    }
    for ( i = 0; i < a->getHalfEdgesList().size(); i++ ) {
        Vector3Dd p = a->getHalfEdgesList().get(i)->getStartingVertex()->getPosition();
        BOOLEAN found = FALSE;
        for ( j = 0; j < b->getHalfEdgesList().size() && !found; j++ ) {
            found = PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                p, b->getHalfEdgesList().get(j)->getStartingVertex()->getPosition(),
                numericContext);
        }
        if ( !found ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
Detects result pieces that touch only along an edge or at a vertex: two
distinct vertices at the same point, or two distinct edges joining the
same two points. A manifold boundary has neither. Both solids have the
same position at a contact, so a small tolerance is enough, and details
as small as the usual one are not taken for contacts.
C++ port note: Java returns a short description of the first contact found,
or null; here the description goes to `outContact`.
@return true when a contact was found
*/
BOOLEAN SetOperator::findNonManifoldContact(PolyhedralBoundedSolid* result,
    String& outContact)
{
    double tolerance = numericContext.epsilon();
    int nv = result->getVerticesList().size();
    int ne = result->getEdgesList().size();
    int i;
    int j;

    for ( i = 0; i < nv; i++ ) {
        Vector3Dd p = result->getVerticesList().get(i)->getPosition();
        for ( j = i + 1; j < nv; j++ ) {
            if ( pointDistance(p,
                     result->getVerticesList().get(j)->getPosition()) <=
                 tolerance ) {
                outContact = String("vertices ") +
                    str(result->getVerticesList().get(i)->getId()) + " and " +
                    str(result->getVerticesList().get(j)->getId()) +
                    " coincide at " + positionText(p);
                return TRUE;
            }
        }
    }
    for ( i = 0; i < ne; i++ ) {
        _PolyhedralBoundedSolidEdge* e = result->getEdgesList().get(i);
        for ( j = i + 1; j < ne; j++ ) {
            _PolyhedralBoundedSolidEdge* f = result->getEdgesList().get(j);
            if ( sameEndpoints(e, f) ) {
                outContact = String("edges ") + str(e->getId()) +
                    " and " + str(f->getId()) + " join the same points " +
                    positionText(e->getRightHalf()->getStartingVertex()->getPosition()) +
                    " - " +
                    positionText(e->getLeftHalf()->getStartingVertex()->getPosition());
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOLEAN SetOperator::sameEndpoints(_PolyhedralBoundedSolidEdge* e,
    _PolyhedralBoundedSolidEdge* f)
{
    _PolyhedralBoundedSolidVertex* e1 = e->getRightHalf()->getStartingVertex();
    _PolyhedralBoundedSolidVertex* e2 = e->getLeftHalf()->getStartingVertex();
    _PolyhedralBoundedSolidVertex* f1 = f->getRightHalf()->getStartingVertex();
    _PolyhedralBoundedSolidVertex* f2 = f->getLeftHalf()->getStartingVertex();

    return (e1 == f1 && e2 == f2) || (e1 == f2 && e2 == f1);
}

/**
C++ port note: on every exception thrown here the result is deleted (Java
leaves it to the garbage collector); the caller has already unlisted its
nodes from the operands.
*/
PolyhedralBoundedSolid* SetOperator::completeSetOpResult(
    PolyhedralBoundedSolid* result,
    const String& operandADiagnostics,
    const String& operandBDiagnostics,
    int op,
    const char* resultPath,
    BOOLEAN maximizeResultFaces,
    BOOLEAN doStrictValidation)
{
    setLastResultPath(resultPath);
    if ( result == 0 ) {
        String message = String("Boolean operation returned null: op=") +
            operationName(op).c_str() + ", path=" + resultPath;
        throw SolidOperationFailedException(message);
    }
    if ( result->getPolygonsList().size() > 0 ) {
        postProcessResult(result, maximizeResultFaces);
    }
    String contact;
    if ( findNonManifoldContact(result, contact) ) {
        // Same policy as B-04: pieces of the result that touch only
        // along an edge or at a vertex form a non-manifold solid.
        String message = operationName(op) + " result is non-manifold (" +
            contact + "); rejected (path=" + resultPath + ")";
        delete result;
        throw NonManifoldBooleanResultException(message);
    }
    if ( doStrictValidation ) {
        String strictMessage;
        if ( !PolyhedralBoundedSolidValidationEngine::validateStrict(
                 result, &strictMessage) ) {
            PolyhedralBoundedSolidTopologySummary topology =
                PolyhedralBoundedSolidTopologySummary::from(result);
            String message =
                String("Strict boolean result validation failed: op=") +
                operationName(op).c_str() + ", path=" + resultPath +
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

String SetOperator::operationName(int op)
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

String SetOperator::cardinalitiesAndBounds(PolyhedralBoundedSolid* solid)
{
    if ( solid == 0 ) {
        return "null";
    }
    double* bounds = solid->getMinMax();
    String text = "{faces=" + str(solid->getPolygonsList().size()) +
        ", edges=" + str(solid->getEdgesList().size()) +
        ", vertices=" + str(solid->getVerticesList().size()) +
        ", bounds=" + boundsText(bounds) + "}";
    delete[] bounds;
    return text.c_str();
}

void SetOperator::unlistSharedNodes(PolyhedralBoundedSolid* from,
    PolyhedralBoundedSolid* reference)
{
    if ( from == 0 || reference == 0 || from == reference ) {
        return;
    }
    from->unlistNodesOwnedBy(reference);
}

void SetOperator::releaseCopy(PolyhedralBoundedSolid* copy,
    PolyhedralBoundedSolid* result)
{
    unlistSharedNodes(copy, result);
    delete copy;
}

//= Main algorithm ==================================================

/**
Runs a boolean operation following program [MANT1988].15.1, with
configurable strict B-Rep validation as a final result postcondition.
*/
PolyhedralBoundedSolid* SetOperator::setOp(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    int op,
    BOOLEAN withDebug,
    BOOLEAN maximizeResultFaces,
    BOOLEAN doStrictValidation)
{
    setLastResultPath(NULL);
    hasLastConnectInvariantViolations = FALSE;
    lastConnectInvariantViolations.clear();
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(inSolidA, inSolidB);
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
    String operandADiagnostics;
    String operandBDiagnostics;
    String failurePath;
    int i;

    operandADiagnostics = cardinalitiesAndBounds(inSolidA);
    operandBDiagnostics = cardinalitiesAndBounds(inSolidB);

    //-----------------------------------------------------------------
    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage00");
        debugSolid(inSolidB, "outputB_stage00");
    }

    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidA);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidB);
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(inSolidA);
    PolyhedralBoundedSolidTopologyEditing::maximizeFaces(inSolidB);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidA);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidB);
    // Operand preparation, on the copies this operation owns: edges
    // shorter than the tolerance are collapsed, so that generate does
    // not meet two vertices at one point. Validation, below, only
    // reads (plan-stage11 Phase C).
    weldCoincidentVerticesOfOperand(inSolidA, "A");
    weldCoincidentVerticesOfOperand(inSolidB, "B");
    // Faces of B inside the tolerance band of a parallel face of A are
    // put on its plane, so that every stage below takes the same
    // decision about them (see the aligner).
    Vector3Dd alignment;
    if ( _PolyhedralBoundedSolidSetOperandAligner::align(inSolidA, inSolidB,
             alignment) ) {
        tracePipelineSummary(String("setOp operand B moved by ") +
            positionText(alignment) +
            " to align faces inside the tolerance band");
    }
    String booleanInputMsg;
    BOOLEAN validInputs = PolyhedralBoundedSolidValidationEngine
        ::validateBooleanInputs(inSolidA, inSolidB, &booleanInputMsg);
    if ( !validInputs ) {
        String message = String("Boolean operands are not valid solids:\n") +
            booleanInputMsg;
        throw InvalidOperandException(message);
    }
    if ( booleanInputMsg.length() > 0 ) {
        Logger::reportMessage(String(), Logger::DEBUG, "setOp",
            String("Boolean input pre-processing:\n") + booleanInputMsg);
    }
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidA);
    PolyhedralBoundedSolidTopologyEditing::compactIds(inSolidB);
    updmaxnames(inSolidB, inSolidA);
    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage01");
        debugSolid(inSolidB, "outputB_stage01");
    }

    // Generate and classify edit the operands (vertices on edges and
    // faces, null edges), so there is a copy of them for what needs
    // them as they are now.
    PolyhedralBoundedSolid* untouchedA =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidA);
    PolyhedralBoundedSolid* untouchedB =
        PolyhedralBoundedSolidStructuralCopy::copy(inSolidB);

    // When the operands are almost, but not quite, in contact over some
    // area, a part of its corners can be inside the reach and the rest
    // outside, and no intersection curve agrees with that. Such a
    // contact is settled with a shorter reach.
    PolyhedralBoundedSolid* res = NULL;
#ifndef VSDK_WITHOUT_EXCEPTIONS
    int failureKind = NO_FAILURE;
    String failureMessage;
#endif
    for ( i = 0; i < NUMBER_OF_REACH_FACTORS && res == NULL; i++ ) {
        PolyhedralBoundedSolid* copyA = i == 0 ? NULL :
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedA);
        PolyhedralBoundedSolid* copyB = i == 0 ? NULL :
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedB);
#ifndef VSDK_WITHOUT_EXCEPTIONS
        int attemptKind = NO_FAILURE;
        String attemptMessage;
#endif
        try {
            res = runPipeline(i == 0 ? inSolidA : copyA,
                i == 0 ? inSolidB : copyB, untouchedA, untouchedB, op,
                REACH_FACTORS[i], operandADiagnostics, operandBDiagnostics,
                withDebug, maximizeResultFaces, doStrictValidation);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( const NonManifoldBooleanResultException& e ) {
            attemptKind = NON_MANIFOLD_RESULT;
            attemptMessage = e.getMessage();
        }
        catch ( const InvalidSolidResultException& e ) {
            attemptKind = INVALID_RESULT;
            attemptMessage = e.getMessage();
        }
        catch ( const SolidOperationFailedException& e ) {
            attemptKind = OPERATION_FAILED;
            attemptMessage = e.getMessage();
        }
        if ( attemptKind != NO_FAILURE ) {
            tracePipelineSummary(
                String("setOp failed with the reach factor ") +
                Double::toString(REACH_FACTORS[i]) + ": " + attemptMessage);
            if ( failureKind == NO_FAILURE ) {
                failureKind = attemptKind;
                failureMessage = attemptMessage;
                failurePath = lastResultPath;
            }
        }
#endif
        delete copyA;
        delete copyB;
    }
    delete untouchedA;
    delete untouchedB;
    if ( res == NULL ) {
        setLastResultPath(failurePath.c_str());
#ifndef VSDK_WITHOUT_EXCEPTIONS
        if ( failureKind == NON_MANIFOLD_RESULT ) {
            throw NonManifoldBooleanResultException(failureMessage);
        }
        if ( failureKind == INVALID_RESULT ) {
            throw InvalidSolidResultException(failureMessage);
        }
        throw SolidOperationFailedException(failureMessage);
#endif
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
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    PolyhedralBoundedSolid* untouchedA,
    PolyhedralBoundedSolid* untouchedB,
    int op,
    double reachFactor,
    const String& operandADiagnostics,
    const String& operandBDiagnostics,
    BOOLEAN withDebug,
    BOOLEAN maximizeResultFaces,
    BOOLEAN doStrictValidation)
{
    PolyhedralBoundedSolid* res = new PolyhedralBoundedSolid();
    const char* resultPath = "normal-pipeline";

    // As Java, the namespace stays active after this operation (until the
    // next one replaces it); the operator owns it
    _PolyhedralBoundedSolidIdNamespace* previousNamespace = ownedNamespace;
    ownedNamespace = new _PolyhedralBoundedSolidIdNamespace(inSolidA,
        inSolidB);
    setIdNamespace(ownedNamespace);
    delete previousNamespace;
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(inSolidA, inSolidB);
    setNumericContext(&context);

    setLastResultPath(resultPath);
    try {
        resultPath = buildResult(inSolidA, inSolidB, untouchedA, untouchedB,
            res, op, reachFactor, withDebug);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        unlistSharedNodes(inSolidA, res);
        unlistSharedNodes(inSolidB, res);
        delete res;
        throw;
    }
#endif
    unlistSharedNodes(inSolidA, res);
    unlistSharedNodes(inSolidB, res);

    res = completeSetOpResult(res, operandADiagnostics, operandBDiagnostics,
        op, resultPath, maximizeResultFaces, doStrictValidation);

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
@return the name of the path that filled `res`
*/
const char* SetOperator::buildResult(
    PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB,
    PolyhedralBoundedSolid* untouchedA,
    PolyhedralBoundedSolid* untouchedB,
    PolyhedralBoundedSolid* res,
    int op,
    double reachFactor,
    BOOLEAN withDebug)
{
    _SetOperationContext ctx(reachFactor);

    setOpGenerate(ctx, inSolidA, inSolidB);

    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage02");
        debugSolid(inSolidB, "outputB_stage02");
    }

    // Big phases 1 and 2 ([MANT1988] Sec. 15.5 and 15.6)
    try {
        _PolyhedralBoundedSolidSetNeighborhoodClassifier::classify(op,
            inSolidA, inSolidB, ctx);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const NonManifoldBooleanResultException& ) {
        setLastResultPath(REJECTED_NON_MANIFOLD_PATH);
        throw;
    }
#endif

    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage03");
        debugSolid(inSolidB, "outputB_stage03");
    }

    // [MANT1988] Sec. 15.4: without null edges the surfaces do not cross
    // and there is nothing to connect. The result has whole shells of
    // the operands, or none.
    if ( ctx.getSonea().isEmpty() ) {
        setLastResultPath("no-intersection-after-classify");
        PolyhedralBoundedSolid* shellsA =
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedA);
        PolyhedralBoundedSolid* shellsB =
            PolyhedralBoundedSolidStructuralCopy::copy(untouchedB);
        try {
            _PolyhedralBoundedSolidSetFinisher::finishWithoutCurve(shellsA,
                shellsB, res, op);
        }
#ifndef VSDK_WITHOUT_EXCEPTIONS
        catch ( ... ) {
            releaseCopy(shellsA, res);
            releaseCopy(shellsB, res);
            throw;
        }
#endif
        releaseCopy(shellsA, res);
        releaseCopy(shellsB, res);
        if ( op == INTERSECTION && res->getPolygonsList().size() == 0 ) {
            _PolyhedralBoundedSolidSetNonIntersectingClassifier
                ::appendContactLaminae(untouchedA, untouchedB, res);
        }
        return "no-intersection-after-classify";
    }

    // Big phase 3 ([MANT1988] Sec. 15.7)
    _PolyhedralBoundedSolidSetNullEdgesConnector::connect(ctx);
    checkConnectInvariant(inSolidA, inSolidB, ctx,
        lastConnectInvariantViolations);
    hasLastConnectInvariantViolations = TRUE;

    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage05");
        debugSolid(inSolidB, "outputB_stage05");
    }

    // [MANT1988] Sec. 15.8: finish builds the result from the null
    // faces. Every answer comes from this pipeline; there is no
    // shape-specific fallback behind it.
    _PolyhedralBoundedSolidSetFinisher::finish(inSolidA, inSolidB,
        untouchedA, untouchedB, res, op, ctx);

    if ( withDebug ) {
        debugSolid(inSolidA, "outputA_stage06");
        debugSolid(inSolidB, "outputB_stage06");
        debugSolid(res, "outputR_stage06");
    }
    return "normal-pipeline";
}
