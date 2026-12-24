import type { BinnedSahLeafVisitor } from "./BinnedSahLeafVisitor.js";
import type { BinnedSahStoppingLeafVisitor } from "./BinnedSahStoppingLeafVisitor.js";
import { BinnedSahTraversal } from "./BinnedSahTraversal.js";

/**
Adapts a closest hit visitor, which never stops, to the traversal loop
shared with `BinnedSahHierarchy.traverse`. Reused through a
`BinnedSahTraversalWorkspace` (cpp: a local of the traversal).
*/
export class _BinnedSahNeverStoppingVisitor implements BinnedSahStoppingLeafVisitor, BinnedSahTraversal.LeafVisitor {
    private visitor: BinnedSahLeafVisitor | null;

    public constructor() {
        this.visitor = null;
    }

    public setVisitor(inVisitor: BinnedSahLeafVisitor): void {
        this.visitor = inVisitor;
    }

    public visit(primitive: number, inOutBestT: number[]): boolean {
        this.visitor!.visit(primitive, inOutBestT);
        return false;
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
