import { ArrayList } from "../../../java/util/ArrayList.js";
import { ColorRgb } from "../common/color/ColorRgb.js";
import { RenderRayStatistics } from "../mathCore/statistics/RenderRayStatistics.js";
import { RayHit } from "../environment/geometry/element/RayHit.js";
import { RayQueryWorkspace } from "../environment/geometry/RayQueryWorkspace.js";

export class TraceWorkspace {
    public static readonly DEFAULT_MAX_RECURSION_LEVEL = 8;

    private readonly traversalCandidateHit: RayHit;
    private readonly nearestHit: RayHit;
    /// OWN: part of this object; released with it
    private readonly shadowCandidateHitField: RayHit;
    private readonly reflectionHits: RayHit[];
    private readonly shadingHits: RayHit[];
    private readonly reflectionColors: ColorRgb[];
    /** Indices of refraction of the transmissive solids that contain the
    current ray, innermost last; empty means the ray travels in vacuum. */
    private readonly mediumIndices: ArrayList<number>;
    /** Scratch of the ray queries (traversal stacks and visitors) */
    private readonly rayQuery: RayQueryWorkspace;
    /** Rays traced with this workspace, by purpose (always counted) */
    private readonly rayStatistics: RenderRayStatistics;

    public constructor(maxRecursionLevel: number = TraceWorkspace.DEFAULT_MAX_RECURSION_LEVEL) {
        this.traversalCandidateHit = new RayHit(RayHit.DETAIL_NONE, false);
        this.nearestHit = new RayHit(RayHit.DETAIL_NONE, false);
        this.shadowCandidateHitField = new RayHit(RayHit.DETAIL_NONE, false);

        const levels: number = maxRecursionLevel + 1;
        this.reflectionHits = new Array<RayHit>(levels);
        this.shadingHits = new Array<RayHit>(levels);
        this.reflectionColors = new Array<ColorRgb>(levels);
        this.mediumIndices = new ArrayList<number>(levels);
        this.rayQuery = new RayQueryWorkspace();
        this.rayStatistics = new RenderRayStatistics();
        for (let i = 0; i < levels; i++) {
            this.reflectionHits[i] = new RayHit(RayHit.DETAIL_NONE, false);
            this.shadingHits[i] = new RayHit();
            this.reflectionColors[i] = new ColorRgb();
        }
    }

    /**
    Java exposes both a public final field `shadowCandidateHit` and a method
    of the same name. TypeScript has a single member namespace per class, so
    the field is named `shadowCandidateHitField` here and the Java method name
    is kept for the callers (the shaders) that use it.
    */
    /// BORROW (return): attribute `shadowCandidateHitField`
    public shadowCandidateHit(): RayHit {
        return this.shadowCandidateHitField;
    }

    public getTraversalCandidateHit(): RayHit {
        return this.traversalCandidateHit;
    }

    public getNearestHit(): RayHit {
        return this.nearestHit;
    }

    /// BORROW (return): attribute `shadowCandidateHitField`
    public getShadowCandidateHitField(): RayHit {
        return this.shadowCandidateHitField;
    }

    public getReflectionHits(): RayHit[] {
        return this.reflectionHits;
    }

    public getShadingHits(): RayHit[] {
        return this.shadingHits;
    }

    public getReflectionColors(): ColorRgb[] {
        return this.reflectionColors;
    }

    public getMediumIndices(): ArrayList<number> {
        return this.mediumIndices;
    }

    public getRayQuery(): RayQueryWorkspace {
        return this.rayQuery;
    }

    public getRayStatistics(): RenderRayStatistics {
        return this.rayStatistics;
    }
}
