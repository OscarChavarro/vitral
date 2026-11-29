import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "../../../../../main/java/lang/IllegalArgumentException";
import { IllegalStateException } from "../../../../../main/java/lang/IllegalStateException";
import { Vector3Dd } from "../../../../../main/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { HeapArrayAllocator } from "../../../../../main/vsdk/toolkit/common/memoryManagement/HeapArrayAllocator";
import { SharedArrayAllocator } from "../../../../../main/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedKindRegistry } from "../../../../../main/vsdk/toolkit/common/memoryManagement/SharedKindRegistry";
import { SharedRegion } from "../../../../../main/vsdk/toolkit/common/memoryManagement/SharedRegion";
import { SharedStringTable } from "../../../../../main/vsdk/toolkit/common/memoryManagement/SharedStringTable";
import {
    SharedTable,
    type SharedColumnSpecification,
} from "../../../../../main/vsdk/toolkit/common/memoryManagement/SharedTable";
import { SharedTableHandles } from "../../../../../main/vsdk/toolkit/common/memoryManagement/SharedTableHandles";

/*
Main step 9 of the shared memory plan of RenderPark: records of `Entity` data
as columns in shared memory (`SharedTable`), with their strings
(`SharedStringTable`), kind tags (`SharedKindRegistry`) and handles
(`SharedTableHandles`). The worker side is in
`fs/src/test/java/concurrent/SharedTableWorkers.spec.ts`.
*/
const VERTEX_COLUMNS: readonly SharedColumnSpecification[] = [
    { name: "position", type: "f64", arity: 3 },
    { name: "weight", type: "f32" },
    { name: "next", type: "i32" },
    { name: "flags", type: "u8" },
];

function newSharedAllocator(): SharedArrayAllocator {
    return new SharedArrayAllocator(new SharedRegion(1 << 16));
}

/** A handle as the plan describes them: getters over the columns of its row */
class VertexHandle {
    public constructor(
        private readonly table: SharedTable,
        private readonly row: number,
    ) {}

    public getPosition(): Vector3Dd {
        const p: Float64Array = this.table.getFloat64Column("position");
        return new Vector3Dd(p[3 * this.row]!, p[3 * this.row + 1]!, p[3 * this.row + 2]!);
    }
}

class Patch {}
class Triangle extends Patch {}

describe("SharedTable", () => {
    it("given a schema when rows are allocated then each column has its arity and type", () => {
        // Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, newSharedAllocator(), 4);

        // Action
        const first: number = table.allocate();
        const second: number = table.allocate();

        // Assert
        expect([first, second]).toEqual([0, 1]);
        expect(table.getRowCount()).toBe(2);
        expect(table.getArity("position")).toBe(3);
        expect(table.getFloat64Column("position")).toBeInstanceOf(Float64Array);
        expect(table.getFloat64Column("position").length).toBe(3 * table.getCapacity());
        expect(table.getFloat32Column("weight")).toBeInstanceOf(Float32Array);
        expect(table.getInt32Column("next")).toBeInstanceOf(Int32Array);
        expect(table.getUint8Column("flags")).toBeInstanceOf(Uint8Array);
        expect(table.getFloat64Column("position").buffer).toBeInstanceOf(SharedArrayBuffer);
        expect(() => table.getInt32Column("weight")).toThrow(IllegalArgumentException);
        expect(() => table.getColumn("missing")).toThrow(IllegalArgumentException);
    });

    it("given freed rows when allocating then the last freed row comes back first, filled with zeros", () => {
        // Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, newSharedAllocator(), 4);
        for (let i = 0; i < 4; i++) {
            const row: number = table.allocate();
            table.getFloat64Column("position")[3 * row] = 10 + row;
            table.getInt32Column("next")[row] = 20 + row;
        }

        // Action
        table.free(1);
        table.free(3);
        const reused: number[] = [table.allocate(), table.allocate(), table.allocate()];

        // Assert
        expect(reused).toEqual([3, 1, 4]);
        expect(table.getFloat64Column("position")[3 * 3]).toBe(0);
        expect(table.getInt32Column("next")[1]).toBe(0);
        expect(table.getFloat64Column("position")[3 * 2]).toBe(12);
    });

    it("given a full table when it grows then the rows keep their values and attached tables stop being current", () => {
        // Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, newSharedAllocator(), 2);
        const first: number = table.allocateRows(2);
        table.getFloat64Column("position").set([1, 2, 3, 4, 5, 6]);
        const attached: SharedTable = SharedTable.attach(table.describe());

        // Action
        const next: number = table.allocateRows(3);

        // Assert
        expect(first).toBe(0);
        expect(next).toBe(2);
        expect(table.getCapacity()).toBeGreaterThanOrEqual(5);
        expect(Array.from(table.getFloat64Column("position").subarray(0, 6))).toEqual([1, 2, 3, 4, 5, 6]);
        expect(attached.isCurrent()).toBe(false);
        expect(SharedTable.attach(table.describe()).isCurrent()).toBe(true);
    });

    it("given an attached table when the owner writes a cell then the attached table reads it and can not allocate", () => {
        // Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, newSharedAllocator(), 4);
        const row: number = table.allocate();
        const attached: SharedTable = SharedTable.attach(structuredClone(table.describe()));

        // Action
        table.getFloat64Column("position")[3 * row + 2] = 7.5;
        attached.getInt32Column("next")[row] = 42;

        // Assert
        expect(attached.getRowCount()).toBe(1);
        expect(attached.getFloat64Column("position")[3 * row + 2]).toBe(7.5);
        expect(table.getInt32Column("next")[row]).toBe(42);
        expect(attached.isOwner()).toBe(false);
        expect(() => attached.allocate()).toThrow(IllegalStateException);
    });

    it("given the heap allocator when the table is used then it works as the fallback, not shared", () => {
        // Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, new HeapArrayAllocator(), 1);

        // Action
        table.allocateRows(3);
        table.getFloat32Column("weight")[2] = 0.5;
        table.clear();

        // Assert
        expect(table.getFloat32Column("weight").buffer).not.toBeInstanceOf(SharedArrayBuffer);
        expect(table.getRowCount()).toBe(0);
        expect(table.allocate()).toBe(0);
        expect(table.getFloat32Column("weight")[2]).toBe(0);
    });

    it("given an invalid schema when the table is created then it is rejected", () => {
        // Arrange
        const allocator: HeapArrayAllocator = new HeapArrayAllocator();

        // Action
        const twice = (): SharedTable =>
            new SharedTable(
                [
                    { name: "a", type: "f64" },
                    { name: "a", type: "i32" },
                ],
                allocator,
            );
        const noArity = (): SharedTable => new SharedTable([{ name: "a", type: "f64", arity: 0 }], allocator);

        // Assert
        expect(twice).toThrow(IllegalArgumentException);
        expect(noArity).toThrow(IllegalArgumentException);
    });

    it("given handles when a row is asked for twice then the same handle reads the columns", () => {
        // Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, newSharedAllocator(), 4);
        const row: number = table.allocate();
        table.getFloat64Column("position").set([1, 2, 3], 3 * row);
        const handles = new SharedTableHandles<VertexHandle>(table, (t, r) => new VertexHandle(t, r));

        // Action
        const first: VertexHandle = handles.get(row);
        const second: VertexHandle = handles.get(row);

        // Assert
        expect(second).toBe(first);
        expect(first.getPosition().y()).toBe(2);
        expect(() => handles.get(1)).toThrow(IllegalArgumentException);
    });
});

describe("SharedStringTable", () => {
    it("given strings when they are added then an attached table reads them, interned ones once", () => {
        // Arrange
        const strings: SharedStringTable = new SharedStringTable(newSharedAllocator(), 1, 4);

        // Action
        const ids: number[] = ["cube", "pared norte", "λ-patch ✓", ""].map((s) => strings.add(s));
        const interned: number[] = [strings.intern("x"), strings.intern("x")];
        const attached: SharedStringTable = SharedStringTable.attach(structuredClone(strings.describe()));

        // Assert
        expect(ids).toEqual([0, 1, 2, 3]);
        expect(interned).toEqual([4, 4]);
        expect(attached.size()).toBe(5);
        expect(attached.get(2)).toBe("λ-patch ✓");
        expect(attached.get(3)).toBe("");
        expect(strings.describe().bytes.buffer).toBeInstanceOf(SharedArrayBuffer);
        expect(() => attached.add("y")).toThrow(IllegalStateException);
        expect(() => attached.get(5)).toThrow(IllegalArgumentException);
    });

    it("given an attached table when the owner grows its arrays then it is no longer current", () => {
        // Arrange
        const strings: SharedStringTable = new SharedStringTable(newSharedAllocator(), 1, 4);
        strings.add("ab");
        const attached: SharedStringTable = SharedStringTable.attach(strings.describe());

        // Action
        strings.add("a longer name");

        // Assert
        expect(attached.isCurrent()).toBe(false);
        expect(SharedStringTable.attach(strings.describe()).get(1)).toBe("a longer name");
    });
});

describe("SharedKindRegistry", () => {
    it("given registered classes when tagging objects then each exact class has its position", () => {
        // Arrange
        const registry: SharedKindRegistry = new SharedKindRegistry([Patch, Triangle]);

        // Action
        const kinds: number[] = [registry.kindOf(new Patch()), registry.kindOf(new Triangle()), registry.kindOf(null)];

        // Assert
        expect(kinds).toEqual([0, 1, SharedKindRegistry.NO_KIND]);
        expect(registry.classOf(1)).toBe(Triangle);
        expect(registry.classOf(SharedKindRegistry.NO_KIND)).toBeNull();
        expect(() => registry.kindOf(new Vector3Dd(0, 0, 0))).toThrow(IllegalArgumentException);
        expect(() => new SharedKindRegistry([Patch, Patch])).toThrow(IllegalArgumentException);
    });
});
