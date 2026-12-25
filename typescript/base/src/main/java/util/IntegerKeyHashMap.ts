import type { MapEntry } from "./HashMap.js";

/**
One bin node of the emulated `java.util.HashMap` table. A plain node only uses
`next`; a node of a treeified bin also carries the red-black tree links and the
`prev` link a `HashMap.TreeNode` keeps.
*/
interface _BinNode<V> {
    readonly hash: number;
    readonly key: number;
    value: V;
    next: _BinNode<V> | null;
    tree: boolean;
    parent: _BinNode<V> | null;
    left: _BinNode<V> | null;
    right: _BinNode<V> | null;
    prev: _BinNode<V> | null;
    red: boolean;
}

/**
`java.util.HashMap<Integer, V>`, with the iteration order a JVM produces.

The package's general `HashMap` iterates in insertion order, which is what every
caller so far has needed: either the Java code only looked values up, or it
iterated a `LinkedHashMap`. Some callers do observe the order of a plain
`HashMap` keyed by `Integer` — `_StepSolidBuilder` numbers the vertices of a
solid read from a STEP file, and orders its edges, by walking such maps — and
for an `Integer` key that order is fully determined: `Integer.hashCode()` is
the value itself, so the order is a function of the keys and of the order they
were inserted in, never of identity hashes.

This class reproduces it by keeping the same table the JDK keeps: capacity
sixteen growing by doubling past a load factor of three quarters, the spread
hash `h ^ (h >>> 16)`, bins appended at their tail, the order-preserving
low/high split on resize, and — for a bin that reaches nine nodes in a table of
at least sixty-four — the red-black tree bins of `HashMap.TreeNode`, whose
`treeify`, `putTreeVal`, `split`, `untreeify` and `moveRootToFront` each change
the order a bin is iterated in. Lookups go through a native `Map`, which is
where they cost nothing; the table exists only to answer iteration.

`remove` is not offered: no caller removes from such a map, and a partial
emulation of it would be the only part of this class not checked against the
JDK's.
*/
export class IntegerKeyHashMap<V> implements Iterable<MapEntry<number, V>> {
    private static readonly DEFAULT_INITIAL_CAPACITY = 16;
    private static readonly LOAD_FACTOR = 0.75;
    private static readonly TREEIFY_THRESHOLD = 8;
    private static readonly UNTREEIFY_THRESHOLD = 6;
    private static readonly MIN_TREEIFY_CAPACITY = 64;

    /// OWN: buckets of this map, each one the first node of its chain or tree; released with it
    private table: (_BinNode<V> | null)[] | null = null;
    private threshold = 0;
    /// ARENA: nodes of `table`, by key; released with this map
    private readonly lookup = new Map<number, _BinNode<V>>();

    public size(): number {
        return this.lookup.size;
    }

    public isEmpty(): boolean {
        return this.lookup.size === 0;
    }

    public containsKey(key: number): boolean {
        return this.lookup.has(key);
    }

    public get(key: number): V | undefined {
        return this.lookup.get(key)?.value;
    }

    /** Java `Map.put`: answers the prior value, or undefined when absent. */
    public put(key: number, value: V): V | undefined {
        /// ARENA: element of `lookup`; valid in this function
        const existingRef = this.lookup.get(key);
        if (existingRef !== undefined) {
            const previous = existingRef.value;
            existingRef.value = value;
            return previous;
        }

        const hash: number = IntegerKeyHashMap.spread(key);
        if (this.table === null || this.table.length === 0) {
            this.resize();
        }
        const tab = this.table!;
        const n: number = tab.length;
        const i: number = (n - 1) & hash;
        /// BORROW: element of `tab`; valid in this function
        const firstRef = tab[i] ?? null;
        /// BORROW: result of `IntegerKeyHashMap.newNode`, result of `putTreeVal`; valid in this function
        let nodeRef: _BinNode<V>;

        if (firstRef === null) {
            nodeRef = IntegerKeyHashMap.newNode(hash, key, value, null);
            tab[i] = nodeRef;
        } else if (firstRef.tree) {
            nodeRef = this.putTreeVal(tab, firstRef, hash, key, value);
        } else {
            /// BORROW: `firstRef`, `eRef`; valid in this function
            let pRef: _BinNode<V> = firstRef;
            let binCount = 0;
            for (;;) {
                /// BORROW: attribute `next`; valid in this function
                const eRef = pRef.next;
                if (eRef === null) {
                    nodeRef = IntegerKeyHashMap.newNode(hash, key, value, null);
                    pRef.next = nodeRef;
                    if (binCount >= IntegerKeyHashMap.TREEIFY_THRESHOLD - 1) {
                        this.treeifyBin(tab, hash);
                    }
                    break;
                }
                pRef = eRef;
                binCount++;
            }
        }

        this.lookup.set(key, nodeRef);
        if (this.lookup.size > this.threshold) {
            this.resize();
        }
        return undefined;
    }

    /** The keys, in the order `keySet()` iterates them on a JVM. */
    public keySet(): number[] {
        const keys: number[] = [];
        this.forEachNode((node) => keys.push(node.key));
        return keys;
    }

    /** The values, in the order `values()` iterates them on a JVM. */
    public values(): V[] {
        const values: V[] = [];
        this.forEachNode((node) => values.push(node.value));
        return values;
    }

    /** The entries, in the order `entrySet()` iterates them on a JVM. */
    public entrySet(): MapEntry<number, V>[] {
        const entries: MapEntry<number, V>[] = [];
        this.forEachNode((node) => entries.push({ key: node.key, value: node.value }));
        return entries;
    }

    public [Symbol.iterator](): IterableIterator<MapEntry<number, V>> {
        return this.entrySet()[Symbol.iterator]();
    }

    //=================================================================

    private forEachNode(visit: (node: _BinNode<V>) => void): void {
        if (this.table === null) {
            return;
        }
        /// BORROW: element of `table`; valid in this function
        for (const binRef of this.table) {
            /// BORROW: `binRef`, attribute `next`; valid in this function
            for (let eRef = binRef ?? null; eRef !== null; eRef = eRef.next) {
                visit(eRef);
            }
        }
    }

    /** `HashMap.hash(Object)` for an `Integer`, whose hash code is itself. */
    private static spread(key: number): number {
        const h: number = key | 0;
        return h ^ (h >>> 16);
    }

    /// BORROW: `nextRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    private static newNode<V>(hash: number, key: number, value: V, nextRef: _BinNode<V> | null): _BinNode<V> {
        return {
            hash,
            key,
            value,
            next: nextRef,
            tree: false,
            parent: null,
            left: null,
            right: null,
            prev: null,
            red: false,
        };
    }

    /**
    `TreeNode` ordering for two `Integer` keys: by spread hash, then by
    `Integer.compareTo`. Distinct keys never tie, so `tieBreakOrder` is never
    reached.
    */
    /// BORROW: `pRef`: valid during the call
    private static compareForTree<V>(h: number, k: number, pRef: _BinNode<V>): number {
        if (pRef.hash > h) {
            return -1;
        }
        if (pRef.hash < h) {
            return 1;
        }
        return k < pRef.key ? -1 : k > pRef.key ? 1 : 0;
    }

    private resize(): void {
        const oldTab = this.table;
        const oldCap: number = oldTab === null ? 0 : oldTab.length;
        const newCap: number = oldCap > 0 ? oldCap << 1 : IntegerKeyHashMap.DEFAULT_INITIAL_CAPACITY;
        this.threshold = newCap * IntegerKeyHashMap.LOAD_FACTOR;
        const newTab: (_BinNode<V> | null)[] = new Array<_BinNode<V> | null>(newCap).fill(null);
        this.table = newTab;
        if (oldTab === null) {
            return;
        }

        for (let j = 0; j < oldCap; j++) {
            /// BORROW: element of `oldTab`; valid in this function
            const eRef = oldTab[j] ?? null;
            if (eRef === null) {
                continue;
            }
            oldTab[j] = null;
            if (eRef.next === null) {
                newTab[eRef.hash & (newCap - 1)] = eRef;
            } else if (eRef.tree) {
                this.split(newTab, eRef, j, oldCap);
            } else {
                /// BORROW: `cursorRef`; valid in this function
                let loHeadRef: _BinNode<V> | null = null;
                /// BORROW: `cursorRef`; valid in this function
                let loTailRef: _BinNode<V> | null = null;
                /// BORROW: `cursorRef`; valid in this function
                let hiHeadRef: _BinNode<V> | null = null;
                /// BORROW: `cursorRef`; valid in this function
                let hiTailRef: _BinNode<V> | null = null;
                /// BORROW: `eRef`, `next`; valid in this function
                let cursorRef: _BinNode<V> | null = eRef;
                while (cursorRef !== null) {
                    /// BORROW: attribute `next`; valid in this function
                    const nextRef: _BinNode<V> | null = cursorRef.next;
                    if ((cursorRef.hash & oldCap) === 0) {
                        if (loTailRef === null) loHeadRef = cursorRef;
                        else loTailRef.next = cursorRef;
                        loTailRef = cursorRef;
                    } else {
                        if (hiTailRef === null) hiHeadRef = cursorRef;
                        else hiTailRef.next = cursorRef;
                        hiTailRef = cursorRef;
                    }
                    cursorRef = nextRef;
                }
                if (loTailRef !== null) {
                    loTailRef.next = null;
                    newTab[j] = loHeadRef;
                }
                if (hiTailRef !== null) {
                    hiTailRef.next = null;
                    newTab[j + oldCap] = hiHeadRef;
                }
            }
        }
    }

    private treeifyBin(tab: (_BinNode<V> | null)[], hash: number): void {
        const n: number = tab.length;
        if (n < IntegerKeyHashMap.MIN_TREEIFY_CAPACITY) {
            this.resize();
            return;
        }
        const index: number = (n - 1) & hash;
        /// BORROW: element of `tab`; valid in this function
        const hdRef = tab[index] ?? null;
        /// BORROW: `eRef`; valid in this function
        let tlRef: _BinNode<V> | null = null;
        /// BORROW: `hdRef`, attribute `next`; valid in this function
        for (let eRef = hdRef; eRef !== null; eRef = eRef.next) {
            eRef.tree = true;
            eRef.prev = tlRef;
            tlRef = eRef;
        }
        if (hdRef !== null) {
            IntegerKeyHashMap.treeify(tab, hdRef);
        }
    }

    /// BORROW: `headRef`: valid during the call
    private static treeify<V>(tab: (_BinNode<V> | null)[], headRef: _BinNode<V>): void {
        /// BORROW: `xRef`, result of `IntegerKeyHashMap.balanceInsertion`; valid in this function
        let rootRef: _BinNode<V> | null = null;
        /// BORROW: attribute `next`; valid in this function
        let nextRef: _BinNode<V> | null;
        /// BORROW: parameter `headRef`, `next`; valid in this function
        for (let xRef: _BinNode<V> | null = headRef; xRef !== null; xRef = nextRef) {
            nextRef = xRef.next;
            xRef.left = null;
            xRef.right = null;
            if (rootRef === null) {
                xRef.parent = null;
                xRef.red = false;
                rootRef = xRef;
                continue;
            }
            /// BORROW: `rootRef`, `childRef`; valid in this function
            for (let pRef: _BinNode<V> = rootRef; ;) {
                const dir: number = IntegerKeyHashMap.compareForTree(xRef.hash, xRef.key, pRef);
                /// BORROW: `pRef`; valid in this function
                const xpRef: _BinNode<V> = pRef;
                /// BORROW: attribute `left`, attribute `right`; valid in this function
                const childRef = dir <= 0 ? pRef.left : pRef.right;
                if (childRef === null) {
                    xRef.parent = xpRef;
                    if (dir <= 0) xpRef.left = xRef;
                    else xpRef.right = xRef;
                    rootRef = IntegerKeyHashMap.balanceInsertion(rootRef, xRef);
                    break;
                }
                pRef = childRef;
            }
        }
        IntegerKeyHashMap.moveRootToFront(tab, rootRef);
    }

    /// BORROW: `headRef`: valid during the call
    /// BORROW (return): parameter `headRef`
    private static untreeify<V>(headRef: _BinNode<V>): _BinNode<V> {
        /// BORROW: parameter `headRef`, attribute `next`; valid in this function
        for (let eRef: _BinNode<V> | null = headRef; eRef !== null; eRef = eRef.next) {
            eRef.tree = false;
            eRef.parent = null;
            eRef.left = null;
            eRef.right = null;
            eRef.prev = null;
            eRef.red = false;
        }
        return headRef;
    }

    /// BORROW: `nodeRef`: valid during the call
    /// BORROW (return): `rRef`
    private static root<V>(nodeRef: _BinNode<V>): _BinNode<V> {
        /// BORROW: parameter `nodeRef`, attribute `parent`; valid in this function
        let rRef: _BinNode<V> = nodeRef;
        while (rRef.parent !== null) {
            rRef = rRef.parent;
        }
        return rRef;
    }

    /// BORROW: `firstRef`: valid during the call
    /// BORROW (return): `xRef`
    private putTreeVal(tab: (_BinNode<V> | null)[], firstRef: _BinNode<V>, h: number, k: number, v: V): _BinNode<V> {
        /// BORROW: result of `IntegerKeyHashMap.root`, parameter `firstRef`; valid in this function
        const rootRef: _BinNode<V> = firstRef.parent !== null ? IntegerKeyHashMap.root(firstRef) : firstRef;
        /// BORROW: `rootRef`, `childRef`; valid in this function
        for (let pRef: _BinNode<V> = rootRef; ;) {
            const dir: number = IntegerKeyHashMap.compareForTree(h, k, pRef);
            /// BORROW: `pRef`; valid in this function
            const xpRef: _BinNode<V> = pRef;
            /// BORROW: attribute `left`, attribute `right`; valid in this function
            const childRef = dir <= 0 ? pRef.left : pRef.right;
            if (childRef === null) {
                /// BORROW: attribute `next`; valid in this function
                const xpnRef: _BinNode<V> | null = xpRef.next;
                /// BORROW: result of `IntegerKeyHashMap.newNode`; valid in this function
                const xRef: _BinNode<V> = IntegerKeyHashMap.newNode(h, k, v, xpnRef);
                xRef.tree = true;
                if (dir <= 0) xpRef.left = xRef;
                else xpRef.right = xRef;
                xpRef.next = xRef;
                xRef.parent = xpRef;
                xRef.prev = xpRef;
                if (xpnRef !== null) {
                    xpnRef.prev = xRef;
                }
                IntegerKeyHashMap.moveRootToFront(tab, IntegerKeyHashMap.balanceInsertion(rootRef, xRef));
                return xRef;
            }
            pRef = childRef;
        }
    }

    /// BORROW: `headRef`: valid during the call
    private split(tab: (_BinNode<V> | null)[], headRef: _BinNode<V>, index: number, bit: number): void {
        /// BORROW: `eRef`; valid in this function
        let loHeadRef: _BinNode<V> | null = null;
        /// BORROW: `eRef`; valid in this function
        let loTailRef: _BinNode<V> | null = null;
        /// BORROW: `eRef`; valid in this function
        let hiHeadRef: _BinNode<V> | null = null;
        /// BORROW: `eRef`; valid in this function
        let hiTailRef: _BinNode<V> | null = null;
        let lc = 0;
        let hc = 0;
        /// BORROW: attribute `next`; valid in this function
        let nextRef: _BinNode<V> | null;
        /// BORROW: parameter `headRef`, `next`; valid in this function
        for (let eRef: _BinNode<V> | null = headRef; eRef !== null; eRef = nextRef) {
            nextRef = eRef.next;
            eRef.next = null;
            if ((eRef.hash & bit) === 0) {
                eRef.prev = loTailRef;
                if (loTailRef === null) loHeadRef = eRef;
                else loTailRef.next = eRef;
                loTailRef = eRef;
                lc++;
            } else {
                eRef.prev = hiTailRef;
                if (hiTailRef === null) hiHeadRef = eRef;
                else hiTailRef.next = eRef;
                hiTailRef = eRef;
                hc++;
            }
        }

        if (loHeadRef !== null) {
            if (lc <= IntegerKeyHashMap.UNTREEIFY_THRESHOLD) {
                tab[index] = IntegerKeyHashMap.untreeify(loHeadRef);
            } else {
                tab[index] = loHeadRef;
                if (hiHeadRef !== null) {
                    IntegerKeyHashMap.treeify(tab, loHeadRef);
                }
            }
        }
        if (hiHeadRef !== null) {
            if (hc <= IntegerKeyHashMap.UNTREEIFY_THRESHOLD) {
                tab[index + bit] = IntegerKeyHashMap.untreeify(hiHeadRef);
            } else {
                tab[index + bit] = hiHeadRef;
                if (loHeadRef !== null) {
                    IntegerKeyHashMap.treeify(tab, hiHeadRef);
                }
            }
        }
    }

    /// BORROW: `rootRef`: valid during the call
    private static moveRootToFront<V>(tab: (_BinNode<V> | null)[], rootRef: _BinNode<V> | null): void {
        if (rootRef === null) {
            return;
        }
        const index: number = (tab.length - 1) & rootRef.hash;
        /// BORROW: element of `tab`; valid in this function
        const firstRef = tab[index] ?? null;
        if (rootRef === firstRef) {
            return;
        }
        tab[index] = rootRef;
        /// BORROW: attribute `next`; valid in this function
        const rnRef: _BinNode<V> | null = rootRef.next;
        /// BORROW: attribute `prev`; valid in this function
        const rpRef: _BinNode<V> | null = rootRef.prev;
        if (rnRef !== null) {
            rnRef.prev = rpRef;
        }
        if (rpRef !== null) {
            rpRef.next = rnRef;
        }
        if (firstRef !== null) {
            firstRef.prev = rootRef;
        }
        rootRef.next = firstRef;
        rootRef.prev = null;
    }

    /// BORROW: `rootRef`, `pRef`: valid during the call
    /// BORROW (return): parameter `rootRef`
    private static rotateLeft<V>(rootRef: _BinNode<V>, pRef: _BinNode<V> | null): _BinNode<V> {
        /// BORROW: attribute `right`; valid in this function
        let rRef: _BinNode<V> | null;
        if (pRef !== null && (rRef = pRef.right) !== null) {
            /// BORROW: attribute `left`; valid in this function
            const rlRef: _BinNode<V> | null = rRef.left;
            pRef.right = rlRef;
            if (rlRef !== null) {
                rlRef.parent = pRef;
            }
            /// BORROW: attribute `parent`; valid in this function
            const ppRef: _BinNode<V> | null = pRef.parent;
            rRef.parent = ppRef;
            if (ppRef === null) {
                rootRef = rRef;
                rRef.red = false;
            } else if (ppRef.left === pRef) {
                ppRef.left = rRef;
            } else {
                ppRef.right = rRef;
            }
            rRef.left = pRef;
            pRef.parent = rRef;
        }
        return rootRef;
    }

    /// BORROW: `rootRef`, `pRef`: valid during the call
    /// BORROW (return): parameter `rootRef`
    private static rotateRight<V>(rootRef: _BinNode<V>, pRef: _BinNode<V> | null): _BinNode<V> {
        /// BORROW: attribute `left`; valid in this function
        let lRef: _BinNode<V> | null;
        if (pRef !== null && (lRef = pRef.left) !== null) {
            /// BORROW: attribute `right`; valid in this function
            const lrRef: _BinNode<V> | null = lRef.right;
            pRef.left = lrRef;
            if (lrRef !== null) {
                lrRef.parent = pRef;
            }
            /// BORROW: attribute `parent`; valid in this function
            const ppRef: _BinNode<V> | null = pRef.parent;
            lRef.parent = ppRef;
            if (ppRef === null) {
                rootRef = lRef;
                lRef.red = false;
            } else if (ppRef.right === pRef) {
                ppRef.right = lRef;
            } else {
                ppRef.left = lRef;
            }
            lRef.right = pRef;
            pRef.parent = lRef;
        }
        return rootRef;
    }

    /// BORROW: `rootRef`, `xRef`: valid during the call
    /// BORROW (return): parameter `xRef`, parameter `rootRef`
    private static balanceInsertion<V>(rootRef: _BinNode<V>, xRef: _BinNode<V>): _BinNode<V> {
        xRef.red = true;
        for (;;) {
            /// BORROW: attribute `parent`; valid in this function
            let xpRef: _BinNode<V> | null = xRef.parent;
            /// BORROW: attribute `parent`; valid in this function
            let xppRef: _BinNode<V> | null;
            if (xpRef === null) {
                xRef.red = false;
                return xRef;
            }
            if (!xpRef.red || (xppRef = xpRef.parent) === null) {
                return rootRef;
            }
            /// BORROW: attribute `left`; valid in this function
            const xpplRef: _BinNode<V> | null = xppRef.left;
            if (xpRef === xpplRef) {
                /// BORROW: attribute `right`; valid in this function
                const xpprRef: _BinNode<V> | null = xppRef.right;
                if (xpprRef !== null && xpprRef.red) {
                    xpprRef.red = false;
                    xpRef.red = false;
                    xppRef.red = true;
                    xRef = xppRef;
                } else {
                    if (xRef === xpRef.right) {
                        xRef = xpRef;
                        rootRef = IntegerKeyHashMap.rotateLeft(rootRef, xRef);
                        xpRef = xRef.parent;
                        xppRef = xpRef === null ? null : xpRef.parent;
                    }
                    if (xpRef !== null) {
                        xpRef.red = false;
                        if (xppRef !== null) {
                            xppRef.red = true;
                            rootRef = IntegerKeyHashMap.rotateRight(rootRef, xppRef);
                        }
                    }
                }
            } else {
                if (xpplRef !== null && xpplRef.red) {
                    xpplRef.red = false;
                    xpRef.red = false;
                    xppRef.red = true;
                    xRef = xppRef;
                } else {
                    if (xRef === xpRef.left) {
                        xRef = xpRef;
                        rootRef = IntegerKeyHashMap.rotateRight(rootRef, xRef);
                        xpRef = xRef.parent;
                        xppRef = xpRef === null ? null : xpRef.parent;
                    }
                    if (xpRef !== null) {
                        xpRef.red = false;
                        if (xppRef !== null) {
                            xppRef.red = true;
                            rootRef = IntegerKeyHashMap.rotateLeft(rootRef, xppRef);
                        }
                    }
                }
            }
        }
    }
}
