package vsdk.toolkit.io.geometry;

import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.zip.GZIPInputStream;

import vsdk.toolkit.common.dataStructures.ArrayListOfInts;
import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

/**
Reader of the geometry of VRML 97 files (.wrl), plain or compressed with
gzip.

<p>Each `Shape` whose geometry is an `IndexedFaceSet` becomes a body with a
triangle mesh: the polygons of `coordIndex` are split in fans of triangles,
and the colors of a `Color` node are kept as vertex colors when there is one
for each point. Shapes are found inside every node with `children`
(`Transform`, `Group`, `Collision`...). A `Transform` places its children
with its `translation` and `rotation`; its `scale`, `center` and
`scaleOrientation` are not applied. Appearances, lights, cameras and the
other geometry nodes are not imported.</p>
*/
public class ReaderVrml extends FilePersistenceElement
{
    private final ArrayList<SimpleBody> bodies;

    private ReaderVrml(ArrayList<SimpleBody> bodies)
    {
        this.bodies = bodies;
    }

    /**
    Adds to the scene a body for each indexed face set of the file.
    @throws IOException when the file is not VRML or its syntax is wrong
    */
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutSimpleScene)
        throws Exception
    {
        String text = readText(inSceneFileFd);

        if ( !text.startsWith("#") ) {
            throw new IOException("\"" + inSceneFileFd +
                "\" is not a VRML file: it does not start with a #VRML line");
        }
        ReaderVrml reader = new ReaderVrml(inoutSimpleScene.getSimpleBodies());
        for ( _ReaderVrmlNode node : _ReaderVrmlParser.parse(text) ) {
            reader.readNode(node, new Matrix4x4d());
        }
    }

    /** The text of the file, which may be compressed with gzip. */
    private static String readText(File file) throws IOException
    {
        try ( InputStream in =
                  new BufferedInputStream(new FileInputStream(file)) ) {
            in.mark(2);
            boolean compressed = in.read() == 0x1F && in.read() == 0x8B;
            in.reset();
            InputStream content = compressed ? new GZIPInputStream(in) : in;
            return new String(content.readAllBytes(), StandardCharsets.UTF_8);
        }
    }

    /** Reads a node placed by the transformation. */
    private void readNode(_ReaderVrmlNode node, Matrix4x4d transformation)
        throws IOException
    {
        if ( node.type.equals("Shape") ) {
            readShape(node, transformation);
            return;
        }
        Matrix4x4d placement = transformation;
        if ( node.type.equals("Transform") ) {
            double[] t = node.numbers("translation", 0, 0, 0);
            double[] r = node.numbers("rotation", 0, 0, 1, 0);
            placement = transformation
                .multiply(new Matrix4x4d().translation(t[0], t[1], t[2]))
                .multiply(new Matrix4x4d().axisRotation(r[3], r[0], r[1],
                    r[2]));
        }
        for ( _ReaderVrmlNode child : node.nodes("children") ) {
            readNode(child, placement);
        }
    }

    private void readShape(_ReaderVrmlNode shape, Matrix4x4d transformation)
        throws IOException
    {
        _ReaderVrmlNode geometry = shape.node("geometry");

        if ( geometry == null || !geometry.type.equals("IndexedFaceSet") ) {
            return;
        }
        bodies.add(_ImportedBody.create(indexedFaceSet(geometry),
            transformation, _ImportedBody.defaultMaterial(false)));
    }

    private static TriangleMesh indexedFaceSet(_ReaderVrmlNode faceSet)
        throws IOException
    {
        TriangleMesh mesh = new TriangleMesh();
        _ReaderVrmlNode coordinate = faceSet.node("coord");
        _ReaderVrmlNode color = faceSet.node("color");
        double[] points = coordinate == null ? new double[0] :
            coordinate.numbers("point");
        int numPoints = points.length / 3;

        mesh.initVertexPositionsArray(numPoints);
        System.arraycopy(points, 0, mesh.getVertexPositions(), 0,
            3 * numPoints);
        if ( color != null && faceSet.bool("colorPerVertex", true) &&
             !faceSet.hasField("colorIndex") ) {
            double[] colors = color.numbers("color");
            if ( colors.length == 3 * numPoints ) {
                mesh.initVertexColorsArray();
                System.arraycopy(colors, 0, mesh.getVertexColors(), 0,
                    colors.length);
            }
        }

        int[] triangles = fanTriangles(faceSet.numbers("coordIndex"),
            numPoints);
        mesh.initTriangleArrays(triangles.length / 3);
        System.arraycopy(triangles, 0, mesh.getTriangleIndexes(), 0,
            triangles.length);
        mesh.calculateNormals();
        return mesh;
    }

    /**
    Splits each polygon of the index list in a fan of triangles around its
    first point. Polygons end with -1 or with the list; polygons with less
    than three points or with points that do not exist are left out.
    */
    private static int[] fanTriangles(double[] indexes, int numPoints)
    {
        ArrayListOfInts triangles = new ArrayListOfInts(
            Math.max(3 * indexes.length, 1));
        int start = 0;
        int i;
        int j;

        for ( i = 0; i <= indexes.length; i++ ) {
            if ( i < indexes.length && indexes[i] != -1 ) {
                continue;
            }
            if ( i - start >= 3 && pointsExist(indexes, start, i, numPoints) ) {
                for ( j = start + 1; j + 1 < i; j++ ) {
                    triangles.add((int)indexes[start]);
                    triangles.add((int)indexes[j]);
                    triangles.add((int)indexes[j + 1]);
                }
            }
            start = i + 1;
        }

        int[] result = new int[triangles.size()];
        for ( i = 0; i < result.length; i++ ) {
            result[i] = triangles.get(i);
        }
        return result;
    }

    private static boolean pointsExist(double[] indexes, int start, int end,
        int numPoints)
    {
        int i;

        for ( i = start; i < end; i++ ) {
            if ( indexes[i] < 0 || indexes[i] >= numPoints ) {
                return false;
            }
        }
        return true;
    }
}
