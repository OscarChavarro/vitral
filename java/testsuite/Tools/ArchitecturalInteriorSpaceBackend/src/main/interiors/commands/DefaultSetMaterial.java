package interiors.commands;

import interiors.model.Environment;
import interiors.model.SurfaceKind;
import java.util.EnumMap;
import java.util.Map;

/** The material of all the surfaces of a kind that have no other one */
public record DefaultSetMaterial(SurfaceKind kind, String material) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Values.needed(kind, "kind");
        Environment now = editor.current();
        Map<SurfaceKind, String> defaults = new EnumMap<>(now.defaultMaterials());
        defaults.put(kind, Values.needed(material, "material"));
        editor.setSettings(now.withMaterials(now.materials(), defaults));
    }
}
