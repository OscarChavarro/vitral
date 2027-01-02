package interiors.radiosity;

import interiors.radiosity.RadiosityException.Reason;
import interiors.store.DerivedFiles;
import interiors.store.DerivedFiles.Model;
import interiors.store.StoreException;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.TimeoutException;
import java.util.function.Consumer;
import vsdk.toolkit.common.logging.Logger;

/** Computes the light of the environments, one at a time: each calculation uses all the device */
public final class RadiosityQueue implements AutoCloseable
{
    private static final int LARGEST_WAITING_COUNT = 16;
    private static final int LARGEST_FINISHED_COUNT = 50;
    /** Of images */
    private static final int LARGEST_READY_COUNT = 4;
    private static final int LONGEST_END_SECONDS = 5;

    private final DerivedFiles files;
    private final RenderparkProgram program;
    private final int timeoutSeconds;
    private final Consumer<RadiosityJob> listener;
    private final ExecutorService executor = Executors.newSingleThreadExecutor();
    /** In the order in which they were asked */
    private final Map<String, RadiosityRun> runs = new LinkedHashMap<>();
    private final Map<ImageKey, PendingImage> images = new LinkedHashMap<>();
    private int lastNumber;

    /** All that an image depends on */
    private record ImageKey(String name, ByteBuffer model, ImageView view, RadiosityQuality quality,
        RadiosityDevice device)
    {
    }

    private record PendingImage(ImageRun run, Future<byte[]> file)
    {
    }

    /** @param listener receives each change of a job, in their order, and must not wait */
    public RadiosityQueue(DerivedFiles files, RenderparkProgram program, int timeoutSeconds,
        Consumer<RadiosityJob> listener)
    {
        this.files = files;
        this.program = program;
        this.timeoutSeconds = timeoutSeconds;
        this.listener = listener;
    }

    /**
    Asks for the light of an environment as it is now; what changes later does not change the job. The one of the
    same environment that still waits is canceled.
    */
    public RadiosityJob submit(String name, RadiosityQuality quality, RadiosityDevice device)
    {
        Model model = makeModel(name);

        RadiosityRun run;
        synchronized ( this ) {
            List<RadiosityRun> waiting =
                runs.values().stream().filter(each -> each.getJob().state() == JobState.QUEUED).toList();
            waiting.stream().filter(each -> each.getJob().name().equals(name)).forEach(RadiosityRun::cancel);
            if ( waiting.stream().filter(each -> !each.getJob().name().equals(name)).count() >=
                LARGEST_WAITING_COUNT ) {
                throw new RadiosityException(Reason.TOO_MANY_JOBS, "There are too many calculations waiting");
            }
            lastNumber++;
            run = new RadiosityRun("radiosity-" + lastNumber, model, quality, device, program, listener);
            runs.put(run.getJob().id(), run);
            forgetOldOnes();
            listener.accept(run.getJob());
            executor.execute(() -> compute(run));
        }
        return run.getJob();
    }

    private Model makeModel(String name)
    {
        if ( !program.isBuilt() ) {
            throw new RadiosityException(Reason.NO_SOLVER,
                "There is no program " + program.getProgram() + ": build rpkCpp, or say where it is");
        }
        Model model = files.makeMgf(name);
        if ( model.content().lights() == 0 ) {
            throw new RadiosityException(Reason.NO_LIGHTS,
                "There is no light in the rooms of " + name + ": put a panel, a lamp or the light of the day");
        }
        return model;
    }

    /**
    Computes the light of an environment as it is now only for an image. No file of the environment changes but its
    model. An image that is not ready goes on, and who asks again for the same one receives it.

    @param waitSeconds longest time to wait for its turn and its end
    @return a PNG file; or empty, when it is not ready
    @throws RadiosityException when it was not made
    */
    public Optional<byte[]> makeImage(String name, ImageView view, RadiosityQuality quality, RadiosityDevice device,
        int waitSeconds)
    {
        Model model = makeModel(name);
        ImageKey key = new ImageKey(name, ByteBuffer.wrap(model.bytes()), view, quality, device);
        PendingImage image;
        synchronized ( this ) {
            image = images.get(key);
            if ( image == null ) {
                forgetOldImages();
                if ( executor.isShutdown() || images.size() >= LARGEST_WAITING_COUNT ) {
                    throw new RadiosityException(Reason.TOO_MANY_JOBS, "There are too many calculations waiting");
                }
                ImageRun run = new ImageRun(model, view, quality, device, program);
                image = new PendingImage(run, executor.submit(() -> run.execute(timeoutSeconds)));
                images.put(key, image);
            }
        }
        try {
            byte[] file = image.file().get(waitSeconds, TimeUnit.SECONDS);
            forget(key);
            return Optional.of(file);
        }
        catch ( TimeoutException e ) {
            return Optional.empty();
        }
        catch ( InterruptedException e ) {
            Thread.currentThread().interrupt();
            throw new RadiosityException(Reason.NO_IMAGE, "The backend ended");
        }
        catch ( ExecutionException e ) {
            forget(key);
            throw new RadiosityException(Reason.NO_IMAGE, "There is no image: " + e.getCause().getMessage());
        }
    }

    private synchronized void forget(ImageKey key)
    {
        images.remove(key);
    }

    /** The ones that are ready and nobody came for */
    private void forgetOldImages()
    {
        List<ImageKey> ready = images.entrySet().stream()
            .filter(image -> image.getValue().file().isDone()).map(Map.Entry::getKey).toList();
        ready.stream().limit(Math.max(0, ready.size() - LARGEST_READY_COUNT)).forEach(images::remove);
    }

    /** @return the ones that wait, the one that runs, and the last ones that ended */
    public synchronized List<RadiosityJob> list()
    {
        return runs.values().stream().map(RadiosityRun::getJob).toList();
    }

    public synchronized Optional<RadiosityJob> find(String id)
    {
        return Optional.ofNullable(runs.get(id)).map(RadiosityRun::getJob);
    }

    /** One that already ended does not change */
    public Optional<RadiosityJob> cancel(String id)
    {
        RadiosityRun run;
        synchronized ( this ) {
            run = runs.get(id);
        }
        if ( run == null ) {
            return Optional.empty();
        }
        run.cancel();
        return Optional.of(run.getJob());
    }

    @Override
    public void close()
    {
        List<RadiosityRun> all;
        synchronized ( this ) {
            all = List.copyOf(runs.values());
            images.values().forEach(image -> image.run().cancel());
        }
        executor.shutdown();
        all.forEach(RadiosityRun::cancel);
        try {
            // The program must not stay behind
            executor.awaitTermination(LONGEST_END_SECONDS, TimeUnit.SECONDS);
        }
        catch ( InterruptedException e ) {
            Thread.currentThread().interrupt();
        }
    }

    private void compute(RadiosityRun run)
    {
        try {
            run.execute(timeoutSeconds, files);
        }
        catch ( IOException | StoreException e ) {
            run.fail(e.getMessage());
        }
        catch ( RuntimeException e ) {
            Logger.reportMessage(this, Logger.ERROR, "compute", String.valueOf(e));
            run.fail("The backend failed: " + e.getMessage());
        }
    }

    private void forgetOldOnes()
    {
        List<String> finished = new ArrayList<>();
        runs.forEach((id, run) -> {
            if ( run.getJob().state().isFinished() ) {
                finished.add(id);
            }
        });
        finished.stream().limit(Math.max(0, finished.size() - LARGEST_FINISHED_COUNT)).forEach(runs::remove);
    }
}
