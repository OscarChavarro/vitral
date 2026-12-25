//= References:                                                             =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisivility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =

package vsdk.toolkit.render.hiddenLine;

// Java basic classes
import java.util.ArrayList;
import java.util.List;
import java.util.Random;
import java.util.concurrent.Callable;
import java.util.concurrent.CancellationException;
import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.ThreadFactory;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

// VitralSDK classes
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;

/**
Hidden line rendering by the algorithm of [APPE1967], as
`HiddenLineRenderer`, with several threads. Its results are the same lines,
in the same order, with the same values, and the same diagnostics.

Once a rendering is prepared (the edge cache, the contour cache and the
visibility-query caches of the solids, see `HiddenLineRenderer`), its edges
are independent: each one is split where contours cross it and each piece
is classified by the quantitative invisibility of its midpoint against the
whole scene. So the edges, not the scene, are divided: the ordered edge
cache is cut in contiguous blocks, the threads take the next pending block
when they finish one (so one large solid also uses all the threads), and
each block writes its segments in buffers of its own. When every block is
done, the caller's thread appends the blocks, in their order, to the
caller's buffers. Free lines (see `HiddenLineRenderer`) are then processed
on the caller's thread, as the serial renderer does.

Scenes with a body whose geometry is not a `PolyhedralBoundedSolid` (i.e. a
`Box`, which answers the quantitative invisibility by itself), and scenes too
small to be worth dividing, are processed on the caller's thread, with the
same code.

While a rendering runs, the visibility-query caches of its solids are in use:
renderings sharing a solid (serial or parallel) wait for each other, and the
solids, the bodies and the camera must not be edited until the call returns
(see `HiddenLineRenderer.isQueryingSolid`). The camera is not copied (a
copy is rebuilt by `Camera.updateVectors`, which can change its last bits,
and with them the lines): the generation reads the caller's one, which must
stay unchanged. A failure of any block stops the pending ones; the call waits
for the running ones, releases the caches and throws, leaving the caller's
buffers as they were.

The threads are created once and reused by every call, so this class suits
interactive use (one drawing per frame). They are daemon threads; `dispose`
stops them. A call blocks its thread: a GUI should call it from a thread
other than the one of its events, and publish the result on that one.
*/
public class ParallelHiddenLineRenderer
{
    /** Blocks per thread: more blocks balance the load better */
    private static final int BLOCKS_PER_THREAD = 8;
    /**
    Fewer edges per block do not pay for their scheduling. Measured on 72
    processors (rotated kurlanderBowl, 3396 edges, and a 64x32 sphere, 4032
    edges): 16 edges per block beat 32 by 17 to 20% on the bowl, tie on the
    sphere, and 4 make merging the blocks cost more than it saves.
    */
    private static final int MINIMUM_EDGES_PER_BLOCK = 16;

    private final int numberOfThreads;
    /// OWN: part of this object; released with it, or in `ParallelHiddenLineRenderer.dispose`.
    private ExecutorService executorService;
    /// Edges per block, or 0 to choose them from the scene
    private int edgesPerBlock;
    /// Order of the blocks in the queue: 0 for their order, otherwise the
    /// seed of a random order
    private long schedulingSeed;
    private final ParallelHiddenLineTimings lastTimings;

    /**
    Creates a renderer with one thread per available processor.
    */
    public ParallelHiddenLineRenderer()
    {
        this(Runtime.getRuntime().availableProcessors());
    }

    /**
    @param numberOfThreads number of threads to render with (at least 1)
    */
    public ParallelHiddenLineRenderer(int numberOfThreads)
    {
        if ( numberOfThreads <= 0 ) {
            throw new IllegalArgumentException("numberOfThreads must be > 0");
        }
        this.numberOfThreads = numberOfThreads;
        this.executorService = null;
        this.edgesPerBlock = 0;
        this.schedulingSeed = 0;
        this.lastTimings = new ParallelHiddenLineTimings();
    }

    /**
    @return number of threads used to render
    */
    public int getNumberOfThreads()
    {
        return numberOfThreads;
    }

    /**
    Selects how many edges each block has.
    @param edgesPerBlock edges per block (a block of 1 edge processes the
    edges one by one), or 0 (the default) to choose them from the size of
    the scene and the number of threads
    */
    public synchronized void setEdgesPerBlock(int edgesPerBlock)
    {
        if ( edgesPerBlock < 0 ) {
            throw new IllegalArgumentException("edgesPerBlock must be >= 0");
        }
        this.edgesPerBlock = edgesPerBlock;
    }

    /** @return edges per block, or 0 if chosen from the scene */
    public synchronized int getEdgesPerBlock()
    {
        return edgesPerBlock;
    }

    /**
    Selects the order in which the threads take the blocks. The results are
    the same in any order (the blocks are always appended in their own
    order); a random order checks it.
    @param seed 0 (the default) to take the blocks in their order, any
    other value for a random order generated from it
    */
    public synchronized void setSchedulingSeed(long seed)
    {
        schedulingSeed = seed;
    }

    /** @return the seed of the order of the blocks, 0 for their order */
    public synchronized long getSchedulingSeed()
    {
        return schedulingSeed;
    }

    /**
    @return times and sizes of the last call (from any thread)
    */
    public synchronized ParallelHiddenLineTimings getLastTimings()
    {
        return lastTimings;
    }

    private synchronized ExecutorService getExecutorService()
    {
        if ( executorService == null ) {
            AtomicInteger threadCount = new AtomicInteger();
            ThreadFactory factory = runnable -> {
                Thread thread = new Thread(runnable,
                    "parallel-hidden-line-" + threadCount.incrementAndGet());
                thread.setDaemon(true);
                return thread;
            };
            executorService = Executors.newFixedThreadPool(numberOfThreads,
                factory);
        }
        return executorService;
    }

    /**
    Stops the threads. The next call creates them again. A call running in
    another thread fails (after its running blocks finish).
    */
    public synchronized void dispose()
    {
        if ( executorService != null ) {
            List<Runnable> pending = executorService.shutdownNow();
            for ( Runnable task : pending ) {
                if ( task instanceof Future<?> future ) {
                    future.cancel(false);
                }
            }
            executorService = null;
        }
    }

    /**
    As `HiddenLineRenderer.executeAppelAlgorithm`: generates the three sets
    of lines of the bodies as seen by the camera, appended to the given
    buffers.
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef` (see
    /// its owner).
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef` (see its owner).
    public void executeAppelAlgorithm(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef)
    {
        execute(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef, outHiddenLineSetRef, false,
            null, null, null);
    }

    /**
    As `HiddenLineRenderer.executeAppelAlgorithm` with free lines: lines that
    are not edges of the solids, hidden by them; they are processed on the
    caller's thread, after the edges.
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef` (see
    /// its owner).
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef` (see its owner).
    public void executeAppelAlgorithm(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef,
        List<Calligraphic3DBuffer> inFreeLineSets,
        List<Calligraphic2DBuffer> outVisibleFreeLineSets,
        List<Calligraphic2DBuffer> outHiddenFreeLineSets)
    {
        if ( inFreeLineSets == null || outVisibleFreeLineSets == null ||
             outHiddenFreeLineSets == null ) {
            throw new IllegalArgumentException("Null free line sets");
        }
        execute(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef, outHiddenLineSetRef, false,
            inFreeLineSets, outVisibleFreeLineSets, outHiddenFreeLineSets);
    }

    /**
    As `HiddenLineRenderer.executeAppelAlgorithmWithDiagnostics`.
    @return the diagnostics of every edge, in the order of the serial
    renderer
    */
    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef` (see
    /// its owner).
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef` (see its owner).
    public HiddenLineRenderer.AppelAlgorithmDump
    executeAppelAlgorithmWithDiagnostics(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef)
    {
        return execute(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
            outVisibleNonContourLineSetRef, outHiddenLineSetRef, true,
            null, null, null);
    }

    /// BORROW: `inCameraRef`: kept in attribute `cameraRef` (see its owner).
    /// BORROW: `outVisibleContourLineSetRef`: kept in attribute `visibleContourLinesRef` (see its
    /// owner).
    /// BORROW: `outVisibleNonContourLineSetRef`: kept in attribute `visibleNonContourLinesRef` (see
    /// its owner).
    /// BORROW: `outHiddenLineSetRef`: kept in attribute `hiddenLinesRef` (see its owner).
    /// BORROW: `inFreeLineSetsRef`, `outVisibleFreeLineSetsRef`, `outHiddenFreeLineSetsRef`: valid
    /// during the call.
    private HiddenLineRenderer.AppelAlgorithmDump execute(
        List<SimpleBody> inSimpleBodyArray,
        Camera inCameraRef,
        Calligraphic2DBuffer outVisibleContourLineSetRef,
        Calligraphic2DBuffer outVisibleNonContourLineSetRef,
        Calligraphic2DBuffer outHiddenLineSetRef,
        boolean collectDiagnostics,
        List<Calligraphic3DBuffer> inFreeLineSetsRef,
        List<Calligraphic2DBuffer> outVisibleFreeLineSetsRef,
        List<Calligraphic2DBuffer> outHiddenFreeLineSetsRef)
    {
        //- 1. Validate input ---------------------------------------------
        if ( inSimpleBodyArray == null || inCameraRef == null ||
             outVisibleContourLineSetRef == null ||
             outVisibleNonContourLineSetRef == null || outHiddenLineSetRef == null ) {
            throw new IllegalArgumentException(
                "Null bodies, camera or output buffers");
        }
        long startTime = System.nanoTime();
        ParallelHiddenLineTimings callTimings = new ParallelHiddenLineTimings();
        int requestedEdgesPerBlock;
        long seed;
        synchronized ( this ) {
            requestedEdgesPerBlock = edgesPerBlock;
            seed = schedulingSeed;
        }

        //- 2. Prepare the generation and its visibility-query caches -----
        _AppelRenderGeneration generation =
            HiddenLineRenderer.prepareGeneration(
                new ArrayList<SimpleBody>(inSimpleBodyArray),
                inCameraRef, collectDiagnostics);
        HiddenLineRenderer.AppelAlgorithmDump dump =
            new HiddenLineRenderer.AppelAlgorithmDump();
        List<PolyhedralBoundedSolid> querySolids =
            HiddenLineRenderer.beginVisibilityQueries(generation, generation);
        long preparedTime = System.nanoTime();
        callTimings.setPreparationNanoseconds(preparedTime - startTime);
        callTimings.setNumberOfEdges(generation.getCache().size());

        try {
            //- 3. Divide the ordered edge cache in contiguous blocks -----
            int numberOfEdges = generation.getCache().size();
            int blockSize = requestedEdgesPerBlock > 0 ?
                requestedEdgesPerBlock :
                Math.max(MINIMUM_EDGES_PER_BLOCK, (numberOfEdges +
                    numberOfThreads * BLOCKS_PER_THREAD - 1) /
                    (numberOfThreads * BLOCKS_PER_THREAD));
            int numberOfBlocks = (numberOfEdges + blockSize - 1) / blockSize;

            if ( !generation.isOnlyPolyhedralBoundedSolids() ||
                 numberOfBlocks < 2 ) {
                // Mixed geometry or a small scene: on this thread
                _AppelEdgeOutput output = new _AppelEdgeOutput(
                    outVisibleContourLineSetRef, outVisibleNonContourLineSetRef,
                    outHiddenLineSetRef);
                output.setEdgeDumps(collectDiagnostics ? dump.getEdges() : null);
                HiddenLineRenderer.processEdgeRange(generation, 0,
                    numberOfEdges, output);
                callTimings.setEdgeProcessingNanoseconds(
                    System.nanoTime() - preparedTime);
            }
            else {
                //- 4. Schedule the blocks on the pool --------------------
                _AppelEdgeOutput[] results =
                    processBlocks(generation, blockSize, numberOfBlocks, seed,
                        callTimings);

                //- 6. Merge the blocks in their order ----------------------
                long mergeStart = System.nanoTime();
                for ( int i = 0; i < numberOfBlocks; i++ ) {
                    /// BORROW: element of `results`; valid in this method.
                    _AppelEdgeOutput blockRef = results[i];
                    outVisibleContourLineSetRef.append(blockRef.getVisibleContourLines());
                    outVisibleNonContourLineSetRef.append(
                        blockRef.getVisibleNonContourLines());
                    outHiddenLineSetRef.append(blockRef.getHiddenLines());
                    if ( collectDiagnostics ) {
                        dump.getEdges().addAll(blockRef.getEdgeDumps());
                    }
                    for ( String message : blockRef.getDebugMessages() ) {
                        System.out.println(message);
                    }
                }
                callTimings.setMergeNanoseconds(System.nanoTime() - mergeStart);
            }

            //- Free lines, on this thread --------------------------------
            if ( inFreeLineSetsRef != null ) {
                long freeStart = System.nanoTime();
                HiddenLineRenderer.processFreeLineSets(generation,
                    inFreeLineSetsRef, outVisibleFreeLineSetsRef,
                    outHiddenFreeLineSetsRef);
                callTimings.setFreeLinesNanoseconds(
                    System.nanoTime() - freeStart);
            }
        }
        finally {
            //- 7. Release the caches: no worker reads them any more ------
            HiddenLineRenderer.endVisibilityQueries(querySolids, generation);
            callTimings.setTotalNanoseconds(System.nanoTime() - startTime);
            synchronized ( this ) {
                lastTimings.setPreparationNanoseconds(
                    callTimings.getPreparationNanoseconds());
                lastTimings.setTransferNanoseconds(0);
                lastTimings.setEdgeProcessingNanoseconds(
                    callTimings.getEdgeProcessingNanoseconds());
                lastTimings.setMergeNanoseconds(callTimings.getMergeNanoseconds());
                lastTimings.setFreeLinesNanoseconds(
                    callTimings.getFreeLinesNanoseconds());
                lastTimings.setTotalNanoseconds(callTimings.getTotalNanoseconds());
                lastTimings.setNumberOfEdges(callTimings.getNumberOfEdges());
                lastTimings.setNumberOfBlocks(callTimings.getNumberOfBlocks());
                lastTimings.setNumberOfWorkers(callTimings.getNumberOfWorkers());
            }
        }
        return dump;
    }

    /**
    Processes the blocks of a generation with the threads of the pool, and
    returns when no thread is processing any of them.
    @return the result of each block, indexed by its ordinal
    @throws IllegalStateException if a block failed, the call was
    interrupted or the pool was disposed; no block is running any more
    */
    private _AppelEdgeOutput[] processBlocks(_AppelRenderGeneration generation,
                                             int blockSize, int numberOfBlocks,
                                             long seed,
                                             ParallelHiddenLineTimings callTimings)
    {
        Integer[] order = new Integer[numberOfBlocks];
        for ( int i = 0; i < numberOfBlocks; i++ ) {
            order[i] = i;
        }
        if ( seed != 0 ) {
            Random random = new Random(seed);
            for ( int i = numberOfBlocks - 1; i > 0; i-- ) {
                int j = random.nextInt(i + 1);
                Integer swap = order[i];
                order[i] = order[j];
                order[j] = swap;
            }
        }
        ConcurrentLinkedQueue<Integer> pendingBlocks =
            new ConcurrentLinkedQueue<Integer>(List.of(order));
        _AppelEdgeOutput[] results = new _AppelEdgeOutput[numberOfBlocks];
        AtomicBoolean cancelled = new AtomicBoolean(false);
        int numberOfWorkers = Math.min(numberOfThreads, numberOfBlocks);
        List<Future<Void>> futures = new ArrayList<Future<Void>>();
        Throwable failure = null;
        boolean interrupted = false;
        long startTime = System.nanoTime();

        try {
            ExecutorService executor = getExecutorService();
            for ( int i = 0; i < numberOfWorkers; i++ ) {
                futures.add(executor.submit(new BlockWorker(generation,
                    pendingBlocks, results, blockSize, cancelled)));
            }
        }
        catch ( RuntimeException e ) {
            // i.e. the pool was disposed meanwhile
            cancelled.set(true);
            failure = e;
        }

        // Wait for every submitted worker, even after a failure or an
        // interruption: none may be reading the caches when they are released
        for ( Future<Void> future : futures ) {
            boolean done = false;
            while ( !done ) {
                try {
                    future.get();
                    done = true;
                }
                catch ( InterruptedException e ) {
                    interrupted = true;
                    cancelled.set(true);
                }
                catch ( ExecutionException e ) {
                    cancelled.set(true);
                    if ( failure == null ) {
                        failure = e.getCause() != null ? e.getCause() : e;
                    }
                    done = true;
                }
                catch ( CancellationException e ) {
                    // Never started (the pool was disposed): reads nothing
                    cancelled.set(true);
                    if ( failure == null ) {
                        failure = e;
                    }
                    done = true;
                }
            }
        }
        callTimings.setEdgeProcessingNanoseconds(System.nanoTime() - startTime);
        callTimings.setNumberOfBlocks(numberOfBlocks);
        callTimings.setNumberOfWorkers(numberOfWorkers);

        if ( interrupted ) {
            Thread.currentThread().interrupt();
            throw new IllegalStateException(
                "Parallel hidden line rendering was interrupted");
        }
        if ( failure != null ) {
            throw new IllegalStateException(
                "Parallel hidden line rendering failed", failure);
        }
        for ( int i = 0; i < numberOfBlocks; i++ ) {
            if ( results[i] == null ) {
                throw new IllegalStateException(
                    "Parallel hidden line rendering finished with pending blocks");
            }
        }
        return results;
    }

    /**
    Takes pending blocks until there are none (or the call is cancelled),
    processing the edges of each one, in order, into a result of its own.
    */
    /// BORROW: `generation`, `results`: of the parallel call, which waits for its workers.
    private record BlockWorker(
        _AppelRenderGeneration generation,
        ConcurrentLinkedQueue<Integer> pendingBlocks,
        // Written only at the index of each block taken; read after the join
        _AppelEdgeOutput[] results,
        int blockSize,
        AtomicBoolean cancelled)
        implements Callable<Void>
    {
        @Override
        public Void call()
        {
            Integer block;

            while ( !cancelled.get() &&
                    (block = pendingBlocks.poll()) != null ) {
                int firstEdge = block * blockSize;
                int endEdge = Math.min(generation.getCache().size(),
                    firstEdge + blockSize);
                // Room for about two segments per edge before growing
                int initialLines = 2 * (endEdge - firstEdge);
                /// OWN: handed to `results`; not kept when the block fails.
                _AppelEdgeOutput output = new _AppelEdgeOutput(
                    new Calligraphic2DBuffer(initialLines),
                    new Calligraphic2DBuffer(initialLines),
                    new Calligraphic2DBuffer(initialLines));
                output.setEdgeDumps(generation.isCollectDiagnostics() ?
                    new ArrayList<HiddenLineRenderer.AppelEdgeDump>() : null);
                output.setDebugMessages(new ArrayList<String>());
                try {
                    HiddenLineRenderer.processEdgeRange(generation, firstEdge,
                        endEdge, output);
                }
                catch ( RuntimeException | Error e ) {
                    cancelled.set(true);
                    throw e;
                }
                results[block] = output;
            }
            return null;
        }
    }
}
