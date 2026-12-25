import { _NAryTreeNode } from "./_NAryTreeNode.js";

export class _NAryTreeIntermediateNode<T> extends _NAryTreeNode<T> {
    /// OWN: subtrees of this node; released with it
    private readonly children: _NAryTreeNode<T>[] = [];
    public getChildren(): _NAryTreeNode<T>[] {
        return this.children;
    }
    /// OWN: `newNode`: ownership passes to the children of the parent found
    /// BORROW: `oldNodeRef`: valid during the call
    public replaceChild(oldNodeRef: _NAryTreeNode<T>, newNode: _NAryTreeNode<T>): boolean {
        const index = this.children.indexOf(oldNodeRef);
        if (index < 0) return false;
        /// OWN: kept in `children`
        const subtree = new _NAryTreeIntermediateNode(oldNodeRef.getData());
        subtree.getChildren().push(newNode);
        this.children[index] = subtree;
        return true;
    }
}
