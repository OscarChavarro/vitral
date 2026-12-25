import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import type { SharedTable } from "./SharedTable.js";

/**
The handles of the rows of a `SharedTable` in one thread: objects (usually a
subclass of the class the records come from, whose getters and setters read
and write the columns) created the first time a row is asked for and kept,
so code written against the getters keeps working and no handle is created
per access. Each worker has its own handles over the same rows. It has no
Java counterpart (see `SharedTable`).
*/
export class SharedTableHandles<T> {
    private readonly handles: (T | undefined)[] = [];

    /**
    @param tableRef the rows
    @param factory creates the handle of a row
    */
    /// BORROW: `tableRef`: table of the caller; must outlive these handles
    public constructor(
        private readonly tableRef: SharedTable,
        private readonly factory: (table: SharedTable, row: number) => T,
    ) {}

    /// BORROW (return): attribute `tableRef`
    public getTable(): SharedTable {
        return this.tableRef;
    }

    /** @return the handle of the row, created the first time */
    public get(row: number): T {
        if (!Number.isInteger(row) || row < 0 || row >= this.tableRef.getRowCount()) {
            throw new IllegalArgumentException("Row " + row + " is not in the table");
        }
        let handle: T | undefined = this.handles[row];
        if (handle === undefined) {
            handle = this.factory(this.tableRef, row);
            this.handles[row] = handle;
        }
        return handle;
    }

    /** Forgets every handle (after the table was cleared, or its rows reused) */
    public clear(): void {
        this.handles.length = 0;
    }
}
