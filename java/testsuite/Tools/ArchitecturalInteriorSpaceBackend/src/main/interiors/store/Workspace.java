package interiors.store;

import interiors.commands.Command;
import interiors.commands.CommandCheck;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.function.Consumer;
import java.util.function.Function;

/** The environments of one folder, for everybody who edits them */
public final class Workspace
{
    private final EnvironmentStore store;
    private final Consumer<EnvironmentChange> listener;
    private final Map<String, OpenEnvironment> environments = new ConcurrentHashMap<>();

    /** @param listener receives the changes of each environment in their order, and must not wait */
    public Workspace(EnvironmentStore store, Consumer<EnvironmentChange> listener)
    {
        this.store = store;
        this.listener = listener;
    }

    public List<EnvironmentEntry> list()
    {
        return store.list();
    }

    public EnvironmentState create(String name)
    {
        store.create(name);
        environments.remove(name);
        return getState(name);
    }

    public EnvironmentState getState(String name)
    {
        return with(name, OpenEnvironment::getState);
    }

    public EnvironmentChange execute(String name, long revision, Command command)
    {
        return with(name, environment -> environment.execute(revision, command));
    }

    public EnvironmentChange undo(String name, long revision)
    {
        return with(name, environment -> environment.undo(revision));
    }

    public EnvironmentChange redo(String name, long revision)
    {
        return with(name, environment -> environment.redo(revision));
    }

    /** Undoes the last command, and nobody can do it again */
    public EnvironmentChange revert(String name, long revision)
    {
        return with(name, environment -> environment.revert(revision));
    }

    /** @return what the command would change, without doing it */
    public CommandCheck check(String name, long revision, Command command)
    {
        return with(name, environment -> environment.check(revision, command));
    }

    private <T> T with(String name, Function<OpenEnvironment, T> work)
    {
        EnvironmentStore.checkName(name);
        try {
            return work.apply(environments.computeIfAbsent(name,
                key -> new OpenEnvironment(store, key, listener)));
        }
        catch ( StoreException e ) {
            // Its folder is not there any more, or its file is damaged: the next one reads it again
            if ( e.getReason() == StoreException.Reason.UNKNOWN ) {
                environments.remove(name);
            }
            throw e;
        }
    }
}
