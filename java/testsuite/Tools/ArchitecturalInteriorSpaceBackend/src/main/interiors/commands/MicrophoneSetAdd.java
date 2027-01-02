package interiors.commands;

import interiors.model.MicrophoneSet;
import java.util.List;

public record MicrophoneSetAdd(List<String> members, String name) implements Command
{
    public MicrophoneSetAdd
    {
        members = members == null ? List.of() : List.copyOf(members);
    }

    @Override
    public void apply(EnvironmentEditor editor)
    {
        editor.put(new MicrophoneSet(editor.newId("set"), editor.nameOr(name, "Set"), members, null));
    }
}
