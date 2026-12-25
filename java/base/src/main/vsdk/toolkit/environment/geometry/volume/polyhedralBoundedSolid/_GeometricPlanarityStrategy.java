//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

/**
Applies the planar-face consistency expected from the half-edge face model in
[MANT1988].10.2.1 and from the face-equation discussion of [MANT1988].13.1.
*/
public class _GeometricPlanarityStrategy
    implements _PolyhedralBoundedSolidValidationStrategy
{
    private final boolean acceptingFacesWithoutArea;

    /// @param inAcceptingFacesWithoutArea true to let faces without area go without a plane
    public _GeometricPlanarityStrategy(boolean inAcceptingFacesWithoutArea)
    {
        acceptingFacesWithoutArea = inAcceptingFacesWithoutArea;
    }

    /**
    Validates that each face can act as the planar polygon required by
    [MANT1988].10.2.1 and can therefore support the face equation machinery of
    [MANT1988].13.1.
    */
    /// BORROW: `solidRef`: valid during the call.
    @Override
    public boolean validate(PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        StringBuilder msg)
    {
        return PolyhedralBoundedSolidGeometricValidator
            .validateAllFacesPlanarityAndPlanes(solidRef, numericContext,
                acceptingFacesWithoutArea, msg);
    }
}
