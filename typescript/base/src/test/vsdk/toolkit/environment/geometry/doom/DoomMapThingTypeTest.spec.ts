// Port of java/base/src/test/vsdk/toolkit/environment/geometry/doom/DoomMapThingTypeTest.java
import { describe, expect, it } from "vitest";
import { Vector2Di } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.js";
import { DoomMapThing } from "vsdk/toolkit/environment/geometry/doom/DoomMapThing.js";
import { DoomMapThingCategory } from "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.js";
import { DoomMapThingType } from "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.js";

describe("DoomMapThingTypeTest", () => {
    it("given_numbersOfTheThingsLump_when_typed_then_theTypeAndItsCategory", () => {
        // Arrange
        const numbers = [1, 11, 14, 3001, 2035, 2012, 13, 34, 89];

        // Action
        const types = numbers.map((number) => DoomMapThingType.of(number));

        // Assert
        expect(types).toEqual([
            DoomMapThingType.PLAYER_1_START,
            DoomMapThingType.DEATHMATCH_START,
            DoomMapThingType.TELEPORT_DESTINATION,
            DoomMapThingType.IMP,
            DoomMapThingType.BARREL,
            DoomMapThingType.MEDIKIT,
            DoomMapThingType.RED_KEYCARD,
            DoomMapThingType.CANDLE,
            DoomMapThingType.MONSTER_SPAWNER,
        ]);
        expect(types[0]!.getCategory()).toBe(DoomMapThingCategory.PLAYER_START);
        expect(types[3]!.getCategory()).toBe(DoomMapThingCategory.MONSTER);
        expect(types[4]!.getCategory()).toBe(DoomMapThingCategory.OBSTACLE);
        expect(types[5]!.getCategory()).toBe(DoomMapThingCategory.HEALTH);
        expect(types[6]!.getCategory()).toBe(DoomMapThingCategory.KEY);
        expect(types[7]!.getCategory()).toBe(DoomMapThingCategory.DECORATION);
        expect(types[8]!.getCategory()).toBe(DoomMapThingCategory.GAME_CONTROL);
        expect(DoomMapThingType.IMP.getDoomEdNum()).toBe(3001);
    });

    it("given_numbersOfNoThingOfDoom_when_typed_then_unknown", () => {
        // Arrange
        const heretic = new DoomMapThing(new Vector2Di(0, 0), 0, 7001, 7);

        // Action
        const type = heretic.getThingType();

        // Assert
        expect(type).toBe(DoomMapThingType.UNKNOWN);
        expect(DoomMapThingType.of(-1)).toBe(DoomMapThingType.UNKNOWN);
        expect(DoomMapThingType.of(0)).toBe(DoomMapThingType.UNKNOWN);
        expect(heretic.getType()).toBe(7001);
    });

    it("given_allTheTypes_when_numbered_then_noNumberIsRepeated", () => {
        // Arrange
        const types = DoomMapThingType.values();

        // Action
        const numbers = new Set(types.map((type) => type.getDoomEdNum()));

        // Assert
        expect(types).toHaveLength(124);
        expect(numbers.size).toBe(124);
        expect(types.map((type, index) => type.ordinal() === index).every((same) => same)).toBe(true);
    });
});
