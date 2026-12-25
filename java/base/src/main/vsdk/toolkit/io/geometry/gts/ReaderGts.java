package vsdk.toolkit.io.geometry.gts;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.IOException;

import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.geometry._ImportedBody;

/**
Reader of GNU Triangulated Surface files (.gts), as WriterGts writes them.

<p>The first line has the number of vertices, edges and triangles. Then come
a line for each vertex (x y z), for each edge (the numbers of its two
vertices, from 1) and for each triangle (the numbers of its three edges,
from 1); a triangle starts at the vertex its third and first edges share.
Lines that start with `#` are comments. The surface becomes a body with a
triangle mesh.</p>
*/
public class ReaderGts extends FilePersistenceElement
{
    private final BufferedReader reader;
    private int lineNumber = 0;

    private ReaderGts(BufferedReader reader)
    {
        this.reader = reader;
    }

    /**
    Adds to the scene a body with the surface of the file.
    @throws IOException when a line is missing or malformed, or the edges of
    a triangle do not close it
    */
    /// BORROW: `inoutSimpleSceneRef`: valid during the call.
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutSimpleSceneRef)
        throws Exception
    {
        try ( BufferedReader in =
                  new BufferedReader(new FileReader(inSceneFileFd)) ) {
            /// OWN: handed to the new body.
            TriangleMesh mesh = new ReaderGts(in).readSurface();
            inoutSimpleSceneRef.getSimpleBodies().add(
                _ImportedBody.create(mesh,
                    _ImportedBody.defaultMaterial(false)));
        }
    }

    /// OWN (return): new object; the caller holds it.
    private TriangleMesh readSurface() throws IOException
    {
        long[] header = readIntegers(3);
        int numVertices = (int)header[0];
        int[][] edges = new int[(int)header[1]][];
        int numTriangles = (int)header[2];
        /// OWN: returned to the caller.
        TriangleMesh mesh = new TriangleMesh();
        int i;

        mesh.initVertexPositionsArray(numVertices);
        double[] positions = mesh.getVertexPositions();
        for ( i = 0; i < numVertices; i++ ) {
            String[] values = readValues(3);
            for ( int axis = 0; axis < 3; axis++ ) {
                positions[3 * i + axis] = parseDouble(values[axis]);
            }
        }
        for ( i = 0; i < edges.length; i++ ) {
            long[] ends = readIntegers(2);
            edges[i] = new int[] {(int)ends[0] - 1, (int)ends[1] - 1};
        }

        mesh.initTriangleArrays(numTriangles);
        int[] triangles = mesh.getTriangleIndexes();
        for ( i = 0; i < numTriangles; i++ ) {
            long[] sides = readIntegers(3);
            int[] a = edge(edges, sides[0]);
            int[] b = edge(edges, sides[1]);
            int[] c = edge(edges, sides[2]);
            triangles[3 * i] = sharedVertex(c, a);
            triangles[3 * i + 1] = sharedVertex(a, b);
            triangles[3 * i + 2] = sharedVertex(b, c);
        }
        mesh.calculateNormals();
        return mesh;
    }

    private int[] edge(int[][] edges, long number) throws IOException
    {
        if ( number < 1 || number > edges.length ) {
            throw error("refers to edge " + number + " of " + edges.length);
        }
        return edges[(int)number - 1];
    }

    /** The vertex where two consecutive edges of a triangle meet. */
    private int sharedVertex(int[] first, int[] second) throws IOException
    {
        for ( int vertex : first ) {
            if ( vertex == second[0] || vertex == second[1] ) {
                return vertex;
            }
        }
        throw error("has two edges without a common vertex");
    }

    /** The first values of the next line that is not a comment. */
    private String[] readValues(int count) throws IOException
    {
        String line;

        do {
            line = reader.readLine();
            lineNumber++;
            if ( line == null ) {
                throw new IOException("GTS file ends at line " + lineNumber);
            }
            line = line.trim();
        } while ( line.isEmpty() || line.startsWith("#") );

        String[] values = line.split("\\s+");
        if ( values.length < count ) {
            throw error("has " + values.length + " values instead of " +
                count);
        }
        return values;
    }

    private long[] readIntegers(int count) throws IOException
    {
        String[] values = readValues(count);
        long[] integers = new long[count];
        int i;

        for ( i = 0; i < count; i++ ) {
            try {
                integers[i] = Long.parseLong(values[i]);
            }
            catch ( NumberFormatException e ) {
                throw error("has \"" + values[i] +
                    "\" where an integer is expected");
            }
        }
        return integers;
    }

    private double parseDouble(String value) throws IOException
    {
        try {
            return Double.parseDouble(value);
        }
        catch ( NumberFormatException e ) {
            throw error("has \"" + value + "\" where a number is expected");
        }
    }

    private IOException error(String problem)
    {
        return new IOException("GTS line " + lineNumber + " " + problem);
    }
}
