package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Solids built from polygon meshes: with handles, with several shells, and the
meshes which are not a closed oriented surface.
*/
class PolyhedralBoundedSolidMeshConstructionsTest
{
    private static final int SIZE = 8;

    private static int nodeOf(int x, int y, int z)
    {
        return x + SIZE * (y + SIZE * z);
    }

    private static ArrayList<Vector3Dd> createNodes()
    {
        ArrayList<Vector3Dd> nodes = new ArrayList<Vector3Dd>();
        for ( int z = 0; z < SIZE; z++ ) {
            for ( int y = 0; y < SIZE; y++ ) {
                for ( int x = 0; x < SIZE; x++ ) {
                    nodes.add(new Vector3Dd(x, y, z));
                }
            }
        }
        return nodes;
    }

    private static int[] polygonOf(int a, int b, int c, int d)
    {
        return new int[] { a, b, c, d };
    }

    private static int[] triangleOf(int a, int b, int c)
    {
        return new int[] { a, b, c };
    }

    // The cells are characters of rows (x) of layers (y), one after another in z
    private static boolean isFull(String cells, int nx, int ny, int nz, int x, int y, int z)
    {
        if ( x < 0 || y < 0 || z < 0 || x >= nx || y >= ny || z >= nz ) {
            return false;
        }
        return cells.charAt(x + nx * (y + ny * z)) == '#';
    }

    // The squares between the full cells and the empty ones
    private static ArrayList<int[]> boundaryOf(String cells, int nx, int ny, int nz)
    {
        ArrayList<int[]> faces = new ArrayList<int[]>();
        for ( int z = 0; z < nz; z++ ) {
            for ( int y = 0; y < ny; y++ ) {
                for ( int x = 0; x < nx; x++ ) {
                    if ( !isFull(cells, nx, ny, nz, x, y, z) ) {
                        continue;
                    }
                    if ( !isFull(cells, nx, ny, nz, x - 1, y, z) ) {
                        faces.add(polygonOf(nodeOf(x, y, z), nodeOf(x, y, z + 1),
                            nodeOf(x, y + 1, z + 1), nodeOf(x, y + 1, z)));
                    }
                    if ( !isFull(cells, nx, ny, nz, x + 1, y, z) ) {
                        faces.add(polygonOf(nodeOf(x + 1, y, z), nodeOf(x + 1, y + 1, z),
                            nodeOf(x + 1, y + 1, z + 1), nodeOf(x + 1, y, z + 1)));
                    }
                    if ( !isFull(cells, nx, ny, nz, x, y - 1, z) ) {
                        faces.add(polygonOf(nodeOf(x, y, z), nodeOf(x + 1, y, z),
                            nodeOf(x + 1, y, z + 1), nodeOf(x, y, z + 1)));
                    }
                    if ( !isFull(cells, nx, ny, nz, x, y + 1, z) ) {
                        faces.add(polygonOf(nodeOf(x, y + 1, z), nodeOf(x, y + 1, z + 1),
                            nodeOf(x + 1, y + 1, z + 1), nodeOf(x + 1, y + 1, z)));
                    }
                    if ( !isFull(cells, nx, ny, nz, x, y, z - 1) ) {
                        faces.add(polygonOf(nodeOf(x, y, z), nodeOf(x, y + 1, z),
                            nodeOf(x + 1, y + 1, z), nodeOf(x + 1, y, z)));
                    }
                    if ( !isFull(cells, nx, ny, nz, x, y, z + 1) ) {
                        faces.add(polygonOf(nodeOf(x, y, z + 1), nodeOf(x + 1, y, z + 1),
                            nodeOf(x + 1, y + 1, z + 1), nodeOf(x, y + 1, z + 1)));
                    }
                }
            }
        }
        return faces;
    }

    // The Euler characteristic of a surface is 2 for each shell, less 2 for each handle
    private static void expectSolid(String cells, int nx, int ny, int nz, int shells, int handles)
    {
        ArrayList<Vector3Dd> nodes = createNodes();
        ArrayList<int[]> faces = boundaryOf(cells, nx, ny, nz);
        PolyhedralBoundedSolid solid = PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(nodes, faces);
        PolyhedralBoundedSolidTopologySummary summary = PolyhedralBoundedSolidTopologySummary.from(solid);

        assertThat(solid.getPolygonsList().size()).isEqualTo(faces.size());
        assertThat(solid.getEdgesList().size()).isEqualTo(2 * faces.size());
        assertThat(summary.getShellCount()).isEqualTo(shells);
        assertThat(summary.getAdjustedEulerCharacteristic()).isEqualTo(2 * shells - 2 * handles);
        assertThat(summary.hasUniversalContradiction()).isFalse();
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(solid)).isTrue();
    }

    private static void expectRejected(ArrayList<int[]> faces)
    {
        ArrayList<Vector3Dd> nodes = createNodes();
        assertThatThrownBy(() -> PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(nodes, faces)).isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_meshesWithHandles_when_built_then_theTopologyIsTheOneOfTheMesh()
    {
        // One cell, a ring, two holes, four holes, and the edges of a cube
        expectSolid("#", 1, 1, 1, 1, 0);
        expectSolid("####.####", 3, 3, 1, 1, 1);
        expectSolid("######.#.######", 5, 3, 1, 1, 2);
        expectSolid("######.#.#######.#.######", 5, 5, 1, 1, 4);
        expectSolid("####.#####.#...#.#####.####", 3, 3, 3, 1, 5);
    }

    @Test
    void given_ringsAlongTheOtherAxes_when_built_then_theTopologyIsTheSame()
    {
        expectSolid("####.####", 3, 1, 3, 1, 1);
        expectSolid("####.####", 1, 3, 3, 1, 1);
        expectSolid("######.#.#######.#.######", 5, 1, 5, 1, 4);
        expectSolid("######.#.#######.#.######", 1, 5, 5, 1, 4);
    }

    @Test
    void given_severalComponents_when_built_then_eachOneIsAShell()
    {
        // Two cells apart, and a closed cavity inside a cube
        expectSolid("#.#", 3, 1, 1, 2, 0);
        expectSolid("#############.#############", 3, 3, 3, 2, 0);
    }

    @Test
    void given_noFaces_when_built_then_thereIsNoSolid()
    {
        ArrayList<Vector3Dd> nodes = createNodes();
        ArrayList<int[]> faces = new ArrayList<int[]>();
        assertThat(PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(nodes, faces)).isNull();
    }

    @Test
    void given_meshesWhichAreNotAClosedSurface_when_built_then_areRejected()
    {
        // 1. Arrange
        ArrayList<int[]> open = boundaryOf("#", 1, 1, 1);
        open.remove(open.size() - 1);
        ArrayList<int[]> repeatedFace = boundaryOf("#", 1, 1, 1);
        repeatedFace.add(repeatedFace.get(0));
        ArrayList<int[]> twoVertices = boundaryOf("#", 1, 1, 1);
        twoVertices.add(new int[] { 0, 1 });
        ArrayList<int[]> repeatedVertex = new ArrayList<int[]>();
        repeatedVertex.add(triangleOf(0, 0, 1));
        ArrayList<int[]> unknownVertex = new ArrayList<int[]>();
        unknownVertex.add(triangleOf(-1, 0, 1));
        ArrayList<int[]> vertexTooLarge = new ArrayList<int[]>();
        vertexTooLarge.add(triangleOf(SIZE * SIZE * SIZE, 0, 1));

        // Action / Assert
        expectRejected(open);
        expectRejected(repeatedFace);
        expectRejected(twoVertices);
        expectRejected(repeatedVertex);
        expectRejected(unknownVertex);
        expectRejected(vertexTooLarge);
    }
}
