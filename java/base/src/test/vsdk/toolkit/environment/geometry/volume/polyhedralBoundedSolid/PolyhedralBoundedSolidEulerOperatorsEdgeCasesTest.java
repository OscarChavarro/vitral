package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatCode;

/**
Edge cases of the low-level Euler operators that the main operator suite
(PolyhedralBoundedSolidEulerOperatorsTest) does not reach: empty-loop
special cases, inverse round trips that are continued afterwards, and
back-pointer integrity (vertex -> emanating half-edge).

<p>Traceability: [MANT1988] Ch. 11.2.2 (addhe/delhe special cases for the
edge-less half-edge of an empty loop), Programs 11.6-11.8, Problems 11.3
and 11.4, and the lkemr text of Section 11.3.4 ("the special cases that one
or both of the resulting loops are empty"). Cases marked "hidden defect"
were found by the Fable 5.2 kernel analysis
(doc/polyhedralBoundedSolidDevelopment/Fable5.2Analysis.md, defects E-01 to
E-06) and stay disabled until the production fix lands.</p>
 */
class PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest
{
    /**
    Defect (fixed) E-01: mvfs -> lmev (strut) -> lkev returns to the skeletal
    count, but the loop's half-edge list is left with a stale head node
    (list defect L-01). The next lmev on the same vertex then yields a
    two-half-edge loop whose next() chain does not visit both half-edges.
    */
    @Test
    void given_strutKilledBackToSkeleton_when_newStrutIsAdded_then_loopTraversalVisitsBothHalfEdges()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSkeletalSolid();
        _PolyhedralBoundedSolidLoop loop =
            solid.findFace(1).getBoundariesList().get(0);
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2,
            new Vector3Dd(1.0, 0.0, 0.0));
        _PolyhedralBoundedSolidHalfEdge back = loop.halfEdgeVertices(2, 1);
        PolyhedralBoundedSolidEulerOperators.lkev(solid, back,
            back.mirrorHalfEdge());

        // Action
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 3,
            new Vector3Dd(0.0, 1.0, 0.0));

        // Assert
        _PolyhedralBoundedSolidHalfEdge first = loop.getHalfEdgesList().get(0);
        _PolyhedralBoundedSolidHalfEdge second = loop.getHalfEdgesList().get(1);

        assertThat(loop.getHalfEdgesList().size()).isEqualTo(2);
        assertThat(first.next()).isSameAs(second);
        assertThat(second.next()).isSameAs(first);
        assertThat(first.previous()).isSameAs(second);
        assertThat(second.previous()).isSameAs(first);
    }

    /**
    Defect (fixed) E-02: the lkemr documentation (after [MANT1988] Sec.
    11.3.4) says the arguments can be swapped to choose which component
    stays as the outer loop. With the arguments swapped so that the outer
    component collapses to a single vertex, the operator raises the fatal
    "Case B Should not happen!" instead of leaving an empty (edge-less) loop.
    */
    @Test
    void given_strutInsideFace_when_lkemrArgumentsAreSwapped_then_outerLoopBecomesLoneVertex()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSquareLaminaWithStrut();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        int edgeCount = solid.getEdgesList().size();

        // Action / Assert
        assertThatCode(() -> PolyhedralBoundedSolidEulerOperators.lkemr(
            solid, face.findHalfEdge(5, 1), face.findHalfEdge(1, 5)))
            .doesNotThrowAnyException();

        // Assert
        assertThat(solid.getEdgesList().size()).isEqualTo(edgeCount - 1);
        assertThat(face.getBoundariesList().size()).isEqualTo(2);
        assertThat(loopSizes(face)).containsExactlyInAnyOrder(1, 4);
    }

    /**
    Defect (fixed) E-03: lkemr leaves the vertex of a single-vertex ring with
    a null emanating half-edge, and the inverse lmekr does not restore it,
    so lkemr -> lmekr is not an identity on the vertex back-pointers. Any
    later pass that treats "null emanating half-edge" as "orphan vertex"
    (e.g. remakeEmanatingHalfedgesReferences) will delete a live vertex.
    */
    @Test
    void given_loneVertexRing_when_lmekrReconnectsIt_then_everyVertexHasALiveEmanatingHalfEdge()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSquareLaminaWithStrut();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        PolyhedralBoundedSolidEulerOperators.lkemr(solid,
            face.findHalfEdge(1, 5), face.findHalfEdge(5, 1));

        PolyhedralBoundedSolidEulerOperators.lmekr(solid,
            face.getBoundariesList().get(0).halfEdgeVertices(1, 2),
            face.getBoundariesList().get(1).getBoundaryStartHalfEdge());

        // Action
        String brokenReferences = describeBrokenEmanatingReferences(solid);

        // Assert
        assertThat(face.getBoundariesList().size()).isEqualTo(1);
        assertThat(brokenReferences).isEmpty();
    }

    /**
    Defect (fixed) E-04: lmef(he, he) is documented (after Program 11.7) as
    creating a "circular" face with one edge. The container-based port
    inserts both new half-edges in the old loop and returns a face whose
    loop is empty.
    */
    @Test
    void given_sameHalfEdgeTwice_when_lmef_then_newFaceOwnsASingleSelfLoopEdge()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSquareLaminaWithStrut();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);
        _PolyhedralBoundedSolidHalfEdge he = face.findHalfEdge(2);
        int oldLoopSize = face.getBoundariesList().get(0).getHalfEdgesList().size();

        // Action
        _PolyhedralBoundedSolidFace newFace =
            PolyhedralBoundedSolidEulerOperators.lmef(solid, he, he, 9);

        // Assert
        _PolyhedralBoundedSolidLoop newLoop = newFace.getBoundariesList().get(0);

        assertThat(newFace).isNotNull();
        assertThat(newLoop.getHalfEdgesList().size()).isEqualTo(1);
        assertThat(newLoop.getBoundaryStartHalfEdge().getParentLoop())
            .isSameAs(newLoop);
        assertThat(face.getBoundariesList().get(0).getHalfEdgesList().size())
            .isEqualTo(oldLoopSize + 1);
    }

    /**
    Defect (fixed) E-05: after lkev removes a strut from a box face, the
    surviving vertex keeps an emanating half-edge that was unlisted from
    its loop (dangling back-pointer). validateIntermediate still reports
    the solid as valid, so the validator has a matching gap.
    */
    @Test
    void given_boxWithStrut_when_lkevRemovesStrut_then_everyVertexHasALiveEmanatingHalfEdge()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidHalfEdge he =
            face.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        int baseVertexId = he.getStartingVertex().getId();
        PolyhedralBoundedSolidEulerOperators.lmev(solid, he, he, 99,
            new Vector3Dd(0.0, 0.0, -0.5));

        // Action
        String firstBrokenReferences = describeBrokenEmanatingReferences(solid);

        PolyhedralBoundedSolidEulerOperators.lkev(solid,
            face.findHalfEdge(99, baseVertexId),
            face.findHalfEdge(baseVertexId, 99));

        // Assert
        assertThat(firstBrokenReferences).isEmpty();

        assertThat(solid.getVerticesList().size()).isEqualTo(8);
        assertThat(solid.getEdgesList().size()).isEqualTo(12);

        // Action
        String secondBrokenReferences = describeBrokenEmanatingReferences(solid);

        // Assert
        assertThat(secondBrokenReferences).isEmpty();
    }

    /**
    Defect (fixed) E-06: lmef does not check its precondition
    he1.parentLoop == he2.parentLoop ([MANT1988] Sec. 11.3.3). With
    half-edges from two different faces it silently migrates a whole loop,
    returns a non-null face and leaves the solid invalid. A rejected call
    must leave the solid untouched.
    */
    @Test
    void given_halfEdgesFromDifferentLoops_when_lmef_then_operationIsRejectedWithoutSideEffects()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidHalfEdge he1 = solid.getPolygonsList().get(0)
            .getBoundariesList().get(0).getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge he2 = solid.getPolygonsList().get(1)
            .getBoundariesList().get(0).getBoundaryStartHalfEdge();

        // Action
        _PolyhedralBoundedSolidFace newFace =
            PolyhedralBoundedSolidEulerOperators.lmef(solid, he1, he2, 50);

        // Assert
        assertThat(newFace).isNull();
        assertThat(solid.getPolygonsList().size()).isEqualTo(6);
        assertThat(solid.getEdgesList().size()).isEqualTo(12);
        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isTrue();
    }

    /**
    Control case (passes today): the documented default orientation of
    lkemr, where the ring collapses to a single vertex.
    */
    @Test
    void given_strutInsideFace_when_lkemr_then_ringIsALoneVertexWithoutEdge()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createSquareLaminaWithStrut();
        _PolyhedralBoundedSolidFace face = solid.findFace(1);

        // Action
        PolyhedralBoundedSolidEulerOperators.lkemr(solid,
            face.findHalfEdge(1, 5), face.findHalfEdge(5, 1));

        // Assert
        _PolyhedralBoundedSolidLoop ring = face.getBoundariesList().get(1);

        assertThat(face.getBoundariesList().size()).isEqualTo(2);
        assertThat(ring.getHalfEdgesList().size()).isEqualTo(1);
        assertThat(ring.getBoundaryStartHalfEdge().getParentEdge()).isNull();
        assertThat(ring.getBoundaryStartHalfEdge().getStartingVertex().getId()).isEqualTo(5);
    }

    private static PolyhedralBoundedSolid createSkeletalSolid()
    {
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid,
            new Vector3Dd(0.0, 0.0, 0.0), 1, 1);
        return solid;
    }

    /**
    Unit square lamina (faces 1 and 2, vertices 1..4) with a strut from
    vertex 1 to an interior vertex 5 inside face 1.
    */
    private static PolyhedralBoundedSolid createSquareLaminaWithStrut()
    {
        PolyhedralBoundedSolid solid = createSkeletalSolid();
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 1, 2,
            new Vector3Dd(1.0, 0.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 2, 3,
            new Vector3Dd(1.0, 1.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.smev(solid, 1, 3, 4,
            new Vector3Dd(0.0, 1.0, 0.0));
        PolyhedralBoundedSolidEulerOperators.lmef(solid,
            solid.findFace(1).findHalfEdge(4),
            solid.findFace(1).findHalfEdge(1), 2);
        PolyhedralBoundedSolidEulerOperators.lmev(solid,
            solid.findFace(1).findHalfEdge(1),
            solid.findFace(1).findHalfEdge(1), 5,
            new Vector3Dd(0.25, 0.25, 0.0));
        return solid;
    }

    private static java.util.ArrayList<Integer> loopSizes(
        _PolyhedralBoundedSolidFace face)
    {
        java.util.ArrayList<Integer> sizes = new java.util.ArrayList<>();
        int i;

        for ( i = 0; i < face.getBoundariesList().size(); i++ ) {
            sizes.add(face.getBoundariesList().get(i).getHalfEdgesList().size());
        }
        return sizes;
    }

    /**
    Lists every vertex whose emanating half-edge is null, does not start at
    the vertex, or is no longer a member of its parent loop.
    */
    static String describeBrokenEmanatingReferences(
        PolyhedralBoundedSolid solid)
    {
        StringBuilder report = new StringBuilder();
        int i;

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex vertex =
                solid.getVerticesList().get(i);
            _PolyhedralBoundedSolidHalfEdge he = vertex.getEmanatingHalfEdge();

            if ( he == null ) {
                report.append(" v").append(vertex.getId()).append(":null");
                continue;
            }
            if ( he.getStartingVertex() != vertex ) {
                report.append(" v").append(vertex.getId()).append(":wrongStart");
            }
            if ( he.getParentLoop() == null ||
                 !he.getParentLoop().getHalfEdgesList().locateWindowAtElem(he) ) {
                report.append(" v").append(vertex.getId()).append(":notInLoop");
            }
        }
        return report.toString();
    }
}
