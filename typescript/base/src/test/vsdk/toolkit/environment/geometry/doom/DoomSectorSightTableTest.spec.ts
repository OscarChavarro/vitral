// Translation of cpp/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomSectorSightTableTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { ArrayList } from "java/util/ArrayList.js";
import { DoomSectorSightTable } from "vsdk/toolkit/environment/geometry/doom/DoomSectorSightTable.js";

describe("DoomSectorSightTableTest", () => {
    it("BitOfEachPair", () => {
        // Arrange: 3 sectors, 9 bits; pairs (0, 1) and (2, 2) rejected
        const bytes = new ArrayList<number>();
        bytes.add(0x02);
        bytes.add(0x01);
        const reject = new DoomSectorSightTable(3, bytes);

        // Assert
        expectEq(reject.getNeededBytes(), 2);
        expectTrue(reject.isSightBlocked(0, 1));
        expectFalse(reject.isSightBlocked(1, 0));
        expectTrue(reject.isSightBlocked(2, 2));
        expectFalse(reject.isSightBlocked(2, 1));
    });

    it("ShortLumpDoesNotCoverEveryPair", () => {
        // Arrange: 3 sectors need 2 bytes; the lump has 1
        const bytes = new ArrayList<number>();
        bytes.add(0xff);
        const reject = new DoomSectorSightTable(3, bytes);

        // Assert
        expectTrue(reject.covers(2, 1));
        expectFalse(reject.covers(2, 2));
    });
});
