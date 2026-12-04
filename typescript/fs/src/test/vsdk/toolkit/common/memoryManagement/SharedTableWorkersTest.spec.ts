import { existsSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { Worker } from "node:worker_threads";
import { describe, expect, it } from "vitest";
import { SharedArrayAllocator } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedArrayAllocator";
import { SharedRegion } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedRegion";
import { SharedStringTable } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedStringTable";
import { SharedTable } from "@vitral/base/vsdk/toolkit/common/memoryManagement/SharedTable";

/*
Main step 9 of the shared memory plan of RenderPark: workers attach a
`SharedTable` and a `SharedStringTable` of the owner. Each worker writes the
cells of its own rows (one writer per cell) and reads the strings; the owner
then sees every write, with no copy back. The workers can not use the aliases
of this test runner, so they load the compiled `@vitral/base` (`npm run build`
first, as `npm run verify` does).
*/
const baseDist: URL = new URL("../../../../../../../base/dist/", import.meta.url);

const WORKERS = 4;

const ROWS = 1000;

const workerSource = `
const { workerData, parentPort } = require("node:worker_threads");
(async () => {
    const { SharedTable } = await import(workerData.dist + "vsdk/toolkit/common/memoryManagement/SharedTable.js");
    const { SharedStringTable } = await import(
        workerData.dist + "vsdk/toolkit/common/memoryManagement/SharedStringTable.js");
    const { tableDescriptor, stringsDescriptor, worker, workers } = workerData;
    const table = SharedTable.attach(tableDescriptor);
    const strings = SharedStringTable.attach(stringsDescriptor);
    const value = table.getFloat64Column("value");
    const name = table.getInt32Column("name");
    const owner = table.getInt32Column("owner");
    let checksum = 0;
    for (let row = worker; row < table.getRowCount(); row += workers) {
        value[2 * row] = row * 0.5;
        value[2 * row + 1] = -row;
        owner[row] = worker;
        checksum += strings.get(name[row]).length;
    }
    parentPort.postMessage(checksum);
})().catch((error) => { throw error; });
`;

function runWorker(data: Record<string, unknown>): Promise<number> {
    return new Promise<number>((resolve, reject) => {
        const worker: Worker = new Worker(workerSource, { eval: true, workerData: data });
        worker.once("message", (value: number) => resolve(value));
        worker.once("error", reject);
        worker.once("exit", (code: number) => {
            if (code !== 0) reject(new Error("worker exited with " + code));
        });
    });
}

describe("SharedTableWorkersTest", () => {
    it("given a table in shared memory when workers write their rows then the owner reads every write", async () => {
        // 1. Arrange
        const allocator: SharedArrayAllocator = new SharedArrayAllocator(new SharedRegion(1 << 20));
        const strings: SharedStringTable = new SharedStringTable(allocator);
        let expectedChecksum = 0;

        // Action
        const table: SharedTable = new SharedTable(
            [
                { name: "value", type: "f64", arity: 2 },
                { name: "name", type: "i32" },
                { name: "owner", type: "i32" },
            ],
            allocator,
        );

        // Assert
        expect(
            existsSync(fileURLToPath(new URL("vsdk/toolkit/common/memoryManagement/SharedTable.js", baseDist))),
            "build @vitral/base first",
        ).toBe(true);

        // Action
        table.allocateRows(ROWS);
        for (let row = 0; row < ROWS; row++) {
            const label: string = "patch " + (row % 7);
            table.getInt32Column("name")[row] = strings.intern(label);
            expectedChecksum += label.length;
        }
        const data = { dist: baseDist.href, tableDescriptor: table.describe(), stringsDescriptor: strings.describe() };

        const checksums: number[] = await Promise.all(
            Array.from({ length: WORKERS }, (_, worker) => runWorker({ ...data, worker, workers: WORKERS })),
        );

        // Assert
        const value: Float64Array = table.getFloat64Column("value");
        const owner: Int32Array = table.getInt32Column("owner");
        for (let row = 0; row < ROWS; row++) {
            expect(value[2 * row]).toBe(row * 0.5);
            expect(value[2 * row + 1]).toBe(-row);
            expect(owner[row]).toBe(row % WORKERS);
        }
        expect(checksums.reduce((a, b) => a + b, 0)).toBe(expectedChecksum);
        expect(strings.size()).toBe(7);
    }, 60000);
});
