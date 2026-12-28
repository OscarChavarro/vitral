/** The sizes that a picture for a graphics card can have, and the ones of its smaller versions. */
export class MipmapSizes {
    public static isPowerOfTwo(n: number): boolean {
        return n > 0 && (n & (n - 1)) === 0;
    }

    /**
    @param level 0 for the whole picture
    @return a side of one of the smaller versions, at least 1
    */
    public static computeSide(side: number, level: number): number {
        return Math.max(1, side >> level);
    }

    /** @return how many versions there are, from the whole picture to the one of only a pixel */
    public static computeLevelCount(width: number, height: number): number {
        let count = 1;
        for (let side = Math.max(width, height); side > 1; side = Math.floor(side / 2)) count++;
        return count;
    }
}
