package vsdk.toolkit.render.shaders;

import java.util.List;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.render.TraceWorkspace;

/**
Fraction of a light's energy that reaches a shaded point along a shadow
ray.  An opaque blocker between the point and the light stops the light
(factor 0).  A transmissive blocker (refraction coefficient kt &gt; 0) lets
the fraction kt pass, so a glass body casts a tinted shadow instead of a
black one, as in Whitted's model [WHIT1980], where shadow rays crossing
transparent objects are attenuated by their transmission coefficient.
The shadow ray is not bent at the interfaces (no caustics).

Each evaluation is one shadow ray of `TraceWorkspace.rayStatistics`;
`recordStatistics` only selects whether its object tests also reach the
acceleration profiling counters (`RaytraceStatistics`).
*/
public class ShadowTransmittance {
    public static double evaluate(Ray shadowRay, double maxShadowDistance, List<SimpleBody> objects, TraceWorkspace workspace, boolean recordStatistics) {
    if ( workspace == null ) return 1.0;

    RayHit shadowCandidateHit = workspace.shadowCandidateHit();
    shadowCandidateHit.setStoreRay(false);
    workspace.rayStatistics.recordShadowRay();

    double factor = 1.0;
    for ( long i = 0; i < objects.size(); i++ ) {
        SimpleBody candidateObject = objects.get((int)i);
        shadowCandidateHit.resetForDistanceOnly();
        if ( recordStatistics ) {
            workspace.rayQuery.getStatistics().recordShadowRay();
        }
        if ( candidateObject == null ||
             !candidateObject.doIntersectionFirstHit(shadowRay, shadowCandidateHit,
                 workspace.rayQuery) ) {
            continue;
        }
        double hitDistance = shadowCandidateHit.getHitDistance();
        if ( hitDistance <= VSDK.EPSILON || hitDistance >= maxShadowDistance ) {
            continue;
        }
        SimpleMaterial material = candidateObject.getMaterial();
        double kt = (material != null) ? material.getRefractionCoefficient() : 0.0;
        if ( kt <= 0.0 ) {
            return 0.0;
        }
        factor *= kt;
    }
    return factor;
}
}

