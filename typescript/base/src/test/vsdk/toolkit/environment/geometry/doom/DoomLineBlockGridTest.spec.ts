// Translation of cpp/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomLineBlockGridTest.cpp
import { describe, expect, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomLineBlockGrid } from "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.js";

describe("DoomLineBlockGridTest", () => {
    it("HeaderAndLists", () => {
        // Arrange: 2 x 1 blocks at (-64, 32); both blocks share the list at word 6
        const words = new ArrayList<number>();
        const lump = [-64, 32, 2, 1, 6, 6, 0, 12, 13, -1];
        for (let i = 0; i < 10; i++) {
            words.add(lump[i]!);
        }
        const blockMap = new DoomLineBlockGrid(words);

        // Assert
        expectTrue(blockMap.hasHeader());
        expectTrue(blockMap.getOrigin().equals(new Vector2Di(-64, 32)));
        expectEq(blockMap.getColumns(), 2);
        expectEq(blockMap.getRows(), 1);
        expectEq(blockMap.getListOffset(0, 0), 6);
        expectEq(blockMap.getListOffset(1, 0), 6);
        expectEq(blockMap.getWords().get(7), 12);
        expectEq(blockMap.getWords().get(9), DoomLineBlockGrid.LIST_END);
    });

    it("EmptyLumpHasNoHeader", () => {
        // Assert
        expectFalse(new DoomLineBlockGrid().hasHeader());
        expectEq(new DoomLineBlockGrid().getBlockCount(), 0);
        expectEq(new DoomLineBlockGrid().getListStarts().size(), 0);
    });

    it("given_twoBlocks_when_blocksAsked_then_theirPlacesAndBoxesAreTheGrid", () => {
        // Arrange
        const grid = twoBlocks();

        // Assert
        expectEq(grid.getBlockCount(), 2);
        expectEq(grid.getColumnOf(1), 1);
        expectEq(grid.getRowOf(1), 0);
        expectEq(grid.getListOffsetOf(1), 10);
        expectTrue(grid.getBlockBounds(1).getMinimum().equals(new Vector2Di(128, 0)));
        expectTrue(grid.getBlockBounds(1).getMaximum().equals(new Vector2Di(256, 128)));
        expectTrue(grid.getBounds().getMinimum().equals(new Vector2Di(0, 0)));
        expectTrue(grid.getBounds().getMaximum().equals(new Vector2Di(256, 128)));
    });

    it("given_twoBlocks_when_listsAsked_then_eachOneEndsAtItsEnd", () => {
        // Arrange
        const grid = twoBlocks();

        // Assert
        expect(grid.getListStarts().toArray()).toEqual([6, 10]);
        expect(grid.getListWords(6).toArray()).toEqual([0, 0, 1]);
        expect(grid.getLines(0).toArray()).toEqual([0, 1]);
        expect(grid.getLines(1).toArray()).toEqual([1]);
        expect(grid.getBlocksOfList(0).toArray()).toEqual([0]);
        expect(grid.getBlocksOfList(1).toArray()).toEqual([1]);
        expect(grid.getBlocksOfList(2).toArray()).toEqual([]);
        expect(grid.getLinesOf(integers(0, 1)).toArray()).toEqual([0, 1]);
    });

    it("given_twoBlocks_when_listOfAWordAsked_then_itIsTheListThatHoldsIt", () => {
        // Arrange
        const grid = twoBlocks();

        // Assert
        expectEq(grid.getListIndexOf(6), 0);
        expectEq(grid.getListIndexOf(9), 0);
        expectEq(grid.getListIndexOf(11), 1);
        expectEq(grid.getListIndexOf(5), -1);
        expectEq(grid.getListIndexOf(13), -1);
    });

    it("given_sharedList_when_blocksOfItAsked_then_bothPointToIt", () => {
        // Arrange
        const grid = gridOf([-64, 32, 2, 1, 6, 6, 0, 12, 13, -1]);

        // Assert
        expect(grid.getBlocksOfList(0).toArray()).toEqual([0, 1]);
        expect(grid.getLines(1).toArray()).toEqual([12, 13]);
    });

    it("given_truncatedLumps_when_read_then_onlyWhatTheyHoldIsUsed", () => {
        // Arrange: 2 x 2 blocks with one offset; one list without its end
        const oneOffset = gridOf([0, 0, 2, 2, 5]);
        const noEnd = gridOf([0, 0, 1, 1, 5, 0, 3]);

        // Assert
        expectEq(oneOffset.getBlockCount(), 1);
        expectEq(oneOffset.getListStarts().size(), 0);
        expect(noEnd.getListStarts().toArray()).toEqual([5]);
        expect(noEnd.getLines(0).toArray()).toEqual([3]);
    });
});

function gridOf(lump: number[]): DoomLineBlockGrid {
    const words = new ArrayList<number>();
    for (const word of lump) {
        words.add(word);
    }
    return new DoomLineBlockGrid(words);
}

// 2 x 1 blocks at (0, 0): the list of the block 0 at word 6 (its head, the lines 0 and 1) and the one of the block 1
// at word 10 (its head and the line 1)
function twoBlocks(): DoomLineBlockGrid {
    return gridOf([0, 0, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1, -1]);
}

function integers(...values: number[]): ArrayList<number> {
    const list = new ArrayList<number>();
    for (const value of values) {
        list.add(value);
    }
    return list;
}
