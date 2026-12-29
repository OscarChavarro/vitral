/**
`java.util.zip.Checksum`: a number that is computed from bytes, to find out
whether they were damaged.
*/
export interface Checksum {
    /// Only the lowest 8 bits of a number are used
    /// BORROW: `value`: valid during the call
    update(value: number | Uint8Array, offset?: number, length?: number): void;
    getValue(): number;
    reset(): void;
}
