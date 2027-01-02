package interiors.commands;

import interiors.model.SurfacedElement;
import interiors.rules.MaterialRules;
import java.util.Map;
import java.util.TreeMap;

/** @param surface the name of one, or of a group, as `walls` */
public record SurfaceSetMaterial(String element, String surface, String material) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        SurfacedElement owner = editor.get(element, SurfacedElement.class, "something with surfaces");
        MaterialRules.checkSurface(owner, surface);
        Map<String, String> materials = new TreeMap<>(owner.materials());
        materials.put(surface, Values.needed(material, "material"));
        editor.put(owner.withMaterials(materials));
    }
}
