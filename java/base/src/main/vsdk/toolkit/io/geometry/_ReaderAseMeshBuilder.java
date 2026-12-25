package vsdk.toolkit.io.geometry;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.TreeMap;

import vsdk.toolkit.common.dataStructures.ArrayListOfDoubles;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;

/**
Builds the geometry of an ASE `*MESH` block: a triangle mesh for each
smoothing group, so that normals are smoothed only inside a group. A face
of several smoothing groups is in the mesh of each of them; a face without
smoothing group is in group -1.

<p>Each mesh has only the vertices its faces use, in the order the faces use
them, and its faces are sorted by material identifier. Coordinates are
divided by 100.</p>
*/
final class _ReaderAseMeshBuilder
{
    private static final double UNITS_PER_COORDINATE = 100.0;

    private static final class Face
    {
        private final int[] vertices;
        private final int material;

        Face(int[] vertices, int material)
        {
            this.vertices = vertices;
            this.material = material;
        }

        int[] getVertices()
        {
            return vertices;
        }

        int getMaterial()
        {
            return material;
        }
    }

    private final ArrayListOfDoubles positions = new ArrayListOfDoubles(1024);
    private final TreeMap<Integer, ArrayList<Face>> smoothingGroups =
        new TreeMap<Integer, ArrayList<Face>>();

    int numVertices()
    {
        return positions.size() / 3;
    }

    void addVertex(double x, double y, double z)
    {
        positions.add(x);
        positions.add(y);
        positions.add(z);
    }

    void addFace(int a, int b, int c, int[] groups, int material)
    {
        /// OWN: handed to the list of each of its smoothing groups.
        Face face = new Face(new int[] {a, b, c}, material);

        for ( int group : groups ) {
            smoothingGroups
                .computeIfAbsent(group, key -> new ArrayList<Face>())
                .add(face);
        }
    }

    /// OWN (return): new object; the caller holds it.
    TriangleMeshGroup build()
    {
        /// OWN: returned to the caller.
        TriangleMeshGroup meshes = new TriangleMeshGroup();

        for ( ArrayList<Face> faces : smoothingGroups.values() ) {
            meshes.addMesh(buildMesh(faces));
        }
        return meshes;
    }

    /** Faces with a vertex that does not exist are left out. */
    /// OWN (return): new object; the caller holds it.
    private TriangleMesh buildMesh(ArrayList<Face> faces)
    {
        ArrayList<Face> valid = new ArrayList<Face>();
        int[] newIndex = new int[numVertices()];
        int count = 0;
        int i;

        /// BORROW: element of `faces`; valid in this loop.
        for ( Face faceRef : faces ) {
            if ( exist(faceRef.getVertices()) ) {
                valid.add(faceRef);
            }
        }
        valid.sort(Comparator.comparingInt(face -> face.getMaterial()));

        Arrays.fill(newIndex, -1);
        /// BORROW: element of `valid`; valid in this loop.
        for ( Face faceRef : valid ) {
            for ( int vertex : faceRef.getVertices() ) {
                if ( newIndex[vertex] < 0 ) {
                    newIndex[vertex] = count++;
                }
            }
        }

        /// OWN: returned to the caller.
        TriangleMesh mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(count);
        double[] meshPositions = mesh.getVertexPositions();
        for ( i = 0; i < newIndex.length; i++ ) {
            if ( newIndex[i] >= 0 ) {
                for ( int axis = 0; axis < 3; axis++ ) {
                    meshPositions[3 * newIndex[i] + axis] =
                        positions.get(3 * i + axis) / UNITS_PER_COORDINATE;
                }
            }
        }

        mesh.initTriangleArrays(valid.size());
        int[] triangles = mesh.getTriangleIndexes();
        for ( i = 0; i < valid.size(); i++ ) {
            int[] vertices = valid.get(i).getVertices();
            triangles[3 * i] = newIndex[vertices[0]];
            triangles[3 * i + 1] = newIndex[vertices[1]];
            triangles[3 * i + 2] = newIndex[vertices[2]];
        }
        mesh.calculateNormals();
        return mesh;
    }

    private boolean exist(int[] vertices)
    {
        for ( int vertex : vertices ) {
            if ( vertex < 0 || vertex >= numVertices() ) {
                return false;
            }
        }
        return true;
    }
}
