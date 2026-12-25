export interface CharSequence {
    length(): number;
    charAt(index: number): string;
    /// OWN (return): new object; the caller owns it
    subSequence(start: number, end: number): CharSequence;
    toString(): string;
}
