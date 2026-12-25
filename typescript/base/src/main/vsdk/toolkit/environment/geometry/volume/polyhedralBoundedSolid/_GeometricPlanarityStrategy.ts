//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import type { StringBuilder } from "../../../../../../java/lang/StringBuilder.js";
import type { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidGeometricValidator } from "./PolyhedralBoundedSolidGeometricValidator.js";
import type { ToleranceContext } from "./PolyhedralBoundedSolidNumericPolicy.js";
import type { _PolyhedralBoundedSolidValidationStrategy } from "./_PolyhedralBoundedSolidValidationStrategy.js";

/**
Applies the planar-face consistency expected from the half-edge face model in
[MANT1988].10.2.1 and from the face-equation discussion of [MANT1988].13.1.
*/
export class _GeometricPlanarityStrategy implements _PolyhedralBoundedSolidValidationStrategy {
    private readonly acceptingFacesWithoutArea: boolean;

    /** @param inAcceptingFacesWithoutArea true to let faces without area go without a plane */
    public constructor(inAcceptingFacesWithoutArea: boolean) {
        this.acceptingFacesWithoutArea = inAcceptingFacesWithoutArea;
    }

    /**
    Validates that each face can act as the planar polygon required by
    [MANT1988].10.2.1 and can therefore support the face equation machinery of
    [MANT1988].13.1.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public validate(
        solidRef: PolyhedralBoundedSolid,
        numericContext: ToleranceContext,
        msgRef: StringBuilder,
    ): boolean {
        return PolyhedralBoundedSolidGeometricValidator.validateAllFacesPlanarityAndPlanes(
            solidRef,
            numericContext,
            this.acceptingFacesWithoutArea,
            msgRef,
        );
    }
}
