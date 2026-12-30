package vsdk.framework.shapeMatching;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleBodyGroup;
import vsdk.toolkit.media.shapeDescriptor.PrimitiveCountShapeDescriptor;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the shape descriptors of 3D models that need no renderer.
*/
class ShapeDescriptor3DGeneratorTest
{
    private static final double EPS = 1.0e-9;

    private static SimpleBody body(vsdk.toolkit.environment.geometry.Geometry g,
                                   Vector3Dd position)
    {
        SimpleBody b = new SimpleBody();
        b.setGeometry(g);
        b.setPosition(position);
        return b;
    }

    private static TriangleMesh mesh(int vertices, int triangles)
    {
        TriangleMesh m = new TriangleMesh();
        m.initVertexPositionsArray(vertices);
        m.initTriangleArrays(triangles);
        return m;
    }

    @Test
    void given_bodies_when_posedInUnitCube_then_scaledToItsLongestSideAndCentered()
    {
        // 1. Arrange
        SimpleBodyGroup group = new SimpleBodyGroup();
        group.getBodies().add(body(new Box(2, 4, 6), new Vector3Dd(1, 1, 1)));
        ShapeDescriptor3DGenerator generator = new ShapeDescriptor3DGenerator();

        // Action
        SimpleBodyGroup posed = generator.calculateUnitCubePosing(group);

        // Assert
        double s = 2.0 / 6.0 * 0.95;
        assertThat(posed.getScale().x()).isCloseTo(s, offset(EPS));
        assertThat(posed.getScale().z()).isCloseTo(s, offset(EPS));
        // (max + min) = (2, 2, 2), times -1/6
        assertThat(posed.getPosition().x()).isCloseTo(-2.0 / 6.0, offset(EPS));
        assertThat(posed.getBodies()).hasSize(1);
        SimpleBody copy = posed.getBodies().get(0);
        assertThat(copy).isNotSameAs(group.getBodies().get(0));
        assertThat(copy.getGeometry()).isSameAs(group.getBodies().get(0).getGeometry());
        assertThat(copy.getPosition().y()).isCloseTo(1, offset(EPS));
    }

    @Test
    void given_meshesAndGroups_when_primitivesCounted_then_verticesAndTrianglesAdded()
    {
        // 1. Arrange
        TriangleMeshGroup meshGroup = new TriangleMeshGroup();
        meshGroup.getMeshes().add(mesh(4, 2));
        meshGroup.getMeshes().add(mesh(5, 3));
        SimpleBodyGroup group = new SimpleBodyGroup();
        group.getBodies().add(body(mesh(3, 1), new Vector3Dd()));
        group.getBodies().add(body(meshGroup, new Vector3Dd()));
        group.getBodies().add(body(new Box(1, 1, 1), new Vector3Dd()));
        ShapeDescriptor3DGenerator generator = new ShapeDescriptor3DGenerator();

        // Action
        PrimitiveCountShapeDescriptor counts =
            generator.calculatePrimitiveCountShapeDescriptor(group, "model");

        // Assert
        double[] features = counts.getFeatureVector();
        assertThat(features[VSDK.POINT]).isEqualTo(12);
        assertThat(features[VSDK.TRIANGLE]).isEqualTo(6);
        assertThat(counts.getLabel()).isEqualTo("model");
    }
}
