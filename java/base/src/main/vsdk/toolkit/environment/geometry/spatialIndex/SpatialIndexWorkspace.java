package vsdk.toolkit.environment.geometry.spatialIndex;

import java.util.function.Supplier;

import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.BinnedSahTraversalWorkspace;

/**
Per-query scratch of a `SpatialIndex`: the traversal counters, the
traversal stacks of the hierarchies (`BinnedSahSpatialIndex`) and, for
indexes whose cells may list one primitive several times (grids), a mailbox
that records the last query that tested each primitive.

Caller-owned and reusable: one workspace per worker, never shared between
concurrent queries. The counters accumulate over the queries until the
caller reads and clears them; nothing static is written (the counters of all
workers are merged by the caller).

The query counter is an unsigned 32 bit value in cpp; here an `int` that
wraps the same way (only equality is used on it).

In Java it also keeps the objects that the queries by ranges, and their
callers, have as locals in cpp: the holders of the values passed by reference,
the leaf visitor and the test objects (`scratch`). So a query can not start
another one with the same workspace before it ends.
*/
public final class SpatialIndexWorkspace {
    private long nodeVisits;
    private long primitiveTests;
    /// OWN: part of this object; released with it.
    private final int[] lastQueryByPrimitive;
    private final int numberOfPrimitives;
    private int queryCount;
    private final BinnedSahTraversalWorkspace traversal;
    // Java only: locals of the queries in cpp
    private final double[] bestT = new double[1];
    private final int[] position = new int[1];
    private final long[] queryNodeVisits = new long[1];
    private final long[] queryEntryTests = new long[1];
    private final _BinnedSahRangeVisitor rangeVisitor = new _BinnedSahRangeVisitor();
    private Object[] scratchObjects = new Object[0];

    /** `SpatialIndexWorkspace(0)` (cpp default argument) */
    public SpatialIndexWorkspace()
    {
        this(0);
    }

    /**
    @param inNumberOfPrimitives size of the mailbox: the number of primitives
    of the index, or zero when the index does not use one
    */
    public SpatialIndexWorkspace(int inNumberOfPrimitives)
    {
        nodeVisits = 0;
        primitiveTests = 0;
        numberOfPrimitives = inNumberOfPrimitives > 0 ? inNumberOfPrimitives : 0;
        queryCount = 0;
        traversal = new BinnedSahTraversalWorkspace();
        if ( numberOfPrimitives > 0 ) {
            lastQueryByPrimitive = new int[numberOfPrimitives];
            for ( int i = 0; i < numberOfPrimitives; i++ ) {
                lastQueryByPrimitive[i] = 0;
            }
        }
        else {
            lastQueryByPrimitive = null;
        }
    }

    public long getNodeVisits()
    {
        return nodeVisits;
    }

    public long getPrimitiveTests()
    {
        return primitiveTests;
    }

    public void addNodeVisits(long count)
    {
        nodeVisits += count;
    }

    public void addPrimitiveTests(long count)
    {
        primitiveTests += count;
    }

    public void clearCounters()
    {
        nodeVisits = 0;
        primitiveTests = 0;
    }

    /** @return the traversal stacks of the hierarchy queries */
    public BinnedSahTraversalWorkspace getTraversal()
    {
        return traversal;
    }

    /** Java only: one-element holder of the best parameter of a query */
    public double[] getBestT()
    {
        return bestT;
    }

    /** Java only: one-element holder of the position of the hit of a query */
    public int[] getPosition()
    {
        return position;
    }

    /** Java only: one-element node visit counter of a query, set to zero */
    long[] clearedNodeVisits()
    {
        queryNodeVisits[0] = 0;
        return queryNodeVisits;
    }

    /** Java only: one-element leaf entry counter of a query, set to zero */
    long[] clearedEntryTests()
    {
        queryEntryTests[0] = 0;
        return queryEntryTests;
    }

    /** Java only: the leaf visitor of the query by ranges */
    _BinnedSahRangeVisitor rangeVisitor()
    {
        return rangeVisitor;
    }

    /**
    Java only: the object of a class that the thread reuses in its queries
    (a ray test, for example), where cpp has a local.
    @param type class of the object, its key: one per class
    @param constructor makes it, on the first call
    */
    public <T> T scratch(Class<T> type, Supplier<T> constructor)
    {
        for ( Object object : scratchObjects ) {
            if ( object.getClass() == type ) {
                return type.cast(object);
            }
        }
        final T created = constructor.get();
        final Object[] extended = new Object[scratchObjects.length + 1];
        System.arraycopy(scratchObjects, 0, extended, 0, scratchObjects.length);
        extended[scratchObjects.length] = created;
        scratchObjects = extended;
        return created;
    }

    public int getNumberOfPrimitives()
    {
        return numberOfPrimitives;
    }

    /** Starts a query that uses the mailbox */
    public void beginMailboxQuery()
    {
        queryCount++;
        if ( queryCount == 0 ) {
            // The counter wrapped: clear the mailbox, so that no primitive appears
            // as already reached by this query, and skip the value 0 it holds
            for ( int i = 0; i < numberOfPrimitives; i++ ) {
                lastQueryByPrimitive[i] = 0;
            }
            queryCount = 1;
        }
    }

    /**
    Records that the current query reaches a primitive; returns false when
    the query had already reached it (the primitive is then not tested
    again). Valid after beginMailboxQuery, for primitives below the mailbox
    size.
    */
    public boolean firstVisit(int primitive)
    {
        if ( lastQueryByPrimitive[primitive] == queryCount ) {
            return false;
        }
        lastQueryByPrimitive[primitive] = queryCount;
        return true;
    }
}
