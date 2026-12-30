package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTestFixtures;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidFaceGeometry;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;

import static org.assertj.core.api.Assertions.assertThat;

/**
The classifiers of the set operations with solids that are empty or have a
face without boundary.
*/
class ClassifierDamagedOperandsTest
{
    private static PolyhedralBoundedSolid createBox(double x)
    {
        return PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 1, 1, x, 0, 0);
    }

    @Test
    void given_anEmptySolid_when_classified_then_everythingIsOutsideOfIt()
    {
        // 1. Arrange
        PolyhedralBoundedSolid box = createBox(0);
        PolyhedralBoundedSolid empty = new PolyhedralBoundedSolid();

        // Action / Assert
        assertThat(_PolyhedralBoundedSolidSetNonIntersectingClassifier.classifyPointAgainstSolid(
            empty, new PolyhedralBoundedSolidFaceGeometry[0], new Vector3Dd(0, 0, 0))).isEqualTo(Geometry.OUTSIDE);
        assertThat(_PolyhedralBoundedSolidSetNonIntersectingClassifier.interiorsOverlap(empty, box)).isFalse();
        assertThat(_PolyhedralBoundedSolidSetNonIntersectingClassifier.interiorsOverlap(box, empty)).isFalse();
        assertThat(_PolyhedralBoundedSolidInteriorOverlap.interiorsOverlap(empty, box)).isFalse();
        assertThat(_PolyhedralBoundedSolidInteriorOverlap.interiorsOverlap(box, empty)).isFalse();
    }

    @Test
    void given_aFaceWithoutBoundary_when_aWitnessIsAsked_then_thereIsNone()
    {
        // 1. Arrange
        PolyhedralBoundedSolid box = createBox(0);
        _PolyhedralBoundedSolidFace face = box.getPolygonsList().get(0);
        _PolyhedralBoundedSolidHalfEdge start = face.getBoundariesList().get(0).getBoundaryStartHalfEdge();

        // Action
        final Vector3Dd inTheFace =
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(face);
        face.getBoundariesList().get(0).setBoundaryStartHalfEdge(null);
        final Vector3Dd withoutBoundary =
            _PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(face);
        face.getBoundariesList().get(0).setBoundaryStartHalfEdge(start);

        // Assert
        assertThat(inTheFace).isNotNull();
        assertThat(withoutBoundary).isNull();
        assertThat(_PolyhedralBoundedSolidSetNonIntersectingClassifier.faceInteriorWitness(null)).isNull();
    }

    @Test
    void given_aContact_when_described_then_theTextHasItsTwoParts()
    {
        // 1. Arrange
        PolyhedralBoundedSolid a = createBox(0);
        PolyhedralBoundedSolid b = createBox(1);
        _PolyhedralBoundedSolidSetOperatorVertexVertex vertices = new _PolyhedralBoundedSolidSetOperatorVertexVertex();
        _PolyhedralBoundedSolidSetOperatorVertexFace vertexAndFace = new _PolyhedralBoundedSolidSetOperatorVertexFace();
        vertices.setVa(a.getVerticesList().get(0));
        vertices.setVb(b.getVerticesList().get(1));
        vertexAndFace.setV(a.getVerticesList().get(0));
        vertexAndFace.setF(b.getPolygonsList().get(0));

        // Action
        final String first = vertices.toString();
        final String second = vertexAndFace.toString();

        // Assert
        assertThat(first).contains(vertices.getVa().toString(), vertices.getVb().toString());
        assertThat(second).contains(vertexAndFace.getV().toString(), vertexAndFace.getF().toString());
    }
}
