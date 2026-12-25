import { identityHashCode } from "../lang/_IdentityHashCode.js";
import type { _HashMapEntry } from "./_HashMapEntry.js";
import { _NaturalOrderComparator } from "./_NaturalOrderComparator.js";
import { Objects } from "./Objects.js";

type _Node = _HashMapEntry<unknown, unknown>;
type _Table = (_Node | null)[];

/**
The bins of a `HashMap` that are red-black trees (`HashMap.TreeNode` of the
JDK). The nodes keep their list (`next`, `previousRef`), which is what an
iteration follows, and the root of the tree is always the first of the list:
each operation gives the list order that the JDK gives.

The nodes are ordered by spread hash, then by the natural order of the keys
(`compareTo`, numbers and strings), and then by class name and identity hash.
Identity hashes are not those of a JVM, so only the iteration order of bins
with nine or more keys that collide and have no natural order differs.
*/
export class _HashMapTreeBin {
    private static readonly UNTREEIFY_THRESHOLD = 6;
    /// OWN: shared by all the maps; it has no state
    private static readonly NATURAL_ORDER = new _NaturalOrderComparator<unknown>();

    private constructor() {}

    /** Makes a tree of the nodes of a list bin. */
    /// BORROW: `tableRef`, `headRef`: valid during the call
    public static fromList(tableRef: _Table, headRef: _Node): void {
        /// BORROW: `nodeRef`; valid in this function
        let previousRef: _Node | null = null;
        /// BORROW: parameter `headRef`, attribute `next`; valid in this function
        for (let nodeRef: _Node | null = headRef; nodeRef !== null; nodeRef = nodeRef.next) {
            nodeRef.tree = true;
            nodeRef.previousRef = previousRef;
            previousRef = nodeRef;
        }
        _HashMapTreeBin.treeify(tableRef, headRef);
    }

    /** @return the node of the key in the bin whose first node is given, or null */
    /// BORROW: `firstRef`: valid during the call
    /// BORROW (return): node of the bin
    public static get<K, V>(firstRef: _HashMapEntry<K, V>, hash: number, key: K): _HashMapEntry<K, V> | null {
        return _HashMapTreeBin.find(_HashMapTreeBin.rootOf(firstRef), hash, key) as _HashMapEntry<K, V> | null;
    }

    /**
    Looks for the key, and adds the node that `createNode` gives when it is not
    in the bin. `createNode` receives the next node of the new one.
    @return the node that already had the key, or null when one was added
    */
    /// BORROW: `tableRef`, `firstRef`: valid during the call
    /// BORROW (return): node of the bin
    public static put<K, V>(
        tableRef: (_HashMapEntry<K, V> | null)[],
        firstRef: _HashMapEntry<K, V>,
        hash: number,
        key: K,
        createNode: (next: _HashMapEntry<K, V> | null) => _HashMapEntry<K, V>,
    ): _HashMapEntry<K, V> | null {
        /// BORROW: result of `rootOf`; valid in this function
        const rootRef = _HashMapTreeBin.rootOf(firstRef) as _HashMapEntry<K, V>;
        /// BORROW: `rootRef`, `childRef`; valid in this function
        let parentRef = rootRef;
        let searched = false;
        for (;;) {
            let direction: number;
            if (hash !== parentRef.hash) {
                direction = hash < parentRef.hash ? -1 : 1;
            } else if (Objects.equals(key, parentRef.key)) {
                return parentRef;
            } else {
                direction = _HashMapTreeBin.compareComparables(key, parentRef.key);
                if (direction === 0) {
                    if (!searched) {
                        searched = true;
                        /// BORROW: result of `find`; valid in this function
                        const foundRef =
                            _HashMapTreeBin.find(parentRef.leftRef, hash, key) ??
                            _HashMapTreeBin.find(parentRef.rightRef, hash, key);
                        if (foundRef !== null) {
                            return foundRef as _HashMapEntry<K, V>;
                        }
                    }
                    direction = _HashMapTreeBin.tieBreakOrder(key, parentRef.key);
                }
            }
            /// BORROW: attributes `leftRef`, `rightRef`; valid in this function
            const childRef = direction <= 0 ? parentRef.leftRef : parentRef.rightRef;
            if (childRef !== null) {
                parentRef = childRef;
                continue;
            }

            /// BORROW: attribute `next`; valid in this function
            const nextRef = parentRef.next;
            /// OWN: kept in attribute `next` of its parent
            const node = createNode(nextRef);
            node.tree = true;
            node.parentRef = parentRef;
            node.previousRef = parentRef;
            parentRef.next = node;
            if (nextRef !== null) {
                nextRef.previousRef = node;
            }
            if (direction <= 0) {
                parentRef.leftRef = node;
            } else {
                parentRef.rightRef = node;
            }
            _HashMapTreeBin.moveRootToFront(tableRef, _HashMapTreeBin.balanceInsertion(rootRef, node));
            return null;
        }
    }

    /** Takes a node out of its bin, which becomes a list when the tree is small. */
    /// BORROW: `tableRef`, `nodeRef`: valid during the call
    public static remove(tableRef: _Table, nodeRef: _Node): void {
        const index = (tableRef.length - 1) & nodeRef.hash;
        /// BORROW: result of `rootOf`; valid in this function
        let rootRef: _Node = _HashMapTreeBin.rootOf(tableRef[index]!);

        /// BORROW: attribute `next`; valid in this function
        const nextRef = nodeRef.next;
        if (nodeRef.previousRef === null) {
            tableRef[index] = nextRef;
        } else {
            nodeRef.previousRef.next = nextRef;
        }
        if (nextRef !== null) {
            nextRef.previousRef = nodeRef.previousRef;
        }
        /// BORROW: element of `tableRef`; valid in this function
        const firstRef = tableRef[index] ?? null;
        if (firstRef === null) {
            return;
        }
        if (rootRef.rightRef === null || rootRef.leftRef === null || rootRef.leftRef.leftRef === null) {
            _HashMapTreeBin.untreeify(firstRef);
            return;
        }

        if (nodeRef.leftRef !== null && nodeRef.rightRef !== null) {
            rootRef = _HashMapTreeBin.exchangeWithSuccessor(rootRef, nodeRef);
        }
        /// BORROW: attributes `leftRef`, `rightRef`; valid in this function
        const childRef = nodeRef.leftRef ?? nodeRef.rightRef;
        if (childRef !== null) {
            rootRef = _HashMapTreeBin.replaceChild(rootRef, nodeRef, childRef);
            if (childRef === rootRef) {
                childRef.red = false;
            }
        }
        if (!nodeRef.red) {
            rootRef = _HashMapTreeBin.balanceDeletion(rootRef, childRef ?? nodeRef);
        }
        if (childRef === null && nodeRef.parentRef !== null) {
            if (nodeRef.parentRef.leftRef === nodeRef) {
                nodeRef.parentRef.leftRef = null;
            } else {
                nodeRef.parentRef.rightRef = null;
            }
        }
        _HashMapTreeBin.moveRootToFront(tableRef, rootRef);
    }

    /**
    Distributes the nodes of a bin, when the capacity grows from `oldCapacity`
    to its double, between the bins `index` and `index + oldCapacity`.
    */
    /// BORROW: `tableRef`, `headRef`: valid during the call
    public static split(tableRef: _Table, headRef: _Node, index: number, oldCapacity: number): void {
        /// BORROW: first and last nodes of each part; valid in this function
        const headsRef: (_Node | null)[] = [null, null];
        /// BORROW: first and last nodes of each part; valid in this function
        const tailsRef: (_Node | null)[] = [null, null];
        const counts = [0, 0];
        /// BORROW: attribute `next`; valid in this function
        let nextRef: _Node | null;
        /// BORROW: parameter `headRef`, `nextRef`; valid in this function
        for (let nodeRef: _Node | null = headRef; nodeRef !== null; nodeRef = nextRef) {
            nextRef = nodeRef.next;
            nodeRef.next = null;
            const part = (nodeRef.hash & oldCapacity) === 0 ? 0 : 1;
            /// BORROW: element of `tailsRef`; valid in this function
            const tailRef = tailsRef[part] ?? null;
            nodeRef.previousRef = tailRef;
            if (tailRef === null) {
                headsRef[part] = nodeRef;
            } else {
                tailRef.next = nodeRef;
            }
            tailsRef[part] = nodeRef;
            counts[part]!++;
        }
        for (let part = 0; part < 2; part++) {
            /// BORROW: element of `headsRef`; valid in this function
            const partRef = headsRef[part] ?? null;
            if (partRef === null) {
                continue;
            }
            tableRef[index + part * oldCapacity] = partRef;
            if (counts[part]! <= _HashMapTreeBin.UNTREEIFY_THRESHOLD) {
                _HashMapTreeBin.untreeify(partRef);
            } else if (headsRef[1 - part] !== null) {
                // Otherwise the whole tree moved, and it is still valid
                _HashMapTreeBin.treeify(tableRef, partRef);
            }
        }
    }

    //=================================================================

    /** Builds the tree from the list of its nodes. */
    /// BORROW: `tableRef`, `headRef`: valid during the call
    private static treeify(tableRef: _Table, headRef: _Node): void {
        /// BORROW: parameter `headRef`, result of `balanceInsertion`; valid in this function
        let rootRef: _Node = headRef;
        headRef.parentRef = null;
        headRef.leftRef = null;
        headRef.rightRef = null;
        headRef.red = false;
        /// BORROW: attribute `next`; valid in this function
        for (let nodeRef = headRef.next; nodeRef !== null; nodeRef = nodeRef.next) {
            nodeRef.leftRef = null;
            nodeRef.rightRef = null;
            /// BORROW: `rootRef`, `childRef`; valid in this function
            let parentRef: _Node = rootRef;
            for (;;) {
                const direction = _HashMapTreeBin.compareInTree(nodeRef, parentRef);
                /// BORROW: attributes `leftRef`, `rightRef`; valid in this function
                const childRef: _Node | null = direction <= 0 ? parentRef.leftRef : parentRef.rightRef;
                if (childRef !== null) {
                    parentRef = childRef;
                    continue;
                }
                nodeRef.parentRef = parentRef;
                if (direction <= 0) {
                    parentRef.leftRef = nodeRef;
                } else {
                    parentRef.rightRef = nodeRef;
                }
                break;
            }
            rootRef = _HashMapTreeBin.balanceInsertion(rootRef, nodeRef);
        }
        _HashMapTreeBin.moveRootToFront(tableRef, rootRef);
    }

    /** Makes a list bin of the nodes of a tree, in the order of their list. */
    /// BORROW: `headRef`: valid during the call
    private static untreeify(headRef: _Node): void {
        /// BORROW: parameter `headRef`, attribute `next`; valid in this function
        for (let nodeRef: _Node | null = headRef; nodeRef !== null; nodeRef = nodeRef.next) {
            nodeRef.tree = false;
            nodeRef.red = false;
            nodeRef.parentRef = null;
            nodeRef.leftRef = null;
            nodeRef.rightRef = null;
            nodeRef.previousRef = null;
        }
    }

    /// BORROW: `nodeRef`: valid during the call
    /// BORROW (return): root of the tree of the node
    private static rootOf(nodeRef: _Node): _Node {
        while (nodeRef.parentRef !== null) {
            nodeRef = nodeRef.parentRef;
        }
        return nodeRef;
    }

    /** Makes the root the first node of the list of its bin. */
    /// BORROW: `tableRef`, `rootRef`: valid during the call
    private static moveRootToFront(tableRef: _Table, rootRef: _Node): void {
        const index = (tableRef.length - 1) & rootRef.hash;
        /// BORROW: element of `tableRef`; valid in this function
        const firstRef = tableRef[index]!;
        if (firstRef === rootRef) {
            return;
        }
        if (rootRef.next !== null) {
            rootRef.next.previousRef = rootRef.previousRef;
        }
        if (rootRef.previousRef !== null) {
            rootRef.previousRef.next = rootRef.next;
        }
        firstRef.previousRef = rootRef;
        rootRef.next = firstRef;
        rootRef.previousRef = null;
        tableRef[index] = rootRef;
    }

    /** @return the node of the key in the subtree, or null */
    /// BORROW: `nodeRef`: valid during the call
    /// BORROW (return): node of the subtree
    private static find(nodeRef: _Node | null, hash: number, key: unknown): _Node | null {
        while (nodeRef !== null) {
            if (hash !== nodeRef.hash) {
                nodeRef = hash < nodeRef.hash ? nodeRef.leftRef : nodeRef.rightRef;
            } else if (Objects.equals(key, nodeRef.key)) {
                return nodeRef;
            } else if (nodeRef.leftRef === null) {
                nodeRef = nodeRef.rightRef;
            } else if (nodeRef.rightRef === null) {
                nodeRef = nodeRef.leftRef;
            } else {
                const direction = _HashMapTreeBin.compareComparables(key, nodeRef.key);
                if (direction !== 0) {
                    nodeRef = direction < 0 ? nodeRef.leftRef : nodeRef.rightRef;
                    continue;
                }
                /// BORROW: result of `find`; valid in this function
                const foundRef = _HashMapTreeBin.find(nodeRef.rightRef, hash, key);
                if (foundRef !== null) {
                    return foundRef;
                }
                nodeRef = nodeRef.leftRef;
            }
        }
        return null;
    }

    //= Order of the keys ===============================================

    /// BORROW: `nodeRef`, `otherRef`: valid during the call
    private static compareInTree(nodeRef: _Node, otherRef: _Node): number {
        if (nodeRef.hash !== otherRef.hash) {
            return nodeRef.hash < otherRef.hash ? -1 : 1;
        }
        const direction = _HashMapTreeBin.compareComparables(nodeRef.key, otherRef.key);
        return direction !== 0 ? direction : _HashMapTreeBin.tieBreakOrder(nodeRef.key, otherRef.key);
    }

    /** @return the natural order of two keys of the same class, or 0 when they have none */
    private static compareComparables(key: unknown, other: unknown): number {
        if (key === null || other === null || typeof key !== typeof other) {
            return 0;
        }
        switch (typeof key) {
            case "number":
            case "string":
            case "bigint":
                return _HashMapTreeBin.NATURAL_ORDER.compare(key, other);
            case "object":
                return Object.getPrototypeOf(key) === Object.getPrototypeOf(other) &&
                    typeof (key as { compareTo?: unknown }).compareTo === "function"
                    ? _HashMapTreeBin.NATURAL_ORDER.compare(key, other)
                    : 0;
            default:
                return 0;
        }
    }

    /** `HashMap.TreeNode.tieBreakOrder`: by class name, then by identity hash; never 0. */
    private static tieBreakOrder(key: unknown, other: unknown): number {
        if (key !== null && key !== undefined && other !== null && other !== undefined) {
            const name = _HashMapTreeBin.className(key);
            const otherName = _HashMapTreeBin.className(other);
            if (name !== otherName) {
                return name < otherName ? -1 : 1;
            }
        }
        return _HashMapTreeBin.identityOf(key) <= _HashMapTreeBin.identityOf(other) ? -1 : 1;
    }

    private static className(key: unknown): string {
        switch (typeof key) {
            case "string":
                return "java.lang.String";
            case "number":
                return "java.lang.Double";
            case "bigint":
                return "java.lang.Long";
            case "boolean":
                return "java.lang.Boolean";
            default:
                return (key as { constructor?: { name: string } }).constructor?.name ?? "";
        }
    }

    private static identityOf(key: unknown): number {
        if (key === null || key === undefined) {
            return 0;
        }
        return typeof key === "object" || typeof key === "function" ? identityHashCode(key) : 1;
    }

    //= Red-black tree ==================================================

    /** Puts `newRef` in the place that `nodeRef` has under its parent. */
    /// BORROW: all the parameters: valid during the call
    /// BORROW (return): root of the tree
    private static replaceChild(rootRef: _Node, nodeRef: _Node, newRef: _Node): _Node {
        /// BORROW: attribute `parentRef`; valid in this function
        const parentRef = nodeRef.parentRef;
        newRef.parentRef = parentRef;
        if (parentRef === null) {
            return newRef;
        }
        if (parentRef.leftRef === nodeRef) {
            parentRef.leftRef = newRef;
        } else {
            parentRef.rightRef = newRef;
        }
        return rootRef;
    }

    /** Rotates the subtree of `nodeRef` to the left or to the right. */
    /// BORROW: `rootRef`, `nodeRef`: valid during the call
    /// BORROW (return): root of the tree
    private static rotate(rootRef: _Node, nodeRef: _Node, toLeft: boolean): _Node {
        /// BORROW: attributes `rightRef`, `leftRef`; valid in this function
        const childRef = toLeft ? nodeRef.rightRef : nodeRef.leftRef;
        if (childRef === null) {
            return rootRef;
        }
        /// BORROW: attributes `leftRef`, `rightRef`; valid in this function
        const innerRef = toLeft ? childRef.leftRef : childRef.rightRef;
        if (innerRef !== null) {
            innerRef.parentRef = nodeRef;
        }
        rootRef = _HashMapTreeBin.replaceChild(rootRef, nodeRef, childRef);
        if (childRef.parentRef === null) {
            childRef.red = false;
        }
        nodeRef.parentRef = childRef;
        if (toLeft) {
            nodeRef.rightRef = innerRef;
            childRef.leftRef = nodeRef;
        } else {
            nodeRef.leftRef = innerRef;
            childRef.rightRef = nodeRef;
        }
        return rootRef;
    }

    /** Restores the colors after adding `nodeRef` as a leaf. */
    /// BORROW: `rootRef`, `nodeRef`: valid during the call
    /// BORROW (return): root of the tree
    private static balanceInsertion(rootRef: _Node, nodeRef: _Node): _Node {
        nodeRef.red = true;
        for (;;) {
            /// BORROW: attribute `parentRef`; valid in this function
            let parentRef = nodeRef.parentRef;
            if (parentRef === null) {
                nodeRef.red = false;
                return nodeRef;
            }
            /// BORROW: attribute `parentRef`; valid in this function
            const grandparentRef = parentRef.parentRef;
            if (!parentRef.red || grandparentRef === null) {
                return rootRef;
            }
            const onLeft = grandparentRef.leftRef === parentRef;
            /// BORROW: attributes `rightRef`, `leftRef`; valid in this function
            const uncleRef = onLeft ? grandparentRef.rightRef : grandparentRef.leftRef;
            if (uncleRef !== null && uncleRef.red) {
                uncleRef.red = false;
                parentRef.red = false;
                grandparentRef.red = true;
                nodeRef = grandparentRef;
                continue;
            }
            if (nodeRef === (onLeft ? parentRef.rightRef : parentRef.leftRef)) {
                rootRef = _HashMapTreeBin.rotate(rootRef, parentRef, onLeft);
                [nodeRef, parentRef] = [parentRef, nodeRef];
            }
            parentRef.red = false;
            grandparentRef.red = true;
            rootRef = _HashMapTreeBin.rotate(rootRef, grandparentRef, !onLeft);
        }
    }

    /** Restores the colors after a black node was taken out above `nodeRef`. */
    /// BORROW: `rootRef`, `nodeRef`: valid during the call
    /// BORROW (return): root of the tree
    private static balanceDeletion(rootRef: _Node, nodeRef: _Node): _Node {
        while (nodeRef !== rootRef) {
            /// BORROW: attribute `parentRef`; valid in this function
            const parentRef: _Node | null = nodeRef.parentRef;
            if (parentRef === null) {
                nodeRef.red = false;
                return nodeRef;
            }
            if (nodeRef.red) {
                nodeRef.red = false;
                return rootRef;
            }
            const onLeft: boolean = parentRef.leftRef === nodeRef;
            /// BORROW: attributes `rightRef`, `leftRef`; valid in this function
            let siblingRef: _Node | null = onLeft ? parentRef.rightRef : parentRef.leftRef;
            if (siblingRef !== null && siblingRef.red) {
                siblingRef.red = false;
                parentRef.red = true;
                rootRef = _HashMapTreeBin.rotate(rootRef, parentRef, onLeft);
                siblingRef = onLeft ? parentRef.rightRef : parentRef.leftRef;
            }
            if (siblingRef === null) {
                nodeRef = parentRef;
                continue;
            }
            /// BORROW: attributes `leftRef`, `rightRef`; valid in this function
            const nearRef: _Node | null = onLeft ? siblingRef.leftRef : siblingRef.rightRef;
            /// BORROW: attributes `rightRef`, `leftRef`, `siblingRef`; valid in this function
            let farRef: _Node | null = onLeft ? siblingRef.rightRef : siblingRef.leftRef;
            if (farRef === null || !farRef.red) {
                siblingRef.red = true;
                if (nearRef === null || !nearRef.red) {
                    nodeRef = parentRef;
                    continue;
                }
                nearRef.red = false;
                rootRef = _HashMapTreeBin.rotate(rootRef, siblingRef, !onLeft);
                farRef = siblingRef;
                siblingRef = nearRef;
            }
            siblingRef.red = parentRef.red;
            farRef.red = false;
            parentRef.red = false;
            return _HashMapTreeBin.rotate(rootRef, parentRef, onLeft);
        }
        return rootRef;
    }

    /**
    Exchanges the places and the colors of a node with two children and of
    the node that follows it in the order of the tree.
    */
    /// BORROW: `rootRef`, `nodeRef`: valid during the call
    /// BORROW (return): root of the tree
    private static exchangeWithSuccessor(rootRef: _Node, nodeRef: _Node): _Node {
        /// BORROW: attribute `leftRef`; valid in this function
        const leftRef = nodeRef.leftRef!;
        /// BORROW: attribute `rightRef`; valid in this function
        const rightRef = nodeRef.rightRef!;
        /// BORROW: `rightRef`, attribute `leftRef`; valid in this function
        let successorRef = rightRef;
        while (successorRef.leftRef !== null) {
            successorRef = successorRef.leftRef;
        }
        [successorRef.red, nodeRef.red] = [nodeRef.red, successorRef.red];
        /// BORROW: attribute `parentRef`; valid in this function
        const successorParentRef = successorRef.parentRef!;
        /// BORROW: attribute `rightRef`; valid in this function
        const successorRightRef = successorRef.rightRef;

        rootRef = _HashMapTreeBin.replaceChild(rootRef, nodeRef, successorRef);
        successorRef.leftRef = leftRef;
        leftRef.parentRef = successorRef;
        if (successorRef === rightRef) {
            successorRef.rightRef = nodeRef;
            nodeRef.parentRef = successorRef;
        } else {
            successorRef.rightRef = rightRef;
            rightRef.parentRef = successorRef;
            successorParentRef.leftRef = nodeRef;
            nodeRef.parentRef = successorParentRef;
        }
        nodeRef.leftRef = null;
        nodeRef.rightRef = successorRightRef;
        if (successorRightRef !== null) {
            successorRightRef.parentRef = nodeRef;
        }
        return rootRef;
    }
}
