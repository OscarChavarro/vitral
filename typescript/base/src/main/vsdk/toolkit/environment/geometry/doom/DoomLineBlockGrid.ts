import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { Bounds2Di } from "../../../mathCore/linealAlgebra/Bounds2Di.js";
import { Vector2Di } from "../../../mathCore/linealAlgebra/Vector2Di.js";

/**
Port of `vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid`.

The BLOCKMAP lump: a grid of square blocks of 128 map units over the map,
with the list of the lines that cross each block.

The lump is kept as its 16 bit words, as written, in three parts:

- the header: the origin x and y (the lower left corner of the grid, in map
  units), and the number of columns and of rows;
- the offsets: one per block, row after row from the lower left one, the
  word of the lump where the list of the block starts;
- the lists: the numbers of the lines that cross a block, each one starting
  with 0 and ending with -1.

Lists may be shared by several blocks, so the words are kept instead of a
list per block. The engine reads every word of a list up to the -1 as a line
(P_BlockLinesIterator), the 0 at its head included, so it checks the line 0
in every block.

The words are C++ `short` values: numbers from -32768 to 32767.
*/
export class DoomLineBlockGrid {
    public static readonly HEADER_WORDS = 4;
    public static readonly BLOCK_SIZE = 128;
    public static readonly LIST_START = 0;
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

    /**
    The blocks that have an offset: columns x rows, or fewer when the lump is
    shorter, and none without a header
    */
    public getBlockCount(): number {
        if (!this.hasHeader()) {
            return 0;
        }
        const blocks = Math.max(0, this.getColumns()) * Math.max(0, this.getRows());
        return Math.min(blocks, this.words.size() - DoomLineBlockGrid.HEADER_WORDS);
    }

    /**
    @param block the index of a block, row after row from the lower left one
    */
    public getColumnOf(block: number): number {
        return block % this.getColumns();
    }

    public getRowOf(block: number): number {
        return Math.trunc(block / this.getColumns());
    }

    /**
    The offset, in words from the start of the lump, of the list of a block
    */
    public getListOffsetOf(block: number): number {
        return this.words.get(DoomLineBlockGrid.HEADER_WORDS + block);
    }

    /**
    The square of a block, in map units
    */
    public getBlockBounds(block: number): Bounds2Di {
        const size = DoomLineBlockGrid.BLOCK_SIZE;
        const x = this.getOrigin().x() + this.getColumnOf(block) * size;
        const y = this.getOrigin().y() + this.getRowOf(block) * size;
        return new Bounds2Di(new Vector2Di(x, y), new Vector2Di(x + size, y + size));
    }

    /**
    The box of the whole grid, in map units: from the origin to the upper
    right corner of the last block
    */
    public getBounds(): Bounds2Di {
        const size = DoomLineBlockGrid.BLOCK_SIZE;
        const origin = this.getOrigin();
        return new Bounds2Di(
            origin,
            new Vector2Di(
                origin.x() + Math.max(0, this.getColumns()) * size,
                origin.y() + Math.max(0, this.getRows()) * size,
            ),
        );
    }

    /**
    The first word of each list, in the order of the lump: the lists start
    after the offsets and each one ends with LIST_END, but the last one may
    end with the lump
    */
    public getListStarts(): ArrayList<number> {
        const starts = new ArrayList<number>();
        if (!this.hasHeader()) {
            return starts;
        }
        let starting = true;
        for (let k = DoomLineBlockGrid.HEADER_WORDS + this.getBlockCount(); k < this.words.size(); k++) {
            if (starting) {
                starts.add(k);
            }
            starting = this.words.get(k) === DoomLineBlockGrid.LIST_END;
        }
        return starts;
    }

    /**
    The words of a list as the engine reads them, from an offset up to
    LIST_END, without it, as numbers of lines from 0 to 65535; none for an
    offset out of the lump
    */
    public getListWords(offset: number): ArrayList<number> {
        const lines = new ArrayList<number>();
        if (offset < 0) {
            return lines;
        }
        for (let k = offset; k < this.words.size() && this.words.get(k) !== DoomLineBlockGrid.LIST_END; k++) {
            lines.add(this.words.get(k) & 0xffff);
        }
        return lines;
    }

    /**
    The lines of a block: the words of its list, without the LIST_START at
    its head
    */
    public getLines(block: number): ArrayList<number> {
        const lines = this.getListWords(this.getListOffsetOf(block));
        if (!lines.isEmpty() && lines.get(0) === DoomLineBlockGrid.LIST_START) {
            lines.removeAt(0);
        }
        return lines;
    }

    /**
    The blocks whose offset is a word of a list, from its first word to its
    LIST_END
    @param list the index of the list in getListStarts
    */
    public getBlocksOfList(list: number): ArrayList<number> {
        const blocks = new ArrayList<number>();
        const starts = this.getListStarts();
        if (list < 0 || list >= starts.size()) {
            return blocks;
        }
        const first = starts.get(list);
        const last = list + 1 < starts.size() ? starts.get(list + 1) - 1 : this.words.size() - 1;
        for (let block = 0; block < this.getBlockCount(); block++) {
            const offset = this.getListOffsetOf(block);
            if (offset >= first && offset <= last) {
                blocks.add(block);
            }
        }
        return blocks;
    }

    /**
    The index in getListStarts of the list that holds a word of the lump, or
    -1 for a word before the lists or out of the lump
    */
    public getListIndexOf(offset: number): number {
        const starts = this.getListStarts();
        if (offset >= this.words.size()) {
            return -1;
        }
        let list = -1;
        for (let i = 0; i < starts.size() && starts.get(i) <= offset; i++) {
            list = i;
        }
        return list;
    }

    /**
    The lines of some blocks (getLines), each one once, from the lowest
    */
    public getLinesOf(blocks: ArrayList<number>): ArrayList<number> {
        const lines = new Set<number>();
        for (let i = 0; i < blocks.size(); i++) {
            const ofBlock = this.getLines(blocks.get(i));
            for (let k = 0; k < ofBlock.size(); k++) {
                lines.add(ofBlock.get(k));
            }
        }
        const sorted = new ArrayList<number>();
        for (const line of [...lines].sort((a, b) => a - b)) {
            sorted.add(line);
        }
        return sorted;
    }
}
