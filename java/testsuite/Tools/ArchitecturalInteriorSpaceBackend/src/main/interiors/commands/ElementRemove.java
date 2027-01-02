package interiors.commands;

/** Removes an element with all that cannot be without it, as the doors of a room */
public record ElementRemove(String element) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        editor.remove(element);
    }
}
