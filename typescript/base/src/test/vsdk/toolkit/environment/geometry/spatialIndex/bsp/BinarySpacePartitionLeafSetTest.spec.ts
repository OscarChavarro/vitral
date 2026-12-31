// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSetTest.cpp
import { describe, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IndexOutOfBoundsException } from "java/lang/IndexOutOfBoundsException.js";
import { BinarySpacePartitionLeafSet } from "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.js";
import { expectEq, expectFalse, expectThrow, expectTrue } from "../../../../GTestAssertions.js";

describe("BinarySpacePartitionLeafSetTest", () => {
    it("given_leavesAtTheEndsOfTheWords_when_eachOneIsAdded_then_onlyItIsInTheSet", () => {
        for (const count of [1, 31, 32, 33, 64, 65]) {
            for (let added = 0; added < count; added++) {
                const set = new BinarySpacePartitionLeafSet(count);
                set.add(added);
                for (let i = 0; i < count; i++) {
                    expectEq(i === added, set.contains(i), String(count));
                }
            }
        }
    });

    it("given_aCopy_when_itChanges_then_theFirstOneDoesNot", () => {
        let first = new BinarySpacePartitionLeafSet(40);
        first.add(3);
        const copy = new BinarySpacePartitionLeafSet(first);
        copy.add(35);
        copy.add(3); // Again: it stays there
        expectTrue(copy.contains(3));
        expectTrue(copy.contains(35));
        expectFalse(first.contains(35));
        first = new BinarySpacePartitionLeafSet(copy);
        expectTrue(first.contains(35));
        first.add(7);
        expectFalse(copy.contains(7));
    });

    it("given_twoSets_when_oneIsAddedToTheOther_then_itHasTheLeavesOfBoth", () => {
        const set = new BinarySpacePartitionLeafSet(70);
        const other = new BinarySpacePartitionLeafSet(70);
        set.add(0);
        other.add(31);
        other.add(69);
        set.addAll(other);
        for (let i = 0; i < 70; i++) {
            expectEq(i === 0 || i === 31 || i === 69, set.contains(i));
            expectEq(i === 31 || i === 69, other.contains(i));
        }
    });

    it("given_leavesThatDoNotExist_when_theyAreUsed_then_theyAreNotInTheSet", () => {
        const set = new BinarySpacePartitionLeafSet(40);
        expectEq(40, set.getLeafCount());
        expectFalse(set.contains(-1));
        expectFalse(set.contains(40));
        expectThrow(IndexOutOfBoundsException, () => set.add(40));
        expectThrow(IndexOutOfBoundsException, () => set.add(-1));
        expectThrow(IllegalArgumentException, () => set.addAll(new BinarySpacePartitionLeafSet(41)));
        expectFalse(new BinarySpacePartitionLeafSet().contains(0));
        expectThrow(IndexOutOfBoundsException, () => new BinarySpacePartitionLeafSet().add(0));
    });
});
