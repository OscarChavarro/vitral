import { FundamentalEntity } from "../FundamentalEntity.js";
import { VSDK } from "../VSDK.js";
import { Logger } from "../logging/Logger.js";
import { _NAryTreeIntermediateNode } from "./_NAryTreeIntermediateNode.js";
import { _NAryTreeLeafNode } from "./_NAryTreeLeafNode.js";
import { _NAryTreeNode } from "./_NAryTreeNode.js";

/** Java-compatible N-ary tree. Roots are level one and values are expected unique. */
export class NAryTree<T> extends FundamentalEntity {
    /// OWN: root of the tree, made here or given to `setRoot`; released with this tree
    private root: _NAryTreeNode<T> | null;
    public constructor(rootContent?: T) {
        super();
        this.root = arguments.length === 0 ? null : new _NAryTreeLeafNode(rootContent as T);
    }
    /// BORROW (return): attribute `root`
    public getRoot(): _NAryTreeNode<T> | null {
        return this.root;
    }
    /// OWN: `root`: ownership passes to `root`
    public setRoot(root: _NAryTreeNode<T> | null): void {
        this.root = root;
    }
    /// BORROW (return): result of `NAryTree.search`
    public searchNodeByContent(key: T): _NAryTreeNode<T> | null {
        return this.root === null ? null : this.search(this.root, key);
    }

    public addChild(existingNodeData: T, newData: T): boolean {
        /// BORROW: result of `NAryTree.searchNodeByContent`; valid in this function
        const parentRef = this.searchNodeByContent(existingNodeData);
        if (parentRef === null) return false;
        if (parentRef instanceof _NAryTreeIntermediateNode) {
            parentRef.getChildren().push(new _NAryTreeLeafNode(newData));
            return true;
        }
        if (parentRef instanceof _NAryTreeLeafNode) {
            if (parentRef === this.root) {
                /// OWN: kept in attribute `root`
                const node = new _NAryTreeIntermediateNode(parentRef.getData());
                node.getChildren().push(new _NAryTreeLeafNode(newData));
                this.root = node;
                return true;
            } else {
                /// BORROW: result of `NAryTree.searchParent`; valid in this function
                const grandparentRef = this.searchParent(this.root!, parentRef);
                if (grandparentRef === null) {
                    Logger.reportMessage(this, VSDK.FATAL_ERROR, "addChild", "unexpected structure! ");
                    return false;
                }
                return grandparentRef.replaceChild(parentRef, new _NAryTreeLeafNode(newData));
            }
        }
        Logger.reportMessage(this, VSDK.FATAL_ERROR, "addChild", "unexpected node subclass");
        return false;
    }

    /// BORROW: `nodeRef`: valid during the call
    /// BORROW (return): parameter `nodeRef`, `candidateRef`
    private search(nodeRef: _NAryTreeNode<T>, key: T): _NAryTreeNode<T> | null {
        if (this.dataEquals(nodeRef.getData(), key)) return nodeRef;
        if (!(nodeRef instanceof _NAryTreeIntermediateNode)) return null;
        /// BORROW: element of `nodeRef.getChildren()`; valid in this function
        for (const childRef of nodeRef.getChildren()) {
            /// BORROW: result of `NAryTree.search`; valid in this function
            const candidateRef = this.search(childRef, key);
            if (candidateRef !== null) return candidateRef;
        }
        return null;
    }
    /// BORROW: `nodeRef`, `keyRef`: valid during the call
    /// BORROW (return): parameter `nodeRef`, `candidateRef`
    private searchParent(nodeRef: _NAryTreeNode<T>, keyRef: _NAryTreeNode<T>): _NAryTreeIntermediateNode<T> | null {
        if (!(nodeRef instanceof _NAryTreeIntermediateNode)) return null;
        if (nodeRef.getChildren().includes(keyRef)) return nodeRef;
        /// BORROW: element of `nodeRef.getChildren()`; valid in this function
        for (const childRef of nodeRef.getChildren()) {
            /// BORROW: result of `NAryTree.searchParent`; valid in this function
            const candidateRef = this.searchParent(childRef, keyRef);
            if (candidateRef !== null) return candidateRef;
        }
        return null;
    }
    private dataEquals(left: T, right: T): boolean {
        if (left === right) return true;
        if (
            left !== null &&
            typeof left === "object" &&
            "equals" in left &&
            typeof (left as { equals?: unknown }).equals === "function"
        )
            return (left as { equals(value: unknown): boolean }).equals(right);
        return false;
    }
}
