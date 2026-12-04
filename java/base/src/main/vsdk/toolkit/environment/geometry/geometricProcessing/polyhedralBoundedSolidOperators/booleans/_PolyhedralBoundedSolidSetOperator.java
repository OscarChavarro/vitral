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
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
import vsdk.toolkit.io.PersistenceElement;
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
    @FunctionalInterface
    public interface DebugSolidExporter {
        void export(PolyhedralBoundedSolid solid, String pattern) throws Exception;
    }

    /**
    Optional callback used to export internal state in graphical form.
    */
    private static DebugSolidExporter debugSolidExporter = null;

    public static void setDebugSolidExporter(DebugSolidExporter exporter)
    {
        debugSolidExporter = exporter;
    }


    /**
    Procedure `updmaxnames` functionality is described on section
    [MANT1988].15.4. This method increments the face and vertex
    identifiers of `solidToUpdate` so that they do not overlap with
    `referenceSolid` identifiers.
    */
    public static void updmaxnames(PolyhedralBoundedSolid solidToUpdate,
                                   PolyhedralBoundedSolid referenceSolid)
    {
        _PolyhedralBoundedSolidIdNamespace.updmaxnames(
            solidToUpdate, referenceSolid);
    }

    /**
    Initial vertex intersection detector for the set operations algorithm
    (big phase 0).
    Following program [MANT1988].15.2.
    */
    private static void setOpGenerate(_SetOperationContext ctx,
                                      PolyhedralBoundedSolid inSolidA,
                                      PolyhedralBoundedSolid inSolidB)
    {
        _PolyhedralBoundedSolidSetIntersector.GenerationResult generation;

        generation = _PolyhedralBoundedSolidSetIntersector.setOpGenerate(
            inSolidA, inSolidB, ctx.reachFactor);
        ctx.sonvv = generation.sonvv();
        ctx.sonva = generation.sonva();
        ctx.sonvb = generation.sonvb();
    }

    private static void weldCoincidentVerticesOfOperand(
        PolyhedralBoundedSolid solid, String name)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext context =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solid);

        if ( PolyhedralBoundedSolidGeometricValidator
                .validateNoCoincidentVertices(solid, context,
                    new StringBuilder()) ) {
            return;
        }
        int welded = PolyhedralBoundedSolidTopologyEditing
            .weldCoincidentVertices(solid, context);
        tracePipelineSummary("setOp operand " + name +
            " had coincident vertices; welded " + welded + " pair(s)");
    }

    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidA,
        PolyhedralBoundedSolid inSolidB,
        int op)
    {
        return setOp(inSolidA, inSolidB, op, false, true, true);
    }

    private static void debugSolid(PolyhedralBoundedSolid solid, String pattern)
    {
        System.out.println("**** DEBUGGING SOLID INFORMATION WRITEN TO FILES " +
            pattern + " ****");
        try {
            File fd = new File(pattern + ".txt");
            FileOutputStream fos = new FileOutputStream(fd);
            BufferedOutputStream bos = new BufferedOutputStream(fos);

            if ( debugSolidExporter != null ) {
                debugSolidExporter.export(solid, pattern);
            }

            PersistenceElement.writeAsciiLine(bos, solid.toString());
            bos.close();
        }
        catch ( Exception e ) {
            e.printStackTrace();
        }
    }

    /**
    Following program [MANT1988].15.1.
    */
    private static void postProcessResult(
        PolyhedralBoundedSolid res,
        boolean maximizeResultFaces)
    {
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(res);
        PolyhedralBoundedSolidTopologyEditing.compactIds(res);
        if ( maximizeResultFaces ) {
            PolyhedralBoundedSolidTopologyEditing.maximizeFaces(res);
            _PolyhedralBoundedSolidSetFinisher.triangulateNonPlanarFaces(res);
            PolyhedralBoundedSolidTopologyEditing.compactIds(res);
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(res);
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
    private static ArrayList<String> checkConnectInvariant(
        PolyhedralBoundedSolid inSolidA,
        PolyhedralBoundedSolid inSolidB,
        _SetOperationContext ctx)
    {
        ArrayList<String> violations = new ArrayList<String>();

        if ( ctx.sonfa == null ) {
            return violations;
        }
        collectNullFaceViolations("A", ctx.sonfa, violations);
        collectNullFaceViolations("B", ctx.sonfb, violations);
        collectCoincidentLoopViolations("A", inSolidA, ctx.sonfa, violations);
        collectCoincidentLoopViolations("B", inSolidB, ctx.sonfb, violations);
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
            _PolyhedralBoundedSolidFace f = nullFaces.get(i);
            // A null face collapsed to a single point (only zero-length
            // strut rings, left where the section curve runs straight
            // through a vertex of one face) bounds no section and is
            // discarded by finish; it is not a section-curve face.
            if ( f.boundariesList.size() != 2 && !isPointLikeFace(f) ) {
                violations.add(label + ": null face " + f.id + " has " +
                    f.boundariesList.size() + " loops instead of 2");
            }
        }
    }

    private static boolean isPointLikeFace(_PolyhedralBoundedSolidFace f)
    {
        Vector3Dd first = null;
        int i;

        for ( i = 0; i < f.boundariesList.size(); i++ ) {
            _PolyhedralBoundedSolidHalfEdge start =
                f.boundariesList.get(i).boundaryStartHalfEdge;
            _PolyhedralBoundedSolidHalfEdge he = start;
            if ( start == null ) {
                continue;
            }
            do {
                Vector3Dd p = he.startingVertex.position;
                if ( first == null ) {
                    first = p;
                }
                else if ( Vector3Dd.distance(first, p) >
                          numericContext.bigEpsilon() ) {
                    return false;
                }
                he = he.next();
            } while ( he != start );
        }
        return true;
    }

    private static void collectCoincidentLoopViolations(String label,
        PolyhedralBoundedSolid solid,
        ArrayList<_PolyhedralBoundedSolidFace> nullFaces,
        ArrayList<String> violations)
    {
        int i;
        int j;
        int k;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace f = solid.getPolygonsList().get(i);
            if ( f.boundariesList.size() < 2 ||
                 (nullFaces != null && nullFaces.contains(f)) ) {
                continue;
            }
            for ( j = 0; j < f.boundariesList.size(); j++ ) {
                for ( k = j + 1; k < f.boundariesList.size(); k++ ) {
                    if ( loopsCoincide(f.boundariesList.get(j),
                             f.boundariesList.get(k)) ) {
                        violations.add(label + ": face " + f.id +
                            " has coincident loops " + j + " and " + k);
                    }
                }
            }
        }
    }

    private static boolean loopsCoincide(_PolyhedralBoundedSolidLoop a,
        _PolyhedralBoundedSolidLoop b)
    {
        int i;
        int j;

        if ( a.halfEdgesList.size() != b.halfEdgesList.size() ||
             a.halfEdgesList.size() < 3 ) {
            return false;
        }
        for ( i = 0; i < a.halfEdgesList.size(); i++ ) {
            Vector3Dd p = a.halfEdgesList.get(i).startingVertex.position;
            boolean found = false;
            for ( j = 0; j < b.halfEdgesList.size() && !found; j++ ) {
                found = PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                    p, b.halfEdgesList.get(j).startingVertex.position,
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
    static String findNonManifoldContact(PolyhedralBoundedSolid result)
    {
        double tolerance = numericContext.epsilon();
        int nv = result.getVerticesList().size();
        int ne = result.getEdgesList().size();
        int i;
        int j;

        for ( i = 0; i < nv; i++ ) {
            Vector3Dd p = result.getVerticesList().get(i).position;
            for ( j = i + 1; j < nv; j++ ) {
                if ( Vector3Dd.distance(p,
                         result.getVerticesList().get(j).position) <=
                     tolerance ) {
                    return "vertices " +
                        result.getVerticesList().get(i).id + " and " +
                        result.getVerticesList().get(j).id +
                        " coincide at " + p;
                }
            }
        }
        for ( i = 0; i < ne; i++ ) {
            _PolyhedralBoundedSolidEdge e = result.getEdgesList().get(i);
            for ( j = i + 1; j < ne; j++ ) {
                _PolyhedralBoundedSolidEdge f = result.getEdgesList().get(j);
                if ( sameEndpoints(e, f) ) {
                    return "edges " + e.id + " and " + f.id +
                        " join the same points " +
                        e.rightHalf.startingVertex.position + " - " +
                        e.leftHalf.startingVertex.position;
                }
            }
        }
        return null;
    }

    private static boolean sameEndpoints(_PolyhedralBoundedSolidEdge e,
        _PolyhedralBoundedSolidEdge f)
    {
        _PolyhedralBoundedSolidVertex e1 = e.rightHalf.startingVertex;
        _PolyhedralBoundedSolidVertex e2 = e.leftHalf.startingVertex;
        _PolyhedralBoundedSolidVertex f1 = f.rightHalf.startingVertex;
        _PolyhedralBoundedSolidVertex f2 = f.leftHalf.startingVertex;

        return (e1 == f1 && e2 == f2) || (e1 == f2 && e2 == f1);
    }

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

    private static String cardinalitiesAndBounds(
        PolyhedralBoundedSolid solid)
    {
        if ( solid == null ) {
            return "null";
        }
        return "{faces=" + solid.getPolygonsList().size() +
            ", edges=" + solid.getEdgesList().size() +
            ", vertices=" + solid.getVerticesList().size() +
            ", bounds=" + java.util.Arrays.toString(solid.getMinMax()) +
            "}";
    }

    /**
    Following program [MANT1988].15.1.
    */
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidA,
        PolyhedralBoundedSolid inSolidB,
        int op, boolean withDebug)
    {
        return setOp(inSolidA, inSolidB, op, withDebug, true, true);
    }

    /**
    Following program [MANT1988].15.1.
    */
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidA,
        PolyhedralBoundedSolid inSolidB,
        int op,
        boolean withDebug,
        boolean maximizeResultFaces)
    {
        return setOp(inSolidA, inSolidB, op, withDebug,
            maximizeResultFaces, true);
    }

    /**
    Runs a boolean operation with configurable strict B-Rep validation as a
    final result postcondition. Shorter overloads enable it by default.
    *
    * @throws IllegalStateException when {@code doStrictValidation} is true
    *     and the completed result fails strict validation
    */
    public static PolyhedralBoundedSolid setOp(
        PolyhedralBoundedSolid inSolidA,
        PolyhedralBoundedSolid inSolidB,
        int op,
        boolean withDebug,
        boolean maximizeResultFaces,
        boolean doStrictValidation)
    {
        lastResultPath.set(null);
        lastConnectInvariantViolations.set(null);
        setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(inSolidA, inSolidB));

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

        operandADiagnostics = cardinalitiesAndBounds(inSolidA);
        operandBDiagnostics = cardinalitiesAndBounds(inSolidB);

        //-----------------------------------------------------------------
        if ( withDebug ) {
            debugSolid(inSolidA, "outputA_stage00");
            debugSolid(inSolidB, "outputB_stage00");
        }

        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidA);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidB);
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(inSolidA);
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(inSolidB);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidA);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidB);
        // Operand preparation, on the copies this operation owns: edges
        // shorter than the tolerance are collapsed, so that generate does
        // not meet two vertices at one point. Validation, below, only
        // reads (plan-stage11 Phase C).
        weldCoincidentVerticesOfOperand(inSolidA, "A");
        weldCoincidentVerticesOfOperand(inSolidB, "B");
        // Faces of B inside the tolerance band of a parallel face of A are
        // put on its plane, so that every stage below takes the same
        // decision about them (see the aligner).
        Vector3Dd alignment =
            _PolyhedralBoundedSolidSetOperandAligner.align(inSolidA,
                inSolidB);
        if ( alignment != null ) {
            tracePipelineSummary("setOp operand B moved by " + alignment +
                " to align faces inside the tolerance band");
        }
        StringBuilder booleanInputMsg = new StringBuilder();
        boolean validInputs = PolyhedralBoundedSolidValidationEngine
            .validateBooleanInputs(inSolidA, inSolidB, booleanInputMsg);
        if ( !validInputs ) {
            throw new InvalidOperandException(
                "Boolean operands are not valid solids:\n" + booleanInputMsg);
        }
        if ( booleanInputMsg.length() > 0 ) {
            Logger.reportMessage(null, VSDK.DEBUG, "setOp",
                "Boolean input pre-processing:\n" + booleanInputMsg);
        }
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidA);
        PolyhedralBoundedSolidTopologyEditing.compactIds(inSolidB);
        updmaxnames(inSolidB, inSolidA);
        if ( withDebug ) {
            debugSolid(inSolidA, "outputA_stage01");
            debugSolid(inSolidB, "outputB_stage01");
        }

        // Generate and classify edit the operands (vertices on edges and
        // faces, null edges), so there is a copy of them for what needs
        // them as they are now.
        PolyhedralBoundedSolid untouchedA =
            PolyhedralBoundedSolidStructuralCopy.copy(inSolidA);
        PolyhedralBoundedSolid untouchedB =
            PolyhedralBoundedSolidStructuralCopy.copy(inSolidB);

        // When the operands are almost, but not quite, in contact over some
        // area, a part of its corners can be inside the reach and the rest
        // outside, and no intersection curve agrees with that. Such a
        // contact is settled with a shorter reach.
        PolyhedralBoundedSolidOperationException failure = null;
        for ( i = 0; i < REACH_FACTORS.length; i++ ) {
            try {
                return runPipeline(i == 0 ? inSolidA :
                        PolyhedralBoundedSolidStructuralCopy.copy(untouchedA),
                    i == 0 ? inSolidB :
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
    private static PolyhedralBoundedSolid runPipeline(
        PolyhedralBoundedSolid inSolidA,
        PolyhedralBoundedSolid inSolidB,
        PolyhedralBoundedSolid untouchedA,
        PolyhedralBoundedSolid untouchedB,
        int op,
        double reachFactor,
        String operandADiagnostics,
        String operandBDiagnostics,
        boolean withDebug,
        boolean maximizeResultFaces,
        boolean doStrictValidation)
    {
        PolyhedralBoundedSolid res = new PolyhedralBoundedSolid();
        String resultPath = "normal-pipeline";
        _SetOperationContext ctx = new _SetOperationContext(reachFactor);

        ctx.sonea = new ArrayList<_PolyhedralBoundedSolidEdge>();
        ctx.soneb = new ArrayList<_PolyhedralBoundedSolidEdge>();
        setIdNamespace(new _PolyhedralBoundedSolidIdNamespace(inSolidA,
            inSolidB));
        setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(inSolidA, inSolidB));

        lastResultPath.set(resultPath);
        setOpGenerate(ctx, inSolidA, inSolidB);

        if ( withDebug ) {
            debugSolid(inSolidA, "outputA_stage02");
            debugSolid(inSolidB, "outputB_stage02");
        }

        // Big phases 1 and 2 ([MANT1988] Sec. 15.5 and 15.6)
        try {
            _PolyhedralBoundedSolidSetNeighborhoodClassifier.classify(op,
                inSolidA, inSolidB, ctx);
        }
        catch ( NonManifoldBooleanResultException e ) {
            lastResultPath.set(REJECTED_NON_MANIFOLD_PATH);
            throw e;
        }

        if ( withDebug ) {
            debugSolid(inSolidA, "outputA_stage03");
            debugSolid(inSolidB, "outputB_stage03");
        }

        // [MANT1988] Sec. 15.4: without null edges the surfaces do not cross
        // and there is nothing to connect. The result has whole shells of
        // the operands, or none.
        if ( ctx.sonea.isEmpty() ) {
            lastResultPath.set("no-intersection-after-classify");
            _PolyhedralBoundedSolidSetFinisher.finishWithoutCurve(
                PolyhedralBoundedSolidStructuralCopy.copy(untouchedA),
                PolyhedralBoundedSolidStructuralCopy.copy(untouchedB), res,
                op);
            if ( op == INTERSECTION && res.getPolygonsList().size() == 0 ) {
                _PolyhedralBoundedSolidSetNonIntersectingClassifier
                    .appendContactLaminae(untouchedA, untouchedB, res);
            }
            return completeSetOpResult(res, operandADiagnostics,
                operandBDiagnostics, op,
                "no-intersection-after-classify", maximizeResultFaces,
                doStrictValidation);
        }

        // Big phase 3 ([MANT1988] Sec. 15.7)
        _PolyhedralBoundedSolidSetNullEdgesConnector.connect(ctx);
        lastConnectInvariantViolations.set(
            checkConnectInvariant(inSolidA, inSolidB, ctx));

        if ( withDebug ) {
            debugSolid(inSolidA, "outputA_stage05");
            debugSolid(inSolidB, "outputB_stage05");
        }

        // [MANT1988] Sec. 15.8: finish builds the result from the null
        // faces. Every answer comes from this pipeline; there is no
        // shape-specific fallback behind it.
        _PolyhedralBoundedSolidSetFinisher.finish(inSolidA, inSolidB,
            untouchedA, untouchedB, res, op, ctx);

        if ( withDebug ) {
            debugSolid(inSolidA, "outputA_stage06");
            debugSolid(inSolidB, "outputB_stage06");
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
