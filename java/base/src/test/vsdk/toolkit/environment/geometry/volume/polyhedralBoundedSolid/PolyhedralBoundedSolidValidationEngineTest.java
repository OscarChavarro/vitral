package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

import static org.assertj.core.api.Assertions.assertThat;

/**
Covers intermediate and strict validation policies for B-Rep solids.

<p>Traceability: [MANT1988] Ch. 6 boundary models, Ch. 10 half-edge
storage invariants, and Ch. 13.1 face-equation geometric validity.</p>
 */
class PolyhedralBoundedSolidValidationEngineTest
{
    @Test
    void given_mantFixture_when_validateIntermediate_then_returnsTrueAndMarksSolidValid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createMant1986_1Solid();

        // Action
        boolean result = PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false);

        // Assert
        assertThat(result).isTrue();
        assertThat(solid.isValid()).isTrue();
    }

    @Test
    void given_validBoxSolid_when_validateStrict_then_returnsTrueAndMarksSolidValid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);

        // Action
        boolean result = PolyhedralBoundedSolidValidationEngine
            .validateStrict(solid);

        // Assert
        assertThat(result).isTrue();
        assertThat(solid.isValid()).isTrue();
    }

    @Test
    void given_loopWithoutStartHalfEdge_when_validateStrict_then_returnsFalseAndMarksSolidInvalid()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(1.0, 1.0, 1.0,
                0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(0);
        loop.setBoundaryStartHalfEdge(null);

        // Action
        boolean result = PolyhedralBoundedSolidValidationEngine
            .validateStrict(solid);

        // Assert
        assertThat(result).isFalse();
        assertThat(solid.isValid()).isFalse();
    }

    @Test
    void given_twoEdgeWireLoop_when_validateStrict_then_rejectsMalformedLoop()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid =
            PolyhedralBoundedSolidTestFixtures.createBoxSolid(
                1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
        _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(0);
        _PolyhedralBoundedSolidLoop malformed =
            new _PolyhedralBoundedSolidLoop(face);
        _PolyhedralBoundedSolidHalfEdge first =
            new _PolyhedralBoundedSolidHalfEdge(
                solid.getVerticesList().get(0), malformed, solid);
        _PolyhedralBoundedSolidHalfEdge second =
            new _PolyhedralBoundedSolidHalfEdge(
                solid.getVerticesList().get(1), malformed, solid);
        malformed.getHalfEdgesList().add(first);
        malformed.getHalfEdgesList().add(second);
        malformed.setBoundaryStartHalfEdge(first);
        StringBuilder message = new StringBuilder();

        // Action
        boolean result = new _GeometricStrictLoopsStrategy().validate(
            solid, PolyhedralBoundedSolidNumericPolicy.forSolid(solid),
            message);

        // Assert
        assertThat(result).isFalse();
        assertThat(message.toString())
            .contains("loop with fewer than 3 edges");
    }
}
