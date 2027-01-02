package interiors.store;

import interiors.commands.Command;
import interiors.commands.CommandCheck;
import interiors.commands.CommandResult;
import interiors.commands.EnvironmentHistory;
import interiors.model.Environment;
import java.util.List;
import java.util.function.Consumer;
import java.util.function.Supplier;

/**
An environment in use. Its commands are done one at a time, and each accepted one is saved.

The list of undo is lost when the program ends, and when another program changes the file.
*/
final class OpenEnvironment
{
    private final EnvironmentStore store;
    private final String name;
    private final Consumer<EnvironmentChange> listener;
    private EnvironmentHistory history;
    private FileStamp stamp;

    OpenEnvironment(EnvironmentStore store, String name, Consumer<EnvironmentChange> listener)
    {
        this.store = store;
        this.name = name;
        this.listener = listener;
        load(0);
    }

    synchronized EnvironmentState getState()
    {
        refresh();
        return new EnvironmentState(name, history.getRevision(), history.canUndo(), history.canRedo(),
            history.getEnvironment());
    }

    synchronized EnvironmentChange execute(long revision, Command command)
    {
        return edit(revision, () -> history.execute(command));
    }

    synchronized EnvironmentChange undo(long revision)
    {
        return edit(revision, () -> history.undo());
    }

    synchronized EnvironmentChange redo(long revision)
    {
        return edit(revision, () -> history.redo());
    }

    synchronized EnvironmentChange revert(long revision)
    {
        return edit(revision, () -> history.revert());
    }

    synchronized CommandCheck check(long revision, Command command)
    {
        checkRevision(revision);
        return history.check(command);
    }

    private EnvironmentChange edit(long revision, Supplier<CommandResult> work)
    {
        checkRevision(revision);
        return report(work.get(), false);
    }

    private void checkRevision(long revision)
    {
        refresh();
        if ( revision != history.getRevision() ) {
            throw new StaleRevisionException(history.getRevision());
        }
    }

    /** What another program did with the file is not lost */
    private void refresh()
    {
        if ( !store.stampOf(name).equals(stamp) ) {
            load(history.getRevision() + 1);
            report(new CommandResult(
                history.getRevision(), List.of(), List.of(), List.of(), true, List.of()), true);
        }
    }

    /** @param smallestRevision the new one is this, or a larger one */
    private void load(long smallestRevision)
    {
        FileStamp read = store.stampOf(name);
        Environment environment = store.read(name);
        // The time makes it different from the ones of other executions of the program
        history = new EnvironmentHistory(
            environment, Math.max(smallestRevision, System.currentTimeMillis()), this::save);
        stamp = read;
    }

    private void save(Environment environment)
    {
        store.save(name, environment);
        stamp = store.stampOf(name);
    }

    private EnvironmentChange report(CommandResult result, boolean reloaded)
    {
        EnvironmentChange change =
            new EnvironmentChange(name, history.canUndo(), history.canRedo(), reloaded, result);
        listener.accept(change);
        return change;
    }
}
