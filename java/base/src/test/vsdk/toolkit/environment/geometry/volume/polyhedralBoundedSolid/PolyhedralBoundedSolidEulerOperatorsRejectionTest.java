package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.stream.Stream;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Euler operators with arguments which they can not use: the high level ones
return false, and the solid stays as it was.
*/
class PolyhedralBoundedSolidEulerOperatorsRejectionTest
{
    private static final int NONE = 999;
    private static final Vector3Dd POINT = new Vector3Dd(0, 0, 0);

    private PolyhedralBoundedSolid solid;
    private _PolyhedralBoundedSolidHalfEdge first;
    private _PolyhedralBoundedSolidHalfEdge other;
    private int face1;
    private int face2;
    private int start1;
    private int end1;
    private int start2;
    private int end2;

    @BeforeEach
    void createBox()
    {
        solid = new Box(1, 2, 3).exportToPolyhedralBoundedSolid();
        first = halfEdge(0);
        other = halfEdge(1);
        face1 = solid.getPolygonsList().get(0).getId();
        face2 = solid.getPolygonsList().get(1).getId();
        // start1-end1 is an edge of the first face, and start2-end2 of the second one
        start1 = first.getStartingVertex().getId();
        end1 = first.next().getStartingVertex().getId();
        start2 = other.getStartingVertex().getId();
        end2 = other.next().getStartingVertex().getId();
    }

    private _PolyhedralBoundedSolidHalfEdge halfEdge(int face)
    {
        return solid.getPolygonsList().get(face).getBoundariesList().get(0).getBoundaryStartHalfEdge();
    }

    private void assertUnchanged()
    {
        assertThat(solid.getVerticesList().size()).isEqualTo(8);
        assertThat(solid.getEdgesList().size()).isEqualTo(12);
        assertThat(solid.getPolygonsList().size()).isEqualTo(6);
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
    }

    @Test
    void given_unknownFacesOrVertices_when_mev_then_isRejected()
    {
        // Action
        Stream<Boolean> results = Stream.of(
            PolyhedralBoundedSolidEulerOperators.smev(solid, NONE, start1, 100, POINT),
            PolyhedralBoundedSolidEulerOperators.smev(solid, face1, NONE, 100, POINT),
            PolyhedralBoundedSolidEulerOperators.mev(solid,
                NONE, face2, start1, end1, end2, 100, POINT),
            PolyhedralBoundedSolidEulerOperators.mev(solid,
                face1, NONE, start1, end1, end2, 100, POINT),
            PolyhedralBoundedSolidEulerOperators.mev(solid,
                face1, face2, start1, NONE, end2, 100, POINT),
            PolyhedralBoundedSolidEulerOperators.mev(solid,
                face1, face2, start1, end1, NONE, 100, POINT));

        // Assert
        assertThat(results).containsOnly(false);
        assertUnchanged();
    }

    @Test
    void given_unknownFacesOrVertices_when_mef_then_isRejected()
    {
        // Action
        Stream<Boolean> results = Stream.of(
            PolyhedralBoundedSolidEulerOperators.smef(solid, NONE, start1, end1, 100),
            PolyhedralBoundedSolidEulerOperators.smef(solid, face1, NONE, end1, 100),
            PolyhedralBoundedSolidEulerOperators.smef(solid, face1, start1, NONE, 100),
            PolyhedralBoundedSolidEulerOperators.mef(solid,
                NONE, face2, start1, end1, start2, end2, 100),
            PolyhedralBoundedSolidEulerOperators.mef(solid,
                face1, NONE, start1, end1, start2, end2, 100),
            PolyhedralBoundedSolidEulerOperators.mef(solid,
                face1, face2, start1, NONE, start2, end2, 100),
            PolyhedralBoundedSolidEulerOperators.mef(solid,
                face1, face2, start1, end1, start2, NONE, 100));

        // Assert
        assertThat(results).containsOnly(false);
        assertUnchanged();
    }

    @Test
    void given_edgesOfTwoFaces_when_mef_then_isRejected()
    {
        // Action
        boolean result =
            PolyhedralBoundedSolidEulerOperators.mef(solid,
                face1, face2, start1, end1, start2, end2, 100);

        // Assert
        assertThat(result).isFalse();
        assertUnchanged();
    }

    @Test
    void given_anEdgeBetweenTwoFacesOrUnknownOnes_when_kemr_then_isRejected()
    {
        // Action
        Stream<Boolean> results = Stream.of(
            PolyhedralBoundedSolidEulerOperators.kemr(solid,
                face1, face2, start1, end1, start2, end2),
            PolyhedralBoundedSolidEulerOperators.kemr(solid,
                face1, face1, start1, end1, start1, end1),
            PolyhedralBoundedSolidEulerOperators.kemr(solid,
                NONE, face2, start1, end1, start2, end2),
            PolyhedralBoundedSolidEulerOperators.kemr(solid,
                face1, NONE, start1, end1, start2, end2),
            PolyhedralBoundedSolidEulerOperators.kemr(solid,
                face1, face2, start1, NONE, start2, end2),
            PolyhedralBoundedSolidEulerOperators.kemr(solid,
                face1, face2, start1, end1, start2, NONE),
            PolyhedralBoundedSolidEulerOperators.lkemr(solid, null, first));

        // Assert
        assertThat(results).containsOnly(false);
        assertUnchanged();
    }

    @Test
    void given_theSameFaceOrUnknownOnes_when_kfmrh_then_isRejected()
    {
        // 1. Arrange
        _PolyhedralBoundedSolidFace foreign = new Box(1, 1, 1).exportToPolyhedralBoundedSolid()
            .getPolygonsList().get(0);

        // Action
        Stream<Boolean> results = Stream.of(
            PolyhedralBoundedSolidEulerOperators.kfmrh(solid, face1, face1),
            PolyhedralBoundedSolidEulerOperators.kfmrh(solid, NONE, face1),
            PolyhedralBoundedSolidEulerOperators.kfmrh(solid, face1, NONE),
            PolyhedralBoundedSolidEulerOperators.lkfmrh(solid,
                solid.getPolygonsList().get(0), foreign));

        // Assert
        assertThat(results).containsOnly(false);
        assertUnchanged();
    }

    @Test
    void given_unusableHalfEdges_when_theLowLevelOperatorsAreCalled_then_theSolidIsUnchanged()
    {
        // Action
        PolyhedralBoundedSolidEulerOperators.lmev(solid, null, first, 100, POINT);
        PolyhedralBoundedSolidEulerOperators.lkev(solid, null, first);
        PolyhedralBoundedSolidEulerOperators.lkev(solid, first, other);
        PolyhedralBoundedSolidEulerOperators.lkev(solid, first, first);
        _PolyhedralBoundedSolidFace created =
            PolyhedralBoundedSolidEulerOperators.lmef(solid, null, first, 100);
        _PolyhedralBoundedSolidFace created2 =
            PolyhedralBoundedSolidEulerOperators.lmef(solid, first, null, 100);

        // Assert
        assertThat(created).isNull();
        assertThat(created2).isNull();
        assertUnchanged();
    }

    @Test
    void given_halfEdgesOfOneFaceOrOfTwoEdges_when_lkef_then_itFailsWithoutChanges()
    {
        // Action / Assert
        assertThatThrownBy(() -> PolyhedralBoundedSolidEulerOperators.lkef(solid, first, first))
            .isInstanceOf(VSDKFatalException.class);
        assertThatThrownBy(() -> PolyhedralBoundedSolidEulerOperators.lkef(solid, first, other))
            .isInstanceOf(VSDKFatalException.class);
        assertUnchanged();
    }

    @Test
    void given_validArguments_when_called_then_theyReturnTrue()
    {
        // 1. Arrange
        int opposite = first.next().next().getStartingVertex().getId();

        // Action
        boolean split = PolyhedralBoundedSolidEulerOperators.smef(solid,
                face1, start1, opposite, 100);

        // Assert
        assertThat(split).isTrue();
        assertThat(solid.getPolygonsList().size()).isEqualTo(7);
    }
}
