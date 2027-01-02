package interiors.shape;

import interiors.model.Environment;
import java.util.ArrayList;
import java.util.List;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkin;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinGridPatchBuilder;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinLargestPatchBuilder;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSkinPatch;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.skin.SolidSurfaceClaim;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
The surfaces of the building, with their names. Everything that is seen or heard reads them from here, and
not from the solid.
*/
public final class BuildingSkin
{
    /** The corners are written with this precision */
    static final double STEPS_PER_METER = 1.0e5;
    private static final double TOLERANCE = 1.0 / STEPS_PER_METER;

    private final SlotTable slots;
    private final SolidSkin skin;

    public BuildingSkin(Environment environment, PolyhedralBoundedSolid shell)
    {
        this(environment, shell, false);
    }

    /** @param isCovered whether what the furniture hides of the floor and of the walls is of the outside */
    public BuildingSkin(Environment environment, PolyhedralBoundedSolid shell, boolean isCovered)
    {
        slots = new SlotTable(environment);
        ArrayList<SolidSurfaceClaim> claims = new ClaimBuilder(environment, slots).build();
        if ( isCovered ) {
            claims.addAll(new CoverBuilder(environment, slots).build());
        }
        skin = new SolidSkin(shell, claims, TOLERANCE);
    }

    /** @return the same corner for the ones that differ less than the precision */
    public static Vector3Dd rounded(Vector3Dd corner)
    {
        return new Vector3Dd(Math.round(corner.x() * STEPS_PER_METER) / STEPS_PER_METER,
            Math.round(corner.y() * STEPS_PER_METER) / STEPS_PER_METER,
            Math.round(corner.z() * STEPS_PER_METER) / STEPS_PER_METER);
    }

    public SlotTable getSlots()
    {
        return slots;
    }

    public SolidSkin getSkin()
    {
        return skin;
    }

    /** @return the regions that sound the same, joined; their slots are the ones of `SlotTable.groupByAcoustic` */
    public SolidSkin acousticSkin()
    {
        return skin.grouped(slots.groupByAcoustic());
    }

    /**
    @return rectangles and triangles, each one with its slot
    */
    public List<SolidSkinPatch> listVisualPatches(PatchSizes sizes)
    {
        return new SolidSkinGridPatchBuilder(sizes.largestSize(), sizes.largestProportion(),
            sizes.smallestSize()).build(skin);
    }

    /** @return few convex polygons, of all the surfaces that sound the same, and also of the outside */
    public List<SolidSkinPatch> listAllAcousticPolygons()
    {
        return new SolidSkinLargestPatchBuilder().build(acousticSkin());
    }

    /** @return the same without the outside of the building */
    public List<SolidSkinPatch> listAcousticPolygons()
    {
        List<SolidSkinPatch> polygons = new ArrayList<>(listAllAcousticPolygons());
        polygons.removeIf(polygon -> polygon.getSlot() == slots.outsideGroup());
        return polygons;
    }
}
