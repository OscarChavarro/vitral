package interiors.commands;

import interiors.model.Microphone;
import interiors.model.Orientation;
import interiors.model.Position;

public record MicrophoneAdd(Position position, Orientation orientation, String name) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        editor.put(new Microphone(editor.newId("microphone"), editor.nameOr(name, "Microphone"), position,
            Values.or(orientation, Orientation.FRONT)));
    }
}
