import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Vector2Di } from "../../../common/linealAlgebra/Vector2Di.js";

/**
The BLOCKMAP lump: a grid of square blocks of 128 map units over the map,
with the list of the lines that cross each block.
The lump is kept as its 16 bit words, as written: a header (origin x and y,
columns, rows), the offset of the list of each block, and the lists. Each
list starts with 0 and ends with -1. Lists may be shared by several blocks,
so the words are kept instead of a list per block.

The words are C++ `short` values: numbers from -32768 to 32767.
*/
export class DoomLineBlockGrid {
    public static readonly HEADER_WORDS = 4;
    public static readonly BLOCK_SIZE = 128;
    public static readonly LIST_END = -1;

    private readonly words: ArrayList<number>;

    public constructor(inWords: ArrayList<number> = new ArrayList<number>()) {
        this.words = new ArrayList<number>(inWords);
    }

    public getWords(): ArrayList<number> {
        return this.words;
    }

    /**
    False for an empty or truncated lump, which has no header
    */
    public hasHeader(): boolean {
        return this.words.size() >= DoomLineBlockGrid.HEADER_WORDS;
    }

    public getOrigin(): Vector2Di {
        return new Vector2Di(this.words.get(0), this.words.get(1));
    }

    public getColumns(): number {
        return this.words.get(2);
    }

    public getRows(): number {
        return this.words.get(3);
    }

    /**
    The offset, in words from the start of the lump, of the list of a block
    */
    public getListOffset(column: number, row: number): number {
        return this.words.get(DoomLineBlockGrid.HEADER_WORDS + row * this.getColumns() + column);
    }
}
