import type { DialogTreeNode } from "./DialogTreeNode.js";

/**
Port of `vsdk.toolkit.gui.dialog.components.DialogTreeRows.Row`: a shown
node and its depth (0 for the children of the root).
*/
export class DialogTreeRowsRow {
    /// BORROW: node of the tree given to build the rows; valid while that tree lives and is not changed
    private readonly nodeRef: DialogTreeNode;
    private readonly depth: number;

    /// BORROW: `nodeRef`: kept in attribute `nodeRef`
    public constructor(nodeRef: DialogTreeNode, depth: number) {
        this.nodeRef = nodeRef;
        this.depth = depth;
    }

    /// BORROW (return): attribute `nodeRef`
    public getNode(): DialogTreeNode {
        return this.nodeRef;
    }

    public getDepth(): number {
        return this.depth;
    }
}

/**
Port of `vsdk.toolkit.gui.dialog.components.DialogTreeRows`.

Rows shown by a tree view drawn by its host (the Xt and GTK 4 tree views; a
Swing `JTree` keeps its own rows): the children of the root, depth first,
each followed by the rows of its children when it is expanded.

Java's `Set<DialogTreeNode>` is a `ReadonlySet` (by identity, as
`DialogTreeNode` has no `equals`), its `List` an array.
*/
export class DialogTreeRows {
    private constructor() {}

    /**
    @param rootRef root of the tree (not shown), or null
    @param expandedRef the expanded nodes
    @return the shown rows, in order
    */
    /// BORROW: `rootRef`, `expandedRef`: valid during the call
    public static flatten(
        rootRef: DialogTreeNode | null,
        expandedRef: ReadonlySet<DialogTreeNode> | null,
    ): DialogTreeRows.Row[] {
        const rows: DialogTreeRowsRow[] = [];

        if (rootRef !== null) {
            DialogTreeRows.addRows(rootRef, 0, expandedRef, rows);
        }
        return rows;
    }

    /// BORROW: `nodeRef`, `expandedRef`: valid during the call
    private static addRows(
        nodeRef: DialogTreeNode,
        depth: number,
        expandedRef: ReadonlySet<DialogTreeNode> | null,
        rows: DialogTreeRowsRow[],
    ): void {
        /// BORROW: element of `nodeRef.getChildren()`; valid in this function
        for (const childRef of nodeRef.getChildren()) {
            rows.push(new DialogTreeRowsRow(childRef, depth));
            if (expandedRef !== null && expandedRef.has(childRef)) {
                DialogTreeRows.addRows(childRef, depth + 1, expandedRef, rows);
            }
        }
    }
}

// Java nested type: `DialogTreeRows.Row`
export namespace DialogTreeRows {
    export const Row = DialogTreeRowsRow;
    export type Row = DialogTreeRowsRow;
}
