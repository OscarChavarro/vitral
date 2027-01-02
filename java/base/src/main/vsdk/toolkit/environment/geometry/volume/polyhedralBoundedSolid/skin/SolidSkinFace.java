package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/** A face of a solid and its division into regions */
public class SolidSkinFace
{
    private final int id;
    /// OWN: part of this object; released with it.
    private final SolidSkinPlane plane;
    /// OWN: the lists belong to this object; released with it.
    private final ArrayList<ArrayList<Vector2Dd>> contours;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<SolidSkinRegion> regions;

    /**
    @param id the one that the face has in its solid
    */
    /// OWN: `plane`, `contours`, `regions`: new objects; kept in the attributes.
    public SolidSkinFace(int id, SolidSkinPlane plane, ArrayList<ArrayList<Vector2Dd>> contours,
        ArrayList<SolidSkinRegion> regions)
    {
        this.id = id;
        this.plane = plane;
        this.contours = contours;
        this.regions = regions;
    }

    public int getId()
    {
        return id;
    }

    /// BORROW (return): attribute `plane`.
    public SolidSkinPlane getPlane()
    {
        return plane;
    }

    /// BORROW (return): attribute `contours`.
    public ArrayList<ArrayList<Vector2Dd>> getContours()
    {
        return contours;
    }

    /// BORROW (return): attribute `regions`.
    public ArrayList<SolidSkinRegion> getRegions()
    {
        return regions;
    }
}
