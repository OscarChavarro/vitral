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

import { IOException } from "../../../../../java/io/IOException.js";
import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { SimpleBody } from "../../../environment/scene/SimpleBody.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import type { Image } from "../../../media/image/Image.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { _ImportedBody } from "../_ImportedBody.js";
import { _Reader3dsChunk } from "./_Reader3dsChunk.js";
import { _Reader3dsMaterialLibrary } from "./_Reader3dsMaterialLibrary.js";
import { _Reader3dsMeshBuilder } from "./_Reader3dsMeshBuilder.js";

/**
Port of `vsdk.toolkit.io.geometry.Reader3ds`, the reader of the binary
files of the old 3D Studio for DOS, as described in [PITT1994], [FERC1996]
and [VANV1997].

The file is a tree of chunks (`_Reader3dsChunk`). The reader walks the
branches that hold geometry: main, mesh, materials, object blocks and their
triangle meshes. Each triangle mesh becomes a body with its own materials;
other chunks (lights, cameras, keyframes, editor settings) are skipped.

The file is read from a `PersistenceElement`, as in Java, so the same code
reads a memory buffer, a local file or a resource of a web server. Each chunk
is labeled `chunk`, with its `header` (`id` and `length`), and the content of
the chunks the reader interprets is labeled with its role: `scene`,
`editor`, `material` (with `name`, `ambient`, `diffuse`, `specular`,
`shininess`, `transparency`, `textureMap` and their `color`, `percentage` and
`filename`), `object` (with its `name`, which becomes the name of the
bodies of the object), `triangleMesh`, `vertices` / `vertex`, `texCoords` /
`texCoord`, `faces` / `face` and `materialMapping`, with the names and the
type names (Java's qualified class names) of the Java reader. Elements that
report labels, such as `MonitoredPersistenceElement`, show that tree; the
chunks the reader skips are reported as skipped ranges.

Java's `importEnvironment`, which reads the texture images from a folder, is
in `@vitral/fs`.
*/
export class Reader3ds {
    private static readonly SIMPLE_SCENE = "vsdk.toolkit.environment.scene.SimpleScene";
    private static readonly SIMPLE_BODY = "vsdk.toolkit.environment.scene.SimpleBody";

    /// OWN: part of this object; released with it
    private readonly materials: _Reader3dsMaterialLibrary;

    private constructor(
        textures: ((filename: string) => Image | null) | null,
        private readonly bodies: ArrayList<SimpleBody>,
    ) {
        this.materials = new _Reader3dsMaterialLibrary(textures);
    }

    /**
    Adds to the scene a body for each triangle mesh of the 3DS data, read
    from their start: from the current position of an element that cannot
    seek, which then must be at the start.
    @param sourceRef the 3DS data; the caller closes it
    @param sourceName name of the data, for error messages
    @param textures gives the image of a texture map from the name of its
    file, or null; with no function, the meshes have no textures
    @throws IOException when the data are not a 3DS file or a mesh is not
    consistent
    */
    /// BORROW: `sourceRef`: data of the caller, valid during the read
    /// BORROW: `inoutSimpleSceneRef`: scene of the caller, which receives the imported elements; valid during the
    /// import
    public static read(
        sourceRef: PersistenceElement,
        sourceName: string,
        textures: ((filename: string) => Image | null) | null,
        inoutSimpleSceneRef: SimpleScene,
    ): void {
        _Reader3dsChunk.labeled(sourceRef, _Reader3dsChunk.TYPE, "chunk", () => {
            const main = _Reader3dsChunk.readMain(sourceRef);
            if (main.getId() !== _Reader3dsChunk.ID_MAIN) {
                throw new IOException(
                    '"' + sourceName + "\" is not a 3DS format file, doesn't start with 0x4D4D header chunk.",
                );
            }
            new Reader3ds(textures, inoutSimpleSceneRef.getSimpleBodies()).readMain(main);
            main.skipRest();
        });
    }

    private readMain(main: _Reader3dsChunk): void {
        _Reader3dsChunk.labeled(main.getData(), Reader3ds.SIMPLE_SCENE, "scene", () =>
            main.readSubChunks((chunk) => {
                if (chunk.getId() === _Reader3dsChunk.ID_MESH) {
                    this.readMesh(chunk);
                }
            }),
        );
    }

    private readMesh(mesh: _Reader3dsChunk): void {
        _Reader3dsChunk.labeled(mesh.getData(), Reader3ds.SIMPLE_SCENE, "editor", () =>
            mesh.readSubChunks((chunk) => {
                if (chunk.getId() === _Reader3dsChunk.ID_MATERIAL) {
                    this.materials.read(chunk);
                } else if (chunk.getId() === _Reader3dsChunk.ID_OBJECT_BLOCK) {
                    this.readObjectBlock(chunk);
                }
            }),
        );
    }

    /** An object block is a name followed by the chunks of the object. */
    private readObjectBlock(objectBlock: _Reader3dsChunk): void {
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this function
        const dataRef = objectBlock.getData();
        _Reader3dsChunk.labeled(dataRef, Reader3ds.SIMPLE_BODY, "object", () => {
            const name = dataRef.readAsciiString();
            objectBlock.readSubChunks((chunk) => {
                if (chunk.getId() === _Reader3dsChunk.ID_TRIANGLE_MESH) {
                    /// OWN: handed to list `bodies`
                    const body = _ImportedBody.create(
                        _Reader3dsMeshBuilder.read(chunk, this.materials),
                        _ImportedBody.defaultMaterial(true),
                    );
                    body.setName(name);
                    this.bodies.add(body);
                }
            });
        });
    }
}
