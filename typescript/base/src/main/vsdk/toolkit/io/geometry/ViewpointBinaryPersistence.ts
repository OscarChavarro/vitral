import { BufferedInputStream } from "../../../../java/io/BufferedInputStream.js";
import { DataInputStream } from "../../../../java/io/DataInputStream.js";
import { IOException } from "../../../../java/io/IOException.js";
import type { InputStream } from "../../../../java/io/InputStream.js";
import { QuadMesh } from "../../environment/geometry/surface/QuadMesh.js";
import type { SimpleScene } from "../../environment/scene/SimpleScene.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { _ImportedBody } from "./_ImportedBody.js";

/**
Port of `vsdk.toolkit.io.geometry.ViewpointBinaryPersistence`, the reader of
the binary polygon models of Viewpoint, which come in two streams: the
geometry and the colors.

The geometry starts with five big endian 32-bit integers: the version 0, the
primitive type 7 (quadrilaterals), the number of quads, the number of
indexes (not used) and the number of vertices. Then come the position and
the normal of each vertex (three floats each) and the four vertex numbers of
each quad, from 1. The colors are four floats for each vertex: red, green,
blue and one that is not used.
*/
export class ViewpointBinaryPersistence extends FilePersistenceElement {
    private static readonly VERSION = 0;
    private static readonly QUADS = 0x07;

    /**
    Adds to the scene a body with the quad mesh of the two streams, which
    are left open. Throws IOException when the geometry is not a quad mesh of
    version 0, or a stream ends before its data.
    */
    /// BORROW: `inoutSceneRef`: valid during the call
    public static importViewpointPolygonBinary(
        inGeometryFd: InputStream,
        inColorFd: InputStream,
        inoutSceneRef: SimpleScene,
    ): void {
        /// OWN: released at the end of this function
        const geometry = new DataInputStream(new BufferedInputStream(inGeometryFd));
        /// OWN: released at the end of this function
        const colors = new DataInputStream(new BufferedInputStream(inColorFd));

        const version = geometry.readInt();
        if (version !== ViewpointBinaryPersistence.VERSION) {
            throw new IOException("Viewpoint geometry of version " + version + " is not supported");
        }
        const primitiveType = geometry.readInt();
        if (primitiveType !== ViewpointBinaryPersistence.QUADS) {
            throw new IOException("Viewpoint primitive type " + primitiveType + " is not supported");
        }
        const numQuads = geometry.readInt();
        geometry.readInt();
        const numVertices = geometry.readInt();

        /// OWN: released at the end of this function
        const mesh = new QuadMesh();
        mesh.initVertexPositionsArray(numVertices);
        mesh.initVertexNormalsArray();
        mesh.initVertexColorsArray();
        mesh.initQuadArrays(numQuads);
        ViewpointBinaryPersistence.readFloats(geometry, mesh.getVertexPositions()!, 3);
        ViewpointBinaryPersistence.readFloats(geometry, mesh.getVertexNormals()!, 3);
        const quads = mesh.getQuadIndices()!;
        for (let i = 0; i < quads.length; i++) {
            quads[i] = geometry.readInt() - 1;
        }
        ViewpointBinaryPersistence.readFloats(colors, mesh.getVertexColors()!, 4);

        inoutSceneRef.getSimpleBodies().add(_ImportedBody.create(mesh, _ImportedBody.defaultMaterial(true)));
    }

    /**
    Fills the values with groups of three floats, each followed by the floats
    of the stride that are left.
    */
    /// BORROW: `inputRef`: valid during the call
    private static readFloats(inputRef: DataInputStream, values: Float64Array, stride: number): void {
        for (let i = 0; i < values.length; i += 3) {
            values[i] = inputRef.readFloat();
            values[i + 1] = inputRef.readFloat();
            values[i + 2] = inputRef.readFloat();
            inputRef.skipNBytes(4 * (stride - 3));
        }
    }
}
