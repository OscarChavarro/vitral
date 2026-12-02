export class _HashMapEntry<K, V> {
    public key: K;
    public value: V;
    public next: _HashMapEntry<K, V> | null;

    public constructor(inKey: K, inValue: V, inNext: _HashMapEntry<K, V> | null) {
        this.key = inKey;
        this.value = inValue;
        this.next = inNext;
    }
}
