package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;

import static org.assertj.core.api.Assertions.assertThat;

/** Identifiers of the faces and vertices made during a set operation ([MANT1988] 15.4). */
class PolyhedralBoundedSolidIdNamespaceTest
{
    @Test
    void given_twoSolidsWithTheSameIds_when_updated_then_theOnesOfTheFirstAreMoved()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] pair = PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        int maxVertex = pair[0].getMaxVertexId();
        int maxFace = pair[0].getMaxFaceId();

        // Action
        _PolyhedralBoundedSolidIdNamespace.updmaxnames(pair[1], pair[0]);

        // Assert
        for ( int i = 0; i < pair[1].getVerticesList().size(); i++ ) {
            assertThat(pair[1].getVerticesList().get(i).getId())
                .isGreaterThan(maxVertex).isLessThanOrEqualTo(pair[1].getMaxVertexId());
        }
        for ( int i = 0; i < pair[1].getPolygonsList().size(); i++ ) {
            assertThat(pair[1].getPolygonsList().get(i).getId())
                .isGreaterThan(maxFace).isLessThanOrEqualTo(pair[1].getMaxFaceId());
        }
    }

    @Test
    void given_aNamespace_when_idsAreTaken_then_areNewAndBothSolidsKnowThem()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] pair = PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        _PolyhedralBoundedSolidIdNamespace.updmaxnames(pair[1], pair[0]);
        int maxVertex = pair[1].getMaxVertexId();
        int maxFace = pair[1].getMaxFaceId();
        _PolyhedralBoundedSolidIdNamespace ids =
            new _PolyhedralBoundedSolidIdNamespace(pair[0], pair[1]);

        // Action
        int announcedVertex = ids.peekNextVertexId();
        int announcedFace = ids.peekNextFaceId();
        int firstVertex = ids.nextVertexId(pair[0], pair[1]);
        int secondVertex = _PolyhedralBoundedSolidIdNamespace.nextVertexId(pair[0], pair[1], ids);
        int firstFace = ids.nextFaceId(pair[0], pair[1]);
        int faceOfOneSolid = ids.nextFaceId(pair[0]);

        // Assert
        assertThat(announcedVertex).isEqualTo(maxVertex + 1);
        assertThat(announcedFace).isEqualTo(maxFace + 1);
        assertThat(firstVertex).isEqualTo(maxVertex + 1);
        assertThat(secondVertex).isEqualTo(maxVertex + 2);
        assertThat(firstFace).isEqualTo(maxFace + 1);
        assertThat(faceOfOneSolid).isEqualTo(maxFace + 2);
        assertThat(pair[0].getMaxVertexId()).isEqualTo(maxVertex + 2);
        assertThat(pair[1].getMaxVertexId()).isEqualTo(maxVertex + 2);
        assertThat(pair[0].getMaxFaceId()).isEqualTo(maxFace + 2);
        assertThat(pair[1].getMaxFaceId()).isEqualTo(maxFace + 1);
    }

    @Test
    void given_noNamespace_when_aVertexIdIsTaken_then_followsTheGreatestOfBothSolids()
    {
        // 1. Arrange
        PolyhedralBoundedSolid[] pair = PolyhedralBoundedSolidTestFixtures.createDisjointBoxPair();
        pair[0].setMaxVertexId(50);
        pair[1].setMaxVertexId(70);

        // Action
        int greaterInSecond =
            _PolyhedralBoundedSolidIdNamespace.nextVertexId(pair[0], pair[1], null);
        int greaterInFirst =
            _PolyhedralBoundedSolidIdNamespace.nextVertexId(pair[1], pair[0], null);

        // Assert
        assertThat(greaterInSecond).isEqualTo(71);
        assertThat(greaterInFirst).isEqualTo(71);
    }
}
