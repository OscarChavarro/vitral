export class KDTreeNode<T> {
    private loson: KDTreeNode<T> | null = null;
    private hison: KDTreeNode<T> | null = null;
    private rawFlags: number;
    public constructor(
        private readonly data: T,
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

    public getLoson(): KDTreeNode<T> | null {
        return this.loson;
    }

    public setLoson(value: KDTreeNode<T> | null): void {
        this.loson = value;
    }

    public getHison(): KDTreeNode<T> | null {
        return this.hison;
    }

    public setHison(value: KDTreeNode<T> | null): void {
        this.hison = value;
    }

    public getRawFlags(): number {
        return this.rawFlags;
    }

    public getData(): T {
        return this.data;
    }

    public setRawFlags(value: number): void {
        this.rawFlags = value;
    }

    public getFlags(): number {
        return this.rawFlags & 0xfff0;
    }
}
