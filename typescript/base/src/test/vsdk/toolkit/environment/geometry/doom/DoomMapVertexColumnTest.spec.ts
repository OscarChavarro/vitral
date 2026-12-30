// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumnTest.java
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomMapVertexColumn } from "vsdk/toolkit/environment/geometry/doom/DoomMapVertexColumn.js";
import { twoRooms } from "./DoomMapTestRooms.js";

describe("DoomMapVertexColumnTest", () => {
    it("given_vertexBetweenTwoSectors_when_columnsMade_then_heightsOfBothInOrder", () => {
        // Arrange
        const map = twoRooms();

        // Action
        const columns = DoomMapVertexColumn.columnsOf(map);

        // Assert
        const column = columns.get(4);
        expect(columns.size()).toBe(6);
        expect(column.getIndex()).toBe(4);
        expect(column.getPosition().equals(new Vector2Di(64, 128))).toBe(true);
        expect(column.getHeightCount()).toBe(4);
        expect(column.getLowest()).toBe(-16);
        expect(column.getHeight(1)).toBe(0);
        expect(column.getHeight(2)).toBe(96);
        expect(column.getHighest()).toBe(128);
    });

    it("given_vertexWithoutSegments_when_columnsMade_then_heightsOfItsSector", () => {
        // Arrange
        const map = twoRooms();

        // Action
        const column = DoomMapVertexColumn.columnsOf(map).get(3);

        // Assert
        expect(column.getHeightCount()).toBe(2);
        expect(column.getLowest()).toBe(-16);
        expect(column.getHighest()).toBe(96);
    });

    it("given_repeatedHeights_when_made_then_eachHeightOnce", () => {
        // Arrange
        const heights = new ArrayList<number>();
        heights.add(72);
        heights.add(-8);
        heights.add(72);

        // Action
        const column = new DoomMapVertexColumn(0, new Vector2Di(1, 2), heights);

        // Assert
        expect(column.getHeightCount()).toBe(2);
        expect(column.getLowest()).toBe(-8);
        expect(column.getHighest()).toBe(72);
    });
});
