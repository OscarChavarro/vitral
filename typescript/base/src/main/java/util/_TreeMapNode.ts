/**
The part of an entry of a `TreeMap` that does not depend on the types of the
key and the value (internal to `TreeMap`): its place in the tree. It is only
made as a `_TreeMapEntry`.
*/
export class _TreeMapNode {
    /// ARENA: entries of the same `TreeMap`, or null
    private parentRef: _TreeMapNode | null = null;
    /// ARENA: as `parentRef`
    private leftRef: _TreeMapNode | null = null;
    /// ARENA: as `parentRef`
    private rightRef: _TreeMapNode | null = null;
    private red = false;

    /// ARENA (return): entry of the same map, or null
    public getParent(): _TreeMapNode | null {
        return this.parentRef;
    }

    /// ARENA: `valueRef`: entry of the same map, or null
    public setParent(valueRef: _TreeMapNode | null): void {
        this.parentRef = valueRef;
    }

    /// ARENA (return): entry of the same map, or null
    public getChild(isLeft: boolean): _TreeMapNode | null {
        return isLeft ? this.leftRef : this.rightRef;
    }

    /// ARENA: `valueRef`: entry of the same map, or null
    public setChild(isLeft: boolean, valueRef: _TreeMapNode | null): void {
        if (isLeft) {
            this.leftRef = valueRef;
        } else {
            this.rightRef = valueRef;
        }
    }

    public isRed(): boolean {
        return this.red;
    }

    public setRed(value: boolean): void {
        this.red = value;
    }
}
