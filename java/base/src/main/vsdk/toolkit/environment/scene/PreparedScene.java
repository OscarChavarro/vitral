package vsdk.toolkit.environment.scene;

import java.util.ArrayList;
import java.util.Arrays;

import vsdk.toolkit.environment.geometry.spatialIndex.BinnedSahSpatialIndex;
import vsdk.toolkit.environment.geometry.spatialIndex.GridSpatialIndex;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialGroupTree;
import vsdk.toolkit.environment.geometry.spatialIndex.SpatialIndex;

/**
The geometric side of a scene, baked for ray queries (`SceneRayQuery`) and
independent of the raytracer that asks them: a flat table of primitives and
the spatial index over them.

A primitive is whatever the integrator tests at once: a body of a
`SimpleScene`, a traceable object of a POV scene, a RenderPark patch. Its row
has a type tag (chosen by the integrator), its bounds and the first of its
material indices. A material index is opaque: this class only hands it back,
and each integrator resolves it in its own table. The exact ray test of a
primitive belongs to the integrator too (`PrimitiveRayTest`), with its
arithmetic and tolerances.

The rows hold numbers only, with no pointers, so they can be copied as they
are to a buffer of a compute shader.

Filled with `addPrimitive` and closed with `buildIndex`; from then on it is
only read, by any number of threads. Primitives keep the order in which they
were added, which is the order of the BRUTE_FORCE index.
*/
public final class PreparedScene {
    private double[] bounds; // Six values per primitive
    private boolean[] bounded;
    private int[] types;
    private int[] firstMaterialIndices;
    private int numberOfPrimitives; // Rows used of the arrays above
    private SceneIndexMethod indexMethod;
    /// OWN: part of this object; released with it, or in `PreparedScene.buildGridIndex`,
    /// `PreparedScene.buildIndex`.
    private SpatialIndex index; // Null for BRUTE_FORCE, which needs none
    private int[] unboundedPrimitives; // Out of a VOXEL_GRID: tested first

    private int[] runEnds; // Of the run of primitives of one type that contains each position

    public PreparedScene()
    {
        bounds = new double[0];
        bounded = new boolean[0];
        types = new int[0];
        firstMaterialIndices = new int[0];
        numberOfPrimitives = 0;
        indexMethod = SceneIndexMethod.BRUTE_FORCE;
        index = null;
        unboundedPrimitives = new int[0];
        runEnds = new int[0];
    }

    /**
    @param type tag of the integrator for the kind of primitive
    @param boxRef minimum x, y, z and maximum x, y, z of a box that contains
    every hit the exact test may accept, or null when it is not bounded
    @param firstMaterialIndex material index of the primitive, or the first
    one when it has several
    @return the index of the primitive
    */
    /// BORROW: `boxRef`: valid during the call.
    public int addPrimitive(int type, double[] boxRef, int firstMaterialIndex)
    {
        if ( numberOfPrimitives == types.length ) {
            final int capacity = numberOfPrimitives > 0 ? 2 * numberOfPrimitives : 16;
            bounds = Arrays.copyOf(bounds, 6 * capacity);
            bounded = Arrays.copyOf(bounded, capacity);
            types = Arrays.copyOf(types, capacity);
            firstMaterialIndices = Arrays.copyOf(firstMaterialIndices, capacity);
        }
        for ( int i = 0; i < 6; i++ ) {
            bounds[6 * numberOfPrimitives + i] = boxRef != null ? boxRef[i] : 0.0;
        }
        bounded[numberOfPrimitives] = boxRef != null;
        types[numberOfPrimitives] = type;
        firstMaterialIndices[numberOfPrimitives] = firstMaterialIndex;
        numberOfPrimitives++;
        return numberOfPrimitives - 1;
    }

    /**
    The order in which the primitives lie in the ranges of
    `SceneRayQuery.closestHitInRanges`: that of the leaves of the hierarchy,
    then the unbounded ones; without a hierarchy, the order of the scene.
    Tables that are read by ranges are filled in this order.
    */
    public int getPrimitiveAt(int position)
    {
        if ( indexMethod != SceneIndexMethod.WALD2007_BINNED_SAH ) {
            return position;
        }
        final int[] order = ((BinnedSahSpatialIndex)index).getHierarchy().getPrimitiveOrder();
        final int boundedCount = order.length;
        return position < boundedCount ? order[position] : unboundedPrimitives[position - boundedCount];
    }

    private void collectUnboundedPrimitives()
    {
        int count = 0;
        unboundedPrimitives = new int[numberOfPrimitives];
        for ( int i = 0; i < numberOfPrimitives; i++ ) {
            if ( !isBounded(i) ) {
                unboundedPrimitives[count] = i;
                count++;
            }
        }
        unboundedPrimitives = Arrays.copyOf(unboundedPrimitives, count);
    }

    private void collectRuns()
    {
        final int n = numberOfPrimitives;
        runEnds = new int[n];
        for ( int i = 0; i < n; i++ ) {
            runEnds[i] = n;
        }
        for ( int i = n - 2; i >= 0; i-- ) {
            final boolean sameType = getType(getPrimitiveAt(i)) == getType(getPrimitiveAt(i + 1));
            runEnds[i] = sameType ? runEnds[i + 1] : i + 1;
        }
    }

    /** The bounds as the list that the constructors of the indexes read */
    private ArrayList<Double> boundsAsList()
    {
        final ArrayList<Double> list = new ArrayList<>(6 * numberOfPrimitives);
        for ( int i = 0; i < 6 * numberOfPrimitives; i++ ) {
            list.add(bounds[i]);
        }
        return list;
    }

    /** Builds the index that prunes the queries; call it once, at the end */
    public void buildIndex(SceneIndexMethod method)
    {
        index = null;
        indexMethod = method;
        collectUnboundedPrimitives();
        if ( method == SceneIndexMethod.BRUTE_FORCE ) {
            collectRuns();
            return;
        }
        if ( method == SceneIndexMethod.WALD2007_BINNED_SAH ) {
            final ArrayList<Integer> unbounded = new ArrayList<>(unboundedPrimitives.length);
            for ( int primitive : unboundedPrimitives ) {
                unbounded.add(primitive);
            }
            index = new BinnedSahSpatialIndex(boundsAsList(), unbounded);
            collectRuns();
            return;
        }

        // One group with all the bounded primitives
        final double[] box = {0, 0, 0, 0, 0, 0};
        boolean empty = true;
        for ( int i = 0; i < numberOfPrimitives; i++ ) {
            for ( int k = 0; isBounded(i) && k < 6; k++ ) {
                final double value = bounds[6 * i + k];
                if ( empty || (k < 3 ? value < box[k] : value > box[k]) ) {
                    box[k] = value;
                }
            }
            empty = empty && !isBounded(i);
        }
        final SpatialGroupTree groups = new SpatialGroupTree(boundsAsList(), box);
        for ( int i = 0; i < numberOfPrimitives; i++ ) {
            if ( isBounded(i) ) {
                groups.addPrimitive(0, i);
            }
        }
        index = new GridSpatialIndex(groups);
        collectRuns();
    }

    /**
    Builds a VOXEL_GRID that follows the groups of a scene hierarchy. The tree
    has its own boxes of the primitives, with the same indices; the primitives
    that are not in it are not found.
    */
    public void buildGridIndex(SpatialGroupTree groups)
    {
        indexMethod = SceneIndexMethod.VOXEL_GRID;
        collectUnboundedPrimitives();
        index = new GridSpatialIndex(groups);
        collectRuns();
    }

    public int getNumberOfPrimitives()
    {
        return numberOfPrimitives;
    }

    public int getType(int primitive)
    {
        return types[primitive];
    }

    public int getFirstMaterialIndex(int primitive)
    {
        return firstMaterialIndices[primitive];
    }

    public boolean isBounded(int primitive)
    {
        return bounded[primitive];
    }

    /** @return a copy of the six values of the box; zeros when it is not bounded */
    /// BORROW (return): element of a list of this object.
    public double[] getBounds(int primitive)
    {
        return Arrays.copyOfRange(bounds, 6 * primitive, 6 * primitive + 6);
    }

    public SceneIndexMethod getIndexMethod()
    {
        return indexMethod;
    }

    /// BORROW (return): attribute `index`.
    public SpatialIndex getIndex()
    {
        return index;
    }

    /**
    @return the end of the run of consecutive positions, of primitives of the
    same type, that contains this one: a range test switches on the type once
    per run
    */
    public int getRunEnd(int position)
    {
        return runEnds[position];
    }

    /** @return the primitives without a box, in the order of the scene (read only) */
    public int[] getUnboundedPrimitives()
    {
        return unboundedPrimitives;
    }

    /** @return the size its `SpatialIndexWorkspace` needs */
    public int getWorkspaceSize()
    {
        return index != null ? index.getWorkspaceSize() : 0;
    }
}
