package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/** A connected part of a face of a solid, which belongs to one slot */
public class SolidSkinRegion
{
    private final int slot;
    /// The outline, counterclockwise, and then its holes, clockwise. A corner
    /// can be in the middle of a straight side, where another region has one
    /// OWN: the lists belong to this object; released with it.
    private final ArrayList<ArrayList<Vector2Dd>> contours;

    /// OWN: `contours`: new object; kept in attribute `contours`.
    public SolidSkinRegion(int slot, ArrayList<ArrayList<Vector2Dd>> contours)
    {
        this.slot = slot;
        this.contours = contours;
    }

    /**
    @return the slot, or `SolidSkin.UNCLAIMED`
    */
    public int getSlot()
    {
        return slot;
    }

    /**
    @return in the coordinates of the plane of the face
    */
    /// BORROW (return): attribute `contours`.
    public ArrayList<ArrayList<Vector2Dd>> getContours()
    {
        return contours;
    }

    public double getArea()
    {
        return _PlanarContours.areaOf(contours);
    }
}
