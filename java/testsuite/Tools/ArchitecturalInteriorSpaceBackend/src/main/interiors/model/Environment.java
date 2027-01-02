package interiors.model;

import java.util.Collections;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.SortedMap;
import java.util.TreeMap;

/**
The description of the interior of a building, from which everything else is made. It never changes: a
command gives another one.

@param nextId number for the id of the next element
@param defaultMaterials material of each kind of surface
@param elements in the order in which they were made
*/
public record Environment(
    int schemaVersion,
    String name,
    double wallThickness,
    double floorThickness,
    double ceilingThickness,
    double defaultHeight,
    int nextId,
    List<Material> materials,
    SortedMap<SurfaceKind, String> defaultMaterials,
    List<Join> joins,
    List<Element> elements)
{
    public static final int SCHEMA_VERSION = 1;

    public Environment
    {
        materials = List.copyOf(materials);
        defaultMaterials = Collections.unmodifiableSortedMap(new TreeMap<>(defaultMaterials));
        joins = List.copyOf(joins);
        elements = List.copyOf(elements);
    }

    /** @return an environment without elements, with a small library of materials */
    public static Environment empty(String name)
    {
        return new Environment(SCHEMA_VERSION, name, 0.15, 0.2, 0.2, 2.7, 1,
            MaterialLibrary.listMaterials(), MaterialLibrary.mapDefaults(), List.of(), List.of());
    }

    public Environment withNextId(int newNextId)
    {
        return new Environment(schemaVersion, name, wallThickness, floorThickness, ceilingThickness,
            defaultHeight, newNextId, materials, defaultMaterials, joins, elements);
    }

    public Environment withContent(int newNextId, List<Join> newJoins, List<Element> newElements)
    {
        return new Environment(schemaVersion, name, wallThickness, floorThickness, ceilingThickness,
            defaultHeight, newNextId, materials, defaultMaterials, newJoins, newElements);
    }

    public Environment withMaterials(List<Material> newMaterials, Map<SurfaceKind, String> newDefaultMaterials)
    {
        return new Environment(schemaVersion, name, wallThickness, floorThickness, ceilingThickness,
            defaultHeight, nextId, newMaterials, new TreeMap<>(newDefaultMaterials), joins, elements);
    }

    /**
    @return the same building without sources nor microphones, equal for all the environments that differ only in them.
    It is not to be edited: its ids can be repeated
    */
    public Environment withoutSound()
    {
        return withContent(1, joins, elements.stream()
            .filter(element -> !(element instanceof SoundSource || element instanceof Microphone ||
                element instanceof MicrophoneSet)).toList());
    }

    /** @return the same building only with what the sound finds in its way, also not to be edited */
    public Environment withoutLightsNorSound()
    {
        Environment silent = withoutSound();
        return silent.withContent(1, joins,
            silent.elements().stream().filter(element -> !(element instanceof Light)).toList());
    }

    public Optional<Element> find(String id)
    {
        return elements.stream().filter(element -> element.id().equals(id)).findFirst();
    }

    public <T extends Element> Optional<T> find(String id, Class<T> type)
    {
        return find(id).filter(type::isInstance).map(type::cast);
    }

    public <T extends Element> List<T> list(Class<T> type)
    {
        return elements.stream().filter(type::isInstance).map(type::cast).toList();
    }

    public boolean hasMaterial(String id)
    {
        return materials.stream().anyMatch(material -> material.id().equals(id));
    }

    public boolean areJoined(String space, String other)
    {
        return joins.stream().anyMatch(join -> join.has(space, other));
    }

    /** @return the material that a surface shows: its own one, or the one of its group, of its kind or of the catalog */
    public String materialOf(SurfacedElement element, Surface surface)
    {
        String own = element.materials().get(surface.name());
        if ( own != null ) {
            return own;
        }
        String ofGroup = surface.group() == null ? null : element.materials().get(surface.group());
        if ( ofGroup != null ) {
            return ofGroup;
        }
        return element instanceof Furniture furniture ?
            furniture.usualMaterialOf(surface.name()) : defaultMaterials.get(surface.kind());
    }
}
