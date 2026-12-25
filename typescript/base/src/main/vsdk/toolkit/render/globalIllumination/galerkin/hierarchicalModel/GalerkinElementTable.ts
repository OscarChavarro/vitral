import type { ArrayAllocator } from "../../../../common/memoryManagement/ArrayAllocator.js";
import { Logger as VsdkLogger } from "../../../../common/logging/Logger.js";
import type { ColorRgbMutable } from "../../../../common/color/ColorRgbMutable.js";
import type { GalerkinElement } from "./GalerkinElement.js";

/**
The typed array columns of one chunk of rows of a GalerkinElementTable, as a
plain object: what the owner of a shared table sends to the parallel Jacobi
workers (a structured clone of views over SharedArrayBuffers shares their
memory) so that they attach the chunk (GalerkinElementTable.attachChunk)
*/
export interface GalerkinElementTableColumns {
    readonly radianceCells: Float64Array;
    readonly receivedRadianceCells: Float64Array;
    readonly unShotRadianceCells: Float64Array | null;
    readonly selfEmittedRadianceCells: Float64Array;
    readonly diffuseReflectanceCells: Float64Array;
    readonly areaCells: Float64Array;
    readonly minimumAreaCells: Float64Array;
    readonly blockerSizeCells: Float64Array;
    readonly potentialCells: Float64Array;
    readonly receivedPotentialCells: Float64Array;
    readonly unShotPotentialCells: Float64Array;
    readonly directPotentialCells: Float64Array;
    readonly flagsCells: Uint8Array;
    readonly basisSizeCells: Uint8Array;
    readonly basisUsedCells: Uint8Array;
    readonly childNumberCells: Uint8Array;
    readonly hasUnShotRadianceCells: Uint8Array;
    readonly numberOfPatchesCells: Int32Array;
    readonly parentCells: Int32Array;
    readonly firstRegularChildCells: Int32Array;
}

/**
The columns of one chunk of rows of a GalerkinElementTable, and the handles
of its rows
*/
class GalerkinElementTableChunk {
    // Colour columns: three cells (r, g, b) per colour, through the ArrayAllocator
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly radianceCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly receivedRadianceCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table; null until a row asks for it
    private unShotRadianceCells: Float64Array | null; // Allocated when a row of the chunk asks for it
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly selfEmittedRadianceCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly diffuseReflectanceCells: Float64Array;
    // Scalar columns
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly areaCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly minimumAreaCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly blockerSizeCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly potentialCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly receivedPotentialCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly unShotPotentialCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly directPotentialCells: Float64Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly flagsCells: Uint8Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly basisSizeCells: Uint8Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly basisUsedCells: Uint8Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly childNumberCells: Uint8Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly hasUnShotRadianceCells: Uint8Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly numberOfPatchesCells: Int32Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly parentCells: Int32Array;
    /// OWN: column of this chunk, in shared memory when the allocator is shared: the tables attached by the workers
    /// read the same cells; released with the table
    private readonly firstRegularChildCells: Int32Array;
    /// OWN: element handles of the rows of this chunk, made on demand; released with the table
    private readonly handleCells: Array<GalerkinElement | null>;

    /// BORROW: `columnsRef`: valid during the call
    public constructor(columnsRef: GalerkinElementTableColumns) {
        this.radianceCells = columnsRef.radianceCells;
        this.receivedRadianceCells = columnsRef.receivedRadianceCells;
        this.unShotRadianceCells = columnsRef.unShotRadianceCells;
        this.selfEmittedRadianceCells = columnsRef.selfEmittedRadianceCells;
        this.diffuseReflectanceCells = columnsRef.diffuseReflectanceCells;
        this.areaCells = columnsRef.areaCells;
        this.minimumAreaCells = columnsRef.minimumAreaCells;
        this.blockerSizeCells = columnsRef.blockerSizeCells;
        this.potentialCells = columnsRef.potentialCells;
        this.receivedPotentialCells = columnsRef.receivedPotentialCells;
        this.unShotPotentialCells = columnsRef.unShotPotentialCells;
        this.directPotentialCells = columnsRef.directPotentialCells;
        this.flagsCells = columnsRef.flagsCells;
        this.basisSizeCells = columnsRef.basisSizeCells;
        this.basisUsedCells = columnsRef.basisUsedCells;
        this.childNumberCells = columnsRef.childNumberCells;
        this.hasUnShotRadianceCells = columnsRef.hasUnShotRadianceCells;
        this.numberOfPatchesCells = columnsRef.numberOfPatchesCells;
        this.parentCells = columnsRef.parentCells;
        this.firstRegularChildCells = columnsRef.firstRegularChildCells;
        this.handleCells = new Array<GalerkinElement | null>(GalerkinElementTable.CHUNK_SIZE).fill(null);
    }

    public getRadianceCells(): Float64Array {
        return this.radianceCells;
    }

    public getReceivedRadianceCells(): Float64Array {
        return this.receivedRadianceCells;
    }

    public getUnShotRadianceCells(): Float64Array | null {
        return this.unShotRadianceCells;
    }

    public setUnShotRadianceCells(value: Float64Array | null): void {
        this.unShotRadianceCells = value;
    }

    public getSelfEmittedRadianceCells(): Float64Array {
        return this.selfEmittedRadianceCells;
    }

    public getDiffuseReflectanceCells(): Float64Array {
        return this.diffuseReflectanceCells;
    }

    public getAreaCells(): Float64Array {
        return this.areaCells;
    }

    public getMinimumAreaCells(): Float64Array {
        return this.minimumAreaCells;
    }

    public getBlockerSizeCells(): Float64Array {
        return this.blockerSizeCells;
    }

    public getPotentialCells(): Float64Array {
        return this.potentialCells;
    }

    public getReceivedPotentialCells(): Float64Array {
        return this.receivedPotentialCells;
    }

    public getUnShotPotentialCells(): Float64Array {
        return this.unShotPotentialCells;
    }

    public getDirectPotentialCells(): Float64Array {
        return this.directPotentialCells;
    }

    public getFlagsCells(): Uint8Array {
        return this.flagsCells;
    }

    public getBasisSizeCells(): Uint8Array {
        return this.basisSizeCells;
    }

    public getBasisUsedCells(): Uint8Array {
        return this.basisUsedCells;
    }

    public getChildNumberCells(): Uint8Array {
        return this.childNumberCells;
    }

    public getHasUnShotRadianceCells(): Uint8Array {
        return this.hasUnShotRadianceCells;
    }

    public getNumberOfPatchesCells(): Int32Array {
        return this.numberOfPatchesCells;
    }

    public getParentCells(): Int32Array {
        return this.parentCells;
    }

    public getFirstRegularChildCells(): Int32Array {
        return this.firstRegularChildCells;
    }

    public getHandleCells(): Array<GalerkinElement | null> {
        return this.handleCells;
    }

    /// BORROW: `allocatorRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static allocate(allocatorRef: ArrayAllocator, coefficientsPerElement: number): GalerkinElementTableChunk {
        const size = GalerkinElementTable.CHUNK_SIZE;
        return new GalerkinElementTableChunk({
            radianceCells: allocatorRef.allocateFloat64(size * coefficientsPerElement * 3),
            receivedRadianceCells: allocatorRef.allocateFloat64(size * coefficientsPerElement * 3),
            unShotRadianceCells: null,
            selfEmittedRadianceCells: allocatorRef.allocateFloat64(size * 3),
            diffuseReflectanceCells: allocatorRef.allocateFloat64(size * 3),
            areaCells: allocatorRef.allocateFloat64(size),
            minimumAreaCells: allocatorRef.allocateFloat64(size),
            blockerSizeCells: allocatorRef.allocateFloat64(size),
            potentialCells: allocatorRef.allocateFloat64(size),
            receivedPotentialCells: allocatorRef.allocateFloat64(size),
            unShotPotentialCells: allocatorRef.allocateFloat64(size),
            directPotentialCells: allocatorRef.allocateFloat64(size),
            flagsCells: allocatorRef.allocateUint8(size),
            basisSizeCells: allocatorRef.allocateUint8(size),
            basisUsedCells: allocatorRef.allocateUint8(size),
            childNumberCells: allocatorRef.allocateUint8(size),
            hasUnShotRadianceCells: allocatorRef.allocateUint8(size),
            numberOfPatchesCells: allocatorRef.allocateInt32(size),
            parentCells: allocatorRef.allocateInt32(size),
            firstRegularChildCells: allocatorRef.allocateInt32(size),
        });
    }

    /** The typed array columns (not the handles) */
    /// OWN (return): new object; the caller owns it
    public getColumns(): GalerkinElementTableColumns {
        return {
            radianceCells: this.radianceCells,
            receivedRadianceCells: this.receivedRadianceCells,
            unShotRadianceCells: this.unShotRadianceCells,
            selfEmittedRadianceCells: this.selfEmittedRadianceCells,
            diffuseReflectanceCells: this.diffuseReflectanceCells,
            areaCells: this.areaCells,
            minimumAreaCells: this.minimumAreaCells,
            blockerSizeCells: this.blockerSizeCells,
            potentialCells: this.potentialCells,
            receivedPotentialCells: this.receivedPotentialCells,
            unShotPotentialCells: this.unShotPotentialCells,
            directPotentialCells: this.directPotentialCells,
            flagsCells: this.flagsCells,
            basisSizeCells: this.basisSizeCells,
            basisUsedCells: this.basisUsedCells,
            childNumberCells: this.childNumberCells,
            hasUnShotRadianceCells: this.hasUnShotRadianceCells,
            numberOfPatchesCells: this.numberOfPatchesCells,
            parentCells: this.parentCells,
            firstRegularChildCells: this.firstRegularChildCells,
        };
    }
}

/**
The elements of a Galerkin solve as a flat table: one row per element number,
the columns being the Galerkin data of the element (the element layout of
`doc/gpuPlanResidentSolver.md` as far as the current solver needs it, step 11
of `doc/typeScriptSharedMemoryAllocationPlan.md`):

- radiance, received radiance and un-shot radiance: a fixed number of
  coefficients per row (the basis size of the largest basis of the basis type
  of the solve), three doubles per coefficient; the un-shot column of a chunk
  is allocated only when a row of it asks for un-shot radiance
- Ed (diffuse emittance) and Rd (reflectance)
- area, minimum area, blocker size and the four potentials (total,
  received, un-shot, direct)
- flags (ElementFlags), basis size, basis used, child number (position in the
  regular parent), whether the row has un-shot radiance
- the number of patches of a cluster, the parent number and the number of the
  first regular child (-1 when there is none; the four regular children of an
  element have consecutive numbers, see reserve)

A GalerkinElement is the handle of one row: the table keeps, per number, its
handle (getElement). Rows live in chunks that never move; numbers are not
reused: a released row stays allocated, with no handle, until the table is
dropped.

All the columns, colours included, are typed arrays allocated through the
ArrayAllocator, so that a SharedArrayAllocator can place them in shared
memory. C++ builds ColorRgb objects over the doubles of the colour columns;
TypeScript reads and writes them through ColorRgbCell views, which the
handles (GalerkinElement) make once and keep.

TypeScript: `reserve`, `attach`, `release` and `setHasUnShotRadiance` take no
lock: only the thread that owns the table (the main thread) changes it. In
parallel Jacobi (step 11.2) the owner's table lives in a SharedRegion; each
worker has an attached table (no allocator) over the same chunks
(attachChunk, setAttachedSize) with its own handles. The rows of new
elements are reserved by the owner only, in the serial order of the commit,
so that a number means the same element in every thread. During the
refinement phase each thread subdivides into a scratch table of its own
(firstNumber SCRATCH_FIRST_NUMBER, numbers below it resolved by the base
table), dropped after the phase.
*/
export class GalerkinElementTable {
    public static readonly CHUNK_BITS = 14;
    public static readonly CHUNK_SIZE = 1 << GalerkinElementTable.CHUNK_BITS;
    public static readonly CHUNK_MASK = GalerkinElementTable.CHUNK_SIZE - 1;
    public static readonly MAXIMUM_CHUNKS = 1 << 16;
    /** First number of a scratch table: above every number of a table (MAXIMUM_CHUNKS << CHUNK_BITS) */
    public static readonly SCRATCH_FIRST_NUMBER = 1 << 30;

    private readonly coefficientsPerElement: number;
    /// BORROW: shared allocator (`HeapArrayAllocator.getInstance`); outlives this table
    private readonly allocatorRef: ArrayAllocator | null;
    /// OWN: part of this object; released with it
    private readonly chunks: GalerkinElementTableChunk[] = [];
    private readonly firstNumber: number;
    /// BORROW: table that resolves the numbers below the first one of this scratch table; must outlive it; null in a
    /// table of its own
    private readonly baseRef: GalerkinElementTable | null;
    private rowCount = 0;
    private numberOfLiveElements = 0;
    // Attached table (parallel Jacobi worker): makes the handles of the rows on
    // demand, and remembers them to forget them after each refinement phase
    private handleFactory: ((number: number) => GalerkinElement) | null = null;
    private readonly transientNumbers: number[] = [];
    /// ARENA: handles of `handleCells` in use; released with this table
    private readonly materialized: GalerkinElement[] = [];

    /**
    @param inAllocatorRef null for a table whose chunks are attached (attachChunk)
    @param inBaseRef for a scratch table: the table of the numbers below
    SCRATCH_FIRST_NUMBER, which getElement resolves there
    */
    /// BORROW: `inAllocatorRef`: kept in attribute `allocatorRef`
    /// BORROW: `inBaseRef`: kept in attribute `baseRef`
    public constructor(
        inCoefficientsPerElement: number,
        inAllocatorRef: ArrayAllocator | null,
        inBaseRef: GalerkinElementTable | null = null,
    ) {
        this.coefficientsPerElement = inCoefficientsPerElement;
        this.allocatorRef = inAllocatorRef;
        this.baseRef = inBaseRef;
        this.firstNumber = inBaseRef === null ? 0 : GalerkinElementTable.SCRATCH_FIRST_NUMBER;
    }

    /** True for a scratch table (see the constructor) */
    public isScratch(): boolean {
        return this.baseRef !== null;
    }

    /** True when the number is a row of a scratch table */
    public static isScratchNumber(number: number): boolean {
        return number >= GalerkinElementTable.SCRATCH_FIRST_NUMBER;
    }

    public getNumberOfChunks(): number {
        return this.chunks.length;
    }

    /** The typed array columns of the chunk, to send to an attached table */
    /// OWN (return): new object; the caller owns it
    public getChunkColumns(chunkIndex: number): GalerkinElementTableColumns {
        return this.chunks[chunkIndex]!.getColumns();
    }

    /**
    An attached table takes the chunk of the owner's table (a new chunk, or the
    un-shot column it got since)
    */
    /// BORROW: `columnsRef`: kept by the new chunk; its cells are shared with the table that made them
    public attachChunk(chunkIndex: number, columnsRef: GalerkinElementTableColumns): void {
        if (chunkIndex < this.chunks.length) {
            this.chunks[chunkIndex]!.setUnShotRadianceCells(columnsRef.unShotRadianceCells);
            return;
        }
        if (chunkIndex !== this.chunks.length) {
            VsdkLogger.reportMessage(
                null,
                VsdkLogger.FATAL_ERROR,
                "GalerkinElementTable::attachChunk",
                "Chunks attached out of order",
            );
        }
        this.chunks.push(new GalerkinElementTableChunk(columnsRef));
    }

    /** True for an attached table (no allocator, not a scratch table) */
    public isAttached(): boolean {
        return this.allocatorRef === null && this.baseRef === null;
    }

    /**
    An attached table: getElement makes the handle of a row without one with
    the factory (a GalerkinElement ATTACHED handle, which attaches itself)
    */
    public setHandleFactory(factory: ((number: number) => GalerkinElement) | null): void {
        this.handleFactory = factory;
    }

    /** An attached handle made its regular sub-elements on demand */
    /// ARENA: `elementRef`: kept in attribute `materialized`
    public noteMaterialized(elementRef: GalerkinElement): void {
        this.materialized.push(elementRef);
    }

    /**
    An attached table, after a refinement phase: forgets the handles made on
    demand, and the sub-element handles made on demand by the others, so that a
    worker holds handles only for the elements of one phase (and those of the
    elements of the initialization, made once, which carry the scene objects)
    */
    public forgetTransientHandles(): void {
        for (let i = 0; i < this.materialized.length; i++) {
            this.materialized[i]!.forgetRegularSubElements();
        }
        this.materialized.length = 0;
        for (let i = 0; i < this.transientNumbers.length; i++) {
            const number = this.transientNumbers[i]!;
            this.chunk(number).getHandleCells()[number & GalerkinElementTable.CHUNK_MASK] = null;
            this.numberOfLiveElements--;
        }
        this.transientNumbers.length = 0;
    }

    /** An attached table: the number of rows of the owner's table */
    public setAttachedSize(size: number): void {
        this.rowCount = size;
    }

    /**
    Allocates count consecutive cleared rows, without handles, and returns
    the first number
    */
    public reserve(count: number): number {
        const first = this.firstNumber + this.rowCount;
        for (let i = 0; i < count; i++) {
            const number = this.firstNumber + this.rowCount;
            const chunkIndex = this.rowCount >> GalerkinElementTable.CHUNK_BITS;
            if (chunkIndex >= GalerkinElementTable.MAXIMUM_CHUNKS) {
                VsdkLogger.reportMessage(
                    null,
                    VsdkLogger.FATAL_ERROR,
                    "GalerkinElementTable::reserve",
                    "Too many Galerkin elements",
                );
            }
            if (chunkIndex >= this.chunks.length) {
                this.chunks.push(GalerkinElementTableChunk.allocate(this.allocatorRef!, this.coefficientsPerElement));
            }
            this.rowCount++;
            this.clearRow(number);
        }
        return first;
    }

    /** Binds the handle of a reserved row */
    /// ARENA: `elementRef`: handle of the row; owned by its parent element or by the solver
    public attach(number: number, elementRef: GalerkinElement): void {
        this.chunk(number).getHandleCells()[number & GalerkinElementTable.CHUNK_MASK] = elementRef;
        this.numberOfLiveElements++;
    }

    /** Forgets the handle of the row (its number is not reused) */
    public release(number: number): void {
        if (
            number >= this.firstNumber &&
            number < this.firstNumber + this.rowCount &&
            this.chunk(number).getHandleCells()[number & GalerkinElementTable.CHUNK_MASK] !== null
        ) {
            this.chunk(number).getHandleCells()[number & GalerkinElementTable.CHUNK_MASK] = null;
            this.numberOfLiveElements--;
        }
    }

    /** @return the handle of the number, or null after release */
    /// ARENA (return): element of the `GalerkinElementTable` of the state; released with its tree by the solver
    public getElement(number: number): GalerkinElement | null {
        if (number < this.firstNumber) {
            return this.baseRef!.getElement(number);
        }
        if (
            this.handleFactory !== null &&
            number >= 0 &&
            number < this.rowCount &&
            this.chunk(number).getHandleCells()[number & GalerkinElementTable.CHUNK_MASK] === null
        ) {
            this.transientNumbers.push(number);
            return this.handleFactory(number);
        }
        return this.chunk(number).getHandleCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    /** @return how many numbers were given */
    public size(): number {
        return this.rowCount;
    }

    /** @return how many rows have a handle */
    public getNumberOfLiveElements(): number {
        return this.numberOfLiveElements;
    }

    /** @return the largest number of radiance coefficients of a row */
    public getCoefficientsPerElement(): number {
        return this.coefficientsPerElement;
    }

    /** The radiance column of the chunk of the row (see getCoefficientOffset) */
    public getRadianceCells(number: number): Float64Array {
        return this.chunk(number).getRadianceCells();
    }

    /** The received radiance column of the chunk of the row (see getCoefficientOffset) */
    public getReceivedRadianceCells(number: number): Float64Array {
        return this.chunk(number).getReceivedRadianceCells();
    }

    /**
    The un-shot radiance column of the chunk of the row (see
    getCoefficientOffset), or null when the row has no un-shot radiance
    */
    public getUnShotRadianceCells(number: number): Float64Array | null {
        /// BORROW: result of `GalerkinElementTable.chunk`; valid in this function
        const rowChunkRef = this.chunk(number);
        if (rowChunkRef.getHasUnShotRadianceCells()[number & GalerkinElementTable.CHUNK_MASK] === 0) {
            return null;
        }
        return rowChunkRef.getUnShotRadianceCells();
    }

    /**
    Offset of the first cell (r of coefficient 0) of the row in the radiance
    columns; coefficient i is at offset + 3 i
    */
    public getCoefficientOffset(number: number): number {
        return (number & GalerkinElementTable.CHUNK_MASK) * this.coefficientsPerElement * 3;
    }

    public hasUnShotRadiance(number: number): boolean {
        return this.chunk(number).getHasUnShotRadianceCells()[number & GalerkinElementTable.CHUNK_MASK] !== 0;
    }

    /**
    Gives (with cleared coefficients) or takes the un-shot radiance of the row;
    the coefficients are kept while the row keeps it
    */
    public setHasUnShotRadiance(number: number, value: boolean): void {
        /// BORROW: result of `GalerkinElementTable.chunk`; valid in this function
        const rowChunkRef = this.chunk(number);
        const index = number & GalerkinElementTable.CHUNK_MASK;
        if (!value) {
            rowChunkRef.getHasUnShotRadianceCells()[index] = 0;
            return;
        }
        if (rowChunkRef.getUnShotRadianceCells() === null) {
            rowChunkRef.setUnShotRadianceCells(
                this.allocatorRef!.allocateFloat64(GalerkinElementTable.CHUNK_SIZE * this.coefficientsPerElement * 3),
            );
        }
        if (rowChunkRef.getHasUnShotRadianceCells()[index] === 0) {
            const first = this.getCoefficientOffset(number);
            rowChunkRef.getUnShotRadianceCells()!.fill(0.0, first, first + this.coefficientsPerElement * 3);
            rowChunkRef.getHasUnShotRadianceCells()[index] = 1;
        }
    }

    /** The Ed column of the chunk of the row (see getColorOffset) */
    public getEdCells(number: number): Float64Array {
        return this.chunk(number).getSelfEmittedRadianceCells();
    }

    /** The Rd column of the chunk of the row (see getColorOffset) */
    public getRdCells(number: number): Float64Array {
        return this.chunk(number).getDiffuseReflectanceCells();
    }

    /** Offset of the r cell of the row in the Ed and Rd columns */
    public getColorOffset(number: number): number {
        return (number & GalerkinElementTable.CHUNK_MASK) * 3;
    }

    /** Copies the colour into the Ed cells of the row */
    public setEd(number: number, value: ColorRgbMutable): void {
        GalerkinElementTable.copyColor(
            this.chunk(number).getSelfEmittedRadianceCells(),
            this.getColorOffset(number),
            value,
        );
    }

    /** Copies the colour into the Rd cells of the row */
    public setRd(number: number, value: ColorRgbMutable): void {
        GalerkinElementTable.copyColor(
            this.chunk(number).getDiffuseReflectanceCells(),
            this.getColorOffset(number),
            value,
        );
    }

    private static copyColor(cells: Float64Array, offset: number, value: ColorRgbMutable): void {
        const r = value.getRed();
        const g = value.getGreen();
        const b = value.getBlue();
        cells[offset] = r;
        cells[offset + 1] = g;
        cells[offset + 2] = b;
    }

    public getArea(number: number): number {
        return this.chunk(number).getAreaCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setArea(number: number, value: number): void {
        this.chunk(number).getAreaCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getMinimumArea(number: number): number {
        return this.chunk(number).getMinimumAreaCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setMinimumArea(number: number, value: number): void {
        this.chunk(number).getMinimumAreaCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getBlockerSize(number: number): number {
        return this.chunk(number).getBlockerSizeCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setBlockerSize(number: number, value: number): void {
        this.chunk(number).getBlockerSizeCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getPotential(number: number): number {
        return this.chunk(number).getPotentialCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setPotential(number: number, value: number): void {
        this.chunk(number).getPotentialCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getReceivedPotential(number: number): number {
        return this.chunk(number).getReceivedPotentialCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setReceivedPotential(number: number, value: number): void {
        this.chunk(number).getReceivedPotentialCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getUnShotPotential(number: number): number {
        return this.chunk(number).getUnShotPotentialCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setUnShotPotential(number: number, value: number): void {
        this.chunk(number).getUnShotPotentialCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getDirectPotential(number: number): number {
        return this.chunk(number).getDirectPotentialCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setDirectPotential(number: number, value: number): void {
        this.chunk(number).getDirectPotentialCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    /** 0..255 (unsigned char, as the C++ getter) */
    public getFlags(number: number): number {
        return this.chunk(number).getFlagsCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setFlags(number: number, value: number): void {
        this.chunk(number).getFlagsCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getBasisSize(number: number): number {
        return this.chunk(number).getBasisSizeCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setBasisSize(number: number, value: number): void {
        this.chunk(number).getBasisSizeCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getBasisUsed(number: number): number {
        return this.chunk(number).getBasisUsedCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setBasisUsed(number: number, value: number): void {
        this.chunk(number).getBasisUsedCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    /** Signed, as the C++ `signed char` cast of the Uint8 cell */
    public getChildNumber(number: number): number {
        return (this.chunk(number).getChildNumberCells()[number & GalerkinElementTable.CHUNK_MASK]! << 24) >> 24;
    }

    public setChildNumber(number: number, value: number): void {
        this.chunk(number).getChildNumberCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getNumberOfPatches(number: number): number {
        return this.chunk(number).getNumberOfPatchesCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setNumberOfPatches(number: number, value: number): void {
        this.chunk(number).getNumberOfPatchesCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getParent(number: number): number {
        return this.chunk(number).getParentCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setParent(number: number, value: number): void {
        this.chunk(number).getParentCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    public getFirstRegularChild(number: number): number {
        return this.chunk(number).getFirstRegularChildCells()[number & GalerkinElementTable.CHUNK_MASK]!;
    }

    public setFirstRegularChild(number: number, value: number): void {
        this.chunk(number).getFirstRegularChildCells()[number & GalerkinElementTable.CHUNK_MASK] = value;
    }

    /// BORROW (return): element of `chunks`
    private chunk(number: number): GalerkinElementTableChunk {
        return this.chunks[(number - this.firstNumber) >> GalerkinElementTable.CHUNK_BITS]!;
    }

    private clearRow(number: number): void {
        /// BORROW: result of `GalerkinElementTable.chunk`; valid in this function
        const rowChunkRef = this.chunk(number);
        const index = number & GalerkinElementTable.CHUNK_MASK;
        const first = this.getCoefficientOffset(number);
        const end = first + this.coefficientsPerElement * 3;
        rowChunkRef.getRadianceCells().fill(0.0, first, end);
        rowChunkRef.getReceivedRadianceCells().fill(0.0, first, end);
        const colorOffset = this.getColorOffset(number);
        rowChunkRef.getSelfEmittedRadianceCells().fill(0.0, colorOffset, colorOffset + 3);
        rowChunkRef.getDiffuseReflectanceCells().fill(0.0, colorOffset, colorOffset + 3);
        rowChunkRef.getAreaCells()[index] = 0.0;
        rowChunkRef.getMinimumAreaCells()[index] = 0.0;
        rowChunkRef.getBlockerSizeCells()[index] = 0.0;
        rowChunkRef.getPotentialCells()[index] = 0.0;
        rowChunkRef.getReceivedPotentialCells()[index] = 0.0;
        rowChunkRef.getUnShotPotentialCells()[index] = 0.0;
        rowChunkRef.getDirectPotentialCells()[index] = 0.0;
        rowChunkRef.getFlagsCells()[index] = 0;
        rowChunkRef.getBasisSizeCells()[index] = 0;
        rowChunkRef.getBasisUsedCells()[index] = 0;
        rowChunkRef.getChildNumberCells()[index] = 0;
        rowChunkRef.getHasUnShotRadianceCells()[index] = 0;
        rowChunkRef.getNumberOfPatchesCells()[index] = 0;
        rowChunkRef.getParentCells()[index] = -1;
        rowChunkRef.getFirstRegularChildCells()[index] = -1;
        rowChunkRef.getHandleCells()[index] = null;
    }
}
