package interiors.store;

import interiors.model.Environment;

/** An environment as it is now, for who edits it */
public record EnvironmentState(
    String name, long revision, boolean canUndo, boolean canRedo, Environment environment)
{
}
