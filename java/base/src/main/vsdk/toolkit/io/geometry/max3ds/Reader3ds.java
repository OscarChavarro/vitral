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

package vsdk.toolkit.io.geometry.max3ds;

import java.io.IOException;
import java.util.ArrayList;
import java.util.function.Function;

import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.io.geometry._ImportedBody;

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

<p>The file is read from a `PersistenceElement`, so the same code reads a
local file, a memory buffer or any other source of bytes. Each chunk is
labeled `chunk`, with its `id` and `length`, and the content of the chunks
the reader interprets is labeled with its role: `scene`, `editor`,
`material` (with `name`, `ambient`, `diffuse`, `specular`, `shininess`,
`transparency`, `textureMap` and their `color`, `percentage` and
`filename`), `object` (with its `name`, which becomes the name of the
bodies of the object), `triangleMesh`, `vertices` /
`vertex`, `texCoords` / `texCoord`, `faces` / `face` and
`materialMapping`. Elements that report labels, such as
`MonitoredPersistenceElement`, show that tree; the chunks the reader skips
are reported as skipped ranges.</p>
*/
public class Reader3ds
{
    private final _Reader3dsMaterialLibrary materials;
    private final ArrayList<SimpleBody> bodies;

    private Reader3ds(Function<String, Image> textures,
        ArrayList<SimpleBody> bodies)
    {
        this.materials = new _Reader3dsMaterialLibrary(textures);
        this.bodies = bodies;
    }

    /**
    Adds to the scene a body for each triangle mesh of the 3DS data, read
    from their start, with the texture images of a folder.
    @param source the 3DS data; the caller closes it
    @param pathname folder of the texture images
    @param sourcename name of the data, for error messages
    @param inoutSimpleScene the scene that receives the bodies
    @throws IOException when the data are not a 3DS file or a mesh is not
    consistent
    */
    public static void
    importEnvironment(PersistenceElement source, String pathname,
        String sourcename, SimpleScene inoutSimpleScene)
        throws IOException
    {
        read(source, sourcename,
            _Reader3dsMaterialLibrary.folderImages(pathname),
            inoutSimpleScene);
    }

    /**
    Adds to the scene a body for each triangle mesh of the 3DS data, read
    from their start: from the current position of an element that cannot
    seek, which then must be at the start.
    @param source the 3DS data; the caller closes it
    @param sourceName name of the data, for error messages
    @param textures gives the image of a texture map from the name of its
    file, or null; with no function, the meshes have no textures
    @throws IOException when the data are not a 3DS file or a mesh is not
    consistent
    */
    public static void read(PersistenceElement source, String sourceName,
        Function<String, Image> textures, SimpleScene inoutSimpleScene)
        throws IOException
    {
        try ( PersistenceLabel label = source.startLabel(
            _Reader3dsChunk.TYPE, "chunk") ) {
            _Reader3dsChunk main = _Reader3dsChunk.readMain(source);
            if ( main.getId() != _Reader3dsChunk.ID_MAIN ) {
                throw new IOException("\"" + sourceName +
                    "\" is not a 3DS format file, doesn't start with " +
                    "0x4D4D header chunk.");
            }
            new Reader3ds(textures, inoutSimpleScene.getSimpleBodies())
                .readMain(main);
            long rest = main.remaining();
            if ( rest > 0 ) {
                source.skip(rest);
            }
        }
    }

    private void readMain(_Reader3dsChunk main) throws IOException
    {
        PersistenceElement data = main.getData();
        try ( PersistenceLabel label = data.startLabel(SimpleScene.class,
            "scene") ) {
            while ( main.hasSubChunk() ) {
                try ( PersistenceLabel l = data.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = main.nextSubChunk();
                    if ( chunk.getId() == _Reader3dsChunk.ID_MESH ) {
                        readMesh(chunk);
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        data.skip(rest);
                    }
                }
            }
        }
    }

    private void readMesh(_Reader3dsChunk mesh) throws IOException
    {
        PersistenceElement data = mesh.getData();
        try ( PersistenceLabel label = data.startLabel(SimpleScene.class,
            "editor") ) {
            while ( mesh.hasSubChunk() ) {
                try ( PersistenceLabel l = data.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = mesh.nextSubChunk();
                    if ( chunk.getId() == _Reader3dsChunk.ID_MATERIAL ) {
                        materials.read(chunk);
                    }
                    else if ( chunk.getId() == _Reader3dsChunk.ID_OBJECT_BLOCK ) {
                        readObjectBlock(chunk);
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        data.skip(rest);
                    }
                }
            }
        }
    }

    /** An object block is a name followed by the chunks of the object. */
    private void readObjectBlock(_Reader3dsChunk objectBlock)
        throws IOException
    {
        PersistenceElement data = objectBlock.getData();
        try ( PersistenceLabel label = data.startLabel(SimpleBody.class,
            "object") ) {
            String name = data.readAsciiString();
            while ( objectBlock.hasSubChunk() ) {
                try ( PersistenceLabel l = data.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = objectBlock.nextSubChunk();
                    if ( chunk.getId() == _Reader3dsChunk.ID_TRIANGLE_MESH ) {
                        SimpleBody body = _ImportedBody.create(
                            _Reader3dsMeshBuilder.read(chunk, materials),
                            _ImportedBody.defaultMaterial(true));
                        body.setName(name);
                        bodies.add(body);
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        data.skip(rest);
                    }
                }
            }
        }
    }
}
