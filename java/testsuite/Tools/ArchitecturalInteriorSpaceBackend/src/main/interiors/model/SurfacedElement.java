package interiors.model;

import java.util.Collections;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.SortedMap;
import java.util.TreeMap;

/** An element with surfaces that take a material */
public sealed interface SurfacedElement extends Element
    permits Space, Partition, Opening, Furniture
{
    /** @return the material given to each surface, or group of surfaces, by its name */
    SortedMap<String, String> materials();

    SurfacedElement withMaterials(Map<String, String> newMaterials);

    List<Surface> listSurfaces();

    default Optional<Surface> findSurface(String surface)
    {
        return listSurfaces().stream().filter(each -> each.name().equals(surface)).findFirst();
    }

    default boolean hasGroup(String group)
    {
        return listSurfaces().stream().anyMatch(each -> group.equals(each.group()));
    }

    /** @return the same pairs in the order of their names, or none when there is no map */
    static SortedMap<String, String> sorted(Map<String, String> materials)
    {
        return Collections.unmodifiableSortedMap(new TreeMap<>(materials == null ? Map.of() : materials));
    }
}
