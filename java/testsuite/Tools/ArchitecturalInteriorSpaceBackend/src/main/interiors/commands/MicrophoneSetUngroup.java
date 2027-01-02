package interiors.commands;

import interiors.model.MicrophoneSet;
import java.util.List;

/** Removes a set and leaves its microphones */
public record MicrophoneSetUngroup(String element) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        MicrophoneSet set = editor.get(element, MicrophoneSet.class, "a set of microphones");
        editor.put(set.withMembers(List.of()));
        editor.remove(element);
    }
}
