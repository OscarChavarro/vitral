package vsdk.toolkit.render.hiddenLine;

/**
Elapsed times and work sizes of the last call of a
`ParallelHiddenLineRenderer`, for measuring where the time of a rendering
goes. Times are in nanoseconds of the clock of the platform.
*/
public class ParallelHiddenLineTimings
{
    private long preparationNanoseconds;
    private long transferNanoseconds;
    private long edgeProcessingNanoseconds;
    private long mergeNanoseconds;
    private long freeLinesNanoseconds;
    private long totalNanoseconds;
    private int numberOfEdges;
    private int numberOfBlocks;
    private int numberOfWorkers;

    public ParallelHiddenLineTimings()
    {
        clear();
    }

    public final void clear()
    {
        preparationNanoseconds = 0;
        transferNanoseconds = 0;
        edgeProcessingNanoseconds = 0;
        mergeNanoseconds = 0;
        freeLinesNanoseconds = 0;
        totalNanoseconds = 0;
        numberOfEdges = 0;
        numberOfBlocks = 0;
        numberOfWorkers = 0;
    }

    /**
    @return time to build the edge and contour caches and the
    visibility-query caches of the solids
    */
    public long getPreparationNanoseconds()
    {
        return preparationNanoseconds;
    }

    public void setPreparationNanoseconds(long value)
    {
        preparationNanoseconds = value;
    }

    /**
    @return time to start the workers and give them the scene (only where
    workers do not share the memory of the caller, as TypeScript ones; 0
    otherwise)
    */
    public long getTransferNanoseconds()
    {
        return transferNanoseconds;
    }

    public void setTransferNanoseconds(long value)
    {
        transferNanoseconds = value;
    }

    /** @return time from the first block taken to the last one finished */
    public long getEdgeProcessingNanoseconds()
    {
        return edgeProcessingNanoseconds;
    }

    public void setEdgeProcessingNanoseconds(long value)
    {
        edgeProcessingNanoseconds = value;
    }

    /** @return time to append the results of the blocks, in order */
    public long getMergeNanoseconds()
    {
        return mergeNanoseconds;
    }

    public void setMergeNanoseconds(long value)
    {
        mergeNanoseconds = value;
    }

    /** @return time to process the free lines (0 without them) */
    public long getFreeLinesNanoseconds()
    {
        return freeLinesNanoseconds;
    }

    public void setFreeLinesNanoseconds(long value)
    {
        freeLinesNanoseconds = value;
    }

    /** @return time of the whole call */
    public long getTotalNanoseconds()
    {
        return totalNanoseconds;
    }

    public void setTotalNanoseconds(long value)
    {
        totalNanoseconds = value;
    }

    /** @return edges of the solids processed */
    public int getNumberOfEdges()
    {
        return numberOfEdges;
    }

    public void setNumberOfEdges(int value)
    {
        numberOfEdges = value;
    }

    /** @return blocks the edges were divided in (0: processed by the caller) */
    public int getNumberOfBlocks()
    {
        return numberOfBlocks;
    }

    public void setNumberOfBlocks(int value)
    {
        numberOfBlocks = value;
    }

    /** @return workers that processed blocks (0: processed by the caller) */
    public int getNumberOfWorkers()
    {
        return numberOfWorkers;
    }

    public void setNumberOfWorkers(int value)
    {
        numberOfWorkers = value;
    }

    @Override
    public String toString()
    {
        return String.format(
            "edges %d, blocks %d, workers %d: preparation %.3f ms, " +
            "transfer %.3f ms, edges %.3f ms, merge %.3f ms, " +
            "free lines %.3f ms, total %.3f ms",
            numberOfEdges, numberOfBlocks, numberOfWorkers,
            preparationNanoseconds / 1.0e6, transferNanoseconds / 1.0e6,
            edgeProcessingNanoseconds / 1.0e6, mergeNanoseconds / 1.0e6,
            freeLinesNanoseconds / 1.0e6, totalNanoseconds / 1.0e6);
    }
}
