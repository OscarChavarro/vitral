package vsdk.toolkit.render;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the normals and colors of the triangles of a solid, on a unit
cube centered at the origin.
*/
class PolyhedralBoundedSolidShadingTest
{
    private static final double EPS = 1.0e-6;

    private static PolyhedralBoundedSolid createCube()
    {
        return new Box(new Vector3Dd(1, 1, 1)).exportToPolyhedralBoundedSolid();
    }

    /** Gray material lit only by its ambient and diffuse terms */
    private static SimpleMaterial createMaterial()
    {
        return new SimpleMaterial()
            .withAmbient(new ColorRgb(0.1, 0.1, 0.1))
            .withDiffuse(new ColorRgb(0.5, 0.5, 0.5))
            .withSpecular(new ColorRgb(0, 0, 0));
    }

    private static List<Light> createLights()
    {
        List<Light> lights = new ArrayList<Light>();
        lights.add(new PointLight(new Vector3Dd(0, 0, 10), new ColorRgb(1, 1, 1)));
        return lights;
    }

    @Test
    void given_coordinates_when_keyed_then_quantizedToMillionths()
    {
        // 1. Arrange
        double x = 0.5;

        // Action
        String key = PolyhedralBoundedSolidShading.vertexKey(x, -0.25, 1e-7);

        // Assert
        assertThat(key).isEqualTo("500000,-250000,0");
    }

    @Test
    void given_cube_when_facesChecked_then_allAreShadedWithUnitNormals()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();

        // Action
        int shaded = 0;
        for ( int i = 0; i < solid.getPolygonsList().size(); i++ ) {
            if ( PolyhedralBoundedSolidShading.isShadedFace(
                     solid.getPolygonsList().get(i)) ) {
                shaded++;
                assertThat(PolyhedralBoundedSolidShading.calculateFaceNormal(
                    solid.getPolygonsList().get(i)).length())
                    .isCloseTo(1, offset(EPS));
            }
        }

        // Assert
        assertThat(shaded).isEqualTo(6);
        assertThat(PolyhedralBoundedSolidShading.isShadedFace(null)).isFalse();
    }

    @Test
    void given_cube_when_smoothedNormalsBuilt_then_threeFacesPerCorner()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = createCube();

        // Action
        HashMap<String, ArrayList<Vector3Dd>> normals =
            PolyhedralBoundedSolidShading.buildSmoothedVertexNormals(solid);

        // Assert
        assertThat(normals).hasSize(8);
        for ( ArrayList<Vector3Dd> n : normals.values() ) {
            assertThat(n).hasSize(3);
        }
    }

    @Test
    void given_cornerNormals_when_resolvedWithThresholds_then_averagesOnlyCloseFaces()
    {
        // 1. Arrange
        HashMap<String, ArrayList<Vector3Dd>> normals =
            PolyhedralBoundedSolidShading.buildSmoothedVertexNormals(createCube());
        Vector3Dd up = new Vector3Dd(0, 0, 1);

        // Action
        Vector3Dd sharp = PolyhedralBoundedSolidShading.resolveVertexNormal(
            normals, 0.5, 0.5, 0.5, up, 45);
        Vector3Dd smooth = PolyhedralBoundedSolidShading.resolveVertexNormal(
            normals, 0.5, 0.5, 0.5, up, 100);
        Vector3Dd flat = PolyhedralBoundedSolidShading.resolveVertexNormal(
            null, 0.5, 0.5, 0.5, up, 100);

        // Assert
        assertThat(sharp.z()).isCloseTo(1, offset(EPS));
        double c = 1 / Math.sqrt(3);
        assertThat(smooth.x()).isCloseTo(c, offset(EPS));
        assertThat(smooth.y()).isCloseTo(c, offset(EPS));
        assertThat(smooth.z()).isCloseTo(c, offset(EPS));
        assertThat(flat).isSameAs(up);
    }

    @Test
    void given_pointFacingTheLight_when_flatColorEvaluated_then_ambientPlusDiffuse()
    {
        // 1. Arrange
        SimpleMaterial material = createMaterial();
        Vector3Dd camera = new Vector3Dd(0, 0, 5);

        // Action
        ColorRgb front = PolyhedralBoundedSolidShading.evaluateFlatColor(
            new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1), material,
            createLights(), camera);
        ColorRgb back = PolyhedralBoundedSolidShading.evaluateFlatColor(
            new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, -1), material,
            createLights(), camera);

        // Assert
        assertThat(front.r()).isCloseTo(0.6, offset(EPS));
        assertThat(back.g()).isCloseTo(0.6, offset(EPS));
    }

    @Test
    void given_triangle_when_flatShaded_then_oneColorForItsThreeVertices()
    {
        // 1. Arrange
        float[] positions = { 0, 0, 0, 1,   1, 0, 0, 1,   0, 1, 0, 1 };
        float[] normals = { 0, 0, 1,   0, 0, 1,   0, 0, 1 };
        Matrix4x4d identity = Matrix4x4d.identityMatrix();

        // Action
        PolyhedralBoundedSolidShading.FlatShadedTriangles triangles =
            PolyhedralBoundedSolidShading.buildFlatShadedTriangles(positions,
                normals, identity, identity, createMaterial(), createLights(),
                new Vector3Dd(0, 0, 5));

        // Assert
        assertThat(triangles.getPositions()).containsExactly(
            0, 0, 0,   1, 0, 0,   0, 1, 0);
        assertThat(triangles.getColors()).hasSize(9);
        for ( float c : triangles.getColors() ) {
            assertThat((double)c).isCloseTo(0.6, offset(1e-3));
        }
    }
}
