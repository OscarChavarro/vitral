import { ArrayList } from "../../../../../java/util/ArrayList.js";

/**
The REJECT lump: one bit for each ordered pair of sectors, set when no line
of sight joins them. The bit of the pair (from, to) is the bit number
from * sectorCount + to, counted from the lowest bit of the first byte.
The bytes are kept as read. Some maps have a shorter lump than their sectors
need: `covers` tells whether a pair has its bit in the lump, and the engine
decides what the missing bits are.
*/
export class DoomSectorSightTable {
    private readonly sectorCount: number;
    private readonly bytes: ArrayList<number>;

    public constructor(inSectorCount = 0, inBytes: ArrayList<number> = new ArrayList<number>()) {
        this.sectorCount = inSectorCount;
        this.bytes = new ArrayList<number>(inBytes);
    }

    public getSectorCount(): number {
        return this.sectorCount;
    }

    public getBytes(): ArrayList<number> {
        return this.bytes;
    }

    /**
    The number of bytes that all the pairs of sectors need
    */
    public getNeededBytes(): number {
        return Math.trunc((this.sectorCount * this.sectorCount + 7) / 8);
    }

    public covers(from: number, to: number): boolean {
        return Math.trunc((from * this.sectorCount + to) / 8) < this.bytes.size();
    }

    public isSightBlocked(from: number, to: number): boolean {
        const pair = from * this.sectorCount + to;
        return (this.bytes.get(Math.trunc(pair / 8)) & (1 << (pair % 8))) !== 0;
    }
}
