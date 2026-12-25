import type { ArrayAllocator } from "../../../../common/memoryManagement/ArrayAllocator.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import type { GalerkinElementTable } from "./GalerkinElementTable.js";
import { Interaction } from "./Interaction.js";

/**
The typed array columns of one chunk of rows of a GalerkinLinkTable, as a
plain object, to send to the attached tables of the parallel Jacobi workers
(see GalerkinElementTableColumns)
*/
export interface GalerkinLinkTableColumns {
    readonly receiverCells: Int32Array;
    readonly sourceCells: Int32Array;
    readonly coefficientCells: Float64Array;
    readonly deltaKCells: Float64Array;
    readonly visibilityCells: Uint8Array;
    readonly receiverBasisSizeCells: Uint8Array;
    readonly sourceBasisSizeCells: Uint8Array;
    readonly receiverCubatureSizeCells: Uint8Array;
}

/**
The columns of one chunk of rows of a GalerkinLinkTable, and the handles of
its rows (none in an attached table, whose handles are made on demand)
*/
class GalerkinLinkTableChunk {
    /// OWN: columns of this chunk; released with the table
    private readonly columns: GalerkinLinkTableColumns;
    /// BORROW: cells of the same column of `columns`; released with the table
    private readonly receiverCellsRef: Int32Array;
    /// BORROW: cells of the same column of `columns`; released with the table
    private readonly sourceCellsRef: Int32Array;
    /// BORROW: cells of the same column of `columns`; released with the table
    private readonly coefficientCellsRef: Float64Array;
    /// BORROW: cells of the same column of `columns`; released with the table
    private readonly deltaKCellsRef: Float64Array;
    /// BORROW: cells of the same column of `columns`; released with the table
    private readonly visibilityCellsRef: Uint8Array;
    /// BORROW: cells of the same column of `columns`; released with the table
    private readonly receiverBasisSizeCellsRef: Uint8Array;
    /// BORROW: cells of the same column of `columns`; released with the table
    private readonly sourceBasisSizeCellsRef: Uint8Array;
    /// BORROW: cells of the same column of `columns`; released with the table
    private readonly receiverCubatureSizeCellsRef: Uint8Array;
    /// OWN: link handles of the rows of this chunk; released with the table; null in an attached table
    private readonly links: Interaction[] | null;

    /// OWN: `columns`: ownership passes to `columns`
    /// BORROW: `tableRef`: valid during the call
    public constructor(
        columns: GalerkinLinkTableColumns,
        tableRef: GalerkinLinkTable,
        firstRow: number,
        withHandles: boolean,
    ) {
        this.columns = columns;
        this.receiverCellsRef = columns.receiverCells;
        this.sourceCellsRef = columns.sourceCells;
        this.coefficientCellsRef = columns.coefficientCells;
        this.deltaKCellsRef = columns.deltaKCells;
        this.visibilityCellsRef = columns.visibilityCells;
        this.receiverBasisSizeCellsRef = columns.receiverBasisSizeCells;
        this.sourceBasisSizeCellsRef = columns.sourceBasisSizeCells;
        this.receiverCubatureSizeCellsRef = columns.receiverCubatureSizeCells;
        if (!withHandles) {
            this.links = null;
            return;
        }
        const size = GalerkinLinkTable.CHUNK_SIZE;
        this.links = new Array<Interaction>(size);
        for (let i = 0; i < size; i++) {
            /// OWN: kept in `links`
            const link = new Interaction();
            link.attach(tableRef, firstRow + i);
            this.links[i] = link;
        }
    }

    /// BORROW (return): attribute `columns`
    public getColumns(): GalerkinLinkTableColumns {
        return this.columns;
    }

    public getReceiverCells(): Int32Array {
        return this.receiverCellsRef;
    }

    public getSourceCells(): Int32Array {
        return this.sourceCellsRef;
    }

    public getCoefficientCells(): Float64Array {
        return this.coefficientCellsRef;
    }

    public getDeltaKCells(): Float64Array {
        return this.deltaKCellsRef;
    }

    public getVisibilityCells(): Uint8Array {
        return this.visibilityCellsRef;
    }

    public getReceiverBasisSizeCells(): Uint8Array {
        return this.receiverBasisSizeCellsRef;
    }

    public getSourceBasisSizeCells(): Uint8Array {
        return this.sourceBasisSizeCellsRef;
    }

    public getReceiverCubatureSizeCells(): Uint8Array {
        return this.receiverCubatureSizeCellsRef;
    }

    public getLinks(): Interaction[] | null {
        return this.links;
    }

    /// BORROW: `allocatorRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static allocateColumns(allocatorRef: ArrayAllocator, coefficientsPerLink: number): GalerkinLinkTableColumns {
        const size = GalerkinLinkTable.CHUNK_SIZE;
        return {
            receiverCells: allocatorRef.allocateInt32(size),
            sourceCells: allocatorRef.allocateInt32(size),
            coefficientCells: allocatorRef.allocateFloat64(size * coefficientsPerLink),
            deltaKCells: allocatorRef.allocateFloat64(size),
            visibilityCells: allocatorRef.allocateUint8(size),
            receiverBasisSizeCells: allocatorRef.allocateUint8(size),
            sourceBasisSizeCells: allocatorRef.allocateUint8(size),
            receiverCubatureSizeCells: allocatorRef.allocateUint8(size),
        };
    }
}

/**
The links (interactions) of a Galerkin solve as a flat table: one row per
link, the columns being the receiver and source element numbers (see
GalerkinElementTable), the coupling coefficients (a fixed number per row,
the square of the basis size of the solve), the error estimate `deltaK`, the
visibility and the basis and cubature counts. This is the link layout of
`doc/gpuPlanResidentSolver.md`, as the CPU data structure (step 11 of
`doc/typeScriptSharedMemoryAllocationPlan.md`); the columns are allocated
through an ArrayAllocator, so that they can be placed in shared memory
(`SharedArrayAllocator` over a `SharedRegion`) instead of the heap.

An Interaction is the handle of one row: the table keeps one handle per row,
so an Interaction stays valid as long as its row is allocated, and the code
that keeps links in lists or passes them to functions is unchanged.

Rows live in chunks that never move, so the handles, the columns of existing
rows and the coefficient views stay valid while other rows are allocated. A
row given by `allocate` is cleared; the row released last is given first.

TypeScript adaptation: `allocate` and `release` take no lock (the C++ ones
do): only the thread that owns the table allocates in it. In parallel Jacobi
(step 11.2) the owner's table lives in a SharedRegion, and only the main
thread allocates the rows of the new links, while committing the records in
serial order; the workers have attached tables (no allocator, attachChunk)
over the same chunks, whose handles are made on demand (getLink), so that a
worker holds no handle per link; their work links (refineSubInteraction) are
rows of a scratch table of their own. So no other thread writes next to the
state of `allocate` (fields of this object, in the heap of its thread), and the
C++ padding that isolates it in its cache lines has no counterpart.

The receiver and source columns are Int32 (-1 for no element); the
visibility and the counts are Uint8 columns, so they hold 0..255 as the C++
`unsigned char` getters return them.
*/
export class GalerkinLinkTable {
    public static readonly CHUNK_BITS = 14;
    public static readonly CHUNK_SIZE = 1 << GalerkinLinkTable.CHUNK_BITS;
    public static readonly CHUNK_MASK = GalerkinLinkTable.CHUNK_SIZE - 1;
    public static readonly MAXIMUM_CHUNKS = 1 << 17;

    private readonly coefficientsPerLink: number;
    /// BORROW: element table of the state; outlives this table
    private readonly elementsRef: GalerkinElementTable;
    /// BORROW: shared allocator (`HeapArrayAllocator.getInstance`); outlives this table
    private readonly allocatorRef: ArrayAllocator | null;
    /// OWN: part of this object; released with it
    private readonly chunks: GalerkinLinkTableChunk[] = [];
    private rowCount = 0;
    private readonly freeRows: number[] = [];

    /// BORROW: `inElementsRef`: kept in attribute `elementsRef`
    /// BORROW: `inAllocatorRef`: kept in attribute `allocatorRef`
    public constructor(
        inCoefficientsPerLink: number,
        inElementsRef: GalerkinElementTable,
        inAllocatorRef: ArrayAllocator | null,
    ) {
        this.coefficientsPerLink = inCoefficientsPerLink;
        this.elementsRef = inElementsRef;
        this.allocatorRef = inAllocatorRef;
    }

    /** @return the handle of a new cleared row */
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public allocate(): Interaction {
        let row: number;
        if (this.freeRows.length > 0) {
            row = this.freeRows.pop()!;
        } else {
            row = this.rowCount;
            const chunkIndex = row >> GalerkinLinkTable.CHUNK_BITS;
            if (chunkIndex >= GalerkinLinkTable.MAXIMUM_CHUNKS) {
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "GalerkinLinkTable::allocate",
                    "Too many Galerkin links",
                );
            }
            if (chunkIndex >= this.chunks.length) {
                this.chunks.push(
                    new GalerkinLinkTableChunk(
                        GalerkinLinkTableChunk.allocateColumns(this.allocatorRef!, this.coefficientsPerLink),
                        this,
                        chunkIndex << GalerkinLinkTable.CHUNK_BITS,
                        true,
                    ),
                );
            }
            this.rowCount++;
        }
        this.clearRow(row);
        return this.getLink(row);
    }

    /** Gives back the row of the handle */
    /// BORROW: `linkRef`: valid during the call
    public release(linkRef: Interaction): void {
        this.freeRows.push(linkRef.getRow());
    }

    /** @return the handle of an allocated row */
    /// ARENA (return): link of the `GalerkinLinkTable` of the state; its row is given back with `Interaction.release`
    public getLink(row: number): Interaction {
        const links = this.chunk(row).getLinks();
        if (links === null) {
            // An attached table: a handle made for the caller
            /// OWN: returned to the caller
            const link = new Interaction();
            link.attach(this, row);
            return link;
        }
        return links[row & GalerkinLinkTable.CHUNK_MASK]!;
    }

    public getNumberOfChunks(): number {
        return this.chunks.length;
    }

    /** The typed array columns of the chunk, to send to an attached table */
    /// BORROW (return): result of `GalerkinLinkTableChunk.getColumns`
    public getChunkColumns(chunkIndex: number): GalerkinLinkTableColumns {
        return this.chunks[chunkIndex]!.getColumns();
    }

    /** An attached table (no allocator) takes the next chunk of the owner's table */
    /// BORROW: `columnsRef`: kept by the new chunk; its cells are shared with the table that made them
    public attachChunk(chunkIndex: number, columnsRef: GalerkinLinkTableColumns): void {
        if (chunkIndex !== this.chunks.length) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "GalerkinLinkTable::attachChunk",
                "Chunks attached out of order",
            );
        }
        this.chunks.push(
            new GalerkinLinkTableChunk(columnsRef, this, chunkIndex << GalerkinLinkTable.CHUNK_BITS, false),
        );
    }

    /** @return the number of coefficients of every row */
    public getCoefficientsPerLink(): number {
        return this.coefficientsPerLink;
    }

    /// BORROW (return): attribute `elementsRef`
    public getElements(): GalerkinElementTable {
        return this.elementsRef;
    }

    public getReceiver(row: number): number {
        return this.chunk(row).getReceiverCells()[row & GalerkinLinkTable.CHUNK_MASK]!;
    }

    public setReceiver(row: number, element: number): void {
        this.chunk(row).getReceiverCells()[row & GalerkinLinkTable.CHUNK_MASK] = element;
    }

    public getSource(row: number): number {
        return this.chunk(row).getSourceCells()[row & GalerkinLinkTable.CHUNK_MASK]!;
    }

    public setSource(row: number, element: number): void {
        this.chunk(row).getSourceCells()[row & GalerkinLinkTable.CHUNK_MASK] = element;
    }

    /**
    The coefficients of the row: a view of getCoefficientsPerLink cells of the
    coefficient column of its chunk (TypeScript: a new view per call; the
    handles keep theirs, see Interaction.getK)
    */
    /// BORROW (return): view of the coefficients of the row; valid while the row is in use
    public getCoefficients(row: number): Float64Array {
        const first = (row & GalerkinLinkTable.CHUNK_MASK) * this.coefficientsPerLink;
        return this.chunk(row)
            .getCoefficientCells()
            .subarray(first, first + this.coefficientsPerLink);
    }

    public getDeltaK(row: number): number {
        return this.chunk(row).getDeltaKCells()[row & GalerkinLinkTable.CHUNK_MASK]!;
    }

    public setDeltaK(row: number, value: number): void {
        this.chunk(row).getDeltaKCells()[row & GalerkinLinkTable.CHUNK_MASK] = value;
    }

    public getVisibility(row: number): number {
        return this.chunk(row).getVisibilityCells()[row & GalerkinLinkTable.CHUNK_MASK]!;
    }

    public setVisibility(row: number, value: number): void {
        this.chunk(row).getVisibilityCells()[row & GalerkinLinkTable.CHUNK_MASK] = value;
    }

    public getReceiverBasisSize(row: number): number {
        return this.chunk(row).getReceiverBasisSizeCells()[row & GalerkinLinkTable.CHUNK_MASK]!;
    }

    public setReceiverBasisSize(row: number, value: number): void {
        this.chunk(row).getReceiverBasisSizeCells()[row & GalerkinLinkTable.CHUNK_MASK] = value;
    }

    public getSourceBasisSize(row: number): number {
        return this.chunk(row).getSourceBasisSizeCells()[row & GalerkinLinkTable.CHUNK_MASK]!;
    }

    public setSourceBasisSize(row: number, value: number): void {
        this.chunk(row).getSourceBasisSizeCells()[row & GalerkinLinkTable.CHUNK_MASK] = value;
    }

    public getReceiverCubatureSize(row: number): number {
        return this.chunk(row).getReceiverCubatureSizeCells()[row & GalerkinLinkTable.CHUNK_MASK]!;
    }

    public setReceiverCubatureSize(row: number, value: number): void {
        this.chunk(row).getReceiverCubatureSizeCells()[row & GalerkinLinkTable.CHUNK_MASK] = value;
    }

    /// BORROW (return): element of `chunks`
    private chunk(row: number): GalerkinLinkTableChunk {
        return this.chunks[row >> GalerkinLinkTable.CHUNK_BITS]!;
    }

    private clearRow(row: number): void {
        /// BORROW: result of `GalerkinLinkTable.chunk`; valid in this function
        const rowChunkRef = this.chunk(row);
        const index = row & GalerkinLinkTable.CHUNK_MASK;
        rowChunkRef.getReceiverCells()[index] = -1;
        rowChunkRef.getSourceCells()[index] = -1;
        const first = index * this.coefficientsPerLink;
        rowChunkRef.getCoefficientCells().fill(0.0, first, first + this.coefficientsPerLink);
        rowChunkRef.getDeltaKCells()[index] = 0.0;
        rowChunkRef.getVisibilityCells()[index] = 0;
        rowChunkRef.getReceiverBasisSizeCells()[index] = 0;
        rowChunkRef.getSourceBasisSizeCells()[index] = 0;
        rowChunkRef.getReceiverCubatureSizeCells()[index] = 0;
    }
}
