//= References:                                                             =
//= [APPE1967] Appel, Arthur. "The notion of quantitative invisivility and  =
//=          the machine rendering of solids". Proceedings, ACM National    =
//=          meeting 1967.                                                  =

#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Runtime.h"
#include "java/lang/String.h"
#include "java/lang/System.h"
#include "java/lang/Throwable.h"
#include "java/util/ArrayList.txx"
#include "java/util/Random.h"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "java/util/concurrent/atomic/AtomicBoolean.h"
#include "java/util/stream/IntStream.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer.h"
#include "vsdk/toolkit/render/hiddenLine/_AppelRenderGeneration.h"

/**
The result of one block of edges: its segments, diagnostics and debug
messages, written by the thread that processed it and appended by the
caller's thread once every block is done.
*/
class _ParallelHiddenLineBlock {
private:
    _ParallelHiddenLineBlock(const _ParallelHiddenLineBlock& other);
    _ParallelHiddenLineBlock& operator=(const _ParallelHiddenLineBlock& other);
    Calligraphic2DBuffer visibleContourLines;
    Calligraphic2DBuffer visibleNonContourLines;
    Calligraphic2DBuffer hiddenLines;
    java::ArrayList<HiddenLineRenderer::AppelEdgeDump> edgeDumps;
    java::ArrayList<java::String> debugMessages;

public:
    /// @param initialLines lines each buffer holds before growing
    explicit _ParallelHiddenLineBlock(int initialLines)
        : visibleContourLines(initialLines),
          visibleNonContourLines(initialLines),
          hiddenLines(initialLines),
          edgeDumps(),
          debugMessages()
    {
    }

    Calligraphic2DBuffer& getVisibleContourLines() { return visibleContourLines; }
    Calligraphic2DBuffer& getVisibleNonContourLines() { return visibleNonContourLines; }
    Calligraphic2DBuffer& getHiddenLines() { return hiddenLines; }
    java::ArrayList<HiddenLineRenderer::AppelEdgeDump>& getEdgeDumps() { return edgeDumps; }
    java::ArrayList<java::String>& getDebugMessages() { return debugMessages; }
};

namespace {

/**
Ends the visibility queries of a rendering when it goes out of scope, also
when its processing throws (after every block stopped).
*/
class ParallelHiddenLineQueryScope {
private:
    /// BORROW: solids owned by the generation or by their bodies; valid during the rendering; never
    /// deleted here.
    java::ArrayList<PolyhedralBoundedSolid*>& querySolids;
    /// BORROW: address of the rendering that took the solids, used only as a key; never deleted
    /// here.
    const void* ownerRef;

    ParallelHiddenLineQueryScope(const ParallelHiddenLineQueryScope& other);
    ParallelHiddenLineQueryScope& operator=(const ParallelHiddenLineQueryScope& other);

public:
    /// BORROW: `ownerRef`: kept in attribute `ownerRef` (see its owner); never deleted here.
    ParallelHiddenLineQueryScope(java::ArrayList<PolyhedralBoundedSolid*>& querySolids,
                                 const void* ownerRef)
        : querySolids(querySolids), ownerRef(ownerRef)
    {
    }

    ~ParallelHiddenLineQueryScope()
    {
        HiddenLineRenderer::endVisibilityQueries(querySolids, ownerRef);
    }
};

/** Deletes the results of the blocks when they go out of scope */
class ParallelHiddenLineBlocksScope {
private:
    /// OWN: elements deleted in `ParallelHiddenLineBlocksScope::~ParallelHiddenLineBlocksScope`.
    java::ArrayList<_ParallelHiddenLineBlock*>& blocks;

    ParallelHiddenLineBlocksScope(const ParallelHiddenLineBlocksScope& other);
    ParallelHiddenLineBlocksScope& operator=(const ParallelHiddenLineBlocksScope& other);

public:
    explicit ParallelHiddenLineBlocksScope(java::ArrayList<_ParallelHiddenLineBlock*>& blocks)
        : blocks(blocks)
    {
    }

    ~ParallelHiddenLineBlocksScope()
    {
        for ( long int i = 0; i < blocks.size(); i++ ) {
            delete blocks.get(i);
            blocks.get(i) = 0;
        }
    }
};

/**
The work of one thread: takes pending blocks until there are none (or the call
is cancelled), processing the edges of each one, in order, into a result of its
own. It writes `outResults` only at the index of each block taken.
*/
void
processPendingBlocks(
    _AppelRenderGeneration& generation,
    java::ConcurrentLinkedQueue<int>& pendingBlocks,
    java::ArrayList<_ParallelHiddenLineBlock*>& outResults,
    int blockSize,
    java::AtomicBoolean& cancelled)
{
    int block = 0;

    while ( !cancelled.get() && pendingBlocks.poll(&block) ) {
        int firstEdge = block * blockSize;
        int endEdge = firstEdge + blockSize;
        if ( endEdge > static_cast<int>(generation.getCache().size()) ) {
            endEdge = static_cast<int>(generation.getCache().size());
        }
        // Room for about two segments per edge before growing
        /// OWN: new block; kept in the results and deleted by `ParallelHiddenLineBlocksScope`,
        /// or deleted here on an exception.
        _ParallelHiddenLineBlock* result =
            new _ParallelHiddenLineBlock(2 * (endEdge - firstEdge));
        _AppelEdgeOutput output(&result->getVisibleContourLines(),
            &result->getVisibleNonContourLines(), &result->getHiddenLines());
        output.setEdgeDumps(generation.isCollectDiagnostics() ?
            &result->getEdgeDumps() : 0);
        output.setDebugMessages(&result->getDebugMessages());
        try {
            HiddenLineRenderer::processEdgeRange(generation, firstEdge,
                endEdge, output);
        }
        catch ( ... ) {
            cancelled.set(true);
            delete result;
            throw;
        }
        outResults.get(block) = result;
    }
}

} // namespace

ParallelHiddenLineRenderer::ParallelHiddenLineRenderer()
    : numberOfThreads(java::Runtime::getRuntime().availableProcessors()),
      edgesPerBlock(0),
      schedulingSeed(0),
      lastTimings()
{
}

ParallelHiddenLineRenderer::ParallelHiddenLineRenderer(int numberOfThreads)
    : numberOfThreads(numberOfThreads),
      edgesPerBlock(0),
      schedulingSeed(0),
      lastTimings()
{
    if ( numberOfThreads <= 0 ) {
        Logger::reportMessage("ParallelHiddenLineRenderer", Logger::ERROR,
            "ParallelHiddenLineRenderer", "numberOfThreads must be > 0");
        throw java::IllegalArgumentException("numberOfThreads must be > 0");
    }
}

int ParallelHiddenLineRenderer::getNumberOfThreads() const
{
    return numberOfThreads;
}

void ParallelHiddenLineRenderer::setEdgesPerBlock(int edgesPerBlock)
{
    if ( edgesPerBlock < 0 ) {
        throw java::IllegalArgumentException("edgesPerBlock must be >= 0");
    }
    this->edgesPerBlock = edgesPerBlock;
}

int ParallelHiddenLineRenderer::getEdgesPerBlock() const
{
    return edgesPerBlock;
}

void ParallelHiddenLineRenderer::setSchedulingSeed(long long seed)
{
    schedulingSeed = seed;
}

long long ParallelHiddenLineRenderer::getSchedulingSeed() const
{
    return schedulingSeed;
}

ParallelHiddenLineTimings ParallelHiddenLineRenderer::getLastTimings() const
{
    ReentrantLockGuard guard(timingsLock);
    return lastTimings;
}

void ParallelHiddenLineRenderer::setLastTimings(
    const ParallelHiddenLineTimings& callTimings)
{
    ReentrantLockGuard guard(timingsLock);
    lastTimings = callTimings;
}

void ParallelHiddenLineRenderer::executeAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef)
{
    HiddenLineRenderer::AppelAlgorithmDump unusedDump;
    execute(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef, false, unusedDump,
        0, 0, 0);
}

void ParallelHiddenLineRenderer::executeAppelAlgorithm(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    const java::ArrayList<Calligraphic3DBuffer*>& inFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outVisibleFreeLineSets,
    java::ArrayList<Calligraphic2DBuffer*>& outHiddenFreeLineSets)
{
    HiddenLineRenderer::AppelAlgorithmDump unusedDump;
    execute(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef, false, unusedDump,
        &inFreeLineSets, &outVisibleFreeLineSets, &outHiddenFreeLineSets);
}

void ParallelHiddenLineRenderer::executeAppelAlgorithmWithDiagnostics(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    HiddenLineRenderer::AppelAlgorithmDump& outDump)
{
    execute(inSimpleBodyArray, inCameraRef, outVisibleContourLineSetRef,
        outVisibleNonContourLineSetRef, outHiddenLineSetRef, true, outDump,
        0, 0, 0);
}

void ParallelHiddenLineRenderer::execute(
    java::ArrayList<SimpleBody*>& inSimpleBodyArray,
    const Camera* inCameraRef,
    Calligraphic2DBuffer* outVisibleContourLineSetRef,
    Calligraphic2DBuffer* outVisibleNonContourLineSetRef,
    Calligraphic2DBuffer* outHiddenLineSetRef,
    bool collectDiagnostics,
    HiddenLineRenderer::AppelAlgorithmDump& outDump,
    const java::ArrayList<Calligraphic3DBuffer*>* inFreeLineSetsRef,
    java::ArrayList<Calligraphic2DBuffer*>* outVisibleFreeLineSetsRef,
    java::ArrayList<Calligraphic2DBuffer*>* outHiddenFreeLineSetsRef)
{
    //- 1. Validate input -------------------------------------------------
    if ( inCameraRef == 0 || outVisibleContourLineSetRef == 0 ||
         outVisibleNonContourLineSetRef == 0 || outHiddenLineSetRef == 0 ) {
        throw java::IllegalArgumentException(
            "Null camera or output buffers");
    }
    long long startTime = java::System::nanoTime();
    ParallelHiddenLineTimings callTimings;

    //- 2. Prepare the generation and its visibility-query caches ---------
    // Declared before the scopes that use it: it is deleted after them
    _AppelRenderGeneration generation;
    HiddenLineRenderer::prepareGeneration(inSimpleBodyArray, inCameraRef,
        collectDiagnostics, generation);
    java::ArrayList<PolyhedralBoundedSolid*> querySolids;
    HiddenLineRenderer::beginVisibilityQueries(generation, &generation,
        querySolids);
    long long preparedTime = java::System::nanoTime();
    callTimings.setPreparationNanoseconds(preparedTime - startTime);
    callTimings.setNumberOfEdges(static_cast<int>(generation.getCache().size()));

    try {
        //- 7. Release the caches when no worker reads them any more ------
        ParallelHiddenLineQueryScope queries(querySolids, &generation);

        //- 3. Divide the ordered edge cache in contiguous blocks ---------
        int numberOfEdges = static_cast<int>(generation.getCache().size());
        int blockSize = edgesPerBlock;
        if ( blockSize <= 0 ) {
            int blocks = numberOfThreads * BLOCKS_PER_THREAD;
            blockSize = (numberOfEdges + blocks - 1) / blocks;
            if ( blockSize < MINIMUM_EDGES_PER_BLOCK ) {
                blockSize = MINIMUM_EDGES_PER_BLOCK;
            }
        }
        int numberOfBlocks = (numberOfEdges + blockSize - 1) / blockSize;

        if ( !generation.isOnlyPolyhedralBoundedSolids() || numberOfBlocks < 2 ) {
            // Mixed geometry or a small scene: on this thread
            _AppelEdgeOutput output(outVisibleContourLineSetRef,
                outVisibleNonContourLineSetRef, outHiddenLineSetRef);
            output.setEdgeDumps(collectDiagnostics ? &outDump.getEdges() : 0);
            HiddenLineRenderer::processEdgeRange(generation, 0,
                numberOfEdges, output);
            callTimings.setEdgeProcessingNanoseconds(
                java::System::nanoTime() - preparedTime);
        }
        else {
            //- 4. Schedule the blocks on the pool ------------------------
            java::ArrayList<_ParallelHiddenLineBlock*> results;
            ParallelHiddenLineBlocksScope blocksScope(results);
            processBlocks(generation, blockSize, numberOfBlocks,
                schedulingSeed, callTimings, results);

            //- 6. Merge the blocks in their order ------------------------
            long long mergeStart = java::System::nanoTime();
            for ( int i = 0; i < numberOfBlocks; i++ ) {
                /// BORROW: element of `results`; valid in this function; never deleted here.
                _ParallelHiddenLineBlock* blockRef = results.get(i);
                outVisibleContourLineSetRef->append(blockRef->getVisibleContourLines());
                outVisibleNonContourLineSetRef->append(
                    blockRef->getVisibleNonContourLines());
                outHiddenLineSetRef->append(blockRef->getHiddenLines());
                if ( collectDiagnostics ) {
                    for ( long int j = 0; j < blockRef->getEdgeDumps().size(); j++ ) {
                        outDump.getEdges().add(blockRef->getEdgeDumps().get(j));
                    }
                }
                for ( long int j = 0; j < blockRef->getDebugMessages().size(); j++ ) {
                    java::System::out.println(
                        blockRef->getDebugMessages().get(j).c_str());
                }
            }
            callTimings.setMergeNanoseconds(
                java::System::nanoTime() - mergeStart);
        }

        //- Free lines, on this thread ------------------------------------
        if ( inFreeLineSetsRef != 0 ) {
            long long freeStart = java::System::nanoTime();
            HiddenLineRenderer::processFreeLineSets(generation,
                *inFreeLineSetsRef, *outVisibleFreeLineSetsRef,
                *outHiddenFreeLineSetsRef);
            callTimings.setFreeLinesNanoseconds(
                java::System::nanoTime() - freeStart);
        }
    }
    catch ( ... ) {
        callTimings.setTotalNanoseconds(java::System::nanoTime() - startTime);
        setLastTimings(callTimings);
        throw;
    }
    callTimings.setTotalNanoseconds(java::System::nanoTime() - startTime);
    setLastTimings(callTimings);
}

void ParallelHiddenLineRenderer::processBlocks(
    _AppelRenderGeneration& generation,
    int blockSize,
    int numberOfBlocks,
    long long seed,
    ParallelHiddenLineTimings& callTimings,
    java::ArrayList<_ParallelHiddenLineBlock*>& outResults)
{
    java::ArrayList<int> order;
    for ( int i = 0; i < numberOfBlocks; i++ ) {
        order.add(i);
        outResults.add(0);
    }
    if ( seed != 0 ) {
        java::Random random(seed);
        for ( int i = numberOfBlocks - 1; i > 0; i-- ) {
            int j = random.nextInt(i + 1);
            int swap = order.get(i);
            order.get(i) = order.get(j);
            order.get(j) = swap;
        }
    }
    java::ConcurrentLinkedQueue<int> pendingBlocks(order);
    java::AtomicBoolean cancelled(false);
    int numberOfWorkers = numberOfThreads < numberOfBlocks ?
        numberOfThreads : numberOfBlocks;
    bool failed = false;
    java::String failure;
    long long startTime = java::System::nanoTime();

    // It returns when no worker runs, even after a failure: none may be reading
    // the generation or the caches when they are released
    try {
        java::IntStream::range(0, numberOfWorkers).parallel().forEach([&](int) {
            processPendingBlocks(generation, pendingBlocks, outResults, blockSize, cancelled);
        });
    }
    catch ( const java::Throwable& e ) {
        failed = true;
        failure = java::String("Parallel hidden line rendering failed: ").concat(e.getMessage().c_str());
    }
    catch ( ... ) {
        failed = true;
        failure = "Parallel hidden line rendering failed: unknown exception";
    }
    callTimings.setEdgeProcessingNanoseconds(
        java::System::nanoTime() - startTime);
    callTimings.setNumberOfBlocks(numberOfBlocks);
    callTimings.setNumberOfWorkers(numberOfWorkers);

    if ( failed ) {
        Logger::reportMessage("ParallelHiddenLineRenderer", Logger::ERROR,
            "executeAppelAlgorithm", failure.c_str());
        throw java::IllegalStateException(failure);
    }
    for ( int i = 0; i < numberOfBlocks; i++ ) {
        if ( outResults.get(i) == 0 ) {
            throw java::IllegalStateException(
                "Parallel hidden line rendering finished with pending blocks");
        }
    }
}
