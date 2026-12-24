import type { BinnedSahStoppingLeafVisitor } from "./BinnedSahStoppingLeafVisitor.js";
import { BinnedSahTraversal } from "./BinnedSahTraversal.js";

/**
Adapts the visitor interface that may stop the traversal to the shared loop.
Reused through a `BinnedSahTraversalWorkspace` (cpp: a local of the
traversal).
*/
export class _BinnedSahStoppingVisitor implements BinnedSahStoppingLeafVisitor, BinnedSahTraversal.LeafVisitor {
    private visitor: BinnedSahStoppingLeafVisitor | null;

    public constructor() {
        this.visitor = null;
    }

    public setVisitor(inVisitor: BinnedSahStoppingLeafVisitor): void {
        this.visitor = inVisitor;
    }

    public visit(primitive: number, inOutBestT: number[]): boolean {
        return this.visitor!.visit(primitive, inOutBestT);
    }

    public visitLeaf(
        order: Int32Array,
        first: number,
        count: number,
        inOutBestT: number[],
        entryTests: number[],
    ): boolean {
        return BinnedSahTraversal.visitPrimitives(this, order, first, count, inOutBestT, entryTests);
    }
}
