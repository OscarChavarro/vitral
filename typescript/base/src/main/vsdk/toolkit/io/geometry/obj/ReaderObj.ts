import { BufferedReader } from "../../../../../java/io/BufferedReader.js";
import { Double } from "../../../../../java/lang/Double.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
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
    private readonly positions: Vector3Dd[] = [];
    private readonly normals: Vector3Dd[] = [];
    private readonly textureCoordinates: Vector3Dd[] = [];
    /// BORROW: elements owned by the mesh group once it is read; null for a file not read
    private readonly textures = new Map<string, RGBAImageUncompressed | null>();
    /// OWN: returned by `read` to its caller, or released there when an exception leaves it
    private readonly group = new TriangleMeshGroup();
    private materials = new _ReaderObjMaterialLibrary();
    private object = new _ReaderObjMeshBuilder("OBJ_default_material");

    /// BORROW: `providerRef`: provider of the caller; valid during the read
    public constructor(
        private readonly resourceName: string,
        private readonly providerRef: ObjResourceProvider,
    ) {}

    public getPositions(): Vector3Dd[] {
        return this.positions;
    }

    public getNormals(): Vector3Dd[] {
        return this.normals;
    }

    public getTextureCoordinates(): Vector3Dd[] {
        return this.textureCoordinates;
    }

    public getTextures(): Map<string, RGBAImageUncompressed | null> {
        return this.textures;
    }

    /// BORROW (return): attribute `group`
    public getGroup(): TriangleMeshGroup {
        return this.group;
    }

    public getMaterials(): _ReaderObjMaterialLibrary {
        return this.materials;
    }

    public setMaterials(value: _ReaderObjMaterialLibrary): void {
        this.materials = value;
    }

    public getObject(): _ReaderObjMeshBuilder {
        return this.object;
    }

    public setObject(value: _ReaderObjMeshBuilder): void {
        this.object = value;
    }

    public getResourceName(): string {
        return this.resourceName;
    }

    /// BORROW (return): attribute `providerRef`
    public getProvider(): ObjResourceProvider {
        return this.providerRef;
    }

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
    /// BORROW: `providerRef`: valid during the call
    /// OWN (return): new group; the caller owns it, or gives it to a body
    private static read(resourceName: string, providerRef: ObjResourceProvider): TriangleMeshGroup {
        const reading = new _ReaderObjReading(resourceName, providerRef);
        const input = new BufferedReader(providerRef.openReader(resourceName));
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
        return reading.getGroup();
    }

    private static readLine(reading: _ReaderObjReading, tokens: string[], line: string): void {
        switch (tokens[0]) {
            case "v":
                reading.getPositions().push(ReaderObj.vector(tokens, 3, line));
                break;
            case "vn":
                reading.getNormals().push(ReaderObj.vector(tokens, 3, line));
                break;
            case "vt":
                reading.getTextureCoordinates().push(ReaderObj.vector(tokens, 2, line));
                break;
            case "f":
                reading.getObject().addPolygon(tokens.slice(1).map((token) => _ReaderObjVertex.parse(token)));
                break;
            case "mtllib":
                reading.setMaterials(
                    _ReaderObjMaterialLibrary.read(
                        reading.getProvider(),
                        reading
                            .getProvider()
                            .resolveSibling(reading.getResourceName(), ReaderObj.argument(tokens, line)),
                    ),
                );
                break;
            case "usemtl":
                reading.getObject().useMaterial(reading.getMaterials().get(ReaderObj.argument(tokens, line)));
                break;
            case "usemap":
                reading.getObject().useTexture(ReaderObj.texture(reading, ReaderObj.argument(tokens, line)));
                break;
            case "o":
            case "g": {
                const name = tokens.length > 1 ? tokens[1]! : reading.getObject().getName();
                if (reading.getPositions().length === 0) {
                    // Before the first position, the object only gets a name
                    reading.getObject().setName(name);
                } else {
                    reading.endObject();
                    reading.setObject(new _ReaderObjMeshBuilder(name));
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
    /// BORROW (return): image of the OBJ read, owned at its end by the mesh group; may be null
    private static texture(reading: _ReaderObjReading, name: string): RGBAImageUncompressed | null {
        if (!reading.getTextures().has(name)) {
            reading.getTextures().set(name, null);
        }
        return reading.getTextures().get(name) ?? null;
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
    /// BORROW: `inoutSimpleSceneRef`, `providerRef`: valid during the call
    public static importEnvironment(
        inSceneResourceName: string,
        inoutSimpleSceneRef: SimpleScene,
        providerRef: ObjResourceProvider,
    ): void {
        inoutSimpleSceneRef
            .getSimpleBodies()
            .add(
                _ImportedBody.create(
                    ReaderObj.read(inSceneResourceName, providerRef),
                    _ImportedBody.defaultMaterial(false),
                ),
            );
    }
}
