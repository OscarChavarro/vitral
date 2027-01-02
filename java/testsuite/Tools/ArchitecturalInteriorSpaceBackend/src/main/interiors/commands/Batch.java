package interiors.commands;

import java.util.List;

/** Several commands that are done and undone as one: all of them, or none */
public record Batch(List<Command> commands) implements Command
{
    public Batch
    {
        commands = List.copyOf(commands);
    }

    @Override
    public void apply(EnvironmentEditor editor)
    {
        for ( int i = 0; i < commands.size(); i++ ) {
            Command command = commands.get(i);
            editor.executeStep(i + 1, () -> command.apply(editor));
        }
    }
}
