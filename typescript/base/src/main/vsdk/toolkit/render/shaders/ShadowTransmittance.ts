import { VSDK } from "../../common/VSDK.js";
import type { Ray } from "../../environment/geometry/element/Ray.js";
import type { PreparedSimpleScene } from "../../environment/scene/PreparedSimpleScene.js";
import type { TraceWorkspace } from "../TraceWorkspace.js";

/**
Fraction of a light's energy that reaches a shaded point along a shadow
ray.  An opaque blocker between the point and the light stops the light
(factor 0).  A transmissive blocker (refraction coefficient kt > 0) lets
the fraction kt pass, so a glass body casts a tinted shadow instead of a
black one, as in Whitted's model [WHIT1980], where shadow rays crossing
transparent objects are attenuated by their transmission coefficient.
The shadow ray is not bent at the interfaces (no caustics).

Each evaluation is one shadow ray of `TraceWorkspace.rayStatistics`;
`recordStatistics` only selects whether its object tests also reach the
acceleration profiling counters (`RaytraceStatistics`).
*/
export class ShadowTransmittance {
    public static evaluate(
        shadowRay: Ray,
        maxShadowDistance: number,
        scene: PreparedSimpleScene,
        workspace: TraceWorkspace | null,
        recordStatistics: boolean,
    ): number {
        if (workspace === null) return 1.0;

        workspace.getRayStatistics().recordShadowRay();
        return scene.transmittance(
            shadowRay,
            VSDK.EPSILON,
            maxShadowDistance,
            workspace.shadowCandidateHit(),
            workspace.getRayQuery(),
            recordStatistics,
        );
    }
}
