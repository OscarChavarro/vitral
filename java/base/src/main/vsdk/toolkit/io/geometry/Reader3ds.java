//= References:                                                             =
//= [FERC1996] Fercoq, Robin. "3D Studio SimpleMaterial Library File Format",     =
//=     internet document posted at alt.3d and alt.3d-studio                =
//=     (usenet lists), revision 0.1, may 1996                              =
//= [PITT1994] Pitts, Jim. "3D Studio File Format", internet document       =
//=     posted at alt.3d and alt.3d-studio (usenet lists), december 1994    =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

package vsdk.toolkit.io.geometry;

import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;

import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;

/**
The class Reader3ds provides 3DStudio loading functionality.  The .3ds
fileformat was the original binary fileformat for ancient 3DStudio program
from Kinetix/Discreet originally deployed for the PC/DOS platform.  The
format was later upgraded to .MAX (not compatible) in windows version of
the program, known as "3DStudio MAX". However, current versions of 3DStudio
MAX support backward compatibility importing and exporting to old 3DStudio
format, and several files exists today persisted in this format.

This is currently a Java/VitralSDK based implementation of the algorithms
and data structures as described in [PITT1994], [FERC1996] and [VANV1997].

<p>The file is a tree of chunks (`_Reader3dsChunk`). The reader walks the
branches that hold geometry: main, mesh, materials, object blocks and their
triangle meshes. Each triangle mesh becomes a body with its own materials;
other chunks (lights, cameras, keyframes, editor settings) are skipped.</p>
*/
public class Reader3ds extends FilePersistenceElement
{
    private final _Reader3dsMaterialLibrary materials;
    private final ArrayList<SimpleBody> bodies;

    private Reader3ds(String folder, ArrayList<SimpleBody> bodies)
    {
        this.materials = new _Reader3dsMaterialLibrary(folder);
        this.bodies = bodies;
    }

    /**
    Adds to the scene a body for each triangle mesh of the 3DS stream, and
    closes the stream.
    @param is the 3DS stream
    @param pathname folder of the texture images
    @param sourcename name of the stream, for error messages
    @param inoutSimpleScene the scene that receives the bodies
    @throws IOException when the stream is not a 3DS file or a mesh is not
    consistent
    */
    public static void
    importEnvironment(InputStream is, String pathname, String sourcename,
        SimpleScene inoutSimpleScene)
        throws Exception
    {
        try {
            _Reader3dsChunk main = _Reader3dsChunk.read(is);
            if ( main.id != _Reader3dsChunk.ID_MAIN ) {
                throw new IOException("\"" + sourcename +
                    "\" is not a 3DS format file, doesn't start with " +
                    "0x4D4D header chunk.");
            }
            new Reader3ds(pathname, inoutSimpleScene.getSimpleBodies())
                .readMain(main);
        }
        finally {
            is.close();
        }
    }

    private void readMain(_Reader3dsChunk main) throws Exception
    {
        while ( main.hasSubChunk() ) {
            _Reader3dsChunk chunk = main.nextSubChunk();
            if ( chunk.id == _Reader3dsChunk.ID_MESH ) {
                readMesh(chunk);
            }
        }
    }

    private void readMesh(_Reader3dsChunk mesh) throws Exception
    {
        while ( mesh.hasSubChunk() ) {
            _Reader3dsChunk chunk = mesh.nextSubChunk();
            if ( chunk.id == _Reader3dsChunk.ID_MATERIAL ) {
                materials.read(chunk);
            }
            else if ( chunk.id == _Reader3dsChunk.ID_OBJECT_BLOCK ) {
                readObjectBlock(chunk);
            }
        }
    }

    /** An object block is a name followed by the chunks of the object. */
    private void readObjectBlock(_Reader3dsChunk objectBlock)
        throws Exception
    {
        objectBlock.readString();
        while ( objectBlock.hasSubChunk() ) {
            _Reader3dsChunk chunk = objectBlock.nextSubChunk();
            if ( chunk.id == _Reader3dsChunk.ID_TRIANGLE_MESH ) {
                bodies.add(_ImportedBody.create(
                    _Reader3dsMeshBuilder.read(chunk, materials),
                    _ImportedBody.defaultMaterial(true)));
            }
        }
    }

}
