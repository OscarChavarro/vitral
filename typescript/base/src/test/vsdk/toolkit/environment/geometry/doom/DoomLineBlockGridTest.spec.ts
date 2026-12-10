// Translation of cpp/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomLineBlockGridTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector2Di } from "vsdk/toolkit/common/linealAlgebra/Vector2Di.js";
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
    });
});
