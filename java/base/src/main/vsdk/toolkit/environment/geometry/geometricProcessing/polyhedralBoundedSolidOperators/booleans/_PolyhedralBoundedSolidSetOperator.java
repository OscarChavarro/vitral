//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

// Java classes
import java.util.ArrayList;
import java.io.File;
import java.io.FileOutputStream;
import java.io.BufferedOutputStream;

// VitralSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidStructuralCopy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidGeometricValidator;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologySummary;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologyEditing;

import static vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators._SetOperationTrace.tracePipelineSummary;

/**
This class encapsulates the set operations algorithms for boundary
representation solids in VitralSDK. Basically, this class implements the
original algorithm published in the paper [MANT1986] and in the second
part of the book [MANT1988].
The algorithm is structured in 5 big phases:
  0. Calculate vertex/face and vertex/vertex crossings.
  1. Classify and split for vertex/face cases.
  2. Classify and split for vertex/vertex cases.
  3. Connect.
  4. Finish.
Note that each big phase is controlled in a method (mark as "big phase" in
its documentation).
*/
public class _PolyhedralBoundedSolidSetOperator extends _PolyhedralBoundedSolidOperator
{
    /**
    Procedure `updmaxnames` functionality is described on section
    [MANT1988].15.4. This method increments the face and vertex
    identifiers of `solidToUpdateRef` so that they do not overlap with
    `referenceSolidRef` identifiers.
    */
    /// BORROW: `solidToUpdateRef`, `referenceSolidRef`: valid during the call.
    public static void updmaxnames(PolyhedralBoundedSolid solidToUpdateRef,
                                   PolyhedralBoundedSolid referenceSolidRef)
    {
        _PolyhedralBoundedSolidIdNamespace.updmaxnames(
            solidToUpdateRef, referenceSolidRef);
    }

    /**
    Initial vertex intersection detector for the set operations algorithm
    (big phase 0).
    Following program [MANT1988].15.2.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still holds it.
    private static void setOpGenerate(_SetOperationContext ctx,
                                      PolyhedralBoundedSolid inSolidARef,
                                      PolyhedralBoundedSolid inSolidBRef)
    {
        _PolyhedralBoundedSolidSetIntersector.GenerationResult generation;

        generation = _PolyhedralBoundedSolidSetIntersector.setOpGenerate(
            inSolidARef, inSolidBRef, ctx.getReachFactor());
        ctx.setSonvv(generation.sonvv());
        ctx.setSonva(generation.sonva());
        ctx.setSonvb(generation.sonvb());
    }

    /// BORROW: `solidRef`: valid during the call.
    private static void weldCoincidentVerticesOfOperand(
        PolyhedralBoundedSolid solidRef, String name)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext context =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);

        if ( PolyhedralBoundedSolidGeometricValidator
                .validateNoCoincidentVertices(solidRef, context,
                    new StringBuilder()) ) {
            return;
        }
        int welded = PolyhedralBoundedSolidTopologyEditing
            .weldCoincidentVertices(solidRef, context);
        tracePipelineSummary("setOp operand " + name +
            " had coincident vertices; welded " + welded + " pair(s)");
    }

    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still holds it.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op)
    {
        return setOp(inSolidARef, inSolidBRef, op, false, true, true);
    }

    /// BORROW: `solidRef`: valid during the call.
    private static void debugSolid(PolyhedralBoundedSolid solidRef, String pattern)
    {
        System.out.println("**** DEBUGGING SOLID INFORMATION WRITEN TO FILES " +
            pattern + " ****");
        try {
            File fd = new File(pattern + ".txt");
            FileOutputStream fos = new FileOutputStream(fd);
            BufferedOutputStream bos = new BufferedOutputStream(fos);

            FilePersistenceElement.writeAsciiLine(bos, solidRef.toString());
            bos.close();
        }
        catch ( Exception e ) {
            e.printStackTrace();
        }
    }

    /**
    Following program [MANT1988].15.1.
    */
    /// BORROW: `resRef`: solid of the caller, read or edited in place.
    private static void postProcessResult(
        PolyhedralBoundedSolid resRef,
        boolean maximizeResultFaces)
    {
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(resRef, false);
        PolyhedralBoundedSolidTopologyEditing.compactIds(resRef);
        if ( maximizeResultFaces ) {
            PolyhedralBoundedSolidTopologyEditing.maximizeFaces(resRef);
            _PolyhedralBoundedSolidSetFinisher.triangulateNonPlanarFaces(resRef);
            PolyhedralBoundedSolidTopologyEditing.compactIds(resRef);
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(resRef, false);
    }

    /**
    Result path recorded when the operation is rejected with
    {@link NonManifoldBooleanResultException}.
    */
    public static final String REJECTED_NON_MANIFOLD_PATH =
        "rejected-non-manifold-union";

    /** Parts of the usual reach with which an operation is tried. */
    private static final double[] REACH_FACTORS = { 1.0, 0.1, 0.01 };

    /**
    Name of the path that produced the last setOp result on the calling
    thread: "normal-pipeline" for the [MANT1988] Ch. 15 pipeline, or the name
    of the case that answered instead. Recorded before the
    strict postcondition runs, so it is also available after a strict
    validation failure. Fable5.2Analysis.md Stage A step 4.
    */
    private static final ThreadLocal<String> lastResultPath =
        new ThreadLocal<String>();

    public static String getLastResultPath()
    {
        return lastResultPath.get();
    }

    /**
    Violations of the post-connect invariant found on the last setOp of the
    calling thread that reached connect (empty list: none; null: connect was
    not reached). See {@link #checkConnectInvariant}.
    */
    private static final ThreadLocal<ArrayList<String>>
        lastConnectInvariantViolations = new ThreadLocal<ArrayList<String>>();

    /// BORROW (return): element of `lastConnectInvariantViolations`.
    static ArrayList<String> getLastConnectInvariantViolations()
    {
        return lastConnectInvariantViolations.get();
    }

    /**
    Post-connect invariant ([MANT1988] Sec. 14.7 and 15.7; Fable5.2Analysis.md
    Stage C step 1), checked when connect left no loose ends:
    <ul>
    <li>every null face recorded for finish (sonfa, sonfb) has exactly two
        loops, the two copies of its section curve;</li>
    <li>no other face carries two loops that coincide vertex by vertex. A
        section ring strictly inside a face must leave that face with the
        ring as a hole and the disk as a separate face; two coincident
        loops in one face mean the hole was moved into the disk (B-01).</li>
    </ul>
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: valid during the call.
    private static ArrayList<String> checkConnectInvariant(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        _SetOperationContext ctx)
    {
        ArrayList<String> violations = new ArrayList<String>();

        if ( ctx.getSonfa() == null ) {
            return violations;
        }
        collectNullFaceViolations("A", ctx.getSonfa(), violations);
        collectNullFaceViolations("B", ctx.getSonfb(), violations);
        collectCoincidentLoopViolations("A", inSolidARef, ctx.getSonfa(), violations);
        collectCoincidentLoopViolations("B", inSolidBRef, ctx.getSonfb(), violations);
        return violations;
    }

    private static void collectNullFaceViolations(String label,
        ArrayList<_PolyhedralBoundedSolidFace> nullFaces,
        ArrayList<String> violations)
    {
        int i;

        if ( nullFaces == null ) {
            return;
        }
        for ( i = 0; i < nullFaces.size(); i++ ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace fRef = nullFaces.get(i);
            // A null face collapsed to a single point (only zero-length
            // strut rings, left where the section curve runs straight
            // through a vertex of one face) bounds no section and is
            // discarded by finish; it is not a section-curve face.
            if ( fRef.getBoundariesList().size() != 2 && !isPointLikeFace(fRef) ) {
                violations.add(label + ": null face " + fRef.getId() + " has " +
                    fRef.getBoundariesList().size() + " loops instead of 2");
            }
        }
    }

    /// BORROW: `fRef`: valid during the call.
    private static boolean isPointLikeFace(_PolyhedralBoundedSolidFace fRef)
    {
        Vector3Dd first = null;
        int i;

        for ( i = 0; i < fRef.getBoundariesList().size(); i++ ) {
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge startRef =
                fRef.getBoundariesList().get(i).getBoundaryStartHalfEdge();
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heRef = startRef;
            if ( startRef == null ) {
                continue;
            }
            do {
                Vector3Dd p = heRef.getStartingVertex().getPosition();
                if ( first == null ) {
                    first = p;
                }
                else if ( Vector3Dd.distance(first, p) >
                          numericContext.bigEpsilon() ) {
                    return false;
                }
                heRef = heRef.next();
            } while ( heRef != startRef );
        }
        return true;
    }

    /// BORROW: `solidRef`: valid during the call.
    private static void collectCoincidentLoopViolations(String label,
        PolyhedralBoundedSolid solidRef,
        ArrayList<_PolyhedralBoundedSolidFace> nullFaces,
        ArrayList<String> violations)
    {
        int i;
        int j;
        int k;

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace fRef = solidRef.getPolygonsList().get(i);
            if ( fRef.getBoundariesList().size() < 2 ||
                 (nullFaces != null && nullFaces.contains(fRef)) ) {
                continue;
            }
            for ( j = 0; j < fRef.getBoundariesList().size(); j++ ) {
                for ( k = j + 1; k < fRef.getBoundariesList().size(); k++ ) {
                    if ( loopsCoincide(fRef.getBoundariesList().get(j),
                             fRef.getBoundariesList().get(k)) ) {
                        violations.add(label + ": face " + fRef.getId() +
                            " has coincident loops " + j + " and " + k);
                    }
                }
            }
        }
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    private static boolean loopsCoincide(_PolyhedralBoundedSolidLoop aRef,
        _PolyhedralBoundedSolidLoop bRef)
    {
        int i;
        int j;

        if ( aRef.getHalfEdgesList().size() != bRef.getHalfEdgesList().size() ||
             aRef.getHalfEdgesList().size() < 3 ) {
            return false;
        }
        for ( i = 0; i < aRef.getHalfEdgesList().size(); i++ ) {
            Vector3Dd p = aRef.getHalfEdgesList().get(i).getStartingVertex().getPosition();
            boolean found = false;
            for ( j = 0; j < bRef.getHalfEdgesList().size() && !found; j++ ) {
                found = PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                    p, bRef.getHalfEdgesList().get(j).getStartingVertex().getPosition(),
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
    as small as the usual one are not taken for contacts. Returns a short
    description of the first contact found, or null.
    */
    /// BORROW: `resultRef`: valid during the call.
    static String findNonManifoldContact(PolyhedralBoundedSolid resultRef)
    {
        double tolerance = numericContext.epsilon();
        int nv = resultRef.getVerticesList().size();
        int ne = resultRef.getEdgesList().size();
        int i;
        int j;

        for ( i = 0; i < nv; i++ ) {
            Vector3Dd p = resultRef.getVerticesList().get(i).getPosition();
            for ( j = i + 1; j < nv; j++ ) {
                if ( Vector3Dd.distance(p,
                         resultRef.getVerticesList().get(j).getPosition()) <=
                     tolerance ) {
                    return "vertices " +
                        resultRef.getVerticesList().get(i).getId() + " and " +
                        resultRef.getVerticesList().get(j).getId() +
                        " coincide at " + p;
                }
            }
        }
        for ( i = 0; i < ne; i++ ) {
            /// ARENA: edge of the solid's `edgesList`; released with the solid.
            _PolyhedralBoundedSolidEdge eRef = resultRef.getEdgesList().get(i);
            for ( j = i + 1; j < ne; j++ ) {
                /// ARENA: edge of the solid's `edgesList`; released with the solid.
                _PolyhedralBoundedSolidEdge fRef = resultRef.getEdgesList().get(j);
                if ( sameEndpoints(eRef, fRef) ) {
                    return "edges " + eRef.getId() + " and " + fRef.getId() +
                        " join the same points " +
                        eRef.getRightHalf().getStartingVertex().getPosition() + " - " +
                        eRef.getLeftHalf().getStartingVertex().getPosition();
                }
            }
        }
        return null;
    }

    /// BORROW: `eRef`, `fRef`: valid during the call.
    private static boolean sameEndpoints(_PolyhedralBoundedSolidEdge eRef,
        _PolyhedralBoundedSolidEdge fRef)
    {
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex e1Ref = eRef.getRightHalf().getStartingVertex();
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex e2Ref = eRef.getLeftHalf().getStartingVertex();
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex f1Ref = fRef.getRightHalf().getStartingVertex();
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex f2Ref = fRef.getLeftHalf().getStartingVertex();

        return (e1Ref == f1Ref && e2Ref == f2Ref) || (e1Ref == f2Ref && e2Ref == f1Ref);
    }

    /// OWN: `result`: result of the operation; returned, or released here when it is rejected with
    /// an exception.
    /// OWN (return): the solid of `result`; the caller holds it.
    private static PolyhedralBoundedSolid completeSetOpResult(
        PolyhedralBoundedSolid result,
        String operandADiagnostics,
        String operandBDiagnostics,
        int op,
        String resultPath,
        boolean maximizeResultFaces,
        boolean doStrictValidation)
    {
        lastResultPath.set(resultPath);
        if ( result == null ) {
            throw new SolidOperationFailedException(
                "Boolean operation returned null: op=" +
                operationName(op) + ", path=" + resultPath);
        }
        if ( result.getPolygonsList().size() > 0 ) {
            postProcessResult(result, maximizeResultFaces);
        }
        String contact = findNonManifoldContact(result);
        if ( contact != null ) {
            // Same policy as B-04: pieces of the result that touch only
            // along an edge or at a vertex form a non-manifold solid.
            throw new NonManifoldBooleanResultException(
                operationName(op) + " result is non-manifold (" + contact +
                "); rejected (path=" + resultPath + ")");
        }
        if ( doStrictValidation ) {
            StringBuilder strictMessage = new StringBuilder();
            if ( !PolyhedralBoundedSolidValidationEngine.validateStrict(
                    result, strictMessage) ) {
                PolyhedralBoundedSolidTopologySummary topology =
                    PolyhedralBoundedSolidTopologySummary.from(result);
                throw new InvalidSolidResultException(
                    "Strict boolean result validation failed: op=" +
                    operationName(op) + ", path=" + resultPath +
                    ", operandA=" + operandADiagnostics +
                    ", operandB=" + operandBDiagnostics +
                    ", result=" + cardinalitiesAndBounds(result) +
                    ", " + topology + "\n" + strictMessage);
            }
        }
        return result;
    }

    private static String operationName(int op)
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
        return "UNKNOWN(" + op + ")";
    }

    /// BORROW: `solidRef`: valid during the call.
    private static String cardinalitiesAndBounds(
        PolyhedralBoundedSolid solidRef)
    {
        if ( solidRef == null ) {
            return "null";
        }
        return "{faces=" + solidRef.getPolygonsList().size() +
            ", edges=" + solidRef.getEdgesList().size() +
            ", vertices=" + solidRef.getVerticesList().size() +
            ", bounds=" + java.util.Arrays.toString(solidRef.getMinMax()) +
            "}";
    }

    /**
    Following program [MANT1988].15.1.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still holds it.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op, boolean withDebug)
    {
        return setOp(inSolidARef, inSolidBRef, op, withDebug, true, true);
    }

    /**
    Following program [MANT1988].15.1.
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still holds it.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op,
        boolean withDebug,
        boolean maximizeResultFaces)
    {
        return setOp(inSolidARef, inSolidBRef, op, withDebug,
            maximizeResultFaces, true);
    }

    /**
    Runs a boolean operation with configurable strict B-Rep validation as a
    final result postcondition. Shorter overloads enable it by default.
    *
    * @throws IllegalStateException when {@code doStrictValidation} is true
    *     and the completed result fails strict validation
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still holds it.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        int op,
        boolean withDebug,
        boolean maximizeResultFaces,
        boolean doStrictValidation)
    {
        lastResultPath.set(null);
        lastConnectInvariantViolations.set(null);
        setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(inSolidARef, inSolidBRef));

        if ( withDebug ) {
            System.out.println("= [START OF SETOP REPORT] =================================================================================================================================");
            System.out.println("Dumping debug log for _PolyhedralBoundedSolidSetOperator.setOp.");
            System.out.println("The algorithm structure is:");
            System.out.println("  0. Calculate vertex/face and vertex/vertex crossings.");
            System.out.println("  1. Classify and split for vertex/face cases.");
            System.out.println("  2. Classify and split for vertex/vertex cases.");
            System.out.println("  3. Connect.");
            System.out.println("  4. Finish.");
        }

        //-----------------------------------------------------------------
        String operandADiagnostics;
        String operandBDiagnostics;
        String failurePath = null;
        int i;

        operandADiagnostics = cardinalitiesAndBounds(inSolidARef);
        operandBDiagnostics = cardinalitiesAndBounds(inSolidBRef);

        //-----------------------------------------------------------------
        if ( withDebug ) {
            debugSolid(inSolidARef, "outputA_stage00");
            debugSolid(inSolidBRef, "outputB_stage00");
        }

        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidARef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidBRef);
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(inSolidARef);
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(inSolidBRef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidARef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidBRef);
        // Operand preparation, on the copies this operation owns: edges
        // shorter than the tolerance are collapsed, so that generate does
        // not meet two vertices at one point. Validation, below, only
        // reads (plan-stage11 Phase C).
        weldCoincidentVerticesOfOperand(inSolidARef, "A");
        weldCoincidentVerticesOfOperand(inSolidBRef, "B");
        // Faces of B inside the tolerance band of a parallel face of A are
        // put on its plane, so that every stage below takes the same
        // decision about them (see the aligner).
        Vector3Dd alignment =
            _PolyhedralBoundedSolidSetOperandAligner.align(inSolidARef,
                inSolidBRef);
        if ( alignment != null ) {
            tracePipelineSummary("setOp operand B moved by " + alignment +
                " to align faces inside the tolerance band");
        }
        StringBuilder booleanInputMsg = new StringBuilder();
        boolean validInputs = PolyhedralBoundedSolidValidationEngine
            .validateBooleanInputs(inSolidARef, inSolidBRef, booleanInputMsg);
        if ( !validInputs ) {
            throw new InvalidOperandException(
                "Boolean operands are not valid solids:\n" + booleanInputMsg);
        }
        if ( booleanInputMsg.length() > 0 ) {
            Logger.reportMessage(null, VSDK.DEBUG, "setOp",
                "Boolean input pre-processing:\n" + booleanInputMsg);
        }
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidARef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidBRef);
        updmaxnames(inSolidBRef, inSolidARef);
        if ( withDebug ) {
            debugSolid(inSolidARef, "outputA_stage01");
            debugSolid(inSolidBRef, "outputB_stage01");
        }

        // Generate and classify edit the operands (vertices on edges and
        // faces, null edges), so there is a copy of them for what needs
        // them as they are now.
        /// OWN: used only in this method; released at its end.
        PolyhedralBoundedSolid untouchedA =
            PolyhedralBoundedSolidStructuralCopy.copy(inSolidARef);
        /// OWN: used only in this method; released at its end.
        PolyhedralBoundedSolid untouchedB =
            PolyhedralBoundedSolidStructuralCopy.copy(inSolidBRef);

        // When the operands are almost, but not quite, in contact over some
        // area, a part of its corners can be inside the reach and the rest
        // outside, and no intersection curve agrees with that. Such a
        // contact is settled with a shorter reach.
        PolyhedralBoundedSolidOperationException failure = null;
        for ( i = 0; i < REACH_FACTORS.length; i++ ) {
            try {
                return runPipeline(i == 0 ? inSolidARef :
                        PolyhedralBoundedSolidStructuralCopy.copy(untouchedA),
                    i == 0 ? inSolidBRef :
                        PolyhedralBoundedSolidStructuralCopy.copy(untouchedB),
                    untouchedA, untouchedB, op, REACH_FACTORS[i],
                    operandADiagnostics, operandBDiagnostics, withDebug,
                    maximizeResultFaces, doStrictValidation);
            }
            catch ( PolyhedralBoundedSolidOperationException e ) {
                tracePipelineSummary("setOp failed with the reach factor " +
                    REACH_FACTORS[i] + ": " + e.getMessage());
                if ( failure == null ) {
                    failure = e;
                    failurePath = lastResultPath.get();
                }
            }
        }
        lastResultPath.set(failurePath);
        throw failure;
    }

    /** One attempt, with one reach. It uses up the two operands. */
    /// BORROW: `inSolidARef`, `inSolidBRef`: operand of the caller, used up: only pieces are left
    /// in it; the caller still holds it.
    /// BORROW: `untouchedARef`, `untouchedBRef`: untouched copy owned by `setOp`; valid during the
    /// call.
    /// OWN (return): new solid; the caller holds it.
    private static PolyhedralBoundedSolid runPipeline(
        PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef,
        PolyhedralBoundedSolid untouchedARef,
        PolyhedralBoundedSolid untouchedBRef,
        int op,
        double reachFactor,
        String operandADiagnostics,
        String operandBDiagnostics,
        boolean withDebug,
        boolean maximizeResultFaces,
        boolean doStrictValidation)
    {
        /// OWN: handed to `completeSetOpResult`, returned to the caller.
        PolyhedralBoundedSolid res = new PolyhedralBoundedSolid();
        String resultPath = "normal-pipeline";
        _SetOperationContext ctx = new _SetOperationContext(reachFactor);

        ctx.setSonea(new ArrayList<_PolyhedralBoundedSolidEdge>());
        ctx.setSoneb(new ArrayList<_PolyhedralBoundedSolidEdge>());
        setIdNamespace(new _PolyhedralBoundedSolidIdNamespace(inSolidARef,
            inSolidBRef));
        setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(inSolidARef, inSolidBRef));

        lastResultPath.set(resultPath);
        setOpGenerate(ctx, inSolidARef, inSolidBRef);

        if ( withDebug ) {
            debugSolid(inSolidARef, "outputA_stage02");
            debugSolid(inSolidBRef, "outputB_stage02");
        }

        // Big phases 1 and 2 ([MANT1988] Sec. 15.5 and 15.6)
        try {
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.classify(op,
                inSolidARef, inSolidBRef, ctx);
        }
        catch ( NonManifoldBooleanResultException e ) {
            lastResultPath.set(REJECTED_NON_MANIFOLD_PATH);
            throw e;
        }

        if ( withDebug ) {
            debugSolid(inSolidARef, "outputA_stage03");
            debugSolid(inSolidBRef, "outputB_stage03");
        }

        // [MANT1988] Sec. 15.4: without null edges the surfaces do not cross
        // and there is nothing to connect. The result has whole shells of
        // the operands, or none.
        if ( ctx.getSonea().isEmpty() ) {
            lastResultPath.set("no-intersection-after-classify");
            _PolyhedralBoundedSolidSetFinisher.finishWithoutCurve(
                PolyhedralBoundedSolidStructuralCopy.copy(untouchedARef),
                PolyhedralBoundedSolidStructuralCopy.copy(untouchedBRef), res,
                op);
            if ( op == INTERSECTION && res.getPolygonsList().size() == 0 ) {
                _PolyhedralBoundedSolidSetNonIntersectingClassifier
                    .appendContactLaminae(untouchedARef, untouchedBRef, res);
            }
            return completeSetOpResult(res, operandADiagnostics,
                operandBDiagnostics, op,
                "no-intersection-after-classify", maximizeResultFaces,
                doStrictValidation);
        }

        // Big phase 3 ([MANT1988] Sec. 15.7)
        _PolyhedralBoundedSolidSetNullEdgesConnector.connect(ctx);
        lastConnectInvariantViolations.set(
            checkConnectInvariant(inSolidARef, inSolidBRef, ctx));

        if ( withDebug ) {
            debugSolid(inSolidARef, "outputA_stage05");
            debugSolid(inSolidBRef, "outputB_stage05");
        }

        // [MANT1988] Sec. 15.8: finish builds the result from the null
        // faces. Every answer comes from this pipeline; there is no
        // shape-specific fallback behind it.
        _PolyhedralBoundedSolidSetFinisher.finish(inSolidARef, inSolidBRef,
            untouchedARef, untouchedBRef, res, op, ctx);

        if ( withDebug ) {
            debugSolid(inSolidARef, "outputA_stage06");
            debugSolid(inSolidBRef, "outputB_stage06");
            debugSolid(res, "outputR_stage06");
        }

        res = completeSetOpResult(res, operandADiagnostics,
            operandBDiagnostics, op, resultPath, maximizeResultFaces,
            doStrictValidation);

        if ( withDebug ) {
            debugSolid(res, "outputR_stage07");
        }

        if ( withDebug ) {
            System.out.println("= [END OF SETOP REPORT] ===================================================================================================================================");
        }

        return res;
    }
}
