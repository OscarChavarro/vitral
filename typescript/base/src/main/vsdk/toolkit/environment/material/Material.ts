import type { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
export interface Material {
    /// OWN (return): new object; the caller owns it
    copy(): Material;
    /// BORROW (return): this object
    translate(v: Vector3Dd): Material;
    /// BORROW (return): this object
    rotate(v: Vector3Dd): Material;
    /// BORROW (return): this object
    scale(v: Vector3Dd): Material;
}
