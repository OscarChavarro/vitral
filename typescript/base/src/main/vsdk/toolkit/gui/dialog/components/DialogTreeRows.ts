import type { DialogTreeNode } from "./DialogTreeNode.js";

/**
Port of `vsdk.toolkit.gui.dialog.components.DialogTreeRows.Row`: a shown
node and its depth (0 for the children of the root).
*/
export class DialogTreeRowsRow {
    private readonly node: DialogTreeNode;
    private readonly depth: number;

    public constructor(node: DialogTreeNode, depth: number) {
        this.node = node;
        this.depth = depth;
    }

    public getNode(): DialogTreeNode {
        return this.node;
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
    @param root root of the tree (not shown), or null
    @param expanded the expanded nodes
    @return the shown rows, in order
    */
    public static flatten(
        root: DialogTreeNode | null,
        expanded: ReadonlySet<DialogTreeNode> | null,
    ): DialogTreeRows.Row[] {
        const rows: DialogTreeRowsRow[] = [];

        if (root !== null) {
            DialogTreeRows.addRows(root, 0, expanded, rows);
        }
        return rows;
    }

    private static addRows(
        node: DialogTreeNode,
        depth: number,
        expanded: ReadonlySet<DialogTreeNode> | null,
        rows: DialogTreeRowsRow[],
    ): void {
        for (const child of node.getChildren()) {
            rows.push(new DialogTreeRowsRow(child, depth));
            if (expanded !== null && expanded.has(child)) {
                DialogTreeRows.addRows(child, depth + 1, expanded, rows);
            }
        }
    }
}

// Java nested type: `DialogTreeRows.Row`
export namespace DialogTreeRows {
    export const Row = DialogTreeRowsRow;
    export type Row = DialogTreeRowsRow;
}
