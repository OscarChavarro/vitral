package vsdk.toolkit.render;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.statistics.RenderRayStatistics;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.RayHit;

public final class TraceWorkspace {
    public static final int DEFAULT_MAX_RECURSION_LEVEL = 8;

    public final RayHit traversalCandidateHit;
    public final RayHit nearestHit;
    public final RayHit shadowCandidateHit;
    public final RayHit[] reflectionHits;
    public final RayHit[] shadingHits;
    public final ColorRgb[] reflectionColors;
    /** Indices of refraction of the transmissive solids that contain the
    current ray, innermost last; empty means the ray travels in vacuum. */
    public final ArrayList<Double> mediumIndices;
    /** Scratch of the ray queries (traversal stacks and visitors) */
    public final RayQueryWorkspace rayQuery;
    /** Rays traced with this workspace, by purpose (always counted) */
    public final RenderRayStatistics rayStatistics;

    public TraceWorkspace()
    {
        this(DEFAULT_MAX_RECURSION_LEVEL);
    }

    public TraceWorkspace(int maxRecursionLevel)
    {
        traversalCandidateHit = new RayHit(RayHit.DETAIL_NONE, false);
        nearestHit = new RayHit(RayHit.DETAIL_NONE, false);
        shadowCandidateHit = new RayHit(RayHit.DETAIL_NONE, false);

        int levels = maxRecursionLevel + 1;
        reflectionHits = new RayHit[levels];
        shadingHits = new RayHit[levels];
        reflectionColors = new ColorRgb[levels];
        mediumIndices = new ArrayList<Double>(levels);
        rayQuery = new RayQueryWorkspace();
        rayStatistics = new RenderRayStatistics();
        for ( int i = 0; i < levels; i++ ) {
            reflectionHits[i] = new RayHit(RayHit.DETAIL_NONE, false);
            shadingHits[i] = new RayHit();
            reflectionColors[i] = new ColorRgb();
        }
    }

    public RayHit shadowCandidateHit()
    {
        return shadowCandidateHit;
    }
}
