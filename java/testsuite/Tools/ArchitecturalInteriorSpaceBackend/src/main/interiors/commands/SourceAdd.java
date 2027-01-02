package interiors.commands;

import interiors.model.Orientation;
import interiors.model.Position;
import interiors.model.SoundSource;

public record SourceAdd(Position position, Orientation orientation, String sound, String name) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        editor.put(new SoundSource(editor.newId("source"), editor.nameOr(name, "Source"), position,
            Values.or(orientation, Orientation.FRONT), sound));
    }
}
