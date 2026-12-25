package vsdk.toolkit.io.geometry;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.io.IOException;
import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

/**
Reader of ASCII scene export files (.ase) of 3D Studio MAX.

<p>An ASE file is a tree of nodes, one per line (`_ReaderAseLine`); a node
that ends with `{` holds the nodes up to the matching `}`. Each
`*GEOMOBJECT` with a `*MESH` becomes a body named after its `*NODE_NAME`,
with the geometry that `_ReaderAseMeshBuilder` makes from its vertex and
face lists. The objects inside `*GROUP` blocks are read too. Materials,
transformations, lights, cameras and animation are not imported.</p>
*/
public class ReaderAse extends FilePersistenceElement
{
    private final BufferedReader reader;
    /// OWN: bodies read; they pass to the scene when the file is accepted.
    private final ArrayList<SimpleBody> bodies;
    private int lineNumber = 0;

    private ReaderAse(BufferedReader reader, ArrayList<SimpleBody> bodies)
    {
        this.reader = reader;
        this.bodies = bodies;
    }

    /**
    Adds to the scene a body for each mesh of the file.
    @throws IOException when a vertex or face line is malformed, or the
    vertices are not numbered in order
    */
    /// BORROW: `inoutSimpleSceneRef`: valid during the call.
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutSimpleSceneRef)
        throws Exception
    {
        try ( BufferedReader in =
                  new BufferedReader(new FileReader(inSceneFileFd)) ) {
            new ReaderAse(in, inoutSimpleSceneRef.getSimpleBodies()).readNodes();
        }
    }

    /** The next line that is not blank, or null at the end of the file. */
    private _ReaderAseLine nextLine() throws IOException
    {
        String text;

        while ( (text = reader.readLine()) != null ) {
            lineNumber++;
            _ReaderAseLine line = _ReaderAseLine.parse(text, lineNumber);
            if ( !line.getKey().isEmpty() ) {
                return line;
            }
        }
        return null;
    }

    /** The next line inside the current block, or null at its end. */
    private _ReaderAseLine nextLineInBlock() throws IOException
    {
        _ReaderAseLine line = nextLine();

        return line == null || line.closesBlock() ? null : line;
    }

    /** Skips the block that the line opens, if it opens one. */
    private void skipBlock(_ReaderAseLine line) throws IOException
    {
        _ReaderAseLine inner;

        if ( line.isOpensBlock() ) {
            while ( (inner = nextLineInBlock()) != null ) {
                skipBlock(inner);
            }
        }
    }

    /** Reads the nodes up to the end of the current block or file. */
    private void readNodes() throws IOException
    {
        _ReaderAseLine line;

        while ( (line = nextLineInBlock()) != null ) {
            if ( line.getKey().equals("*GEOMOBJECT") && line.isOpensBlock() ) {
                readGeometricObject();
            }
            else if ( line.getKey().equals("*GROUP") && line.isOpensBlock() ) {
                readNodes();
            }
            else {
                skipBlock(line);
            }
        }
    }

    private void readGeometricObject() throws IOException
    {
        _ReaderAseLine line;
        String name = null;
        /// OWN: handed to the new body; null when the object has no mesh.
        TriangleMeshGroup geometry = null;

        while ( (line = nextLineInBlock()) != null ) {
            if ( line.getKey().equals("*NODE_NAME") ) {
                name = line.value(0);
            }
            else if ( line.getKey().equals("*MESH") && line.isOpensBlock() ) {
                geometry = readMesh();
            }
            else {
                skipBlock(line);
            }
        }
        if ( geometry != null ) {
            /// OWN: handed to list `bodies`.
            SimpleBody body = _ImportedBody.create(geometry,
                _ImportedBody.defaultMaterial(false));
            if ( name != null ) {
                body.setName(name);
            }
            bodies.add(body);
        }
    }

    /// OWN (return): new object; the caller holds it.
    private TriangleMeshGroup readMesh() throws IOException
    {
        _ReaderAseMeshBuilder mesh = new _ReaderAseMeshBuilder();
        _ReaderAseLine line;

        while ( (line = nextLineInBlock()) != null ) {
            if ( line.getKey().equals("*MESH_VERTEX_LIST") && line.isOpensBlock() ) {
                readVertexList(mesh);
            }
            else if ( line.getKey().equals("*MESH_FACE_LIST") && line.isOpensBlock() ) {
                readFaceList(mesh);
            }
            else {
                skipBlock(line);
            }
        }
        return mesh.build();
    }

    /** `*MESH_VERTEX index x y z`, with the indexes in order from 0. */
    private void readVertexList(_ReaderAseMeshBuilder mesh) throws IOException
    {
        _ReaderAseLine line;

        while ( (line = nextLineInBlock()) != null ) {
            if ( !line.getKey().equals("*MESH_VERTEX") ) {
                skipBlock(line);
                continue;
            }
            if ( line.intValue(0) != mesh.numVertices() ) {
                throw line.error("is vertex " + line.intValue(0) +
                    " where vertex " + mesh.numVertices() + " is expected");
            }
            mesh.addVertex(line.doubleValue(1), line.doubleValue(2),
                line.doubleValue(3));
        }
    }

    /**
    `*MESH_FACE n: A: a B: b C: c AB: 1 BC: 1 CA: 1 *MESH_SMOOTHING g1,g2
    *MESH_MTLID m`. The smoothing groups may be missing, and the material
    is 0 when it is missing.
    */
    private void readFaceList(_ReaderAseMeshBuilder mesh) throws IOException
    {
        _ReaderAseLine line;

        while ( (line = nextLineInBlock()) != null ) {
            if ( !line.getKey().equals("*MESH_FACE") ) {
                skipBlock(line);
                continue;
            }
            int material = line.indexAfter("*MESH_MTLID") < 0 ? 0 :
                line.intValue(line.indexAfter("*MESH_MTLID"));
            mesh.addFace(vertexOfFace(line, "A:"), vertexOfFace(line, "B:"),
                vertexOfFace(line, "C:"), smoothingGroups(line), material);
        }
    }

    private static int vertexOfFace(_ReaderAseLine line, String label)
        throws IOException
    {
        int index = line.indexAfter(label);

        if ( index < 0 ) {
            throw line.error("misses the vertex " + label);
        }
        return line.intValue(index);
    }

    private static int[] smoothingGroups(_ReaderAseLine line)
        throws IOException
    {
        int index = line.indexAfter("*MESH_SMOOTHING");

        if ( index < 0 || line.value(index).startsWith("*") ) {
            return new int[] {-1};
        }
        String[] groups = line.value(index).split(",");
        int[] values = new int[groups.length];
        int i;
        for ( i = 0; i < groups.length; i++ ) {
            try {
                values[i] = Integer.parseInt(groups[i]);
            }
            catch ( NumberFormatException e ) {
                throw line.error("has the smoothing groups \"" +
                    line.value(index) + "\"");
            }
        }
        return values;
    }

}
