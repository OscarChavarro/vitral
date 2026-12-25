import type { ArrayAllocator } from "../../../../common/memoryManagement/ArrayAllocator.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";

/** The per-element columns of a chunk of GalerkinLinkListTable */
export class GalerkinLinkListTableChunk {
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly segmentClassCells: Uint8Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly segmentCells: Int32Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly sizeCells: Int32Array;

    public constructor(inSegmentClassCells: Uint8Array, inSegmentCells: Int32Array, inSizeCells: Int32Array) {
        this.segmentClassCells = inSegmentClassCells;
        this.segmentCells = inSegmentCells;
        this.sizeCells = inSizeCells;
    }

    /**
    The chunk that a worker receives is a structured clone: its columns,
    without the prototype (so without the accessors). This rebuilds the chunk
    over the same cells.
    */
    /// BORROW: `cloneRef`: valid during the call; its cells are kept by the new chunk
    /// OWN (return): new object; the caller owns it
    public static fromStructuredClone(cloneRef: GalerkinLinkListTableChunk): GalerkinLinkListTableChunk {
        return new GalerkinLinkListTableChunk(cloneRef.segmentClassCells, cloneRef.segmentCells, cloneRef.sizeCells);
    }

    public getSegmentClassCells(): Uint8Array {
        return this.segmentClassCells;
    }

    public getSegmentCells(): Int32Array {
        return this.segmentCells;
    }

    public getSizeCells(): Int32Array {
        return this.sizeCells;
    }
}

/**
The lists of links of the elements of a Galerkin solve as a table (step 11.1e
of `doc/typeScriptSharedMemoryAllocationPlan.md`), 1:1 with C++: the list of
an element number is a sequence of link rows (see GalerkinLinkTable) with
index based operations, in the order the links were added.

Per element number (chunks of `1 << CHUNK_BITS` rows that never move, as the
GalerkinElementTable) the columns are `segmentClass` (uint8, NO_SEGMENT when
the list has no storage), `segment` and `size` (int32). The rows of a list
live in one segment: a segment of class `k` holds `1 << k` link rows, from
MINIMUM_CLASS to MAXIMUM_CLASS. The segments of class `k` live in chunks of
`max(1, SEGMENT_CHUNK_CELLS >> k)` segments, through a directory of
MAXIMUM_SEGMENT_CHUNKS chunk entries per class. When a list is full, `add`
moves it to a segment of the next class (the rows are copied and the old
segment is freed). Free segments of a class are reused last released first.
All the cells are allocated through an ArrayAllocator, so that they can live
in shared memory.

Threads: the invariant of C++ holds (two threads never change the list of
the same element at the same time, no thread reads a list while another
changes it; in parallel Jacobi only the serial commit changes lists).
TypeScript takes no lock: only the thread that owns the table (the main
thread) changes it; parallel Jacobi workers attach its cells read-only
(attachChunk, attachSegmentChunk).
*/
export class GalerkinLinkListTable {
    public static readonly CHUNK_BITS = 14;
    public static readonly CHUNK_SIZE = 1 << GalerkinLinkListTable.CHUNK_BITS;
    public static readonly CHUNK_MASK = GalerkinLinkListTable.CHUNK_SIZE - 1;
    public static readonly MAXIMUM_CHUNKS = 1 << 16;
    public static readonly NO_SEGMENT = 255;
    public static readonly MINIMUM_CLASS = 2;
    public static readonly MAXIMUM_CLASS = 30;
    public static readonly SEGMENT_CHUNK_CELLS = 1 << 16;
    public static readonly MAXIMUM_SEGMENT_CHUNKS = 1 << 14;
    private static readonly NUMBER_OF_CLASSES = GalerkinLinkListTable.MAXIMUM_CLASS + 1;

    /// BORROW: shared allocator (`HeapArrayAllocator.getInstance`); outlives this table
    private readonly allocatorRef: ArrayAllocator | null;
    /// OWN: part of this object; released with it
    private readonly chunks: Array<GalerkinLinkListTableChunk | undefined> = [];
    // Directories, per class: the chunks of segments (TypeScript: grown on
    // demand up to MAXIMUM_SEGMENT_CHUNKS entries)
    /// OWN: directories and their chunks; released with this object
    private readonly segmentChunks: Int32Array[][] = [];
    private readonly segmentCount: number[] = [];
    private readonly freeSegments: number[][] = [];

    /**
    @param inAllocatorRef where the cells are allocated; null for a table whose
    cells are attached (a parallel Jacobi worker's view, see attachChunk)
    */
    /// BORROW: `inAllocatorRef`: kept in attribute `allocatorRef`
    public constructor(inAllocatorRef: ArrayAllocator | null) {
        this.allocatorRef = inAllocatorRef;
        for (let k = 0; k < GalerkinLinkListTable.NUMBER_OF_CLASSES; k++) {
            this.segmentChunks.push([]);
            this.segmentCount.push(0);
            this.freeSegments.push([]);
        }
    }

    /**
    Makes the list of a reserved element row empty, without segment; called
    when the element is created
    */
    public prepare(element: number): void {
        const chunkIndex = element >> GalerkinLinkListTable.CHUNK_BITS;
        if (chunkIndex >= GalerkinLinkListTable.MAXIMUM_CHUNKS) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "GalerkinLinkListTable::prepare",
                "Too many Galerkin elements",
            );
        }
        while (this.chunks.length <= chunkIndex) {
            this.chunks.push(undefined);
        }
        if (this.chunks[chunkIndex] === undefined) {
            /// BORROW: attribute `allocatorRef`; valid in this function
            const allocatorRef = this.allocatorRef!;
            const size = GalerkinLinkListTable.CHUNK_SIZE;
            this.chunks[chunkIndex] = new GalerkinLinkListTableChunk(
                allocatorRef.allocateUint8(size),
                allocatorRef.allocateInt32(size),
                allocatorRef.allocateInt32(size),
            );
        }
        /// BORROW: element of `chunks`; valid in this function
        const elementChunkRef = this.chunks[chunkIndex]!;
        const index = element & GalerkinLinkListTable.CHUNK_MASK;
        elementChunkRef.getSegmentClassCells()[index] = GalerkinLinkListTable.NO_SEGMENT;
        elementChunkRef.getSegmentCells()[index] = -1;
        elementChunkRef.getSizeCells()[index] = 0;
    }

    /** @return the number of links of the list of the element */
    public getSize(element: number): number {
        return this.chunk(element).getSizeCells()[element & GalerkinLinkListTable.CHUNK_MASK]!;
    }

    /** @return the link row at the index of the list of the element */
    public get(element: number, index: number): number {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this function
        const elementChunkRef = this.chunk(element);
        const i = element & GalerkinLinkListTable.CHUNK_MASK;
        const segmentClass = elementChunkRef.getSegmentClassCells()[i]!;
        return this.cellsOf(segmentClass, elementChunkRef.getSegmentCells()[i]!)[
            this.offsetOf(segmentClass, elementChunkRef.getSegmentCells()[i]!) + index
        ]!;
    }

    /** Replaces the link row at the index of the list of the element */
    public set(element: number, index: number, linkRow: number): void {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this function
        const elementChunkRef = this.chunk(element);
        const i = element & GalerkinLinkListTable.CHUNK_MASK;
        const segmentClass = elementChunkRef.getSegmentClassCells()[i]!;
        this.cellsOf(segmentClass, elementChunkRef.getSegmentCells()[i]!)[
            this.offsetOf(segmentClass, elementChunkRef.getSegmentCells()[i]!) + index
        ] = linkRow;
    }

    /** Appends the link row to the list of the element */
    public add(element: number, linkRow: number): void {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this function
        const elementChunkRef = this.chunk(element);
        const index = element & GalerkinLinkListTable.CHUNK_MASK;
        const size = elementChunkRef.getSizeCells()[index]!;
        let segmentClass = elementChunkRef.getSegmentClassCells()[index]!;
        if (segmentClass === GalerkinLinkListTable.NO_SEGMENT) {
            segmentClass = GalerkinLinkListTable.MINIMUM_CLASS;
            elementChunkRef.getSegmentCells()[index] = this.allocateSegment(segmentClass);
            elementChunkRef.getSegmentClassCells()[index] = segmentClass;
        } else if (size === 1 << segmentClass) {
            if (segmentClass === GalerkinLinkListTable.MAXIMUM_CLASS) {
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "GalerkinLinkListTable::add",
                    "Too many links in the list of an element",
                );
            }
            const oldSegment = elementChunkRef.getSegmentCells()[index]!;
            /// BORROW: result of `GalerkinLinkListTable.cellsOf`; valid in this function
            const oldCellsRef = this.cellsOf(segmentClass, oldSegment);
            const oldOffset = this.offsetOf(segmentClass, oldSegment);
            const newSegment = this.allocateSegment(segmentClass + 1);
            /// BORROW: result of `GalerkinLinkListTable.cellsOf`; valid in this function
            const newCellsRef = this.cellsOf(segmentClass + 1, newSegment);
            const newOffset = this.offsetOf(segmentClass + 1, newSegment);
            for (let i = 0; i < size; i++) {
                newCellsRef[newOffset + i] = oldCellsRef[oldOffset + i]!;
            }
            this.freeSegment(segmentClass, oldSegment);
            segmentClass++;
            elementChunkRef.getSegmentCells()[index] = newSegment;
            elementChunkRef.getSegmentClassCells()[index] = segmentClass;
        }
        const segment = elementChunkRef.getSegmentCells()[index]!;
        this.cellsOf(segmentClass, segment)[this.offsetOf(segmentClass, segment) + size] = linkRow;
        elementChunkRef.getSizeCells()[index] = size + 1;
    }

    /** Removes the links from the index size on, keeping the segment (only shrinks) */
    public truncate(element: number, size: number): void {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this function
        const elementChunkRef = this.chunk(element);
        const index = element & GalerkinLinkListTable.CHUNK_MASK;
        if (size < elementChunkRef.getSizeCells()[index]!) {
            elementChunkRef.getSizeCells()[index] = size < 0 ? 0 : size;
        }
    }

    /** Empties the list of the element and frees its segment */
    public release(element: number): void {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this function
        const elementChunkRef = this.chunk(element);
        const index = element & GalerkinLinkListTable.CHUNK_MASK;
        const segmentClass = elementChunkRef.getSegmentClassCells()[index]!;
        if (segmentClass !== GalerkinLinkListTable.NO_SEGMENT) {
            this.freeSegment(segmentClass, elementChunkRef.getSegmentCells()[index]!);
        }
        elementChunkRef.getSegmentClassCells()[index] = GalerkinLinkListTable.NO_SEGMENT;
        elementChunkRef.getSegmentCells()[index] = -1;
        elementChunkRef.getSizeCells()[index] = 0;
    }

    // TypeScript, for the parallel Jacobi workers (step 11.2): the chunks the
    // owner allocated, given to the attached tables of the workers

    public getNumberOfChunks(): number {
        return this.chunks.length;
    }

    /// BORROW (return): element of `chunks`
    public getChunk(chunkIndex: number): GalerkinLinkListTableChunk | undefined {
        return this.chunks[chunkIndex];
    }

    /** The number of segment chunks of the class */
    public getNumberOfSegmentChunks(segmentClass: number): number {
        return this.segmentChunks[segmentClass]!.length;
    }

    public getSegmentChunk(segmentClass: number, chunkIndex: number): Int32Array {
        return this.segmentChunks[segmentClass]![chunkIndex]!;
    }

    /** An attached table takes a chunk of per-element columns of the owner's table */
    /// BORROW: `chunkRef`: kept in `chunks`; its columns are shared with the table that made them
    public attachChunk(chunkIndex: number, chunkRef: GalerkinLinkListTableChunk): void {
        while (this.chunks.length <= chunkIndex) {
            this.chunks.push(undefined);
        }
        this.chunks[chunkIndex] = chunkRef;
    }

    /** An attached table takes a chunk of segments of the owner's table */
    public attachSegmentChunk(segmentClass: number, chunkIndex: number, rows: Int32Array): void {
        const directory = this.segmentChunks[segmentClass]!;
        while (directory.length <= chunkIndex) {
            directory.push(new Int32Array(0));
        }
        directory[chunkIndex] = rows;
    }

    /// BORROW (return): element of `chunks`
    private chunk(element: number): GalerkinLinkListTableChunk {
        return this.chunks[element >> GalerkinLinkListTable.CHUNK_BITS]!;
    }

    private static segmentsPerChunk(segmentClass: number): number {
        const segments = GalerkinLinkListTable.SEGMENT_CHUNK_CELLS >> segmentClass;
        return segments < 1 ? 1 : segments;
    }

    /** The cells of the chunk holding the segment (see offsetOf) */
    /// BORROW (return): element of `segmentChunks[segmentClass]`
    private cellsOf(segmentClass: number, segment: number): Int32Array {
        const perChunk = GalerkinLinkListTable.segmentsPerChunk(segmentClass);
        return this.segmentChunks[segmentClass]![(segment / perChunk) | 0]!;
    }

    /** Offset of the first row of the segment in the cells of its chunk */
    private offsetOf(segmentClass: number, segment: number): number {
        const perChunk = GalerkinLinkListTable.segmentsPerChunk(segmentClass);
        return (segment % perChunk) * (1 << segmentClass);
    }

    /** A segment of the class, the last freed first */
    private allocateSegment(segmentClass: number): number {
        const free = this.freeSegments[segmentClass]!;
        if (free.length > 0) {
            return free.pop()!;
        }
        const segment = this.segmentCount[segmentClass]!;
        const perChunk = GalerkinLinkListTable.segmentsPerChunk(segmentClass);
        const chunkIndex = (segment / perChunk) | 0;
        if (chunkIndex >= GalerkinLinkListTable.MAXIMUM_SEGMENT_CHUNKS) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "GalerkinLinkListTable::allocateSegment",
                "Too many Galerkin link list segments",
            );
        }
        const directory = this.segmentChunks[segmentClass]!;
        if (directory.length <= chunkIndex) {
            directory.push(this.allocatorRef!.allocateInt32(perChunk * (1 << segmentClass)));
        }
        this.segmentCount[segmentClass] = segment + 1;
        return segment;
    }

    private freeSegment(segmentClass: number, segment: number): void {
        this.freeSegments[segmentClass]!.push(segment);
    }
}
