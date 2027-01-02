package interiors.radiosity;

import interiors.store.DerivedFiles;
import interiors.store.DerivedFiles.Model;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.TimeoutException;
import java.util.function.Consumer;

/** One calculation: its program, what it says, and its end. It is used from several threads */
final class RadiosityRun
{
    private static final int LARGEST_TAIL = 20;
    private static final int LARGEST_LOG = 20_000;
    private static final long PATIENCE_SECONDS = 2;

    private final Model model;
    private final RenderparkProgram program;
    private final Consumer<RadiosityJob> listener;
    private final List<String> log = new ArrayList<>();
    private RadiosityJob job;
    private Process process;

    RadiosityRun(String id, Model model, RadiosityQuality quality, RadiosityDevice device, RenderparkProgram program,
        Consumer<RadiosityJob> listener)
    {
        this.model = model;
        this.program = program;
        this.listener = listener;
        job = new RadiosityJob(id, model.name(), quality, device, JobState.QUEUED, 0, quality.getIterations(), null,
            List.of());
    }

    synchronized RadiosityJob getJob()
    {
        return job;
    }

    synchronized void cancel()
    {
        end(JobState.CANCELED, null);
    }

    synchronized void fail(String message)
    {
        end(JobState.FAILED, message);
    }

    /** Works in a folder of its own, so the environment only receives a whole solution */
    void execute(int timeoutSeconds, DerivedFiles files) throws IOException
    {
        Path folder = Files.createTempDirectory("radiosity");
        Path scene = folder.resolve("scene.mgf");
        Path solution = folder.resolve("radiosity.wrl");
        try {
            Files.write(scene, model.bytes());
            List<String> command = program.commandFor(scene, solution, job.quality(), job.device());
            if ( !start(command, folder) ) {
                return;
            }
            int exitCode = waitForEnd(timeoutSeconds);
            files.saveRadiosityLog(model, String.join("\n", copyLog()) + "\n");
            if ( getJob().state().isFinished() ) {
                return;
            }
            if ( exitCode != 0 ) {
                fail("rpk failed: " + lastLine());
                return;
            }
            if ( !Files.isRegularFile(solution) || Files.size(solution) == 0 ) {
                fail("rpk ended without a solution: " + lastLine());
                return;
            }
            files.saveRadiosity(model, Files.readAllBytes(solution));
            synchronized ( this ) {
                end(JobState.DONE, null);
            }
        }
        finally {
            Files.deleteIfExists(scene);
            Files.deleteIfExists(solution);
            Files.deleteIfExists(folder);
        }
    }

    /** @return false when it was canceled before */
    private synchronized boolean start(List<String> command, Path folder) throws IOException
    {
        if ( job.state().isFinished() ) {
            return false;
        }
        log.add(String.join(" ", command));
        process = new ProcessBuilder(command).directory(folder.toFile()).redirectErrorStream(true).start();
        process.getOutputStream().close();
        change(JobState.RUNNING, 0, null);
        return true;
    }

    private int waitForEnd(int timeoutSeconds) throws IOException
    {
        CompletableFuture<Void> reading = CompletableFuture.runAsync(this::readOutput, task -> {
            Thread thread = new Thread(task, "output of " + job.id());
            thread.setDaemon(true);
            thread.start();
        });
        try {
            if ( !process.waitFor(timeoutSeconds, TimeUnit.SECONDS) ) {
                fail("It took more than " + timeoutSeconds + " s");
            }
            process.waitFor();
            reading.get(PATIENCE_SECONDS, TimeUnit.SECONDS);
        }
        catch ( InterruptedException e ) {
            fail("The backend ended");
            Thread.currentThread().interrupt();
            return 1;
        }
        catch ( ExecutionException | TimeoutException e ) {
            // What it said until now is enough
        }
        return process.exitValue();
    }

    private void readOutput()
    {
        try ( BufferedReader reader =
                  new BufferedReader(new InputStreamReader(process.getInputStream(), StandardCharsets.UTF_8)) ) {
            for ( String line = reader.readLine(); line != null; line = reader.readLine() ) {
                addLine(line);
            }
        }
        catch ( IOException e ) {
            // The program was stopped
        }
    }

    private synchronized void addLine(String line)
    {
        if ( log.size() < LARGEST_LOG ) {
            log.add(line);
        }
        RenderparkProgram.iterationOf(line).ifPresent(iteration -> {
            if ( job.state() == JobState.RUNNING ) {
                change(JobState.RUNNING, iteration, null);
            }
        });
    }

    private synchronized List<String> copyLog()
    {
        return List.copyOf(log);
    }

    private synchronized String lastLine()
    {
        for ( int i = log.size() - 1; i > 0; i-- ) {
            if ( !log.get(i).isBlank() ) {
                return log.get(i).strip();
            }
        }
        return "it said nothing";
    }

    /** The first end is the one that counts */
    private void end(JobState state, String message)
    {
        if ( job.state().isFinished() ) {
            return;
        }
        change(state, job.iteration(), message);
        if ( process != null && process.isAlive() ) {
            process.destroy();
            process.onExit().orTimeout(PATIENCE_SECONDS, TimeUnit.SECONDS).exceptionally(late -> {
                process.destroyForcibly();
                return process;
            });
        }
    }

    private void change(JobState state, int iteration, String message)
    {
        job = new RadiosityJob(job.id(), job.name(), job.quality(), job.device(), state, iteration, job.iterations(),
            message, List.copyOf(log.subList(Math.max(0, log.size() - LARGEST_TAIL), log.size())));
        listener.accept(job);
    }
}
