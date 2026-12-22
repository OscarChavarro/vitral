package vsdk.toolkit.io.geometry.obj;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.io.geometry._ImportedBody;

/**
Reader of Alias/Wavefront OBJ files: positions (`v`), normals (`vn`),
texture coordinates (`vt`) and polygons (`f`), cut in fans of triangles, of
objects (`o` or `g`), with the materials of their libraries (`mtllib` and
`usemtl`) and their textures (`usemap`).

<p>The scene gets one body with a group of a triangle mesh for each object
with triangles. The libraries and the textures are files beside the OBJ
file. Positions, normals and texture coordinates are shared by all the
objects, and a face corner gives their indexes as `v`, `v/vt`, `v/vt/vn` or
`v//vn`. Other lines are not used.</p>
*/
public class ReaderObj extends FilePersistenceElement
{
    /** The state of a read. */
    private static final class Reading
    {
        final File file;
        final List<Vector3Dd> positions = new ArrayList<Vector3Dd>();
        final List<Vector3Dd> normals = new ArrayList<Vector3Dd>();
        final List<Vector3Dd> textureCoordinates = new ArrayList<Vector3Dd>();
        final Map<String, RGBAImageUncompressed> textures =
            new HashMap<String, RGBAImageUncompressed>();
        final TriangleMeshGroup group = new TriangleMeshGroup();
        _ReaderObjMaterialLibrary materials = new _ReaderObjMaterialLibrary();
        _ReaderObjMeshBuilder object =
            new _ReaderObjMeshBuilder("OBJ_default_material");

        Reading(File file)
        {
            this.file = file;
        }

        /** Adds the mesh of the object, if it has triangles. */
        void endObject()
        {
            if ( positions.isEmpty() ) {
                return;
            }
            object.useFirstMaterialOf(materials);
            TriangleMesh mesh = object.build(positions, normals,
                textureCoordinates);
            if ( mesh.getNumVertices() > 0 ) {
                group.addMesh(mesh);
            }
        }
    }

    private static TriangleMeshGroup read(File file) throws IOException
    {
        Reading reading = new Reading(file);
        try ( BufferedReader in = new BufferedReader(new FileReader(file)) ) {
            for ( String line = in.readLine(); line != null;
                  line = in.readLine() ) {
                List<String> tokens = _ReaderObjLines.tokens(line);
                if ( !tokens.isEmpty() ) {
                    readLine(reading, tokens, line);
                }
            }
        }
        reading.endObject();
        return reading.group;
    }

    private static void readLine(Reading reading, List<String> tokens,
        String line) throws IOException
    {
        switch ( tokens.get(0) ) {
            case "v":
                reading.positions.add(vector(tokens, 3, line));
                break;
            case "vn":
                reading.normals.add(vector(tokens, 3, line));
                break;
            case "vt":
                reading.textureCoordinates.add(vector(tokens, 2, line));
                break;
            case "f":
                List<_ReaderObjVertex> corners =
                    new ArrayList<_ReaderObjVertex>();
                for ( String token : tokens.subList(1, tokens.size()) ) {
                    corners.add(_ReaderObjVertex.parse(token));
                }
                reading.object.addPolygon(corners);
                break;
            case "mtllib":
                reading.materials = _ReaderObjMaterialLibrary.read(
                    sibling(reading.file, argument(tokens, line)));
                break;
            case "usemtl":
                reading.object.useMaterial(
                    reading.materials.get(argument(tokens, line)));
                break;
            case "usemap":
                reading.object.useTexture(
                    texture(reading, argument(tokens, line)));
                break;
            case "o": case "g":
                String name = tokens.size() > 1 ? tokens.get(1) :
                    reading.object.getName();
                if ( reading.positions.isEmpty() ) {
                    // Before the first position, the object only gets a name
                    reading.object.setName(name);
                }
                else {
                    reading.endObject();
                    reading.object = new _ReaderObjMeshBuilder(name);
                }
                break;
            default:
                // comments, smoothing groups and other statements
                break;
        }
    }

    /** The name after the keyword. */
    private static String argument(List<String> tokens, String line)
        throws IOException
    {
        return _ReaderObjLines.token(tokens, 1, line);
    }

    /**
    The texture of a file beside the OBJ file, read once; null for
    `(null)` and for files that cannot be read.
    */
    private static RGBAImageUncompressed texture(Reading reading, String name)
    {
        if ( !reading.textures.containsKey(name) ) {
            RGBAImageUncompressed texture = null;
            if ( !name.equals("(null)") ) {
                try {
                    texture = ImagePersistence.importRGBA(
                        sibling(reading.file, name));
                }
                catch ( Exception e ) {
                    texture = null;
                }
            }
            reading.textures.put(name, texture);
        }
        return reading.textures.get(name);
    }

    private static File sibling(File file, String name)
    {
        return new File(file.getAbsoluteFile().getParentFile(), name);
    }

    /** The vector of the first numbers after the keyword; 0 for the rest. */
    private static Vector3Dd vector(List<String> tokens, int count,
        String line) throws IOException
    {
        double[] values = new double[3];
        for ( int i = 0; i < count; i++ ) {
            try {
                values[i] = Double.parseDouble(
                    _ReaderObjLines.token(tokens, i + 1, line));
            }
            catch ( NumberFormatException e ) {
                throw _ReaderObjLines.malformed(line);
            }
        }
        if ( count < 3 && tokens.size() > 3 ) {
            try {
                values[2] = Double.parseDouble(tokens.get(3));
            }
            catch ( NumberFormatException e ) {
                values[2] = 0.0;
            }
        }
        return new Vector3Dd(values[0], values[1], values[2]);
    }

    /**
    Adds to the scene a body with the meshes of the file.
    @throws IOException when the file cannot be read, or a line has fewer
    numbers than its keyword needs or a malformed number
    */
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutSimpleScene)
        throws Exception
    {
        inoutSimpleScene.getSimpleBodies().add(_ImportedBody.create(
            read(inSceneFileFd), _ImportedBody.defaultMaterial(false)));
    }
}
