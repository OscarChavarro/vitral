package vsdk.toolkit.io.geometry.vtk;

import java.io.BufferedInputStream;
import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.util.Arrays;

import vsdk.toolkit.common.dataStructures.ArrayListOfInts;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.Vertex;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleStripMesh;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

/**
Reader of binary legacy VTK polygonal data files (.vtk), as WriterVtk writes
them.

<p>After the header (`# vtk DataFile Version`, a title, `BINARY` and a
`DATASET` line) come sections that start with a text line: `POINTS n float`,
`TRIANGLE_STRIPS n size`, `POLYGONS n size`, `CELL_DATA n` (ignored) and
`POINT_DATA n` followed by `NORMALS name float`. Numbers are big endian;
points are divided by 1000. The triangle strips become a body with a
triangle strip mesh, and the polygons a body with a triangle mesh, where
polygons of more than three points are split in fans of triangles. Vertex
normals come from the file, or are computed when it has none.</p>
*/
public class ReaderVtk extends FilePersistenceElement
{
    private static final double UNITS_PER_COORDINATE = 1000.0;

    private final DataInputStream input;
    private double[] points = new double[0];
    private double[] normals = null;
    private int[] strips = null;
    private int[] polygons = null;

    private ReaderVtk(DataInputStream input)
    {
        this.input = input;
    }

    /**
    Adds to the scene a body for the triangle strips and another for the
    polygons of the file.
    @throws IOException when the file is not binary VTK polygonal data or has
    a section this reader does not know
    */
    /// BORROW: `inoutSimpleSceneRef`: valid during the call.
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutSimpleSceneRef)
        throws Exception
    {
        try ( DataInputStream input = new DataInputStream(new BufferedInputStream(
                  new FileInputStream(inSceneFileFd))) ) {
            ReaderVtk reader = new ReaderVtk(input);
            reader.readHeader();
            while ( input.available() > 0 ) {
                reader.readSection(readAsciiLine(input));
            }
            reader.addBodies(inoutSimpleSceneRef);
        }
    }

    private void readHeader() throws Exception
    {
        if ( !readAsciiLine(input).startsWith("# vtk DataFile Version ") ) {
            throw new IOException("Not a VTK file: bad header");
        }
        readAsciiLine(input);
        String mode = readAsciiLine(input);
        if ( !mode.startsWith("BINARY") ) {
            throw new IOException("VTK data in " + mode +
                " mode; only BINARY is supported");
        }
        if ( !readAsciiLine(input).startsWith("DATASET") ) {
            throw new IOException("VTK file without DATASET");
        }
    }

    private void readSection(String line) throws Exception
    {
        String[] words = line.trim().split("\\s+");

        switch ( words[0] ) {
          case "POINTS":
            points = readFloats(3 * count(words, 1), words, 2);
            for ( int i = 0; i < points.length; i++ ) {
                points[i] /= UNITS_PER_COORDINATE;
            }
            break;
          case "TRIANGLE_STRIPS":
            strips = readIntegers(count(words, 2));
            break;
          case "POLYGONS":
            polygons = readIntegers(count(words, 2));
            break;
          case "CELL_DATA":
            break;
          case "POINT_DATA":
            int numNormals = count(words, 1);
            String[] data = readAsciiLine(input).trim().split("\\s+");
            if ( !data[0].equals("NORMALS") ) {
                throw new IOException("VTK point data " + data[0] +
                    " is not supported, only NORMALS");
            }
            normals = readFloats(3 * numNormals, data, 2);
            break;
          default:
            throw new IOException("VTK section \"" + line +
                "\" is not supported");
        }
    }

    private static int count(String[] words, int index) throws IOException
    {
        if ( words.length <= index ) {
            throw new IOException("VTK section " + words[0] +
                " misses its size");
        }
        try {
            return Integer.parseInt(words[index]);
        }
        catch ( NumberFormatException e ) {
            throw new IOException("VTK section " + words[0] + " has the size " +
                words[index]);
        }
    }

    /** Floats, and the end of line after them. */
    private double[] readFloats(int count, String[] words, int typeIndex)
        throws Exception
    {
        if ( words.length <= typeIndex || !words[typeIndex].startsWith("float") ) {
            throw new IOException("VTK section " + words[0] +
                " is not of type float");
        }
        double[] values = new double[count];
        for ( int i = 0; i < count; i++ ) {
            values[i] = input.readFloat();
        }
        readAsciiLine(input);
        return values;
    }

    /** 32-bit integers, and the end of line after them. */
    private int[] readIntegers(int count) throws Exception
    {
        int[] values = new int[count];

        for ( int i = 0; i < count; i++ ) {
            values[i] = input.readInt();
        }
        readAsciiLine(input);
        return values;
    }

    /// BORROW: `sceneRef`: valid during the call.
    private void addBodies(SimpleScene sceneRef)
    {
        if ( strips != null ) {
            /// OWN: handed to `body`.
            TriangleStripMesh mesh = new TriangleStripMesh();
            mesh.setVertexes(vertices());
            mesh.setStrips(cells(strips));
            sceneRef.getSimpleBodies().add(body(mesh));
        }
        if ( polygons != null ) {
            sceneRef.getSimpleBodies().add(body(triangleMesh()));
        }
    }

    /// OWN: `geometry`: ownership passes to `setGeometry`.
    /// OWN (return): new object; the caller holds it.
    private static SimpleBody body(Geometry geometry)
    {
        /// OWN: returned to the caller.
        SimpleBody body = new SimpleBody();

        body.setGeometry(geometry);
        return body;
    }

    /** Vertices with the normals of the file, or (0, 0, 1). */
    private Vertex[] vertices()
    {
        Vertex[] vertices = new Vertex[points.length / 3];
        int i;

        for ( i = 0; i < vertices.length; i++ ) {
            Vector3Dd normal = normals != null && 3 * i + 2 < normals.length ?
                new Vector3Dd(normals[3 * i], normals[3 * i + 1],
                    normals[3 * i + 2]) :
                new Vector3Dd(0, 0, 1);
            vertices[i] = new Vertex(new Vector3Dd(points[3 * i],
                points[3 * i + 1], points[3 * i + 2]), normal);
        }
        return vertices;
    }

    /** The cells of a list made of a size and that many indexes each. */
    private static int[][] cells(int[] list)
    {
        int count = 0;
        int i;

        for ( i = 0; i < list.length; i += Math.max(list[i], 0) + 1 ) {
            count++;
        }
        int[][] cells = new int[count][];
        for ( i = 0, count = 0; i < list.length;
              i += Math.max(list[i], 0) + 1 ) {
            cells[count++] = Arrays.copyOfRange(list, i + 1,
                Math.min(list.length, i + 1 + Math.max(list[i], 0)));
        }
        return cells;
    }

    /// OWN (return): new object; the caller holds it.
    private TriangleMesh triangleMesh()
    {
        /// OWN: returned to the caller.
        TriangleMesh mesh = new TriangleMesh();
        ArrayListOfInts triangles = new ArrayListOfInts(
            Math.max(polygons.length, 1));

        for ( int[] polygon : cells(polygons) ) {
            for ( int j = 1; j + 1 < polygon.length; j++ ) {
                triangles.add(polygon[0]);
                triangles.add(polygon[j]);
                triangles.add(polygon[j + 1]);
            }
        }
        mesh.setVertexes(vertices(), true, false, false, false);
        double[] fileNormals = mesh.getVertexNormals().clone();
        mesh.initTriangleArrays(triangles.size() / 3);
        int[] indexes = mesh.getTriangleIndexes();
        for ( int i = 0; i < indexes.length; i++ ) {
            indexes[i] = triangles.get(i);
        }
        mesh.calculateNormals();
        if ( normals != null ) {
            System.arraycopy(fileNormals, 0, mesh.getVertexNormals(), 0,
                fileNormals.length);
        }
        return mesh;
    }
}
