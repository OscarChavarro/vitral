import { FundamentalEntity } from "../FundamentalEntity.js";

export class BinaryTreeNode<T> extends FundamentalEntity {
    private data: T;
    /// ARENA: node of the same tree; the tree has no owner class: whoever creates the nodes owns them
    private siblingRef: BinaryTreeNode<T> | null = null;
    /// ARENA: node of the same tree; the tree has no owner class: whoever creates the nodes owns them
    private childRef: BinaryTreeNode<T> | null = null;
    public constructor(data: T) {
        super();
        this.data = data;
    }
    /// ARENA (return): node of the same tree; whoever creates the nodes owns them
    public getSibling(): BinaryTreeNode<T> | null {
        return this.siblingRef;
    }
    /// ARENA: `siblingRef`: kept in attribute `siblingRef`
    public setSibling(siblingRef: BinaryTreeNode<T> | null): void {
        this.siblingRef = siblingRef;
    }
    /// ARENA (return): node of the same tree; whoever creates the nodes owns them
    public getChild(): BinaryTreeNode<T> | null {
        return this.childRef;
    }
    /// ARENA: `childRef`: kept in attribute `childRef`
    public setChild(childRef: BinaryTreeNode<T> | null): void {
        this.childRef = childRef;
    }
    public getData(): T {
        return this.data;
    }
    public setData(data: T): void {
        this.data = data;
    }
}
