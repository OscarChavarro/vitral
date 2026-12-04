/**
Step 1 of [SEID1991].3: random order of the segments.
*/
export class _RandomSegmentOrder {
    private static readonly INITIAL_SEED = 19910308;
    private static nextPermutationIndex = 1;
    private static permutation: number[] = [];
    private static seed = _RandomSegmentOrder.INITIAL_SEED;
    private constructor() {}
    /**
    Every order is equally likely, as far as the generator allows ([SEID1991].4).
    The sequence starts again for each polygon, so that the triangles of a
    polygon do not depend on the ones triangulated before.
    */
    public static generateRandomOrdering(n: number): number {
        this.seed = this.INITIAL_SEED;
        this.nextPermutationIndex = 1;
        this.permutation = Array.from({ length: n + 1 }, (_, index) => index);
        for (let i = 1; i < n; i++) {
            const other = i + Math.floor(this.randomUnit() * (n + 1 - i));
            const segment = this.permutation[other]!;
            this.permutation[other] = this.permutation[i]!;
            this.permutation[i] = segment;
        }
        return 0;
    }
    public static chooseSegment(): number {
        return this.permutation[this.nextPermutationIndex++]!;
    }
    private static randomUnit(): number {
        this.seed = (16807 * this.seed) % 2147483647;
        return this.seed / 2147483647;
    }
}
