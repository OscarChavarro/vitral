/** An entry of a `TreeMap` (internal to `TreeMap`). */
export class _TreeMapEntry<K, V> {
    private key: K;
    private value: V;

    public constructor(key: K, value: V) {
        this.key = key;
        this.value = value;
    }

    public getKey(): K {
        return this.key;
    }

    public getValue(): V {
        return this.value;
    }

    public setValue(value: V): void {
        this.value = value;
    }
}
