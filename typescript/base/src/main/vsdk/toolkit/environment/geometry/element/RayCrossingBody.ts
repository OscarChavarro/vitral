import type { Geometry } from "../Geometry.js";

/**
 * The body a ray crossing is attributed to: the scene's solid that places the
 * crossed geometry (`vsdk/toolkit/environment/scene/SceneSolid` implements it).
 * The geometry layer carries the attribution through this interface, so it does
 * not depend on the scene.
 */
export interface RayCrossingBody {
    /** @return the geometry of the body */
    /// BORROW (return): object of this one; valid while it lives
    getGeometry(): Geometry | null;
}
