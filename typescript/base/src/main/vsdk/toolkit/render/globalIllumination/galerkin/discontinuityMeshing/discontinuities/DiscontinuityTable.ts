import type { DiscontinuitySegment } from "./DiscontinuitySegment.js";
import { ShadowRegions } from "./ShadowRegions.js";

/**
The discontinuities of one patch: its segments, in canonical order, and its
shadow regions for every source polygon (null where no occluder lies
between the patch and the source, or the source does not face the patch).
Built by DiscontinuityLocator, once, before the solve, by the task that owns
the patch; read-only afterwards. Owns the regions.
*/
export class DiscontinuityTable {
    private static readonly NUMBER_OF_UNCLASSIFIED_CAUSES = 3;

    private readonly segments: DiscontinuitySegment[];
    /// OWN: elements are part of this object until `DiscontinuityTable.setRegions`
    private readonly regions: (ShadowRegions | null)[];
    private unclassifiedPairs: number;
    private readonly unclassifiedByCause: number[];

    public constructor() {
        this.segments = [];
        this.regions = [];
        this.unclassifiedPairs = 0;
        this.unclassifiedByCause = [];
        for (let i = 0; i < DiscontinuityTable.NUMBER_OF_UNCLASSIFIED_CAUSES; i++) {
            this.unclassifiedByCause.push(0);
        }
    }

    public static getNumberOfUnclassifiedCauses(): number {
        return DiscontinuityTable.NUMBER_OF_UNCLASSIFIED_CAUSES;
    }

    public getNumberOfSegments(): number {
        return this.segments.length;
    }

    public getSegment(i: number): DiscontinuitySegment {
        return this.segments[i]!;
    }

    public setSegments(newSegments: readonly DiscontinuitySegment[]): void {
        this.segments.length = 0;
        for (let i = 0; i < newSegments.length; i++) {
            this.segments.push(newSegments[i]!);
        }
    }

    /** The regions of a source polygon, null when none */
    /// BORROW (return): element of `regions`
    public getRegions(source: number): ShadowRegions | null {
        return source >= 0 && source < this.regions.length ? this.regions[source]! : null;
    }

    /** Takes the regions of a source polygon, given in ascending source order */
    /// OWN: `newRegions`: ownership passes to `regions`; held until it is replaced or released with it
    public setRegions(source: number, newRegions: ShadowRegions | null): void {
        while (this.regions.length <= source) {
            this.regions.push(null);
        }
        this.regions[source] = newRegions;
        if (newRegions !== null && !newRegions.isClassified()) {
            this.unclassifiedPairs++;
        }
    }

    /** Leaves the pair of a source unclassified (shadow rays), for the cause */
    public setUnclassified(source: number, cause: DiscontinuityTable.UnclassifiedCause): void {
        this.setRegions(source, new ShadowRegions());
        this.unclassifiedByCause[cause] = this.unclassifiedByCause[cause]! + 1;
    }

    /** Without a cause: all the unclassified pairs; with one: those of the cause */
    public getUnclassifiedPairs(cause?: DiscontinuityTable.UnclassifiedCause): number {
        if (cause === undefined) {
            return this.unclassifiedPairs;
        }
        return this.unclassifiedByCause[cause]!;
    }
}

export namespace DiscontinuityTable {
    /** Why the location left a (receiver, source) pair unclassified */
    export enum UnclassifiedCause {
        // The Weiler-Atherton clipper abandoned a clip
        CLIP_ABANDONED = 0,
        // More occluders than the budget of a pair (decision 15)
        TOO_MANY_OCCLUDERS = 1,
        // More VE and EV segments than the budget of a pair (decision 15)
        TOO_MANY_SEGMENTS = 2,
    }
}
