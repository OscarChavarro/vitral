package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Vertex attributes of `TriangleMesh`, and data of the surface at a ray hit.
*/
class TriangleMeshSurfaceDataTest
{
    private static final double EPSILON = 1e-9;

    /** Row of unit triangles on the plane z = 0: the i-th has the corner (i, 0). */
    private static TriangleMesh buildRow(int numTriangles)
    {
        Vertex[] vertexes = new Vertex[3*numTriangles];
        Triangle[] triangles = new Triangle[numTriangles];
        for ( int i = 0; i < numTriangles; i++ ) {
            vertexes[3*i] = new Vertex(new Vector3Dd(i, 0, 0));
            vertexes[3*i+1] = new Vertex(new Vector3Dd(i + 1, 0, 0));
            vertexes[3*i+2] = new Vertex(new Vector3Dd(i, 1, 0));
            triangles[i] = new Triangle(3*i, 3*i+1, 3*i+2);
        }
        TriangleMesh mesh = new TriangleMesh();
        mesh.setVertexes(vertexes, false, false, false, false);
        mesh.setTriangles(triangles);
        return mesh;
    }

    private static RayHit hitTriangle(TriangleMesh mesh, int triangle)
    {
        RayHit hit = new RayHit();
        boolean found = mesh.doIntersectionFirstHit(
            new Ray(new Vector3Dd(triangle + 0.25, 0.25, 5), new Vector3Dd(0, 0, -1)), hit);
        assertThat(found).isTrue();
        assertThat(hit.getTriangleIndex()).isEqualTo(triangle);
        return hit;
    }

    @ParameterizedTest
    @CsvSource({
        // Second and third vertexes: the first one is the origin
        "1, 0, 0, 0, 1, 0",
        "0, 1, 0, 0, 0, 1",
        "0, 0, 1, 1, 0, 0",
        "1, 1, -1, 0, 1, -1",
        "0, 2, -2, 3, 1, -1",
        "1, 2, 3, -2, 1, 1"
    })
    void given_aTriangleOfAnyOrientation_when_hit_then_itsVertexDataIsInterpolated(
        double x1, double y1, double z1, double x2, double y2, double z2)
    {
        // 1. Arrange
        Vector3Dd p1 = new Vector3Dd(x1, y1, z1);
        Vector3Dd p2 = new Vector3Dd(x2, y2, z2);
        Vector3Dd side = p1.crossProduct(p2).normalized();
        Vector3Dd n0 = side;
        Vector3Dd n1 = side.add(p1.multiply(0.1)).normalized();
        Vector3Dd n2 = side.add(p2.multiply(0.1)).normalized();
        TriangleMesh mesh = new TriangleMesh();
        mesh.setVertexes(new Vertex[] {
            new Vertex(new Vector3Dd(), n0, 10, 100),
            new Vertex(p1, n1, 20, 100),
            new Vertex(p2, n2, 10, 200)
        }, true, false, false, true);
        mesh.setTriangles(new Triangle[] { new Triangle(0, 1, 2) });
        Vector3Dd target = p1.multiply(0.5).add(p2.multiply(0.2));
        Vector3Dd expectedNormal = n0.multiply(0.3).add(n1.multiply(0.5)).add(n2.multiply(0.2)).normalized();
        Ray front = new Ray(target.add(side.multiply(3)), side.multiply(-1));
        Ray back = new Ray(target.subtract(side.multiply(3)), side);
        RayHit frontHit = new RayHit();
        RayHit backHit = new RayHit();
        RayHit extra = new RayHit();

        // Action
        boolean hitFromFront = mesh.doIntersectionFirstHit(front, frontHit);
        boolean hitFromBack = mesh.doIntersectionFirstHit(back, backHit);
        mesh.doExtraInformation(front, 3, extra);

        // Assert
        assertThat(hitFromFront).isTrue();
        assertThat(hitFromBack).isTrue();
        for ( RayHit hit : new RayHit[] { frontHit, backHit, extra } ) {
            assertThat(hit.getU()).isCloseTo(15, within(EPSILON));
            assertThat(hit.getV()).isCloseTo(120, within(EPSILON));
            assertThat(hit.getPoint().subtract(target).length()).isLessThan(EPSILON);
        }
        assertThat(frontHit.getNormal().subtract(expectedNormal).length()).isLessThan(EPSILON);
        assertThat(extra.getNormal().subtract(expectedNormal).length()).isLessThan(EPSILON);
        assertThat(backHit.getNormal().add(expectedNormal).length()).isLessThan(EPSILON);
    }

    @Test
    void given_aMeshWithRanges_when_hit_then_itGivesTheMaterialAndTextureOfTheRange()
    {
        // 1. Arrange
        TriangleMesh mesh = buildRow(5);
        SimpleMaterial[] materials = { new SimpleMaterial(), new SimpleMaterial(), new SimpleMaterial() };
        Image[] textures = { new RGBImageUncompressed(), new RGBImageUncompressed() };
        mesh.setMaterials(materials);
        mesh.setMaterialRanges(new int[][] { {1, 2}, {3, 0}, {4, 1} });
        mesh.setTextures(textures);
        // 0 is for triangles without texture
        mesh.setTextureRanges(new int[][] { {2, 2}, {3, 0}, {4, 1} });

        // Action
        RayHit[] hits = new RayHit[5];
        for ( int i = 0; i < 5; i++ ) {
            hits[i] = hitTriangle(mesh, i);
        }

        // Assert
        assertThat(hits).extracting(RayHit::getMaterialIndex)
            .containsExactly(2, 0, 0, 1, 0);
        assertThat(hits).extracting(hit -> (Object)mesh.getTextureOfTriangle(hit.getTriangleIndex()))
            .containsExactly(textures[1], textures[1], null, textures[0], null);
    }

    @Test
    void given_aMeshWithoutRanges_when_hit_then_itGivesItsFirstMaterialAndNoTexture()
    {
        // 1. Arrange
        TriangleMesh mesh = buildRow(1);
        SimpleMaterial[] materials = { new SimpleMaterial(), new SimpleMaterial() };
        mesh.setMaterials(materials);
        mesh.setTextures(new Image[] { new RGBImageUncompressed() });

        // Action
        RayHit hit = hitTriangle(mesh, 0);

        // Assert
        assertThat(hit.getMaterialIndex()).isZero();
        assertThat((Object)mesh.getTextureOfTriangle(hit.getTriangleIndex())).isNull();
    }

    @Test
    void given_allTheAttributes_when_aVertexIsSet_then_itIsReadBack()
    {
        // 1. Arrange
        TriangleMesh mesh = buildRow(2);
        mesh.initVertexNormalsArray();
        mesh.initVertexBinormalsArray();
        mesh.initVertexTangentsArray();
        mesh.initVertexUvsArray();
        Vertex in = new Vertex(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1),
            new Vector3Dd(0, 1, 0), new Vector3Dd(1, 0, 0));
        in.setU(0.25);
        in.setV(0.75);
        Vertex out = new Vertex(new Vector3Dd());

        // Action
        mesh.setVertexAt(4, in);
        mesh.getVertexAt(4, out);

        // Assert
        assertThat(out.getPosition()).isEqualTo(in.getPosition());
        assertThat(out.getNormal()).isEqualTo(in.getNormal());
        assertThat(out.getBinormal()).isEqualTo(in.getBinormal());
        assertThat(out.getTangent()).isEqualTo(in.getTangent());
        assertThat(out.getU()).isEqualTo(0.25);
        assertThat(out.getV()).isEqualTo(0.75);
    }

    @Test
    void given_onlyPositions_when_aVertexIsSet_then_theOtherAttributesAreIgnored()
    {
        // 1. Arrange
        TriangleMesh mesh = buildRow(1);
        Vertex out = new Vertex(new Vector3Dd(), new Vector3Dd(0, 1, 0), 7, 8);

        // Action
        mesh.setVertexAt(1, new Vertex(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 0, 1), 5, 6));
        mesh.getVertexAt(1, out);

        // Assert
        assertThat(out.getPosition()).isEqualTo(new Vector3Dd(1, 2, 3));
        assertThat(out.getNormal()).isEqualTo(new Vector3Dd(0, 1, 0));
        assertThat(out.getU()).isEqualTo(7);
        assertThat(out.getV()).isEqualTo(8);
        assertThat(mesh.getVertexNormals()).isNull();
        assertThat(mesh.getVertexUvs()).isNull();
    }

    @Test
    void given_attributes_when_detached_then_theyAreNotInTheMesh()
    {
        // 1. Arrange
        TriangleMesh mesh = buildRow(1);
        mesh.initVertexColorsArray();
        mesh.initVertexUvsArray();
        mesh.calculateNormals();

        // Action
        mesh.detachColors();
        mesh.detachNormals();
        mesh.detachUvs();

        // Assert
        assertThat(mesh.getVertexColors()).isNull();
        assertThat(mesh.getVertexNormals()).isNull();
        assertThat(mesh.getVertexUvs()).isNull();
    }

    @Test
    void given_aMesh_when_aTriangleIsSet_then_theQueriesUseIt()
    {
        // 1. Arrange
        TriangleMesh mesh = buildRow(2);

        // Action
        mesh.setTriangleAt(0, new Triangle(3, 4, 5));
        boolean hit = mesh.doIntersectionFirstHit(
            new Ray(new Vector3Dd(0.25, 0.25, 5), new Vector3Dd(0, 0, -1)), new RayHit());

        // Assert
        assertThat(hit).isFalse();
    }

    @Test
    void given_aMesh_when_testingContainment_then_onlyThePointsNearATriangleAreInTheLimit()
    {
        // 1. Arrange
        TriangleMesh mesh = buildRow(2);

        // Action
        int near = mesh.doContainmentTest(new Vector3Dd(1.25, 0.25, 0.05), 0.1);
        int far = mesh.doContainmentTest(new Vector3Dd(1.25, 0.25, 0.2), 0.1);

        // Assert
        assertThat(near).isEqualTo(TriangleMesh.LIMIT);
        assertThat(far).isEqualTo(TriangleMesh.OUTSIDE);
    }

    @Test
    void given_materialsAndTextures_when_convertedToText_then_theirRangesAreListed()
    {
        // 1. Arrange
        TriangleMesh plain = buildRow(1);
        TriangleMesh full = buildRow(2);
        full.setMaterials(new SimpleMaterial[] { new SimpleMaterial() });
        full.setMaterialRanges(new int[][] { {2, 0} });
        full.setTextures(new Image[] { new RGBImageUncompressed() });
        full.setTextureRanges(new int[][] { {2, 1} });

        // Action
        String plainText = plain.toString();
        String fullText = full.toString();

        // Assert
        assertThat(plainText).contains("Number of triangles:1", "Number of vertexes:3",
            "No materials", "No textures", "No material ranges", "No texture ranges");
        assertThat(fullText).contains("1 materials", "1 textures", ". 2 -> 0", ". 2 -> 1");
    }
}
