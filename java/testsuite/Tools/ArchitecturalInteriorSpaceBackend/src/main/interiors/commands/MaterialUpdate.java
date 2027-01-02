package interiors.commands;

import interiors.model.Color;
import interiors.model.Environment;
import interiors.model.Material;
import interiors.rules.MaterialRules;
import java.util.List;

/** Changes the values that are given */
public record MaterialUpdate(String id, String name, Color reflectance, String acoustic) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Environment now = editor.current();
        MaterialRules.checkMaterial(now, id, "The command");
        List<Material> materials = now.materials().stream().map(material -> !material.id().equals(id) ? material :
            new Material(id, Values.or(name, material.name()), Values.or(reflectance, material.reflectance()),
                Values.or(acoustic, material.acoustic()))).toList();
        editor.setSettings(now.withMaterials(materials, now.defaultMaterials()));
    }
}
