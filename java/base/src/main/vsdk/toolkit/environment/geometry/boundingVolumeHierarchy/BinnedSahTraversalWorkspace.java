package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import vsdk.toolkit.mathCore.statistics.RaytraceCounters;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
Scratch of the `BinnedSahHierarchy` traversals of one thread: a node stack
and a distance stack of `BinnedSahHierarchy.STACK_SIZE` entries, and the
slab of the ray, for each nesting level of a query (a traversal over the
instances of a scene calls the traversal over the meshes of a group, which
calls the traversal over the triangles of a mesh).

Caller-owned and reusable: one workspace per thread, never shared between
concurrent queries, so the hierarchies are only read by their queries. A
query without a workspace creates a temporary one (cold callers only).

In Java the storage of a level is allocated by its first use, so that a
temporary workspace costs what the stacks of one traversal cost; the
workspace also keeps the objects the traversal reuses where cpp uses locals
(the holders of the counters and the visitor adapters).
*/
public final class BinnedSahTraversalWorkspace {
    /** Level of a traversal over the instances of a scene */
    public static final int INSTANCE_LEVEL = 0;
    /** Level of a traversal over the meshes of a group */
    public static final int MESH_LEVEL = 1;
    /** Level of a traversal over the triangles of a mesh */
    public static final int TRIANGLE_LEVEL = 2;
    /** Number of levels */
    public static final int LEVELS = 3;

    private final int[][] nodeStacks;
    private final double[][] distanceStacks;
    private final BinnedSahHierarchy.RaySlab[] slabs;
    // Java only: holders and adapters of the traversal (cpp: locals)
    private final long[][] nodeVisits;
    private final long[][] entryTests;
    private final _BinnedSahNeverStoppingVisitor[] neverStoppingVisitors;
    private final _BinnedSahStoppingVisitor[] stoppingVisitors;
    private final _BinnedSahInstanceAdapter[] instanceAdapters;
    /// BORROW: counters of the `RayQueryWorkspace` that holds this object, may be null.
    private final RaytraceCounters statisticsRef;

    /** A workspace whose traversals report to `RaytraceStatistics` (a
    temporary one, or one kept by a `SpatialIndexWorkspace`) */
    public BinnedSahTraversalWorkspace()
    {
        this(null);
    }

    /**
    @param inStatisticsRef counters the traversals report to (those of the
    owning `RayQueryWorkspace`), or null for `RaytraceStatistics`
    */
    /// BORROW: `inStatisticsRef`: kept in attribute `statisticsRef` (see its owner).
    public BinnedSahTraversalWorkspace(RaytraceCounters inStatisticsRef)
    {
        statisticsRef = inStatisticsRef;
        nodeStacks = new int[LEVELS][];
        distanceStacks = new double[LEVELS][];
        slabs = new BinnedSahHierarchy.RaySlab[LEVELS];
        nodeVisits = new long[LEVELS][];
        entryTests = new long[LEVELS][];
        neverStoppingVisitors = new _BinnedSahNeverStoppingVisitor[LEVELS];
        stoppingVisitors = new _BinnedSahStoppingVisitor[LEVELS];
        instanceAdapters = new _BinnedSahInstanceAdapter[LEVELS];
    }

    /** @return counters of the traversals, or null for `RaytraceStatistics` */
    /// BORROW (return): attribute `statisticsRef`.
    public RaytraceCounters getStatistics()
    {
        return statisticsRef;
    }

    /** @return the node stack of a level (`STACK_SIZE` entries) */
    /// BORROW (return): element of `nodeStacks`.
    public int[] getNodeStack(int level)
    {
        if ( nodeStacks[level] == null ) {
            nodeStacks[level] = new int[BinnedSahHierarchy.STACK_SIZE];
        }
        return nodeStacks[level];
    }

    /** @return the distance stack of a level (`STACK_SIZE` entries) */
    /// BORROW (return): element of `distanceStacks`.
    public double[] getDistanceStack(int level)
    {
        if ( distanceStacks[level] == null ) {
            distanceStacks[level] = new double[BinnedSahHierarchy.STACK_SIZE];
        }
        return distanceStacks[level];
    }

    /** @return the slab of a level, set to the given ray */
    public BinnedSahHierarchy.RaySlab getRaySlab(int level, Ray ray)
    {
        if ( slabs[level] == null ) {
            slabs[level] = new BinnedSahHierarchy.RaySlab();
        }
        slabs[level].set(ray);
        return slabs[level];
    }

    /** One-element node visit counter of a level, set to zero */
    long[] clearedNodeVisits(int level)
    {
        if ( nodeVisits[level] == null ) {
            nodeVisits[level] = new long[1];
        }
        nodeVisits[level][0] = 0;
        return nodeVisits[level];
    }

    /** One-element leaf entry counter of a level, set to zero */
    long[] clearedEntryTests(int level)
    {
        if ( entryTests[level] == null ) {
            entryTests[level] = new long[1];
        }
        entryTests[level][0] = 0;
        return entryTests[level];
    }

    /** The adapter of a closest hit visitor of a level, set to it */
    _BinnedSahNeverStoppingVisitor neverStoppingVisitor(int level, BinnedSahLeafVisitor visitor)
    {
        if ( neverStoppingVisitors[level] == null ) {
            neverStoppingVisitors[level] = new _BinnedSahNeverStoppingVisitor();
        }
        neverStoppingVisitors[level].setVisitor(visitor);
        return neverStoppingVisitors[level];
    }

    /** The adapter of a visitor of a level that may stop, set to it */
    _BinnedSahStoppingVisitor stoppingVisitor(int level, BinnedSahStoppingLeafVisitor visitor)
    {
        if ( stoppingVisitors[level] == null ) {
            stoppingVisitors[level] = new _BinnedSahStoppingVisitor();
        }
        stoppingVisitors[level].setVisitor(visitor);
        return stoppingVisitors[level];
    }

    /** The instance adapter of a level, set to a query */
    _BinnedSahInstanceAdapter instanceAdapter(int level,
        BinnedSahInstanceHierarchy owner,
        Ray worldRay,
        BinnedSahInstanceVisitor visitor)
    {
        if ( instanceAdapters[level] == null ) {
            instanceAdapters[level] = new _BinnedSahInstanceAdapter();
        }
        instanceAdapters[level].set(owner, worldRay, visitor);
        return instanceAdapters[level];
    }
}
