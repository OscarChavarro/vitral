export class _HashMapEntry<K, V> {
    private key: K;
    private value: V;
    /// ARENA: next entry of the same bucket of the `HashMap`; held until `HashMap.clear` or `HashMap.remove`
    private nextRef: _HashMapEntry<K, V> | null;

    /// ARENA: `inNextRef`: entry of the same bucket of the `HashMap`, or null; held until `HashMap.clear` or
    /// `HashMap.remove`
    public constructor(inKey: K, inValue: V, inNextRef: _HashMapEntry<K, V> | null) {
        this.key = inKey;
        this.value = inValue;
        this.nextRef = inNextRef;
    }

    public getKey(): K {
        return this.key;
    }

    public getValue(): V {
        return this.value;
    }

    /// ARENA (return): entry of the same bucket of the `HashMap`, or null; held until `HashMap.clear` or
    /// `HashMap.remove`
    public getNext(): _HashMapEntry<K, V> | null {
        return this.nextRef;
    }
}
