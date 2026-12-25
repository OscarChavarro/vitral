export class LookUpEntity<T> {
    private key: string | null;
    private value: number;
    private data: T | null;

    public constructor() {
        this.key = null;
        this.value = 0;
        this.data = null;
    }

    public getKey(): string | null {
        return this.key;
    }

    public setKey(value: string | null): void {
        this.key = value;
    }

    public getValue(): number {
        return this.value;
    }

    public setValue(value: number): void {
        this.value = value;
    }

    public getData(): T | null {
        return this.data;
    }

    public setData(value: T | null): void {
        this.data = value;
    }
}
