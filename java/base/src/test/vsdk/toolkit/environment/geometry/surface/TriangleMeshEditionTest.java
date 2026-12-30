package vsdk.toolkit.environment.geometry.surface;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Triangle;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Operations of `TriangleMesh` which remove or cut triangles.
*/
class TriangleMeshEditionTest
{
    private static final double EPSILON = 1e-9;

    private static final int[][] CUBE_TRIANGLES = {
        {0, 2, 1}, {1, 2, 3}, {4, 5, 6}, {5, 7, 6},
        {0, 1, 4}, {1, 5, 4}, {2, 6, 3}, {3, 6, 7},
        {0, 4, 2}, {2, 4, 6}, {1, 3, 5}, {3, 7, 5}
    };

    /**
    Cube of side 2 around the origin, with the normals to the outside. The
    texture coordinates and colors are linear functions of the position.
    Triangles 0 to 3 have the material 0, 4 to 7 the 1 and 8 to 11 the 2.
    */
    private static TriangleMesh buildCube()
    {
        Vertex[] vertexes = new Vertex[8];
        Triangle[] triangles = new Triangle[CUBE_TRIANGLES.length];

        for ( int i = 0; i < 8; i++ ) {
            Vector3Dd p = new Vector3Dd((i & 1) * 2 - 1, (i >> 1 & 1) * 2 - 1, (i >> 2) * 2 - 1);
            vertexes[i] = new Vertex(p, p, textureU(p), textureV(p));
        }
        for ( int i = 0; i < triangles.length; i++ ) {
            triangles[i] = new Triangle(CUBE_TRIANGLES[i][0], CUBE_TRIANGLES[i][1], CUBE_TRIANGLES[i][2]);
        }

        TriangleMesh mesh = new TriangleMesh();
        mesh.setVertexes(vertexes, true, true, true, true);
        mesh.setTriangles(triangles);
        mesh.initVertexColorsArray();
        for ( int i = 0; i < 24; i++ ) {
            mesh.getVertexColors()[i] = (mesh.getVertexPositions()[i] + 1) / 2;
        }
        mesh.calculateNormals();
        mesh.setMaterials(new SimpleMaterial[] {
            new SimpleMaterial(), new SimpleMaterial(), new SimpleMaterial() });
        mesh.setMaterialRanges(new int[][] { {4, 0}, {8, 1}, {12, 2} });
        return mesh;
    }

    private static double textureU(Vector3Dd p)
    {
        return p.x() + 2*p.y();
    }

    private static double textureV(Vector3Dd p)
    {
        return p.z() - p.y();
    }

    private static Vector3Dd vertexOf(TriangleMesh mesh, int triangle, int corner)
    {
        int i = mesh.getTriangleIndexes()[3*triangle + corner];
        double[] p = mesh.getVertexPositions();
        return new Vector3Dd(p[3*i], p[3*i+1], p[3*i+2]);
    }

    private static Vector3Dd normalOf(TriangleMesh mesh, int triangle)
    {
        Vector3Dd a = vertexOf(mesh, triangle, 0);
        return vertexOf(mesh, triangle, 1).subtract(a)
            .crossProduct(vertexOf(mesh, triangle, 2).subtract(a));
    }

    private static double areaOf(TriangleMesh mesh)
    {
        double area = 0;
        for ( int i = 0; i < mesh.getNumTriangles(); i++ ) {
            area += normalOf(mesh, i).length() / 2;
        }
        return area;
    }

    private static void assertAttributesFollowThePositions(TriangleMesh mesh)
    {
        Vertex v = new Vertex(new Vector3Dd());

        assertThat(mesh.getVertexUvs()).hasSize(2*mesh.getNumVertices());
        assertThat(mesh.getVertexColors()).hasSize(3*mesh.getNumVertices());
        for ( int i = 0; i < mesh.getNumVertices(); i++ ) {
            mesh.getVertexAt(i, v);
            assertThat(v.getU()).isCloseTo(textureU(v.getPosition()), within(EPSILON));
            assertThat(v.getV()).isCloseTo(textureV(v.getPosition()), within(EPSILON));
            assertThat(2*mesh.getVertexColors()[3*i] - 1).isCloseTo(v.getPosition().x(), within(EPSILON));
            assertThat(2*mesh.getVertexColors()[3*i+1] - 1).isCloseTo(v.getPosition().y(), within(EPSILON));
            assertThat(2*mesh.getVertexColors()[3*i+2] - 1).isCloseTo(v.getPosition().z(), within(EPSILON));
        }
    }

    @ParameterizedTest
    @CsvSource({
        // Area at the side opposite to the normal
        "0, 0, 1, 0, 12",
        "0, 0, 1, -0.5, 16",
        "0, 2, 0, 1, 8",
        "1, 0, 0, -1, 24",
        "1, 0, 0, 1, 4",
        "1, 0, 0, 2, 0",
        "1, 0, 0, -2, 24",
        "1, 1, 0, 0, 12"
    })
    void given_aCube_when_sliced_then_itsAreaIsTheOneOfThePartInside(
        double a, double b, double c, double d, double expectedArea)
    {
        // 1. Arrange
        TriangleMesh mesh = buildCube();
        InfinitePlane plane = new InfinitePlane(a, b, c, d);

        // Action
        mesh.slice(plane);

        // Assert
        // A face on the plane is kept only if its normal is not the one of the plane
        double onPlane = a == 1 && b == 0 && d == -1 ? 4 : 0;
        assertThat(areaOf(mesh)).isCloseTo(expectedArea - onPlane, within(EPSILON));
    }

    @ParameterizedTest
    @CsvSource({
        "1, 2, 3, 0.3",
        "-1, 0.2, 0.1, 0.7",
        "0.3, -0.3, 1, -0.1",
        "1, 1, 1, 1",
        "1, -1, 1, 0",
        "1, 1, 0, 0"
    })
    void given_aCube_when_slicedWithAPlaneAndItsOpposite_then_thePartsCompleteTheCube(
        double a, double b, double c, double d)
    {
        // 1. Arrange
        TriangleMesh inside = buildCube();
        TriangleMesh outside = buildCube();
        InfinitePlane plane = new InfinitePlane(a, b, c, d);

        // Action
        inside.slice(plane);
        outside.slice(new InfinitePlane(-a, -b, -c, -d));

        // Assert
        assertThat(areaOf(inside) + areaOf(outside)).isCloseTo(24, within(EPSILON));
        for ( int i = 0; i < inside.getNumTriangles(); i++ ) {
            Vector3Dd center = vertexOf(inside, i, 0).add(vertexOf(inside, i, 1))
                .add(vertexOf(inside, i, 2)).multiply(1.0/3.0);
            assertThat(normalOf(inside, i).dotProduct(center)).isPositive();
            for ( int k = 0; k < 3; k++ ) {
                assertThat(plane.pointDistance(vertexOf(inside, i, k))).isLessThan(EPSILON);
            }
        }
        assertAttributesFollowThePositions(inside);
        assertAttributesFollowThePositions(outside);
        assertThat(inside.getVertexNormals()).hasSize(3*inside.getNumVertices());
        assertThat(inside.getVertexTangents()).isNull();
        assertThat(inside.getVertexBinormals()).isNull();
    }

    @Test
    void given_aMeshWithMaterials_when_sliced_then_eachTriangleKeepsItsMaterial()
    {
        // 1. Arrange
        TriangleMesh mesh = buildCube();

        // Action
        mesh.slice(new InfinitePlane(1, 2, 3, 0.3));

        // Assert
        int[][] ranges = mesh.getMaterialRanges();
        assertThat(ranges).hasDimensions(3, 2);
        assertThat(ranges[2][0]).isEqualTo(mesh.getNumTriangles());
        int range = 0;
        for ( int i = 0; i < mesh.getNumTriangles(); i++ ) {
            while ( i >= ranges[range][0] ) range++;
            Vector3Dd n = normalOf(mesh, i).normalized();
            // Materials 0, 1 and 2 are for the faces along z, y and x
            double[] axis = {n.z(), n.y(), n.x()};
            assertThat(Math.abs(axis[ranges[range][1]])).isCloseTo(1, within(EPSILON));
        }
    }

    @Test
    void given_aMeshWithUnusedVerticesAndWrongTriangles_when_compacted_then_onlyTheOthersAreLeft()
    {
        // 1. Arrange
        TriangleMesh mesh = buildCube();
        mesh.getVertexSelections()[7] = true;
        double[] normals = mesh.getVertexNormals().clone();
        double[] triangleNormals = mesh.getTriangleNormals().clone();
        // Only the triangles without the vertex 0 are left, and one is wrong
        for ( int i = 0; i < mesh.getNumTriangles(); i++ ) {
            for ( int k = 0; k < 3; k++ ) {
                if ( CUBE_TRIANGLES[i][k] == 0 || i == 1 && k == 1 ) {
                    mesh.getTriangleIndexes()[3*i+k] = i == 0 ? -1 : 100;
                }
            }
        }

        // Action
        mesh.compact();

        // Assert
        assertThat(mesh.getNumVertices()).isEqualTo(7);
        assertThat(mesh.getNumTriangles()).isEqualTo(8);
        assertAttributesFollowThePositions(mesh);
        assertThat(mesh.getVertexNormals()).containsExactly(
            java.util.Arrays.copyOfRange(normals, 3, 24));
        assertThat(mesh.getVertexTangents()).hasSize(21);
        assertThat(mesh.getVertexBinormals()).hasSize(21);
        assertThat(mesh.getVertexSelections())
            .containsExactly(false, false, false, false, false, false, true);
        assertThat(mesh.getMaterialRanges()).isDeepEqualTo(new int[][] { {2, 0}, {5, 1}, {8, 2} });
        assertThat(java.util.Arrays.copyOf(mesh.getTriangleNormals(), 6)).containsExactly(
            java.util.Arrays.copyOfRange(triangleNormals, 6, 12));
    }

    @Test
    void given_anEmptyMesh_when_compacted_then_itIsStillEmpty()
    {
        // 1. Arrange
        TriangleMesh mesh = new TriangleMesh();

        // Action
        mesh.compact();

        // Assert
        assertThat(mesh.getNumVertices()).isZero();
        assertThat(mesh.getNumTriangles()).isZero();
    }

    @Test
    void given_aSelectedVertex_when_removed_then_itsTrianglesAreRemoved()
    {
        // 1. Arrange
        TriangleMesh mesh = buildCube();
        mesh.removeSelectedVertices();
        int withoutSelections = mesh.getNumTriangles();
        mesh.getVertexSelections()[7] = true;

        // Action
        mesh.removeSelectedVertices();

        // Assert
        assertThat(withoutSelections).isEqualTo(12);
        assertThat(mesh.getNumVertices()).isEqualTo(7);
        assertThat(mesh.getNumTriangles()).isEqualTo(9);
        assertThat(mesh.getVertexNormals()).hasSize(21);
        assertThat(mesh.getVertexSelections()).hasSize(7).containsOnly(false);
        assertAttributesFollowThePositions(mesh);
        for ( int i = 0; i < mesh.getNumTriangles(); i++ ) {
            for ( int k = 0; k < 3; k++ ) {
                assertThat(vertexOf(mesh, i, k).dotProduct(new Vector3Dd(1, 1, 1))).isLessThan(3);
            }
        }
    }

    @Test
    void given_wrongNormals_when_reorientated_then_theyPointToTheSideOfTheTriangles()
    {
        // 1. Arrange
        TriangleMesh mesh = buildCube();
        double[] normals = mesh.getVertexNormals();
        double[] expected = normals.clone();
        for ( int i = 0; i < normals.length; i++ ) {
            normals[i] = -normals[i];
        }

        // Action
        mesh.reorientateNormals();

        // Assert
        assertThat(mesh.getVertexNormals()).containsExactly(expected, within(EPSILON));
    }

    @Test
    void given_aMesh_when_cloned_then_theCopyIsIndependent()
        throws CloneNotSupportedException
    {
        // 1. Arrange
        TriangleMesh mesh = buildCube();
        mesh.setName("cube");
        mesh.setDoubleSided(true);
        mesh.getVertexSelections()[2] = true;

        // Action
        TriangleMesh copy = mesh.clone();
        copy.slice(new InfinitePlane(0, 0, 1, 0));

        // Assert
        assertThat(copy.getName()).isEqualTo("cube");
        assertThat(copy.isDoubleSided()).isTrue();
        assertThat(areaOf(copy)).isCloseTo(12, within(EPSILON));
        assertThat(areaOf(mesh)).isCloseTo(24, within(EPSILON));
        assertThat(mesh.getVertexSelections()[2]).isTrue();
    }

    @Test
    void given_oneWrongNormal_when_reorientated_then_theOthersAndTheTrianglesDoNotChange()
    {
        // 1. Arrange
        TriangleMesh mesh = buildCube();
        double[] expected = mesh.getVertexNormals().clone();
        int[] triangles = mesh.getTriangleIndexes().clone();
        for ( int i = 9; i < 12; i++ ) {
            mesh.getVertexNormals()[i] = -expected[i];
        }

        // Action
        mesh.reorientateNormals();

        // Assert
        assertThat(mesh.getVertexNormals()).containsExactly(expected, within(EPSILON));
        assertThat(mesh.getTriangleIndexes()).containsExactly(triangles);
    }
}
