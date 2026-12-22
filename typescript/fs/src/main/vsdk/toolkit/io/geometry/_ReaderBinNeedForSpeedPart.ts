import { IOException } from "@vitral/base/java/io/IOException";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import type { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import type { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { Image } from "@vitral/base/vsdk/toolkit/media/image/Image";
import { _ImportedBody } from "@vitral/base/vsdk/toolkit/io/geometry/_ImportedBody";
import type { _ReaderBinNeedForSpeedStream } from "./_ReaderBinNeedForSpeedStream.js";

/** The source of the images of the textures, by identifier. */
export type _ReaderBinNeedForSpeedTextures = (id: number) => Image;

/**
Port of `vsdk.toolkit.io.geometry._ReaderBinNeedForSpeedPart`: reader of a
part of a car in a Need for Speed geometry file: its name, its textures and
its mesh. Most chunks are not understood, so the reader looks for the keys
of the ones it knows and skips the words between them.
*/
export class _ReaderBinNeedForSpeedPart {
    private static readonly MAGIC_ZEROES = 0x00000000;
    private static readonly MAGIC_PART_START = 0x0012f800;
    private static readonly MAGIC_TEXTURES = 0x00134012;
    private static readonly MAGIC_MESH_SIZES = 0x00134900;
    private static readonly MAGIC_VERTICES = 0x00134b01;
    private static readonly MAGIC_BIT_MASKS = 0x00134b02;
    private static readonly MAGIC_TRIANGLES = 0x00134b03;
    private static readonly MAGIC_UNKNOWN_4 = 0x00134017;
    private static readonly MAGIC_UNKNOWN_5 = 0x00134018;
    private static readonly MAGIC_UNKNOWN_6 = 0x00134019;

    private static readonly NAME_SIZE = 28;
    private static readonly WORDS_PER_TEXTURE_MASK = 15;

    /** Name of the part where three textures share the triangles. */
    private static readonly HEADLIGHT = "PEUGOT_KIT00_HEADLIGHT_A";
    private static readonly HEADLIGHT_TRIANGLES_PER_TEXTURE = 142;

    private name = "";

    private constructor(
        private readonly input: _ReaderBinNeedForSpeedStream,
        private readonly textureOf: _ReaderBinNeedForSpeedTextures,
    ) {}

    /** Light grey, two sided. */
    private static material(): SimpleMaterial {
        return _ImportedBody.defaultMaterial(true).withDiffuse(new ColorRgb(0.9, 0.9, 0.9));
    }

    /** Reads the part that starts after the key of its chunk. */
    public static read(input: _ReaderBinNeedForSpeedStream, textureOf: _ReaderBinNeedForSpeedTextures): SimpleBody {
        return new _ReaderBinNeedForSpeedPart(input, textureOf).read();
    }

    private read(): SimpleBody {
        const P = _ReaderBinNeedForSpeedPart;
        const input = this.input;

        if (
            !input.skipUntil(P.MAGIC_PART_START) ||
            !input.skipUntil(P.MAGIC_PART_START) ||
            !input.skipUntil(P.MAGIC_ZEROES)
        ) {
            throw new IOException("Need for Speed part without start");
        }
        this.name = input.readName(P.NAME_SIZE);
        const textures = this.readTextures();

        this.find(P.MAGIC_MESH_SIZES, "mesh");
        input.readChunkSize();
        input.skipWords(9);
        const numTriangles = input.readWord();
        input.skipWords(3);
        const numVertices = input.readWord();
        input.skipWords(2);

        const mesh = new TriangleMesh();
        this.find(P.MAGIC_VERTICES, "vertices");
        this.readVertices(mesh, numVertices);
        if (input.readWord() !== P.MAGIC_BIT_MASKS) {
            throw this.error("misses its bit masks after the vertices");
        }
        input.readChunkSize();
        input.skipWords(Math.max(P.WORDS_PER_TEXTURE_MASK * textures.length, 1));
        this.find(P.MAGIC_TRIANGLES, "triangles");
        this.readTriangles(mesh, numTriangles);
        if (textures.length > 0) {
            this.setTextures(mesh, textures);
        }
        this.skipUnknownChunks();

        const body = _ImportedBody.create(mesh, P.material());
        body.setName(this.name);
        return body;
    }

    private error(problem: string): IOException {
        return new IOException("Need for Speed part " + this.name + " " + problem);
    }

    private find(key: number, what: string): void {
        if (!this.input.skipUntil(key)) {
            throw this.error("has no " + what);
        }
    }

    /** Pairs of texture identifier and zero. */
    private readTextures(): Image[] {
        if (this.input.readWord() !== _ReaderBinNeedForSpeedPart.MAGIC_TEXTURES) {
            throw this.error("misses its texture list");
        }
        const count = Math.trunc(this.input.readWord() / 8);
        const textures: Image[] = [];

        for (let i = 0; i < count; i++) {
            const id = this.input.readWord();
            if (this.input.readWord() !== 0) {
                throw this.error("has a bad texture entry");
            }
            textures.push(this.textureOf(id));
        }
        return textures;
    }

    /** Position, normal, flags (ignored) and texture coordinates. */
    private readVertices(mesh: TriangleMesh, numVertices: number): void {
        // Java casts the unsigned word to int: words of 2^31 and more are negative
        if (numVertices <= 0 || numVertices > 0x7fffffff) {
            throw this.error("has no vertices");
        }
        mesh.initVertexPositionsArray(numVertices);
        mesh.initVertexNormalsArray();
        mesh.initVertexUvsArray();
        const positions = mesh.getVertexPositions()!;
        const normals = mesh.getVertexNormals()!;
        const uvs = mesh.getVertexUvs()!;
        let axis: number;

        this.input.readChunkSize();
        for (let i = 0; i < numVertices; i++) {
            for (axis = 0; axis < 3; axis++) {
                positions[3 * i + axis] = this.input.readFloat();
            }
            for (axis = 0; axis < 3; axis++) {
                normals[3 * i + axis] = this.input.readFloat();
            }
            this.input.skipWords(1);
            uvs[2 * i] = this.input.readFloat();
            uvs[2 * i + 1] = 1 - this.input.readFloat();
        }
    }

    /** 16-bit vertex indexes, padded to a whole word. */
    private readTriangles(mesh: TriangleMesh, numTriangles: number): void {
        if (numTriangles <= 0 || numTriangles > 0x7fffffff) {
            throw this.error("has no triangles");
        }
        mesh.initTriangleArrays(numTriangles);
        const indexes = mesh.getTriangleIndexes()!;

        this.input.readChunkSize();
        for (let i = 0; i < indexes.length; i++) {
            indexes[i] = this.input.readShort();
        }
        if (indexes.length % 2 !== 0) {
            this.input.readShort();
        }
    }

    private setTextures(mesh: TriangleMesh, textures: Image[]): void {
        const n = mesh.getNumTriangles();
        let textureRanges: number[][];

        if (this.name.includes(_ReaderBinNeedForSpeedPart.HEADLIGHT)) {
            const last = _ReaderBinNeedForSpeedPart.HEADLIGHT_TRIANGLES_PER_TEXTURE;
            textureRanges = [
                [n - 2 * last, 2],
                [n - last, 1],
                [n, 3],
            ];
        } else {
            textureRanges = [[n, 1]];
        }
        mesh.setTextures(textures);
        mesh.setTextureRanges(textureRanges);
        mesh.setMaterials([_ReaderBinNeedForSpeedPart.material()]);
        mesh.setMaterialRanges([[n, 0]]);
    }

    /** The chunks after the triangles, up to a key that is not theirs. */
    private skipUnknownChunks(): void {
        const P = _ReaderBinNeedForSpeedPart;

        while (this.input.hasMore()) {
            const key = this.input.readWord();
            if (key !== P.MAGIC_UNKNOWN_4 && key !== P.MAGIC_UNKNOWN_5 && key !== P.MAGIC_UNKNOWN_6) {
                return;
            }
            this.input.skipWords(Math.max(Math.trunc(this.input.readChunkSize() / 4), 1));
        }
    }
}
