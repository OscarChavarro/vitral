package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/** A convex polygon of the skin of a solid */
public class SolidSkinPatch
{
    private final int slot;
    private final int face;
    private final int region;
    private final Vector3Dd normal;
    /// OWN: the list belongs to this object; released with it.
    private final ArrayList<Vector3Dd> corners;

    /**
    @param face index of its face in the skin
    @param region index of its region in the face
    @param corners counterclockwise, seen from the side of the normal
    */
    /// OWN: `corners`: new object; kept in attribute `corners`.
    public SolidSkinPatch(int slot, int face, int region, Vector3Dd normal, ArrayList<Vector3Dd> corners)
    {
        this.slot = slot;
        this.face = face;
        this.region = region;
        this.normal = normal;
        this.corners = corners;
    }

    public int getSlot()
    {
        return slot;
    }

    public int getFace()
    {
        return face;
    }

    public int getRegion()
    {
        return region;
    }

    public Vector3Dd getNormal()
    {
        return normal;
    }

    /// BORROW (return): attribute `corners`.
    public ArrayList<Vector3Dd> getCorners()
    {
        return corners;
    }
}
