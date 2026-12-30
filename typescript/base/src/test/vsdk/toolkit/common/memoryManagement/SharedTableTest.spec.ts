import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "java/lang/IllegalStateException.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { HeapArrayAllocator } from "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.js";
import { SharedArrayAllocator } from "vsdk/toolkit/common/memoryManagement/SharedArrayAllocator.js";
import { SharedRegion } from "vsdk/toolkit/common/memoryManagement/SharedRegion.js";
import { SharedTable, type SharedColumnSpecification } from "vsdk/toolkit/common/memoryManagement/SharedTable.js";
import { SharedTableHandles } from "vsdk/toolkit/common/memoryManagement/SharedTableHandles.js";

/*
Main step 9 of the shared memory plan of RenderPark: records of `Entity` data
as columns in shared memory (`SharedTable`), with their strings
(`SharedStringTable`), kind tags (`SharedKindRegistry`) and handles
(`SharedTableHandles`). The worker side is in
`fs/src/test/vsdk/toolkit/common/memoryManagement/SharedTableWorkersTest.spec.ts`.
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

describe("SharedTableTest", () => {
    it("given a schema when rows are allocated then each column has its arity and type", () => {
        // 1. Arrange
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

        // Action / Assert
        expect(() => table.getInt32Column("weight")).toThrow(IllegalArgumentException);

        expect(() => table.getColumn("missing")).toThrow(IllegalArgumentException);
    });

    it("given freed rows when allocating then the last freed row comes back first, filled with zeros", () => {
        // 1. Arrange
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
        // 1. Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, newSharedAllocator(), 2);
        const first: number = table.allocateRows(2);
        table.getFloat64Column("position").set([1, 2, 3, 4, 5, 6]);

        // Action
        const attached: SharedTable = SharedTable.attach(table.describe());

        const next: number = table.allocateRows(3);

        // Assert
        expect(first).toBe(0);
        expect(next).toBe(2);
        expect(table.getCapacity()).toBeGreaterThanOrEqual(5);
        expect(Array.from(table.getFloat64Column("position").subarray(0, 6))).toEqual([1, 2, 3, 4, 5, 6]);

        // Action
        const isAttachedCurrent = attached.isCurrent();
        const isSecondCurrent = SharedTable.attach(table.describe()).isCurrent();

        // Assert
        expect(isAttachedCurrent).toBe(false);
        expect(isSecondCurrent).toBe(true);
    });

    it("given an attached table when the owner writes a cell then the attached table reads it and can not allocate", () => {
        // 1. Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, newSharedAllocator(), 4);

        // Action
        const row: number = table.allocate();
        const attached: SharedTable = SharedTable.attach(structuredClone(table.describe()));

        // Assert
        table.getFloat64Column("position")[3 * row + 2] = 7.5;
        attached.getInt32Column("next")[row] = 42;
        expect(attached.getRowCount()).toBe(1);
        expect(attached.getFloat64Column("position")[3 * row + 2]).toBe(7.5);
        expect(table.getInt32Column("next")[row]).toBe(42);
        expect(attached.isOwner()).toBe(false);

        // Action / Assert
        expect(() => attached.allocate()).toThrow(IllegalStateException);
    });

    it("given the heap allocator when the table is used then it works as the fallback, not shared", () => {
        // 1. Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, new HeapArrayAllocator(), 1);

        table.allocateRows(3);
        table.getFloat32Column("weight")[2] = 0.5;

        // Action
        table.clear();

        // Assert
        expect(table.getFloat32Column("weight").buffer).not.toBeInstanceOf(SharedArrayBuffer);
        expect(table.getRowCount()).toBe(0);

        // Action
        const row = table.allocate();

        // Assert
        expect(row).toBe(0);
        expect(table.getFloat32Column("weight")[2]).toBe(0);
    });

    it("given an invalid schema when the table is created then it is rejected", () => {
        // 1. Arrange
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
        // 1. Arrange
        const table: SharedTable = new SharedTable(VERTEX_COLUMNS, newSharedAllocator(), 4);

        // Action
        const row: number = table.allocate();
        table.getFloat64Column("position").set([1, 2, 3], 3 * row);
        const handles = new SharedTableHandles<VertexHandle>(table, (t, r) => new VertexHandle(t, r));

        // Assert
        const first: VertexHandle = handles.get(row);
        const second: VertexHandle = handles.get(row);
        expect(second).toBe(first);
        expect(first.getPosition().y()).toBe(2);

        // Action / Assert
        expect(() => handles.get(1)).toThrow(IllegalArgumentException);
    });
});
