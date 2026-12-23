/**
Faces and geometry nodes that a visibility test of a Galerkin solve must
ignore, typically the source and receiver of a form factor (and their twins),
to avoid immediate self-intersections.

Up to four faces (face indices of the GalerkinFaceTable, -1 for none) and up
to two nodes of the GalerkinGeometryTable (-1 for none), each one with the
interval of the face indices below it (empty when first > last): a face of
that interval is excluded wherever the visibility test finds it.

Shared, read-only: it has no setters, and every query is const.
*/
export class GalerkinRayExclusions {
    private static readonly MAXIMUM_EXCLUDED_FACES = 4;

    private readonly excludedFace0: number;
    private readonly excludedFace1: number;
    private readonly excludedFace2: number;
    private readonly excludedFace3: number;
    private readonly excludedNode1: number;
    private readonly excludedNode2: number;
    // Face index intervals of the excluded nodes, empty when first > last
    private readonly excludedFirstFace1: number;
    private readonly excludedLastFace1: number;
    private readonly excludedFirstFace2: number;
    private readonly excludedLastFace2: number;

    /** Without arguments, excludes nothing */
    public constructor();
    public constructor(
        face0: number,
        face1: number,
        face2: number,
        face3: number,
        node1: number,
        firstFace1: number,
        lastFace1: number,
        node2: number,
        firstFace2: number,
        lastFace2: number,
    );
    public constructor(
        face0: number = -1,
        face1: number = -1,
        face2: number = -1,
        face3: number = -1,
        node1: number = -1,
        firstFace1: number = 0,
        lastFace1: number = -1,
        node2: number = -1,
        firstFace2: number = 0,
        lastFace2: number = -1,
    ) {
        this.excludedFace0 = face0;
        this.excludedFace1 = face1;
        this.excludedFace2 = face2;
        this.excludedFace3 = face3;
        this.excludedNode1 = node1;
        this.excludedNode2 = node2;
        this.excludedFirstFace1 = firstFace1;
        this.excludedLastFace1 = lastFace1;
        this.excludedFirstFace2 = firstFace2;
        this.excludedLastFace2 = lastFace2;
    }

    /** True when the face is one of the excluded faces or lies below an excluded node */
    public excludesFace(faceIndex: number): boolean {
        if (
            this.excludedFace0 === faceIndex ||
            this.excludedFace1 === faceIndex ||
            this.excludedFace2 === faceIndex ||
            this.excludedFace3 === faceIndex
        ) {
            return true;
        }
        return (
            (faceIndex >= this.excludedFirstFace1 && faceIndex <= this.excludedLastFace1) ||
            (faceIndex >= this.excludedFirstFace2 && faceIndex <= this.excludedLastFace2)
        );
    }

    /** True when the node is one of the excluded nodes */
    public excludesNode(node: number): boolean {
        return node >= 0 && (node === this.excludedNode1 || node === this.excludedNode2);
    }

    public static getMaximumExcludedFaces(): number {
        return GalerkinRayExclusions.MAXIMUM_EXCLUDED_FACES;
    }

    /** The excluded face at the index (0 to 3), or -1 */
    public getExcludedFace(index: number): number {
        switch (index) {
            case 0:
                return this.excludedFace0;
            case 1:
                return this.excludedFace1;
            case 2:
                return this.excludedFace2;
            case 3:
                return this.excludedFace3;
            default:
                return -1;
        }
    }

    public getExcludedNode1(): number {
        return this.excludedNode1;
    }

    public getExcludedNode2(): number {
        return this.excludedNode2;
    }

    public getExcludedFirstFace1(): number {
        return this.excludedFirstFace1;
    }

    public getExcludedLastFace1(): number {
        return this.excludedLastFace1;
    }

    public getExcludedFirstFace2(): number {
        return this.excludedFirstFace2;
    }

    public getExcludedLastFace2(): number {
        return this.excludedLastFace2;
    }
}
