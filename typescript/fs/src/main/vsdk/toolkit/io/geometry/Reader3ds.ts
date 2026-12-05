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

import { IOException } from "@vitral/base/java/io/IOException";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import type { ArrayList } from "@vitral/base/java/util/ArrayList";
import type { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { _ImportedBody } from "@vitral/base/vsdk/toolkit/io/geometry/_ImportedBody";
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
*/
export class Reader3ds extends FilePersistenceElement {
    private readonly materials: _Reader3dsMaterialLibrary;

    private constructor(
        folder: string,
        private readonly bodies: ArrayList<SimpleBody>,
    ) {
        super();
        this.materials = new _Reader3dsMaterialLibrary(folder);
    }

    /**
    Adds to the scene a body for each triangle mesh of the 3DS stream, and
    closes the stream. Throws IOException when the stream is not a 3DS file
    or a mesh is not consistent.
    */
    public static importEnvironment(
        is: InputStream,
        pathname: string,
        sourcename: string,
        inoutSimpleScene: SimpleScene,
    ): void {
        try {
            const main = _Reader3dsChunk.read(is);
            if (main.id !== _Reader3dsChunk.ID_MAIN) {
                throw new IOException(
                    '"' + sourcename + "\" is not a 3DS format file, doesn't start with 0x4D4D header chunk.",
                );
            }
            new Reader3ds(pathname, inoutSimpleScene.getSimpleBodies()).readMain(main);
        } finally {
            is.close();
        }
    }

    private readMain(main: _Reader3dsChunk): void {
        while (main.hasSubChunk()) {
            const chunk = main.nextSubChunk();
            if (chunk.id === _Reader3dsChunk.ID_MESH) {
                this.readMesh(chunk);
            }
        }
    }

    private readMesh(mesh: _Reader3dsChunk): void {
        while (mesh.hasSubChunk()) {
            const chunk = mesh.nextSubChunk();
            if (chunk.id === _Reader3dsChunk.ID_MATERIAL) {
                this.materials.read(chunk);
            } else if (chunk.id === _Reader3dsChunk.ID_OBJECT_BLOCK) {
                this.readObjectBlock(chunk);
            }
        }
    }

    /** An object block is a name followed by the chunks of the object. */
    private readObjectBlock(objectBlock: _Reader3dsChunk): void {
        objectBlock.readString();
        while (objectBlock.hasSubChunk()) {
            const chunk = objectBlock.nextSubChunk();
            if (chunk.id === _Reader3dsChunk.ID_TRIANGLE_MESH) {
                this.bodies.add(
                    _ImportedBody.create(
                        _Reader3dsMeshBuilder.read(chunk, this.materials),
                        _ImportedBody.defaultMaterial(true),
                    ),
                );
            }
        }
    }
}
