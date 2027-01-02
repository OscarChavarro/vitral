package interiors.commands;

import interiors.model.Environment;
import interiors.rules.EnvironmentRules;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import java.util.ArrayDeque;
import java.util.Deque;
import java.util.List;
import java.util.function.Consumer;

/** An environment that is edited with commands, which can be undone. It is for one thread at a time */
public final class EnvironmentHistory
{
    private static final int LARGEST_UNDO_COUNT = 1000;

    private final Consumer<Environment> keeper;
    private final Deque<Environment> undone = new ArrayDeque<>();
    private final Deque<Environment> done = new ArrayDeque<>();
    private Environment environment;
    private long revision;
    private int nextId;

    /** @param revision the one of the environment that is given; each change adds one to it */
    public EnvironmentHistory(Environment environment, long revision)
    {
        this(environment, revision, accepted -> { });
    }

    /**
    @param keeper receives each new environment before it is the current one, to save it. When it throws an
    exception nothing changes
    */
    public EnvironmentHistory(Environment environment, long revision, Consumer<Environment> keeper)
    {
        EnvironmentRules.check(environment);
        this.environment = environment;
        this.revision = revision;
        this.keeper = keeper;
        nextId = environment.nextId();
    }

    public Environment getEnvironment()
    {
        return environment;
    }

    public long getRevision()
    {
        return revision;
    }

    public boolean canUndo()
    {
        return !done.isEmpty();
    }

    public boolean canRedo()
    {
        return !undone.isEmpty();
    }

    /** @throws InvalidCommandException when it breaks a rule. Then nothing changes */
    public CommandResult execute(Command command)
    {
        EnvironmentEditor editor = edit(command);
        Environment after = editor.finish();
        keeper.accept(after);
        done.push(environment);
        if ( done.size() > LARGEST_UNDO_COUNT ) {
            done.removeLast();
        }
        undone.clear();
        return change(after, editor.getNotices());
    }

    /** @return what the command would change, without doing it */
    public CommandCheck check(Command command)
    {
        EnvironmentEditor editor = edit(command);
        Environment after = editor.finish();
        return new CommandCheck(
            CommandResult.between(environment, after, revision, editor.getNotices()), after);
    }

    public CommandResult undo()
    {
        if ( done.isEmpty() ) {
            throw new InvalidCommandException(Rule.NOTHING_TO_UNDO, "There is nothing to undo");
        }
        keeper.accept(done.peek());
        undone.push(environment);
        return change(done.pop(), List.of());
    }

    public CommandResult redo()
    {
        if ( undone.isEmpty() ) {
            throw new InvalidCommandException(Rule.NOTHING_TO_REDO, "There is nothing to redo");
        }
        keeper.accept(undone.peek());
        done.push(environment);
        return change(undone.pop(), List.of());
    }

    /** Undoes the last command, and nobody can do it again */
    public CommandResult revert()
    {
        CommandResult result = undo();
        undone.pop();
        return result;
    }

    private EnvironmentEditor edit(Command command)
    {
        // The id of an element that was undone is not for another one
        EnvironmentEditor editor = new EnvironmentEditor(environment.withNextId(nextId));
        command.apply(editor);
        return editor;
    }

    private CommandResult change(Environment after, List<String> notices)
    {
        revision++;
        CommandResult result = CommandResult.between(environment, after, revision, notices);
        environment = after;
        nextId = Math.max(nextId, after.nextId());
        return result;
    }
}
