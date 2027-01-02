package interiors.store;

import interiors.commands.CommandResult;

/** @param reloaded whether the file was changed by another program, so that everything can be different */
public record EnvironmentChange(
    String name, boolean canUndo, boolean canRedo, boolean reloaded, CommandResult result)
{
}
