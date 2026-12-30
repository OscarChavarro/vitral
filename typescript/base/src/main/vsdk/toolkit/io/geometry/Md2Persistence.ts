import { EOFException } from "../../../../java/io/EOFException.js";
import { IOException } from "../../../../java/io/IOException.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import type { PersistenceElement, PersistenceLabelType } from "../PersistenceElement.js";
import type { Md2Mesh } from "../../environment/geometry/surface/Md2Mesh.js";
import type { Image } from "../../media/image/Image.js";
import { RGBImageUncompressed } from "../../media/image/RGBImageUncompressed.js";
import { ImageProcessing } from "../../processing/ImageProcessing.js";

/**
Port of `vsdk.toolkit.io.geometry.Md2Persistence`.

The Quake II MD2 reader: a header of sixteen little-endian 32-bit words, then
the skin names, the texture coordinates, the triangle list, one vertex block
per animation frame and finally the OpenGL command list, each at the byte
offset the header names.

The model is read from a `PersistenceElement`, as in Java, so the same code
reads a memory buffer (`FilePersistenceElement.ofBytes`), a local file
(`FilePersistenceElement.open` in `@vitral/fs`) or a resource of a web server
(`WebPersistenceElement`, which `WebMd2Persistence` in `@vitral/webgl` uses).
The `Uint8Array` overload of `read` wraps the bytes it is given. The reader
labels each part of the file (`header`, `texCoords`, `triangles`, `frames`,
`glCommands`...) and each element of those parts, with the names and the type
names (Java's qualified class names) of the Java reader, for elements that
report them, such as `MonitoredPersistenceElement`.

Java's `loadImagefile` reads the skin through `ImagePersistence.importRGB(File)`,
which is platform-bound in both editions: the caller decodes the skin and hands
it over, which is what `WebMd2Persistence` and a Node caller each do with their
own importer. Both halves of Java's `loadImagefile` go with it — the null
answer for an unnamed skin and the 64x64 test pattern for one that could not be
read — since only the caller can tell those two apart.

One detail of the arithmetic is spelled out rather than inherited. Java
evaluates `coord * scale[k] + translate[k]` and `coord / skinWidth` in `float`,
rounding after every operation; TypeScript has only `number`, which is a
`double`, and a `Float32Array` store rounds once at the end. `Math.fround` puts
the intermediate rounding back, without which the frame vertices differ from
Java's in their last bits — which the reference-driver diff for this reader
measures.

Everything between those two boundaries — the header of 17 integers, the
signed texture coordinates, the unsigned triangle indices, the
`triangles[i * 2]` / `triangles[i * 2 + 1]` interleaving of vertex and texture
indices, the per-frame scale and translate, the sign of the OpenGL command
count telling a strip from a fan, the IOException of a file that ends before
its data, and the gamma correction of the second `read` overload — is the Java
one.
*/
export class Md2Persistence {
    /** "IDP2" as a little endian integer. */
    private static readonly MD2_IDENT = 844121161;
    private static readonly MD2_VERSION = 8;
    private static readonly SKIN_NAME_SIZE = 64;
    private static readonly FRAME_NAME_SIZE = 16;
    private static readonly MD2_MESH = "vsdk.toolkit.environment.geometry.surface.Md2Mesh";
    private static readonly STRING = "java.lang.String";
    private static readonly VECTOR_2D = "vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd";
    private static readonly VECTOR_3D = "vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd";
    /** The label type of the frames and commands, which have no class. */
    private static readonly FRAME_TYPE = "Md2Frame";
    private static readonly GL_COMMAND_TYPE = "Md2GlCommand";

    /** Runs the body inside a label, as Java's try-with-resources over `startLabel`. */
    private static labeled<T>(data: PersistenceElement, type: PersistenceLabelType, name: string, body: () => T): T {
        /// BORROW: result of `PersistenceElement.startLabel`; valid in this function
        const labelRef = data.startLabel(type, name);
        try {
            return body();
        } finally {
            data.endLabel(labelRef);
        }
    }

    /**
    Reads the model into the mesh, with the image as its only skin. Returns
    false when the data are not an MD2 file of version 8.

    @param sourceRef the MD2 data, read from their start; or their bytes, which
    Java reads from the file it names
    @param inTexture the already decoded skin, which Java reads itself through
    `ImagePersistence.importRGB`; null leaves the skin unset
    @param outMd2MeshRef the mesh to fill
    @throws IOException when bytes end before their data ("MD2 file ends
    before its data"); EOFException when a `PersistenceElement` does
    */
    /// OWN: `skin`: kept as first skin of the mesh, which owns it, only when the result is true; may be null
    /// BORROW: `sourceRef`, `outMd2MeshRef`: valid during the call
    public read(sourceRef: PersistenceElement | Uint8Array, skin: Image | null, outMd2MeshRef: Md2Mesh): boolean;
    /// OWN: `skin`: kept as first skin of the mesh, which owns it, only when the result is true; may be null
    /// BORROW: `sourceRef`, `outMd2MeshRef`: valid during the call
    public read(
        sourceRef: PersistenceElement | Uint8Array,
        skin: Image | null,
        outMd2MeshRef: Md2Mesh,
        gammaCorrection: number,
    ): boolean;
    public read(
        sourceRef: PersistenceElement | Uint8Array,
        skin: Image | null,
        outMd2MeshRef: Md2Mesh,
        gammaCorrection?: number,
    ): boolean {
        if (gammaCorrection !== undefined) {
            if (!this.read(sourceRef, skin, outMd2MeshRef)) {
                return false;
            }
            /// BORROW: element of `outMd2Mesh.getSkins()`; valid in this function
            const skinRef = outMd2MeshRef.getSkins()![0];
            if (skinRef instanceof RGBImageUncompressed) {
                ImageProcessing.gammaCorrection(skinRef, gammaCorrection);
            }
            return true;
        }
        if (sourceRef instanceof Uint8Array) {
            try {
                return this.read(FilePersistenceElement.ofBytes(sourceRef), skin, outMd2MeshRef);
            } catch (e) {
                if (e instanceof EOFException) {
                    throw new IOException("MD2 file ends before its data");
                }
                throw e;
            }
        }

        sourceRef.seek(0);
        if (!Md2Persistence.readHeader(sourceRef, outMd2MeshRef)) {
            return false;
        }
        Md2Persistence.readSkinNames(sourceRef, outMd2MeshRef);
        Md2Persistence.readTexCoords(sourceRef, outMd2MeshRef);
        Md2Persistence.readTriangles(sourceRef, outMd2MeshRef);
        Md2Persistence.readFrames(sourceRef, outMd2MeshRef);
        Md2Persistence.readGlCommands(sourceRef, outMd2MeshRef);
        outMd2MeshRef.setSkins(new Array<Image>(Math.max(outMd2MeshRef.getNumSkins(), 1)));
        // Java's `loadImagefile` answers null for an unnamed skin, and the
        // array keeps that hole; here the slot is simply left unwritten, which
        // is the same hole in an `Image[]` that cannot hold null.
        if (skin !== null) {
            outMd2MeshRef.getSkins()![0] = skin;
        }
        return true;
    }

    /** False when the data are not an MD2 file of version 8. */
    /// BORROW: `dataRef`, `meshRef`: valid during the call
    private static readHeader(dataRef: PersistenceElement, meshRef: Md2Mesh): boolean {
        return Md2Persistence.labeled(dataRef, Md2Persistence.MD2_MESH, "header", () =>
            Md2Persistence.readHeaderFields(dataRef, meshRef),
        );
    }

    /// BORROW: `dataRef`, `meshRef`: valid during the call
    private static readHeaderFields(dataRef: PersistenceElement, meshRef: Md2Mesh): boolean {
        meshRef.setIdent(dataRef.readInt32LE());
        meshRef.setVersion(dataRef.readInt32LE());
        if (meshRef.getIdent() !== Md2Persistence.MD2_IDENT || meshRef.getVersion() !== Md2Persistence.MD2_VERSION) {
            return false;
        }
        meshRef.setSkinWidth(dataRef.readInt32LE());
        meshRef.setSkinHeight(dataRef.readInt32LE());
        meshRef.setFrameSize(dataRef.readInt32LE());
        meshRef.setNumSkins(dataRef.readInt32LE());
        meshRef.setNumVertices(dataRef.readInt32LE());
        meshRef.setNumTexCoords(dataRef.readInt32LE());
        meshRef.setNumTriangles(dataRef.readInt32LE());
        meshRef.setNumGlCommands(dataRef.readInt32LE());
        meshRef.setNumFrames(dataRef.readInt32LE());
        meshRef.setOffsetSkins(dataRef.readInt32LE());
        meshRef.setOffsetTexCoords(dataRef.readInt32LE());
        meshRef.setOffsetTriangles(dataRef.readInt32LE());
        meshRef.setOffsetFrames(dataRef.readInt32LE());
        meshRef.setOffsetGlCommands(dataRef.readInt32LE());
        meshRef.setOffsetEnd(dataRef.readInt32LE());
        return true;
    }

    /** A name padded with zeros, without the padding. */
    /// BORROW: `dataRef`: valid during the call
    private static readName(dataRef: PersistenceElement, size: number, label: string): string {
        return Md2Persistence.labeled(dataRef, Md2Persistence.STRING, label, () =>
            Md2Persistence.trim(dataRef.readFixedSizeAsciiString(size)),
        );
    }

    /// BORROW: `dataRef`, `meshRef`: valid during the call
    private static readSkinNames(dataRef: PersistenceElement, meshRef: Md2Mesh): void {
        dataRef.seek(meshRef.getOffsetSkins());
        Md2Persistence.labeled(dataRef, Md2Persistence.STRING + "[]", "skinNames", () => {
            for (let i = 0; i < meshRef.getNumSkins(); i++) {
                meshRef
                    .getSkinNames()
                    .push(Md2Persistence.readName(dataRef, Md2Persistence.SKIN_NAME_SIZE, "skinName"));
            }
        });
    }

    /** Pixel positions in the skin, as fractions of its size. */
    /// BORROW: `dataRef`, `meshRef`: valid during the call
    private static readTexCoords(dataRef: PersistenceElement, meshRef: Md2Mesh): void {
        const texCoords = new Float32Array(2 * meshRef.getNumTexCoords());

        meshRef.setTexCoords(texCoords);
        dataRef.seek(meshRef.getOffsetTexCoords());
        Md2Persistence.labeled(dataRef, Md2Persistence.VECTOR_2D + "[]", "texCoords", () => {
            for (let i = 0; i < meshRef.getNumTexCoords(); i++) {
                Md2Persistence.labeled(dataRef, Md2Persistence.VECTOR_2D, "texCoord", () => {
                    texCoords[2 * i] = Math.fround(dataRef.readInt16LE() / meshRef.getSkinWidth());
                    texCoords[2 * i + 1] = Math.fround(dataRef.readInt16LE() / meshRef.getSkinHeight());
                });
            }
        });
    }

    /**
    Triangle i has its vertex indices in `triangles[2 * i]` and its texture
    coordinate indices in `triangles[2 * i + 1]`.
    */
    /// BORROW: `dataRef`, `meshRef`: valid during the call
    private static readTriangles(dataRef: PersistenceElement, meshRef: Md2Mesh): void {
        const triangles: number[][] = [];

        meshRef.setTriangles(triangles);
        dataRef.seek(meshRef.getOffsetTriangles());
        Md2Persistence.labeled(dataRef, "int[][]", "triangles", () => {
            for (let i = 0; i < meshRef.getNumTriangles(); i++) {
                Md2Persistence.labeled(dataRef, "int[][]", "triangle", () => {
                    triangles.push(Md2Persistence.readIndices(dataRef, "vertexIndices"));
                    triangles.push(Md2Persistence.readIndices(dataRef, "texCoordIndices"));
                });
            }
        });
    }

    /// BORROW: `dataRef`: valid during the call
    private static readIndices(dataRef: PersistenceElement, label: string): number[] {
        return Md2Persistence.labeled(dataRef, "int[]", label, () => {
            const indices = [0, 0, 0];
            for (let j = 0; j < 3; j++) {
                indices[j] = dataRef.readUInt16LE();
            }
            return indices;
        });
    }

    /// BORROW: `dataRef`, `meshRef`: valid during the call
    private static readFrames(dataRef: PersistenceElement, meshRef: Md2Mesh): void {
        const scale: Float32Array = new Float32Array(3);
        const translate: Float32Array = new Float32Array(3);

        dataRef.seek(meshRef.getOffsetFrames());
        Md2Persistence.labeled(dataRef, Md2Persistence.FRAME_TYPE + "[]", "frames", () => {
            for (let i = 0; i < meshRef.getNumFrames(); i++) {
                Md2Persistence.labeled(dataRef, Md2Persistence.FRAME_TYPE, "frame", () =>
                    Md2Persistence.readFrame(dataRef, meshRef, scale, translate),
                );
            }
        });
    }

    /// BORROW: `dataRef`, `vectorRef`: valid during the call
    private static readVector(dataRef: PersistenceElement, vectorRef: Float32Array, label: string): void {
        Md2Persistence.labeled(dataRef, Md2Persistence.VECTOR_3D, label, () => {
            for (let k = 0; k < 3; k++) {
                vectorRef[k] = dataRef.readFloat32LE();
            }
        });
    }

    /// BORROW: `dataRef`, `meshRef`, `scaleRef`, `translateRef`: valid during the call
    private static readFrame(
        dataRef: PersistenceElement,
        meshRef: Md2Mesh,
        scaleRef: Float32Array,
        translateRef: Float32Array,
    ): void {
        const vertices = new Float32Array(3 * meshRef.getNumVertices());
        const normalIndices = new Int16Array(meshRef.getNumVertices());

        Md2Persistence.readVector(dataRef, scaleRef, "scale");
        Md2Persistence.readVector(dataRef, translateRef, "translate");
        meshRef.getFrameNames().push(Md2Persistence.readName(dataRef, Md2Persistence.FRAME_NAME_SIZE, "name"));
        Md2Persistence.labeled(dataRef, Md2Persistence.VECTOR_3D + "[]", "vertices", () => {
            for (let j = 0; j < meshRef.getNumVertices(); j++) {
                Md2Persistence.labeled(dataRef, Md2Persistence.VECTOR_3D, "vertex", () => {
                    for (let k = 0; k < 3; k++) {
                        vertices[3 * j + k] = Math.fround(
                            Math.fround(dataRef.readUInt8() * scaleRef[k]!) + translateRef[k]!,
                        );
                    }
                    normalIndices[j] = dataRef.readUInt8();
                });
            }
        });
        meshRef.getFrameVertices().push(vertices);
        meshRef.getFrameNormalIndices().push(normalIndices);
    }

    /**
    Each command is a count of vertices, positive for a triangle strip and
    negative for a fan, followed by the texture coordinates and the index of
    each vertex. A count of zero ends the list.
    */
    /// BORROW: `dataRef`, `meshRef`: valid during the call
    private static readGlCommands(dataRef: PersistenceElement, meshRef: Md2Mesh): void {
        dataRef.seek(meshRef.getOffsetGlCommands());
        Md2Persistence.labeled(dataRef, Md2Persistence.GL_COMMAND_TYPE + "[]", "glCommands", () => {
            while (Md2Persistence.readGlCommand(dataRef, meshRef)) {
                // Each call reads one command
            }
        });
    }

    /**
    The count of vertices is read inside the label of its command, so its
    sign tells whether the command is a strip or a fan. Returns false for
    the count of zero that ends the list.
    */
    /// BORROW: `dataRef`, `meshRef`: valid during the call
    private static readGlCommand(dataRef: PersistenceElement, meshRef: Md2Mesh): boolean {
        return Md2Persistence.labeled(dataRef, Md2Persistence.GL_COMMAND_TYPE, "glCommand", () => {
            const count = dataRef.readInt32LE();
            if (count === 0) {
                return false;
            }
            const strip = count > 0;
            const numVertices = Math.abs(count);
            const texCoords = new Float32Array(2 * numVertices);
            const vertIndices = new Int32Array(numVertices);

            for (let i = 0; i < numVertices; i++) {
                texCoords[2 * i] = dataRef.readFloat32LE();
                texCoords[2 * i + 1] = dataRef.readFloat32LE();
                vertIndices[i] = dataRef.readInt32LE();
            }
            (strip ? meshRef.getGlCmdTexCoordsStrip() : meshRef.getGlCmdTexCoordsFan()).push(texCoords);
            (strip ? meshRef.getGlCmdVertIndexStrip() : meshRef.getGlCmdVertIndexFan()).push(vertIndices);
            meshRef.getGlCmdIsStrip().push(strip);
            return true;
        });
    }

    /**
    Java's `String.trim()`, which strips every character at or below the space
    (U+0020) from both ends. `readFixedSizeAsciiString` already drops the NUL
    padding, and this removes what is left, as Java's `trim()` does; JavaScript's own `trim` strips Unicode
    whitespace, which does not include NUL, so it is spelled out here rather
    than borrowed.
    */
    private static trim(value: string): string {
        let start = 0;
        let end: number = value.length;
        while (start < end && value.charCodeAt(start) <= 0x20) {
            start++;
        }
        while (end > start && value.charCodeAt(end - 1) <= 0x20) {
            end--;
        }
        return value.substring(start, end);
    }
}
