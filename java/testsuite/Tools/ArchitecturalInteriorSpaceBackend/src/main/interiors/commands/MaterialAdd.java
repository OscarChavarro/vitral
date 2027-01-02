package interiors.commands;

import interiors.model.Color;
import interiors.model.Environment;
import interiors.model.Material;
import java.util.ArrayList;
import java.util.List;

public record MaterialAdd(String id, String name, Color reflectance, String acoustic) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Environment now = editor.current();
        List<Material> materials = new ArrayList<>(now.materials());
        materials.add(new Material(id, name, reflectance, acoustic));
        editor.setSettings(now.withMaterials(materials, now.defaultMaterials()));
    }
}
