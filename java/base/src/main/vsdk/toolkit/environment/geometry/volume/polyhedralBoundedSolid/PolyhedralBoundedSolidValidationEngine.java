//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.ArrayList;
import java.util.concurrent.atomic.AtomicLong;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
Orchestrates validation passes that preserve the half-edge representation of
[MANT1988].10 and the geometric consistency conditions used by chapters
[MANT1988].13 and [MANT1988].15.
*/
public class PolyhedralBoundedSolidValidationEngine
{
    private static final AtomicLong strictValidationInvocationCount =
        new AtomicLong();

    private PolyhedralBoundedSolidValidationEngine()
    {
    }

    /**
    Runs a lightweight validation pass aimed at intermediate models that still
    need to respect the face/loop/half-edge structure of [MANT1988].10.2.1 and
    the planar-face assumptions of [MANT1988].13.1.
    @param solidRef solid to validate; its validation state is updated
    @param acceptingFacesWithoutArea true to accept faces whose area is
    below `PolyhedralBoundedSolidGeometricValidator.collapsedFaceAreaThreshold`
    without a containing plane: the faces of wires and of isolated vertices
    (`PolylineSet`, `PointCloud`), as viewers and editors such as
    SceneEditorApplication and PolyhedralBoundedSolidExample show them.
    False where the solid must be a planar-faced model, as for the set
    operations, the splitter, the constructions and the STL and STEP files
    @return true when the solid is valid
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateIntermediate(PolyhedralBoundedSolid solidRef,
        boolean acceptingFacesWithoutArea)
    {
        StringBuilder msg = new StringBuilder();
        boolean ok = true;
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);

        ArrayList<_PolyhedralBoundedSolidValidationStrategy> strategies =
            new ArrayList<_PolyhedralBoundedSolidValidationStrategy>();
        strategies.add(new _GeometricPlanarityStrategy(acceptingFacesWithoutArea));
        strategies.add(new _TopologicalIntegrityStrategy());

        int i;
        for ( i = 0; i < strategies.size(); i++ ) {
            if ( !strategies.get(i).validate(solidRef, numericContext, msg) ) {
                ok = false;
                break;
            }
        }
        solidRef.setValidationState(ok);
        if ( !ok ) {
            Logger.reportMessage(solidRef, VSDK.WARNING, "validateIntermediate",
                "Solid validation test failed!:\n" + msg.toString());
        }
        return ok;
    }

    /**
    Validates both operands of a boolean operation before the pipeline
    starts: validateIntermediate on each solid, no coincident vertices, and
    unique face and vertex ids. Returns true only when both solids pass all
    checks; the reasons go to `msg`.

    <p>It only reads. Until plan-stage11 Phase C it welded the coincident
    vertices it found and validated again, so validating could change the
    operands. The set operator now prepares its own copies of the operands
    before calling this (see
    {@link PolyhedralBoundedSolidTopologyEditing#weldCoincidentVertices}).</p>
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    public static boolean validateBooleanInputs(
        PolyhedralBoundedSolid solidARef,
        PolyhedralBoundedSolid solidBRef,
        StringBuilder msg)
    {
        boolean ok = true;

        if ( !validateIntermediate(solidARef, false) ) {
            msg.append("solidA failed validateIntermediate\n");
            ok = false;
        }
        if ( !validateIntermediate(solidBRef, false) ) {
            msg.append("solidB failed validateIntermediate\n");
            ok = false;
        }
        if ( !ok ) {
            return false;
        }
        ok &= validateBooleanInput("solidA", solidARef, msg);
        ok &= validateBooleanInput("solidB", solidBRef, msg);
        return ok;
    }

    /// BORROW: `solidRef`: valid during the call.
    private static boolean validateBooleanInput(String name,
        PolyhedralBoundedSolid solidRef, StringBuilder msg)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext context =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        StringBuilder sub = new StringBuilder();
        boolean ok = true;

        if ( !PolyhedralBoundedSolidGeometricValidator
                .validateNoCoincidentVertices(solidRef, context, sub) ) {
            msg.append(name).append(" has coincident vertices:\n")
               .append(sub);
            ok = false;
        }
        sub.setLength(0);
        if ( !PolyhedralBoundedSolidGeometricValidator
                .validateUniqueFaceAndVertexIds(solidRef, sub) ) {
            msg.append(name).append(" has ID violations:\n").append(sub);
            ok = false;
        }
        return ok;
    }

    /**
    Runs a stricter validation pass that additionally enforces the non-self-
    intersection expectations stated for valid boundary models in
    [MANT1988].15.2.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateStrict(PolyhedralBoundedSolid solidRef)
    {
        StringBuilder msg = new StringBuilder();
        return validateStrict(solidRef, msg);
    }

    /**
    Runs strict validation and appends actionable failure detail to
    {@code msg}. This overload is intended for callers that must turn strict
    validation into a postcondition exception instead of relying on log
    output.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateStrict(
        PolyhedralBoundedSolid solidRef,
        StringBuilder msg)
    {
        strictValidationInvocationCount.incrementAndGet();
        boolean ok = true;
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);

        ArrayList<_PolyhedralBoundedSolidValidationStrategy> strategies =
            new ArrayList<_PolyhedralBoundedSolidValidationStrategy>();
        strategies.add(new _GeometricPlanarityStrategy(false));
        strategies.add(new _TopologicalIntegrityStrategy());
        strategies.add(new _GeometricStrictLoopsStrategy());
        strategies.add(new _GeometricCollapsedLaminaStrategy());
        strategies.add(new _GeometricStrictFaceIntersectionsStrategy());

        int i;
        for ( i = 0; i < strategies.size(); i++ ) {
            if ( !strategies.get(i).validate(solidRef, numericContext, msg) ) {
                ok = false;
                break;
            }
        }
        if ( ok ) {
            PolyhedralBoundedSolidTopologySummary topology =
                PolyhedralBoundedSolidTopologySummary.from(solidRef);
            if ( topology.hasUniversalContradiction() ) {
                msg.append("  - Global topology contradiction: ")
                    .append(topology).append('\n');
                ok = false;
            }
        }

        solidRef.setValidationState(ok);
        if ( !ok ) {
            Logger.reportMessage(solidRef, VSDK.WARNING, "validateStrict",
                "Solid validation test failed!:\n" + msg.toString());
        }
        return ok;
    }

    /**
    Diagnostic counter used to verify that default boolean calls do not enter
    the strict face-pair scan or allocate its topology summary.
    */
    public static long getStrictValidationInvocationCount()
    {
        return strictValidationInvocationCount.get();
    }

    /**
    Resets the strict-validation diagnostic counter.
    */
    public static void resetStrictValidationInvocationCount()
    {
        strictValidationInvocationCount.set(0L);
    }

    /**
    Decides whether two solids represent the same geometric set within
    tolerance — i.e., every vertex in one has a coincident counterpart
    in the other and their topological cardinality matches.

    <p>Used by {@code setOp} to detect the degenerate case
    {@code A op A_clone}, which Mäntylä 1988 does not specify
    explicitly. Without this preflight, the classifier marks every
    face of both solids as "inside the other", and UNION/INTERSECTION
    collapse to ∅ — violating the algebraic identities
    {@code A∪A = A}, {@code A∩A = A}.</p>

    <p>The check is intentionally conservative: it requires same
    cardinality of vertices/edges/faces AND a pairwise coincidence on
    vertex positions within {@code tolerance}. False positives are
    impossible at this granularity (cardinality plus exact-position
    match), and false negatives are acceptable (the pipeline simply
    runs the regular path, which may or may not produce the expected
    output).</p>

    @param aRef first operand
    @param bRef second operand
    @param tolerance vertex coincidence epsilon (typically the bigEpsilon
        of either operand's {@code ToleranceContext})
    @return {@code true} if the two solids are interchangeable as boolean
        operands
     */
    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean areGeometricallyIdentical(
        PolyhedralBoundedSolid aRef,
        PolyhedralBoundedSolid bRef,
        double tolerance)
    {
        if ( aRef == null || bRef == null ) {
            return false;
        }
        if ( aRef.getVerticesList().size() != bRef.getVerticesList().size() ) {
            return false;
        }
        if ( aRef.getEdgesList().size() != bRef.getEdgesList().size() ) {
            return false;
        }
        if ( aRef.getPolygonsList().size() != bRef.getPolygonsList().size() ) {
            return false;
        }
        /// OWN: used only in this method; released at its end.
        double[] ma = aRef.getMinMax();
        /// OWN: used only in this method; released at its end.
        double[] mb = bRef.getMinMax();
        for ( int i = 0; i < 6; i++ ) {
            if ( Math.abs(ma[i] - mb[i]) > tolerance ) {
                return false;
            }
        }
        // Pairwise vertex coincidence: every vertex in A has at least
        // one matching counterpart in B (and by cardinality this implies
        // a bijection). O(n²) on vertex count.
        int n = aRef.getVerticesList().size();
        boolean[] matched = new boolean[n];
        for ( int i = 0; i < n; i++ ) {
            vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd pa =
                aRef.getVerticesList().get(i).getPosition();
            boolean found = false;
            for ( int j = 0; j < n; j++ ) {
                if ( matched[j] ) continue;
                vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd pb =
                    bRef.getVerticesList().get(j).getPosition();
                if ( Math.abs(pa.x() - pb.x()) <= tolerance
                     && Math.abs(pa.y() - pb.y()) <= tolerance
                     && Math.abs(pa.z() - pb.z()) <= tolerance ) {
                    matched[j] = true;
                    found = true;
                    break;
                }
            }
            if ( !found ) return false;
        }
        return true;
    }
}
