package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Says that the surface of a solid, where it is in a polygon and looks to the
side of its normal, belongs to a slot. It can be larger than the surface:
only the solid says what exists.
*/
public class SolidSurfaceClaim
{
    /// Each contour is a closed polygon of the same plane: the first one is the
    /// outline, and the others are its holes
    /// OWN: the lists belong to this object; released with it.
    private final ArrayList<ArrayList<Vector3Dd>> contours;
    private final Vector3Dd normal;
    private final int slot;
    private final int order;

    /**
    @param outline counterclockwise, seen from the side where the surface looks
    @param slot number of the surface for the caller, from 0
    @param order among the claims over the same place, the lowest one wins
    */
    /// BORROW: `outline`: valid during the call; its elements are copied.
    public SolidSurfaceClaim(ArrayList<Vector3Dd> outline, int slot, int order)
    {
        contours = new ArrayList<ArrayList<Vector3Dd>>();
        contours.add(new ArrayList<Vector3Dd>(outline));
        normal = SolidSkinPlane.normalOf(outline);
        this.slot = slot;
        this.order = order;
    }

    /**
    @param hole in any sense, in the plane of the outline
    */
    /// BORROW: `hole`: valid during the call; its elements are copied.
    public void addHole(ArrayList<Vector3Dd> hole)
    {
        contours.add(new ArrayList<Vector3Dd>(hole));
    }

    /// BORROW (return): attribute `contours`.
    public ArrayList<ArrayList<Vector3Dd>> getContours()
    {
        return contours;
    }

    public Vector3Dd getNormal()
    {
        return normal;
    }

    public int getSlot()
    {
        return slot;
    }

    public int getOrder()
    {
        return order;
    }
}
