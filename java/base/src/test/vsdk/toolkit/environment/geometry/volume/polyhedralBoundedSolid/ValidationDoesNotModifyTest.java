package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.CsgSampleCorpus;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.CsgSampleCorpusFixtures;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidModeler;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PolyhedralBoundedSolidVolumeOracle;
import vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators.PrismFixtures;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

import static org.assertj.core.api.Assertions.assertThat;

/**
Validation only reads (plan-stage11 Phase C). Until then every validation
rebuilt the vertex back-pointers and removed the vertices it found without
half-edges, so a validator could turn an invalid solid into a valid one and
report it as valid.

<p>The snapshot compared here is the whole structure: the order of the
face, loop, half-edge, edge and vertex lists, every link between nodes,
every id and every position.</p>
 */
class ValidationDoesNotModifyTest
{
    @Test
    void given_validSolids_when_everyValidatorRuns_then_nothingChanges()
    {
        // Action / Assert
        for ( CsgSampleCorpus sample : CsgSampleCorpus.values() ) {
            PolyhedralBoundedSolid[] pair =
                CsgSampleCorpusFixtures.createPair(sample);
            assertUntouched(sample + "/A", pair[0], pair[1]);
            assertUntouched(sample + "/B", pair[1], pair[0]);
        }
    }

    @Test
    void given_booleanResult_when_everyValidatorRuns_then_nothingChanges()
    {
        // 1. Arrange
        PolyhedralBoundedSolid star = PrismFixtures.prism(
            PrismFixtures.regularPolygon(5, 1.0), 1.0);
        PolyhedralBoundedSolid prism = PrismFixtures.prism(
            PrismFixtures.regularPolygon(9, 0.8), 1.2);
        PolyhedralBoundedSolidModeler.applyTransformation(prism,
            PolyhedralBoundedSolidVolumeOracle.translation(0.2, 0.1, 0.3)
                .multiply(PolyhedralBoundedSolidVolumeOracle.rotation(0.6,
                    1, 2, 3)));

        PolyhedralBoundedSolid result = PolyhedralBoundedSolidModeler.setOp(
            star, prism, PolyhedralBoundedSolidModeler.SUBTRACT);

        // Action / Assert
        assertUntouched("prism - prism", result, star);
    }

    /**
    A vertex whose emanating half-edge was lost is reported as invalid and
    left as it is; the explicit repair fixes it and says so.
    */
    @Test
    void given_brokenBackPointer_when_validated_then_reportedAndNotRepaired()
    {
        // Action
        PolyhedralBoundedSolid solid = PrismFixtures.prism(
            PrismFixtures.regularPolygon(6, 1.0), 1.0);
        _PolyhedralBoundedSolidVertex vertex = solid.getVerticesList().get(3);
        vertex.setEmanatingHalfEdge(null);

        // Assert
        String broken = snapshot(solid);

        assertThat(PolyhedralBoundedSolidValidationEngine
            .validateIntermediate(solid, false)).isFalse();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            solid, new StringBuilder())).isFalse();
        assertThat(vertex.getEmanatingHalfEdge()).isNull();
        assertThat(snapshot(solid)).isEqualTo(broken);

        // Action
        PolyhedralBoundedSolidRepair.Report report =
            PolyhedralBoundedSolidRepair.remakeEmanatingHalfEdgeReferences(
                solid);

        // Assert
        assertThat(report.getRelinkedVertices()).isEqualTo(1);
        assertThat(report.getRemovedVertices()).isZero();
        assertThat(vertex.getEmanatingHalfEdge()).isNotNull();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            solid, new StringBuilder())).isTrue();

        // Action
        PolyhedralBoundedSolidRepair.Report secondRepairReport =
            PolyhedralBoundedSolidRepair
            .remakeEmanatingHalfEdgeReferences(solid);

        // Assert
        assertThat(secondRepairReport.isClean()).isTrue();
    }

    /**
    validateBooleanInputs used to weld the coincident vertices it found.
    Now an operand with an edge of zero length is reported and left alone.
    */
    @Test
    void given_coincidentVertices_when_booleanInputsAreValidated_then_reportedAndNotWelded()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = PrismFixtures.prism(
            PrismFixtures.regularPolygon(6, 1.0), 1.0);
        PolyhedralBoundedSolid other = PrismFixtures.prism(
            PrismFixtures.regularPolygon(4, 1.0), 1.0);
        _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(0);
        _PolyhedralBoundedSolidHalfEdge he = edge.getRightHalf();
        vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid
            .PolyhedralBoundedSolidEulerOperators.lmev(solid, he,
                he.mirrorHalfEdge().next(), solid.getMaxVertexId() + 1,
                he.getStartingVertex().getPosition());
        String before = snapshot(solid);
        StringBuilder message = new StringBuilder();

        // Action
        boolean isValidBooleanInputs = PolyhedralBoundedSolidValidationEngine
            .validateBooleanInputs(solid, other, message);

        // Assert
        assertThat(isValidBooleanInputs).isFalse();

        assertThat(message.toString()).contains("coincident vertices");
        assertThat(snapshot(solid)).isEqualTo(before);
    }

    private static void assertUntouched(String name,
        PolyhedralBoundedSolid solid, PolyhedralBoundedSolid other)
    {
        String before = snapshot(solid);
        String otherBefore = snapshot(other);

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
        assertThat(snapshot(solid)).as(name + " validateIntermediate")
            .isEqualTo(before);
        PolyhedralBoundedSolidValidationEngine.validateStrict(solid);
        assertThat(snapshot(solid)).as(name + " validateStrict")
            .isEqualTo(before);
        PolyhedralBoundedSolidValidationEngine.validateStrict(solid,
            new StringBuilder());
        assertThat(snapshot(solid)).as(name + " validateStrict with message")
            .isEqualTo(before);
        PolyhedralBoundedSolidValidationEngine.validateBooleanInputs(solid,
            other, new StringBuilder());
        assertThat(snapshot(solid)).as(name + " validateBooleanInputs")
            .isEqualTo(before);
        assertThat(snapshot(other)).as(name + " validateBooleanInputs, other")
            .isEqualTo(otherBefore);
    }

    /** Every list order, link, id and position of the solid, as text. */
    static String snapshot(PolyhedralBoundedSolid solid)
    {
        StringBuilder text = new StringBuilder();
        int i;
        int j;
        int k;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            text.append("F").append(face.getId())
                .append(face.getParentSolid() == solid ? "" : " foreign");
            for ( j = 0; j < face.getBoundariesList().size(); j++ ) {
                _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(j);
                text.append(" L[start=").append(halfEdge(
                    loop.getBoundaryStartHalfEdge()))
                    .append(loop.getParentFace() == face ? "" : " foreign");
                for ( k = 0; k < loop.getHalfEdgesList().size(); k++ ) {
                    _PolyhedralBoundedSolidHalfEdge he =
                        loop.getHalfEdgesList().get(k);
                    text.append(' ').append(halfEdge(he))
                        .append(he.getParentLoop() == loop ? "" : "!")
                        .append('v').append(he.getStartingVertex() == null ?
                            "null" : "" + he.getStartingVertex().getId())
                        .append('e').append(he.getParentEdge() == null ?
                            "null" : "" + he.getParentEdge().getId());
                }
                text.append(']');
            }
            text.append('\n');
        }
        for ( i = 0; i < solid.getEdgesList().size(); i++ ) {
            _PolyhedralBoundedSolidEdge edge = solid.getEdgesList().get(i);
            text.append("E").append(edge.getId()).append(' ')
                .append(halfEdge(edge.getRightHalf())).append(' ')
                .append(halfEdge(edge.getLeftHalf())).append('\n');
        }
        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex v = solid.getVerticesList().get(i);
            text.append("V").append(v.getId()).append(' ')
                .append(halfEdge(v.getEmanatingHalfEdge())).append(' ')
                .append(Double.doubleToLongBits(v.getPosition().x())).append(' ')
                .append(Double.doubleToLongBits(v.getPosition().y())).append(' ')
                .append(Double.doubleToLongBits(v.getPosition().z()))
                .append('\n');
        }
        text.append("maxF=").append(solid.getMaxFaceId()).append(" maxV=")
            .append(solid.getMaxVertexId());
        return text.toString();
    }

    private static String halfEdge(_PolyhedralBoundedSolidHalfEdge he)
    {
        return he == null ? "null" : "h" + he.getId();
    }
}
