import { PersistenceOperation, type PersistenceEvent, type PersistenceEventSink } from "@vitral/base";

/** A label of the reading, with the values read directly inside it when they are kept. */
interface ReadLabel {
    readonly name: string;
    readonly children: ReadLabel[];
    readonly values: string[];
}

/** A material of the mesh, as a material mapping chunk lists them. */
export interface MeshViewerMaterialMapping {
    readonly materialName: string;
    /** The faces of the mapping, in file order. */
    readonly faces: readonly number[];
}

/** An object chunk of the editor: an object, identified by its name, with its triangle mesh. */
export interface MeshViewerObjectChunk {
    readonly kind: "object";
    readonly name: string;
    /** How many object chunks before this one have its name: the same name names several bodies. */
    readonly occurrence: number;
    readonly hasMesh: boolean;
    readonly vertexCount: number;
    readonly faceCount: number;
    /** The triangle of the mesh of each face of the file, -1 for a face no material uses. */
    readonly faceTriangles: Int32Array;
    /** For each sub-chunk of the face list, the index of its material mapping, or -1. */
    readonly faceSubChunkMappings: readonly number[];
    readonly mappings: readonly MeshViewerMaterialMapping[];
}

/** A material chunk of the editor, identified by its name. */
export interface MeshViewerMaterialChunk {
    readonly kind: "material";
    readonly name: string;
}

export type MeshViewerEditorChunk = MeshViewerObjectChunk | MeshViewerMaterialChunk | null;

/**
The chunks of the editor of a 3DS file, as `Reader3ds` labels them while it
reads (see `Reader3ds` of `@vitral/base`), which `MeshAssetViewer` collects
with a `MonitoredPersistenceElement` to know what the element paths of its
host name: the overlay of the host is built from the same labels.

Each chunk of the editor is identified by its name: an object chunk by the
name of the object, which `Reader3ds` gives to the bodies it reads from it,
and a material chunk by the name of the material. For each object it also
keeps where each face of the file went in the mesh: `Reader3ds` orders the
triangles by material, as the material mappings list them, and leaves out
the faces no mapping lists.
*/
export class MeshViewerChunkIndex {
    /** The labels whose values are kept: the name of an object, of a material, and the material mappings. */
    private static readonly KEPT_VALUES = new Set(["object", "name", "materialMapping"]);

    private readonly labels = new Map<number, ReadLabel>();
    private readonly roots: ReadLabel[] = [];
    private indexedChunks: MeshViewerEditorChunk[] | null = null;

    /** The sink to give the `MonitoredPersistenceElement` that reads the file. */
    private readonly sink: PersistenceEventSink = (event: PersistenceEvent) => this.accept(event);

    /** The chunks of the editor, in file order: `editorChunks()[k]` is `editor.chunk[k]`. */
    public editorChunks(): readonly MeshViewerEditorChunk[] {
        if (this.indexedChunks === null) {
            const editor = MeshViewerChunkIndex.find(this.roots, "editor");
            this.indexedChunks = editor === null ? [] : MeshViewerChunkIndex.indexEditor(editor);
        }
        return this.indexedChunks;
    }

    private accept(event: PersistenceEvent): void {
        if (event.getOperation() === PersistenceOperation.LABEL_START) {
            const label: ReadLabel = { name: event.getLabelName() ?? "", children: [], values: [] };
            this.labels.set(event.getLabelId(), label);
            const parent = this.labels.get(event.getParentLabelId());
            (parent === undefined ? this.roots : parent.children).push(label);
        } else if (event.getOperation() === PersistenceOperation.READ && event.getValue() !== null) {
            const parent = this.labels.get(event.getParentLabelId());
            if (parent !== undefined && MeshViewerChunkIndex.KEPT_VALUES.has(parent.name)) {
                parent.values.push(event.getValue()!);
            }
        }
    }

    private static indexEditor(editor: ReadLabel): MeshViewerEditorChunk[] {
        const occurrences = new Map<string, number>();
        return editor.children
            .filter((chunk) => chunk.name === "chunk")
            .map((chunk) => {
                const object = chunk.children.find((child) => child.name === "object");
                if (object !== undefined) {
                    const name = object.values[0] ?? "";
                    const occurrence = occurrences.get(name) ?? 0;
                    occurrences.set(name, occurrence + 1);
                    return MeshViewerChunkIndex.indexObject(object, name, occurrence);
                }
                const material = chunk.children.find((child) => child.name === "material");
                if (material !== undefined) {
                    const name = MeshViewerChunkIndex.find(material.children, "name")?.values[0] ?? "";
                    return { kind: "material", name };
                }
                return null;
            });
    }

    private static indexObject(object: ReadLabel, name: string, occurrence: number): MeshViewerObjectChunk {
        const mesh = MeshViewerChunkIndex.find(object.children, "triangleMesh");
        const vertices = mesh === null ? null : MeshViewerChunkIndex.find(mesh.children, "vertices");
        const faces = mesh === null ? null : MeshViewerChunkIndex.find(mesh.children, "faces");
        const faceCount = faces === null ? 0 : faces.children.filter((child) => child.name === "face").length;
        const mappings: MeshViewerMaterialMapping[] = [];
        const faceSubChunkMappings: number[] = [];
        for (const subChunk of faces?.children.filter((child) => child.name === "chunk") ?? []) {
            const mapping = subChunk.children.find((child) => child.name === "materialMapping");
            faceSubChunkMappings.push(mapping === undefined ? -1 : mappings.length);
            if (mapping !== undefined) {
                mappings.push({
                    materialName: mapping.values[0] ?? "",
                    faces: mapping.values.slice(2).map((value) => Number(value)),
                });
            }
        }
        return {
            kind: "object",
            name,
            occurrence,
            hasMesh: mesh !== null,
            vertexCount: vertices === null ? 0 : vertices.children.filter((child) => child.name === "vertex").length,
            faceCount,
            faceTriangles: MeshViewerChunkIndex.faceTriangles(faceCount, mappings),
            faceSubChunkMappings,
            mappings,
        };
    }

    /** Where `_Reader3dsMeshBuilder` puts each face: in the order of the mappings, or as read without them. */
    private static faceTriangles(faceCount: number, mappings: readonly MeshViewerMaterialMapping[]): Int32Array {
        const triangles = new Int32Array(faceCount);
        if (mappings.length === 0) {
            return triangles.map((_, face) => face);
        }
        triangles.fill(-1);
        let next = 0;
        for (const mapping of mappings) {
            for (const face of mapping.faces) {
                if (face < faceCount) {
                    triangles[face] = next;
                }
                next++;
            }
        }
        return triangles;
    }

    /** The first label with the name, searched breadth first. */
    private static find(labels: readonly ReadLabel[], name: string): ReadLabel | null {
        const queue = [...labels];
        for (let i = 0; i < queue.length; i++) {
            const label = queue[i]!;
            if (label.name === name) {
                return label;
            }
            queue.push(...label.children);
        }
        return null;
    }

    public getSink(): PersistenceEventSink {
        return this.sink;
    }
}
