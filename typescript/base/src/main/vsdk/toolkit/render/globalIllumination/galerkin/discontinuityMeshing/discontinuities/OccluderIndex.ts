import type { Vector3Dd } from "../../../../../common/linealAlgebra/Vector3Dd.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";

/**
A bounding box tree over the patches of the scene, for the discontinuity
location: the patches whose box meets a query box (the box of a source
polygon and a receiver, or of a receiver), in ascending patch order, so
that the location sees its candidates in the same order as a scan of every
patch. Replaces the scan of every patch for every (receiver, source) pair,
O(patches) per pair, by O(log patches + candidates)
(doc/discontinuityMeshing.md, decision 15). Built once before the location,
read-only afterwards: the workers share it.
*/
export class OccluderIndex {
    // Patches per leaf
    private static readonly LEAF_SIZE = 8;

    // Per patch: its box (6 doubles: minimum x y z, maximum x y z)
    private readonly patchBoxes: number[];
    // Per node: its box (6 doubles)
    private readonly nodeBoxes: number[];
    // Per node: first item, item count (leaves), left and right child (-1 in a leaf)
    private readonly nodeLinks: number[];
    // Patch positions, grouped by leaf
    private readonly items: number[];

    public constructor(meshes: readonly PatchMesh[]) {
        this.patchBoxes = [];
        this.nodeBoxes = [];
        this.nodeLinks = [];
        this.items = [];
        const box = new Float64Array(6);
        for (let m = 0; m < meshes.length; m++) {
            const patch = meshes[m]!.getFace();
            for (let i = 0; i < patch.getNumberOfVertices(); i++) {
                const p = patch.getPosition(i);
                for (let k = 0; k < 3; k++) {
                    const c = p.component(k);
                    box[k] = i === 0 || c < box[k]! ? c : box[k]!;
                    box[3 + k] = i === 0 || c > box[3 + k]! ? c : box[3 + k]!;
                }
            }
            for (let k = 0; k < 6; k++) {
                this.patchBoxes.push(box[k]!);
            }
            this.items.push(m);
        }
        if (this.items.length > 0) {
            this.buildNode(0, this.items.length);
        }
    }

    /**
    The node over items [first, first + count): split at the mean of the box
    centres along the longest axis of their extent; in halves by position when
    every centre falls on one side. Returns its index
    */
    private buildNode(first: number, count: number): number {
        const node = Math.trunc(this.nodeLinks.length / 4);
        const box = new Float64Array(6);
        const centreLow = new Float64Array(3);
        const centreHigh = new Float64Array(3);
        for (let i = 0; i < count; i++) {
            const item = this.items[first + i]!;
            for (let k = 0; k < 3; k++) {
                const lo = this.patchBoxes[6 * item + k]!;
                const hi = this.patchBoxes[6 * item + 3 + k]!;
                const centre = 0.5 * (lo + hi);
                box[k] = i === 0 || lo < box[k]! ? lo : box[k]!;
                box[3 + k] = i === 0 || hi > box[3 + k]! ? hi : box[3 + k]!;
                centreLow[k] = i === 0 || centre < centreLow[k]! ? centre : centreLow[k]!;
                centreHigh[k] = i === 0 || centre > centreHigh[k]! ? centre : centreHigh[k]!;
            }
        }
        for (let k = 0; k < 6; k++) {
            this.nodeBoxes.push(box[k]!);
        }
        this.nodeLinks.push(first);
        this.nodeLinks.push(count);
        this.nodeLinks.push(-1);
        this.nodeLinks.push(-1);
        if (count <= OccluderIndex.LEAF_SIZE) {
            return node;
        }
        let axis = 0;
        for (let k = 1; k < 3; k++) {
            if (centreHigh[k]! - centreLow[k]! > centreHigh[axis]! - centreLow[axis]!) {
                axis = k;
            }
        }
        let mean = 0.0;
        for (let i = 0; i < count; i++) {
            const item = this.items[first + i]!;
            mean += 0.5 * (this.patchBoxes[6 * item + axis]! + this.patchBoxes[6 * item + 3 + axis]!);
        }
        mean /= count;
        // Stable partition: the order inside each side is kept
        const low: number[] = [];
        const high: number[] = [];
        for (let i = 0; i < count; i++) {
            const item = this.items[first + i]!;
            const centre = 0.5 * (this.patchBoxes[6 * item + axis]! + this.patchBoxes[6 * item + 3 + axis]!);
            if (centre < mean) {
                low.push(item);
            } else {
                high.push(item);
            }
        }
        let lowCount = low.length;
        if (lowCount === 0 || lowCount === count) {
            lowCount = Math.trunc(count / 2);
        } else {
            for (let i = 0; i < lowCount; i++) {
                this.items[first + i] = low[i]!;
            }
            for (let i = 0; i < high.length; i++) {
                this.items[first + lowCount + i] = high[i]!;
            }
        }
        const left = this.buildNode(first, lowCount);
        const right = this.buildNode(first + lowCount, count - lowCount);
        this.nodeLinks[4 * node + 2] = left;
        this.nodeLinks[4 * node + 3] = right;
        return node;
    }

    private static overlaps(box: Float64Array, minimum: Vector3Dd, maximum: Vector3Dd, margin: number): boolean {
        for (let k = 0; k < 3; k++) {
            if (box[3 + k]! < minimum.component(k) - margin || box[k]! > maximum.component(k) + margin) {
                return false;
            }
        }
        return true;
    }

    /**
    Bottom-up merge sort of the values
    */
    private static sortAscending(values: number[], buffer: number[]): void {
        const n = values.length;
        buffer.length = 0;
        for (let i = 0; i < n; i++) {
            buffer.push(values[i]!);
        }
        let from = values;
        let to = buffer;
        for (let width = 1; width < n; width *= 2) {
            for (let low = 0; low < n; low += 2 * width) {
                const middle = low + width < n ? low + width : n;
                const high = low + 2 * width < n ? low + 2 * width : n;
                let i = low;
                let j = middle;
                for (let k = low; k < high; k++) {
                    if (i < middle && (j >= high || from[i]! <= from[j]!)) {
                        to[k] = from[i++]!;
                    } else {
                        to[k] = from[j++]!;
                    }
                }
            }
            const swap = from;
            from = to;
            to = swap;
        }
        if (from !== values) {
            for (let i = 0; i < n; i++) {
                values[i] = from[i]!;
            }
        }
    }

    /**
    The positions in the patch list of the patches whose box meets the query
    box enlarged by margin, ascending
    @param buffer scratch space of the caller
    */
    public query(minimum: Vector3Dd, maximum: Vector3Dd, margin: number, result: number[], buffer: number[]): void {
        result.length = 0;
        if (this.nodeLinks.length === 0) {
            return;
        }
        // Depth-first, with the buffer as the stack
        buffer.length = 0;
        buffer.push(0);
        const box = new Float64Array(6);
        while (buffer.length > 0) {
            const node = buffer.pop()!;
            for (let k = 0; k < 6; k++) {
                box[k] = this.nodeBoxes[6 * node + k]!;
            }
            if (!OccluderIndex.overlaps(box, minimum, maximum, margin)) {
                continue;
            }
            const left = this.nodeLinks[4 * node + 2]!;
            if (left >= 0) {
                buffer.push(this.nodeLinks[4 * node + 3]!);
                buffer.push(left);
                continue;
            }
            const first = this.nodeLinks[4 * node]!;
            const count = this.nodeLinks[4 * node + 1]!;
            for (let i = 0; i < count; i++) {
                const item = this.items[first + i]!;
                for (let k = 0; k < 6; k++) {
                    box[k] = this.patchBoxes[6 * item + k]!;
                }
                if (OccluderIndex.overlaps(box, minimum, maximum, margin)) {
                    result.push(item);
                }
            }
        }
        OccluderIndex.sortAscending(result, buffer);
    }
}
