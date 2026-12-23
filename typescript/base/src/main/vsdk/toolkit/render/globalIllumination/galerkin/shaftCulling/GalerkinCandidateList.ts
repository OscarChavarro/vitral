import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";

/**
The occluder candidates of a visibility test of a Galerkin solve: an ordered
list of entries, each one either a node of the GalerkinGeometryTable or a face
set made by shaft culling (the faces of a primitive node that lie in a shaft),
which holds its faces (face indices of the GalerkinFaceTable) and the bounding
box around them.

The visibility tests visit the entries in their order. A face set is visited
as a FACE_SET node: its bounding box first, then its faces.

Mutable while shaft culling fills it; then read-only.
*/
export class GalerkinCandidateList {
    private readonly node: number[]; // The node of each entry, -1 for a face set
    private readonly firstFace: number[]; // Of the face set of each entry in faces
    private readonly numberOfFaces: number[];
    private readonly bounds: AxisAlignedBoundingBox[]; // Of the face set of each entry
    private readonly faces: number[]; // The faces of every face set, contiguous per entry

    public constructor() {
        this.node = [];
        this.firstFace = [];
        this.numberOfFaces = [];
        this.bounds = [];
        this.faces = [];
    }

    /** Appends a node of the geometry table */
    public addNode(inNode: number): void {
        this.node.push(inNode);
        this.firstFace.push(this.faces.length);
        this.numberOfFaces.push(0);
        this.bounds.push(AxisAlignedBoundingBox.empty());
    }

    /** Appends a face set: the faces of the list, with the bounding box given */
    public addFaceSet(faceList: readonly number[], faceSetBounds: AxisAlignedBoundingBox): void {
        this.node.push(-1);
        this.firstFace.push(this.faces.length);
        this.numberOfFaces.push(faceList.length);
        this.bounds.push(faceSetBounds);
        for (let i = 0; i < faceList.length; i++) {
            this.faces.push(faceList[i]!);
        }
    }

    /** Appends a copy of the entry of another list */
    public addEntryOf(other: GalerkinCandidateList, entry: number): void {
        if (!other.isFaceSet(entry)) {
            this.addNode(other.getNode(entry));
            return;
        }
        this.node.push(-1);
        this.firstFace.push(this.faces.length);
        this.numberOfFaces.push(other.getNumberOfFaces(entry));
        this.bounds.push(other.getBounds(entry));
        for (let k = 0; k < other.getNumberOfFaces(entry); k++) {
            this.faces.push(other.getFace(entry, k));
        }
    }

    /** Removes every entry */
    public clear(): void {
        this.node.length = 0;
        this.firstFace.length = 0;
        this.numberOfFaces.length = 0;
        this.bounds.length = 0;
        this.faces.length = 0;
    }

    public size(): number {
        return this.node.length;
    }

    /** The node of the entry, -1 when the entry is a face set */
    public getNode(entry: number): number {
        return this.node[entry]!;
    }

    public isFaceSet(entry: number): boolean {
        return this.node[entry]! < 0;
    }

    public getNumberOfFaces(entry: number): number {
        return this.numberOfFaces[entry]!;
    }

    /** The k-th face of the face set of the entry */
    public getFace(entry: number, k: number): number {
        return this.faces[this.firstFace[entry]! + k]!;
    }

    public getBounds(entry: number): AxisAlignedBoundingBox {
        return this.bounds[entry]!;
    }
}
