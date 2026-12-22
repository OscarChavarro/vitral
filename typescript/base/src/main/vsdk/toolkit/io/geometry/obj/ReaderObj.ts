import { BufferedReader } from "../../../../../java/io/BufferedReader.js";
import { Double } from "../../../../../java/lang/Double.js";
import { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import { TriangleMeshGroup } from "../../../environment/geometry/surface/TriangleMeshGroup.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import type { RGBAImageUncompressed } from "../../../media/image/RGBAImageUncompressed.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";
import type { ObjResourceProvider } from "./ObjResourceProvider.js";
import { _ImportedBody } from "../_ImportedBody.js";
import { _ReaderObjLines } from "./_ReaderObjLines.js";
import { _ReaderObjMaterialLibrary } from "./_ReaderObjMaterialLibrary.js";
import { _ReaderObjMeshBuilder } from "./_ReaderObjMeshBuilder.js";
import { _ReaderObjVertex } from "./_ReaderObjVertex.js";

/** The state of a read. */
class _ReaderObjReading {
    public readonly positions: Vector3Dd[] = [];
    public readonly normals: Vector3Dd[] = [];
    public readonly textureCoordinates: Vector3Dd[] = [];
    public readonly textures = new Map<string, RGBAImageUncompressed | null>();
    public readonly group = new TriangleMeshGroup();
    public materials = new _ReaderObjMaterialLibrary();
    public object = new _ReaderObjMeshBuilder("OBJ_default_material");

    public constructor(
        public readonly resourceName: string,
        public readonly provider: ObjResourceProvider,
    ) {}

    /** Adds the mesh of the object, if it has triangles. */
    public endObject(): void {
        if (this.positions.length === 0) {
            return;
        }
        this.object.useFirstMaterialOf(this.materials);
        const mesh = this.object.build(this.positions, this.normals, this.textureCoordinates);
        if (mesh.getNumVertices() > 0) {
            this.group.addMesh(mesh);
        }
    }
}

/**
Reader of Alias/Wavefront OBJ files: positions (`v`), normals (`vn`),
texture coordinates (`vt`) and polygons (`f`), cut in fans of triangles, of
objects (`o` or `g`), with the materials of their libraries (`mtllib` and
`usemtl`) and their textures (`usemap`).

The scene gets one body with a group of a triangle mesh for each object with
triangles. The libraries and the textures are resources beside the OBJ
resource, opened through an {@link ObjResourceProvider}. Positions, normals
and texture coordinates are shared by all the objects, and a face corner
gives their indexes as `v`, `v/vt`, `v/vt/vn` or `v//vn`. Other lines are not
used.
*/
export class ReaderObj extends FilePersistenceElement {
    private static read(resourceName: string, provider: ObjResourceProvider): TriangleMeshGroup {
        const reading = new _ReaderObjReading(resourceName, provider);
        const input = new BufferedReader(provider.openReader(resourceName));
        try {
            for (let line = input.readLine(); line !== null; line = input.readLine()) {
                const tokens = _ReaderObjLines.tokens(line);
                if (tokens.length > 0) {
                    ReaderObj.readLine(reading, tokens, line);
                }
            }
        } finally {
            input.close();
        }
        reading.endObject();
        return reading.group;
    }

    private static readLine(reading: _ReaderObjReading, tokens: string[], line: string): void {
        switch (tokens[0]) {
            case "v":
                reading.positions.push(ReaderObj.vector(tokens, 3, line));
                break;
            case "vn":
                reading.normals.push(ReaderObj.vector(tokens, 3, line));
                break;
            case "vt":
                reading.textureCoordinates.push(ReaderObj.vector(tokens, 2, line));
                break;
            case "f":
                reading.object.addPolygon(tokens.slice(1).map((token) => _ReaderObjVertex.parse(token)));
                break;
            case "mtllib":
                reading.materials = _ReaderObjMaterialLibrary.read(
                    reading.provider,
                    reading.provider.resolveSibling(reading.resourceName, ReaderObj.argument(tokens, line)),
                );
                break;
            case "usemtl":
                reading.object.useMaterial(reading.materials.get(ReaderObj.argument(tokens, line)));
                break;
            case "usemap":
                reading.object.useTexture(ReaderObj.texture(reading, ReaderObj.argument(tokens, line)));
                break;
            case "o":
            case "g": {
                const name = tokens.length > 1 ? tokens[1]! : reading.object.getName();
                if (reading.positions.length === 0) {
                    // Before the first position, the object only gets a name
                    reading.object.setName(name);
                } else {
                    reading.endObject();
                    reading.object = new _ReaderObjMeshBuilder(name);
                }
                break;
            }
            default:
                // comments, smoothing groups and other statements
                break;
        }
    }

    /** The name after the keyword. */
    private static argument(tokens: readonly string[], line: string): string {
        return _ReaderObjLines.token(tokens, 1, line);
    }

    /**
    The texture of a resource beside the OBJ resource, read once; null for
    `(null)` and for resources that cannot be read.

    Java reads the texture with `ImagePersistence.importRGBA`, which has no
    TypeScript port yet, so here every texture is one that cannot be read.
    */
    private static texture(reading: _ReaderObjReading, name: string): RGBAImageUncompressed | null {
        if (!reading.textures.has(name)) {
            reading.textures.set(name, null);
        }
        return reading.textures.get(name) ?? null;
    }

    /** The vector of the first numbers after the keyword; 0 for the rest. */
    private static vector(tokens: readonly string[], count: number, line: string): Vector3Dd {
        const values = [0, 0, 0];
        for (let i = 0; i < count; i++) {
            try {
                values[i] = Double.parseDouble(_ReaderObjLines.token(tokens, i + 1, line));
            } catch {
                throw _ReaderObjLines.malformed(line);
            }
        }
        if (count < 3 && tokens.length > 3) {
            try {
                values[2] = Double.parseDouble(tokens[3]!);
            } catch {
                values[2] = 0.0;
            }
        }
        return new Vector3Dd(values[0]!, values[1]!, values[2]!);
    }

    /**
    Adds to the scene a body with the meshes of the resource.
    @throws IOException when a line has fewer numbers than its keyword needs or
    a malformed number, and what the provider throws for a resource that
    cannot be read
    */
    public static importEnvironment(
        inSceneResourceName: string,
        inoutSimpleScene: SimpleScene,
        provider: ObjResourceProvider,
    ): void {
        inoutSimpleScene
            .getSimpleBodies()
            .add(
                _ImportedBody.create(
                    ReaderObj.read(inSceneResourceName, provider),
                    _ImportedBody.defaultMaterial(false),
                ),
            );
    }
}
