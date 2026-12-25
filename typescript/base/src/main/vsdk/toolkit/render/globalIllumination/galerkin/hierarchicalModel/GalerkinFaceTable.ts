import { ColorRgb } from "../../../../common/color/ColorRgb.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { PlanarFace } from "../../../../environment/geometry/element/PlanarFace.js";

/**
The input of a Galerkin solve: one row per face of the scene, indexed by the
dense face index the caller gives every face (0 to getNumberOfFaces() - 1).
Each row holds plain data only:

- the geometry of the face, a PlanarFace (positions, plane, area,
  parametrization), and its bounding box, the box of its vertices taken in
  vertex order
- its diffuse reflectance Rd and its diffuse emittance Ed, as the material
  gives them (Ed is an exitance: the solver divides it by pi), and whether the
  face is a light source
- the face index of its twin face (the other side of a double-sided
  surface), or -1

The rows are also kept in the order in which they were added, the order in
which the iterations visit the faces (getFaceInOrder).

The caller fills the table before the solve (addFace) and empties it after
(clear); the solver only reads it, so any number of threads can share it.
TypeScript: the columns are arrays grown by doubling, as the C++ ones.
*/
export class GalerkinFaceTable {
    private static readonly MINIMUM_CAPACITY = 64;

    /// OWN: part of this object until `GalerkinFaceTable.ensureCapacity`
    private face: PlanarFace[];
    /// OWN: part of this object until `GalerkinFaceTable.ensureCapacity`
    private bounds: AxisAlignedBoundingBox[];
    /// OWN: part of this object until `GalerkinFaceTable.ensureCapacity`
    private diffuseReflectance: ColorRgb[];
    /// OWN: part of this object until `GalerkinFaceTable.ensureCapacity`
    private diffuseEmittance: ColorRgb[];
    /// OWN: part of this object until `GalerkinFaceTable.ensureCapacity`
    private lightSource: boolean[];
    /// OWN: part of this object until `GalerkinFaceTable.ensureCapacity`
    private twin: Int32Array;
    /// OWN: part of this object until `GalerkinFaceTable.ensureCapacity`
    private order: Int32Array;
    private numberOfFaces: number; // Rows: the largest face index added plus one
    private numberOfOrderedFaces: number; // Faces added
    private capacity: number;

    public constructor() {
        this.face = [];
        this.bounds = [];
        this.diffuseReflectance = [];
        this.diffuseEmittance = [];
        this.lightSource = [];
        this.twin = new Int32Array(0);
        this.order = new Int32Array(0);
        this.numberOfFaces = 0;
        this.numberOfOrderedFaces = 0;
        this.capacity = 0;
    }

    /**
    Grows the columns to hold at least the given number of rows, keeping the
    rows there are; the new rows are empty (no face, no twin)
    */
    private ensureCapacity(rows: number): void {
        if (rows <= this.capacity) {
            return;
        }
        let newCapacity = this.capacity > 0 ? this.capacity : GalerkinFaceTable.MINIMUM_CAPACITY;
        while (newCapacity < rows) {
            newCapacity *= 2;
        }
        /// OWN: kept in attribute `twin`
        const newTwin = new Int32Array(newCapacity).fill(-1);
        /// OWN: kept in attribute `order`
        const newOrder = new Int32Array(newCapacity).fill(-1);
        newTwin.set(this.twin);
        newOrder.set(this.order);
        for (let i = this.capacity; i < newCapacity; i++) {
            this.face.push(new PlanarFace());
            this.bounds.push(AxisAlignedBoundingBox.empty());
            this.diffuseReflectance.push(new ColorRgb());
            this.diffuseEmittance.push(new ColorRgb());
            this.lightSource.push(false);
        }
        this.twin = newTwin;
        this.order = newOrder;
        this.capacity = newCapacity;
    }

    /** Adds the row of a face; the order of the calls is the order of getFaceInOrder */
    public addFace(
        faceIndex: number,
        inFace: PlanarFace,
        inRd: ColorRgb,
        inEd: ColorRgb,
        inLightSource: boolean,
        inTwin: number,
    ): void {
        this.ensureCapacity((faceIndex > this.numberOfOrderedFaces ? faceIndex : this.numberOfOrderedFaces) + 1);

        this.face[faceIndex] = inFace;
        // The box of the vertices, in vertex order
        let box = AxisAlignedBoundingBox.empty();
        for (let i = 0; i < inFace.getNumberOfVertices(); i++) {
            box = box.expandedBy(inFace.getPosition(i));
        }
        this.bounds[faceIndex] = box;
        this.diffuseReflectance[faceIndex] = inRd;
        this.diffuseEmittance[faceIndex] = inEd;
        this.lightSource[faceIndex] = inLightSource;
        this.twin[faceIndex] = inTwin;
        this.order[this.numberOfOrderedFaces] = faceIndex;
        this.numberOfOrderedFaces++;
        if (faceIndex + 1 > this.numberOfFaces) {
            this.numberOfFaces = faceIndex + 1;
        }
    }

    /** Removes every row */
    public clear(): void {
        this.numberOfFaces = 0;
        this.numberOfOrderedFaces = 0;
        for (let i = 0; i < this.capacity; i++) {
            this.face[i] = new PlanarFace();
            this.bounds[i] = AxisAlignedBoundingBox.empty();
            this.diffuseReflectance[i] = new ColorRgb();
            this.diffuseEmittance[i] = new ColorRgb();
            this.lightSource[i] = false;
            this.twin[i] = -1;
            this.order[i] = -1;
        }
    }

    public getNumberOfFaces(): number {
        return this.numberOfFaces;
    }

    public getNumberOfOrderedFaces(): number {
        return this.numberOfOrderedFaces;
    }

    /** The face index of the k-th face added */
    public getFaceInOrder(k: number): number {
        return this.order[k]!;
    }

    public getFace(faceIndex: number): PlanarFace {
        return this.face[faceIndex]!;
    }

    public getBounds(faceIndex: number): AxisAlignedBoundingBox {
        return this.bounds[faceIndex]!;
    }

    public getRd(faceIndex: number): ColorRgb {
        return this.diffuseReflectance[faceIndex]!;
    }

    public getEd(faceIndex: number): ColorRgb {
        return this.diffuseEmittance[faceIndex]!;
    }

    public isLightSource(faceIndex: number): boolean {
        return this.lightSource[faceIndex]!;
    }

    /** The face index of the twin face, or -1 */
    public getTwin(faceIndex: number): number {
        return this.twin[faceIndex]!;
    }
}
