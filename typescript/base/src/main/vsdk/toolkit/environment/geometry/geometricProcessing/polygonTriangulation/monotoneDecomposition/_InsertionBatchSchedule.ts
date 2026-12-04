/**
Number of segments of each part of the algorithm of [SEID1991].3.
*/
export class _InsertionBatchSchedule {
    private constructor() {}
    /**
    @returns log* n: the largest h such that the logarithm applied h times to n is
    not less than 1
    */
    public static mathLogStarN(n: number): number {
        let i = 0,
            value = n;
        for (; value >= 1; i++) value = Math.log2(value);
        return i - 1;
    }
    /**
    @returns N(h): n divided by the logarithm applied h times to n, rounded up
    */
    public static mathN(n: number, h: number): number {
        let value = n;
        for (let i = 0; i < h; i++) value = Math.log2(value);
        return Math.ceil(n / value);
    }
}
