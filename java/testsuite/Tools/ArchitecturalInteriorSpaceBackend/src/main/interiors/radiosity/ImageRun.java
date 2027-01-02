package interiors.radiosity;

import interiors.store.DerivedFiles.Model;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.TimeUnit;

/** One image of the light of an environment */
final class ImageRun
{
    private final Model model;
    private final ImageView view;
    private final RadiosityQuality quality;
    private final RadiosityDevice device;
    private final RenderparkProgram program;
    private Process process;
    private boolean isCanceled;

    ImageRun(Model model, ImageView view, RadiosityQuality quality, RadiosityDevice device, RenderparkProgram program)
    {
        this.model = model;
        this.view = view;
        this.quality = quality;
        this.device = device;
        this.program = program;
    }

    /** It can be called at any moment, also after the end */
    synchronized void cancel()
    {
        isCanceled = true;
        if ( process != null ) {
            process.destroyForcibly();
        }
    }

    /** @throws IOException when there is no image, with the reason */
    byte[] execute(int timeoutSeconds) throws IOException, InterruptedException
    {
        Path folder = Files.createTempDirectory("image");
        Path scene = folder.resolve("scene.mgf");
        Path image = folder.resolve("image.png");
        Path log = folder.resolve("image.log");
        try {
            Files.write(scene, model.bytes());
            start(program.commandFor(scene, image, view, quality, device), folder, log);
            if ( !process.waitFor(timeoutSeconds, TimeUnit.SECONDS) ) {
                cancel();
                process.waitFor();
                throw new IOException("it took more than " + timeoutSeconds + " s");
            }
            if ( process.exitValue() != 0 || !Files.isRegularFile(image) ) {
                throw new IOException("rpk failed: " + lastLineOf(log));
            }
            return Files.readAllBytes(image);
        }
        finally {
            for ( Path file : List.of(scene, image, log, folder) ) {
                Files.deleteIfExists(file);
            }
        }
    }

    private synchronized void start(List<String> command, Path folder, Path log) throws IOException
    {
        if ( isCanceled ) {
            throw new IOException("it was canceled");
        }
        process = new ProcessBuilder(command).directory(folder.toFile()).redirectErrorStream(true)
            .redirectOutput(log.toFile()).start();
        process.getOutputStream().close();
    }

    private static String lastLineOf(Path log) throws IOException
    {
        return new String(Files.readAllBytes(log), StandardCharsets.UTF_8).lines()
            .filter(line -> !line.isBlank()).reduce((first, second) -> second).orElse("it said nothing").strip();
    }
}
