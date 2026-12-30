package vsdk.toolkit.render;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.RayHit;

public final class TraceWorkspace {
    public static final int DEFAULT_MAX_RECURSION_LEVEL = 8;

    private final RayHit traversalCandidateHit;
    private final RayHit nearestHit;
    /// OWN: part of this object; released with it.
    private final RayHit shadowCandidateHit;
    private final RayHit[] reflectionHits;
    private final RayHit[] shadingHits;
    private final ColorRgb[] reflectionColors;
    /** Indices of refraction of the transmissive solids that contain the
    current ray, innermost last; empty means the ray travels in vacuum. */
    private final ArrayList<Double> mediumIndices;
    /** Scratch of the ray queries (traversal stacks and visitors) */
    private final RayQueryWorkspace rayQuery;
    /** Rays traced with this workspace, by purpose (always counted) */
    private final RenderRayStatistics rayStatistics;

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

    /// BORROW (return): attribute `shadowCandidateHit`.
    public RayHit shadowCandidateHit()
    {
        return shadowCandidateHit;
    }

    public RayHit getTraversalCandidateHit()
    {
        return traversalCandidateHit;
    }

    public RayHit getNearestHit()
    {
        return nearestHit;
    }

    public RayHit[] getReflectionHits()
    {
        return reflectionHits;
    }

    public RayHit[] getShadingHits()
    {
        return shadingHits;
    }

    public ColorRgb[] getReflectionColors()
    {
        return reflectionColors;
    }

    public ArrayList<Double> getMediumIndices()
    {
        return mediumIndices;
    }

    public RayQueryWorkspace getRayQuery()
    {
        return rayQuery;
    }

    public RenderRayStatistics getRayStatistics()
    {
        return rayStatistics;
    }
}
