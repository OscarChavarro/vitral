package interiors.model;

import java.util.Collections;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.SortedMap;
import java.util.TreeMap;

import interiors.catalog.FurnitureCatalog;
import interiors.catalog.FurnitureKind;
import interiors.catalog.FurnitureSlot;
import interiors.planar.Point;

/**
@param kind of the catalog
@param position where its origin is: see `FurnitureKind`
@param yaw 0 when its front looks to -Y
@param parameters its sizes, in meters, when they are not the ones of the catalog
@param acoustic whether the acoustic model has it
*/
public record Furniture(
    String id,
    String name,
    String kind,
    Position position,
    double yaw,
    SortedMap<String, Double> parameters,
    SortedMap<String, String> materials,
    boolean acoustic) implements PlacedElement, SurfacedElement
{
    public Furniture
    {
        parameters = Collections.unmodifiableSortedMap(
            new TreeMap<>(parameters == null ? Map.of() : parameters));
        materials = SurfacedElement.sorted(materials);
    }

    @Override
    public Furniture withPosition(Position newPosition)
    {
        return withPlace(newPosition, yaw);
    }

    @Override
    public Furniture turned(double angle)
    {
        return withPlace(position, Orientation.normalized(yaw + angle));
    }

    public Furniture withPlace(Position newPosition, double newYaw)
    {
        return new Furniture(id, name, kind, newPosition, newYaw, parameters, materials, acoustic);
    }

    @Override
    public Furniture withMaterials(Map<String, String> newMaterials)
    {
        return new Furniture(
            id, name, kind, position, yaw, parameters, SurfacedElement.sorted(newMaterials), acoustic);
    }

    /** @return none when the catalog does not have it, which the rules do not allow */
    public Optional<FurnitureKind> findKind()
    {
        return FurnitureCatalog.find(kind);
    }

    /** @return the point of the floor where a point of the piece is */
    public Point placed(Point local)
    {
        double angle = Math.toRadians(yaw);
        double cosine = Math.cos(angle);
        double sine = Math.sin(angle);
        return position.overFloor().plus(
            local.x() * cosine - local.y() * sine, local.x() * sine + local.y() * cosine).cleaned();
    }

    @Override
    public List<Surface> listSurfaces()
    {
        return findKind().map(FurnitureKind::slots).orElse(List.of()).stream()
            .map(slot -> Surface.of(slot.name(), null, null)).toList();
    }

    /** @return the material that the catalog gives to a surface */
    public String usualMaterialOf(String surface)
    {
        return findKind().orElseThrow().slots().stream().filter(slot -> slot.name().equals(surface))
            .map(FurnitureSlot::material).findFirst().orElseThrow();
    }
}
