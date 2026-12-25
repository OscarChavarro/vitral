import { Geometry } from "../Geometry.js";
import type { Ray } from "../element/Ray.js";
import type { RayHit } from "../element/RayHit.js";
import type { Calligraphic3DBuffer } from "../../../media/calligraphic/Calligraphic3DBuffer.js";

export abstract class Curve extends Geometry {
    /**
    This method is provided to ease the integration with generic operation
    Geometry.doIntersectionFirstHit.  A default behavior of not responding the test
    is provided here for 1-dimensional forms. Note that a Loft creation
    between current curve and a circle curve for emulating a tube like
    structure, gives as a result a 2-dimensional Surface, from which a
    Loft.doIntersectionFirstHit operation will give similar results to that
    expected from this 1-dimensional case. However, as real mathematical
    1-dimensional objects are infinitively thin, a doIntersectionFirstHit operation
    will always fail as the operation is regularized for constructive
    solid modelling compatible interpretation.

    Java overload `doIntersectionFirstHit(Ray r)`, which returns null.
    @param r
    @return always if false
    */
    /// BORROW (return): always null
    public doIntersectionFirstHit(r: Ray): Ray | null;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit): boolean;
    /// BORROW: `outHitRef`: valid during the call
    public override doIntersectionFirstHit(inRay: Ray, outHitRef: RayHit | null): boolean;
    public override doIntersectionFirstHit(inRay: Ray, outHitRef?: RayHit | null): Ray | null | boolean {
        if (outHitRef === undefined) {
            return null;
        }
        /// BORROW: result of `Curve.doIntersectionFirstHit`; valid in this function
        const hitRef: Ray | null = this.doIntersectionFirstHit(inRay);
        if (hitRef === null) {
            return false;
        }
        if (outHitRef !== null) {
            outHitRef.setRay(hitRef);
            this.doExtraInformation(hitRef, hitRef.getT(), outHitRef);
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inRay
    @param intT
    @param outData
    */
    /// BORROW: `_outDataRef`: valid during the call
    public override doExtraInformation(_inRay: Ray, _intT: number, _outDataRef: RayHit): void {}

    /**
    Exports a line approximation of current curve, as the 3D segments of a
    polyline per curve segment, in the coordinates of the curve. It is the
    generic representation used to draw curves without a 3D graphics API,
    and to remove their hidden parts (see `HiddenLineRenderer`).
    @return a new buffer with the segments approximating the curve
    */
    /// OWN (return): new object; the caller owns it
    public abstract exportToCalligraphic3DBuffer(): Calligraphic3DBuffer;
}
