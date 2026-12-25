export class KDTreeNode<T> {
    /// ARENA: node of the same `KDTree`; released with the tree
    private losonRef: KDTreeNode<T> | null = null;
    /// ARENA: node of the same `KDTree`; released with the tree
    private hisonRef: KDTreeNode<T> | null = null;
    private rawFlags: number;
    /// BORROW: `dataRef`: copy made by the tree and held by its nodes, or element of the caller when the tree does not
    /// copy its data; must outlive the tree
    public constructor(
        private readonly dataRef: T,
        flags: number,
    ) {
        this.rawFlags = flags & 0xfff0;
    }
    public discriminator(): number {
        return this.rawFlags & 0xf;
    }
    public setDiscriminator(axis: number): void {
        this.rawFlags = (this.rawFlags & 0xfff0) | axis;
    }

    /// ARENA (return): node of the same `KDTree`, or null; released with the tree
    public getLoson(): KDTreeNode<T> | null {
        return this.losonRef;
    }

    /// ARENA: `valueRef`: node of the same `KDTree`, or null; released with the tree
    public setLoson(valueRef: KDTreeNode<T> | null): void {
        this.losonRef = valueRef;
    }

    /// ARENA (return): node of the same `KDTree`, or null; released with the tree
    public getHison(): KDTreeNode<T> | null {
        return this.hisonRef;
    }

    /// ARENA: `valueRef`: node of the same `KDTree`, or null; released with the tree
    public setHison(valueRef: KDTreeNode<T> | null): void {
        this.hisonRef = valueRef;
    }

    public getRawFlags(): number {
        return this.rawFlags;
    }

    /// BORROW (return): attribute `dataRef`: copy held by the tree, or element of the caller
    public getData(): T {
        return this.dataRef;
    }

    public setRawFlags(value: number): void {
        this.rawFlags = value;
    }

    public getFlags(): number {
        return this.rawFlags & 0xfff0;
    }
}
