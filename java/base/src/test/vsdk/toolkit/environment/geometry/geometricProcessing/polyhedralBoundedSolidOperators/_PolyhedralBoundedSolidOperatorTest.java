package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
The services that the splitter and the set operations share.
*/
class _PolyhedralBoundedSolidOperatorTest
{
    // movefac moves the face and the ones that it reaches; cleanup lists their
    // edges and vertices
    @Test
    void given_aFaceOfABox_when_moved_then_theWholeShellIsInTheOtherSolid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid source = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 2, 3, 0, 0, 0);
        PolyhedralBoundedSolid target = new PolyhedralBoundedSolid();

        // Action
        _PolyhedralBoundedSolidOperator.movefac(source.getPolygonsList().get(0), target);
        _PolyhedralBoundedSolidOperator.cleanup(target);

        // Assert
        assertThat(source.getPolygonsList().size()).isEqualTo(0);
        assertThat(target.getPolygonsList().size()).isEqualTo(6);
        assertThat(target.getEdgesList().size()).isEqualTo(12);
        assertThat(target.getVerticesList().size()).isEqualTo(8);
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(target)).isTrue();
        assertThat(PolyhedralBoundedSolidVolumeOracle.solidVolume(target)).isCloseTo(6, offset(1e-9));
    }

    @Test
    void given_aDamagedFace_when_moved_then_itStaysInItsSolid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid source = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 2, 3, 0, 0, 0);
        PolyhedralBoundedSolid target = new PolyhedralBoundedSolid();
        _PolyhedralBoundedSolidFace face = source.getPolygonsList().get(0);
        _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(0);
        _PolyhedralBoundedSolidHalfEdge start = loop.getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidEdge edge = start.getParentEdge();

        // Action
        _PolyhedralBoundedSolidOperator.movefac(null, target);
        loop.setBoundaryStartHalfEdge(null);
        _PolyhedralBoundedSolidOperator.movefac(face, target);
        loop.setBoundaryStartHalfEdge(start);
        start.setParentEdge(null);
        _PolyhedralBoundedSolidOperator.movefac(face, target);
        start.setParentEdge(edge);

        // Assert
        assertThat(target.getPolygonsList().size()).isEqualTo(0);
        assertThat(source.getPolygonsList().size()).isEqualTo(6);
        assertThat(face.getParentSolid()).isSameAs(source);
    }
}
