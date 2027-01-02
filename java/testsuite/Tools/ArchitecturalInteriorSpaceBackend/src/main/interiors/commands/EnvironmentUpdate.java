package interiors.commands;

import interiors.model.Environment;

/** Changes the values that are given */
public record EnvironmentUpdate(
    String name,
    Double wallThickness,
    Double floorThickness,
    Double ceilingThickness,
    Double defaultHeight) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Environment now = editor.current();
        editor.setSettings(new Environment(now.schemaVersion(),
            Values.or(name, now.name()),
            Values.or(wallThickness, now.wallThickness()),
            Values.or(floorThickness, now.floorThickness()),
            Values.or(ceilingThickness, now.ceilingThickness()),
            Values.or(defaultHeight, now.defaultHeight()),
            now.nextId(), now.materials(), now.defaultMaterials(), now.joins(), now.elements()));
    }
}
