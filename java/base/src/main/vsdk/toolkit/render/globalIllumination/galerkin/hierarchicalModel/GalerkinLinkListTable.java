package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import java.util.concurrent.locks.ReentrantLock;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;

/**
The lists of links of the elements of a Galerkin solve as a table (step 11.1e
of `doc/typeScriptSharedMemoryAllocationPlan.md`): the list of an element
number is a sequence of link rows (see GalerkinLinkTable) with index based
operations, in the order the links were added, as the growable list per
element it replaces.

Per element number (chunks of `1 << CHUNK_BITS` rows that never move, as the
GalerkinElementTable) the columns are `segmentClass` (uint8, NO_SEGMENT when
the list has no storage), `segment` and `size` (int32). The rows of a list
live in one segment: a segment of class `k` holds `1 << k` link rows, from
MINIMUM_CLASS to MAXIMUM_CLASS. The segments of class `k` live in chunks of
`max(1, SEGMENT_CHUNK_CELLS >> k)` segments, through a directory of
MAXIMUM_SEGMENT_CHUNKS chunk references per class allocated upfront, so that
reading never meets a directory being replaced. When a list is full, `add`
moves it to a segment of the next class (the rows are copied and the old
segment is freed). Free segments of a class are reused last released first.
All the cells are allocated through an ArrayAllocator, so that the TypeScript
port can place them in shared memory.

Locking: `prepare` (the per-element chunks), and the allocation and freeing
of segments, take the lock of the table; reads and writes of the cells take
none. This relies on the invariant that two threads never change the list of
the same element at the same time, and that no thread reads a list while
another one changes it (see the C++ GalerkinLinkListTable for how
HierarchicalRefinementStrategy keeps it).
*/
public final class GalerkinLinkListTable {
    public static final int CHUNK_BITS = 14;
    public static final int CHUNK_SIZE = 1 << CHUNK_BITS;
    public static final int CHUNK_MASK = CHUNK_SIZE - 1;
    public static final int MAXIMUM_CHUNKS = 1 << 16;
    public static final int NO_SEGMENT = 255;
    public static final int MINIMUM_CLASS = 2;
    public static final int MAXIMUM_CLASS = 30;
    public static final int SEGMENT_CHUNK_CELLS = 1 << 16;
    public static final int MAXIMUM_SEGMENT_CHUNKS = 1 << 14;

    private static final int NUMBER_OF_CLASSES = MAXIMUM_CLASS + 1;

    private static final class Chunk {
        private final byte[] segmentClass;
        private final int[] segment;
        private final int[] size;

        /// BORROW: `allocatorRef`: valid during the call.
        private Chunk(ArrayAllocator allocatorRef) {
            segmentClass = allocatorRef.allocateUint8(CHUNK_SIZE);
            segment = allocatorRef.allocateInt32(CHUNK_SIZE);
            size = allocatorRef.allocateInt32(CHUNK_SIZE);
        }
    }

    /// BORROW: shared allocator (`HeapArrayAllocator.getInstance`); outlives this table.
    private final ArrayAllocator allocatorRef;
    /// OWN: part of this object; released with it.
    private final Chunk[] chunks;
    /// OWN: directories and their chunks; released with this object.
    private final int[][][] segmentChunks; // Directories, MAXIMUM_SEGMENT_CHUNKS entries per class
    private final int[] segmentCount; // Segments given per class
    // Free segments per class, a stack. Java: a growable int[] and its size
    // (C++ java::ArrayList<int>), without boxing
    private final int[][] freeSegments;
    private final int[] numberOfFreeSegments;
    private final ReentrantLock lock;

    /// BORROW: `inAllocatorRef`: kept in attribute `allocatorRef` (see its owner).
    public GalerkinLinkListTable(ArrayAllocator inAllocatorRef) {
        allocatorRef = inAllocatorRef;
        chunks = new Chunk[MAXIMUM_CHUNKS];
        segmentChunks = new int[NUMBER_OF_CLASSES][][];
        segmentCount = new int[NUMBER_OF_CLASSES];
        freeSegments = new int[NUMBER_OF_CLASSES][];
        numberOfFreeSegments = new int[NUMBER_OF_CLASSES];
        lock = new ReentrantLock();
        for ( int k = MINIMUM_CLASS; k <= MAXIMUM_CLASS; k++ ) {
            segmentChunks[k] = new int[MAXIMUM_SEGMENT_CHUNKS][];
        }
    }

    /**
    Makes the list of a reserved element row empty, without segment; called
    when the element is created
    */
    public void prepare(int element) {
        lock.lock();
        try {
            final int chunkIndex = element >> CHUNK_BITS;
            if ( chunkIndex >= MAXIMUM_CHUNKS ) {
                Logger.reportMessage(null, Logger.FATAL_ERROR, "prepare", "Too many Galerkin elements");
            }
            if ( chunks[chunkIndex] == null ) {
                chunks[chunkIndex] = new Chunk(allocatorRef);
            }
            /// BORROW: element of `chunks`; valid in this method.
            final Chunk elementChunkRef = chunks[chunkIndex];
            final int index = element & CHUNK_MASK;
            elementChunkRef.segmentClass[index] = (byte)NO_SEGMENT;
            elementChunkRef.segment[index] = -1;
            elementChunkRef.size[index] = 0;
        } finally {
            lock.unlock();
        }
    }

    /** @return the number of links of the list of the element */
    public int getSize(int element) {
        return chunk(element).size[element & CHUNK_MASK];
    }

    /** @return the link row at the index of the list of the element */
    public int get(int element, int index) {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this method.
        final Chunk elementChunkRef = chunk(element);
        final int i = element & CHUNK_MASK;
        final int segmentClass = elementChunkRef.segmentClass[i] & 0xFF;
        final int segment = elementChunkRef.segment[i];
        return cellsOf(segmentClass, segment)[cellOffset(segmentClass, segment) + index];
    }

    /** Replaces the link row at the index of the list of the element */
    public void set(int element, int index, int linkRow) {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this method.
        final Chunk elementChunkRef = chunk(element);
        final int i = element & CHUNK_MASK;
        final int segmentClass = elementChunkRef.segmentClass[i] & 0xFF;
        final int segment = elementChunkRef.segment[i];
        cellsOf(segmentClass, segment)[cellOffset(segmentClass, segment) + index] = linkRow;
    }

    /** Appends the link row to the list of the element */
    public void add(int element, int linkRow) {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this method.
        final Chunk elementChunkRef = chunk(element);
        final int index = element & CHUNK_MASK;
        final int size = elementChunkRef.size[index];
        int segmentClass = elementChunkRef.segmentClass[index] & 0xFF;
        if ( segmentClass == NO_SEGMENT ) {
            segmentClass = MINIMUM_CLASS;
            elementChunkRef.segment[index] = allocateSegment(segmentClass);
            elementChunkRef.segmentClass[index] = (byte)segmentClass;
        }
        else if ( size == (1 << segmentClass) ) {
            if ( segmentClass == MAXIMUM_CLASS ) {
                Logger.reportMessage(null, Logger.FATAL_ERROR, "add", "Too many links in the list of an element");
            }
            final int oldSegment = elementChunkRef.segment[index];
            /// BORROW: result of `GalerkinLinkListTable.cellsOf`; valid in this method.
            final int[] oldCellsRef = cellsOf(segmentClass, oldSegment);
            final int oldOffset = cellOffset(segmentClass, oldSegment);
            final int newSegment = allocateSegment(segmentClass + 1);
            /// BORROW: result of `GalerkinLinkListTable.cellsOf`; valid in this method.
            final int[] newCellsRef = cellsOf(segmentClass + 1, newSegment);
            final int newOffset = cellOffset(segmentClass + 1, newSegment);
            for ( int i = 0; i < size; i++ ) {
                newCellsRef[newOffset + i] = oldCellsRef[oldOffset + i];
            }
            freeSegment(segmentClass, oldSegment);
            segmentClass++;
            elementChunkRef.segment[index] = newSegment;
            elementChunkRef.segmentClass[index] = (byte)segmentClass;
        }
        final int segment = elementChunkRef.segment[index];
        cellsOf(segmentClass, segment)[cellOffset(segmentClass, segment) + size] = linkRow;
        elementChunkRef.size[index] = size + 1;
    }

    /** Removes the links from the index size on, keeping the segment */
    public void truncate(int element, int size) {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this method.
        final Chunk elementChunkRef = chunk(element);
        final int index = element & CHUNK_MASK;
        if ( size < elementChunkRef.size[index] ) {
            elementChunkRef.size[index] = size < 0 ? 0 : size;
        }
    }

    /** Empties the list of the element and frees its segment */
    public void release(int element) {
        /// BORROW: result of `GalerkinLinkListTable.chunk`; valid in this method.
        final Chunk elementChunkRef = chunk(element);
        final int index = element & CHUNK_MASK;
        final int segmentClass = elementChunkRef.segmentClass[index] & 0xFF;
        if ( segmentClass != NO_SEGMENT ) {
            freeSegment(segmentClass, elementChunkRef.segment[index]);
        }
        elementChunkRef.segmentClass[index] = (byte)NO_SEGMENT;
        elementChunkRef.segment[index] = -1;
        elementChunkRef.size[index] = 0;
    }

    /// BORROW (return): element of `chunks`.
    private Chunk chunk(int element) {
        return chunks[element >> CHUNK_BITS];
    }

    private static int segmentsPerChunk(int segmentClass) {
        final int segments = SEGMENT_CHUNK_CELLS >> segmentClass;
        return segments < 1 ? 1 : segments;
    }

    /**
    The cells of the segment chunk holding the segment. Java: the C++ pointer
    to the first row of the segment is this array and cellOffset
    */
    /// BORROW (return): a chunk of coefficients of this table; valid until the table grows or is
    /// released.
    private int[] cellsOf(int segmentClass, int segment) {
        return segmentChunks[segmentClass][segment / segmentsPerChunk(segmentClass)];
    }

    private static int cellOffset(int segmentClass, int segment) {
        return (segment % segmentsPerChunk(segmentClass)) << segmentClass;
    }

    /** A segment of the class, the last freed first; takes the lock */
    private int allocateSegment(int segmentClass) {
        lock.lock();
        try {
            if ( numberOfFreeSegments[segmentClass] > 0 ) {
                numberOfFreeSegments[segmentClass]--;
                return freeSegments[segmentClass][numberOfFreeSegments[segmentClass]];
            }
            final int segment = segmentCount[segmentClass];
            final int perChunk = segmentsPerChunk(segmentClass);
            final int chunkIndex = segment / perChunk;
            if ( chunkIndex >= MAXIMUM_SEGMENT_CHUNKS ) {
                Logger.reportMessage(null, Logger.FATAL_ERROR, "allocateSegment", "Too many Galerkin link list segments");
            }
            if ( segmentChunks[segmentClass][chunkIndex] == null ) {
                segmentChunks[segmentClass][chunkIndex] = allocatorRef.allocateInt32(perChunk << segmentClass);
            }
            segmentCount[segmentClass]++;
            return segment;
        } finally {
            lock.unlock();
        }
    }

    private void freeSegment(int segmentClass, int segment) {
        lock.lock();
        try {
            int[] free = freeSegments[segmentClass];
            if ( free == null || numberOfFreeSegments[segmentClass] == free.length ) {
                final int[] grown = new int[free == null ? 16 : 2 * free.length];
                if ( free != null ) {
                    System.arraycopy(free, 0, grown, 0, numberOfFreeSegments[segmentClass]);
                }
                freeSegments[segmentClass] = grown;
                free = grown;
            }
            free[numberOfFreeSegments[segmentClass]] = segment;
            numberOfFreeSegments[segmentClass]++;
        } finally {
            lock.unlock();
        }
    }
}
