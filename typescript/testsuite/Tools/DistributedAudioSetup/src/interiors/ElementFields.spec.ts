import { describe, expect, it } from "vitest";
import { ElementFields } from "./ElementFields";
import { INTERIOR } from "./testBuilding";

describe("ElementFields", () => {
    const room = INTERIOR.elements[0];
    const commandFor = (id: string, value: string | number): unknown =>
        ElementFields.commandFor(room, INTERIOR, id, value);

    it("changes the size of a room by moving one wall", () => {
        expect(commandFor("sizeX", 4.5)).toEqual({
            command: "wall_move",
            element: "room-1",
            surface: "wall-2",
            distance: 0.5,
            snap: false,
        });
        expect(commandFor("sizeY", 4.0)).toMatchObject({ surface: "wall-3", distance: -1.0 });
    });

    it("gives a material, or the usual one", () => {
        expect(commandFor("material:walls", "wood")).toMatchObject({
            command: "surface_set_material",
            surface: "walls",
            material: "wood",
        });
        const painted = { ...room, materials: { floor: "wood" } } as typeof room;
        expect(ElementFields.commandFor(painted, INTERIOR, "material:floor", "")).toMatchObject({
            command: "surface_clear",
            surface: "floor",
        });
    });

    it("does nothing when the value is the same", () => {
        expect(commandFor("height", 2.7)).toBeNull();
        expect(commandFor("unknown", 1)).toBeNull();
    });
});
