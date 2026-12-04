/**
Value for each one of the vertices, or of the faces, of a triangulation.
They are in the order of the time stamps, that are consecutive numbers.
*/
export class _HandleMap<H extends { getTimeStamp(): number }, V> {
    private readonly initialValue: () => V;
    private values: V[] = [];

    /** @param initialValue gives the initial value of a handle: a new object each time if it is mutable */
    public constructor(initialValue: () => V) {
        this.initialValue = initialValue;
    }

    public get(handle: H): V {
        const position = handle.getTimeStamp();
        while (this.values.length <= position) {
            this.values.push(this.initialValue());
        }
        return this.values[position]!;
    }

    public set(handle: H, value: V): void {
        this.get(handle);
        this.values[handle.getTimeStamp()] = value;
    }

    public clear(): void {
        this.values = [];
    }
}
