export class _HashMapEntry<K, V> {
    private key: K;
    private value: V;
    private next: _HashMapEntry<K, V> | null;

    public constructor(inKey: K, inValue: V, inNext: _HashMapEntry<K, V> | null) {
        this.key = inKey;
        this.value = inValue;
        this.next = inNext;
    }

    public getKey(): K {
        return this.key;
    }

    public getValue(): V {
        return this.value;
    }

    public getNext(): _HashMapEntry<K, V> | null {
        return this.next;
    }
}
