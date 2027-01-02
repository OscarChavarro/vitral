package interiors.store;

import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import interiors.shape.BuildingMesh;
import interiors.shape.ShellBuilder;
import interiors.shape.ShellException;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.RejectedExecutionException;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.TimeoutException;
import java.util.function.Consumer;
import vsdk.toolkit.common.logging.Logger;

/**
Makes the meshes of the environments, in a thread of its own: a command does not wait for its mesh. When there
are several changes, only the last one is made.

Vitral cannot make the solid of some buildings that keep the rules. The command that gives one of them is
undone.
*/
public final class MeshMaker implements AutoCloseable
{
    private static final long LONGEST_WAIT_SECONDS = 60;

    private final Workspace workspace;
    private final Consumer<MeshState> listener;
    // One is enough, as the booleans of Vitral take turns
    private final ExecutorService executor = Executors.newSingleThreadExecutor();
    private final Map<String, Work> works = new ConcurrentHashMap<>();

    /** What is known of one environment */
    private static final class Work
    {
        private final ShellBuilder builder = new ShellBuilder(false);
        private boolean isWaiting;
        private MeshState last;
    }

    /** @param listener receives each mesh and each failure, and must not wait */
    public MeshMaker(Workspace workspace, Consumer<MeshState> listener)
    {
        this.workspace = workspace;
        this.listener = listener;
    }

    /** Asks for the mesh of an environment that changed, and does not wait */
    public void update(String name)
    {
        Work work = works.computeIfAbsent(name, key -> new Work());
        synchronized ( work ) {
            if ( work.isWaiting || executor.isShutdown() ) {
                return;
            }
            work.isWaiting = true;
        }
        executor.execute(() -> make(name, work));
    }

    /**
    @return the mesh of the environment as it is now, or of a later one
    @throws StoreException when there is no such environment
    @throws InterruptedException when it takes too long, or the program ends
    */
    public MeshState waitFor(String name) throws InterruptedException
    {
        long revision = workspace.getState(name).revision();
        update(name);
        Work work = works.get(name);
        long end = System.nanoTime() + TimeUnit.SECONDS.toNanos(LONGEST_WAIT_SECONDS);
        synchronized ( work ) {
            while ( work.last == null || work.last.revision() < revision ) {
                long rest = TimeUnit.NANOSECONDS.toMillis(end - System.nanoTime());
                if ( rest <= 0 || executor.isShutdown() ) {
                    throw new InterruptedException("The mesh of " + name + " is not ready");
                }
                work.wait(rest);
            }
            return work.last;
        }
    }

    /**
    The same as `waitFor`, and when the last command has no solid, it also waits until it is undone.

    @throws InterruptedException when it takes too long, or the program ends
    */
    public MeshState waitForEnd(String name) throws InterruptedException
    {
        MeshState state = waitFor(name);
        if ( state.failure() != null && state.failure().isUndone() ) {
            try {
                // It is undone after it is told, in the only thread
                executor.submit(() -> { }).get(LONGEST_WAIT_SECONDS, TimeUnit.SECONDS);
            }
            catch ( ExecutionException | TimeoutException | RejectedExecutionException e ) {
                throw new InterruptedException("The last command of " + name + " is not undone yet");
            }
        }
        return state;
    }

    @Override
    public void close()
    {
        executor.shutdownNow();
        for ( Work work : works.values() ) {
            synchronized ( work ) {
                work.notifyAll();
            }
        }
    }

    private void make(String name, Work work)
    {
        synchronized ( work ) {
            // What changes from here needs another turn
            work.isWaiting = false;
        }
        EnvironmentState state;
        try {
            state = workspace.getState(name);
        }
        catch ( StoreException e ) {
            // Who asks for it receives the same problem from the workspace
            return;
        }
        synchronized ( work ) {
            if ( work.last != null && work.last.revision() == state.revision() ) {
                return;
            }
        }

        MeshState result = makeMesh(state, work.builder);
        synchronized ( work ) {
            work.last = result;
            work.notifyAll();
        }
        listener.accept(result);
        if ( result.failure() != null && result.failure().isUndone() ) {
            revert(result);
        }
    }

    private static MeshState makeMesh(EnvironmentState state, ShellBuilder builder)
    {
        MeshFailure failure;
        try {
            return new MeshState(state.name(), state.revision(),
                BuildingMesh.of(state.environment(), builder.build(state.environment())), null);
        }
        catch ( ShellException e ) {
            failure = new MeshFailure(
                state.name(), state.revision(), e.getMessage(), e.getElements(), state.canUndo());
        }
        catch ( RuntimeException e ) {
            // A defect here or in Vitral must not leave a building that cannot be seen
            Logger.reportMessage(builder, Logger.ERROR, "makeMesh", String.valueOf(e));
            failure = new MeshFailure(state.name(), state.revision(),
                "The surfaces cannot be made: " + e.getMessage(), List.of(), state.canUndo());
        }
        return new MeshState(state.name(), state.revision(), null, failure);
    }

    /** With a later command, that one is tried first */
    private void revert(MeshState failed)
    {
        try {
            workspace.revert(failed.name(), failed.revision());
        }
        catch ( StaleRevisionException e ) {
            update(failed.name());
        }
        catch ( StoreException e ) {
            Logger.reportMessage(this, Logger.ERROR, "revert", String.valueOf(e));
        }
        catch ( InvalidCommandException e ) {
            if ( e.getRule() != Rule.NOTHING_TO_UNDO ) {
                throw e;
            }
        }
    }
}
