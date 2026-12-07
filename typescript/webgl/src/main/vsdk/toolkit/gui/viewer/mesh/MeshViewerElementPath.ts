import { TriangleMesh, type SimpleScene } from "@vitral/base";
import type { MeshViewerChunkIndex, MeshViewerObjectChunk } from "./MeshViewerChunkIndex.js";

/** Triangles of a body of the scene: some of them, in the order of its mesh, or all (null). */
export interface MeshViewerSelectionPart {
    readonly body: number;
    readonly triangles: readonly number[] | null;
}

/** What `MeshAssetViewer` shows for an element of the file. */
export interface MeshViewerSelection {
    readonly parts: readonly MeshViewerSelectionPart[];
    /** A vertex of a body to mark, or null. */
    readonly vertex: { readonly body: number; readonly index: number } | null;
    /** Whether the camera turns to face the selection, which it does for one face or one vertex. */
    readonly faced: boolean;
    readonly description: string;
}

/**
The element paths of 3DS files that `MeshAssetViewer` shows. A path names an
element by the labels of `Reader3ds` from the root, with `[k]` after the
segment of the k-th iteration of a loop, so a chunk of the editor is
`3ds.chunk.scene.chunk[1].editor.chunk[k]`, and what follows names a part of
it. The viewer identifies the k-th chunk of the editor by its name, through
`MeshViewerChunkIndex`, and then the body of that name in the scene:

| Path | Shows |
|---|---|
| `3ds`, and any path up to the editor | Nothing selected |
| `....editor.chunk[k]` of an object, and any path below it not listed here | The body of the object |
| `....editor.chunk[k]` of a material, and any path below it | The triangles of every body with that material |
| `....editor.chunk[k].object....faces.face.face[j]` | Face `j` of the file, wherever the reader put it in the mesh |
| `....editor.chunk[k].object....faces.chunk.chunk[m]` of a material mapping | The faces of that mapping |
| `....editor.chunk[k].object....vertices.vertex.vertex[v]` | Vertex `v`, with the triangles around it |

Other chunks of the editor (master scale, lights and cameras without a mesh,
settings) and faces no material uses select nothing.
*/
export class MeshViewerElementPath {
    private static readonly CHUNK = /^chunk\[(\d+)\]$/;
    private static readonly FACE = /^face\[(\d+)\]$/;
    private static readonly VERTEX = /^vertex\[(\d+)\]$/;

    private constructor() {}

    /** @return the selection of the path, or null when it selects nothing */
    public static parse(
        elementName: string,
        index: MeshViewerChunkIndex,
        scene: SimpleScene,
    ): MeshViewerSelection | null {
        const segments = elementName.split(".");
        const editor = segments.indexOf("editor");
        const chunkNumber =
            editor < 0 ? null : MeshViewerElementPath.indexAfter(segments, editor, MeshViewerElementPath.CHUNK);
        if (chunkNumber === null) {
            return null;
        }
        const chunk = index.editorChunks()[chunkNumber.value];
        if (chunk === undefined || chunk === null) {
            return null;
        }
        if (chunk.kind === "material") {
            return MeshViewerElementPath.material(chunk.name, scene);
        }
        const body = MeshViewerElementPath.bodyOf(chunk, scene);
        if (body < 0) {
            return null;
        }
        return MeshViewerElementPath.objectPart(segments.slice(chunkNumber.at + 1), chunk, body);
    }

    private static objectPart(
        rest: readonly string[],
        chunk: MeshViewerObjectChunk,
        body: number,
    ): MeshViewerSelection | null {
        const self = MeshViewerElementPath;
        const whole: MeshViewerSelection = {
            parts: [{ body, triangles: null }],
            vertex: null,
            faced: false,
            description: "object " + chunk.name,
        };
        const faces = rest.indexOf("faces");
        if (faces >= 0) {
            const face = self.indexAfter(rest, faces, self.FACE);
            if (face !== null) {
                const triangle = chunk.faceTriangles[face.value];
                if (triangle === undefined || triangle < 0) {
                    return null;
                }
                return {
                    parts: [{ body, triangles: [triangle] }],
                    vertex: null,
                    faced: true,
                    description: chunk.name + " · face " + face.value + " · triangle " + triangle,
                };
            }
            const subChunk = self.indexAfter(rest, faces, self.CHUNK);
            const mapping = subChunk === null ? -1 : (chunk.faceSubChunkMappings[subChunk.value] ?? -1);
            if (subChunk !== null && mapping < 0) {
                return whole;
            }
            if (mapping >= 0) {
                const faceList = chunk.mappings[mapping]!;
                const triangles = faceList.faces
                    .map((f) => chunk.faceTriangles[f] ?? -1)
                    .filter((triangle) => triangle >= 0);
                return {
                    parts: [{ body, triangles }],
                    vertex: null,
                    faced: false,
                    description:
                        chunk.name + " · material " + faceList.materialName + " · " + triangles.length + " faces",
                };
            }
            return whole;
        }
        const vertices = rest.indexOf("vertices");
        const vertex = vertices < 0 ? null : self.indexAfter(rest, vertices, self.VERTEX);
        if (vertex !== null) {
            if (vertex.value >= chunk.vertexCount) {
                return null;
            }
            return {
                parts: [],
                vertex: { body, index: vertex.value },
                faced: true,
                description: chunk.name + " · vertex " + vertex.value,
            };
        }
        return whole;
    }

    /** The triangles of every mesh that use the material, by its material ranges. */
    private static material(name: string, scene: SimpleScene): MeshViewerSelection | null {
        const parts: MeshViewerSelectionPart[] = [];
        const bodies = scene.getSimpleBodies();
        for (let body = 0; body < bodies.size(); body++) {
            const mesh = bodies.get(body).getGeometry();
            if (!(mesh instanceof TriangleMesh)) {
                continue;
            }
            const materials = mesh.getMaterials() ?? [];
            const triangles: number[] = [];
            let first = 0;
            for (const [end, materialIndex] of mesh.getMaterialRanges() ?? []) {
                if (materials[materialIndex!]?.getName() === name) {
                    for (let t = first; t < end!; t++) {
                        triangles.push(t);
                    }
                }
                first = end!;
            }
            if (triangles.length > 0) {
                parts.push({ body, triangles });
            }
        }
        const count = parts.reduce((sum, part) => sum + part.triangles!.length, 0);
        return parts.length === 0
            ? null
            : { parts, vertex: null, faced: false, description: "material " + name + " · " + count + " faces" };
    }

    /** The body of the object: the one with its name, counting the objects before it with the same name. */
    private static bodyOf(chunk: MeshViewerObjectChunk, scene: SimpleScene): number {
        if (!chunk.hasMesh) {
            return -1;
        }
        const bodies = scene.getSimpleBodies();
        let seen = 0;
        for (let i = 0; i < bodies.size(); i++) {
            if (bodies.get(i).getName() === chunk.name) {
                if (seen === chunk.occurrence) {
                    return i;
                }
                seen++;
            }
        }
        return -1;
    }

    /** The number of the first segment after `from` that the pattern matches, and where it is. */
    private static indexAfter(
        segments: readonly string[],
        from: number,
        pattern: RegExp,
    ): { value: number; at: number } | null {
        for (let i = from + 1; i < segments.length; i++) {
            const match = pattern.exec(segments[i]!);
            if (match !== null) {
                return { value: Number(match[1]), at: i };
            }
        }
        return null;
    }
}
