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
    private static readonly VECTOR_2D = "vsdk.toolkit.common.linealAlgebra.Vector2Dd";
    private static readonly VECTOR_3D = "vsdk.toolkit.common.linealAlgebra.Vector3Dd";
    /** The label type of the frames and commands, which have no class. */
    private static readonly FRAME_TYPE = "Md2Frame";
    private static readonly GL_COMMAND_TYPE = "Md2GlCommand";

    /** Runs the body inside a label, as Java's try-with-resources over `startLabel`. */
    private static labeled<T>(data: PersistenceElement, type: PersistenceLabelType, name: string, body: () => T): T {
        const label = data.startLabel(type, name);
        try {
            return body();
        } finally {
            data.endLabel(label);
        }
    }

    /**
    Reads the model into the mesh, with the image as its only skin. Returns
    false when the data are not an MD2 file of version 8.

    @param source the MD2 data, read from their start; or their bytes, which
    Java reads from the file it names
    @param inTexture the already decoded skin, which Java reads itself through
    `ImagePersistence.importRGB`; null leaves the skin unset
    @param outMd2Mesh the mesh to fill
    @throws IOException when bytes end before their data ("MD2 file ends
    before its data"); EOFException when a `PersistenceElement` does
    */
    public read(source: PersistenceElement | Uint8Array, inTexture: Image | null, outMd2Mesh: Md2Mesh): boolean;
    public read(
        source: PersistenceElement | Uint8Array,
        inTexture: Image | null,
        outMd2Mesh: Md2Mesh,
        gammaCorrection: number,
    ): boolean;
    public read(
        source: PersistenceElement | Uint8Array,
        inTexture: Image | null,
        outMd2Mesh: Md2Mesh,
        gammaCorrection?: number,
    ): boolean {
        if (gammaCorrection !== undefined) {
            if (!this.read(source, inTexture, outMd2Mesh)) {
                return false;
            }
            const skin = outMd2Mesh.getSkins()![0];
            if (skin instanceof RGBImageUncompressed) {
                ImageProcessing.gammaCorrection(skin, gammaCorrection);
            }
            return true;
        }
        if (source instanceof Uint8Array) {
            try {
                return this.read(FilePersistenceElement.ofBytes(source), inTexture, outMd2Mesh);
            } catch (e) {
                if (e instanceof EOFException) {
                    throw new IOException("MD2 file ends before its data");
                }
                throw e;
            }
        }

        source.seek(0);
        if (!Md2Persistence.readHeader(source, outMd2Mesh)) {
            return false;
        }
        Md2Persistence.readSkinNames(source, outMd2Mesh);
        Md2Persistence.readTexCoords(source, outMd2Mesh);
        Md2Persistence.readTriangles(source, outMd2Mesh);
        Md2Persistence.readFrames(source, outMd2Mesh);
        Md2Persistence.readGlCommands(source, outMd2Mesh);
        outMd2Mesh.setSkins(new Array<Image>(Math.max(outMd2Mesh.getNumSkins(), 1)));
        // Java's `loadImagefile` answers null for an unnamed skin, and the
        // array keeps that hole; here the slot is simply left unwritten, which
        // is the same hole in an `Image[]` that cannot hold null.
        if (inTexture !== null) {
            outMd2Mesh.getSkins()![0] = inTexture;
        }
        return true;
    }

    /** False when the data are not an MD2 file of version 8. */
    private static readHeader(data: PersistenceElement, mesh: Md2Mesh): boolean {
        return Md2Persistence.labeled(data, Md2Persistence.MD2_MESH, "header", () =>
            Md2Persistence.readHeaderFields(data, mesh),
        );
    }

    private static readHeaderFields(data: PersistenceElement, mesh: Md2Mesh): boolean {
        mesh.setIdent(data.readInt32LE());
        mesh.setVersion(data.readInt32LE());
        if (mesh.getIdent() !== Md2Persistence.MD2_IDENT || mesh.getVersion() !== Md2Persistence.MD2_VERSION) {
            return false;
        }
        mesh.setSkinWidth(data.readInt32LE());
        mesh.setSkinHeight(data.readInt32LE());
        mesh.setFrameSize(data.readInt32LE());
        mesh.setNumSkins(data.readInt32LE());
        mesh.setNumVertices(data.readInt32LE());
        mesh.setNumTexCoords(data.readInt32LE());
        mesh.setNumTriangles(data.readInt32LE());
        mesh.setNumGlCommands(data.readInt32LE());
        mesh.setNumFrames(data.readInt32LE());
        mesh.setOffsetSkins(data.readInt32LE());
        mesh.setOffsetTexCoords(data.readInt32LE());
        mesh.setOffsetTriangles(data.readInt32LE());
        mesh.setOffsetFrames(data.readInt32LE());
        mesh.setOffsetGlCommands(data.readInt32LE());
        mesh.setOffsetEnd(data.readInt32LE());
        return true;
    }

    /** A name padded with zeros, without the padding. */
    private static readName(data: PersistenceElement, size: number, label: string): string {
        return Md2Persistence.labeled(data, Md2Persistence.STRING, label, () =>
            Md2Persistence.trim(data.readFixedSizeAsciiString(size)),
        );
    }

    private static readSkinNames(data: PersistenceElement, mesh: Md2Mesh): void {
        data.seek(mesh.getOffsetSkins());
        Md2Persistence.labeled(data, Md2Persistence.STRING + "[]", "skinNames", () => {
            for (let i = 0; i < mesh.getNumSkins(); i++) {
                mesh.getSkinNames().push(Md2Persistence.readName(data, Md2Persistence.SKIN_NAME_SIZE, "skinName"));
            }
        });
    }

    /** Pixel positions in the skin, as fractions of its size. */
    private static readTexCoords(data: PersistenceElement, mesh: Md2Mesh): void {
        const texCoords = new Float32Array(2 * mesh.getNumTexCoords());

        mesh.setTexCoords(texCoords);
        data.seek(mesh.getOffsetTexCoords());
        Md2Persistence.labeled(data, Md2Persistence.VECTOR_2D + "[]", "texCoords", () => {
            for (let i = 0; i < mesh.getNumTexCoords(); i++) {
                Md2Persistence.labeled(data, Md2Persistence.VECTOR_2D, "texCoord", () => {
                    texCoords[2 * i] = Math.fround(data.readInt16LE() / mesh.getSkinWidth());
                    texCoords[2 * i + 1] = Math.fround(data.readInt16LE() / mesh.getSkinHeight());
                });
            }
        });
    }

    /**
    Triangle i has its vertex indices in `triangles[2 * i]` and its texture
    coordinate indices in `triangles[2 * i + 1]`.
    */
    private static readTriangles(data: PersistenceElement, mesh: Md2Mesh): void {
        const triangles: number[][] = [];

        mesh.setTriangles(triangles);
        data.seek(mesh.getOffsetTriangles());
        Md2Persistence.labeled(data, "int[][]", "triangles", () => {
            for (let i = 0; i < mesh.getNumTriangles(); i++) {
                Md2Persistence.labeled(data, "int[][]", "triangle", () => {
                    triangles.push(Md2Persistence.readIndices(data, "vertexIndices"));
                    triangles.push(Md2Persistence.readIndices(data, "texCoordIndices"));
                });
            }
        });
    }

    private static readIndices(data: PersistenceElement, label: string): number[] {
        return Md2Persistence.labeled(data, "int[]", label, () => {
            const indices = [0, 0, 0];
            for (let j = 0; j < 3; j++) {
                indices[j] = data.readUInt16LE();
            }
            return indices;
        });
    }

    private static readFrames(data: PersistenceElement, mesh: Md2Mesh): void {
        const scale: Float32Array = new Float32Array(3);
        const translate: Float32Array = new Float32Array(3);

        data.seek(mesh.getOffsetFrames());
        Md2Persistence.labeled(data, Md2Persistence.FRAME_TYPE + "[]", "frames", () => {
            for (let i = 0; i < mesh.getNumFrames(); i++) {
                Md2Persistence.labeled(data, Md2Persistence.FRAME_TYPE, "frame", () =>
                    Md2Persistence.readFrame(data, mesh, scale, translate),
                );
            }
        });
    }

    private static readVector(data: PersistenceElement, vector: Float32Array, label: string): void {
        Md2Persistence.labeled(data, Md2Persistence.VECTOR_3D, label, () => {
            for (let k = 0; k < 3; k++) {
                vector[k] = data.readFloat32LE();
            }
        });
    }

    private static readFrame(
        data: PersistenceElement,
        mesh: Md2Mesh,
        scale: Float32Array,
        translate: Float32Array,
    ): void {
        const vertices = new Float32Array(3 * mesh.getNumVertices());
        const normalIndices = new Int16Array(mesh.getNumVertices());

        Md2Persistence.readVector(data, scale, "scale");
        Md2Persistence.readVector(data, translate, "translate");
        mesh.getFrameNames().push(Md2Persistence.readName(data, Md2Persistence.FRAME_NAME_SIZE, "name"));
        Md2Persistence.labeled(data, Md2Persistence.VECTOR_3D + "[]", "vertices", () => {
            for (let j = 0; j < mesh.getNumVertices(); j++) {
                Md2Persistence.labeled(data, Md2Persistence.VECTOR_3D, "vertex", () => {
                    for (let k = 0; k < 3; k++) {
                        vertices[3 * j + k] = Math.fround(Math.fround(data.readUInt8() * scale[k]!) + translate[k]!);
                    }
                    normalIndices[j] = data.readUInt8();
                });
            }
        });
        mesh.getFrameVertices().push(vertices);
        mesh.getFrameNormalIndices().push(normalIndices);
    }

    /**
    Each command is a count of vertices, positive for a triangle strip and
    negative for a fan, followed by the texture coordinates and the index of
    each vertex. A count of zero ends the list.
    */
    private static readGlCommands(data: PersistenceElement, mesh: Md2Mesh): void {
        data.seek(mesh.getOffsetGlCommands());
        Md2Persistence.labeled(data, Md2Persistence.GL_COMMAND_TYPE + "[]", "glCommands", () => {
            while (Md2Persistence.readGlCommand(data, mesh)) {
                // Each call reads one command
            }
        });
    }

    /**
    The count of vertices is read inside the label of its command, so its
    sign tells whether the command is a strip or a fan. Returns false for
    the count of zero that ends the list.
    */
    private static readGlCommand(data: PersistenceElement, mesh: Md2Mesh): boolean {
        return Md2Persistence.labeled(data, Md2Persistence.GL_COMMAND_TYPE, "glCommand", () => {
            const count = data.readInt32LE();
            if (count === 0) {
                return false;
            }
            const strip = count > 0;
            const numVertices = Math.abs(count);
            const texCoords = new Float32Array(2 * numVertices);
            const vertIndices = new Int32Array(numVertices);

            for (let i = 0; i < numVertices; i++) {
                texCoords[2 * i] = data.readFloat32LE();
                texCoords[2 * i + 1] = data.readFloat32LE();
                vertIndices[i] = data.readInt32LE();
            }
            (strip ? mesh.getGlCmdTexCoordsStrip() : mesh.getGlCmdTexCoordsFan()).push(texCoords);
            (strip ? mesh.getGlCmdVertIndexStrip() : mesh.getGlCmdVertIndexFan()).push(vertIndices);
            mesh.getGlCmdIsStrip().push(strip);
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
