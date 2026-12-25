export class BalancedKDTreeNode<T> {
    /// BORROW: `dataRef`: copy made by the tree and held by its nodes, or element of the caller when the tree does not
    /// copy its data; must outlive the tree
    public constructor(
        private readonly dataRef: T,
        private nodeFlags: number,
    ) {}
    public discriminator(): number {
        return this.nodeFlags & 0xf;
    }
    public flags(): number {
        return this.nodeFlags & 0xfff0;
    }
    public setDiscriminator(axis: number): void {
        this.nodeFlags = (this.nodeFlags & 0xfff0) | axis;
    }

    /// BORROW (return): attribute `dataRef`: copy held by the tree, or element of the caller
    public getData(): T {
        return this.dataRef;
    }
}
