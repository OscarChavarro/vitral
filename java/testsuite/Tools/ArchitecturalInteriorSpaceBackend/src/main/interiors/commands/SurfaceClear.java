package interiors.commands;

import interiors.model.SurfacedElement;
import interiors.rules.MaterialRules;
import java.util.Map;
import java.util.TreeMap;

/** Gives back to a surface, or to a group, the material that it inherits */
public record SurfaceClear(String element, String surface) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        SurfacedElement owner = editor.get(element, SurfacedElement.class, "something with surfaces");
        MaterialRules.checkSurface(owner, surface);
        Map<String, String> materials = new TreeMap<>(owner.materials());
        materials.remove(surface);
        editor.put(owner.withMaterials(materials));
    }
}
