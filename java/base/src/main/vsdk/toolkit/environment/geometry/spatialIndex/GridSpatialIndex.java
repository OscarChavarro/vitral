//= References:                                                             =
//= [SNYD1987] Snyder, John M. and Barr, Alan H. "Ray Tracing Complex       =
//=     Models Containing Surface Tessellations". SIGGRAPH '87, Computer    =
//=     Graphics 21(4), 1987, pp. 119-128.                                  =
//=     PDF: doc/references/[SNYD1987]_*.pdf                                =

package vsdk.toolkit.environment.geometry.spatialIndex;

import vsdk.toolkit.common.Entity;
import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.environment.geometry.element.Ray;

/**
`SpatialIndex` over a hierarchy of uniform grids ([SNYD1987]), built from a
`SpatialGroupTree` as RenderPark builds its voxel grid from the scene
geometry:
- a grid over a group has floor(count^(1/3) + 1) cells along each axis,
  count being the number of primitives below the group, and covers the box
  of the group enlarged by DELTA_BOUND_FACTOR of its size;
- a member group whose box fits in one cell becomes a single item of the
  grid: a sub grid over it when it holds MINIMUM_ITEMS_FOR_SUB_GRID
  primitives or more, otherwise the group itself, whose members are tested
  in order behind a test of its box;
- a member group that does not fit in a cell is replaced by its members,
  and a primitive member is an item of its own;
- every item is listed in each cell its box, enlarged as the grid box, overlaps.

A query walks the cells the ray crosses in order and tests the items of
each cell in list order, each item once per query (the workspace mailbox, of
`getWorkspaceSize()` entries, one per item). The traversal ends after the
first cell entered beyond the parameter of the accepted hit.

ANY_HIT follows RenderPark's grid too: a group item ends at its first
accepted hit, and the traversal goes on, with the interval shortened to the
accepted hit, until it leaves the cells before it; the blocker returned is
the one RenderPark's grid returns, not necessarily the first accepted one.

Traversal arithmetic is in double precision and prunes only; the test of the
caller decides every hit and receives the query's minimum parameter.

Correspondence with [SNYD1987]:
- section 3.1: a grid is a box divided in cells, each non-empty cell with
  the list of the objects inside it; section 3.2: lists and grids nest, a
  grid or list being an object of another one (here a sub grid or a group
  item);
- Figure 6 (generic object engrid): an item goes to every cell its box
  overlaps. The clipping of a primitive's box to each cell (Figure 7) is not
  done;
- Figures 9 and 10 (ray / 3D grid): the cell walk, with the parameters of
  the next boundary along each axis and their increments, stepping along the
  smallest; double precision, as the paper's implementation (section 5.2);
- Figure 11 (an object in several cells): the paper accepts a hit only if it
  lies inside the current cell; here the walk instead goes on until it
  enters a cell beyond the closest hit, which gives the same closest hit;
- not in the paper: the resolution floor(count^(1/3) + 1) (the paper's
  modeller chooses the divisions; this one is RenderPark's); the cell list
  box flags and the ray box cull of Figures 12 and 13 are not done.

Shared, read-only after construction: the index keeps its own copy of the
tree data it needs, and a query writes only to the workspace and the test
it is given.

The cpp query steps are templates over the exact test type
(`GridSpatialIndex.txx`, `queryWith<Test>`); here they are generic methods
over `T extends PrimitiveRayTest`, with the same traversal (the JIT, not the
compiler, decides about inlining the test).
*/
public final class GridSpatialIndex extends SpatialIndex {
    public static final int MINIMUM_ITEMS_FOR_SUB_GRID = 10;
    public static final double DELTA_BOUND_FACTOR = 1e-4;

    private static final int PRIMITIVE_ITEM = 0;
    private static final int GROUP_ITEM = 1;
    private static final int GRID_ITEM = 2;

    // Smallest cell size and direction component the traversal divides by, and
    // the smallest enlargement of a box side (RenderPark's EPSILON)
    private static final double EPSILON = 1e-6;

    // Relative tolerance of the far end in a box/segment clip
    private static final double TOLERANCE_SCALE = 1.0 + 1e-6;

    // Parameter of the next cell boundary along an axis the ray does not cross
    private static final double NO_BOUNDARY = 1e300;

    private final int numberOfPrimitives;
    // Allocator of the frozen arrays below
    /// BORROW: allocator of the caller or the shared `HeapArrayAllocator`; must outlive this
    /// object.
    private final ArrayAllocator arrayAllocatorRef;

    // Items, dense ids: kind and the primitive, group or grid they refer to
    private final int[] itemKind;
    private final int[] itemReference;

    // Grids: padded box (6 values), cells per axis, cell size (3 values),
    // first entry of the grid in cellStart (cells + 1 entries per grid)
    private final double[] gridBoxes;
    private final int[] gridResolution;
    private final double[] gridCellSizes;
    private final int[] gridFirstCell;
    private final int[] cellStart;
    private final int[] cellItems;

    // Groups used as items: padded box (6 values), bounded flag, members
    // (as in SpatialGroupTree.getMember) from groupFirstMember
    private final double[] groupBoxes;
    private final byte[] groupBounded;  // 1 when the group has a box (cpp char)
    private final int[] groupFirstMember;
    private final int[] groupMembers;

    /**
    @param tree the groups and the primitive boxes, unpadded (the index
    pads them by DELTA_BOUND_FACTOR); its root group must have a box, and
    only the primitives that are members of a group are indexed
    */
    public GridSpatialIndex(SpatialGroupTree tree)
    {
        this(tree, HeapArrayAllocator.getInstance());
    }

    /**
    The index with its arrays allocated by the given allocator.
    @param tree as in `GridSpatialIndex(tree)`
    @param inArrayAllocatorRef allocator of the frozen arrays
    */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef` (see its owner).
    public GridSpatialIndex(SpatialGroupTree tree, ArrayAllocator inArrayAllocatorRef)
    {
        arrayAllocatorRef = inArrayAllocatorRef;
        numberOfPrimitives = tree.getNumberOfPrimitives();
        _GridSpatialIndexBuild build = new _GridSpatialIndexBuild();
        for ( int g = 0; g < tree.getNumberOfGroups(); g++ ) {
            double[] box = new double[6];
            for ( int k = 0; k < 6; k++ ) {
                box[k] = tree.getGroupBox(g, k);
            }
            double[] padded = new double[6];
            enlargedBox(box, padded);
            for ( int k = 0; k < 6; k++ ) {
                build.getGroupBoxes().add(padded[k]);
            }
            build.getGroupBounded().add(tree.isBounded(g));
            build.getGroupFirstMember().add(build.getGroupMembers().size());
            for ( int i = 0; i < tree.getNumberOfMembers(g); i++ ) {
                build.getGroupMembers().add(tree.getMember(g, i));
            }
        }
        build.getGroupFirstMember().add(build.getGroupMembers().size());

        buildGrid(build, tree, 0);

        // Frozen: the queries only read primitive arrays
        itemKind = toIntArray(arrayAllocatorRef, build.getItemKind());
        itemReference = toIntArray(arrayAllocatorRef, build.getItemReference());
        gridBoxes = toDoubleArray(arrayAllocatorRef, build.getGridBoxes());
        gridResolution = toIntArray(arrayAllocatorRef, build.getGridResolution());
        gridCellSizes = toDoubleArray(arrayAllocatorRef, build.getGridCellSizes());
        gridFirstCell = toIntArray(arrayAllocatorRef, build.getGridFirstCell());
        cellStart = toIntArray(arrayAllocatorRef, build.getCellStart());
        cellItems = toIntArray(arrayAllocatorRef, build.getCellItems());
        groupBoxes = toDoubleArray(arrayAllocatorRef, build.getGroupBoxes());
        groupBounded = toUint8Array(arrayAllocatorRef, build.getGroupBounded());
        groupFirstMember = toIntArray(arrayAllocatorRef, build.getGroupFirstMember());
        groupMembers = toIntArray(arrayAllocatorRef, build.getGroupMembers());
    }

    /// BORROW: `allocatorRef`: valid during the call.
    private static int[] toIntArray(ArrayAllocator allocatorRef, ArrayList<Integer> values)
    {
        int[] array = allocatorRef.allocateInt32(values.size());
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = values.get(i);
        }
        return array;
    }

    /// BORROW: `allocatorRef`: valid during the call.
    private static double[] toDoubleArray(ArrayAllocator allocatorRef, ArrayList<Double> values)
    {
        double[] array = allocatorRef.allocateFloat64(values.size());
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = values.get(i);
        }
        return array;
    }

    /// BORROW: `allocatorRef`: valid during the call.
    private static byte[] toUint8Array(ArrayAllocator allocatorRef, ArrayList<Boolean> values)
    {
        byte[] array = allocatorRef.allocateUint8(values.size());
        for ( int i = 0; i < array.length; i++ ) {
            array[i] = (byte)(values.get(i) ? 1 : 0);
        }
        return array;
    }

    private static double component(Vector3Dd v, int k)
    {
        return k == 0 ? v.x() : (k == 1 ? v.y() : v.z());
    }

    /// BORROW: `boxRef`, `pRef`: valid during the call.
    private static boolean outOfBox(double[] boxRef, double[] pRef)
    {
        for ( int k = 0; k < 3; k++ ) {
            if ( pRef[k] < boxRef[k] || pRef[k] > boxRef[3 + k] ) {
                return true;
            }
        }
        return false;
    }

    /**
    The box enlarged on each side by DELTA_BOUND_FACTOR of its size along that
    axis, and by at least EPSILON
    */
    /// BORROW: `boxRef`, `outRef`: valid during the call.
    private static void enlargedBox(double[] boxRef, double[] outRef)
    {
        for ( int k = 0; k < 3; k++ ) {
            double delta = (boxRef[3 + k] - boxRef[k]) * DELTA_BOUND_FACTOR;
            if ( delta < EPSILON ) {
                delta = EPSILON;
            }
            outRef[k] = boxRef[k] - delta;
            outRef[3 + k] = boxRef[3 + k] + delta;
        }
    }

    /** Index of the cell holding coordinate p along one axis, clamped to the grid */
    private static int cellCoordinate(double p, double lo, double size, int resolution)
    {
        int v = size < EPSILON ? 0 : (int)((p - lo) / size);
        if ( v < 0 ) {
            v = 0;
        }
        if ( v >= resolution ) {
            v = resolution - 1;
        }
        return v;
    }

    private static int newItem(_GridSpatialIndexBuild build, int kind, int reference)
    {
        build.getItemKind().add(kind);
        build.getItemReference().add(reference);
        return build.getItemKind().size() - 1;
    }

    private static double[] primitiveBox(SpatialGroupTree tree, int member)
    {
        double[] box = new double[6];
        for ( int k = 0; k < 6; k++ ) {
            box[k] = tree.getPrimitiveBoxes().get(6 * member + k);
        }
        return box;
    }

    /**
    Builds the grid over a group (and, recursively, its sub grids) and returns
    its id
    */
    private static int buildGrid(_GridSpatialIndexBuild build, SpatialGroupTree tree, int group)
    {
        final int grid = build.getGridResolution().size();
        final int count = tree.getPrimitiveCount(group);
        final int resolution = (int)(Math.floor(Math.pow((double)count, 0.33333) + 1.0));

        for ( int k = 0; k < 6; k++ ) {
            build.getGridBoxes().add(build.getGroupBoxes().get(6 * group + k));
        }
        build.getGridResolution().add(resolution);
        for ( int k = 0; k < 3; k++ ) {
            build.getGridCellSizes().add((build.getGridBoxes().get(6 * grid + 3 + k) - build.getGridBoxes().get(6 * grid + k)) / resolution);
        }
        build.getGridFirstCell().add(0);

        final int numberOfCells = resolution * resolution * resolution;
        /// OWN: used only in this method; released at its end.
        @SuppressWarnings("unchecked")
        ArrayList<Integer>[] cells = (ArrayList<Integer>[])new ArrayList[numberOfCells];
        for ( int c = 0; c < numberOfCells; c++ ) {
            cells[c] = null;
        }

        if ( resolution == 1 ) {
            insert(build, tree, grid, cells, group);
        }
        else {
            // The group of a grid never fits in one of its cells (unless its box
            // is degenerate, where this avoids an endless recursion)
            for ( int i = 0; i < tree.getNumberOfMembers(group); i++ ) {
                final int member = tree.getMember(group, i);
                if ( SpatialGroupTree.isGroupMember(member) ) {
                    insert(build, tree, grid, cells, SpatialGroupTree.memberGroup(member));
                }
                else {
                    insertItem(build, grid, cells, newItem(build, PRIMITIVE_ITEM, member), primitiveBox(tree, member));
                }
            }
        }

        build.getGridFirstCell().set(grid, build.getCellStart().size());
        for ( int c = 0; c < numberOfCells; c++ ) {
            build.getCellStart().add(build.getCellItems().size());
            if ( cells[c] != null ) {
                for ( int i = 0; i < cells[c].size(); i++ ) {
                    build.getCellItems().add(cells[c].get(i));
                }
                cells[c] = null;
            }
        }
        build.getCellStart().add(build.getCellItems().size());
        return grid;
    }

    private static boolean fitsInCell(_GridSpatialIndexBuild build, SpatialGroupTree tree, int grid, int group)
    {
        if ( !tree.isBounded(group) ) {
            return false;
        }
        for ( int k = 0; k < 3; k++ ) {
            if ( tree.getGroupBox(group, 3 + k) - tree.getGroupBox(group, k) > build.getGridCellSizes().get(3 * grid + k) ) {
                return false;
            }
        }
        return true;
    }

    /**
    Puts a member group into a grid: as one item when it fits in a cell (a sub
    grid when it is large enough), otherwise member by member
    */
    /// BORROW: `cellsRef`: valid during the call.
    private static void insert(_GridSpatialIndexBuild build, SpatialGroupTree tree, int grid, ArrayList<Integer>[] cellsRef, int group)
    {
        if ( fitsInCell(build, tree, grid, group) ) {
            if ( tree.getPrimitiveCount(group) >= MINIMUM_ITEMS_FOR_SUB_GRID ) {
                final int subGrid = buildGrid(build, tree, group);
                double[] box = new double[6];
                for ( int k = 0; k < 6; k++ ) {
                    box[k] = build.getGridBoxes().get(6 * subGrid + k);
                }
                insertItem(build, grid, cellsRef, newItem(build, GRID_ITEM, subGrid), box);
            }
            else {
                double[] box = new double[6];
                for ( int k = 0; k < 6; k++ ) {
                    box[k] = tree.getGroupBox(group, k);
                }
                insertItem(build, grid, cellsRef, newItem(build, GROUP_ITEM, group), box);
            }
            return;
        }

        for ( int i = 0; i < tree.getNumberOfMembers(group); i++ ) {
            final int member = tree.getMember(group, i);
            if ( SpatialGroupTree.isGroupMember(member) ) {
                insert(build, tree, grid, cellsRef, SpatialGroupTree.memberGroup(member));
            }
            else {
                insertItem(build, grid, cellsRef, newItem(build, PRIMITIVE_ITEM, member), primitiveBox(tree, member));
            }
        }
    }

    /** Lists an item in every cell its enlarged box overlaps */
    /// BORROW: `cellsRef`, `boxRef`: valid during the call.
    private static void insertItem(_GridSpatialIndexBuild build, int grid, ArrayList<Integer>[] cellsRef, int item, double[] boxRef)
    {
        double[] padded = new double[6];
        enlargedBox(boxRef, padded);
        final int resolution = build.getGridResolution().get(grid);
        int[] lo = new int[3];
        int[] hi = new int[3];
        for ( int k = 0; k < 3; k++ ) {
            lo[k] = cellCoordinate(padded[k], build.getGridBoxes().get(6 * grid + k), build.getGridCellSizes().get(3 * grid + k), resolution);
            hi[k] = cellCoordinate(padded[3 + k], build.getGridBoxes().get(6 * grid + k), build.getGridCellSizes().get(3 * grid + k), resolution);
        }
        for ( int a = lo[0]; a <= hi[0]; a++ ) {
            for ( int b = lo[1]; b <= hi[1]; b++ ) {
                for ( int c = lo[2]; c <= hi[2]; c++ ) {
                    final int cell = (a * resolution + b) * resolution + c;
                    if ( cellsRef[cell] == null ) {
                        cellsRef[cell] = new ArrayList<>();
                    }
                    cellsRef[cell].add(item);
                }
            }
        }
    }

    /// BORROW (return): attribute `arrayAllocatorRef`.
    public ArrayAllocator getArrayAllocator()
    {
        return arrayAllocatorRef;
    }

    /**
    Bytes of the index, for memory accounting (`Entity.getSizeInBytes`): its
    frozen arrays and its fixed fields
    @return size in bytes
    */
    public int getSizeInBytes()
    {
        return (itemKind.length + itemReference.length + gridResolution.length +
            gridFirstCell.length + cellStart.length + cellItems.length +
            groupFirstMember.length + groupMembers.length) * Entity.INT_SIZE_IN_BYTES +
            (gridBoxes.length + gridCellSizes.length + groupBoxes.length) * Entity.DOUBLE_SIZE_IN_BYTES +
            groupBounded.length * Entity.BYTE_SIZE_IN_BYTES +
            Entity.INT_SIZE_IN_BYTES + 13 * Entity.POINTER_SIZE_IN_BYTES;
    }

    @Override
    public int getNumberOfPrimitives()
    {
        return numberOfPrimitives;
    }

    @Override
    public int getWorkspaceSize()
    {
        return getNumberOfItems();
    }

    public int getNumberOfGrids()
    {
        return gridResolution.length;
    }

    public int getNumberOfItems()
    {
        return itemKind.length;
    }

    /** Cells per axis of a grid; grid 0 is the top level grid */
    public int getResolution(int grid)
    {
        return gridResolution[grid];
    }

    /**
    Clips the segment [minimumT, maximumT] of the ray to a box, as RenderPark's
    box test does, and gives the parameter where the segment enters it
    @param entryTRef one-element output holder
    */
    /// BORROW: `boxRef`, `entryTRef`: valid during the call.
    private boolean segmentEntry(double[] boxRef, Ray ray, double minimumT, double maximumT, double[] entryTRef)
    {
        double nearT = minimumT;
        double farT = maximumT;
        for ( int k = 0; k < 3; k++ ) {
            final double origin = component(ray.getOrigin(), k);
            final double direction = component(ray.getDirection(), k);
            if ( direction == 0.0 ) {
                if ( origin < boxRef[k] || origin > boxRef[3 + k] ) {
                    return false;
                }
                continue;
            }
            double entry = (boxRef[k] - origin) / direction;
            double exit = (boxRef[3 + k] - origin) / direction;
            if ( entry > exit ) {
                final double swap = entry;
                entry = exit;
                exit = swap;
            }
            if ( exit < nearT ) {
                return false;
            }
            if ( entry > nearT ) {
                nearT = entry;
            }
            if ( exit < farT ) {
                farT = exit;
            }
            if ( !(nearT <= farT * TOLERANCE_SCALE) ) {
                return false;
            }
        }

        if ( nearT == minimumT ) {
            if ( !(farT < maximumT) ) {
                return false;
            }
            entryTRef[0] = farT;
            return true;
        }
        if ( !(nearT < maximumT) ) {
            return false;
        }
        entryTRef[0] = nearT;
        return true;
    }

    /** Six values of a box list from `6 * index` */
    private static double[] boxAt(double[] boxes, int index)
    {
        double[] box = new double[6];
        for ( int k = 0; k < 6; k++ ) {
            box[k] = boxes[6 * index + k];
        }
        return box;
    }

    /** Accumulated state of one query (cpp reference parameters) */
    private static final class QueryState {
        private double bestT;
        private SpatialQueryResult result = new SpatialQueryResult();
        private long tests;
        private final double[] hitT = new double[1];

        double getBestT()
        {
            return bestT;
        }

        void setBestT(double bestT)
        {
            this.bestT = bestT;
        }

        SpatialQueryResult getResult()
        {
            return result;
        }

        void setResult(SpatialQueryResult result)
        {
            this.result = result;
        }

        long getTests()
        {
            return tests;
        }

        void setTests(long tests)
        {
            this.tests = tests;
        }

        double[] getHitT()
        {
            return hitT;
        }
    }

    private <T extends PrimitiveRayTest> boolean testGroup(
        int group,
        Ray ray,
        double minimumT,
        boolean anyHit,
        T test,
        QueryState state)
    {
        if ( groupBounded[group] != 0 ) {
            /// BORROW: result of `GridSpatialIndex.boxAt`; valid in this method.
            final double[] boxRef = boxAt(groupBoxes, group);
            double[] p = new double[3];
            for ( int k = 0; k < 3; k++ ) {
                p[k] = component(ray.getOrigin(), k) + minimumT * component(ray.getDirection(), k);
            }
            double[] entryT = new double[1];
            if ( outOfBox(boxRef, p) && !segmentEntry(boxRef, ray, minimumT, state.getBestT(), entryT) ) {
                return false;
            }
        }

        boolean accepted = false;
        for ( int i = groupFirstMember[group]; i < groupFirstMember[group + 1]; i++ ) {
            final int member = groupMembers[i];
            boolean hit;
            if ( SpatialGroupTree.isGroupMember(member) ) {
                hit = testGroup(SpatialGroupTree.memberGroup(member), ray, minimumT, anyHit, test, state);
            }
            else {
                state.setTests(state.getTests() + 1);
                hit = test.test(member, minimumT, state.getBestT(), state.getHitT());
                if ( hit ) {
                    state.setBestT(state.getHitT()[0]);
                    state.setResult(new SpatialQueryResult(member, state.getHitT()[0]));
                }
            }
            if ( hit ) {
                accepted = true;
                if ( anyHit ) {
                    return true;
                }
            }
        }
        return accepted;
    }

    private <T extends PrimitiveRayTest> boolean testItem(
        int item,
        Ray ray,
        double minimumT,
        boolean anyHit,
        T test,
        SpatialIndexWorkspace workspace,
        QueryState state)
    {
        final int reference = itemReference[item];
        if ( itemKind[item] == PRIMITIVE_ITEM ) {
            state.setTests(state.getTests() + 1);
            if ( test.test(reference, minimumT, state.getBestT(), state.getHitT()) ) {
                state.setBestT(state.getHitT()[0]);
                state.setResult(new SpatialQueryResult(reference, state.getHitT()[0]));
                return true;
            }
            return false;
        }
        if ( itemKind[item] == GROUP_ITEM ) {
            return testGroup(reference, ray, minimumT, anyHit, test, state);
        }
        long[] visits = {0};
        final boolean hit = traverseGrid(reference, ray, minimumT, anyHit, test, workspace, state, visits);
        workspace.addNodeVisits(visits[0]);
        return hit;
    }

    /**
    Walk of one grid, [SNYD1987] Figures 9 and 10: enter the grid, then visit
    the cells the ray crosses in order, stepping each time along the axis whose
    next cell boundary is closest.
    @param visits one-element accumulator
    */
    private <T extends PrimitiveRayTest> boolean traverseGrid(
        int grid,
        Ray ray,
        double minimumT,
        boolean anyHit,
        T test,
        SpatialIndexWorkspace workspace,
        QueryState state,
        long[] visits)
    {
        /// BORROW: result of `GridSpatialIndex.boxAt`; valid in this method.
        final double[] boxRef = boxAt(gridBoxes, grid);
        final int resolution = gridResolution[grid];
        /// BORROW: `get`; valid in this method.
        final double[] cellSizeRef = new double[3];
        for ( int k = 0; k < 3; k++ ) {
            cellSizeRef[k] = gridCellSizes[3 * grid + k];
        }
        final boolean mailbox = workspace.getNumberOfPrimitives() >= getNumberOfItems();

        // Where the ray enters the grid
        double t0 = minimumT;
        double[] p = new double[3];
        for ( int k = 0; k < 3; k++ ) {
            p[k] = component(ray.getOrigin(), k) + t0 * component(ray.getDirection(), k);
        }
        if ( outOfBox(boxRef, p) ) {
            double[] entryT = {t0};
            if ( !segmentEntry(boxRef, ray, minimumT, state.getBestT(), entryT) ) {
                return false;
            }
            t0 = entryT[0];
            for ( int k = 0; k < 3; k++ ) {
                p[k] = component(ray.getOrigin(), k) + t0 * component(ray.getDirection(), k);
            }
        }

        // The cell it enters, and the parameters of the next cell boundaries
        int[] g = new int[3];
        int[] step = new int[3];
        int[] out = new int[3];
        double[] tDelta = new double[3];
        double[] tNext = new double[3];
        for ( int k = 0; k < 3; k++ ) {
            g[k] = cellCoordinate(p[k], boxRef[k], cellSizeRef[k], resolution);
            final double direction = component(ray.getDirection(), k);
            if ( Math.abs(direction) > EPSILON ) {
                if ( direction > 0.0 ) {
                    tDelta[k] = cellSizeRef[k] / direction;
                    tNext[k] = t0 + ((g[k] + 1) * cellSizeRef[k] + boxRef[k] - p[k]) / direction;
                    step[k] = 1;
                    out[k] = resolution;
                }
                else {
                    tDelta[k] = cellSizeRef[k] / -direction;
                    tNext[k] = t0 + (g[k] * cellSizeRef[k] + boxRef[k] - p[k]) / direction;
                    step[k] = -1;
                    out[k] = -1;
                }
            }
            else {
                tDelta[k] = 0.0;
                tNext[k] = NO_BOUNDARY;
                step[k] = 0;
                out[k] = 0;
            }
        }

        final int firstCell = gridFirstCell[grid];
        boolean accepted = false;
        boolean inGrid;
        do {
            visits[0]++;
            final int cell = firstCell + (g[0] * resolution + g[1]) * resolution + g[2];
            for ( int i = cellStart[cell]; i < cellStart[cell + 1]; i++ ) {
                final int item = cellItems[i];
                if ( !mailbox || workspace.firstVisit(item) ) {
                    if ( testItem(item, ray, minimumT, anyHit, test, workspace, state) ) {
                        accepted = true;
                    }
                }
            }

            int k = 2;
            if ( tNext[0] <= tNext[1] && tNext[0] <= tNext[2] ) {
                k = 0;
            }
            else if ( tNext[1] <= tNext[2] ) {
                k = 1;
            }
            g[k] += step[k];
            t0 = tNext[k];
            tNext[k] += tDelta[k];
            inGrid = g[k] != out[k];
        } while ( inGrid && t0 <= state.getBestT() );

        return accepted;
    }

    @Override
    public SpatialQueryResult query(
        Ray ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode mode,
        PrimitiveRayTest test,
        SpatialIndexWorkspace workspace)
    {
        return queryWith(ray, minimumT, maximumT, mode, test, workspace);
    }

    /**
    `query` with the exact test given by its own type: the same traversal
    (cpp `GridSpatialIndex.txx`, a template so that a final test class is
    inlined); `query` is this method for `PrimitiveRayTest`.
    */
    public <T extends PrimitiveRayTest> SpatialQueryResult queryWith(
        Ray ray,
        double minimumT,
        double maximumT,
        SpatialQueryMode mode,
        T test,
        SpatialIndexWorkspace workspace)
    {
        QueryState state = new QueryState();
        if ( getNumberOfItems() == 0 ) {
            return state.getResult();
        }
        if ( workspace.getNumberOfPrimitives() >= getNumberOfItems() ) {
            workspace.beginMailboxQuery();
        }
        state.setBestT(maximumT);
        state.setTests(0);
        long[] visits = {0};
        traverseGrid(0, ray, minimumT, mode == SpatialQueryMode.ANY_HIT, test, workspace, state, visits);
        workspace.addNodeVisits(visits[0]);
        workspace.addPrimitiveTests(state.getTests());
        return state.getResult();
    }

    /** Lists grown by the constructor, frozen into the arrays of the index
    at its end (cpp: the same lists) */
    private static final class _GridSpatialIndexBuild {
        private final ArrayList<Integer> itemKind = new ArrayList<>();
        private final ArrayList<Integer> itemReference = new ArrayList<>();
        private final ArrayList<Double> gridBoxes = new ArrayList<>();
        private final ArrayList<Integer> gridResolution = new ArrayList<>();
        private final ArrayList<Double> gridCellSizes = new ArrayList<>();
        private final ArrayList<Integer> gridFirstCell = new ArrayList<>();
        private final ArrayList<Integer> cellStart = new ArrayList<>();
        private final ArrayList<Integer> cellItems = new ArrayList<>();
        private final ArrayList<Double> groupBoxes = new ArrayList<>();
        private final ArrayList<Boolean> groupBounded = new ArrayList<>();
        private final ArrayList<Integer> groupFirstMember = new ArrayList<>();
        private final ArrayList<Integer> groupMembers = new ArrayList<>();

        ArrayList<Integer> getItemKind()
        {
            return itemKind;
        }

        ArrayList<Integer> getItemReference()
        {
            return itemReference;
        }

        ArrayList<Double> getGridBoxes()
        {
            return gridBoxes;
        }

        ArrayList<Integer> getGridResolution()
        {
            return gridResolution;
        }

        ArrayList<Double> getGridCellSizes()
        {
            return gridCellSizes;
        }

        ArrayList<Integer> getGridFirstCell()
        {
            return gridFirstCell;
        }

        ArrayList<Integer> getCellStart()
        {
            return cellStart;
        }

        ArrayList<Integer> getCellItems()
        {
            return cellItems;
        }

        ArrayList<Double> getGroupBoxes()
        {
            return groupBoxes;
        }

        ArrayList<Boolean> getGroupBounded()
        {
            return groupBounded;
        }

        ArrayList<Integer> getGroupFirstMember()
        {
            return groupFirstMember;
        }

        ArrayList<Integer> getGroupMembers()
        {
            return groupMembers;
        }
    }
}
