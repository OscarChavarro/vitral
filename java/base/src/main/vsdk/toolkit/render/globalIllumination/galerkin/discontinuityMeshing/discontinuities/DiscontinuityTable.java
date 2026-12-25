package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities;

import java.util.ArrayList;

/**
The discontinuities of one patch: its segments, in canonical order, and its
shadow regions for every source polygon (null where no occluder lies
between the patch and the source, or the source does not face the patch).
Built by DiscontinuityLocator, once, before the solve, by the task that owns
the patch; read-only afterwards. Owns the regions.
*/
public final class DiscontinuityTable {
    /** Why the location left a (receiver, source) pair unclassified */
    public enum UnclassifiedCause {
        // The Weiler-Atherton clipper abandoned a clip
        CLIP_ABANDONED,
        // More occluders than the budget of a pair (decision 15)
        TOO_MANY_OCCLUDERS,
        // More VE and EV segments than the budget of a pair (decision 15)
        TOO_MANY_SEGMENTS
    }
    public static final int NUMBER_OF_UNCLASSIFIED_CAUSES = 3;

    private final ArrayList<DiscontinuitySegment> segments;
    /// OWN: the elements belong to this object; released with it, or in
    /// `DiscontinuityTable.setRegions`.
    private final ArrayList<ShadowRegions> regions;
    private int unclassifiedPairs;
    private final int[] unclassifiedByCause;

    public DiscontinuityTable() {
        segments = new ArrayList<>();
        regions = new ArrayList<>();
        unclassifiedPairs = 0;
        unclassifiedByCause = new int[NUMBER_OF_UNCLASSIFIED_CAUSES];
    }

    public int getNumberOfSegments() {
        return segments.size();
    }

    public DiscontinuitySegment getSegment(int i) {
        return segments.get(i);
    }

    public void setSegments(ArrayList<DiscontinuitySegment> newSegments) {
        segments.clear();
        segments.addAll(newSegments);
    }

    /** The regions of a source polygon, null when none */
    /// BORROW (return): element of `regions`.
    public ShadowRegions getRegions(int source) {
        return source >= 0 && source < regions.size() ? regions.get(source) : null;
    }

    /** Takes the regions of a source polygon, given in ascending source order */
    /// OWN: `newRegions`: ownership passes to `regions`; released when it is replaced, or with this
    /// object.
    public void setRegions(int source, ShadowRegions newRegions) {
        while ( regions.size() <= source ) {
            regions.add(null);
        }
        regions.set(source, newRegions);
        if ( newRegions != null && !newRegions.isClassified() ) {
            unclassifiedPairs++;
        }
    }

    /** Leaves the pair of a source unclassified (shadow rays), for the cause */
    public void setUnclassified(int source, UnclassifiedCause cause) {
        setRegions(source, new ShadowRegions());
        unclassifiedByCause[cause.ordinal()]++;
    }

    public int getUnclassifiedPairs() {
        return unclassifiedPairs;
    }

    public int getUnclassifiedPairs(UnclassifiedCause cause) {
        return unclassifiedByCause[cause.ordinal()];
    }
}
