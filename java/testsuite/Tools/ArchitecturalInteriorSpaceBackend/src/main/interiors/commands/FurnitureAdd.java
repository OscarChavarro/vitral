package interiors.commands;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

import interiors.catalog.FurnitureCatalog;
import interiors.catalog.FurnitureKind;
import interiors.catalog.FurnitureSlot;
import interiors.model.Environment;
import interiors.model.Furniture;
import interiors.model.Material;
import interiors.model.MaterialLibrary;
import interiors.model.Position;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;

/**
@param position its height is only for a piece of a wall, which goes to the nearest wall
@param snap whether its sides go to the grid; true by default
*/
public record FurnitureAdd(
    String kind,
    Position position,
    Double yaw,
    Map<String, Double> parameters,
    Map<String, String> materials,
    Boolean acoustic,
    String name,
    Boolean snap) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        FurnitureKind known = FurnitureCatalog.find(kind).orElseThrow(() -> new InvalidCommandException(
            Rule.UNKNOWN_FURNITURE, "The catalog of furniture has no " + kind));
        addMaterials(editor, known);
        Furniture piece = new Furniture(editor.newId("furniture"), editor.nameOr(name, known.name()), kind,
            Values.needed(position, "position"), Values.or(yaw, 0.0),
            parameters == null ? null : new TreeMap<>(parameters),
            materials == null ? null : new TreeMap<>(materials), Values.or(acoustic, true));
        editor.put(FurniturePlacement.placed(editor.current(), piece, Values.or(snap, true)));
    }

    /** The library of an environment can be without some materials of the catalog */
    private static void addMaterials(EnvironmentEditor editor, FurnitureKind kind)
    {
        Environment now = editor.current();
        List<Material> materials = new ArrayList<>(now.materials());
        List<String> needed = kind.slots().stream().map(FurnitureSlot::material).toList();
        MaterialLibrary.listMaterials().stream()
            .filter(material -> needed.contains(material.id()) && !now.hasMaterial(material.id()))
            .forEach(materials::add);
        editor.setSettings(now.withMaterials(materials, now.defaultMaterials()));
    }
}
