package interiors.model;

import interiors.planar.Grid;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.SortedMap;

/**
A door, a window or a plain passage, which goes through the whole wall.

@param host the room, corridor or partition of the wall
@param surface the wall; for a partition, its left side
@param distance from the start of the wall to the opening
@param sill height of its lower side
@param open of a door; null for the others
*/
public record Opening(
    String id,
    String name,
    OpeningKind kind,
    String host,
    String surface,
    double distance,
    double width,
    double height,
    double sill,
    Boolean open,
    SortedMap<String, String> materials) implements SurfacedElement
{
    /** Name of the surface of a leaf that its own room sees */
    public static final String INNER_LEAF = "leaf-inner";
    private static final String FRAME = "frame";
    private static final String LEAF = "leaf";

    public Opening
    {
        materials = SurfacedElement.sorted(materials);
    }

    @Override
    public Opening withMaterials(Map<String, String> newMaterials)
    {
        return new Opening(id, name, kind, host, surface, distance, width, height, sill, open,
            SurfacedElement.sorted(newMaterials));
    }

    public Opening withPlace(String newSurface, double newDistance)
    {
        return new Opening(id, name, kind, host, newSurface, newDistance, width, height, sill, open, materials);
    }

    public double top()
    {
        return Grid.cleaned(sill + height);
    }

    @Override
    public List<Surface> listSurfaces()
    {
        List<Surface> surfaces = new ArrayList<>(List.of(
            Surface.of("sill", FRAME, sill > 0.0 ? SurfaceKind.OPENING_FRAME : SurfaceKind.FLOOR),
            Surface.of("lintel", FRAME, SurfaceKind.OPENING_FRAME),
            Surface.of("jamb-start", FRAME, SurfaceKind.OPENING_FRAME),
            Surface.of("jamb-end", FRAME, SurfaceKind.OPENING_FRAME)));
        if ( kind != OpeningKind.PASSAGE ) {
            SurfaceKind leafKind = kind == OpeningKind.DOOR ? SurfaceKind.DOOR : SurfaceKind.WINDOW;
            surfaces.add(Surface.of(INNER_LEAF, LEAF, leafKind));
            surfaces.add(Surface.of("leaf-outer", LEAF, leafKind));
        }
        return surfaces;
    }
}
