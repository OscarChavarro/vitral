import type { Ray } from "../element/Ray.js";
import { BinnedSahHierarchy } from "./BinnedSahHierarchy.js";
import type { BinnedSahStoppingLeafVisitor } from "./BinnedSahStoppingLeafVisitor.js";
import type { BinnedSahTraversalWorkspace } from "./BinnedSahTraversalWorkspace.js";

/**
Traversal loop of a `BinnedSahHierarchy`, generic on the class of the leaf
visitor (cpp: a template, so that the leaf test of a class known at compile
time is inlined in the loop; TypeScript leaves that to the optimizer of the
engine).
*/
export class BinnedSahTraversal {
    /** The `visitLeaf` of the visitors with `visit(primitive, inOutBestT)` */
    /// BORROW: `orderRef`: valid during the call
    public static visitPrimitives<Visitor extends BinnedSahStoppingLeafVisitor>(
        visitor: Visitor,
        orderRef: Int32Array,
        first: number,
        count: number,
        inOutBestT: number[],
        entryTests: number[],
    ): boolean {
        for (let i = first; i < first + count; i++) {
            if (visitor.visit(orderRef[i]!, inOutBestT)) {
                entryTests[0] = entryTests[0]! + i - first + 1;
                return true;
            }
        }
        entryTests[0] = entryTests[0]! + count;
        return false;
    }

    /**
    The traversal loop of every query, on a non empty hierarchy: a stack, nearest
    child first, nodes farther than the closest hit skipped. Counts node visits and leaf entries locally; returns false on stack
    overflow. The stacks are those of one level of the workspace (TypeScript
    keeps the slab of the ray in locals).
    @param visitor its `visitLeaf` ends the traversal by returning true
    @param inOutBestT, nodeVisits, entryTests one-element input/output holders
    */
    /// BORROW: `boundsRef`, `linksRef`: valid during the call
    /// BORROW: `orderRef`: primitive order array of the hierarchy; valid during the traversal
    public static traverseNodes<Visitor extends BinnedSahTraversal.LeafVisitor>(
        boundsRef: Float64Array,
        linksRef: Int32Array,
        orderRef: Int32Array,
        ray: Ray,
        visitor: Visitor,
        inOutBestT: number[],
        nodeVisits: number[],
        entryTests: number[],
        workspace: BinnedSahTraversalWorkspace,
        level: number,
    ): boolean {
        // Slab entry parameters (RaySlab), kept in locals
        const o = ray.getOrigin();
        const d = ray.getDirection();
        const ox = o.x();
        const oy = o.y();
        const oz = o.z();
        const dx = d.x();
        const dy = d.y();
        const dz = d.z();
        const px = dx === 0.0;
        const py = dy === 0.0;
        const pz = dz === 0.0;
        const ix = px ? 0.0 : 1.0 / dx;
        const iy = py ? 0.0 : 1.0 / dy;
        const iz = pz ? 0.0 : 1.0 / dz;
        // Entry parameter of the ray in the box of node n clipped to
        // [0, tMax], or -1 on a miss or an empty box (RaySlab.entry)
        const entry = (n: number, tMax: number): number => {
            const b = 6 * n;
            let tNear = 0.0;
            let tFar = tMax;
            let lo = boundsRef[b]!;
            let hi = boundsRef[b + 3]!;
            if (lo > hi) {
                return -1.0;
            }
            if (px) {
                if (ox < lo || ox > hi) {
                    return -1.0;
                }
            } else {
                let t0 = (lo - ox) * ix;
                let t1 = (hi - ox) * ix;
                if (t0 > t1) {
                    const swap = t0;
                    t0 = t1;
                    t1 = swap;
                }
                tNear = t0 > tNear ? t0 : tNear;
                tFar = t1 < tFar ? t1 : tFar;
                if (tNear > tFar) {
                    return -1.0;
                }
            }
            lo = boundsRef[b + 1]!;
            hi = boundsRef[b + 4]!;
            if (lo > hi) {
                return -1.0;
            }
            if (py) {
                if (oy < lo || oy > hi) {
                    return -1.0;
                }
            } else {
                let t0 = (lo - oy) * iy;
                let t1 = (hi - oy) * iy;
                if (t0 > t1) {
                    const swap = t0;
                    t0 = t1;
                    t1 = swap;
                }
                tNear = t0 > tNear ? t0 : tNear;
                tFar = t1 < tFar ? t1 : tFar;
                if (tNear > tFar) {
                    return -1.0;
                }
            }
            lo = boundsRef[b + 2]!;
            hi = boundsRef[b + 5]!;
            if (lo > hi) {
                return -1.0;
            }
            if (pz) {
                if (oz < lo || oz > hi) {
                    return -1.0;
                }
            } else {
                let t0 = (lo - oz) * iz;
                let t1 = (hi - oz) * iz;
                if (t0 > t1) {
                    const swap = t0;
                    t0 = t1;
                    t1 = swap;
                }
                tNear = t0 > tNear ? t0 : tNear;
                tFar = t1 < tFar ? t1 : tFar;
                if (tNear > tFar) {
                    return -1.0;
                }
            }
            return tNear;
        };

        const rootDistance = entry(0, inOutBestT[0]!);
        if (rootDistance < 0.0) {
            return true;
        }
        const nodeStack = workspace.getNodeStack(level);
        const distanceStack = workspace.getDistanceStack(level);
        let visits = 0;
        let sp = 0;
        nodeStack[sp] = 0;
        distanceStack[sp] = rootDistance;
        sp++;
        while (sp > 0) {
            sp--;
            if (distanceStack[sp]! > inOutBestT[0]!) {
                continue;
            }
            const node = nodeStack[sp]!;
            visits++;
            const first = linksRef[2 * node]!;
            const count = linksRef[2 * node + 1]!;
            if (count > 0) {
                if (visitor.visitLeaf(orderRef, first, count, inOutBestT, entryTests)) {
                    nodeVisits[0] = nodeVisits[0]! + visits;
                    return true;
                }
                continue;
            }
            let left = first;
            let right = left + 1;
            let dl = entry(left, inOutBestT[0]!);
            let dr = entry(right, inOutBestT[0]!);
            // Push the farther child first, so the nearer one is visited first.
            if (dl >= 0.0 && dr >= 0.0 && dl < dr) {
                const swapNode = left;
                left = right;
                right = swapNode;
                const swapDistance = dl;
                dl = dr;
                dr = swapDistance;
            }
            if (sp + 2 > BinnedSahHierarchy.STACK_SIZE) {
                nodeVisits[0] = nodeVisits[0]! + visits;
                return false;
            }
            if (dl >= 0.0) {
                nodeStack[sp] = left;
                distanceStack[sp] = dl;
                sp++;
            }
            if (dr >= 0.0) {
                nodeStack[sp] = right;
                distanceStack[sp] = dr;
                sp++;
            }
        }
        nodeVisits[0] = nodeVisits[0]! + visits;
        return true;
    }
}

export namespace BinnedSahTraversal {
    /** What `traverseNodes` asks of a visitor (cpp: the requirements of the
    template parameter) */
    export interface LeafVisitor {
        visitLeaf(order: Int32Array, first: number, count: number, inOutBestT: number[], entryTests: number[]): boolean;
    }
}
